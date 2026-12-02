# The Paintbrush language

## The canvas

- A program is a **square** PNG: 8-bit RGB, 8-bit RGBA or indexed, not
  interlaced, at most 4096 pixels a side. The side is a multiple of 5. Save at
  1:1 scale; enlarged copies made with `paintbrush zoom` are for viewing only.
- The square is a grid of **cells** of 5×5 pixels, with nothing between them.
- Cells are read left to right, **wrapping** onto the next row, like text. One
  cell is one token.
- Fully transparent pixels read as white. Partial transparency is an error.
- Export without colour-profile conversion, which can merge or split colours.

## Cells and patterns

A cell holds at most two colours. Its **pattern** is 24 bits: for each pixel
after the top-left one, in reading order, whether it differs from the top-left
pixel (the first is the lowest bit). Colours carry no meaning.

| Pattern, read as syntax | Meaning |
|---|---|
| zero (a solid cell) | `nop`, skipped |
| one of the [instruction patterns](../src/opcodes.def) | that instruction |
| within 2 pixels of an instruction | an error: a damaged cell |
| anything else | a **name** |

Distance counts differing pixels, treating a pattern and its negative as equal.
Instructions are at least 5 apart. Three colours in a cell is an error. Errors
report the cell and its pixel position.

`eof` and everything after it is free paint. The assembler fills it by wrapping
the program round again. Programs can use any size of square that holds them.

Variables, functions, parameters, fields, tags, type aliases, enum constants and
labels are all just patterns. A name that is used but never declared is
reported.

## Literals

Literals are an instruction cell followed by data cells. A data cell's 24-bit
pattern is its value; any value is allowed.

| Instruction | Data |
|---|---|
| `lit` | one cell: an integer from 0 to 16777215 |
| `chr` | one cell: a byte value from 0 to 255 |
| `wstr` | as `str`, written as a wide string literal `L"..."` (ASCII text in this version) |
| `str` | one cell holding the byte length, then 3 bytes per cell, first byte highest, zero padded |
| `num` | as `str`; the bytes spell a C numeric literal such as `0x1F`, `2.5f` or `10ULL` |

## Painting

Each cell's two colours are the average of the source picture under its two sets
of pixels, pushed apart where the picture is flat. The source is a generated
scene, seeded from the program (`--seed` varies it), or the `--onto` picture.
`--layout` fixes the scene's arrangement (`paintbrush layouts` lists them). A
layout draws components from its own theme only. A seed chooses among the first
eighteen layouts, so the newer ones need `--layout`.

| Theme | Layouts |
|---|---|
| Surreal | `plain`, `lake`, `isles`, `triptych` |
| Pagan and Celtic | `henge`, `wheel`, `passage`, `grove` |
| Countryside | `mountains`, `desert`, `ocean`, `forest`, `cosmos`, `city` |
| Blocky | `overworld`, `mineshaft`, `netherworld`, `voidlands` |
| Deep sea | `reef`, `wreck`, `trench`, `kelp` |
| Frozen north | `aurora`, `blizzard`, `frozen`, `drift`, `pack` |
| Gothic | `cathedral`, `gargoyles`, `crypt`, `vigil`, `howl` |

Repainting never changes what a program does.

## Authoring text (`.pbt`)

`paintbrush asm` paints a canvas from text; `paintbrush dis` reads it back. One
word is one cell (literals expand to several). `;` starts a comment.

- instructions are written by mnemonic;
- `$anything` is a name, given a stable pattern; `#XXXXXX` chooses one exactly;
- `42`, `0x2A`, `1e3`, `"text\n"` and `'c'` are literals, with C escapes.

`dis` shows names as `#XXXXXX`: the picture holds no spellings.

## Grammar

Everything is prefix notation: an instruction comes before its operands, and
`end` closes any list whose length is not fixed. Below, `*` means "repeated" and
`[x]` means optional.

### Top level

```text
main stmt* end                                   exactly one
[inline] [noreturn] func TYPE NAME (param TYPE NAME)* [variadic] stmt* end
                                                 variadic: ... after the named parameters; extern accepts variadic too
                                                 inline: static inline; noreturn: _Noreturn
extern "header" TYPE NAME "symbol" TYPE* end
struct NAME (field TYPE NAME [bits N])* end   bits N: a bit-field of N bits

A bit-field must be cast before `print`, as in `println cast int member f`:
C's `_Generic` does not apply integer promotion to bit-fields, so printing one
is rejected rather than printed incorrectly.
union  NAME (field TYPE NAME)* end
enum   NAME (NAME [set EXPR])* end
typedef TYPE NAME
static_assert EXPR "message"                  checked at build time
[attribute "NAME"] [alignas N] [static] var TYPE NAME   zero initialised; attribute writes [[NAME]] (C23)
[alignas N] [static] let TYPE NAME INIT     TYPE may be auto (C23), block scope only
```

Programs are compiled as C23 (`-std=c2x`), so C23 facilities are available.

`directive "TEXT"` copies raw C preprocessor text into the output, at file or
block scope. The compiler runs in the canvas's directory, so `#embed` and FFI
source paths are relative to the canvas. It lets a program use `#define` and other directives, and it is
not checked by Paintbrush: a malformed directive is reported by the C compiler.

Functions may call each other in any order. Types must be declared before use.

```text
import "PATH"                    the declarations of another canvas, in this program
```

`import` adds another canvas's types, globals, functions and prototypes to this
one, so the two compile as one C translation unit. Paths are relative to the
importing file. A canvas is imported once however often it is named, a cycle is
an error, and an imported canvas may not have a `main`.

Names are patterns, so a name means the same identifier in every canvas that
uses its pattern. A library and its users must therefore agree on the patterns
of the names they share. FFI `.c` sources declared in a module are resolved from
the module's own directory.

### Types

```text
void bool char schar uchar short ushort int uint long ulong llong ullong
float double ldouble complex (double _Complex)
jmpbuf                              jmp_buf from <setjmp.h>, for setjmp and longjmp
thrdt  mtxt  cndt                   thrd_t, mtx_t and cnd_t from <threads.h>
i8t i16t i32t i64t  u8t u16t u32t u64t   intN_t and uintN_t from <stdint.h>
[threadlocal]                        _Thread_local, on a declaration (C11)
[constexpr]                           constexpr, on a let (C23); the initializer must be constant
bitint EXPR  ubitint EXPR            _BitInt(N) and unsigned _BitInt(N) (C23)
ptr TYPE
array (EXPR | none) TYPE            nest for more dimensions; an EXPR naming a
                                    variable is a variable-length array, left
                                    uninitialized by var, as in C
const TYPE                          "const ptr T" is a constant pointer,
                                    "ptr const T" points at a constant
volatile TYPE                       reads and writes are never elided
atomic TYPE                         _Atomic (C11); single-threaded use only, see concurrency
restrict ptr TYPE                   pointer-only: no other pointer aliases it
structt NAME   uniont NAME   enumt NAME   named NAME
fnptr RETURNTYPE PARAMTYPE* end
```

### Initialisers

```text
EXPR
list ( INIT | dot FIELD INIT | at EXPR INIT )* end
```

### Statements

Declarations, type declarations and any expression are statements, as are:

```text
if EXPR stmt* [else stmt*] end
while EXPR stmt* end
do stmt* end EXPR
for (decl | EXPR | none) (EXPR | none) (EXPR | none) stmt* end
switch EXPR stmt* end        with "case EXPR" and "default" markers; falls through
block stmt* end
break   continue
return (EXPR | none)
label NAME   goto NAME
print EXPR                   no newline
println (EXPR | none)
vastart LIST                   va_start, after the last named parameter
vaend LIST                     va_end
directive "TEXT"               raw C preprocessor text, copied into the C output
exit EXPR
static_assert EXPR "message"  checked at build time, at file or block scope
```

`print` chooses its format from the C type: integers and `bool` in decimal,
`char` as a character, floating point as `%g` (`%Lg` for `ldouble`), strings as
text and other pointers as addresses.

### Expressions

| Form | C |
|---|---|
| `NAME` | variable, enum constant or function |
| `add a b`, `sub`, `mul`, `div`, `mod` | `+ - * / %` |
| `shl shr band bor bxor` | `<< >> & \| ^` |
| `eq ne lt gt le ge land lor` | `== != < > <= >= && \|\|` |
| `neg pos not bnot addr deref` | `- + ! ~ & *` |
| `preinc predec postinc postdec a` | `++ --` |
| `set a b` | `a = b` |
| `opset OP a b` | `a OP= b`, for the arithmetic and bitwise operators |
| `cond c a b` | `c ? a : b` |
| `comma a b` | `a, b` |
| `index a i` | `a[i]` |
| `member FIELD a`, `arrow FIELD p` | `a.f`, `p->f` |
| `cast TYPE a` | `(T)a` |
| `sizeof TYPE`, `sizeofe a` | `sizeof` |
| `alignof TYPE` | `_Alignof(T)` |
| `compound TYPE list ... end` | `(T){ ... }` |
| `generic EXPR (TYPE EXPR)* default EXPR end` | `_Generic(...)` |
| `vaarg LIST TYPE` | `va_arg(LIST, T)` |
| `typeof EXPR` (a type) | `typeof(EXPR)` |
| `nullptr` | `nullptr` (C23) |
| `call NAME a* end` | call by name |
| `callp EXPR a* end` | call through a function pointer |
| `true false null` | |
| `readint`, `readnum` | read a `long long` / `double`; 0 on failure |
| `readchar` | one byte, -1 at end of input |
| `ateof` | nonzero once input has run out or a read failed |

## Calling C

```text
extern "math.h" double $hypot "hypot" double double end
extern "helper.c" double $scale "scalek" double double end
```

A `.h` name is included as a system header. A relative `.c` path is declared
with the given prototype, then compiled and linked from the image's directory by
`--run`. With `-o`, link it yourself. Link support beyond the C library and
`libm` is not provided.

## Semantics and errors

Paintbrush has C11's semantics, including its undefined behaviour: array
accesses, pointers, signed overflow and division by zero are not checked.
`opset`, evaluation order and conversions behave as the generated C does.

The compiler reports malformed canvases and syntax with cell and pixel positions.
It checks that every name is declared somewhere and leaves types and scoping to
the C compiler, whose errors are translated back to cells and `#XXXXXX` names.
Implicit declarations and mismatched pointer or integer conversions are errors.
Nesting is limited to 512 levels.

`paintbrush program.pbt --run` runs text source directly, and its messages cite
source lines and `$names`.

**Running a Paintbrush program runs native code.** It can call the C library and
compile `.c` files beside it, so only run canvases you trust.
