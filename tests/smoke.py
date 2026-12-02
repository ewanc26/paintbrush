#!/usr/bin/env python3
"""CLI, canvas-format and diagnostic tests. Usage: tests/smoke.py PAINTBRUSH"""

import itertools
import re
import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
BINARY = str(pathlib.Path(sys.argv[1]).resolve())
CELL = 5
NOP, EOF = "nop", "eof"
INK, GROUND = 0xC0A0E0, 0x301848
failures = 0


def run(*args, stdin=b""):
    return subprocess.run([BINARY, *map(str, args)], input=stdin, capture_output=True, timeout=60)


def check(name, condition, detail=b""):
    global failures
    if not condition:
        failures += 1
        print(f"FAIL {name} {detail!r}")


def patterns():
    """Instruction name -> 24-bit pattern, as the compiler reports them."""
    rows = run("patterns").stdout.decode().splitlines()
    return {name: int(value, 16) for name, value in (row.split() for row in rows)}


def png(path, width, rows, colour=2, depth=8, filters=None, extra=()):
    """Writes a PNG from raw scanlines, applying the requested row filters."""
    bpp = {2: 3, 6: 4, 3: 1}[colour]
    raw, previous = b"", bytes(len(rows[0]))
    for y, row in enumerate(rows):
        kind = filters[y % len(filters)] if filters else 0
        out = bytearray()
        for i, value in enumerate(row):
            a = row[i - bpp] if i >= bpp else 0
            b = previous[i]
            c = previous[i - bpp] if i >= bpp else 0
            p = a + b - c
            paeth = min((a, b, c), key=lambda v: abs(p - v))
            predicted = (0, a, b, (a + b) // 2, paeth)[kind]
            out.append((value - predicted) & 255)
        raw += bytes([kind]) + out
        previous = row

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    body = chunk(b"IHDR", struct.pack(">IIBBBBB", width, len(rows), depth, colour, 0, 0, 0))
    for kind, data in extra:
        body += chunk(kind, data)
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n" + body + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")
    )


def cell(token, table, ink=INK, ground=GROUND):
    """25 pixels: token is nop, an instruction name, a raw pattern, or a pixel list."""
    if isinstance(token, list):
        return list(token)
    pattern = token if isinstance(token, int) else 0 if token == NOP else table[token]
    return [ink if (pattern << 1) >> i & 1 else ground for i in range(25)]


def canvas(path, side, tokens, table, ink=INK, ground=GROUND, **kwargs):
    """Paints side x side cells, padding with nop."""
    cells = [cell(t, table, ink, ground) for t in tokens]
    cells += [cell(NOP, table, ink, ground)] * (side * side - len(cells))
    rows = [
        b"".join(
            p.to_bytes(3, "big")
            for c in cells[row * side : (row + 1) * side]
            for p in c[y * 5 : y * 5 + 5]
        )
        for row in range(side)
        for y in range(5)
    ]
    png(path, side * CELL, rows, **kwargs)


def main():
    table = patterns()
    distances = [
        min(bin(a ^ b).count("1"), 25 - bin(a ^ b).count("1"))
        for a, b in itertools.combinations(table.values(), 2)
    ]
    check("patterns stay apart", len(table) > 100 and min(distances) >= 5)
    with tempfile.TemporaryDirectory() as directory:
        tmp = pathlib.Path(directory)
        image, text = tmp / "p.png", tmp / "p.pbt"
        program = ["main", "println", "lit", 7, "end", "eof"]

        def paint(side, tokens, **kwargs):
            canvas(image, side, tokens, table, **kwargs)

        def prints_seven(name):
            result = run(image, "--run")
            check(name, result.stdout == b"7\n", result.stderr)

        def rejects(name, expected):
            result = run(image, "--run")
            check(name, result.returncode == 1 and expected in result.stderr, result.stderr)

        for kind in range(5):
            paint(3, program, filters=[kind])
            prints_seven(f"png filter {kind}")

        paint(4, [NOP, NOP, *program])
        prints_seven("nop is skipped")
        junk = [0x123456 if i % 2 else 0x654321 for i in range(25)]
        paint(4, [*program, junk, "main"])
        prints_seven("paint after eof is ignored")
        paint(3, program, ink=0x334455, ground=0x334456)
        prints_seven("any two colours")
        paint(3, program, ink=GROUND, ground=INK)
        prints_seven("swapped colours")
        # Every cell in its own colours, data included.
        mixed = [cell(t, table, 0x100000 + i * 999, 0x00F000 + i) for i, t in enumerate(program)]
        paint(3, mixed)
        prints_seven("colour is free in every cell")

        # RGBA, then indexed
        paint(3, program)
        stride = 3 * 15 + 1
        flat = zlib.decompress(image.read_bytes()[41:-16])
        pixels = [
            [flat[y * stride + 1 + x * 3 : y * stride + 4 + x * 3] for x in range(15)]
            for y in range(15)
        ]
        png(image, 15, [b"".join(p + b"\xff" for p in row) for row in pixels], colour=6)
        prints_seven("rgba")
        colours = sorted({p for row in pixels for p in row})
        rows = [bytes(colours.index(p) for p in row) for row in pixels]
        png(image, 15, rows, colour=3, extra=[(b"PLTE", b"".join(colours))])
        prints_seven("indexed")

        png(image, 10, [bytes(30)] * 5)
        rejects("non-square", b"must be square")
        png(image, 8, [bytes(24)] * 8)
        rejects("not whole cells", b"multiple of 5")
        image.write_bytes(b"main end")
        rejects("not a png", b"not a PNG")
        paint(3, program)
        image.write_bytes(image.read_bytes()[:40])
        rejects("truncated", b"truncated")

        for index in range(25):
            for name in ("main", "println", "end"):
                pixels = cell(name, table)
                pixels[index] = GROUND if pixels[index] == INK else INK
                paint(3, [pixels, *program[1:]])
                rejects(f"one-pixel slip in {name} at {index}", b"cell (0,0) at pixel (0,0)")
        three = cell("lit", table)
        three[0], three[1] = 0xFF0000, 0x00FF00
        paint(3, ["main", "println", three])
        rejects("three colours", b"cell (2,0) at pixel (10,0): a cell uses two colours")
        paint(3, ["main", table["end"] ^ 1])
        rejects("damaged pattern", b"close to 'end'")
        paint(3, ["main", "println", 0x000007, "end", "eof"])
        rejects("undeclared name", b"cell (2,0) at pixel (10,0): name #000007")
        paint(2, ["main", "end"])
        rejects("missing eof", b"without eof")
        paint(2, ["main", "print", "str", 0xFFFFFF])
        rejects("oversized literal", b"runs off the canvas")
        paint(1, ["eof"])
        rejects("no main", b"no main")
        paint(40, ["main", "println", *["neg"] * 1500, "end", "eof"])
        rejects("deep nesting", b"too deeply")

        for source, expected in [
            ('main println num_here end', b"unknown word"),
            ('main println "open end', b"unterminated"),
            ('main #000000 end', b"too close"),
        ]:
            text.write_text(source)
            result = run("asm", text, "-o", image)
            check("assembler diagnostic", expected in result.stderr, result.stderr)

        for source, expected in [
            ('extern "../x.c" int $f "f" end main end', b"relative .c path"),
            ('extern "a.h" int $f "f();x" end main end', b"identifier"),
            ("main println end end", b"cannot appear"),
            ("func int add end main end", b"expected a name"),
        ]:
            text.write_text(source)
            run("asm", text, "-o", image)
            rejects(f"diagnostic: {source}", expected)

        # Every canvas survives disassembly and reassembly unchanged.
        for original in sorted((ROOT / "examples").glob("*.png")) + sorted(
            (ROOT / "tests" / "differential").glob("*.png")
        ):
            first = run("dis", original)
            text.write_bytes(first.stdout)
            run("asm", text, "-o", image)
            second = run("dis", image)
            check(f"round trip {original.name}", first.returncode == 0 and first.stdout == second.stdout)

        # A C prototype may name a type declared before it.
        (tmp / "pair.c").write_text(
            "struct c_000001 { int c_000002; };\n"
            "int first(struct c_000001 p) { return p.c_000002; }\n"
        )
        text.write_text(
            'struct #000001 field int #000002 end\n'
            'extern "pair.c" int $first "first" structt #000001 end\n'
            'main var structt #000001 $p set member #000002 $p 9 println call $first $p end end'
        )
        run("asm", text, "-o", image)
        result = run(image, "--run")
        check("ffi struct", result.stdout == b"9\n", result.stderr)

        # Paint changes with the seed or a supplied picture; meaning does not.
        source = ROOT / "examples" / "fizzbuzz.pbt"
        other = tmp / "other.png"
        run("asm", source, "-o", image, "--seed", 1)
        run("asm", source, "-o", other, "--seed", 2)
        check("seeds repaint", image.read_bytes() != other.read_bytes())
        meaning = run("dis", image).stdout
        check("seeds keep meaning", meaning and meaning == run("dis", other).stdout)
        picture = tmp / "picture.png"
        png(picture, 7, [bytes(range(y, y + 21)) for y in range(7)])
        result = run("asm", source, "-o", other, "--onto", picture, "--cells", 12)
        check("onto a picture", run("dis", other).stdout == meaning, result.stderr)
        paintings = set()
        layouts = run("layouts").stdout.decode().split()
        for layout in layouts:
            result = run("asm", source, "-o", other, "--layout", layout, "--seed", 1)
            check(f"layout {layout}", run("dis", other).stdout == meaning, result.stderr)
            paintings.add(other.read_bytes())
        check("layouts differ", len(paintings) == len(layouts) == 32)
        check("bad layout", b"unknown layout" in run("asm", source, "-o", other, "--layout", "x").stderr)
        check("bad option", run("asm", source, "-o", other, "--cells", "x").returncode == 1)

        # C's complaints come back in Paintbrush terms, from either kind of source.
        wrong = 'main\n  let int $n 1\n  println deref $n\nend\n'
        text.write_text(wrong)
        result = run(text, "--run")
        check("text type error", f"{text}:3: ".encode() in result.stderr and not re.search(rb"\bc_[0-9A-F]{6}\b", result.stderr), result.stderr)
        run("asm", text, "-o", image)
        result = run(image, "--run")
        check("canvas type error", b": cell (" in result.stderr and not re.search(rb"\bc_[0-9A-F]{6}\b", result.stderr), result.stderr)
        for source, expected in [
            ("main println $ghost end", b":1: name $ghost"),
            ("func int $f return 1 end\nmain let ptr int $p $f end", b":2: "),
            ("main\n call $nothing end end\nfunc void $other end", b":2: "),
        ]:
            text.write_text(source)
            result = run(text, "--run")
            check(f"diagnostic {source!r}", result.returncode == 1 and expected in result.stderr, result.stderr)
        text.write_text("var restrict int $x\nmain end")
        result = run(text, "--run")
        check("restrict on a non-pointer", result.returncode == 1 and b"restrict applies to pointers" in result.stderr, result.stderr)
        text.write_text('static_assert eq 1 2 "one is not two"\nmain end')
        result = run(text, "--run")
        check("failed static_assert", result.returncode == 1 and b":1: " in result.stderr and b"one is not two" in result.stderr, result.stderr)
        text.write_text("func int $f param int $x\n  var valist $ap\n  vastart $ap\n  return $x\nend\nmain end")
        result = run(text, "--run")
        check("vastart outside variadic", result.returncode == 1 and b"only valid in a variadic" in result.stderr, result.stderr)
        # Imports: a cycle is an error, and so is a module with its own main.
        first, second = tmp / "first.pbt", tmp / "second.pbt"
        first.write_text('import "second.pbt"\nmain end')
        second.write_text('import "first.pbt"')
        result = run(first, "--run")
        check("import cycle", result.returncode == 1 and b"import cycle" in result.stderr, result.stderr)
        second.write_text("main end")
        result = run(first, "--run")
        check("module with main", result.returncode == 1 and b"may not have a main" in result.stderr, result.stderr)
        text.write_text("let auto $x 3\nmain end")
        result = run(text, "--run")
        check("auto at file scope", result.returncode == 1 and b"only valid for a let at block scope" in result.stderr, result.stderr)
        text.write_text('main println "direct" end')
        check("run text directly", run(text, "--run").stdout == b"direct\n")

        small = ROOT / "examples" / "hello.png"
        zoomed = tmp / "zoom.png"
        check("zoom", run("zoom", small, 4, zoomed).returncode == 0)
        check("usage", run().returncode == 2)

        c_file = tmp / "out.c"
        check("emit C", run(small, "-o", c_file).returncode == 0 and "int main" in c_file.read_text())

        cat = run(ROOT / "examples" / "cat.png", "--run", stdin=b"pixels\n")
        check("cat", cat.stdout == b"pixels\n", cat.stderr)
        for name in ("hello", "fizzbuzz", "factorial", "primes"):
            check(f"example {name}", run(ROOT / "examples" / f"{name}.png", "--run").returncode == 0)

        # Larger programs, run from their paintings. Those that read input get fixed input.
        def example(name, stdin=b""):
            result = run(ROOT / "examples" / f"{name}.png", "--run", stdin=stdin)
            check(f"example {name}", result.returncode == 0, result.stderr)
            return result.stdout.decode(errors="replace").splitlines()

        hello_world = b"++++++++[>++++[>++>+++>+++>+<<<<-]>+>+>->>+[<]<-]>>.>---.+++++++..+++.>>.<-.<.+++.------.--------.>>+.>++."
        check("example brainfuck", example("brainfuck", hello_world) == ["Hello World!"])
        ordered = example("qsort", b"7\n42 -3 17 9 9 100 0\n")
        check("example qsort", ordered == ["sorted:", " -3 0 9 9 17 42 100"], ordered)
        summary = example("csv_summary", b"ada,91\ngrace,88\nlinus,95\nken,70\nmargaret,100\nedsger,64")
        check("example csv_summary", summary == ["records: 6", "total: 508", "average: 84", "best: margaret (100)"], summary)
        life = example("life")
        check("example life", [line for line in life if line.startswith("generation")] == [f"generation {g}" for g in range(4)])
        check("example life grid", len(life) == 4 * 17 and all(len(row) == 16 for row in life if "." in row or "#" in row))
        mandelbrot = example("mandelbrot")
        check("example mandelbrot", len(mandelbrot) == 24 and all(len(row) == 64 for row in mandelbrot))
        maze = example("maze")
        check("example maze", len(maze) == 19 and all(len(row) == 31 for row in maze) and maze[1][1] == "*" and maze[17][29] == "*")

    if failures:
        sys.exit(f"{failures} smoke test(s) failed")
    print("smoke tests passed")


if __name__ == "__main__":
    main()
