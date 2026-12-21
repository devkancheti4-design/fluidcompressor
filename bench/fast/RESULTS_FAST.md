# FluidFast: results

FluidFast is the fast variant of FluidCompressor. Two programs:

- `fluidfast`: a word transform (capital flags plus a dictionary built from the data) in front of libbsc 3.4.0, with
  every block self-contained, so the transform, sorting and coding all run in parallel.
- `fluidlog`: for logs and AI transcripts. A router picks a mode from the first 64 KB.
  - **JSON lines:** the float law. A number whose exact text is Python's repr of a float32 value becomes 4 bytes in a
    per-field stream.
  - **Log lines:** the field law. Each of the first 10 fields of a line is coded against the same field on the line
    before: same, numeric delta, or literal.
  - Each stream goes to zstd or libbsc, whichever wins on its first 8 MB.

Every decision is an integer law, machine-authored by integer program synthesis and proven on its whole domain:
`proofs/fast_prove.c` checks 25,371 rows and `proofs/log_prove.c` checks 8,589,934,856; both run on every build.
Every round trip below is exact. Machine: Apple M4 Pro, 12 cores, 24 GB.

## 1. Logs and AI transcripts against zstd -19 (public data, 12 threads for every tool)

The test files are frozen by sha256 (`*.sha256`; `get_public_data.sh` rebuilds them). Design work used only Loghub BGL
and WildChat shard 0.

| file | zstd -3 | zstd -19 --long | bsc -b1000 -e2 | **fluidlog** | vs zstd -19 |
|---|---:|---:|---:|---:|---:|
| Loghub HDFS, 1.00 GB, sealed (v1, run once) | 97,701,828 | 62,019,359 | 52,075,954 | **46,132,207** | **−25.6%** |
| Loghub HDFS remainder, 578 MB, holdout (v2, never used in design) | 54,150,307 | 34,165,888 | 29,377,454 | **26,619,253** | **−22.1%** |
| WildChat-1M JSONL, 921 MB, sealed (v1, run once) | 194,658,814 | 138,114,045 | 104,189,038 | **67,834,522** | **−50.9%** |
| same file, v2 re-run | | | | 68,203,461 | −50.6% |

- **v1 → v2:** v1 compressed every stream fully with every back end. v2 picks the back end on the first 8 MB and uses
  zstd level 17. Both choices were made on the design files.
- **Holdout source:** the holdout is new data, but from the same system (HDFS) as the sealed file.
- **Speed, v2 (CPU seconds per run):**
  - logs: 35.6 compress / 7.2 decompress, against zstd -19's 447.7 / 0.65;
  - chat: 30.3 / 32.3, against 480.1 / 1.58.
  - Decompression is 10–20× slower than zstd's. FluidFast is for data written once and read rarely.
- **Peak memory:** up to 3.6 GB compressing and 3.2 GB decompressing, against zstd -19's 2.2 GB and 0.14 GB.
- **Raw outputs:** `sealed_results.txt`, `holdout_results.txt`, `cputime.txt`, `design_baselines.txt`.

## 2. What it costs: `COST.md`

The cost model uses AWS us-east-1 list prices from AWS's own price-list files, fetched 21 Dec 2026 (`aws_prices.json`),
and the measured sizes, CPU time and memory. Total per raw TB per year, stored 12 months and read once:

| | zstd -19 | bsc | **FluidFast** |
|---|---:|---:|---:|
| logs, S3 Standard | $23.56 | $14.54 | **$13.58** |
| logs, Glacier Instant Retrieval | $10.08 | **$2.95** | $3.08 |
| AI chat, S3 Standard | $46.32 | $31.91 | **$21.30** |
| AI chat, Glacier Instant Retrieval | $12.14 | $6.13 | **$4.42** |

For logs in the cold tiers, plain bsc is slightly cheaper: storage there costs so little that compute decides. Cloud
vCPUs are slower than M4 Pro cores, so the compute dollars are a lower estimate.

## 3. enwik9 (1 GB of Wikipedia text) against bsc

Each line uses the same pthread harness and libbsc for both programs; "bsc" means libbsc with no transform. Every round
trip is exact. Sizes in MB; ratio = speed in MB/s ÷ compressed size in MB.

| 12 threads | size | compress MB/s | decompress MB/s | compress ratio | decompress ratio |
|---|---:|---:|---:|---:|---:|
| bsc b128 e1 | 181.44 | 216.0 | 386.1 | 1.190 | 2.128 |
| **FluidFast b128 e1** | **179.46** | **249.4** | **386.1** | **1.390** | **2.152** |
| bsc b16 e1 | 200.05 | 304.9 | 414.9 | 1.524 | 2.074 |
| **FluidFast b16 e1** | **197.36** | **327.9** | **431.0** | **1.661** | **2.184** |
| bsc b1000 e2 | 164.21 | 35.5 | 50.5 | 0.216 | 0.308 |
| FluidFast b1000 e2 | 162.35 | 39.1 | 50.0 | 0.241 | 0.308 |

- **Size and compress:** FluidFast is 1.0–1.2% smaller and faster to compress at every block size.
- **Decompress:** it decompresses faster at 128 MB blocks and below, except at 64 MB, where it is 1–3% slower.
- **Single block (b1000):** the whole file is one block, so it does not run in parallel, and decompression is 1–4%
  slower.
- **Raw outputs:** `race_mt2.txt` and `race2.txt` (single thread).
- **Silesia (mixed data):** bsc is 11.6% below zstd -19; FluidFast is 11.0% below. The word transform helps text and
  slightly hurts binaries (`silesia_vs_zstd.txt`).
