#!/usr/bin/env python3
"""Cross-language parity gate for the donut engine.

examples/donut_engine.png must stream exactly what the other languages' engines
stream: doughnut.c's vertex protocol. The vendored fixture
tests/fixtures/donut_canonical_v2_2f.txt holds the canonical first two frames,
so neither a sibling repository nor SDL2 is needed.

Protocol per frame: "F", then for each of 1500 vertices (i*30+j, i in 0..49,
j in 0..29) four lines px py z intensity, then "S".

Usage: python3 scripts/check_donut_canonical.py [PAINTBRUSH]
"""

import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ENGINE = ROOT / "examples" / "donut_engine.png"
FIXTURE = ROOT / "tests" / "fixtures" / "donut_canonical_v2_2f.txt"


def main() -> int:
    binary = sys.argv[1] if len(sys.argv) > 1 else str(ROOT / "build" / "paintbrush")
    run = subprocess.run(
        [str(pathlib.Path(binary).resolve()), str(ENGINE), "--run"],
        capture_output=True,
        timeout=120,
    )
    if run.returncode != 0:
        print(run.stderr.decode(errors="replace"), file=sys.stderr)
        return 1
    want = FIXTURE.read_bytes()
    got = run.stdout[: len(want)]
    if got != want:
        pairs = zip(got.splitlines(), want.splitlines())
        line = next((i for i, (a, b) in enumerate(pairs, 1) if a != b), "end")
        print(f"FAIL: donut stream differs from the canonical at line {line}", file=sys.stderr)
        return 1
    frames = run.stdout.splitlines().count(b"S")
    if frames != 60:
        print(f"FAIL: expected 60 frames, got {frames}", file=sys.stderr)
        return 1
    print("donut canonical parity OK: first 2 of 60 frames byte-identical")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
