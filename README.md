# Paintbrush

An esoteric programming language whose source code is surrealist pixel art.
You are not meant to be able to read it. Every picture here is a working program,
and all thirty-two print the same greeting.

### Surreal

| | | |
|---|---|---|
| **Chequered plain**<br>![An apparition over a chequered plain](docs/layouts/plain.png) | **Still water**<br>![A lake reflecting an apparition](docs/layouts/lake.png) | **Floating isles**<br>![Islands adrift](docs/layouts/isles.png) |
| **Triptych**<br>![Three arched windows](docs/layouts/triptych.png) | | |

### Pagan and Celtic

| | | |
|---|---|---|
| **Henge**<br>![Carved stones beside the tree of life](docs/layouts/henge.png) | **Wheel of the year**<br>![Moon phases circling a sacred sign](docs/layouts/wheel.png) | **Barrow passage**<br>![Stone arches leading inward](docs/layouts/passage.png) |
| **Sacred grove**<br>![Two great trees over standing stones](docs/layouts/grove.png) | | |

### Countryside

| | | |
|---|---|---|
| **Mountains**<br>![Snowy ranges and firs](docs/layouts/mountains.png) | **Desert**<br>![Dunes, pyramids and cacti](docs/layouts/desert.png) | **Ocean**<br>![A small boat on rolling waves](docs/layouts/ocean.png) |
| **Forest**<br>![A path among firs](docs/layouts/forest.png) | **Cosmos**<br>![A ringed planet and a comet](docs/layouts/cosmos.png) | **City**<br>![Leaning towers of lit windows](docs/layouts/city.png) |

### Blocky, inspired by Minecraft

| | | |
|---|---|---|
| **Overworld**<br>![Blocky hills, trees and a sheep](docs/layouts/overworld.png) | **Mineshaft**<br>![Torchlit tunnels, ore and lava](docs/layouts/mineshaft.png) | **Netherworld**<br>![A violet portal above a sea of lava](docs/layouts/netherworld.png) |
| **Voidlands**<br>![Pale islands under a square eclipse](docs/layouts/voidlands.png) | | |

### Deep sea

| | | |
|---|---|---|
| **Reef**<br>![Coral in clear shallows, with light falling through](docs/layouts/reef.png) | **Wreck**<br>![A sunken hull with its lamps still lit](docs/layouts/wreck.png) | **Trench**<br>![Vents breathing light over a black floor](docs/layouts/trench.png) |
| **Kelp**<br>![A kelp forest under a bright surface](docs/layouts/kelp.png) | | |

### Frozen north

| | | |
|---|---|---|
| **Aurora**<br>![Curtains of aurora over a snowy valley](docs/layouts/aurora.png) | **Blizzard**<br>![A white-out with one lit cabin](docs/layouts/blizzard.png) | **Frozen**<br>![A frozen lake, cracked beneath the moon](docs/layouts/frozen.png) |
| **Drift**<br>![Ice spires on wind-combed snow](docs/layouts/drift.png) | **Pack**<br>![A wolf pack on the snow under an aurora](docs/layouts/pack.png) | |

### Gothic

| | | |
|---|---|---|
| **Cathedral**<br>![A rose window and lancets of glass](docs/layouts/cathedral.png) | **Gargoyles**<br>![Gargoyles on a battlemented parapet](docs/layouts/gargoyles.png) | **Crypt**<br>![Vaulted ribs and candles, seen end on](docs/layouts/crypt.png) |
| **Vigil**<br>![A stone wall, a lit window and a row of candles](docs/layouts/vigil.png) | **Howl**<br>![Werewolves howling at a full moon above a parapet](docs/layouts/howl.png) | |

Underneath, Paintbrush has typed C semantics (pointers, structs, unions,
function pointers, `switch`, `goto`, C FFI) and compiles through C11 to a
native binary.

## How a painting is a program

1. The square is a grid of 5×5 cells that touch edge to edge.
2. Cells are read left to right, top to bottom, wrapping like text.
3. Each cell uses two colours. The **pattern** they make is the token. Every
   instruction, name and piece of data is a pattern, and they all look alike.
4. The colours mean nothing, so they are free to be a picture.
5. An end pattern finishes the program. It then wraps round and repeats until
   the square is full.

By default each program dreams its own scene in one of the first eighteen layouts.
The other twelve are chosen with `--layout`. Each layout belongs to one theme and
draws only on that theme's components:

| Theme | Components |
|---|---|
| Surreal | weeping eye, melting clock, drifting fish, doorways, stairs, orbs |
| Pagan and Celtic | triskele, triple moon, antlered god, ogham stones, tree of life, knotwork |
| Countryside | sun and moon, birds, mountains, firs, cacti, boats, planets, towers |
| Blocky | cubes, ore, lava, portals, square suns and sheep |
| Deep sea | coral, sunken hulls, vents, kelp, sunlight shafts, glowing specks |
| Frozen north | aurora, spruce, a lit cabin, the moon, ice cracks, ice spires, snowfall, wolves |
| Gothic | masonry, rose windows, lancets, candles, gargoyles, parapets, vaulted ribs, werewolves |

Or hide the program in a picture of your own.

## Build

Needs a C++20 compiler, CMake, zlib, and a C11 compiler at run time. Tests also
need Python 3.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The binary is `build/paintbrush`.

## Usage

```sh
paintbrush examples/hello.png --run                 # compile and run
paintbrush examples/hello.png --run --cc clang      # or set PAINTBRUSH_CC
paintbrush examples/hello.png -o hello.c            # emit C
paintbrush examples/hello.pbt --run                 # run text, with line numbers
paintbrush asm examples/hello.pbt -o hello.png      # paint a program
paintbrush asm hello.pbt -o hello.png --seed 7      # dream it differently
paintbrush asm hello.pbt -o hello.png --layout overworld
paintbrush layouts                                  # list the layouts
paintbrush asm hello.pbt -o hello.png --onto art.png --cells 128
paintbrush dis hello.png                            # read a painting
paintbrush zoom hello.png 3 hello_big.png           # enlarge for viewing
paintbrush patterns                                 # list instruction patterns
```

## Writing programs

Write the `.pbt` text form and paint it with `paintbrush asm`:

```text
main
  for let int $i 1 le $i 3 preinc $i
    println $i
  end
end
```

`--onto` takes any square PNG and paints the program with its colours. `--cells`
sets the smallest canvas side in cells (default 64, so 320 pixels); more cells
keep more detail. Save and share canvases losslessly at their original size:
resizing or JPEG compression destroys the program.

See [the language reference](docs/language.md).

## Examples

| Canvas | Does |
|---|---|
| `hello.png` | says hello |
| `fizzbuzz.png` | FizzBuzz |
| `factorial.png` | factorials up to 20 |
| `primes.png` | a sieve |
| `cat.png` | copies input to output |
| `donut_engine.png` | a spinning, lit torus |
| `brainfuck.png` | a Brainfuck interpreter, reading its program from standard input |
| `life.png` | Conway's Game of Life on a torus |
| `mandelbrot.png` | the Mandelbrot set, drawn as text |
| `qsort.png` | sorts numbers with C's `qsort`, calling a Paintbrush comparator |
| `csv_summary.png` | summarises `name,score` records from standard input |
| `maze.png` | carves a maze with a seeded generator, then solves it |

### Donut engine

`examples/donut_engine.png` computes 60 frames of a torus in single precision
and streams the same vertex protocol as the other languages' engines; its first
two frames are byte-identical to the canonical stream. `host/donut_host.c`
draws it with SDL2:

```sh
cc -std=c99 -O2 host/donut_host.c $(sdl2-config --cflags --libs) -lm -o build/donut_host
build/paintbrush examples/donut_engine.png --run | build/donut_host
```

## Test

```sh
ctest --test-dir build --output-on-failure
python3 scripts/check_capabilities.py --language paintbrush --require-complete
```

`capabilities.json` is the matrix shared with
[plainspeak](https://github.com/ewanc26/plainspeak),
[numlang](https://github.com/ewanc26/numlang),
[selenium](https://github.com/ewanc26/selenium) and
[sigi](https://github.com/ewanc26/sigi). Every in-scope row is implemented for
Paintbrush, each backed by a differential test against equivalent C. The
preprocessor, concurrency and wider C library rows are out of scope.

## Support

If you find this project useful, consider supporting its development:

[![Ko-fi](https://img.shields.io/badge/Ko--fi-F16061?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/ewancroft)
[![GitHub Sponsors](https://img.shields.io/badge/GitHub%20Sponsors-30363D?style=for-the-badge&logo=github&logoColor=white)](https://github.com/sponsors/ewanc26)

Interactive terminal runs show this link at most once every 180 days. Set `PAINTBRUSH_NO_SUPPORT_NOTICE=1` to turn it off.

The blocky layouts are original artwork inspired by Minecraft and use none of its
assets. Paintbrush is not affiliated with or endorsed by Mojang or Microsoft.

## Roadmap

Paintbrush is growing towards the capabilities of C99 to C23, scored feature by
feature in [the compatibility table](docs/c-compatibility.md).

## Licence

[AGPL-3.0](LICENSE).
