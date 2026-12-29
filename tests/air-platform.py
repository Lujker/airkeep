"""Package and exercise the Linux model without requesting elevated access."""
from pathlib import Path
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from unittest.mock import patch
import zipapp

here = Path(__file__).resolve().parents[1] / "labs" / "airkeep-platform" / "linux"
spec = importlib.util.spec_from_file_location("probe", here / "__main__.py")
probe = importlib.util.module_from_spec(spec)
spec.loader.exec_module(probe)

start = probe.cpu_line("cpu 10 5 5 40 20 3 2 0 7 0\ncpu0 1 2 3")
end = probe.cpu_line("cpu 20 10 10 60 30 3 2 0 12 1")
assert probe.busy(start, end) == 40
assert probe.busy(end, start) is None
assert probe.busy(end, end) is None
assert probe.cpu_line("cpu 2 x 5 11 1 0 0 0 10 0") is None
assert probe.cpu_line("cpu 2 44 -1 11 1 0 0 0 10 0") is None
assert probe.memory("MemTotal: 1024 kB\nMemAvailable: 999 kB\n") == (1048576, 1022976)
assert probe.memory("MemTotal: 10 kB\nMemAvailable: 999 kB\n") == (10240, None)
assert probe.memory("") == (None, None)
with patch.dict(os.environ, {"DBUS_SESSION_BUS_ADDRESS": "fixture"}):
    def portal(*args):
        return "(':1.103',)" if args[0] == "org.freedesktop.DBus" else "(<uint32 1>,)"
    assert probe.appearance(portal) == "dark"
    assert probe.appearance(lambda *args: "") == "unknown"
    for value, expected in ((0, "system"), (2, "light"), (8, "unknown")):
        results = iter(("(':1.77',)", "", f"(<<uint32 {value}>>,)"))
        assert probe.appearance(lambda *args: next(results)) == expected
with patch.dict(os.environ, {}, clear=True):
    assert probe.appearance(lambda *args: 1/0) == "unknown"

with tempfile.TemporaryDirectory(prefix="ak-probe-") as lab:
    root = Path(lab).resolve()
    child = root / "demo" / "reader"
    child.mkdir(parents=True)
    (child / "memory.max").write_text("max")
    (child.parent / "memory.max").write_text("111001")
    assert probe.group_limit("0::/demo/reader", root) == 111001
    assert probe.group_limit("0::/../../demo", root) is None
    (root / "memory.max").write_text("101")
    assert probe.group_limit("0::/demo/reader", root) == 101
    if sys.platform.startswith("linux") and os.geteuid() != 0:
        link = root / "loop"
        link.symlink_to(child)
        assert probe.group_limit("0::/loop", root) is None
        app = root / "host.pyz"
        zipapp.create_archive(here, target=app, filter=lambda f: f.name == "__main__.py")
        assert app.stat().st_size < 32768
        run = lambda *args: subprocess.run([sys.executable, "-IB", str(app), *args],
            cwd=lab, capture_output=True, timeout=16, text=True)
        assert run("--samples", "61").returncode
        result = run("--samples", "4", "--appearance")
        assert result.returncode == 0, result.stderr
        data = [json.loads(v) for v in result.stdout.splitlines()]
        assert len(data) == 4
        for n, row in enumerate(data):
            assert row["schema"] == 1 and row["sample"] == n
            assert row["platform"] in ("linux", "wsl")
            assert row["theme"] in ("system", "unknown", "dark", "light")
            assert row["memoryTotal"] > 0 and row["diskAvailable"] >= 0
            assert row["logical"] >= 1
            assert row["cpuBusyPercent"] is None or 0 <= row["cpuBusyPercent"] <= 100
            assert set(k for k, v in row.items() if isinstance(v, str)) == {"platform", "theme"}
        # Exercise a separate non-interactive session without a desktop bus or login hooks.
        quiet = subprocess.run([sys.executable, "-IB", str(app), "--samples", "2", "--appearance"],
            cwd=lab, env={"LANG":"C"}, start_new_session=True, timeout=8,
            stdin=subprocess.DEVNULL, capture_output=True, text=True, check=True)
        assert [json.loads(v)["theme"] for v in quiet.stdout.splitlines()] == ["unknown", "unknown"]
        print("Linux package bytes", app.stat().st_size, "samples", len(data),
              {k: data[-1][k] for k in ("platform", "theme", "elapsedMs", "samplerCpuMs", "samplerPeakBytes")})
    else:
        print("Simulated inputs only. Use Linux without root for native collection.")
print("CPU reset, guest accounting, memory gaps, cgroup bounds, appearance and missing bus passed.")
