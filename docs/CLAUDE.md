# Cannae game — instructions for Claude Code

This project is a small turn-based strategy game in **C** with **raylib**, where the player is Hannibal at the Battle of Cannae.

- The full design is in `docs/DESIGN.md`. Read it before doing anything.
- Assets live in `assets/`. `assets/updated map 2.png` is the game background; `assets/cannae_map.png` is the visual reference for the game's look (the user owns the rights to all maps).
- Code is in `src/`; build with `mingw32-make` (MSYS2 UCRT64 gcc + raylib), run with `mingw32-make run`.
- Items under "Open questions" in `docs/DESIGN.md` are **not decided**: ask the user instead of choosing silently.
- Keep the code simple and readable: this is a learning project for a C course.
