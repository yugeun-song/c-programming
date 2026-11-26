# c-programming

C study sources on memory layout, type behavior, portability and optimization tactics. It also holds, in `docs/`, the C coding style guide that these sources follow.

- Read `README.md` first. "Layout" maps the topic directories and the build files, "Portability" says how a source adapts to its platform, and "Adding a program" shows the `add_program()` line that each new source needs in `CMakeLists.txt`.
- The C sources follow `docs/coding-style.en.md`. `.clang-format` holds only its formatting part, so naming, declarations and the other rules are kept by hand. `README.md`, under "Conventions", names the two programs that keep a construct the style guide restricts, because that construct is what they demonstrate.
- `docs/coding-style.en.md` and `docs/coding-style.ko.md` are both originals of the style guide. A change to a rule goes into both files.
- `./build.sh check` (`./build.ps1 check` on Windows) builds every configuration that the host's default preset can link; `build.cmake` defines the command. `./build.sh -h` lists the other commands and the presets that this host can build.
