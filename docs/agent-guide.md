# c-programming

C study sources on memory layout, type behavior, portability and optimization tactics. It also holds, in `docs/`, the C coding style guide that these sources follow.

- Read `README.md` first. "Layout" maps the topic directories and the build files, "Portability" says how a source adapts to its platform, and "Adding a program" shows the `add_program()` line that each new source needs in `CMakeLists.txt`.
- The C sources follow `docs/coding-style.en.md`. `.clang-format` holds only its formatting part, so naming, declarations and the other rules are kept by hand. `README.md`, under "Conventions", names the two programs that keep a construct the style guide restricts, because that construct is what they demonstrate.
- `docs/coding-style.en.md` and `docs/coding-style.ko.md` are both originals of the style guide. A change to a rule goes into both files.
- `./build.sh check` (`./build.ps1 check` on Windows) builds every configuration that the host's default preset can link; `build.cmake` defines the command. `./build.sh -h` lists the other commands and the presets that this host can build.

## 6. Fail fast at dead ends

When a dispatch enumerates a closed set of cases — across preprocessor
branches (`#if`/`#elif`), C control flow (`if`/`else if`, `switch`), build
scripts (CMake, Make), or helper scripts — do not end the chain at
`else if` or omit `default`. Terminate it with an explicit `else` or
`default` branch that logs or prints the diagnostic context (the offending
value, state, or configuration) and fails immediately (`#error`, `abort`,
non-zero exit, or `FATAL_ERROR`). Crashing clearly with the cause is
better than continuing in an undefined or half-working state. Leave
optional filters and binary feature toggles out of this rule when falling
through is the intended normal path.
