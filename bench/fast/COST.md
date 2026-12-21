# Cost per TB of raw data, one year: AWS us-east-1 list prices

Prices: AWS Price List Bulk API offer files for us-east-1, fetched 2026-12-21T14:31:02Z (S3 offer published 2026-12-14T23:07:27Z, Fargate 2026-12-10T17:55:00Z).
Compute: Fargate ARM $0.03238 per vCPU-hour plus $0.00356 per GB-hour, applied to CPU seconds and peak memory measured on an Apple M4 Pro.
Cloud vCPUs are slower than M4 Pro cores, so the compute columns are a lower estimate; storage columns are exact at the list rate.
Data stored 12 months and read back once. Request, retrieval and transfer fees are identical for every tool and left out.

## Server logs: Loghub HDFS holdout, 578 MB (never used in design): S3 Standard (first 50 TB)

| tool | stored GB per raw TB | storage $ | compress $ | read-back $ | total $ per TB-year | vs zstd -19 |
|---|---:|---:|---:|---:|---:|---:|
| zstd -3 | 93.7 | 25.86 | 0.02 | 0.01 | **25.89** | +9.9% |
| zstd -19 --long | 59.1 | 16.31 | 7.23 | 0.01 | **23.56** | +0.0% |
| bsc -b1000 -e2 | 50.8 | 14.03 | 0.34 | 0.17 | **14.54** | -38.3% |
| FluidFast (fluidlog v2) | 46.1 | 12.71 | 0.73 | 0.14 | **13.58** | -42.3% |

## Server logs: Loghub HDFS holdout, 578 MB (never used in design): S3 Glacier Instant Retrieval

| tool | stored GB per raw TB | storage $ | compress $ | read-back $ | total $ per TB-year | vs zstd -19 |
|---|---:|---:|---:|---:|---:|---:|
| zstd -3 | 93.7 | 4.50 | 0.02 | 0.01 | **4.53** | -55.1% |
| zstd -19 --long | 59.1 | 2.84 | 7.23 | 0.01 | **10.08** | +0.0% |
| bsc -b1000 -e2 | 50.8 | 2.44 | 0.34 | 0.17 | **2.95** | -70.7% |
| FluidFast (fluidlog v2) | 46.1 | 2.21 | 0.73 | 0.14 | **3.08** | -69.4% |

## Server logs: Loghub HDFS holdout, 578 MB (never used in design): S3 Glacier Deep Archive

| tool | stored GB per raw TB | storage $ | compress $ | read-back $ | total $ per TB-year | vs zstd -19 |
|---|---:|---:|---:|---:|---:|---:|
| zstd -3 | 93.7 | 1.11 | 0.02 | 0.01 | **1.14** | -85.6% |
| zstd -19 --long | 59.1 | 0.70 | 7.23 | 0.01 | **7.95** | +0.0% |
| bsc -b1000 -e2 | 50.8 | 0.60 | 0.34 | 0.17 | **1.12** | -85.9% |
| FluidFast (fluidlog v2) | 46.1 | 0.55 | 0.73 | 0.14 | **1.42** | -82.2% |

## AI chat: WildChat-1M JSONL, 921 MB (sealed file, v2 re-run): S3 Standard (first 50 TB)

| tool | stored GB per raw TB | storage $ | compress $ | read-back $ | total $ per TB-year | vs zstd -19 |
|---|---:|---:|---:|---:|---:|---:|
| zstd -3 | 211.3 | 58.31 | 0.03 | 0.02 | **58.36** | +26.0% |
| zstd -19 --long | 149.9 | 41.37 | 4.93 | 0.02 | **46.32** | +0.0% |
| bsc -b1000 -e2 | 113.1 | 31.21 | 0.41 | 0.29 | **31.91** | -31.1% |
| FluidFast (fluidlog v2) | 74.0 | 20.43 | 0.42 | 0.45 | **21.30** | -54.0% |

## AI chat: WildChat-1M JSONL, 921 MB (sealed file, v2 re-run): S3 Glacier Instant Retrieval

| tool | stored GB per raw TB | storage $ | compress $ | read-back $ | total $ per TB-year | vs zstd -19 |
|---|---:|---:|---:|---:|---:|---:|
| zstd -3 | 211.3 | 10.14 | 0.03 | 0.02 | **10.19** | -16.1% |
| zstd -19 --long | 149.9 | 7.19 | 4.93 | 0.02 | **12.14** | +0.0% |
| bsc -b1000 -e2 | 113.1 | 5.43 | 0.41 | 0.29 | **6.13** | -49.5% |
| FluidFast (fluidlog v2) | 74.0 | 3.55 | 0.42 | 0.45 | **4.42** | -63.6% |

## AI chat: WildChat-1M JSONL, 921 MB (sealed file, v2 re-run): S3 Glacier Deep Archive

| tool | stored GB per raw TB | storage $ | compress $ | read-back $ | total $ per TB-year | vs zstd -19 |
|---|---:|---:|---:|---:|---:|---:|
| zstd -3 | 211.3 | 2.51 | 0.03 | 0.02 | **2.56** | -61.9% |
| zstd -19 --long | 149.9 | 1.78 | 4.93 | 0.02 | **6.73** | +0.0% |
| bsc -b1000 -e2 | 113.1 | 1.34 | 0.41 | 0.29 | **2.04** | -69.6% |
| FluidFast (fluidlog v2) | 74.0 | 0.88 | 0.42 | 0.45 | **1.75** | -74.0% |

