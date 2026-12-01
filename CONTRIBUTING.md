# Contributing to Paintbrush

## Project context

- Implementation language: C++20
- Compiler output: generated C; `--run` invokes a host C compiler
- Default branch: `main`

## Development setup

A C++20 compiler, CMake, zlib, Python 3 and a C11 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Working rules

- Add a differential test (`.pbt`, `.png` and `.c`) when changing the language,
  and run `python3 scripts/run_differential_tests.py --update` to repaint.
- Append new instructions in `scripts/gen_opcodes.py` and run it. Inserting or
  reordering can move patterns, which breaks existing programs.
- After changing the painter, repaint, regenerate `docs/layouts` with
  `paintbrush asm examples/hello.pbt --layout NAME`, and look at the results.
- Keep the language reference and capability matrix aligned with behaviour.
- When a feature lands, update `tests/conformance/c99-c23.json` and run
  `scripts/check_c_conformance.py --update`.
- Keep changes focused and use a feature branch and pull request.
- Do not commit generated build directories or compiler outputs.
