# c-programming

C study sources on memory layout, type behavior, portability, and optimization tactics, together with the C coding style guide ([`docs/coding-style.en.md`](docs/coding-style.en.md), Korean edition: [`docs/coding-style.ko.md`](docs/coding-style.ko.md)) shared across these repositories.

## Targets

CMake presets cover Linux, FreeBSD, OpenBSD, NetBSD, macOS (`aarch64`), and Windows (`x86_64`). They use GCC or GNU-driver Clang (`clang`) with `Ninja Multi-Config`.

- Linux cross presets (`aarch64`, `riscv64`, `riscv32`) use GCC cross toolchains or Clang + `lld`. Clang takes the sysroot of the matching GCC cross toolchain: the one that `<triple>-gcc -print-sysroot` reports, else the directory of the C library that it links, such as `/usr/aarch64-linux-gnu` (`SYSROOT=<dir>` overrides it).
- Windows builds use GNU-driver `clang` and `lld-link` against the MSVC C runtime and UCRT, never `cl.exe` or `link.exe`; macOS builds use `clang` against `libSystem`. Without `clang` on `PATH`, Windows uses the "C++ Clang Compiler for Windows" of the newest Visual Studio, which `vswhere` finds, else a registered LLVM install, and `llvm-rc` next to that clang. `build.ps1` likewise falls back to the `cmake` and `ninja` that Visual Studio installs.
- The `aarch64-macos-clang` preset builds on macOS with the system SDK and runs natively on Apple Silicon. For other targets, a host can cross-build with the corresponding toolchain and SDK. A Linux host can build `x86_64-windows-clang` with `SYSROOT=<dir>` that holds the `VC/` and `Windows Kits/` of a Visual Studio install.
- `./build.sh -h` (`./build.ps1 -h` on Windows) lists the presets whose tools the host has and what the others lack. `./build.sh doctor [preset]` checks each tool, the C library, the runner, and the debugger of a preset (of every preset without one), and names the install command of the host's package manager (`pacman`, `apt-get`, `dnf`, `zypper`, `apk`, or `pkg`) for each missing one.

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
| `docs/` | C coding style originals (`coding-style.en.md`, `coding-style.ko.md`) and agent rules |
| `CMakeLists.txt` | build configs, tests, and the explicit program list |
| `CMakePresets.json` | configure presets per `<arch>-<os>-<compiler>` |
| `build.cmake`, `build.sh`, `build.ps1` | cross-platform build driver (shared with `assembly-language` and `memory-page-commit-test`) |
| `cmake/{platform,flags,presets,toolchain}.cmake` | target probes, flag probing, preset discovery, and the toolchain check |
| `cmake/host.cmake` | the host and its tools, which both the build script and the configure use |
| `cmake/{runner,diagnose,doctor,container}.cmake` | how programs run and get debugged, failure causes, the `doctor` command, and `CONTAINER` |
| `containers/` | `debian`, `fedora`, and `alpine` Containerfiles for `CONTAINER` |
| `scripts/` | `audit-binaries.py`, `check-asm.py`, `check-column-limit.py`, `target-info.py` |

Built programs go to `bin/<arch>-<os>-<compiler>/<mode>/<dir>/` (with `.exe` and `.pdb` on Windows), and intermediates go to `build/<preset>/`.

## Build and run

All three entry points accept the same arguments from any working directory:

```bash
./build.sh [command ...] [preset] [VARIABLE=value ...]
./build.ps1 [command ...] [preset] [VARIABLE=value ...]
cmake -P build.cmake -- [command ...] [preset] [VARIABLE=value ...]

# Example: cross-build for aarch64 and run it under QEMU user mode
./build.sh run aarch64-linux-gcc TARGET=std/hello_world PROFILE=release

# Example: on Windows, build and test the default Linux preset in WSL
./build.ps1 check WSL

# Example: on Linux, build and test the default preset in an Alpine (musl) container
./build.sh check CONTAINER=alpine
```

No command means `all`. Without a preset, the driver detects the host and its compiler. Commands run in the order given, and each ends with a `=>` summary line.

### Variables

A variable that the command line omits keeps the value of the preset, else the default below, else the choice of the toolchain. Each configure passes every value, so omitting a variable later returns it to that value. `-h` prints the full list.

| Variable | Sets | Default |
|---|---|---|
| `PROFILE=debug\|sanitize\|release` | mode of `all`, `run`, `debugger`, `index`, `unused`, `tidy`, `clangd-check`, `disasm` | `debug` |
| `SANITIZE=<list>` | sanitizers of the sanitize mode | `address,undefined` |
| `CC=<name\|path>`, `TRIPLE=<triple>` | C compiler, clang target triple | the preset's |
| `SYSROOT=<dir>` | target sysroot; on Windows the root of `VC/` and `Windows Kits/` | the `SYSROOT` environment variable, else for Clang and another Linux system the sysroot of its GCC |
| `LD=<name\|path>` | linker for `-fuse-ld` | the preset's |
| `CFLAGS=<flags>`, `LDFLAGS=<flags>` | flags after those of the preset | none |
| `LTO=on\|off` | link-time optimization in release | `on` |
| `CRT=dynamic\|static` | Windows C runtime | `dynamic` |
| `VCTOOLS=<dir>`, `WINSDK=<dir>` | Windows VC tools and Windows SDK; exclusive with `SYSROOT` | found by clang |
| `VCTOOLS_VERSION=<ver>`, `WINSDK_VERSION=<ver>` | versions under `SYSROOT` or the SDK | newest |
| `TARGET=<dir>/<name>` | the one program of the build commands, `check`, `run`, `debugger` | every program |
| `ARGS=<arguments>`, `DEBUGGER=<name\|path>` | program arguments and debugger of `run` and `debugger` | none; GDB for GCC, LLDB for Clang |
| `RUNNER=<command>` | command prefix for `run` and the registered tests of `check` | native execution or QEMU user mode where available |
| `QEMU_USER=on`, `QEMU_SYSROOT=<dir>` | force Linux user-mode emulation and locate guest runtime libraries | automatic for a foreign Linux CPU; compiler sysroot |
| `GDB_SOCKET=<path>` | stop a Linux program at startup for an external GDB or LLDB connection | the debugger opens in this terminal |
| `JOBS=<n>` | parallel build jobs and parallel tests of `check` | Ninja's default |
| `WSL[=<distro>]`, `WSL_DIR=<dir>` | Windows only: run in WSL on a copy of the sources | off; `~/.cache/<repo>` |
| `CONTAINER[=<image>]`, `CONTAINER_ARCH=<arch>` | Linux only: run in a container on a copy of the sources | off; `debian`, the host's architecture |

### WSL

On Windows, `WSL` copies the files that git tracks or does not ignore into `WSL_DIR` inside the distribution through a pipe, never through `/mnt/c`, and runs the same command there with the default preset of the distribution. The copy keeps its `build/` and `bin/`, so builds stay incremental, deleted files leave the copy, and the files that git records as executable, such as `build.sh`, stay executable. The script refuses a nonempty `WSL_DIR` that another checkout did not fill. `format`, `index`, `compdb`, and `clean-index` write files for the Windows checkout, so they do not run in WSL. `./build.ps1 -h WSL[=<distro>]` prints this from inside the distribution: where the copy and its programs are (with the `\\wsl.localhost\` path for Windows), what the distribution needs, examples, and the presets that its tools build.

### Containers

On Linux, `CONTAINER` copies the same files as `WSL` into `${XDG_CACHE_HOME:-~/.cache}/<repo>/container/<image>-<arch>/` on the host, starts a rootless podman container (docker when podman is missing) with `--rm`, no network, and only that directory mounted at the same path, and runs the same command there with the default preset of the container. The copy keeps its `build/` and `bin/`, so builds stay incremental and the programs stay visible on the host. `CONTAINER=debian`, `fedora`, or `alpine` builds the image of `containers/<name>.Containerfile` on first use, tagged `localhost/build-cmake-<name>:<arch>-<hash of the file>`, which every project that shares these Containerfiles reuses, so an edited Containerfile builds a new image; any other image reference, such as `docker.io/library/ubuntu:24.04`, needs cmake, ninja, and a compiler. `CONTAINER_ARCH=aarch64` or `riscv64` runs a container of that architecture through the qemu-user binfmt of the host. Images and containers carry the label `build-cmake.managed=true`. `format`, `index`, `compdb`, and `clean-index` do not run there, as in WSL. `./build.sh -h CONTAINER[=<image>]` prints the page from inside the container.

### Failures

An error in an argument, a variable, a preset, or the environment ends with one `error:` line that names the cause (CMake before 3.29 adds its call stack, because it cannot exit a script otherwise). A failed configure or build keeps its full output and ends with a `=> cause:` block of its first error lines (compiler and linker errors with file and line, missing headers and libraries, CMake errors). When `run` or a test of `check` dies by a signal, the script names the signal and its number, or the exit status, then reruns the program in batch mode under the debugger of the selected toolchain, directly or through QEMU user mode. Without a debugger, it prints the command that would print the backtrace. A Windows program that crashes ends with an exception, such as `Access violation`; the script names it and shows the debugging command. `check` names each failed test and how it ended. Sanitize programs use GNU `addr2line` for GCC and `llvm-symbolizer` for Clang where the runtime supports an external symbolizer. No core dump is collected.

### Visual Studio

Visual Studio 2022+ opens the root with **Open a local folder**. Available configure presets support **Debug**, **Sanitize**, and **Release**. Visual Studio lists the Windows preset for **Local Machine**, the Linux and BSD presets for WSL and SSH targets, and the macOS preset for macOS targets, and remembers the preset of each target system. A target system that has none yet starts with the first preset of its list, `x86_64-linux-gcc`; on a machine of another architecture, that configure stops with the presets that build natively there. The configure resolves the toolchain of a preset on the target machine as it does for the build script. The Windows preset sources no MSVC environment, finds clang and, without another ninja on `PATH`, the ninja of Visual Studio, and uses IntelliSense mode `windows-clang-x64`. CMake reports no implicit include directories for a clang with the MSVC ABI, so the configure passes the search list of clang as system include directories, and IntelliSense finds the C runtime and Windows SDK headers. Remote targets copy the sources without `build/` and `bin/` and keep both on the remote side. A Windows sanitize program finds the AddressSanitizer runtime next to itself, because the build copies `clang_rt.asan_dynamic-x86_64.dll` there.

### Build types

Baseline dialect is GNU11 (`-std=gnu11`), matching the Linux kernel. `cmake/flags.cmake` probes every compile flag under `-Werror` and link flag under `-Wl,--fatal-warnings`, dropping unsupported ones with a configure report. Every mode gets `-Wall -Wextra -pedantic -Wshadow -Wno-unused-parameter -Wformat -Werror=format-security`.

- **Debug**: literal, debuggable machine code — `-O0 -ggdb3 -fdebug-macro -fno-builtin -fno-inline -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-optimize-sibling-calls -fasynchronous-unwind-tables -fno-eliminate-unused-debug-types -fkeep-inline-functions -fkeep-static-functions -fkeep-persistent-storage-variables -grecord-gcc-switches -ffp-contract=off -mno-relax -fno-pie -pg`, with default hardening disabled (`-fno-stack-protector -fno-stack-clash-protection -fcf-protection=none -mbranch-protection=none -fno-ret-protector -U_FORTIFY_SOURCE`), linked `-no-pie -rdynamic -Wl,--build-id`.
- **Sanitize**: Debug plus `-fsanitize=<SANITIZE> -fno-sanitize-recover=all` (`address,undefined` by default). When the toolchain cannot link the sanitizer runtime, `all` and `check` skip Sanitize with a note, while the `sanitize` command, `PROFILE=sanitize`, and a Sanitize build preset stop with that reason.
- **Release**: distribution-grade build — `-O2 -g -fexceptions -fasynchronous-unwind-tables -fstack-protector-strong -fstack-clash-protection -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fcf-protection=full -mbranch-protection=standard -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -DNDEBUG -fPIE`, linked `-pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -Wl,-z,pack-relative-relocs -Wl,--as-needed -Wl,--build-id`, with LTO (`-flto=auto -fno-fat-lto-objects` on GCC, `-flto=thin` on Clang; pass `-DENABLE_LTO=OFF` to disable).

Note that `-pg` in Debug and Sanitize writes `gmon.out` into the current working directory and adds prologue instrumentation; no flag stops GCC strength-reduction (`x / 3`, `x * 5`) or constant folding at `-O0`. `OPTIMIZED` in `CMakeLists.txt` adds `-O2` to one source in every config (`memory/strict_pointer.c` needs `-O2` for its `restrict` violation to appear).

### Commands

| Command | Effect |
|---|---|
| `all` | `debug` and `sanitize`, or `release` with `PROFILE=release` |
| `debug`, `sanitize`, `release` | configure `build/<preset>/` and build that mode into `bin/<preset>/<mode>/` |
| `run`, `debugger` | build `TARGET` and run it or open a debugger. Linux cross-CPU runs start QEMU user mode automatically. |
| `check` | build every linkable mode and run registered tests through the selected runner |
| `audit` | verify built ELF binaries against `programs.json` (`scripts/audit-binaries.py`) |
| `info` | print target triple, probed flags, libc, and detected ISA macros (`scripts/target-info.py`) |
| `disasm` | disassemble `bin/<preset>/<profile>/` programs into `.disasm` files |
| `index`, `compdb` | write `compile_commands.json` (GCC-only flags stripped), `tags`, and `cscope.out` (`compdb` writes only `compile_commands.json`); later builds refresh it when flags change |
| `clean-index` | remove `compile_commands.json`, `tags`, and `cscope.*` |
| `clean`, `distclean` | remove `bin/` and build products (`distclean` also removes `build/`, indexes, tool outputs, and `.cache/`) |
| `format`, `format-check` | run `clang-format -i` or fail if any C source/header needs formatting |
| `check-column-limit` | report lines over 100 columns (`scripts/check-column-limit.py`) |
| `check-asm` | check inline assembly formatting (`scripts/check-asm.py`) |
| `check-agents` | verify `AGENTS.md`, `CLAUDE.md`, and `GEMINI.md` are identical regular files |
| `unused` | unused diagnostics (Clang) and unused functions (Cppcheck) |
| `tidy`, `clangd-check` | run `clang-tidy` or `clangd --check` with the `PROFILE` flags |
| `doctor` | what the host has and lacks to build, run, and debug a preset, with install commands; fails when the named or default preset cannot build |
| `list`, `help` (`-h`) | list programs or print help and host preset availability |

See [Running and debugging programs](docs/building/execution.md) for a first run,
custom runners, and opening a QEMU session from a second terminal.

## Verification

- `./build.sh check` builds Debug, Sanitize, and Release and runs `ctest` over all deterministic programs (`memory/struct_padding`, `std/hello_world`, `type/format_string`, `glibc/heap_fragmentation`, `gcc/statement_expression`, `gcc/likely`) with `UBSAN_OPTIONS=print_stacktrace=1`, and with `ASAN_OPTIONS=detect_leaks=1` except on Windows, which has no LeakSanitizer. Deliberate UB/infinite-loop demos (`memory/strict_pointer`, `tricks/comma_operator`) carry `NO_TEST`.
- `./build.sh audit` checks every built ELF binary's architecture, compiler signature, PIE/no-PIE, `GNU_STACK`, `-pg`, ASan, RELRO, and CET notes against the build's `programs.json`.
- `./build.sh format-check check-column-limit check-asm check-agents tidy clangd-check unused` verifies style and static diagnostics.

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
add_program(memory/qux.c OPTIMIZED NO_TEST)                  # -O2 in all modes, excluded from ctest
```

## Coding style

All C sources follow [`docs/coding-style.en.md`](docs/coding-style.en.md) ([Korean edition](docs/coding-style.ko.md)). `.clang-format`, `.editorconfig`, `.gitattributes`, `.clangd`, `.ctags.d/default.ctags`, and `ruff.toml` enforce formatting, LF line endings (CRLF only for `.bat`, `.ps1`, and Visual Studio files), and tool parity.

Intentional exceptions (commented in source; do not fix or refactor):

- `memory/strict_pointer.c`: deliberate `restrict` aliasing UB.
- `tricks/comma_operator.c`: deliberate comma-operator infinite loop.
- `gcc/statement_expression.c`: labels and backward jumps inside a statement expression.
