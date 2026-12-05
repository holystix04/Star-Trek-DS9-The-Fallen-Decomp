# Star Trek: Deep Space Nine – The Fallen Decompilation

This repository is a decompilation of *Star Trek: Deep Space Nine – The Fallen* (The Collective, 2002) back to C++.

The game runs on Unreal Engine 1, build 338, as an 8-bit (ANSI) build. Its native binaries were compiled with Visual C++ 6.0 SP3 (`c2.dll` 12.00.8447, `link` 6.00.8447). This project rebuilds them from source with that same compiler, and every function is scored against the original machine code. The binaries are:

- **The game runtime:**
  - `Core.dll`, `Engine.dll` (with The Collective's game code, the `CTVE_*` classes) and `Render.dll`;
  - the C3D library, The Collective's mesh and animation code, a static library linked into `Engine.dll`, `Render.dll` and `Miles.dll`;
  - `Window.dll` and `WinDrv.dll`;
  - `D3DDrv.dll`, `OpenGLDrv.dll`, `SoftDrv.dll`, `GlideDrv.dll` and `MeTaLDrv.dll`;
  - `Miles.dll`, `IpDrv.dll` and `Fire.dll`;
  - `DS9.exe`.
- **The Miles Sound System:** `Mss32.dll`, the third-party audio library the game ships with.
- **The editor tools:** `UCC.exe`, `Editor.dll`, and `UnrealEd.exe`, a Visual Basic 5 front end with its own workflow (`tools/unrealed`).

The UnrealScript packages (`.u`) ship unchanged. The only UnrealScript work is a header generator (`tools/gen_classes`) that writes the C++ headers of the native classes from the packages.

**This repository holds no game files.** To build anything you need your own copy of the game. The build reads it locally and never copies any of it into the repository.

[`progress/PROGRESS.md`](progress/PROGRESS.md) records how far each binary has come.

## Two builds

| | `ninja` (matching build) | `ninja release` (release build) |
|---|---|---|
| Purpose | measure our code against the original | get the game's binaries, built from our source |
| How it links | our objects laid out at the original addresses, with the original's linker-generated parts delinked from the game files (Ghidra) | our objects linked the ordinary way |
| Output | `build/<Module>/`, compared byte by byte with the original | `build/release/system/` |

The release build uses our source for every binary whose source files are all swapped in. Today that is every runtime binary and `UCC.exe`; `Editor.dll` and `Mss32.dll` still link some original objects in the matching build, so they are left out. The release build takes only two things from your game files, at build time:

- **the resources** (icons, dialogs, menus);
- **one third-party library with no source:** the S3TC texture compressor inside `Engine.dll`.

The release binaries keep every original export name and ordinal, so they are drop-in replacements for the game's. Every function's code is the original's, but the layout of each file is the linker's own, so the files aren't byte-identical.

## Building from a fresh clone

These steps are for Linux; the Windows tools run under Wine.

### 1. What you need

**Your own files:**

- **The game, installed.** The default location is `~/games/DS9TheFallen`; set `STDS9_GAME_DIR` for another.
  - Its binaries must be the versions listed in [`config/game.sha1`](config/game.sha1).
  - `DS9.exe` may be the retail one or the common no-CD-patched one; the build restores the retail bytes in its own copy.
  - The game's `system/MSVCRT.DLL` is used to run the compiler (see step 3).
- **The DirectX 7 SDK**, with `Inc/` and `Lib/` (Microsoft's, not redistributable).
  - The build uses five headers (`d3d.h`, `d3dcaps.h`, `d3dtypes.h`, `d3dvec.inl`, `ddraw.h`) and `Lib/dxguid.lib`.
  - They must match [`config/toolchain/directx7.sha256`](config/toolchain/directx7.sha256).
- **Optional: the retail disc image.** The test copy's `Maps/`, `Textures/` and `Sounds/` files are checked against [`config/disc_data.sha1`](config/disc_data.sha1), and any that differ are taken from the ISO. The default location is `~/games/DS9TheFallen.iso`; set `STDS9_ISO` for another. It is needed only when your install's data files differ from the disc's.

**Installed programs:**

| Program | Used for |
|---|---|
| `git` | the toolchain is fetched as a sparse Git checkout |
| Python 3.11 or newer | every tool and `configure.py` |
| `ninja` | the build |
| `wine` (with 32-bit support) | runs the VC6 compiler and linker, and the game for testing |
| `gcc`, `make` | build JWasm (the assembler for `Fire.dll` and `Mss32.dll`) |
| Ghidra 12.1.2 and the JDK it needs (21 or newer) | delinks the original binaries; the release build needs it only for Engine's S3TC object |
| `xvfb-run` (e.g. `xorg-server-xvfb`) | optional: runs the smoke test without a window |
| `7z` | optional: repairs the test copy's data files from the disc image |

- Ghidra is expected at `/opt/ghidra`; set `GHIDRA_INSTALL_DIR` for another location.
- Network access is needed during setup only:
  - the VC6 SP3 toolchain, about 131 MB, from a pinned commit of `nolffan/toolchains`;
  - the Ghidra delinker extension;
  - JWasm's source;
  - `objdiff-cli`;
  - a few Python packages.

  Every download is checked against hashes committed in `config/`.

### 2. Clone

```sh
git clone https://github.com/holystix04/Star-Trek-DS9-The-Fallen-Decomp
cd Star-Trek-DS9-The-Fallen-Decomp
```

### 3. Set up the tools (once)

Everything goes into `~/.cache/stds9/` (set `STDS9_CACHE` for another place). Each step checks what it installs and can be run again safely. Paths must not contain spaces.

```sh
tools/setup_toolchain                        # VC6 SP3, its Wine prefix, a test compile
tools/setup_directx --from /path/to/DX7SDK   # the SDK's root, holding Inc/ and Lib/
tools/setup_ghidra                           # the pinned Ghidra delinker extension
tools/setup_tools                            # objdiff-cli, JWasm, the emulator's Python packages
tools/setup_references                       # optional: Epic's UT 432 public source, for reference
```

- `tools/setup_toolchain` runs the VC6 programs on the game's own `MSVCRT.DLL`: Wine's own sorts ties differently, which would reorder every linked import table. Use `--msvcrt FILE` to take it from elsewhere, and `--from DIR` to use a VC6 SP3 tree from your own media.
- The Ghidra project lives in `/var/tmp/<user>-stds9-ghidra/`; set `STDS9_GHIDRA_DIR` for another place. Ghidra rejects paths with a component that starts with `.`.
- `UnrealEd.exe` needs the Visual Basic 5.0 SP3 toolchain as well: `tools/setup_vb5` assembles it from the Visual Studio 97 discs (see [`config/toolchain/vb5.toml`](config/toolchain/vb5.toml)). Nothing else needs it.

### 4. Build the binaries

```sh
tools/build_release          # same as: ./configure.py && ninja release
```

- The binaries come out in `build/release/system/`.
- `configure.py` first checks that your game files are the expected versions.
- The first build delinks `Engine.dll` with Ghidra, which takes several minutes. The result is cached in `~/.cache/stds9/orig/`.
- Each binary is checked against the original's export table and imports (`tools/check_release`).

### 5. Try them

Never put the binaries into your own installation of the game. Use the test copy the tools keep in `~/.cache/stds9/game/`. It has its own Wine prefix, and the CD check is satisfied through the registry, so no CD is needed.

```sh
tools/make_test_copy --overlay build/release/system   # the game with our binaries
tools/smoke_test Title M01_KiraL1A                     # load maps and watch for errors
```

- The smoke test compares the game's log with a baseline taken from the original binaries. Record that baseline once, on a fresh test copy: `tools/make_test_copy --clean && tools/smoke_test --record-baseline`. Without a baseline, it still fails on crashes, dialogs and `Critical` lines, and only reports other errors.
- `tools/build_release --smoke` builds, makes the test copy and runs the smoke test on every map in one go.
- To play, run `DS9.exe` from `~/.cache/stds9/game/system/` with `WINEPREFIX=~/.cache/stds9/wine-game`.

## Working on the code

### The matching build

`./configure.py && ninja` builds what contributors work against:

- it delinks every original binary with Ghidra (`tools/delink`);
- it lays our compiled objects out at the original addresses;
- it compares each result with the original (`tools/compare_image`).

Each binary is described by `config/<Module>/module.toml`: its source files (units), their address ranges and how it is linked. Every binary but `Fire.dll` was an incremental link, so it is rebuilt in a *frozen layout*: every byte is delinked from the original, and each of our objects is placed in the original's slots (`tools/place`).

- **Source lives in `src/`**, laid out as the original tree (`src/Core/Src/UnObj.cpp`, `src/Engine/Src/UnActor.cpp`, `src/C3D/src/C3DFile.cpp`, …). C++ is compiled as if from the original's `D:\Unreal_Src338\…`, so `__FILE__` matches.
- **A unit's source is compiled and scored as soon as the file exists.** `swapped = true` in `module.toml` links it in place of the delinked original. A file is swapped in only when it holds every function of the unit.
- **Every decompiled function carries an address annotation** that must agree with `config/`: `// FUNCTION: <MODULE> 0x<address>`, and `// GLOBAL:` or `// VTABLE:` for data.
- **A function that doesn't match** must behave identically and carry `// NONMATCHING: <short reason>`. Check it with `tools/equiv`.
- **Follow Epic's UE1 conventions:** tabs, `INT`/`FString`/`TArray`, `guard`/`unguard` and the `*_API` macros. They change the generated code.
- **Line numbers are part of the code:** `check()` records `__LINE__`, so put `#line <n>` (the original's line) before an assertion.

### Tools

| Tool | What it does |
|---|---|
| `tools/score <Module> [-f] [--unit U]` | per-function match scores (objdiff) for every source file |
| `tools/fdiff <Module> <unit> <symbol\|0xaddress>` | one function, original and ours side by side |
| `tools/equiv <Module> '<name>'` | runs the original and our function side by side in an emulator |
| `tools/compile <Module> <source> <obj>` | builds one source file as ninja does |
| `tools/msvc <tool.exe> [args]` | runs a VC6 tool under Wine with the right prefix, `INCLUDE` and `LIB` |
| `tools/check_annotations <Module>` | checks the address annotations against the original |
| `tools/check_headers <Module>` | lists exported names the module's headers don't declare, or declare differently |
| `tools/check_image <Module>...` | finds references into filler, moved exports and lost strings in a relinked image |
| `tools/check_data <Module> [unit]` | compares the constants, strings and static initialisers of matching functions |
| `tools/gen_classes <Module> [--check]` | writes `src/<Module>/Inc/<Module>Classes.h` from the game's script package |
| `tools/gen_def <Module>` | regenerates `config/<Module>/<Module>.def` from the export table |
| `tools/survey <Module>` | drafts a `module.toml` for a new binary |
| `tools/progress [--append\|--check]` | regenerates `progress/PROGRESS.md` (and a `history.csv` row) |
| `tools/unrealed` | drafts, builds and compares `UnrealEd.exe` |

### Before opening a pull request

Run `tools/check` (with `--smoke` when the change swaps a file into the build). It runs the matching and release builds, checks that no function's score drops below the merge base's, and checks the annotations, the generated headers and the progress log.

## Rules for the repository

1. **Nothing derived from game bytes is ever committed:** no binaries, no delinked objects, no disassembly, no Ghidra projects or exports that contain bytes, no extracted assets. Our own source, config (names, addresses, sizes, split points, types, flags, `.def` files), tools, hash lists and the progress log may be committed.
2. **Never modify the original game install.** Run the game only from the test copy in `~/.cache/stds9/game/`.
3. **Provenance:** Epic's UT 432 public source may be copied and adapted; files derived from it keep Epic's notices. Write every other comment in your own words. Names and signatures found in the binaries' export tables are fine to use.
4. **Progress stays internal.** It is recorded only in `progress/PROGRESS.md` and `progress/history.csv`, and published nowhere else.
5. **No crack or no-CD code.** The target is the unpatched retail `DS9.exe`; the test copy satisfies the CD check through the registry.
6. **Toolchains are never committed:** not VC6, not VB5, not the DirectX SDK.
