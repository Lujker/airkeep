"""Read-only, bounded host probe. Run as an ordinary Linux user.

Only summary counters reach stdout. No account names, paths, command lines,
device IDs, window titles, environment contents or network traffic.
"""
import argparse
import json
import os
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys
import time


def read(path, size=8192):
    try:
        with open(path, "r", encoding="ascii", errors="replace") as stream:
            return stream.read(size)
    except OSError:
        return ""


def cpu_line(sample):
    fields = sample.partition("\n")[0].split()
    if len(fields) < 9 or fields[0] != "cpu":
        return None
    try:
        raw = tuple(int(v) for v in fields[1:9])
    except ValueError:
        return None
    return raw if min(raw) >= 0 else None  # guest counters are included in user/nice


def busy(first, last):
    if not first or not last:
        return None
    delta = [after-before for before, after in zip(first, last)]
    total = sum(delta)
    if min(delta) < 0 or total <= 0:
        return None  # Reset or a decreasing iowait counter. Wait for a new baseline.
    return round(100 * (total-delta[3]-delta[4]) / total, 2)


def memory(sample):
    values = {}
    for key, raw in re.findall(r"^(MemTotal|MemAvailable):\s+([0-9]{1,16}) kB$", sample, re.M):
        values[key] = int(raw) * 1024
    total, avail = values.get("MemTotal") or None, values.get("MemAvailable")
    if total is None or avail is not None and avail > total:
        avail = None
    return total, avail


def group_limit(sample, root=Path("/sys/fs/cgroup")):
    # Report the tightest visible v2 limit separately from /proc/meminfo.
    # An inaccessible ancestor outside the namespace can impose a smaller one.
    raw = next((v[3:] for v in sample.splitlines() if v.startswith("0::/")), "")
    group = PurePosixPath(raw)
    if not group.is_absolute() or ".." in group.parts or len(group.parts) > 32:
        return None
    group = root.joinpath(*group.parts[1:])
    limit = None
    while group.is_relative_to(root):
        if group.resolve() != group:
            return None
        value = read(group/"memory.max", 32).strip()
        if value.isdigit() and (limit is None or int(value) < limit):
            limit = int(value)
        if group == root:
            break
        group = group.parent
    return limit


def bytes_available(path="/"):
    try:
        v = os.statvfs(path)
        if v.f_bavail < 0 or v.f_frsize < 1:
            return None
        return v.f_frsize * v.f_bavail
    except OSError:
        return None


def call(dest, path, method, *args):
    try:
        result = subprocess.run(
            ["/usr/bin/gdbus", "call", "--session", "--timeout", "1",
             "--dest", dest, "--object-path", path, "--method", method, *args],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
            stdin=subprocess.DEVNULL, timeout=1.3, check=True, text=True)
        return result.stdout.strip()
    except (OSError, UnicodeError, subprocess.SubprocessError):
        return ""


def appearance(request=call):
    # Contact an already running portal by its unique bus name. Do not start it.
    if not os.environ.get("DBUS_SESSION_BUS_ADDRESS"):
        return "unknown"
    name = request("org.freedesktop.DBus", "/org/freedesktop/DBus",
                   "org.freedesktop.DBus.GetNameOwner", "org.freedesktop.portal.Desktop")
    match = re.fullmatch(r"\('(:[0-9]+\.[0-9]+)',\)", name)
    if not match:
        return "unknown"
    for method in ("ReadOne", "Read"):
        result = request(match[1], "/org/freedesktop/portal/desktop",
                         "org.freedesktop.portal.Settings."+method,
                         "org.freedesktop.appearance", "color-scheme")
        value = re.fullmatch(r"\(<{1,2}uint32 ([012])>{1,2},\)", result)
        if value:
            return ("system", "dark", "light")[int(value[1])]
    return "unknown"


def run(count, theme):
    if not sys.platform.startswith("linux") or os.geteuid() == 0:
        raise SystemExit("Use an ordinary Linux account")
    import resource
    env = "wsl" if "microsoft" in read("/proc/sys/kernel/osrelease").lower() else "linux"
    style = appearance() if theme else "unknown"
    start_time, cpu_time = time.monotonic(), time.process_time()
    baseline = cpu_line(read("/proc/stat", 512))
    for sample in range(count):
        time.sleep(0.25 if sample == 0 else 1)
        latest = cpu_line(read("/proc/stat", 512))
        total, available = memory(read("/proc/meminfo"))
        try:
            limit = group_limit(read("/proc/self/cgroup"))
        except (RuntimeError, ValueError, OSError):
            limit = None
        row = dict(schema=1, platform=env, logical=os.cpu_count(), theme=style,
                   cpuBusyPercent=busy(baseline, latest), memoryTotal=total,
                   memoryAvailable=available, visibleCgroupLimit=limit,
                   diskAvailable=bytes_available(), sample=sample,
                   elapsedMs=round((time.monotonic()-start_time)*1000),
                   samplerCpuMs=round((time.process_time()-cpu_time)*1000, 2),
                   samplerPeakBytes=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss * 1024)
        print(json.dumps(row, separators=(",", ":"), allow_nan=False), flush=True)
        baseline = latest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--samples", type=int, default=1, metavar="1..60")
    parser.add_argument("--appearance", action="store_true")
    options = parser.parse_args()
    if not 1 <= options.samples <= 60:
        parser.error("Use 1..60 samples")
    run(options.samples, options.appearance)
