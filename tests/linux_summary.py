"""Exercise the actual dashboard shell probe with fake /proc and ps."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


def script():
    header = Path(__file__).resolve().parents[1] / "src" / "telemetry.hpp"
    block = header.read_text(encoding="utf-8").split("summaryProbe[]=", 1)[1].split("inline J guestSummary", 1)[0]
    return "".join(re.findall('L"([^"]*)"', block))


class Summary(unittest.TestCase):
    def run_probe(self, ps):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "net").mkdir()
            (root / "net/dev").write_text("eth0: 12 0 0 0 0 0 0 0 25\n")
            (root / "uptime").write_text("104.20 244.70\n")
            for pid in (1, 25):
                (root / str(pid)).mkdir()
                (root / str(pid) / "stat").write_text(
                    f"{pid} (a name ) with spaces) S " + "0 " * 20 + f"{pid * 256} 11 22 33\n"
                )
            (root / "ps").write_text(ps)
            source = script().replace("/usr/bin/ps", "/bin/sh ./ps").replace("/proc/", "./")
            self.assertNotIn("/proc/", source)
            return subprocess.run(
                ["/bin/sh", "-c", source], cwd=work, text=True, capture_output=True,
                timeout=5, check=True
            ).stdout.splitlines()

    def test_normal(self):
        data = self.run_probe("test \"$LC_ALL\" = C || exit 1\n"
                              "test \"$2\" = rss=,pcpu=,comm= || exit 1\n"
                              "echo ' 3000 4.0 Test app'\n")
        self.assertEqual(data, [" 3000 4.0 Test app", "::system::",
                                "eth0: 12 0 0 0 0 0 0 0 25", "104.20 244.70"])

    def test_no_gnu_ps(self):
        self.assertEqual(self.run_probe("exit 1\n")[:4], ["::pages::", "256", "6400", "::system::"])

    def test_no_other_inputs(self):
        self.assertTrue(script().startswith("export LC_ALL=C"))
        self.assertNotRegex(script(), r"(?i)systemctl|journalctl|sudo|cgroup|cmdline|environ")


if __name__ == "__main__":
    unittest.main()
