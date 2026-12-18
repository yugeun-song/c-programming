# c-programming

C study sources on memory layout, type behavior, portability, and optimization tactics, together with the C coding style guide ([`docs/coding-style.en.md`](docs/coding-style.en.md), Korean edition: [`docs/coding-style.ko.md`](docs/coding-style.ko.md)) shared across these repositories.

## Targets

CMake presets cover Linux, FreeBSD, OpenBSD, NetBSD, macOS (`aarch64`), and Windows (`x86_64`). They use GCC or GNU-driver Clang (`clang`) with `Ninja Multi-Config`.

- Linux cross presets (`aarch64`, `riscv64`, `riscv32`) use GCC cross toolchains or Clang + `lld`. Clang takes the sysroot of the matching GCC cross toolchain: the one that `<triple>-gcc -print-sysroot` reports, else the directory of the C library that it links, such as `/usr/aarch64-linux-gnu` (`SYSROOT=<dir>` overrides it).
- Windows builds use GNU-driver `clang` and `lld-link` against the MSVC C runtime and UCRT, never `cl.exe` or `link.exe`; macOS builds use `clang` against `libSystem`. Without `clang` on `PATH`, Windows uses the "C++ Clang Compiler for Windows" of the newest Visual Studio, which `vswhere` finds, else a registered LLVM install, and `llvm-rc` next to that clang. `build.ps1` likewise falls back to the `cmake` and `ninja` that Visual Studio installs.
- The `aarch64-macos-clang` preset builds on macOS with the system SDK and runs natively on Apple Silicon. For other targets, a host can cross-build with the corresponding toolchain and SDK. A Linux host can build `x86_64-windows-clang` with `SYSROOT=<dir>` that holds the `VC/` and `Windows Kits/` of a Visual Studio install.
- `./build.sh -h` (`./build.ps1 -h` on Windows) lists the presets whose tools the host has and what the others lack. `./build.sh doctor [preset]` checks each tool, the C library, and the build tools of a preset (of every preset without one), and names the install command of the host's package manager (`pacman`, `apt-get`, `dnf`, `zypper`, `apk`, or `pkg`) for each missing one.

Before `project()`, CMake finds the compiler, linker, and sysroot required by
the preset. For GCC cross builds it checks the predefined macros of the
candidate compilers on PATH. For Linux cross builds with Clang, it selects lld
and can discover the target sysroot from the matching GCC toolchain. The build
script, Visual Studio, and `cmake --preset` use the same discovery. Use `CC=` in the build script or `-DPROJECT_CC=` with CMake to
select a compiler explicitly.

CMake checks the selected compiler and target during configuration. The
compiler and linker report missing headers, startup objects, SDKs, or
libraries during configuration or build. Run `./build.sh doctor <preset>` to
check the C runtime separately. Presets clear `CFLAGS`, `LDFLAGS`, and
`CMAKE_TOOLCHAIN_FILE` and neutralize `CCC_OVERRIDE_OPTIONS`.

With no preset, the build driver selects the actual host architecture, OS,
and native compiler. POSIX hosts use the configured `CC` or the system `cc`.
Windows uses GNU-driver Clang by default. A missing native preset or tool
makes the build fail with its cause. For a cross build, name the target preset
or give `CC=<compiler>` or a Clang `TRIPLE=` explicitly. The configure checks
the architecture, OS, and compiler family from the compiler’s predefined macros.

### Shell completion

Run `source scripts/shell-completion.sh` in Bash or Zsh from the repository, or
`. .\scripts\shell-completion.ps1` in PowerShell. Then use Tab after `build.sh`
or `build.ps1` for commands, presets, options and values such as `TARGET=` and
`PROFILE=`. Bash and Zsh also complete paths for image and SDK options.

With `argcomplete` installed, the same Bash or Zsh script enables Tab completion
for `./scripts/runtime.py` and `./scripts/tools.py` when run from the checkout.

## Toolchain families

GCC presets use GNU BFD, GNU binary utilities, GDB and gprof.
Clang presets use LLD, LLVM binary utilities and LLDB. The native macOS preset
uses the Apple SDK toolchain and its linker. The Windows preset uses the
MSVC ABI and the LLVM tools for that format. Use `doctor` to inspect the
resolved tools. LLDB under QEMU user mode needs its qemu-user platform plugin.

GCC Debug and Sanitize enable gprof where the target runtime supports it.
For Clang timing traces, set `CFLAGS=-fxray-instrument` and
`LDFLAGS=-fxray-instrument` on an XRay-capable target. Run the binary with
`XRAY_OPTIONS="patch_premain=true xray_mode=xray-basic"` and analyze the trace
with `llvm-xray account --instr_map=<binary> <trace>`. To include functions
below the default compiler size threshold, add `-fxray-instruction-threshold=<count>`
to `CFLAGS`.

Explicit linker, assembler and debugger overrides select the requested tool.
A linker or assembler must compile and link the actual target. GDB and LLDB
must be able to load its symbols to start a debugging session. Object-format
compatibility does not imply support for every instruction, relocation, debug
format or LTO representation. Share ordinary ELF objects or archives between
families only when the target ABI and the options used by both drivers agree.
LTO requires a pipeline that understands the compiler’s intermediate format.
Clang can use BFD for ThinLTO when a compatible LLVMgold plugin is installed.
Use `LTO=off` for a mixed link that works only with ordinary objects.
An explicit `LTO=on` fails if CMake cannot link with LTO.

## Layout

Topic directories appear with their first program; nothing is globbed.

| Path | Contents |
|---|---|
| `math/` | numerical algorithms |
| `memory/` | padding, alignment, object layout |
| `pointer/` | pointer arithmetic and raw memory |
| `std/` | C standard library experiments |
| `tricks/` | language corners that read as puzzles |
| `type/` | type widths, ranges, format specifiers |
| `gcc/` | GCC extensions (Clang builds most of them) |
| `glibc/` | glibc implementation behavior (targeting current glibc 2.44+) |
| `docs/` | C coding style originals (`coding-style.en.md`, `coding-style.ko.md`), agent guides (`agent-rules.md`, `agent-guide.md`), and build/run docs (`building/environments.md`, `building/execution.md`) |
| `CMakeLists.txt` | build configs, program manifest, and the explicit program list |
| `CMakePresets.json` | configure presets per `<arch>-<os>-<compiler>` |
| `build.cmake`, `build.sh`, `build.ps1` | cross-platform build driver (shared with `assembly-language`) |
| `build-debug.{sh,ps1}`, `debug.{sh,ps1}` | shell wrappers for building and launching a debugger on a target |
| `cmake/{platform,flags,presets,toolchain}.cmake` | target probes, flag probing, preset discovery, and the toolchain check |
| `cmake/host.cmake` | the host and its tools, which both the build script and the configure use |
| `cmake/{diagnose,doctor,container}.cmake` | build failure causes, the `doctor` command, and `CONTAINER` |
| `containers/` | `debian`, `fedora`, and `alpine` Containerfiles for `CONTAINER` |
| `scripts/` | `build.py`, `build_debug.py`, `runtime.py`, `tools.py`, `shell-completion.{sh,ps1}`, plus `audit-binaries.py`, `check-asm.py`, `check-column-limit.py`, `target-info.py` |

Built programs go to `bin/<arch>-<os>-<compiler>/<mode>/<dir>/` (with `.exe` and `.pdb` on Windows), and intermediates go to `build/<preset>/`.

## Build and run

All three entry points accept the same arguments from any working directory:

```bash
./build.sh [command ...] [preset] [VARIABLE=value ...]
./build.ps1 [command ...] [preset] [VARIABLE=value ...]
cmake -P build.cmake -- [command ...] [preset] [VARIABLE=value ...]

# Example: cross-build for aarch64 and run it under QEMU user mode
./build.sh release aarch64-linux-gcc TARGET=std/hello_world
python3 scripts/runtime.py run bin/aarch64-linux-gcc/release/std/hello_world

# Example: on Windows, build every supported profile of the default Linux preset in WSL
./build.ps1 check WSL

# Example: on Linux, build every supported profile of the default preset in an Alpine (musl) container
./build.sh check CONTAINER=alpine
```

No command means `all`. Without a preset, the driver detects the host and its compiler. Commands run in the order given, and each ends with a `=>` summary line.

### Variables

A variable that the command line omits keeps the value of the preset, else the default below, else the choice of the toolchain. Each configure passes every value, so omitting a variable later returns it to that value. `-h` prints the full list.

| Variable | Sets | Default |
|---|---|---|
| `PROFILE=debug\|sanitize\|release` | mode of `all` | `debug` |
| `SANITIZE=<list>` | sanitizers of the sanitize mode | `address,undefined` |
| `CC=<name\|path>`, `TRIPLE=<triple>` | C compiler, clang target triple | the preset's |
| `SYSROOT=<dir>` | target sysroot; on Windows the root of `VC/` and `Windows Kits/` | the `SYSROOT` environment variable, else for Clang and another Linux system the sysroot of its GCC |
| `LD=<name\|path>` | linker for `-fuse-ld` | the preset's |
| `CFLAGS=<flags>`, `LDFLAGS=<flags>` | flags after those of the preset | none |
| `LTO=on\|off` | link-time optimization in release | `on` |
| `CRT=dynamic\|static` | Windows C runtime | `dynamic` |
| `VCTOOLS=<dir>`, `WINSDK=<dir>` | Windows VC tools and Windows SDK; exclusive with `SYSROOT` | found by clang |
| `VCTOOLS_VERSION=<ver>`, `WINSDK_VERSION=<ver>` | versions under `SYSROOT` or the SDK | newest |
| `TARGET=<dir>/<name>` | one program to build | every program |
| `JOBS=<n>` | parallel build jobs | Ninja's default |
| `WSL[=<distro>]`, `WSL_DIR=<dir>` | Windows only: run in WSL on a copy of the sources | off; `~/.cache/<repo>` |
| `CONTAINER[=<image>]`, `CONTAINER_ARCH=<arch>` | Linux only: run in a container on a copy of the sources | off; `debian`, the host's architecture |

### Failures

An error in an argument, a variable, a preset, or the environment ends with one `error:` line that names the cause (CMake before 3.29 adds its call stack, because it cannot exit a script otherwise). A failed configure or build keeps its full output and ends with a `=> cause:` block of its first error lines (compiler and linker errors with file and line, missing headers and libraries, CMake errors). The runtime CLI reports program exit status and signals.
Sanitize programs use GNU `addr2line` for GCC and `llvm-symbolizer` for Clang
where the runtime supports an external symbolizer.

### Commands

| Command | Effect |
|---|---|
| `all` | `debug` and `sanitize`, or `release` with `PROFILE=release` |
| `debug`, `sanitize`, `release` | configure `build/<preset>/` and build that mode into `bin/<preset>/<mode>/` |
| `check` | build Debug, Release, and Sanitize when the toolchain supports it |
| `clean`, `distclean` | remove `bin/` and build products. `distclean` also removes `build/`. |
| `doctor` | check the compiler, target SDK, and build tools |
| `help` (`-h`) | list build commands, options, and presets |

Use `python3 scripts/runtime.py --help` to run, debug, or test existing
executables. Use `python3 scripts/tools.py --help` for formatting, static checks,
binary inspection, and editor indexes.

See [Build environments and build types](docs/building/environments.md) for
build profiles (`Debug`, `Sanitize`, `Release`), `WSL`, `CONTAINER`, and Visual
Studio details. See [Running and debugging programs](docs/building/execution.md)
for a first run, custom runners, and opening a QEMU session from a second
terminal.

## Verification

- `./build.sh check` builds every supported profile. `python3 scripts/runtime.py test <preset>` runs the deterministic programs (`memory/struct_padding`, `std/hello_world`, `type/format_string`, `glibc/heap_fragmentation`, `gcc/statement_expression`, `gcc/likely`) with `UBSAN_OPTIONS=print_stacktrace=1`, and with `ASAN_OPTIONS=detect_leaks=1` except on Windows, which has no LeakSanitizer. Deliberate UB/infinite-loop demos (`memory/strict_pointer`, `tricks/comma_operator`) carry `NO_TEST`.
- `python3 scripts/tools.py audit` checks every built ELF binary's architecture, compiler signature, PIE/no-PIE, `GNU_STACK`, `-pg`, ASan, RELRO, and CET notes against the build's `programs.json`.
- `python3 scripts/tools.py --help` lists the formatting and static checks.

## Portability

The build system decides which files compile; each source decides how it adapts.

| Axis | Build system | Source |
|---|---|---|
| Dialect | `DIALECT` (`gnu`, `gcc`, `clang`) | none |
| Libc | `check_symbol_exists` (`HAVE_GLIBC`, etc.) | none |
| OS | `CMAKE_SYSTEM_NAME` and feature probes | feature-test macros on line 1 (`_POSIX_C_SOURCE`, `_DEFAULT_SOURCE`) |
| Architecture | compiler macro probes (never `CMAKE_SYSTEM_PROCESSOR`) | `__x86_64__`, `__aarch64__`, `__riscv` dispatch |

`#error` means "cannot be correct here", never "unrecognized platform". Sources do not repeat build-system gates.

## Adding a program

Place the `.c` file in its topic directory and add one `add_program()` line in `CMakeLists.txt`:

```cmake
add_program(memory/foo.c)                                    # portable, tested by check
add_program(glibc/bar.c WHEN HAVE_GLIBC)                     # environment gate
add_program(gcc/baz.c DIALECT gnu WHEN HAVE_CLOCK_GETTIME)   # dialect and feature gate
add_program(memory/qux.c OPTIMIZED NO_TEST)                  # -O2 in all modes, excluded from the runtime suite
```

## Coding style

All C sources follow [`docs/coding-style.en.md`](docs/coding-style.en.md) ([Korean edition](docs/coding-style.ko.md)). `.clang-format`, `.editorconfig`, `.gitattributes`, `.clangd`, `.ctags.d/default.ctags`, and `ruff.toml` enforce formatting, LF line endings (CRLF only for `.bat`, `.ps1`, and Visual Studio files), and tool parity.

Intentional exceptions (commented in source; do not fix or refactor):

- `memory/strict_pointer.c`: deliberate `restrict` aliasing UB.
- `tricks/comma_operator.c`: deliberate comma-operator infinite loop.
- `gcc/statement_expression.c`: labels and backward jumps inside a statement expression.
