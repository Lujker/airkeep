"""Alternate two widget test hosts linked to old and new dashboard resources.
Run from the repo root after building both hosts with the same tests/pace.cpp.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import statistics
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument("baseline", type=Path)
parser.add_argument("candidate", type=Path)
parser.add_argument("--out", type=Path, default=Path("build/pace.jsonl"))
parser.add_argument("--summarize", action="store_true")
args = parser.parse_args()
# A resumed comparison must have the same acknowledgement protocol and the
# exact pair of test binaries. Historical polling runs remain summarizable.
identity = None
if not args.summarize:
    identity = [hashlib.sha256(p.read_bytes()).hexdigest() for p in (args.baseline, args.candidate)]
data = {}
if args.out.exists():
    for line in args.out.read_text(encoding="utf-8").splitlines():
        item = json.loads(line)
        if identity and (item.get("protocol") != 2 or item.get("hosts") != identity):
            parser.error("Protocol or hosts changed. Choose a new --out file.")
        key = (item["round"], item["pair"], item["mode"])
        if key in data or key[0] not in range(5) or key[1] not in (1, 2, 3) or key[2] not in (0, key[1]):
            parser.error("Duplicate or invalid comparison row.")
        data[key] = item
    if len({r.get("protocol", 1) for r in data.values()}) > 1:
        parser.error("Cannot combine polling and direct layout acknowledgements.")

if not args.summarize:
    with args.out.open("a", encoding="utf-8") as f:
        for i in range(5):
            for m in ((1, 2, 3) if i % 2 == 0 else (3, 2, 1)):
                for mode in ((0, m) if (i+m) % 2 else (m, 0)):
                    key = (i, m, mode)
                    if key in data:
                        continue
                    exe = args.candidate if mode else args.baseline
                    proc = subprocess.run([exe.resolve(), "--pace-test", str(mode)], stdout=subprocess.PIPE,
                                          check=True, timeout=100)
                    row = json.loads(next(s[5:] for s in proc.stdout.splitlines() if s.startswith(b"PACE ")))
                    assert row["mode"] == mode and row["frames"] == len(row["latency"]) == 20//row["step"]
                    if row.get("protocol") != 2:
                        parser.error("Rebuild both test hosts with direct layout acknowledgement.")
                    row.update(round=i, pair=m, hosts=identity)
                    f.write(json.dumps(row)+"\n")
                    f.flush()
                    print("Pass", i+1, "pair", m, "mode", mode, "frames", row["frames"], "late", row["missed"], flush=True)
                    data[key] = row

def quantile(vals, p):
    return round(sorted(vals)[math.ceil(len(vals)*p)-1], 2) if vals else None

print("Acknowledgement:", "after layout" if all(r.get("protocol")==2 for r in data.values()) else "legacy polling")
print("Pair mode runs | mean CPU%, private MiB, working sum MiB, cold or partial samples (window, hidden) | frame p95 ms, restore p50/p95 ms, late")
for m in (1, 2, 3):
    for mode in (0, m):
        runs = [v for k, v in data.items() if k[1:] == (m, mode)]
        if not runs:
            continue
        def costs(view):
            raw = [s for row in runs for s in row[view]]
            good = [s for s in raw if not s["partial"]]
            return [round(statistics.mean(s[k] for s in good), 3) if good else None
                    for k in ("cpu", "private", "working")] + [len(raw)-len(good)]
        resume = [r["resume"] for r in runs]
        print(m, mode, len(runs), costs("window"), costs("background"),
              quantile([ms for r in runs for ms in r["latency"]], .95),
              quantile(resume, .50), quantile(resume, .95), sum(r["missed"] for r in runs))
