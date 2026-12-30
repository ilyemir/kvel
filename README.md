# VIGIL

[![BloodPkg](https://bloodpkg.org/badge/ilyemir/vigil.svg)](https://bloodpkg.org/pkg/ilyemir/vigil/)

A minimalist pixel-art study timer and ambient focus desktop app written in [Blood](https://github.com/anomalyco/blood). Six seamless looping pixel-art worlds, frosted-glass controls that stay out of your way, and a built-in study journal in a ~400 KB native Linux binary.

<p align="center">
  <img src="assets/screenshots/hud-idle.png" width="49%" alt="VIGIL Campfire world with minimal bottom bar" />
  <img src="assets/screenshots/hud-journal.png" width="49%" alt="VIGIL frosted Journal drawer with Knight rank, custom subjects, and tasks" />
</p>
<p align="center">
  <img src="assets/screenshots/hud-campfire.png" width="49%" alt="VIGIL unobstructed focus mode with minimal bottom clock sliver" />
  <img src="assets/screenshots/hud-sakura.png" width="49%" alt="VIGIL Sakura morning bay world" />
</p>

## Worlds

Six hand-tuned `8.0s` seamless looping pixel-art environments with smooth pixel-dissolve transitions:

| Campfire | Sakura | Dusk |
| :---: | :---: | :---: |
| ![Campfire](assets/screenshots/world-campfire.gif) | ![Sakura](assets/screenshots/world-sakura.gif) | ![Dusk](assets/screenshots/world-dusk.gif) |
| Smoldering cliffside coals & dying sparks | Morning train & drifting sakura petals | Hilltop streetlamp, moths & valley lights |

| Midnight | Payphone | Shiro |
| :---: | :---: | :---: |
| ![Midnight](assets/screenshots/world-midnight.gif) | ![Payphone](assets/screenshots/world-payphone.gif) | ![Shiro](assets/screenshots/world-shiro.gif) |
| Peaceful snowfall & utility pole beacon | Rainy booth & wet glass reflections | Misty mountain keep & gliding flock |

## Highlights

- **Study modes:** `FLOW` (Flowmodoro with 1:5 earned breaks and Deep Flow after 25 min), `25/5` and `50/10` Pomodoro, and `STOP` stopwatch.
- **Unobstructed wallpaper view:** The scene fills the entire window right from launch (centered at ~75% screen width). While studying, the top strip fades away and the bottom bar collapses into a slim clock sliver. Press `H` to hide the HUD completely, or `F` / `F11` for fullscreen.
- **Frosted study journal (`J`):** Track Knight rank & XP (`Lv.1 Ember Keeper` to `Lv.6 Arcane Sage`), streak, focus purity, and adjustable daily goals. Add or delete your own custom subjects in one click, manage a live task checklist, review completed sessions, and save everything locally in `~/.config/vigil_blood.ini`.
- **Ambient sound mixer:** Layer four `44.1 kHz` stems (`campfire`, `rain`, `wind`, warm brown noise) independently per channel or snap back to each world's preset.
- **Lightweight & bilingual:** Compiles with Blood to a standalone ~400 KB Linux binary with zero Electron or Chromium overhead, and switches instantly between English and Turkish (`EN` / `TR`).

## Install

### Linux Prebuilt Release

Download `vigil-v1.2.0-linux-x86_64.tar.gz` from [Releases](https://github.com/ilyemir/vigil/releases):

```bash
tar -xzf vigil-v1.2.0-linux-x86_64.tar.gz
cd vigil-v1.2.0-linux-x86_64
./install.sh
```

`install.sh` installs the binary, scenes, audio, pixel-art icon, and app menu entry to `~/.local`, and asks whether to add a Desktop shortcut (`--desktop`, `--no-desktop`, and `--uninstall` are supported).

### Build from Source

Requires Linux x86-64 with Clang 16+, `libx11-dev`, and `libpulse-dev`.

```bash
curl -fsSL https://blood-lang.org/install.sh | sh
export PATH="$HOME/.blood/bin:$PATH"

git clone https://github.com/ilyemir/vigil.git
cd vigil
blood build -o vigil
./install.sh
```

## Shortcuts

| Key | Action |
| :--- | :--- |
| `Space` | Start or pause timer |
| `Tab` | Cycle `FLOW`, `25/5`, `50/10`, `STOP` |
| `1` - `6` | Switch pixel-art world |
| `B` | Start earned break |
| `J` | Open or close Journal drawer |
| `N` | Jump straight into adding a task |
| `H` | Toggle HUD-free wallpaper mode |
| `M` / `+` / `-` | Mute or adjust volume (mouse wheel also works) |
| `D` | Log a distraction |
| `L` | Switch English / Turkish |
| `F` / `F11` | Toggle fullscreen |
| `Esc` / `Q` | Close overlay or quit |

## Credits & License

MIT License — see [LICENSE](LICENSE). Artwork and CC0 audio attributions are listed in [CREDITS.md](CREDITS.md).
