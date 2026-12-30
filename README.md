# VIGIL

**A minimalist, zero-bloat pixel-art study timer and Flowmodoro/Pomodoro desktop app written in [Blood](https://github.com/anomalyco/blood) (`v0.0.28`).** It renders six seamless `8.0s` looping pixel-art worlds directly onto a native Linux X11 window (`~383 KB` binary), mixes studio-EQ `44.1 kHz` ambient soundscapes with warm study brown noise via PulseAudio, and starts muted by default.

<p align="center">
  <img src="assets/screenshots/hud-idle.png" width="49%" alt="VIGIL full-bleed Campfire world with razor-thin bottom bar" />
  <img src="assets/screenshots/hud-journal.png" width="49%" alt="VIGIL frosted Journal drawer with Knight rank, subjects, tasks, and mixer" />
</p>
<p align="center">
  <img src="assets/screenshots/hud-campfire.png" width="49%" alt="VIGIL unobstructed focus mode with minimal bottom clock sliver" />
  <img src="assets/screenshots/hud-sakura.png" width="49%" alt="VIGIL Sakura morning bay world with translucent frosted controls" />
</p>

## Six Seamless Pixel-Art Worlds

Every world runs on a mathematically seamless `8.0s` loop verified pixel-identical (`frame(0.0) == frame(8.0)`) by `blood test`, with Bayer 4x4 ordered pixel-dissolve transitions between scenes.

| Campfire | Sakura | Dusk |
| :---: | :---: | :---: |
| ![Campfire](assets/screenshots/world-campfire.gif) | ![Sakura](assets/screenshots/world-sakura.gif) | ![Dusk](assets/screenshots/world-dusk.gif) |
| Smoldering cliffside coals & dying sparks | Morning train & drifting sakura petals | Hilltop streetlamp, moths & valley lights |

| Midnight | Payphone | Shiro |
| :---: | :---: | :---: |
| ![Midnight](assets/screenshots/world-midnight.gif) | ![Payphone](assets/screenshots/world-payphone.gif) | ![Shiro](assets/screenshots/world-shiro.gif) |
| Peaceful snowfall & utility pole beacon | Rainy booth & in-place wet reflections | Misty mountain keep & gliding flock |

## Why Blood?

VIGIL was rewritten from scratch in **[Blood](https://github.com/anomalyco/blood)** (`anomalyco/blood`), a fast systems programming language with compile-time ownership checks, no garbage collector, no lifetime annotations, and typed effects (`needs` / `fails`):

- **Tiny native binary:** Compiles to a **~383 KB** standalone Linux executable (`blood build -o vigil`).
- **Fast incremental checks:** `blood check` and `blood test` verify scene looping, timer math, HUD hitboxes, and `std.sys.MemFs`-mocked persistence in milliseconds.
- **Minimal C11 FFI host:** Only `c/platform_linux.c` talks to `libX11` and `libpulse-simple` via Blood's `extern service Platform` boundary.

## Features

- **Study modes:** `FLOW` (Flowmodoro with 1:5 earned break and Deep Flow state after 25 min), `25/5` Pomodoro, `50/10` Pomodoro, and `STOP` stopwatch.
- **Frosted-glass minimalist UI (`v1.1`):** Real 2-pass separable software box blur + translucent glass pills, built-in crisp `5x7` bitmap pixel font, text-only navigation with accent underlines, world-switch caption toast, hover borders, single-source-of-truth click hitboxes, and auto-hiding chrome during focus.
- **Full-bleed wallpaper & focus sliver:** Zero center box — the pixel-art wallpaper fills the entire window right from launch at ~75% screen width (16:9 centered). During focus, the top bar melts away and the bottom bar collapses to a tiny sliver leaving >99% unobstructed artwork. Press `H` for 100% HUD-free wallpaper mode, or `F` / `F11` for manual fullscreen.
- **Restored frosted Journal drawer (`J`):** Knight Rank & XP bar (`Lv.1 Ember Keeper` → `Lv.6 Arcane Sage`), streak & focus purity %, adjustable daily goal (`-/+`), 5 color-coded subject chips (`MATH`, `ALGO`, `PHYS`, `READ`, `SETS`), interactive **Tasks** checklist with live keyboard typing (`N` to jump straight in), **Sessions** history, and a **4-Channel Ambient Mixer** (`campfire`, `rain`, `wind`, `brown` with `WORLD` preset reset).
- **44.1 kHz ambient mixer (muted by default):** Seamless crossfaded CC0 stems (`campfire`, `rain`, `wind`), warm low-pass **brown noise** for deep study, completion bell chime, and soft wooden UI clicks on a lock-free PulseAudio thread.
- **Persistent local journal:** Preferences, Knight rank XP, tasks, and latest 30 sessions persist cleanly to `~/.config/vigil_blood.ini` (always launching muted).
- **Bilingual interface:** Instant `EN` / `TR` toggle.

## Quick Start

### Option 1: Download Prebuilt Binary (Linux x86-64)

Download `vigil-v1.1.0-linux-x86_64.tar.gz` from the [Releases](https://github.com/ilyemir/vigil/releases) page:

```bash
tar -xzf vigil-v1.1.0-linux-x86_64.tar.gz
cd vigil-v1.1.0-linux-x86_64
./install.sh
```

The installer puts the binary in `~/.local/bin/vigil`, assets in `~/.local/share/vigil/assets`, the pixel-art icon in `~/.local/share/icons/hicolor`, creates the application menu entry, and asks interactively whether to add a Desktop shortcut (`./install.sh --desktop`, `--no-desktop`, and `--uninstall` are also supported). To run without installing, just execute `./vigil`.

### Option 2: Build from Source with Blood

Requires Linux x86-64 with Clang 16+, `libx11-dev`, and `libpulse-dev`.

```bash
curl -fsSL https://blood-lang.org/install.sh | sh
export PATH="$HOME/.blood/bin:$PATH"

git clone https://github.com/ilyemir/vigil.git
cd vigil
blood check
blood test
blood build -o vigil
./vigil
```

### CLI Flags

```bash
./vigil                 # launch native X11 window (starts muted)
./vigil --smoke-test    # run headless self-check
./vigil --export-gifs   # export 120 raw RGB frames x 6 worlds to /tmp/vigil_blood_frames
./vigil --hud-preview   # render HUD verification frames to /tmp/
```

## Controls

| Key / Action | Effect |
| :--- | :--- |
| `Space` or `START/PAUSE` | Start or pause the current study timer |
| `Tab` or mode badge | Cycle `FLOW`, `25/5`, `50/10`, `STOP` |
| `1` - `6` or top pills | Switch between the 6 pixel-art worlds |
| `B` or `BREAK` | Start earned break and ring completion bell |
| `DONE` | Finish and log the current focus session |
| `M` or `OFF` / `%` pill | Toggle ambient sound (starts muted by default) |
| `+` / `-` or scroll wheel | Adjust master volume |
| `J` or `JOURNAL` | Toggle frosted Journal drawer (Rank, Goal, Subjects, Tasks, Sessions, Mixer) |
| `N` | Open Journal directly on Tasks input box |
| `H` | Toggle 100% pure HUD-free wallpaper mode |
| `D` | Record a distraction |
| `L` or `EN` / `TR` | Toggle English / Turkish UI |
| `F` or `F11` | Toggle fullscreen |
| `Esc` / `Q` | Close overlay or quit |

## Architecture

```text
vigil/
├── package.blood          # Blood package manifest and Linux FFI link config
├── main.blood             # Entry point, event loop, Bayer dissolve, unit tests
├── theme.blood            # 6 world palettes, labels, and ambient mix presets
├── canvas.blood           # 640x360 pixel buffer, math/noise, Bayer4, 5x7 pixel font
├── scenes.blood           # Seamless 8.0s looping animations for all 6 worlds
├── hud.blood              # Single-source-of-truth HitBox layout & obsidian HUD
├── timer.blood            # Flowmodoro, Pomodoro 25/5, 50/10, and Stopwatch state
├── journal.blood          # Persistent INI preferences (tested via std.sys.MemFs)
├── c/platform_linux.c     # Minimal X11 window host + lock-free PulseAudio mixer
├── assets/scenes/         # Pre-cleaned 640x360 pixel-art PNG + fast raw RGB buffers
├── assets/audio/          # 44.1 kHz crossfaded CC0 PCM stems + brown noise
└── assets/screenshots/    # Live HUD screenshots & 120-frame seamless GIF loops
```

## FAQ

**Is VIGIL really built with the Blood programming language?**
Yes. All application logic, pixel rendering, bitmap typography, hit-testing, timer state, animation loops, and tests are written in Blood (`v0.0.28`), with a small C11 shim (`c/platform_linux.c`) for X11 display output and PulseAudio playback.

**How lightweight is it?**
The compiled native binary is roughly `391 KB`, loads pre-decoded raw RGB scenes in under a millisecond, paces frames at ~30 FPS, and requires zero Electron, Chromium, or GPU frameworks.

## Credits & License

MIT License — see [LICENSE](LICENSE). Artwork and CC0 audio attributions are listed in [CREDITS.md](CREDITS.md).
