# Build environments and build types

## Build types

All C sources compile as GNU11 (`-std=gnu11`), matching the Linux kernel. `cmake/flags.cmake` probes every compile flag under `-Werror` and every link flag under `-Wl,--fatal-warnings`, dropping unsupported flags with a configure report. Every mode enables `-Wall -Wextra -pedantic -Wshadow -Wno-unused-parameter -Wformat -Werror=format-security`.

- **Debug**: literal, debuggable machine code (`-O0 -ggdb3 -fdebug-macro -fno-builtin -fno-inline -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-optimize-sibling-calls -fasynchronous-unwind-tables -fno-eliminate-unused-debug-types -fkeep-inline-functions -fkeep-static-functions -fkeep-persistent-storage-variables -grecord-gcc-switches -ffp-contract=off -mno-relax -fno-pie -pg`). Default hardening is disabled (`-fno-stack-protector -fno-stack-clash-protection -fcf-protection=none -mbranch-protection=none -fno-ret-protector -U_FORTIFY_SOURCE`), and binaries link with `-no-pie -rdynamic -Wl,--build-id`.
- **Sanitize**: Debug plus `-fsanitize=<SANITIZE> -fno-sanitize-recover=all` (`address,undefined` by default). When the toolchain cannot link the sanitizer runtime, `all` and `check` skip Sanitize with a note. The `sanitize` command, `PROFILE=sanitize`, and a Sanitize build preset stop with that reason instead.
- **Release**: distribution-grade build (`-O2 -g -fexceptions -fasynchronous-unwind-tables -fstack-protector-strong -fstack-clash-protection -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fcf-protection=full -mbranch-protection=standard -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -DNDEBUG -fPIE`). Binaries link with `-pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -Wl,-z,pack-relative-relocs -Wl,--as-needed -Wl,--build-id` and LTO (`-flto=auto -fno-fat-lto-objects` on GCC, `-flto=thin` on Clang; pass `-DENABLE_LTO=OFF` to disable).

Note that `-pg` in Debug and Sanitize writes `gmon.out` into the current working directory and adds prologue instrumentation. No flag stops GCC strength-reduction (`x / 3`, `x * 5`) or constant folding at `-O0`. Passing `OPTIMIZED` in `CMakeLists.txt` adds `-O2` to a single source across all configs (`memory/strict_pointer.c` needs `-O2` for its `restrict` violation to appear).

## WSL

On Windows, `WSL` copies all files that Git tracks or does not ignore into `WSL_DIR` inside the Linux distribution. The copy travels through a pipe rather than `/mnt/c`, and the script runs the same command there with the distribution's default preset.

The WSL copy keeps its `build/` and `bin/` directories, so builds stay incremental. Deleted files are removed from the copy, and files recorded as executable in Git (such as `build.sh`) stay executable. The script refuses to overwrite a nonempty `WSL_DIR` created by another checkout.

Run `scripts/runtime.py` inside WSL to use Linux-native tools. `./build.ps1 -h WSL[=<distro>]` prints the paths inside the distribution (including the `\\wsl.localhost\` path for Windows), required packages, examples, and available presets.

## Containers

On Linux, `CONTAINER` copies the same files as `WSL` into `${XDG_CACHE_HOME:-~/.cache}/<repo>/container/<image>-<arch>/` on the host. It starts a rootless Podman container (falling back to Docker when Podman is missing) with `--rm`, no network, and only that directory mounted at the same path. The container then runs the same command with its own default preset.

The copy keeps its `build/` and `bin/` directories, so builds stay incremental and compiled programs remain visible on the host. Images and containers carry the label `build-cmake.managed=true`.

- `CONTAINER=debian`, `fedora`, or `alpine` builds `containers/<name>.Containerfile` on first use and tags it `localhost/build-cmake-<name>:<arch>-<hash of the file>`. Projects sharing these Containerfiles reuse the tag, and editing a Containerfile triggers a fresh image build.
- Any other image reference (such as `docker.io/library/ubuntu:24.04`) must already include `cmake`, `ninja`, and a compiler.
- `CONTAINER_ARCH=aarch64` or `riscv64` runs a container for that architecture through the host's `qemu-user` binfmt handler.

Run `scripts/runtime.py` from an environment that has the guest loader and libraries. `./build.sh -h CONTAINER[=<image>]` prints the help page from inside the container.

## Visual Studio

Visual Studio 2022+ opens the repository root with **Open a local folder**. Available configure presets support **Debug**, **Sanitize**, and **Release**.

Visual Studio filters presets by target system: the Windows preset for **Local Machine**, Linux and BSD presets for WSL and SSH targets, and the macOS preset for macOS targets. It remembers the selected preset per target system. A target system without a saved preset starts with `x86_64-linux-gcc`; on another architecture, configure stops and lists the presets that build natively there.

Configure resolves the toolchain on the target machine using the same logic as the build script:

- The Windows preset sources no MSVC environment. It locates Clang, falls back to Visual Studio's Ninja if none is on `PATH`, and selects IntelliSense mode `windows-clang-x64`.
- Because CMake reports no implicit include directories for Clang targeting the MSVC ABI, configure passes Clang's search list as system include directories so IntelliSense finds the C runtime and Windows SDK headers.
- Windows Sanitize builds copy `clang_rt.asan_dynamic-x86_64.dll` next to each executable so AddressSanitizer finds its runtime automatically.
- Remote targets copy sources without `build/` or `bin/` and keep both directories on the remote host.
