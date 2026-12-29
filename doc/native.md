# Native builds

A native build turns a program into one executable whose processes run as
compiled C instead of being interpreted. It runs the same as `bgdi` running the
program's DCB, because it uses the same runtime, modules and instruction code.

```shell
cmake --preset static
cmake --build --preset static
ctest --test-dir build-static -R native      # tests/native: native output == bgdi output
```

In CMake, `bennugd_add_native_game (<name> <file.prg>)` (`cmake/NativeGame.cmake`)
adds a target that builds `<name>`, the native game. `tests/native/CMakeLists.txt`
uses it for every program in that folder.

## How it works

1. `bgdc --native <name>.c -o <name>.dcb <file.prg>` compiles the program as usual
   and also writes every process as a C function (`core/bgdc/src/native_c.c`).
   The same C file holds the DCB, as the array `bgd_native_dcb[]`. `--native`
   can't be used with `-s`.
2. `<name>` is `bgdi` (its `main.c`, runtime and static modules) built with
   `BGD_NATIVE` and that C file. With `BGD_NATIVE`, `main` neither takes a DCB
   from the command line nor looks for one on disk: it loads `bgd_native_dcb`
   with `dcb_load_mem()`. Then it calls `bgd_native_install()`, which gives
   each loaded process its C function (`core/bgdrtm/src/native.c`). The game
   is that one executable.

The DCB is still needed: the runtime takes globals, strings, types, imports and
the process table from it, and instances keep pointing into the bytecode.
Files embedded in the DCB (`bgdc -a`, `-f`; `FILES` in
`bennugd_add_native_game`) are read from the same memory: `file_open_mem()`
and the `F_MEMFILE` type in `core/common/files.c`.
A process is replaced only if its loaded code has the size and hash
(FNV-1a over the code words) recorded in the C; otherwise it runs interpreted
and the runtime prints a warning on stderr.

### The generated C

Each process becomes `bgdn_proc_<index>( INSTANCE * r )`. The interpreter's
dispatch loop is unrolled: every instruction gets a label, `L<offset>`, where
`<offset>` is its word offset in the process code.

```c
L10: VMN_STEP( 10 ) ; VMOP_GET_PRIV( 0 ) ;
L12: VMN_STEP( 12 ) ; VMOP_GET_PRIV( 0 ) ;
L14: VMN_STEP( 14 ) ; VMOP_INDEX( -1 ) ;
L16: VMN_STEP( 16 ) ; VMN_CALL( 16, 1, 1 ) ;
L18: VMN_STEP( 18 ) ; VMOP_MUL_WORD( 0 ) ;
L19: VMN_STEP( 19 ) ; VMN_RETURN( 19 ) ;
```

- `VMOP_*` are the 223 straight-line instructions (341 opcodes with their type
  variants). Their code lives once, in `core/bgdrtm/src/vm_ops.h`; the
  interpreter expands the same macros through `VMOP_TABLE`
  (`core/include/vm_optable.h`). A fix to an instruction reaches both.
- `VMN_*` (`core/bgdrtm/src/vm_native.h`) are the instructions that jump, call,
  wait or leave: jumps become `goto`, and `CALL`, `CLONE`, `FRAME`, `END` and
  `RETURN` copy their case in `interpreter.c`.
- `VMN_STEP` repeats the checks at the top of the interpreter loop: stack
  underflow, `exit()`, and an instance that was killed or put to wait.

Instances keep `r->codeptr` as a position in the bytecode. A function starts
with a `switch` on that offset, so a process resumes after `FRAME`, after a
`CALL` that waited, at a `CLONE` copy or at its `ONEXIT` code exactly where the
interpreter would. An offset that is not the start of an instruction, or an
instruction the backend does not translate, runs the interpreter instead
(`instance_go_interpret`). The epilogue shared by both is
`instance_go_leave` in `interpreter.c`.

## What is verified

- `tests/native` has console programs that cover integer, unsigned, word, byte
  and float arithmetic, strings and string `switch`, loops and `switch`,
  functions and recursion, arrays, structs and pointers, processes with
  `FRAME`, priorities, signals, `father`/`son`, remote locals, `ONEXIT`, `CLONE`,
  `FRAME(n%)`, `get_id` and `CALL label`, and files embedded in the DCB.
  Each one must print the same as `bgdi` and exit with the same code; the
  native game runs in an empty folder, so it cannot find a DCB on disk. With `instance_go_interpret` under a debugger,
  none of them runs a single interpreted instruction.
- Moving the instructions into `vm_ops.h` left `interpreter.o` the same size,
  and these programs print the same as before the change.
- A loop-heavy test program (arithmetic, a float sum, recursive `fib(30)`) ran
  in 1.15 s native against 1.85 s interpreted on an Apple Silicon Mac. That
  ratio will vary with the program: time spent in modules (drawing, sound)
  does not change.

## Limits

- Desktop host builds only, for now: `bgdc` runs at build time, so cross builds
  would need the host compiler (as `ports/shared/cmake/HostDemos.cmake` does
  for the demos), and console packaging is not wired in.
- The DCB goes in the C as one byte per `0x..` literal. A DCB with large
  embedded assets makes a large C file that is slow to compile; it has only
  been tried with the test programs (up to 67 KB).
- No debugger: `bgdi-debug`, `--debug` and breakpoints use the interpreter.
  `SENTENCE` only records the line for error messages.
- `bgdc --libmode` libraries (`.dcl`) are not translated.
- Every instruction still does the interpreter's checks, and values still go
  through the instance stack in memory. Keeping them in C locals is where the
  rest of the speed is.

## Next steps

1. Generate a standalone C project (`--project`, as BennuGD3's `bgd3c` does)
   with a CMake file and per-platform scripts, built against an installed
   runtime instead of this source tree; then cross builds in the port images.
2. Cheaper code: check the instance status only after calls and writes, and
   keep stack values in C locals between instructions.
3. Move engine logic out of the `mod_*` glue into a C library that the
   generated code can call without the interpreter's calling convention.
