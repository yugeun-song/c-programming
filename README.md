# c-programming

C study sources on memory layout, type behavior, portability, and optimization tactics, together with the C coding style guide ([`docs/coding-style.en.md`](docs/coding-style.en.md), Korean edition: [`docs/coding-style.ko.md`](docs/coding-style.ko.md)) shared across these repositories.

## Targets

CMake presets cover the same OS and architecture matrix as `assembly-language`: Linux, FreeBSD, OpenBSD, NetBSD, macOS (`aarch64`), and Windows (`x86_64`) across `x86_64`, `aarch64`, `riscv64`, and `riscv32`, using GCC or GNU-driver Clang (`clang`) with `Ninja Multi-Config`.

- Linux cross presets (`aarch64`, `riscv64`, `riscv32`) use GCC cross toolchains or Clang + `lld` against the matching sysroot under `/usr/<triple>` (overridable with `SYSROOT=<dir>`).
- Windows builds use GNU-driver `clang` against UCRT; macOS builds use `clang` against `libSystem`.
- `./build.sh -h` (`./build.ps1 -h` on Windows) lists which presets the current host can build and what the remaining presets lack.

Configure stops unless the compiler is GCC (with `-dumpfullversion` matching its macros) or GNU-driver Clang, unless the detected `<arch>-<os>-<compiler>` matches the preset name, and unless macOS/Windows targets use Clang. Presets clear `CFLAGS`, `LDFLAGS`, and `CMAKE_TOOLCHAIN_FILE` and neutralize `CCC_OVERRIDE_OPTIONS`.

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
| `cmake/{platform,flags,presets}.cmake` | target probes, flag probing, and preset discovery |
| `scripts/` | `audit-binaries.py`, `check-asm.py`, `check-column-limit.py`, `target-info.py` |

Built programs go to `bin/<arch>-<os>-<compiler>-<mode>/<dir>/` (with `.exe` and `.pdb` on Windows), and intermediates go to `build/<preset>/`.

## Build and run

All three entry points accept the same arguments from any working directory:

```bash
./build.sh [command ...] [preset] [PROFILE=debug|release] [SANITIZE=<list>] [SYSROOT=<dir>]
./build.ps1 [command ...] [preset] [PROFILE=debug|release] [SANITIZE=<list>] [SYSROOT=<dir>]
cmake -P build.cmake -- [command ...] [preset] [PROFILE=debug|release] [SANITIZE=<list>] [SYSROOT=<dir>]

# Example: cross-build for aarch64 and run under QEMU user mode
./build.sh release aarch64-linux-gcc
qemu-aarch64 -cpu max -L /usr/aarch64-linux-gnu ./bin/aarch64-linux-gcc-release/std/hello_world
```

No command means `all`; no preset means the host default (`<arch>-linux-gcc` on Linux, `x86_64-windows-clang` on Windows). Commands run in the order given, and each ends with a `=>` summary line. Visual Studio 2022+ opens the root directly via **Open a local folder** with the `x86_64-windows-clang` preset.

### Build types

Baseline dialect is GNU11 (`-std=gnu11`), matching the Linux kernel. `cmake/flags.cmake` probes every compile flag under `-Werror` and link flag under `-Wl,--fatal-warnings`, dropping unsupported ones with a configure report. Every mode gets `-Wall -Wextra -pedantic -Wshadow -Wno-unused-parameter -Wformat -Werror=format-security`.

- **Debug**: literal, debuggable machine code — `-O0 -ggdb3 -fdebug-macro -fno-builtin -fno-inline -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-optimize-sibling-calls -fasynchronous-unwind-tables -fno-eliminate-unused-debug-types -fkeep-inline-functions -fkeep-static-functions -fkeep-persistent-storage-variables -grecord-gcc-switches -ffp-contract=off -mno-relax -fno-pie -pg`, with default hardening disabled (`-fno-stack-protector -fno-stack-clash-protection -fcf-protection=none -mbranch-protection=none -fno-ret-protector -U_FORTIFY_SOURCE`), linked `-no-pie -rdynamic -Wl,--build-id`.
- **Sanitize**: Debug plus `-fsanitize=<SANITIZE> -fno-sanitize-recover=all` (`address,undefined` by default). Toolchains that cannot link the sanitizer runtime skip Sanitize with a note.
- **Release**: distribution-grade build — `-O2 -g -fexceptions -fasynchronous-unwind-tables -fstack-protector-strong -fstack-clash-protection -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fcf-protection=full -mbranch-protection=standard -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -DNDEBUG -fPIE`, linked `-pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -Wl,-z,pack-relative-relocs -Wl,--as-needed -Wl,--build-id`, with LTO (`-flto=auto -fno-fat-lto-objects` on GCC, `-flto=thin` on Clang; pass `-DENABLE_LTO=OFF` to disable).

Note that `-pg` in Debug and Sanitize writes `gmon.out` into the current working directory and adds prologue instrumentation; no flag stops GCC strength-reduction (`x / 3`, `x * 5`) or constant folding at `-O0`. `OPTIMIZED` in `CMakeLists.txt` adds `-O2` to one source in every config (`memory/strict_pointer.c` needs `-O2` for its `restrict` violation to appear).

### Commands

| Command | Effect |
|---|---|
| `all` | `debug` and `sanitize`, or `release` with `PROFILE=release` |
| `debug`, `sanitize`, `release` | configure `build/<preset>/` and build that mode into `bin/<preset>-<mode>/` |
| `check` | build every linkable mode and run `ctest` (cross-arch Linux builds run under `qemu-<arch> -cpu max -L <sysroot>`) |
| `audit` | verify built ELF binaries against `programs.json` (`scripts/audit-binaries.py`) |
| `info` | print target triple, probed flags, libc, and detected ISA macros (`scripts/target-info.py`) |
| `disasm` | disassemble `bin/<preset>-<profile>/` programs into `.disasm` files |
| `index`, `compdb` | write `compile_commands.json` (GCC-only flags stripped), `tags`, and `cscope.out` (`compdb` writes only `compile_commands.json`); later builds refresh it when flags change |
| `clean-index` | remove `compile_commands.json`, `tags`, and `cscope.*` |
| `clean`, `distclean` | remove `bin/` and build products (`distclean` also removes `build/`, indexes, tool outputs, and `.cache/`) |
| `format`, `format-check` | run `clang-format -i` or fail if any C source/header needs formatting |
| `check-column-limit` | report lines over 100 columns (`scripts/check-column-limit.py`) |
| `check-asm` | check inline assembly formatting (`scripts/check-asm.py`) |
| `check-agents` | verify `AGENTS.md`, `CLAUDE.md`, and `GEMINI.md` are identical regular files |
| `unused` | unused diagnostics (Clang) and unused functions (Cppcheck) |
| `tidy`, `clangd-check` | run `clang-tidy` or `clangd --check` with the `PROFILE` flags |
| `list`, `help` (`-h`) | list programs or print help and host preset availability |

## Verification

- `./build.sh check` builds Debug, Sanitize, and Release and runs `ctest` over all deterministic programs (`memory/struct_padding`, `std/hello_world`, `type/format_string`, `glibc/heap_fragmentation`, `gcc/statement_expression`, `gcc/likely`) with `ASAN_OPTIONS=detect_leaks=1` and `UBSAN_OPTIONS=print_stacktrace=1`. Deliberate UB/infinite-loop demos (`memory/strict_pointer`, `tricks/comma_operator`) carry `NO_TEST`.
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
