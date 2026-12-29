"""Run from the root after tests/air-cost.cmd. Does not launch the monitor."""
from argparse import ArgumentParser
import hashlib
import json
from pathlib import Path
import math
from statistics import median
import subprocess

parser = ArgumentParser()
parser.add_argument("other", choices=["rust", "candidate", "geometry"])
parser.add_argument("--out", type=Path)
parser.add_argument("--air1", metavar="SHA256", help="Verify and compare the retained preview.1 fixture using compact frames on both hosts")
parser.add_argument("--air7", metavar="SHA256", help="Compare the retained preview.7 fixture against the new one with the same window and meter")
parser.add_argument("--air8", metavar="SHA256", help="Compare the retained preview.8 fixture against the new one with the same window and meter")
parser.add_argument("--default-window", action="store_true", help="Use 1080 x 850 for both --air7 or --air8 hosts")
parser.add_argument("--summarize", action="store_true", help="Validate existing measurements without running either host")
parser.add_argument("--objects",action="store_true",help="Use uncompressed process objects on both renderers")
parser.add_argument("--native-meter",action="store_true",help="Geometry or --air7/--air8. Measure GPU with the lightweight native reader, failing if it is unavailable")
parser.add_argument("--steady", action="store_true", help="12 frames every two seconds, no scrolling, 6s hidden sample")
parser.add_argument("--pairs", type=int, default=5)
args = parser.parse_args()
root = Path("build/airkeep")
if args.pairs < 1:
    parser.error("Require at least one pair")
geometry = args.other=="geometry"
controls = [(version,digest) for version,digest in ((1,args.air1),(7,args.air7),(8,args.air8)) if digest is not None]
if len(controls)>1:
    parser.error("Choose only one retained host")
control_version, retained = controls[0] if controls else (None,None)
same_meter = control_version in (7,8)
if args.default_window and not same_meter:
    parser.error("--default-window requires --air7 or --air8")
if args.native_meter and not geometry and not same_meter:
    parser.error("The earlier fixtures have no lightweight GPU meter")
if geometry:
    if args.objects:
        parser.error("geometry replays compact frames only")
    root = root / "series"
if retained is not None:
    if args.other != "candidate" or args.objects:
        parser.error("Retained hosts require candidate and compact frames")
    if len(retained)!=64 or any(c not in "0123456789abcdefABCDEF" for c in retained):
        parser.error("Provide the recorded SHA256 of the trusted benchmark host")
    root = root / "series"
dest = args.out or root / (args.other + ("-steady.jsonl" if args.steady else "-timing.jsonl"))
period = 2000 if args.steady else 0
command = "--interval-test" if args.steady else "--pace-test"
hosts = {"cpp": root/"cpp.exe", args.other: root/(args.other+".exe")}
if geometry:
    hosts = {"stress": root/"measure.exe", "default": root/"measure.exe"}
if retained:
    hosts = {"cpp": root/f"preview{control_version}.exe", "candidate": root/"measure.exe"}
baseline,peer=hosts
if any(not p.is_file() for p in hosts.values()):
    parser.error("Missing a benchmark fixture. Build the matching test hosts first")
hashes = {k:hashlib.sha256(v.read_bytes()).hexdigest() for k,v in hosts.items()}
if retained and (hashes["cpp"]!=retained.lower() or hashes["cpp"]==hashes["candidate"]):
    parser.error("Wrong retained fixture or identical hosts")
def compact_frame(host):
    return not args.objects and (geometry or host=="candidate" or retained is not None)
def valid_shape(record,host):
    if record.get("meter","pdh")!=("perflib" if args.native_meter else "pdh"):
        return False
    if geometry or same_meter:
        if record.get("parent")!=([1080,850] if host=="default" or args.default_window else [2080,1600]):
            return False
        times=record.get("startMs",{})
        phases=("environment","controller","attach","document","fixture")
        if not all(times.get(k,-1)>=0 for k in phases) or not math.isclose(sum(times[k] for k in phases),times.get("total",-1)):
            return False
    # Native timings also include the initial snapshot and the one on return.
    return (len(record.get("frames", []))==12
            and all(len(record.get(field, []))==14 for field in ("rank","bytes","encode"))
            and len(record.get("scroll",[])) == (0 if args.steady else 12)
            and len(record.get("active",[]))==3 and record.get("activeMs",-1)>=period*12
            and "checksum" in record)
runs = {}
if dest.exists():
    for line in dest.read_text().splitlines():
        rec = json.loads(line)
        key = (rec["pair"],rec["rows"],rec["host"])
        if (key in runs or key[2] not in hosts or rec["hashes"] != hashes or rec.get("intervalMs",0) != period
                or rec.get("format",0) != int(compact_frame(key[2])) or not valid_shape(rec,key[2])
                or key[0] not in range(args.pairs) or key[1] not in (400,6000)):
            parser.error("Comparison changed. Use another --out file")
        runs[key] = rec

if args.summarize and len(runs)!=4*args.pairs:
    parser.error("Incomplete measurements, no hosts launched")
with dest.open("r" if args.summarize else "a",encoding="utf-8") as log:
    for pair in range(args.pairs):
        for size in ([400,6000] if pair%2==0 else [6000,400]):
            for host in (list(hosts) if (pair+(size==400))%2 else list(reversed(hosts))):
                key = (pair,size,host)
                if key in runs:
                    continue
                compact=compact_frame(host)
                options = ["--default-window"] if host=="default" or args.default_window else []
                if args.native_meter:
                    options.append("--native-meter")
                reply = subprocess.run([hosts[host].resolve(),command,str(size+10000*compact),*options],
                    stdout=subprocess.PIPE,timeout=80,check=True)
                row = json.loads(next(s[4:] for s in reply.stdout.splitlines() if s.startswith(b"AIR ")))
                if row["format"]!=int(compact) or row["intervalMs"]!=period or not valid_shape(row,host):
                    parser.error("Unexpected sample format or length")
                row.update(rows=size,pair=pair,host=host,hashes=hashes)
                log.write(json.dumps(row)+"\n")
                log.flush()
                runs[key] = row
                print(pair,size,host,round(median(row["frames"]),2),"ms",flush=True)
            if runs[pair,size,baseline]["checksum"] != runs[pair,size,peer]["checksum"]:
                parser.error("The fixtures produced different process orderings")

def pct(values,p=.5):
    return round(sorted(values)[math.ceil(len(values)*p)-1],4) if values else None

for size in [400,6000]:
    for host in hosts:
        group = [v for k,v in runs.items() if k[1:]==(size,host)]
        print(host,size,"median cold ms",pct([r["ready"] for r in group]),
              "wire KiB",pct([v/1024 for r in group for v in r["bytes"]]),
              "encode p50 ms",pct([x for r in group for x in r["encode"]]),
              "rank p50 ms",pct([x for r in group for x in r["rank"]]),
              "frame p95 ms",pct([x for r in group for x in r["frames"]],.95),
              "late frames" if args.steady else "scroll p95 ms",
              sum(r["late"] for r in group) if args.steady else pct([x for r in group for x in r["scroll"]],.95),
              "restore p50 ms",pct([r["restore"] for r in group]))
        if geometry or same_meter:
            print("parent",group[0]["parent"],"meter",group[0].get("meter","pdh"),"ms", {k:pct([v["startMs"][k] for v in group]) for k in group[0]["startMs"]})
        for metric in ("idle","active","tray"):
            samples = [v for r in group for v in (r["active"] if metric=="active" else [r[metric]]) if not v["partial"]]
            print(metric,len(samples),"CPU %, private MiB, summed working MiB, peak engine %",
                  *[pct([v[k] for v in samples if k in v]) for k in ("cpu","private","working","gpu")])
