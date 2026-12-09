# Running and debugging programs

Run `./build.sh -h` to see the preset names. On Windows, use `.\build.ps1`.
Use `python3 scripts/tools.py list` to find the program name for `TARGET`.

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
```

For a separate client, open the QEMU GDB stub with `--socket <path>`. Connect
with `target remote <path>` in GDB or `process connect -p gdb-remote
unix-connect://<path>` in LLDB. Before opening the binary in LLDB, set
`platform.plugin.qemu-user.architecture` and run `platform select qemu-user`.
The helper sets both in the LLDB session it opens. For an existing stub, pass
`--connect <endpoint>`, with `--qemu-user` for the LLDB QEMU user platform.

Use `break main` in GDB or `breakpoint set -n main` in LLDB before continuing.
Use `disassemble /s main` or `disassemble -n main` to see the instructions.
