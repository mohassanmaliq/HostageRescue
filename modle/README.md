# Hostage Rescue

Hostage Rescue is a 2D top-down C++ and SFML stealth-or-action game set in a multi-floor building.
Navigate four floors of patrolling guards using stealth or gunfire to free every hostage and survive.

## Controls

- `Enter` — Start the game from the title screen
- `W A S D` — Move
- `Space` or `Left Mouse Click` — Shoot (creates noise that alerts nearby guards on the same floor)
- `E` (behind a patrolling guard) — Silent takedown
- `Hold E` (next to a hostage) — Rescue hostage (2 seconds)
- `E` on gold stairs tile — Go up (`W`) or down (`S`) one floor
- `E` on blue elevator tile — Choose Floor `1`–`4` (`Esc` to cancel)
- `R` — Restart after Mission Complete or Mission Failed

## Build and Run

Requires `g++` (C++17) and SFML 3 (for example, MSYS2 UCRT64 `mingw-w64-ucrt-x86_64-sfml`).

```powershell
g++ -std=c++17 main.cpp -o hostage_rescue.exe -lsfml-graphics -lsfml-window -lsfml-system
.\hostage_rescue.exe
```
