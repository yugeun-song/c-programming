# Running and debugging programs

Run `./build.sh -h` to see the preset names. On Windows, use `.\build.ps1`.
Use `python3 scripts/tools.py list` to find the program name for `TARGET`.
The same build commands work with `python3 scripts/build.py`.

```sh
./build.sh debug aarch64-linux-clang TARGET=std/hello_world
python3 scripts/runtime.py run bin/aarch64-linux-clang/debug/std/hello_world

./build.sh check aarch64-linux-clang &&
  python3 scripts/runtime.py test aarch64-linux-clang
```

On Linux, the runtime CLI uses QEMU user mode for a Linux binary of another
architecture. Add `--qemu-user` to force emulation or `--sysroot <dir>` to select
the guest libraries. Use `--runner wine` to launch a previously built Windows
executable. An external launcher receives the executable path followed by any
arguments after `--`.

## Start a debugger

GCC builds use GDB and Clang builds use LLDB. Use `--debugger <name-or-path>`
to select a compatible client. On Apple Silicon the native
`aarch64-macos-clang` preset uses the macOS host SDK.

```sh
python3 scripts/runtime.py debug bin/aarch64-linux-clang/debug/std/hello_world
./build-debug.sh x86_64-linux-gcc std/hello_world
```

Use `debug.sh` and `debug.ps1` to debug an existing binary. Use
`build-debug.sh`, `build-debug.ps1`, or `python3 scripts/build_debug.py` to build
one target first. The build defaults to Debug. Pass `--profile release` or
`--profile sanitize` to choose another profile. Both kinds of wrapper pass
arguments after `--` to the program.

On Windows, run or debug Windows binaries directly. To use a Linux build in the
WSL copy made by `build.ps1`, pass `--wsl` or `--wsl-distro <name>` to
`scripts/runtime.py` or a debug wrapper. If the build used `WSL_DIR=<dir>`, pass
the same Linux path as `--wsl-dir <dir>`. Binary paths are relative to that
copy. Run `.\build-debug.ps1 x86_64-linux-gcc std/hello_world --wsl` to copy,
build and debug in the default distribution.

For a separate client, open the QEMU GDB stub with `--socket <path>`. Connect
with `target remote <path>` in GDB or `process connect -p gdb-remote
unix-connect://<path>` in LLDB. Before opening the binary in LLDB, set
`platform.plugin.qemu-user.architecture` and run `platform select qemu-user`.
The helper sets both in the LLDB session it opens. For an existing stub, pass
`--connect <endpoint>`, with `--qemu-user` for the LLDB QEMU user platform.

Use `break main` in GDB or `breakpoint set -n main` in LLDB before continuing.
Use `disassemble /s main` or `disassemble -n main` to see the instructions.
