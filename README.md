<p align="center">
  <img src="assets/logo.png" width="64" alt="VIGIL icon" />
</p>

<h1 align="center">VIGIL</h1>

<p align="center">
  A minimalist pixel-art study timer and ambient focus desktop app written in <a href="https://github.com/anomalyco/blood">Blood</a> (~400 KB native Linux binary).
</p>

<p align="center">
  <img src="assets/screenshots/vigil-reel.gif" width="100%" alt="VIGIL — all 6 animated pixel-art worlds back-to-back" />
</p>

---

## How to Use VIGIL

### 1. Pick a World, Mode & Subject

Launch VIGIL and choose your environment from the top bar (`1`–`6`), cycle your study mode (`Tab` or click the mode label), and pick what you're studying from the subject chip on the bottom bar.

- **`FLOW`** — Flowmodoro: study as long as you stay in flow, enter **Deep Flow** after 25 min, and earn a `1:5` break automatically.
- **`25/5`** & **`50/10`** — Classic Pomodoro countdown timers with automatic break chime.
- **`STOP`** — Clean open-ended stopwatch.

<p align="center">
  <img src="assets/screenshots/hud-idle.png" width="100%" alt="VIGIL launch screen with full-bleed wallpaper and compact bottom bar" />
</p>

### 2. Focus Without Clutter

Press **`Space`** (or click **`START`**) to begin. The scene brightens, the top bar fades out, and the bottom bar shrinks into a tiny clock sliver so your pixel-art wallpaper stays wide open. Move your mouse anytime to bring the controls back, press **`H`** to hide the HUD completely, or **`F` / `F11`** for fullscreen.

<p align="center">
  <img src="assets/screenshots/hud-campfire.png" width="49%" alt="VIGIL unobstructed focus mode with slim bottom sliver" />
  <img src="assets/screenshots/hud-sakura.png" width="49%" alt="VIGIL Sakura world with translucent frosted controls" />
</p>

### 3. Open the Study Journal (`J`)

Press **`J`** (or click **`JOURNAL`**) to slide open the frosted right-side drawer:

- **Knight Rank & Daily Goal:** Earn XP from every focus session (`Lv.1 Ember Keeper` → `Lv.6 Arcane Sage`), track your streak and focus purity %, and adjust your daily goal in 30-minute steps (`-` / `+`).
- **Custom Subjects:** Click **`+ ADD`** to create your own subjects (up to 8, auto-colored), click any chip to select it, or click **`DEL`** to remove the selected one.
- **Tasks Tab:** Click the input box (or press **`N`** from anywhere) to add session tasks, check them off with a chime, delete items, or clear completed ones.
- **Sessions Tab:** Review your total study time and recent completed sessions with subject, mode, duration, and purity %.
- **Mixer Tab:** Mix all four `44.1 kHz` ambient stems (`Campfire`, `Rain`, `Wind`, warm `Brown` noise) independently, or click **`WORLD`** to restore the current scene's preset.

<p align="center">
  <img src="assets/screenshots/hud-journal.png" width="100%" alt="VIGIL frosted Journal drawer with Knight rank, custom subjects, and tasks" />
</p>

### 4. Take Breaks & Finish

- Click **`BREAK`** (or press **`B`**) to ring the bell chime and start your earned break.
- Click **`DONE`** to finish and save the session to your Journal history and streak (`~/.config/vigil_blood.ini`).
- Click **`EN` / `TR`** (or press **`L`**) anytime to switch between English and Turkish.

---

## All 6 Animated Worlds

Every world loops seamlessly every `8.0s` (`12.5 FPS`, exact integer pixels) with a directional `8x8` Bayer wave-dissolve transition when switching scenes:

**1. Campfire** — *Smoldering cliffside coals & drifting embers*
![Campfire](assets/screenshots/world-campfire.gif)

**2. Sakura** — *Morning train over the bay & drifting petals*
![Sakura](assets/screenshots/world-sakura.gif)

**3. Dusk** — *Hilltop streetlamp, moths & valley lights*
![Dusk](assets/screenshots/world-dusk.gif)

**4. Midnight** — *Quiet snowfall & utility pole beacon*
![Midnight](assets/screenshots/world-midnight.gif)

**5. Payphone** — *Rainy booth & wet glass reflections*
![Payphone](assets/screenshots/world-payphone.gif)

**6. Shiro** — *Misty mountain keep & gliding flock*
![Shiro](assets/screenshots/world-shiro.gif)

---

## Install

### Prebuilt Linux Release (Recommended)

Download `vigil-v1.3.0-linux-x86_64.tar.gz` from [Releases](https://github.com/ilyemir/vigil/releases):

```bash
tar -xzf vigil-v1.3.0-linux-x86_64.tar.gz
cd vigil-v1.3.0-linux-x86_64
./install.sh
```

`install.sh` installs the binary, scenes, audio, icon, and application menu entry under `~/.local`, and asks whether you want a Desktop shortcut (`--desktop`, `--no-desktop`, and `--uninstall` are also supported).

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

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `Space` | Start or pause timer |
| `Tab` | Cycle `FLOW`, `25/5`, `50/10`, `STOP` |
| `1` – `6` | Switch pixel-art world |
| `B` | Start earned break |
| `J` | Open or close Journal drawer |
| `N` | Jump straight into adding a task |
| `H` | Toggle HUD-free wallpaper mode |
| `M` / `+` / `-` | Toggle sound or adjust volume (scroll wheel also works) |
| `D` | Log a distraction |
| `L` | Switch English / Turkish |
| `F` / `F11` | Toggle fullscreen |
| `Esc` / `Q` | Close overlay or quit |

## Credits & License

MIT License — see [LICENSE](LICENSE). Artwork and CC0 audio attributions are listed in [CREDITS.md](CREDITS.md).
