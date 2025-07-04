import csv
import random
import subprocess
import unittest
from pathlib import Path
from statistics import median


def run(raw, *settings):
    job = subprocess.run(
        ["./sliding-median", *map(str, settings)],
        input=raw,
        text=True,
        capture_output=True,
        check=True,
    )
    return list(csv.DictReader(job.stdout.splitlines()))


class Detector(unittest.TestCase):
    def test_pump(self):
        rows = run(Path("pump.csv").read_text())
        self.assertEqual(len(rows), 31)
        observations = {int(r["ms"]): r for r in rows}
        self.assertEqual(observations[700]["filtered"], "320")
        self.assertEqual(observations[1800]["filtered"], "511")
        self.assertEqual(
            [r["ms"] for r in rows if r["event"] == "step"], ["1000", "1100", "1200"]
        )
        self.assertEqual(
            [r["ms"] for r in rows if r["event"] == "unresolved"], ["2100", "5500"]
        )
        self.assertTrue(
            all(r["filtered"] == r["raw"] for r in rows if r["event"] != "spike")
        )

    def test_exact_median_and_mad(self):
        rng = random.Random(236)
        for width in [3, 5, 7, 31, 255]:
            xs = rng.choices([0, 1, 2, 65534, 65535], k=300) + [
                rng.randrange(65536) for _ in range(500)
            ]
            log = "ms,value\n" + "\n".join(f"{i},{x}" for i, x in enumerate(xs))
            rows = run(log, width, 65535, 1, 3, 100)
            self.assertEqual(len(rows), len(xs))
            for i in range(width, len(rows)):
                previous = xs[i - width : i]
                center = median(previous)
                self.assertEqual(int(rows[i]["baseline"]), center)
                self.assertEqual(
                    int(rows[i]["mad"]), median(abs(v - center) for v in previous)
                )

    def test_pending_decisions(self):
        # 40 is at the threshold. 41 and 42 exceed it. The next reading
        # returns to baseline, so both pending decisions become spikes.
        source = [30, 30, 30, 40, 41, 42, 30, 41, 42, 43, 42, 0, 65535]
        log = "ms,value\n" + "\n".join(f"{i},{x}" for i, x in enumerate(source))
        rows = run(log, 3, 10, 2, 3, 1)
        self.assertEqual(
            [r["event"] for r in rows[3:]],
            [
                "stable",
                "spike",
                "spike",
                "stable",
                "step",
                "step",
                "step",
                "stable",
                "spike",
                "unresolved",
            ],
        )
        self.assertEqual(rows[10]["baseline"], "42")
        self.assertEqual([int(r["raw"]) for r in rows], source)

    def test_invalid(self):
        for log in ["0,1\n0,2", "2,1.3", "-1,2", "3,65536", "1,-1", "0,3,"]:
            job = subprocess.run(
                ["./sliding-median"],
                input="ms,value\n" + log,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(job.returncode, 2)
        for settings in [
            (4, 1, 2, 3, 5),
            (5, 1, 2, 1, 5),
            (7, 1, 2, 8, 2),
            (5, 0, 2, 3, 5),
        ]:
            job = subprocess.run(
                ["./sliding-median", *map(str, settings)],
                input="ms,value\n0,2",
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(job.returncode, 2)


if __name__ == "__main__":
    unittest.main()
