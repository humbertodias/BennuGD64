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

## Trying it locally

From the checkout, with the `static` preset (`build-static`):

```shell
cmake --preset static && cmake --build build-static -j8
ctest --test-dir build-static                                  # all the tests
ctest --test-dir build-static -R standalone.sched --output-on-failure
```

Each program of `tests/native` is built three ways and its output compared
with `bgdi` running its DCB: `native.<name>` (with the interpreter),
`native.standalone.<name>` (without it, "Without the interpreter") and, for
`time.prg`, `native.project` and `native.standalone.project` (`bgdc --project`).

A game of your own, on this machine (`out/static/` next to the program):

```shell
cmake -P scripts/native.cmake static mygame.prg --local                 # with the interpreter
cmake -P scripts/native.cmake static mygame.prg --local --standalone    # without it
build-static/core/bgdc/src/bgdc --native mygame.c -o mygame.dcb mygame.prg   # only the C
```

A C project ("A C project"), and a port in Docker ("A port with a native
game"):

```shell
build-static/core/bgdc/src/bgdc --project mygame --standalone mygame.prg
cmake -S mygame -B mygame/build && cmake --build mygame/build    # mygame/build/game/
cmake -P mygame/build.cmake zeebo                                # mygame/out/zeebo/
cmake -P scripts/native.cmake zeebo mygame.prg --standalone      # out/zeebo-package/
```

On Zeebo, zeebx runs the package (`cd out/zeebo-package && zeebx run
mod/bgdi/bgdi.mod --seconds=20 --no-network`); `say` goes to the semihosting
log of its report, which shows the first 40 lines only ("Running on a
target").

`tests/native/compare_interpreters.cmake` compares two `bgdi` (one built
before a change, say) on every program of `tests/native` and prints "same"
or "DIFFERS" for each; `-DSHARED=ON` for a `shared` build, run from its
install folder:

```shell
cmake -DBGDC=build-static/core/bgdc/src/bgdc -DOLD=/path/to/old/bgdi \
      -DNEW=build-static/core/bgdi/src/bgdi -DWORK=/tmp/compare \
      -P tests/native/compare_interpreters.cmake
```

## A port with a native game

`scripts/native.cmake` takes a program from any folder and leaves the game,
packaged for a port, in `out/<preset>` next to it:

```shell
cmake -P scripts/native.cmake switch mygame.prg                  # out/switch-package/mygame.nro
cmake -P scripts/native.cmake windows-static mygame.prg          # out/windows-static/mygame.exe
cmake -P scripts/native.cmake static mygame.prg --local --files data.txt
cmake -P scripts/native.cmake psp mygame.prg --title "My Game"
cmake -P scripts/native.cmake vita mygame.prg --name my-game --id 12345   # my-game.vpk, BGDV12345
cmake -P scripts/native.cmake switch mygame.prg --icon icon.png
```

- A port alone builds `<port>-package`, as in `scripts/build.cmake`; Libretro
  presets are refused (a core runs DCBs).
- Static desktop presets (`static`, `windows-static`, `macos-*-static`) give
  only the game, named after the program, and the licenses; the others give
  the port's package with the game alone (below).
- `--title` is the title the package shows; it defaults to the program's name.
  Dreamcast, PS3, PS4, PSP, Switch, Vita, Android, Wii (`meta.xml`),
  Pandora (`PXML.xml`), iOS and tvOS (`CFBundleDisplayName`), Zeebo (the
  applet name in `mif/bgdi.mif`, `ports/zeebo/scripts/zeebo-mif-title.py`)
  and Xbox (the `default.xbe` certificate, 40 ASCII characters) show it; the PS2 disc takes it as its application ID and the
  name as its volume ID.
- `--name` is the package's file name (`mygame.nro`, `mygame.vpk`,
  `apps/mygame/` on Wii, the `.pnd`'s and its data folder's id on Pandora);
  it defaults to the program's name in lower case, other characters as `_`.
- `--id` gives the five digits of the title IDs: PS3 `BGD3xxxxx`, PS4
  `BGDGxxxxx`, Vita `BGDVxxxxx`, Android, iOS and tvOS
  `org.bennugd.gamexxxxx` (`BENNUGD_BUNDLE_NAME` and
  `BENNUGD_BUNDLE_IDENTIFIER` still win on iOS and tvOS). It defaults
  to a number from 10000 to 99999 made from the name, so games with other
  names install next to each other and next to BennuGD64 (`00001`). Two names
  can give the same number: `--id` then tells them apart.
- The name is also the folder a console reads and writes at run time
  (`BGD_PACKAGE_DIR`, `bgd_platform.h`): Vita `ux0:/data/<name>/`, PS3
  `/dev_usb000/<name>/` and `/dev_hdd0/tmp/<name>/`, PS4 `/data/<name>/`,
  Switch `sdmc:/switch/<name>/`, Wii `sd:/apps/<name>/`, Xbox `E:\<name>\`,
  Xbox 360 `uda:/<name>/`..., and where `key2joy.cfg` is looked for.
- `--icon` takes a PNG; `scripts/package-icons.py` (Python's standard library
  only, on the machine running the script) fits it into each port's icon:
  PSP `ICON0.PNG` 144x80, PS3 `ICON0.PNG` 320x176, PS4 `icon0.png` 512x512,
  Vita `icon0.png` 128x128 with a 256-colour palette, Switch 256x256 JPEG,
  Wii `icon.png` 128x48, Pandora 64x64, Android launcher icons 48 to 192.
  Dreamcast, PS2, Xbox, Xbox 360 and Zeebo packages get none; iOS and tvOS
  keep BennuGD64's.
- `BENNUGD_PACKAGE_TITLE`, `BENNUGD_PACKAGE_NAME`, `BENNUGD_PACKAGE_ID` and
  `BENNUGD_PACKAGE_ICONS` (a folder made by `package-icons.py`) do the same
  for any build; empty, they are BennuGD64's.
- `--local` builds with this machine's toolchain instead of Docker.
  `--out <dir>` changes the output folder. `--files` embeds files in the DCB.
- It builds in trees of its own, `build-docker/native/` (or `build-native/`
  with `--local`), and installs in their `package` folder, so the preset's
  usual build and `dist/` do not change. For Docker it copies the program's
  folder (without `out/`) to `build-docker/native/games/`, because the
  container only mounts the checkout.

It is a front end to `BENNUGD_NATIVE_PRG`, below.

### Without the interpreter

`--standalone` (`BENNUGD_NATIVE_STANDALONE=ON` with `BENNUGD_NATIVE_PRG`)
builds the game without the interpreter and without bgdrtm: `bgdi`'s main,
bgdcore, the modules the program imports and the game's C. In place of
bgdrtm's `sysproc_init`, the C hands bgdcore those modules from the static
table of `fake_dl.h`, which then names only them (`FAKE_DL_ONLY_IMPORTS`,
`FAKE_DL_IMPORT_<module>`): the linker leaves the others out. It needs a static build (`STATIC_MODULES`) and every instruction
translated: `bgdc --native` lists the processes with instructions left to
the interpreter, and their C stops a standalone build (`#error`). The
scheduler runs each process's function (`instance_run_native`), and native
code calls processes through `instance_executor`.

```shell
cmake -P scripts/native.cmake static mygame.prg --standalone
bgdc --project mygame --standalone mygame.prg     # a C project that builds so
```

`bgdc --standalone`, with `--native` or `--project`, fails when it leaves
instructions to the interpreter (it still writes the C, which names them). A
project written with it builds without the interpreter: its `GAME_STANDALONE`
is `ON` and its `build.cmake` adds `--standalone`. Any other project builds so
with `-DGAME_STANDALONE=ON`, or `--standalone` for `build.cmake`.

Where a process would still go on in the interpreter, which a translation
only does when entered elsewhere than at an instruction, the game reports it
on stderr and ends that process (`bgd_native_no_interpreter`). An `ONEXIT`
entered below the values of the expression its process died in keeps going:
those values, which the interpreter leaves unread, are dropped
(`VMN_CHECK_DEPTH`).

#### One executable, on desktop or console

What makes the game stand alone: its program, as C and as the DCB the C
holds, the files embedded in that DCB (`--files`), bgdcore and the modules it
imports, all in one static link. Nothing is looked for on disk at run time:
no DCB, no modules, no interpreter. The desktop and the consoles differ only
in the toolchain and in what is done with the linked file:

```mermaid
flowchart TD
    prg["game.prg<br/>+ files to embed (--files)"]
    bgdc["bgdc --native --standalone<br/>(refuses code left to the interpreter)"]
    c["game.c<br/>processes as C functions<br/>+ the DCB as an array (files inside)<br/>+ sysproc_init: the imported modules"]
    libs["bgdi's main.c<br/>+ bgdcore<br/>+ the imported modules<br/>+ SDL, zlib, DES (static)"]
    cc["the preset's compiler and linker<br/>(this machine's, or the port's in Docker)"]
    prg --> bgdc --> c --> cc
    libs --> cc
    cc --> desk["Desktop: one executable<br/>Linux, Windows (.exe), macOS"]
    cc --> elf["Console: one ELF (or the port's format)"]
    elf --> pkg["the port's package step<br/>.nro, .vpk, .pkg, Zeebo .mod + .mif..."]
```

At run time, `bgdi`'s main starts the game from memory, and the scheduler
runs each process's C function:

```mermaid
flowchart TD
    a["dcb_load_mem: the DCB in the executable"]
    b["bgd_native_install: each process gets its C function"]
    s["sysproc_init (the game's C): bgc_module_load for each import,<br/>then bgc_modules_ready (functions, hooks, module start)"]
    e["bgdrtm_entry: the runtime's start (bgdcore)"]
    m["instance_new(main)"]
    g["instance_go_all: one frame of every process per turn,<br/>each through instance_executor = instance_run_native"]
    a --> b --> s --> e --> m --> g
```

On the desktop (`static`, `windows-static`, `macos-*-static`) the result is
the game, one file that loads only what the operating system has: `libc`,
`libm` and the loader on Linux, `libSystem` and Apple's frameworks on macOS,
the system DLLs (`KERNEL32`, `USER32`... and `msvcrt`) on Windows, as the
`fire.prg` demo built standalone shows (`ldd`, `otool -L`, `objdump -p`).
On a console the linked file is what the port always packages (`bgdi.elf`,
`EBOOT`...); the package then holds the game and the port's own files,
without a `main.dcb`. Files the game writes (saves) go where the port keeps
them, as with the interpreter.

Checked: macOS runs every program of `tests/native` standalone (CTest), and
a `--project` written with `--standalone`; Linux (in Docker) ran `sched.prg`;
Zeebo (zeebx) ran `sched.prg`, `fire.prg` and that project. A Windows one
was built but not run. The other consoles
build their static presets the same way, but none has been built standalone
here.

### BENNUGD_NATIVE_PRG

`BENNUGD_NATIVE_PRG` builds `bgdi` as that program, native, in any preset. The
port then packages it as it packages `bgdi` (`.nro`, `.pkg`, `EBOOT.PBP`, web
page...). `BENNUGD_NATIVE_FILES` lists files to embed in its DCB (`bgdc -f`),
relative to the program's folder. It can also name a `.c` that
`bgdc --native` or `bgdc --project` wrote: that C, which holds the DCB, is
built as it is, without running `bgdc` (and without `BENNUGD_NATIVE_FILES`:
the files went in when it was written). `scripts/native.cmake` takes such a
`.c` in place of the `.prg` too.

```shell
cmake --preset static -B build-mygame -DBENNUGD_NATIVE_PRG=/path/to/mygame.prg
cmake --build build-mygame --target bgdi       # build-mygame/core/bgdi/src/bgdi is the game

BENNUGD_NATIVE_PRG=$PWD/games/mygame.prg cmake -P scripts/build.cmake switch
```

The Docker launcher passes `BENNUGD_NATIVE_PRG` and `BENNUGD_NATIVE_FILES` from
the environment. The program must be inside the checkout, which the container
mounts at `/src`. With `BENNUGD_NATIVE_PRG` set, the launcher builds in
`build-docker/native/` and installs in `<build>/package`, not in `dist/`
(`BuildConfig.cmake`, `BuildPreset.cmake`).

The C is written at build time by a `bgdc` that runs on the build machine:
this build's own, or in a cross build one built with the `host` preset in
`<build>/host` (`cmake/HostBgdc.cmake`, also used for the demos of the port
packages). With `BENNUGD_NATIVE_PRG`, the CTest smokes are not added: `bgdi` is
not the interpreter. `bgdi-debug` still is.

The port packages then carry the game and the port's own files, without the
demos or a `main.dcb` (`ports/shared/cmake/HostDemos.cmake`): the program is
in the executable. The startups of PS2, PS3, PS4, PS5, Vita, Wii, Xbox and
Xbox 360 show a "main.dcb not found" screen and stop when there is none; in
a native build they skip it (`BGD_NATIVE` in `ports/*/src`). The `INSTALL.md`
of the Xbox, Xbox 360 and Zeebo packages (`scripts/generate-install-md.sh`)
names the game and its package file, and says the program is inside the
executable instead of where to put a `main.dcb`.

## A C project

`bgdc --project <dir>` writes the program as a C project, as BennuGD3's
`bgd3c --project` does when it points at a build folder: the C is built with
the runtime of a BennuGD64 checkout, by default the one this `bgdc` was built
from (`--bennugd <dir>` names another).

```shell
bgdc --project mygame mygame.prg          # also -f data.txt, -D, -i... as usual
cmake -S mygame -B mygame/build && cmake --build mygame/build    # mygame/build/game/
cmake -P mygame/build.cmake switch --title "My Game"            # mygame/out/switch/
```

| File | |
|---|---|
| `src/<name>.c` | the processes as C and the DCB (`bgdc --native`); writing the project again replaces it |
| `<name>.dcb` | the same DCB, for `bgdi` or `bgdi-debug` (`-o` puts it elsewhere) |
| `CMakeLists.txt` | builds this machine's game: `scripts/native.cmake <BENNUGD64_PRESET> src/<name>.c`, `--local` unless `BENNUGD64_LOCAL` is off; `GAME_TITLE`, `GAME_NAME`, `GAME_ID` are its `--title`, `--name`, `--id`, and `GAME_STANDALONE` its `--standalone` (`ON` when written with `bgdc --project --standalone`) |
| `build.cmake` | `cmake -P build.cmake <preset or port> [options]`: the same for any port, with `scripts/native.cmake`'s options; the package goes to `out/<preset or port>` |
| `README.md`, `.gitignore` | how to build it; `build/` and `out/` |

`BENNUGD64_SOURCE` (a cache variable of the CMakeLists, an environment
variable of `build.cmake`) names the checkout; a folder that is not one is
refused. The project and the checkout must be the same version: the C checks
`VMN_FORMAT` (`vm_native.h`) and stops the build with "This C was written by
another BennuGD64's bgdc" when it differs, and a process whose code differs
from the DCB's runs interpreted (the runtime warns). To move a project to
another version, write it again with that version's `bgdc --project`.

Unlike BennuGD3's, the C still needs the DCB, and builds through the
checkout's presets and ports rather than linking one installed library; with
`--standalone` it links bgdcore and the modules it imports, without the
interpreter ("Without the interpreter").

## Running on a target

`tests/emulator/selftest.prg` checks a port on its target or an emulator. It
shows its results (integer, dword and float arithmetic, bgdcore's strings and
math, `RAND`'s range, processes with `FRAME`) on screen and writes them to a
file, with a hash of all of them. `bgdi` on the host gives the expected lines:

```shell
build-static/core/bgdc/src/bgdc tests/emulator/selftest.prg
SDL_VIDEO_DRIVER=dummy build-static/core/bgdi/src/bgdi tests/emulator/selftest.dcb   # ends with "hash 711155"
cmake -P scripts/native.cmake psp tests/emulator/selftest.prg
```

RetroArch can run a package for some frames, save a screenshot and quit:

```shell
RetroArch -L <core> <package> --max-frames=900 --max-frames-ss --max-frames-ss-path=shot.png
```

| Port | Emulator | Native self test |
|---|---|---|
| PSP | PPSSPP (RetroArch core) | same as the host |
| Dreamcast | Flycast (RetroArch core, no BIOS) | same as the host |
| Wii | Dolphin (RetroArch core, `video_driver = "glcore"`) | same as the host |
| Switch | Ryujinx (the file on its SD card) | same as the host |
| PS3 | RPCS3 (`--no-gui bgdi.elf`, the file in `dev_hdd0/tmp`) | same as the host, after the fix below |
| Vita | Vita3K (`Vita3K bennugd64.vpk` installs and runs it, the file in `ux0:data/bennugd64`) | same as the host |
| PS2 | PCSX2 (RetroArch core) | not seen: the core boots the disc but shows nothing, with the interpreter's package too |
| Zeebo | zeebx (`zeebx run mod/bgdi/bgdi.mod --seconds=6`, the `bennugd` branch of `humbertodias/zeebx-emu`; `say` goes to its semihosting log, of which the report shows the first 40 lines: a program that prints more seems to stop there, but goes on) | every program of `tests/native`, with the report showing the whole log: same as the host, except `time.prg` (the clock and the time zone, as the interpreter's package), `rand.prg` (another C library's `rand()`) and `os_id` in `runtime.prg` |

On PS3, every float parameter of a system function came out as 0 or NaN,
with the interpreter as well: the modules read `params[k]` through a
`float *`, which on a big-endian machine with 64-bit stack slots reads the
high half of the slot. They now read it with `bgd_param_float` (`bgddl.h`),
the low 32 bits, as the VM does; on little-endian and 32-bit machines that is
the same value as before.

These packages had no `main.dcb`: the game ran from the program alone.

PPSSPP loads `bgdi.elf` instead of `EBOOT.PBP` when both are in the folder;
run `EBOOT.PBP` from a folder of its own. RetroArch pauses when its window
loses focus (`pause_nonactive`), and then never reaches `--max-frames`: set
`pause_nonactive = "false"` in the config given with `--appendconfig`.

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
and the `F_MEMFILE` type in `core/bgdcore/src/files.c`.
A process is replaced only if its loaded code has the size and hash
(FNV-1a over the code words) recorded in the C; otherwise it runs interpreted
and the runtime prints a warning on stderr.

The C is compiled with `-ffp-contract=off` (GCC and Clang,
`bennugd_native_c_options` in `cmake/NativeGame.cmake`): the interpreter
rounds after each float instruction, and a multiply and an add fused into
one instruction (FMA, which GCC makes by default on arm64) round once, so
`f * 3.7 + n` came out different in the last digits (`math.prg`, Linux arm64).
A C compiled another way must keep that off.

### The generated C

Each process becomes `bgdn_proc_<index>( INSTANCE * r )`. The interpreter's
dispatch loop is unrolled: every instruction gets a label, `L<offset>`, where
`<offset>` is its word offset in the process code.

```c
L10: sp = vs + 0 ; VMOP_GET_PRIV( 0 ) ;
L12: sp = vs + 1 ; VMOP_GET_PRIV( 0 ) ;
L14: sp = vs + 2 ; VMOP_INDEX( -1 ) ;
L16: sp = vs + 2 ; { enum { vmn_np = 1 } ; VMN_CALL( 16, 1, 1 ) ;
    }
L18: sp = vs + 2 ; VMN_STEP( 18 ) ; VMOP_MUL_WORD( 0 ) ;
L19: sp = vs + 1 ; VMN_RETURN( 19 ) ;
```

- `VMOP_*` are the 223 straight-line instructions (341 opcodes with their type
  variants). Their code lives once, in `core/bgdrtm/src/vm_ops.h`; the
  interpreter expands the same macros through `VMOP_TABLE`
  (`core/include/vm_optable.h`). A fix to an instruction reaches both.
- `VMN_*` (`core/bgdrtm/src/vm_native.h`) are the instructions that jump, call,
  wait or leave: jumps become `goto`, and `CALL`, `CLONE`, `FRAME`, `END` and
  `RETURN` copy their case in `interpreter.c`.
- `VMN_STEP` repeats the checks at the top of the interpreter loop: stack
  underflow, `exit()`, and an instance that was killed or put to wait. Only
  an instruction that can change what they test needs them after it: a
  system function, `CALL`, `PROC`, `CLONE`, or a store through a pointer
  (`LET`, `INC`, `VARADD`... a script can point at its own `STATUS`). So
  `VMN_STEP` comes after those instructions, and before the dispatch `switch`
  that `RETURN` from a jump-call goes through; a jump does not need one, as
  everything it can reach starts after a step.
- The instructions name the stack pointer `VM_SP`, which `vm_ops.h` makes
  `r->stack_ptr` for the interpreter and `vm_native.h` makes a C local, `sp`,
  in one of two modes (the comment above each function says which, and why
  not L):
  - **L**, above: the stack values are in a local array, `vs[]`. bgdc works
    out how many values are on the stack before every instruction, and sets
    `sp = vs + <that many>` at its label, so every index into `vs[]` is a
    constant and the C compiler keeps the values in registers. They go to
    the instance's stack, `r->stack`, only where something outside the
    function can read it: before a system function, `CALL`, `CLONE`, the
    interpreter and leaving; after a `CALL`, the value on top is read back,
    as the child writes its return value there. On entry the values come
    from `r->stack`; if it does not hold as many as bgdc worked out for that
    instruction (an `ONEXIT` entered in the middle of an expression, say),
    the interpreter runs it. `vmn_np` is the number of parameters bgdc
    compiled a call with, a constant for the same reason; the runtime stops
    with an error if its own number is different.
  - **P**: `sp` points into `r->stack`; it is kept up to date before the
    same calls and leaving, and read back after a system function. A
    process stays in P when bgdc can't work out the depths: it has `CALL`
    label (its return offsets go on the stack, and its code runs at any
    depth), a jump into an instruction, two paths that reach an instruction
    with different depths, or an instruction with fewer values than it
    needs.
  `BGDC_NATIVE_MODE=P` in bgdc's environment writes every process in P, to
  compare the two.
- The depths come from the stack effect of each instruction, the last two
  columns of `vm_optable.h` (how many values it needs, how many it leaves);
  the `native.optable_effects` test checks them against the code in
  `vm_ops.h`.

Instances keep `r->codeptr` as a position in the bytecode. A function starts
with a `switch` on that offset, so a process resumes after `FRAME`, after a
`CALL` that waited, at a `CLONE` copy or at its `ONEXIT` code exactly where the
interpreter would. An offset that is not the start of an instruction, or an
instruction the backend does not translate, runs the interpreter instead
(`instance_go_interpret`). The epilogue shared by both is
`instance_go_leave` in `interpreter.c`.

## Engine library (bgdcore)

`core/bgdcore` is the engine as plain C functions (`bgc_*`), without
`INSTANCE`, `params[]` or a DCB. A module's system functions become glue over
it: they unpack `params[]`, call `bgc_*` and pack the result. Its umbrella
header is `bgc.h` (`core/include/bgdcore.h` is an older, unrelated header).

### What links what

An arrow goes from a library to the one it links. Before, the modules
linked bgdrtm, which held the processes, the scheduler, the DCB reader and
the registration of the modules besides the interpreter. Now the modules
link bgdcore alone, and bgdrtm keeps the interpreter and the finding of the
modules:

```mermaid
flowchart BT
    subgraph before["Before"]
        direction BT
        oc["bgdcore<br/>math, strings, files, drawing"]
        or["bgdrtm<br/>interpreter, processes, scheduler,<br/>DCB reader, modules' registration"]
        om["modules"]
        oi["bgdi"]
        or --> oc
        om --> or
        oi --> or
    end
    subgraph now["Now"]
        direction BT
        nc["bgdcore<br/>math, strings, files, drawing,<br/>processes, scheduler, program model,<br/>DCB reader, modules' registration, runtime base"]
        nm["modules<br/>(mod_*, lib*)"]
        nr["bgdrtm<br/>interpreter (instance_go),<br/>finding the modules (sysproc_init), mnemonics"]
        ni["bgdi"]
        nm --> nc
        nr --> nc
        nr --> nm
        ni --> nr
    end
```

bgdcore links only the C libraries (zlib, DES or OpenSSL, libm, and SDL on
PS2, PS3, PS4, Vita, tvOS and the web). Modules also link the modules they
build on (`mod_grproc` links `render`, `blit`, `video`, `grbase`, `scroll`).
bgdrtm links every module only in static builds (`STATIC_MODULES`); in a
shared build it opens them at run time (`dlopen`). bgdc links none of them:
it has its own copy of what it uses and reads bgdcore's headers for
`bgdcore_native.h`.

The interpreter is one way to run a process; a native function is the other
(`instance_executor`). What each executable is made of:

```mermaid
flowchart LR
    subgraph interp["bgdi (interpreter)"]
        direction TB
        i1["main.c"] --> i2["bgdrtm"] --> i3["all modules"] --> i4["bgdcore"]
        i2 --> i4
    end
    subgraph native["Native game"]
        direction TB
        n1["main.c + the game's C<br/>(BGD_NATIVE)"] --> n2["bgdrtm"] --> n3["all modules"] --> n4["bgdcore"]
        n1 --> n4
        n2 --> n4
    end
    subgraph standalone["Native game, --standalone"]
        direction TB
        s1["main.c + the game's C<br/>(BGD_STANDALONE, its own sysproc_init)"] --> s3["imported modules"] --> s4["bgdcore"]
        s1 --> s4
    end
```

A native game runs its processes as C and falls back to the interpreter for
what bgdc could not translate. A standalone game has no bgdrtm: its C hands
bgdcore the modules the program imports (`fake_dl.h` with
`FAKE_DL_ONLY_IMPORTS`), the linker leaves the others out, and bgdc refuses
the program if any instruction would need the interpreter ("Without the
interpreter").

`bgdcore_native.h` lists the functions that a native build calls directly:
name and parameter types as the module exports them, the result type, and the
C function. For a `SYSCALL` of one of them, `bgdc --native` writes

```c
L20: VMN_STEP( 20 ) ; VMN_BGC_F( 2, bgc_math_pow( VMN_ARG_F( 0 ), VMN_ARG_F( 1 ) ), ) ;
```

instead of `VMOP_SYSCALL`, which looks the function up and calls it through
`params[]`. `VMN_ARG_*` read the arguments as the glue reads `params[]`, and
`VMN_BGC_*` store the result as `VMOP_SYSCALL` does, so both give the same
value. Only functions without effects on the instance or the VM go in the
table. A function is matched by name and signature: a module that exports the
same name and signature would be called as bgdcore's.

So far bgdcore holds:

| Module | In bgdcore | Called directly |
|---|---|---|
| `mod_math` | all 18 functions | all |
| `mod_mathi` | all 18 functions (11 of them are `mod_math`'s) | the 11 it shares with `mod_math` |
| `mod_mem` | the functions on memory (`MEMCMP`, `MEMSET`, `MEMSETW`, `MEMSETI`, `MEMCOPY`, `MEMMOVE`) and the memory sizes (`MEMORY_FREE`, `MEMORY_TOTAL`); `ALLOC` and the rest use the runtime's allocator and script addresses and stay | the memory sizes |
| `mod_rand` | `RAND_SEED`, `RAND` | both |
| `mod_regex` | the GNU regex engine and the matching, replacing, splitting and joining of `REGEX`, `REGEX_REPLACE`, `SPLIT` and `JOIN`; the module fills `REGEX_REG` and makes the strings | none: they write globals or arrays |
| `mod_sort` | the sorting of `SORT`, `KSORT` and `QUICKSORT`; the module reads the elements' size and the key's type from the DCB | none: they take arrays |
| `mod_string` | all 22 functions, and the runtime's string functions they use (`string_itoa`, `string_ftoa`, `string_substr`, `string_ucase`, `string_format`...) | all |
| `mod_time` | `TIME`, `FTIME` (`GET_TIMER` reads SDL's or the console's clock and stays in the module) | both |
| the file layer | `files.c` (`core/include/files.h`: plain, compressed and DCB-embedded files, the search paths) with its I/O backend for the platform (`files_<platform>.c`, `cmake/FilesNative.cmake`) and the Zeebo and Xbox C library shims it calls; `mod_file`'s glue keeps the handles, strings and `SAVE`/`LOAD`'s DCB types | none |
| the folders | `dirs.c` (`core/include/dirs.h`: the working folder, making and removing folders and files, listing a pattern) with `rmdir` and the working folder for the platform (`dirs_native.c`, `dirs_<platform>.c`) and `glob(3)` where the C library has none (`nx_glob.c`, `xbox360_glob.c`); `mod_dir`'s glue keeps the handles and fills the `FILEINFO` globals | none |
| drawing in software | `src/gfx` (headers in `include/gfx`): `libgrbase`'s bitmaps, pixel formats, palettes and blend tables with the handles modules give scripts (`bgd_handles.c`), `libblit`'s blits (with `g_blit_<platform>.c`), `libdraw`'s primitives, `libfont`'s fonts, the effects of `mod_effects` and the path finding of `mod_path`. The libraries keep their exports (`libgrbase` also the `ALPHA_STEPS` global, which bgdcore reads through `gr_alpha_steps`); `libdraw` stays as an empty module, since DCBs import it by name; `mod_effects` and `mod_path` read their parameters. `mod_blendop` was already glue over the blend tables | none: they take bitmaps |
| DES | `core/common/b_crypt.c` (`mod_crypt`'s engine), over libdes or OpenSSL; bgdc also compiles it | none: they take handles |
| the processes | `src/proc` (`include/bgc_proc.h`): the instances with their memory, lists and family (`instance.c`), the scheduler that runs one `FRAME` of every process by priority with the modules' frame hooks (`scheduler.c`), the hooks the modules give processes and the model of the locals every instance starts from (`proc_state.c`), and the allocator of their memory (`bgd_lowmem.c`, low addresses where pointers must fit in 32 bits, with `bgd_lowmem_<platform>.c` on PS4 and PS5). bgdrtm fills the model from the DCB and the hooks as it loads the modules, and gives the scheduler the interpreter (`instance_executor`, set in `bgdrtm_entry`); without it, a process runs its native function only | none: they are the runtime's own |
| the program | `src/program.c` (`include/bgc_program.h`): the processes (`procs`), the globals, the types and variables by name (the varspaces of `dcb`), the identifiers and the system functions the program calls, read from the DCB by `dcbr.c` (from a file, or from the memory of a native build); and what walks the types: the struct copy (`copy.c`) and `SAVE`, `LOAD`, `FWRITE` and `FREAD` (`varspace_file.c`) | none |
| the modules | `src/modules.c` (`include/bgc_modules.h`): what each imported module gives (`BGC_MODULE`): its variables resolved by name in the program (fixups), its functions with the codes the program calls them by (`sysproc_get`), its hooks and its start (`bgc_module_load`, then `bgc_modules_ready`). bgdrtm finds the modules, as shared libraries or in the static table of `fake_dl.h`, and hands them over (`core/bgdrtm/src/sysprocs.c`); the table stays out of bgdcore, which the modules link | none |
| the runtime's base | the start and end of a program (`misc.c`: the arguments, `OS_ID`, the platform's own start in `misc_<platform>.c`, the modules' end), the frame pace (`frame_pace.c`), fixed point and its sine tables (`fmath.c`), the installing of translated processes (`native.c`) and the return from a process (`instance_go_leave`). No module links bgdrtm any more: bgdrtm keeps the interpreter (installed with `interpreter_install`), finding the modules and the debugger's mnemonics | none |
| `mod_proc` | the signals and what a process ignores of them, `GET_ID`, `EXISTS`, `GET_STATUS`, `LET_ME_ALONE` and `EXIT` (`src/proc/signals.c`, `bgc_proc.h`; the constants in `bgc_signals.h`, which bgdc reads too). The engine takes where the module's own locals are (`BGC_PROC_LOCALS`), which the module gives from its fixups; the module reads the parameters and the strings | none |
| `mod_timers` | the `TIMER` global from a clock (`src/proc/timers.c`); the module reads SDL's or the console's clock in its frame hook | none |
| the strings | `strings.c` (`core/include/xstrings.h`): the table of string slots with their usage counts that bgdrtm and every module use, the DCB's literals, and the character tables of `UCASE` and `LCASE` (`core/common/xctype.c`, which bgdc also compiles) | none: they are the runtime's own |

String arguments (`S` in the table) reach the C function as `const char *`;
the native code discards them after the call, as the glue does. A string
result is a `malloc`'d `char *` that the runtime adopts as a string
(`string_adopt`). `UCASE`, `LCASE` and `STRCASECMP` take the runtime's
character tables as an argument (`VMN_STR_UCASE` and the others in
`vm_native.h`). Since the interpreter's own conversions (`INT2STR`,
`FLOAT2STR`) go through `string_itoa` and `string_ftoa`, they run bgdcore too.
`mod_mathi`'s own `COS` to `ATAN2` are declared to return a float but return
an int; they keep doing so, and are not called directly.

Every module that moves gets a program in `tests/native` first. Its output
with `bgdi` must not change with the move: keep a `bgdi` built before it and
run `tests/native/compare_interpreters.cmake`, which compares two
interpreters on every program of `tests/native`:

```shell
cmake -DBGDC=build-static/core/bgdc/src/bgdc -DOLD=/path/to/old/bgdi \
      -DNEW=build-static/core/bgdi/src/bgdi -P tests/native/compare_interpreters.cmake
```

The native build of each program must then print the same as `bgdi`
(`ctest -R native`).

Shared builds find their modules only once installed, so ctest does not run
`tests/native` with them. `tests/native/shared` holds the programs that need a
module only shared builds have (`mod_mathi`); compare two installed shared
builds with `-DSHARED=ON`, using the installed `bgdc`:

```shell
cmake --install build-shared --prefix /tmp/after
cmake -DBGDC=/tmp/after/bgdc -DOLD=/tmp/before/bgdi -DNEW=/tmp/after/bgdi \
      -DSHARED=ON -P tests/native/compare_interpreters.cmake
```

## What is verified

- `tests/native` has console programs that cover integer, unsigned, word, byte
  and float arithmetic, strings and string `switch`, loops and `switch`,
  functions and recursion, arrays, structs and pointers, processes with
  `FRAME`, priorities, signals, `father`/`son`, remote locals, `ONEXIT`, `CLONE`,
  `FRAME(n%)`, `get_id` and `CALL label`, files embedded in the DCB, and
  bgdcore's modules (`math`, `rand`, `strfun`, `strnum`, `time`, `memsort`,
  `regex`).
  Each one must print the same as `bgdi` and exit with the same code; the
  native game runs in an empty folder, so it cannot find a DCB on disk. With `instance_go_interpret` under a debugger,
  none of them ran a single interpreted instruction before mode L; with it,
  `stackdepth.prg` does on purpose (an `ONEXIT` entered in the middle of an
  expression).
- `tests/native/sched.prg`: the order processes run in each frame, priorities
  changed on the way, `FRAME` with percentages, the family locals, signals to
  one process, a tree, a type and all, `SIGNAL_ACTION`, states,
  `LET_ME_ALONE`, `ONEXIT` and `EXIT` with a code. With the scheduler apart
  from the interpreter, `bgdi` prints the same as before, static and shared,
  all ports built it, and Zeebo prints in zeebx what it printed before; and
  again with the processes moved into bgdcore.
- `tests/native/runtime.prg`: `ADVANCE`, `XADVANCE`, `GET_ANGLE` and
  `GET_DIST` without a video mode (fixed point), a function that waits frames
  while its caller waits for its value, one that ends at once, both with
  `ONEXIT`, and `OS_ID` and `ARGC`. With the runtime's base in bgdcore and the
  modules linking bgdcore alone, `bgdi` prints the same as before, static and
  shared, all ports built it, and Zeebo prints in zeebx what it printed
  before.
- Without the interpreter: every program of `tests/native` is also built
  `--standalone` in static builds (`native.standalone.*`) and prints what
  `bgdi` prints; `stackdepth.prg` covers an `ONEXIT` entered in the middle of
  an expression. Each links only the modules it imports: `sched.prg`
  (`mod_say`, `mod_proc`) is 0.4 MB on macOS arm64, against 4.5 MB with the
  interpreter and every module. `scripts/native.cmake --standalone` built
  `sched.prg` and the `fire.prg` demo for Linux, Windows and Zeebo with no
  interpreter in the executable; `sched` prints in Linux (in Docker) and
  Zeebo (zeebx) what `bgdi` prints, and `fire` draws its fire in zeebx. The
  ports built as before without it. No other console has been built
  standalone, and the Windows executables have not been run. A project
  written by `bgdc --project --standalone` (`native.standalone.project`,
  `native.standalone.project_files`) prints what `bgdi` prints; built with
  its own CMakeLists (`sched.prg`, `static`, locally) and its `build.cmake`
  (Zeebo, in Docker), it printed what `bgdi` prints.
- Without a display (Linux in Docker, CI), SDL starts no video and the
  graphics modules' frame hook locked a screen that did not exist: `bgdi`
  crashed on `gfx.prg` and `runtime.prg`, the first tests to load those
  modules without a video mode. The lock now fails without a screen
  (`gr_lock_screen`), and the frame is not drawn. In the Linux image (arm64
  here), every test passes.
- `tests/native/model.prg`: copies of structs that hold strings, nested structs
  and arrays of them (each copy keeps its own strings), and `SAVE`, `LOAD`,
  `FWRITE` and `FREAD` of those types. With the program's model in bgdcore,
  `bgdi` prints the same as before, static and shared, all ports built it,
  and Zeebo prints in zeebx what it printed before.
- `tests/native/signals.prg`: what each signal does to a process state, what
  `SIGNAL_ACTION` ignores when set on one process, a type or all, for each
  signal and its tree, what `FORCE` overrides, what `SIGNAL` returns,
  `EXISTS`, `GET_ID`, `GET_STATUS`, `LET_ME_ALONE`, `EXIT` with a message and
  the timers. With the engines of `mod_proc` and `mod_timers` in bgdcore,
  `bgdi` prints the same as before, static and shared, all ports built it,
  and Zeebo prints in zeebx what it printed before.
- `tests/native/gfx.prg`: drawing in maps of 8, 16 and 32 bits without a
  video mode (primitives, the system font, blits with angle, size, mirrors
  and translucency, every effect and blur, blend tables, paths, DES and
  triple DES), with a sum of the pixels or bytes of each part. With no video
  mode `rgb()` has no pixel format, so the colors are written as numbers.
  With drawing moved into bgdcore, `bgdi` prints the same as before on every
  program of `tests/native`, and so does the shared build (`shared` preset)
  against one built from before the moves, `shared/mathi.prg` included. All 19
  ports and the libretro core built it; on Zeebo, in zeebx, it prints what
  the host prints, triple DES included (it seemed to stop there: zeebx's
  report shows only the first 40 lines of the log).
- `tests/native/strlife.prg`: the life of the strings. It reads the slot
  numbers string variables hold to see that the table does not grow while
  thousands of strings are made and let go (assignments, arrays and types,
  parameters, returned values, processes that end or are killed); a program
  that keeps 5000 strings alive fails the same check. With the strings moved
  into bgdcore, `bgdi` prints the same as before on every program of
  `tests/native`.
- `tests/native/files.prg`: files and folders on disk (text, binary,
  `SAVE`/`LOAD`, compressed files, `GLOB`, `DIRREAD`). With the file layer
  moved into bgdcore, and again with the folders, `bgdi` prints the same as
  before on every program of `tests/native`; all 19 ports built the program native in Docker, and on
  Zeebo it printed in zeebx the same as the Zeebo interpreter from before the
  move (folders, moving and removing failed there, before and after). The
  Zeebo port now does them through BREW's `IFileMgr` (`ports/zeebo/README.md`),
  and the program prints in zeebx what the host prints. On the consoles
  whose C library has no `glob(3)` (`nx_glob.c`: Switch, Dreamcast, Wii, PS2,
  Vita, PS3, PS4, PS5, Zeebo), a pattern without a folder gave names with a
  `.` in front (`.moved.txt`), so `GLOB` saw no folders or sizes, and a
  pattern with letters matched nothing (`DIRREAD` makes each letter a
  `[aA]` class, which it did not read); both are fixed, and checked in zeebx
  only.
- `tests/native/strswitch.prg`: a string `switch` with 10000 strings alive.
  `CASE` on strings also discarded the value under the stack, at the top of
  a statement the stack's header (8192 on 64-bit hosts), taken for a string
  id; the interpreter crashed on this program before the fix.
- `tests/native/reuse.prg`: instances that get a spare start with their
  declared values, a child whose caller was killed while it waited doesn't
  return to the instance that got its caller's memory, and `CLONE` copies.
- `bgdc --project`: `native.project` builds the C of a project written from
  `tests/native/time.prg` and compares it with `bgdi`; `native.project_files`
  checks its files and configures its `CMakeLists.txt` (and that it refuses a
  folder that is not a checkout). By hand: the project's CMakeLists built the
  macOS game (`--local`), `build.cmake` built the PSP and Zeebo packages in
  Docker, the Zeebo one ran in zeebx as the interpreter's does, and a C with
  another `VMN_FORMAT` stopped the compiler with its message.
- `tests/native/stackdepth.prg` covers what mode L does apart: calls that
  wait in a `FRAME` with values under them, the return value a child writes
  to its caller's stack, a process killed in the middle of an expression and
  one killed while it waits, `CLONE`, `switch` and nested calls. Every
  program of `tests/native` passes with bgdc's default (31 of 32 processes in
  L: the other one has `CALL` label) and
  with `BGDC_NATIVE_MODE=P`, and the interpreter prints the same as before
  the change. The self-test program, built native in mode L for PS3, gave
  the host's output in RPCS3; for PSP it was built, not run.
- `tests/native/math.prg` calls every `mod_math` function, with edge cases
  (NaN, infinity, coordinates near the `int` limits). `bgdi` printed the same
  44 lines before and after the functions moved to bgdcore, and the native
  game, which calls them directly, prints the same as `bgdi`.
- `tests/native/time.prg` (fixed timestamps, `%` at the end, a result too
  long for the buffer, before 1970) and `tests/native/shared/mathi.prg` (every
  `mod_mathi` function, its int results read through a pointer). With shared
  modules on macOS, the interpreter from before bgdcore and the current one
  print the same on all 13 programs; native games built with shared modules
  have not been run.
- `tests/native/strfun.prg` covers the string functions that return strings
  and `STRCASECMP` (negative positions, bytes above 127, numbers at the
  limits). Every program of `tests/native` printed the same with the `bgdi`
  from before bgdcore and the one after the move
  (`compare_interpreters.cmake`).
- `tests/native/rand.prg` (a seeded sequence, ranges in either order, a range
  wider than `RAND_MAX`) and `tests/native/strnum.prg` (empty strings, signs,
  bytes above 127, `FIND` from the end) printed the same with `bgdi` before
  and after the move, and the native builds print the same as `bgdi`.
- A loop of `sqrt`, `sin`, `cos`, `abs`, `fget_dist` and `get_distx`, 3 million
  times, ran in 0.16 s native and 0.32 s with `bgdi` on an Apple Silicon Mac.
- Moving the instructions into `vm_ops.h` left `interpreter.o` the same size,
  and these programs print the same as before the change.
- A loop-heavy test program (100 million rounds of integer arithmetic, an
  array of 1000 updated 10000 times, 15 million `sqrt` in a float sum,
  recursive `fib(31)`; not in the repository), on an Apple Silicon Mac:

  | Build | Interpreted | Native, mode P | Native, mode L |
  |---|---|---|---|
  | macOS, clang, `-O3` | 4.00 s | 1.01 s | 0.61 s |
  | Linux arm64 in Docker, GCC 11 | not timed | 0.95 s | 0.80 s |
  | macOS, with spare instances | 3.83 s | not timed | 0.40 s |

  By part, on macOS (mode P, then L): the integer loop 0.49 s, 0.19 s; the
  float sum 0.15 s, 0.03 s; `fib(32)` 0.51 s, 0.50 s; the array
  (30000 rounds) 0.17 s, 0.24 s. The array is slower in L there, though its
  loop is shorter and all in registers: on macOS every store through a
  pointer converts the address for the low arena (`bgd_lowmem.h`), and
  Linux, where it does not, has the array faster in L (0.08 s, against
  0.12 s). Calls gained nothing from mode L: most of their time went to
  allocating and freeing the instance. The runtime now keeps up to 8
  destroyed instances of each process (64 in all) and gives them to the next
  ones (`instance.c`): `fib(35)` alone went from 2.44 s to 0.73 s native, and
  from 2.60 s to 1.17 s interpreted. Before the status checks went after stores and calls only, the
  whole program took 1.86 s native. The ratio will vary with the program:
  time spent in modules (drawing, sound) does not change.

## Limits

- Ports: `scripts/native.cmake` has built `tests/native/time.prg` for Switch,
  PS2, PS3, PS4, PSP, Vita, Dreamcast, Wii, Xbox, Xbox 360, Android, Pandora,
  Zeebo and Windows, and `BENNUGD_NATIVE_PRG` built a game for the web.
  Linux arm64 (all of `tests/native`, in Docker), macOS, and PSP, Dreamcast,
  Wii, Switch, PS3, Vita and Zeebo in emulators have run one ("Running on a
  target"); no console has. iOS, tvOS (`ios`, `tvos`: an unsigned `bgdi.app`
  for devices) and PS5 (`ps5`: the title folder's zip and the payload
  `bgdi.elf`, both the game) have been built native in Docker, not run: this
  Mac has no Xcode, so no simulator, and there is no PS5 emulator here.
- PS5, iOS and tvOS keep `bennugd64` as their run-time folder (on iOS and
  tvOS it is inside each app's own sandbox). The PS5 title shows the game's
  title (`param.json`), but keeps BennuGD64's title ID, `PPSA64001`, and its
  folder: a native game installs over BennuGD64's title, and over another
  native game's.
- Xbox 360 (`xenon.elf` for XeLL) has no title in its package: it has
  nowhere to put one. Zeebo's `.mif` format is not public: the script that
  writes the title follows the layout zeebx reads (`zeebx-core`,
  `formats/miffile.rs`); zeebx still finds the applet in the rewritten file,
  but it doesn't show the name, and no console has shown it. The Xbox title
  has been checked in the built `default.xbe` and the PS2 IDs in the ISO, not
  on an emulator or console.
- The DCB goes in the C as one byte per `0x..` literal. A DCB with large
  embedded assets makes a large C file that is slow to compile; it has only
  been tried with the test programs (up to 67 KB).
- No debugger: `bgdi-debug`, `--debug` and breakpoints use the interpreter.
  `SENTENCE` only records the line for error messages.
- `bgdc --libmode` libraries (`.dcl`) are not translated.
- `GET_ID(TYPE main)` gives every process, as `GET_ID(0)` does: `MAIN` is the
  first process bgdc makes (`core/bgdc/src/main.c`), so its type is 0, which
  `GET_ID` takes as any (`bgc_proc_get_id`). The code is the one `mod_proc`
  had; it has not been compared with BennuGD's.
- A pointer store still converts addresses (`bgd_vm_ptr`) where the low arena
  is used (64-bit macOS); processes with `CALL` label stay in mode P.

## Next steps

1. Run the native packages on real consoles and on the ports no emulator
   here runs (PS2, PS4, Xbox, Android...).
2. A C project that links an installed runtime instead of building through a
   checkout (`bgdc --project` builds through one, "A C project"). Each
   platform would need its whole static library set installed with it (SDL
   and the rest); it gets simpler once the engine lives in bgdcore (item 4).
3. Cheaper code: what is left of a call between processes (ids, lists by
   id, type and priority, hooks) runs in the runtime, for native code and the
   interpreter alike. Status checks after calls and writes only, the stack
   values in C locals and spare instances are done.
4. Move more modules into bgdcore. The modules that only compute
   (`mod_math`, `mod_mathi`, `mod_rand`, `mod_string`, `mod_time`) are there,
   and the engines of `mod_mem`, `mod_sort` and `mod_regex`, whose glue keeps
   the DCB data, globals and allocator, with the files, the folders and the
   strings the modules build on, drawing in software (bitmaps, blits,
   primitives, fonts, effects, paths), DES, and the engines of `mod_proc` and
   `mod_timers`. The rest reach further into the runtime: video, rendering,
   scroll, sound and input (SDL). The processes (instances and the scheduler
   that runs one frame of every process, with the modules' frame hooks) are
   in bgdcore, and the interpreter is one way to run a process, as a native
   function is (`instance_executor`), with the program's model (processes,
   globals, types) read from the DCB, and the registration of its modules. A
   native game can be built without the interpreter and bgdrtm
   (`--standalone`, "Without the interpreter"), with only the modules it
   imports, and so can a `bgdc --project` (`--standalone`).
