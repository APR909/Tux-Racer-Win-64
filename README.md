# 🐧 Tux Racer — Windows 64-bit

A portable Windows build of the classic downhill racing game. Steer Tux through
snow and ice, collect herring, and reach the finish line.

> **Requirements:** Windows 10 or later (64-bit) and a working OpenGL driver.

## Get racing

1. Extract the **entire** release folder to a writable location, such as a folder
   under Documents. Keep `tuxracer.exe`, its DLLs, `data`, and `config` together.
2. Double-click `tuxracer.exe`.
3. Choose a course and race!

### Default keyboard controls

| Action | Key |
| --- | --- |
| Steer | ← / → or J / L |
| Paddle / flap | ↑ or I |
| Brake | ↓, Space or K |
| Jump | E |
| Trick modifier | D |
| Reset position | Backspace |
| Pause | P |
| Quit race | Esc or Q |
| Camera: follow / behind / above | 1 / 2 / 3 |
| Screenshot | = |

These are the shipped defaults in `config/options.default.txt`. The packaged
`config/options.txt` can be edited to change bindings. Close the game before
editing it, and keep a backup.

## Saves and settings

The game uses `config/options.txt` for settings and `config/*.sav` for player
progress next to the executable. Keep the folder writable; do not run directly
from a ZIP or a protected location such as Program Files. Back up these files
before replacing or moving your installation. A clean release package starts
with default settings and no player saves.

To reset settings, close the game and replace `config/options.txt` with the copy
from a fresh clean package. This does **not** reset saves. For a checkout,
`config/options.default.txt` is the same shipped template; local settings and
saves are ignored by Git.

## Troubleshooting

- **Won't start or missing DLL/data:** extract the entire package, preserving
  its folder structure. Launch from the extracted game folder. Check that Windows
  and your graphics driver meet the requirements above.
- **Blank screen or display problem:** close the game, back up
  `config/options.txt`, then set `fullscreen` to `false`. Try setting
  `x_resolution` to `640` and `y_resolution` to `480`. Restart the game and
  update the graphics driver if needed.
- **No sound:** check Windows volume and the output device; in
  `config/options.txt` check `no_audio` is `false` and `sound_enabled` and
  `music_enabled` are `true`. For audio-related startup trouble, try setting
  `no_audio` to `true` before restarting.
- **Settings or progress don't persist:** make sure the extracted folder is
  writable and not inside a ZIP or protected directory. Back up your saves
  before copying them elsewhere.
- **Reporting an issue:** include Windows version, graphics hardware/driver,
  what happened and steps to reproduce. To request a diagnostic log, close the
  game, set `write_diagnostic_log` to `true` in `config/options.txt`, then
  reproduce the issue. Attach `diagnostic_log.txt` if generated, after checking
  it for information you do not want to share.

See [the testing guide](docs/TESTING.md) for manual smoke tests and limitations.

## For maintainers

Create a clean package on Windows with PowerShell:

```powershell
./scripts/package.ps1 -Destination "C:\path\to\new Tux Racer folder"
./scripts/check-package.ps1 -Package "C:\path\to\new Tux Racer folder"
```

The destination must not already exist. The script uses the tracked defaults,
not local settings or saves. This packages the existing binary; it does not
rebuild it. See [build provenance](docs/BUILDING.md) and the
[third-party inventory](docs/THIRD_PARTY.md) for unresolved source and license
questions.

## Credits and license

Tux Racer © 1999–2001 Jasmin F. Patry and the Tux Racer team. This build
identifies itself as coming from tuxracer-modern. See [COPYING](COPYING) for
the game license and [third-party inventory](docs/THIRD_PARTY.md) for the
incomplete dependency notice review.
