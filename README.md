# IaMP-debug · Touhou 7.5 debug menu

[Русский](README.ru.md) · [Download the mod](https://github.com/donelofficial/IaMP-debug/releases/latest)

You need your own Windows copy of **Immaterial and Missing Power v1.11**. Download **`d3d8.dll`** from the latest release under **Assets** and place it next to `th075.exe`. If a different `d3d8.dll` already exists, keep it and use a separate game copy for this mod.

Start the game as usual with **th075.exe** (Japanese), **th075e.exe** (English 1.1) or **th075r.exe** (IaMP-ru 1.2.0). Both translations run the original v1.11 game. The mod is a local, game-specific Direct3D 8 overlay. It checks the original EXE hash and game data layout and uses the system renderer. It requires no additional launcher, console, system changes or EXE edits.

## First launch

Wait for the title screen, then use ↑ ↓ to select, ← → to change and Enter to confirm. You can also click the rows. Choose English, Русский or 日本語 for the debug menu independently of the game language, then select a save file. Confirm **Save and continue**.

- **Debug** opens the existing debug.dat. If missing, it starts with a copy of score.dat when available.
- **Main** shares score.dat with the regular game. Progress and records earned with cheats affect this file.

The game directory holds a single IaMP-debug.ini for all three entry points. The Japanese interface uses the Windows Japanese fonts. An existing choice from the previous portable build is honored. Press **F12 at the title screen** to change it. Esc cancels edits. A new menu language applies immediately. Switching saves after initial setup takes effect at next launch to avoid mixing progress.

## In battle

**F12** pauses and opens the overlay. Use arrows, Enter or Z to control it, F11 for a single frame and F12 or Esc to resume. The four toggles are invincibility, one-hit KO, infinite spirit and maximum spell stock. You can also heal P1, reduce P2 to 1 HP or disable all toggles. A hit clears the current boss phase. Training may restore HP. Cheats start off every launch and are disabled during replay playback.

Use this mod for local play only. Replays recorded with cheats may desync. Check P2 bindings for conflicts with F11 and F12. To disable the mod, close the game and move this d3d8.dll out of the game directory. Keep both save files. The old th075d.exe uses its own menu and is unnecessary.

## Build and check

Build with Zig 0.13.0 on PATH. The checks use Python 3 and pefile. Run these commands in PowerShell from the repository root.

```powershell
python -m pip install pefile==2024.8.26
New-Item -ItemType Directory -Force dist | Out-Null
zig cc -target x86-windows-gnu -O2 -Wall -s -shared src/game.c src/renderer.def -lgdi32 -luser32 -lwinmm -ladvapi32 -lcomctl32 -o dist/d3d8.dll
python -B tests/check.py
```

The build produces `dist/d3d8.dll`. The check validates the DLL architecture and export, then checks the [recorded battle samples](tests/battle.trace). It does not launch the game. To also verify compatibility with your own copy, supply the path to its executable.

```powershell
python -B tests/check.py --game "C:\Games\IaMP\th075.exe"
```

Add `--installed` to compare the installed DLL with the build by SHA-256. Testing covered windowed mode. Fullscreen and two-player matches were not tested.
