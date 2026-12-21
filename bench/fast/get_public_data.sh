#!/bin/sh
# Downloads the public data used in RESULTS_FAST.md and rebuilds the frozen test files (checks sha256).
#   Loghub (Zenodo record 8196385, CC-BY-4.0): HDFS_v1.zip 186.6 MB, BGL.zip 57.5 MB
#   WildChat-1M (Hugging Face allenai/WildChat-1M, ODC-BY): train-00000 and train-00001 parquet, 445.6 MB
set -e; cd "$(dirname "$0")"; mkdir -p public; cd public
curl -L -o HDFS_v1.zip "https://zenodo.org/records/8196385/files/HDFS_v1.zip?download=1"
curl -L -o BGL.zip "https://zenodo.org/records/8196385/files/BGL.zip?download=1"
for k in 00000 00001; do curl -L -o wildchat_$k.parquet "https://huggingface.co/datasets/allenai/WildChat-1M/resolve/main/data/train-$k-of-00014.parquet"; done
unzip -o -q HDFS_v1.zip -d hdfs; unzip -o -q BGL.zip -d bgl
cd ..; python3 make_public_sets.py logs chat       # needs pyarrow
tail -c +999999972 public/hdfs/HDFS.log > public/logs_holdout.log
for f in logs_design.log logs_sealed.log logs_holdout.log chat_design.jsonl chat_sealed.jsonl; do
  [ "$(shasum -a 256 public/$f | cut -c1-64)" = "$(cut -c1-64 $f.sha256)" ] && echo "$f ok" || echo "$f HASH DIFFERS"; done
