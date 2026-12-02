#!/usr/bin/env python3
"""Differential tests: Paintbrush canvases versus equivalent C programs.

Usage: scripts/run_differential_tests.py [--binary PAINTBRUSH] [--cc CC] [--update]

Each NAME.png has a NAME.c expressing the same operations, and optionally a
NAME.stdin. Both programs must produce identical stdout and exit codes. Each
canvas must also match its NAME.pbt authoring source; --update repaints them.
"""

import argparse
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
HERE = ROOT / "tests" / "differential"
# compat/ holds the C11 <threads.h> used on every platform, so results match across systems.
C_FLAGS = ["-std=c2x", "-w", "-ffp-contract=off", "-I", str(ROOT / "compat")]


def run(command, stdin=b""):
    return subprocess.run(command, input=stdin, capture_output=True, timeout=120)


def check_canvases(binary: str, tmp: pathlib.Path, update: bool) -> int:
    """Every committed .png under tests and examples matches its .pbt."""
    stale = 0
    for source in sorted([*HERE.glob("*.pbt"), *(ROOT / "examples").glob("*.pbt")]):
        canvas = source.with_suffix(".png")
        target = canvas if update else tmp / "canvas.png"
        # Test canvases stay as small as possible; examples get a full painting.
        size = ["--cells", "1"] if source.parent == HERE else []
        built = run([binary, "asm", str(source), "-o", str(target), *size])
        if built.returncode != 0:
            print(f"FAIL {source.name}: {built.stderr.decode(errors='replace').strip()}")
            stale += 1
        elif not update:
            # Compare decoded programs: zlib builds may compress differently.
            fresh = run([binary, "dis", str(target)])
            kept = run([binary, "dis", str(canvas)])
            if kept.returncode != 0 or kept.stdout != fresh.stdout:
                print(f"FAIL {canvas.name}: out of date (run with --update)")
                stale += 1
    return stale


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", default=str(ROOT / "build" / "paintbrush"))
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--update", action="store_true", help="repaint committed canvases")
    args = parser.parse_args()
    binary = str(pathlib.Path(args.binary).resolve())

    passed = failed = 0
    with tempfile.TemporaryDirectory() as directory:
        tmp = pathlib.Path(directory)
        failed += check_canvases(binary, tmp, args.update)
        sources = sorted(HERE.glob("*.pbt"))
        if not sources:
            sys.exit("no differential cases found")
        for source in sources:
            name = source.stem
            stdin_file = source.with_suffix(".stdin")
            stdin = stdin_file.read_bytes() if stdin_file.exists() else b""
            reference = tmp / name
            built = run(
                [args.cc, *C_FLAGS, str(source.with_suffix(".c")), "-lm", "-o", str(reference)]
            )
            if built.returncode != 0:
                print(f"FAIL {name}: C reference did not build\n{built.stderr.decode()}")
                failed += 1
                continue
            want = run([str(reference)], stdin)
            got = run([binary, str(source.with_suffix(".png")), "--run", "--cc", args.cc], stdin)
            if (got.stdout, got.returncode) != (want.stdout, want.returncode):
                print(f"FAIL {name}: stdout or exit code differs")
                print(f"  paintbrush: {got.returncode} {got.stdout!r}")
                print(f"  {got.stderr.decode(errors='replace').strip()}")
                print(f"  C:          {want.returncode} {want.stdout!r}")
                failed += 1
            else:
                print(f"PASS {name}")
                passed += 1
    print(f"{passed} passed, {failed} failed")
    if failed:
        sys.exit(1)


if __name__ == "__main__":
    main()
