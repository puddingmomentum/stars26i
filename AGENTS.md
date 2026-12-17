# stars26i — Agent Guide

`stars26i` is a C++23 + GTK 3 reimplementation of the 16-bit Windows 4X strategy game **Stars! 2.6i**, built alongside a Ghidra reverse-engineering effort of `stars26i.exe`.

For current branch state, open issues, and next steps, read [`docs/HANDOVER.md`](docs/HANDOVER.md). When the user asks to wrap up or hand over a session, update `docs/HANDOVER.md` (and preserve its **Future / Planned Features** section).

## Collaboration Style
- The user is actively learning C++ and generally prefers writing code changes and refactors themselves.
- Default to explaining concepts, reviewing code on request, and pointing out bugs/options rather than editing source files unprompted—ask before applying edits unless explicitly requested.

## Build & Portability Rules
- Build config: `premake5.lua` (C++23, `x86_64`, GTK 3):
  - `premake5 gmake` — native Linux or MSYS2/MinGW
  - `premake5 --mxe gmake` — Windows cross-compile from Linux (MXE static)
  - `premake5 vs2022` — Visual Studio (MSVC + GTK 3)
  - Generated Makefiles live in `build/`; run `make -C build config=<cfg>` (`debug_x64`/`release_x64` on some Premake builds, `Debug_x64`/`Release_x64` on others—check `build/Makefile`; `compile.sh` and `run.sh` are Windows/MSYS2 convenience scripts). Post-build copies `resources/` next to the binary.
- **MSVC portability**: Prefer standard C++ (`std::string`, `std::unique_ptr`, `std::filesystem::path`) over GCC/Clang-only extensions. Do **not** use GLib `g_autofree` / `g_autoptr` (they rely on `__attribute__((cleanup))`).
- **MSYS2 include fix**: Keep `includedirs(gtk.includedirs)` (not `externalincludedirs`) in `premake5.lua`; `-isystem` on MSYS2's `/ucrt64/include` breaks GCC's `#include_next <stdlib.h>`.
- **Pointer ownership**:
  - Wrap owning C/GLib allocations in `std::string` or `std::unique_ptr` with a custom deleter where appropriate.
  - Leave GTK container-owned widgets (floating refs / parent-owned) and process-lifetime singletons (e.g., `static GtkCssProvider *`) as raw pointers to avoid double-frees or teardown UB.
  - Always pass `.c_str()` when handing `std::string` to C/GTK or varargs (`g_print`) functions.

## Codebase Map
- `include/stars_cipher.h`: Reverse-engineered Stars! 2.6i block cipher (`Cipher`, `FileHeader`, `FileType`). L'Ecuyer 1988 combined LCG in Schrage form; `kPrimes[55]` is intentionally `279` before `271` to match `stars26i.exe`. Full spec and Unicorn-verified reference tools live in `tools/cipher/`.
- `include/byte_reader.h`: `stars::ByteReader` helper for bounds-checked little-endian binary parsing and Stars! compressed string decoding (`stars_string()`).
- `include/gamestate.h`, `src/gamestate.cpp`: Block-stream loader (`load_file`, `load_game`) that decrypts and validates matching `.M*` turn and `.XY` universe files into `stars::turn` and `stars::universe`.
- `include/arena.h`, `src/arena.cpp`: Bump/stack arena allocator (`std::unique_ptr<uint8_t[]>`, `max_align_t` alignment, `peek_pos` high-water mark). Intended for scratch buffers and bulk-loaded parsed game state (Stars! 2.6i upper bounds fit comfortably in 1–4 MB scratch + 4–8 MB game state).
- `src/main.cpp`, `src/title.cpp`, `src/helper.cpp`, `src/keyboard.cpp`: GTK 3 entry point, 800×600 title screen, file-open dialog, and executable-relative `resource_path()`.
- `include/main.h`: `stars_charset` table for decoding Stars! compressed strings.
- `resources/`: Extracted `BITMAP/` and `ICON/` assets plus sample turn-76 3-player saves in `resources/stars_sav/` (`1.XY`, `1.HST`, `1.M1`–`M3`, `1.H1`–`H3`, `1.X1`).
- `docs/racewizard.cpp`: Reconstructed `RaceState` and `HandleRaceWizardCommand` reference from `stars26i.exe`.
- `stars_fid_report.md`: Notes on Ghidra Function ID (`llibcew.gpr.fidb` / `msc8 1.0.0 x86:16`).
