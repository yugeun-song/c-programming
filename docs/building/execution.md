# Running and debugging programs

## Start with a working preset

Run `./build.sh -h` to see the preset names and the tools that are installed. Use
`./build.sh list` to find the program name for `TARGET`. On Windows, use `./build.ps1`.

On a Linux host with an AArch64 toolchain and `qemu-aarch64`, the first command below
checks the setup. The second configures the preset, builds the program, and runs it.
`check` builds and tests every linkable profile for that preset.

```sh
./build.sh doctor aarch64-linux-clang
./build.sh run aarch64-linux-clang TARGET=std/hello_world
./build.sh check aarch64-linux-clang
```

## Change the toolbox or runner

| Option | Use |
|---|---|
| `CC`, `TRIPLE`, `LD`, `SYSROOT` | Choose a compiler, target, linker, or build SDK. |
| `QEMU_SYSROOT` | Point QEMU to the guest's dynamic loader and libraries if these use a different directory from the build SDK. |
| `QEMU_USER=on` | Run Linux programs under QEMU even when the host and target CPUs match. |
| `RUNNER=<command>` | Run with another launcher. The build driver passes the executable path and its arguments as separate words. The same prefix runs registered tests. |

For example, `RUNNER=wine` runs a Windows executable where Wine and the Windows
SDK are available. With a launcher for a VM, arrange for the launcher to transfer
the binary or give the guest access to it. The launcher returns the program's exit
status. A launcher supplied as `RUNNER` selects program execution. Use its own
debugging interface for that program.

## Start a debugger

The build driver builds the program with debug information, starts QEMU when needed,
and connects the client in the current terminal. Set `DEBUGGER=lldb` to use an LLDB
build with the `qemu-user` platform plugin.

```sh
./build.sh debugger aarch64-linux-clang TARGET=std/hello_world DEBUGGER=lldb
```

For a client in another terminal, start QEMU with a new Unix socket in a private directory.
The command prints the path to the built executable and the socket.

```sh
socket_dir=$(mktemp -d)
./build.sh debugger aarch64-linux-clang TARGET=std/hello_world GDB_SOCKET="$socket_dir/program.sock"
```

Open the printed executable in the debugger. For LLDB, run these settings before
opening the executable.

```text
settings set platform.plugin.qemu-user.architecture aarch64
platform select qemu-user
```

Replace the placeholder socket path with the one printed in the first terminal.

| Task | GDB | LLDB |
|---|---|---|
| Connect | `target remote /path/to/program.sock` | `process connect -p gdb-remote unix-connect:///path/to/program.sock` |
| Stop in the C program | `break main` and `continue` | `breakpoint set -n main` and `continue` |
| Inspect the code | `disassemble /s main` | `disassemble -n main` |

On Apple Silicon macOS, use `./build.sh debugger aarch64-macos-clang TARGET=std/hello_world`
to use the native LLDB workflow. That preset uses the macOS SDK on the build host.
