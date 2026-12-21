"""Public sets, built once, hashes frozen before any tuning.
logs:  design = Loghub BGL.log (whole), sealed = Loghub HDFS_v1 HDFS.log, first 1,000,000,000 bytes cut at a line end.
chat:  design = WildChat-1M shard 00000 as JSONL, first 300,000,000 bytes; sealed = shard 00001 as JSONL, first
       1,000,000,000 bytes (cut at a line end). One conversation per line, json.dumps(ensure_ascii=False), datetimes ISO."""
import json, sys, glob, hashlib, datetime, pyarrow.parquet as pq
def cut(src, dst, n):
    b = open(src, 'rb').read(n) if n else open(src, 'rb').read()
    if n and len(b) == n: b = b[:b.rfind(b'\n') + 1]
    open(dst, 'wb').write(b); return len(b)
def conv(o):
    if isinstance(o, (datetime.datetime, datetime.date)): return o.isoformat()
    return str(o)
def jsonl(src, dst, n):
    out = open(dst, 'wb'); w = 0
    for batch in pq.ParquetFile(src).iter_batches(batch_size=2000):
        for row in batch.to_pylist():
            line = (json.dumps(row, ensure_ascii=False, default=conv) + '\n').encode()
            if w + len(line) > n: out.close(); return w
            out.write(line); w += len(line)
    out.close(); return w
P = 'public/'; which = sys.argv[1:]
if 'logs' in which:
    print('logs design', cut(glob.glob(P + 'bgl/**/BGL.log', recursive=True)[0], P + 'logs_design.log', 0))
    print('logs sealed', cut(glob.glob(P + 'hdfs/**/HDFS.log', recursive=True)[0], P + 'logs_sealed.log', 1_000_000_000))
if 'chat' in which:
    print('chat design', jsonl(P + 'wildchat_00000.parquet', P + 'chat_design.jsonl', 300_000_000))
    print('chat sealed', jsonl(P + 'wildchat_00001.parquet', P + 'chat_sealed.jsonl', 1_000_000_000))
for nm in sorted(glob.glob(P + '*_design.*') + glob.glob(P + '*_sealed.*')):
    if nm.endswith('.sha256'): continue
    h = hashlib.sha256(open(nm, 'rb').read()).hexdigest(); open(nm + '.sha256', 'w').write(h + '\n'); print(nm, h[:16])
