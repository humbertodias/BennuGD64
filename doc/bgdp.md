# bgdp, the BennuGD printer

`bgdp` prints what is inside a compiled program: which engine and version made
a DCB, and its bytecode. It only reads the file: it runs nothing, needs no
modules and no display. It is built beside `bgdc` on Linux, macOS and Windows.

```shell
bgdp game.dcb            # engine and version
bgdp -c game.dcb         # the bytecode with the source lines (bgdc -g)
bgdp --dump game.dcb     # the bytecode as bgdi traces it (any DCB)
bgdp --headers           # the signatures and versions it knows
bgdp --version           # bgdp's own version (also -v)
```

## Engine and version

```
$ bgdp game.dcb
DCB
version: 7.16  (0x0710)
engine: BennuGD or PixTudio
```

It reads DCB, DCL, DC3 and DL3 files of Fenix, BennuGD, PixTudio, BennuGD2 and
BennuGD3, and the bytecode at the end of an executable (`DCB Stub` or `DC3
Stub`), and recognises DIV 1, DIV 2, DIV DX, Gemix and DIV Go games. A version
that more than one engine used is printed with each (`BennuGD or PixTudio`).
`bgdp --headers` lists the signatures. The detection comes from
[dcbver](https://github.com/humbertodias/dcbver), whose
[formats page](https://github.com/humbertodias/dcbver/blob/main/docs/formats.md)
says where each rule was checked.

## Bytecode

Both listings read BennuGD DCBs and DCLs of versions `0x0700` and `0x0710`, the
ones `bgdc` writes, with the opcodes of `core/include/pslang.h`.

### `-c`: with the source lines

`-c` reads like `javap -c`. It needs a DCB compiled with `bgdc -g`, which
stores the paths of the source files and where each statement starts:

```
$ bgdc -g game.prg
$ bgdp -c game.dcb
Compiled from "game.prg"
DCB version 0x0710, 3 processes

PROCESS MAIN()
  Code:
      0: // game.prg:24: worker(twice(score));
      2: GET_GLOBAL           140  // SCORE
      4: CALL                 1  // TWICE
      6: PROCESS              2  // WORKER
      8: // game.prg:25: if (speed > 2.0) say("fast"); end
     10: GET_GLOBAL.FLOAT     144  // SPEED
     12: PUSH                 1073741824
     14: GT.FLOAT
     15: JFALSE               23
     17: // game.prg:25: if (speed > 2.0) say("fast"); end
     19: PUSH.STRING          7  // "fast"
     21: SYSPROC              4  // SAY(S)
```

- The number on the left is the offset of the instruction in 32-bit words.
  Jump operands (`JUMP`, `JFALSE`, `JNOCASE`, `CLONE`...) are offsets in the
  same process.
- A suffix gives the type of the operation: `.FLOAT`, `.STRING`, `.WORD`,
  `.SHORT`, `.BYTE`, `.CHAR`, `.UNSIGNED`. Without one it is a 32-bit integer.
- The comment after an operand says what it stands for: the text of a string,
  the module function and its parameter types (`SYSCALL`, `SYSPROC`), the
  process or function (`CALL`, `PROCESS`, `TYPE`), or the global, local,
  private or public variable that starts at that offset (whole variables
  only, not struct members or array elements).
- A float constant may show as an integer (`PUSH 1073741824` is `2.0`): the
  compiler does not always mark the `PUSH` of a float.
- The source text is read from the stored path or, if it is not there, from a
  file of the same name next to the DCB. Without either, only the file and
  line are shown.

Without `-g` there are no source lines, and `-c` says so and stops:

```
$ bgdp -c game.dcb
game.dcb: compiled without bgdc -g, so it has no source lines for -c.
Compile it with bgdc -g, or list its instructions as bgdi traces them:
  bgdp --dump game.dcb
```

### `--dump`: as bgdi traces it

`--dump` (or `-d`) lists every instruction in the format `bgdi -dd` prints
while it runs a DCB compiled with `-g`, but all of them, without running the
program, and for any DCB, with or without `-g`:

```
$ bgdp --dump game.dcb
Dump of "game.dcb" (compiled without bgdc -g: no source lines)
DCB version 0x0710, 3 processes

PROCESS MAIN (0)
[   0] 00000099 0000008C          GET_GLOBAL          140
[   2] 00000089 00000001          CALL                TWICE (1)
[   4] 0000008B 00000002          PROCESS             WORKER (2)
[   6] 00000499 00000090 FLOAT    GET_GLOBAL          144
[   8] 00000084 40000000          PUSH                1073741824
[  10] 0000042F          FLOAT    GT
[  11] 0000009C 00000011          JFALSE              17
[  13] 00000384 00000007 STRING   PUSH                7
```

Each line is the offset, the instruction word and its operand in hexadecimal,
the type, the mnemonic and the operand, with the name of the module function
or process for `SYSCALL`, `SYSPROC`, `CALL`, `PROCESS` and `TYPE`. A DCB
compiled with `-g` also has its source lines, as in the trace
(`game.prg:24         worker(twice(score));`). `tests/bgdp.py` checks that
every line `bgdi -dd` prints is a line of `--dump`.

## Tests

```shell
ctest --test-dir build-static -R '^bgdp$'
```

`tests/bgdp.py` runs dcbver's checks on generated files of each engine, and
compiles `tests/bgdp/trace.prg` with and without `-g` to check `-c`, the
message without `-g`, and `--dump` against `bgdi -dd`.
