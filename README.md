# 🐧 Tux Racer — Windows 64-bit

A portable Windows build of the classic downhill racing game. Steer Tux through
snow and ice, collect herring, and reach the finish line.

> **Windows requirements:** 64-bit Windows 10 or later (including Windows 11),
> a compatible OpenGL driver, and a writable folder. Hardware minimums have
> not been measured. See [requirements and compatibility](docs/REQUIREMENTS.md).

## Download and play the Revamp

1. Open the [Windows source build workflow](https://github.com/APR909/Tux-Racer-Win-64/actions/workflows/windows-source-build.yml),
   select a successful run and download **TuxRacerWin-Revamp-portable** from its artifacts.
2. Extract the downloaded ZIP **once** into a writable folder, such as Documents.
3. Double-click the top-level **`TuxRacerWin.exe`** and choose a race.

Keep `TuxRacerWin.exe`, `runtime/`, and `data/` together. The launcher starts
the game executable in `runtime/`, next to its bundled DLLs; don't launch that
executable directly. Settings and saves are stored in `config/` next to the
launcher. A new installation creates its configuration on first use.
GitHub Actions artifacts may expire and require a GitHub login to download.

The checked-in **`tuxracer.exe`** and its root-level DLLs are the original
reference binary, not the Revamp source build. The legacy packaging script
below packages that original binary separately.

## Linux and macOS builds

Native x86-64 Linux and Intel/Apple Silicon macOS builds are available from the
[Linux and macOS workflow](https://github.com/APR909/Tux-Racer-Win-64/actions/workflows/unix-source-build.yml).
They require system dependencies and are not self-contained. See
[Linux and macOS instructions](docs/UNIX-PORTS.md) for dependencies, executable
permissions, unsigned-app notes and source builds. These are experimental; CI
builds do not establish that graphics, audio or gameplay work on every system.

## Revamp highlights

- Animated 3D menu backgrounds and selected-course flyovers, with an option to
  disable the 3D menu. Race selection fades between selected course views.
- Optional remastered course visuals, weather effects, animated low-poly 3D
  herring and resampled 1024-pixel skyboxes. The regional backgrounds use
  synthetic fine texture; scaling does not recover original high-resolution detail.
  In practice and completed cups,
  use the weather button or **C** to
  cycle Sunny, Cloudy, Night, Rain and Storm. Cup races in progress keep their
  prescribed conditions. Rain and storm are visual only.
- In-game settings for audio, visuals and effects, plus a relaxed menu theme
  and additional race music. **New music: Off** restores original tracks.
- Course layouts, collisions and race physics are preserved; the original
  assets and music remain available. Automated checks do not replace testing
  graphics, sound or gameplay on a Windows machine.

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

These are the shipped default bindings for Windows. After first launch, close
the game before editing `config/options.txt`, and keep a backup.

## Saves and settings

On Windows, the game uses `config/options.txt` for settings and `config/*.sav`
for player progress next to the launcher. Linux and macOS use `~/.tuxracer/`. Keep the folder writable; do not run directly
from a ZIP or a protected location such as Program Files. Back up these files
before replacing or moving your installation. A clean release package starts
with default settings and no player saves.

To reset settings in the Revamp, close the game and rename or remove
`config/options.txt`; the game will recreate it with defaults. This does **not**
reset saves. The checked-in `config/options.default.txt` is a template for the
original binary package; local settings and saves are ignored by Git.

## Troubleshooting

- **Won't start or missing DLL/data:** extract the entire package, preserving
  its folder structure. Launch the top-level `TuxRacerWin.exe`, not the copy in
  `runtime/`. Check that Windows and your graphics driver meet the requirements above.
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

The workflow above compiles and packages the Revamp from source. For the
original reference binary, create a separate clean package on Windows with
PowerShell:

```powershell
./scripts/package.ps1 -Destination "C:\path\to\new Tux Racer folder"
./scripts/check-package.ps1 -Package "C:\path\to\new Tux Racer folder"
```

The destination must not already exist. The script uses the tracked defaults,
not local settings or saves. This packages the existing binary; it does not
rebuild it. See [build provenance](docs/BUILDING.md) and the
[third-party inventory](docs/THIRD_PARTY.md) for unresolved source and license
questions.

## Browser recreation and GitHub Pages

A separate static, visual recreation inspired by the Tux Racer 0.61 browser
page lives in [`site/`](site/). It is not the original web port or game engine;
the small canvas demo does not reproduce the original physics. The
[Pages workflow](.github/workflows/deploy-pages.yml) deploys it on pushes to
`main`. For direct artifact publishing, set **Settings → Pages → Source** to
**GitHub Actions**. If Pages is still using the legacy `main`-root source,
[`index.html`](index.html) redirects visitors to the recreation under `site/`.
See [`site/README.md`](site/README.md) for local preview and scope details.

## Credits and license

Tux Racer © 1999–2001 Jasmin F. Patry and the Tux Racer team. This build
identifies itself as coming from tuxracer-modern. See [COPYING](COPYING) for
the game license and [third-party inventory](docs/THIRD_PARTY.md) for the
incomplete dependency notice review.
