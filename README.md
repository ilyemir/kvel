<p align="center">
  <img src="assets/logo.png" width="64" alt="VIGIL icon" />
</p>

<h1 align="center">VIGIL</h1>

<p align="center">
  A minimalist pixel-art study timer and ambient focus desktop app written in <a href="https://github.com/anomalyco/blood">Blood</a> (~570 KB native Linux binary).
</p>

<p align="center">
  <img src="assets/screenshots/vigil-reel.gif" width="100%" alt="VIGIL — all 6 animated pixel-art worlds back-to-back" />
</p>

---

## How to Use VIGIL

### 1. Pick a World, Mode & Subject

Launch VIGIL and choose your environment from the top bar (`1`–`6`), cycle your study mode (`Tab` or click the mode label), and pick what you're studying from the subject chip on the bottom bar.

- **`FLOW`** — Flowmodoro: study as long as you stay in flow, enter **Deep Flow** after 25 min, and earn a `1:5` break automatically.
- **`25/5`** & **`50/10`** — Non-punitive Pomodoro timers: hitting `00:00` rings the bell and enters **Overflow (`+MM:SS`)** instead of interrupting your thought; press `B` or `DONE` to log every extra second.
- **`STOP`** — Clean open-ended stopwatch.

<p align="center">
  <img src="assets/screenshots/hud-idle.png" width="100%" alt="VIGIL launch screen with full-bleed wallpaper and compact bottom bar" />
</p>

### 2. Focus Without Clutter (and Save Battery)

Press **`Space`** (or click **`START`**) to begin. The scene lifts gently into full clarity, the top bar fades out, and the bottom bar shrinks into a slim clock sliver so your pixel-art wallpaper stays wide open.

- **State-Reactive Worlds:** `IDLE` softly dims the viewport, `FLOW` opens full clarity, `DEEP FLOW` settles calmly with `accent_alt`, `PAUSED` breathes slowly, and `BREAK` shifts cool while ducking ambient audio to `60%`.
- **Battery-Saver `ECO` Mode (`E` or top-right `ECO`):** Skips blur passes, drops idle rendering to `1.0 FPS` (`4.0 FPS` while interacting), and halts rendering (`0.0%` CPU) when hidden on another workspace.
- Move your mouse anytime to reveal controls, press **`H`** for pure HUD-free wallpaper mode, or **`F` / `F11`** for fullscreen.

<p align="center">
  <img src="assets/screenshots/hud-campfire.png" width="49%" alt="VIGIL unobstructed focus mode with slim bottom sliver" />
  <img src="assets/screenshots/hud-sakura.png" width="49%" alt="VIGIL Sakura world with train paused mid-bridge and ECO toggle" />
</p>

### 3. Open the Study Journal (`J`)

Press **`J`** (or click **`JOURNAL`**) to slide open the right-side drawer:

- **Knight Rank & Daily Goal:** Earn passive XP from focus time (`Lv.1 Ember Keeper` → `Lv.6 Arcane Sage`), track your epoch-day streak and focus purity %, and adjust your daily goal in 30-minute steps (`-` / `+`).
- **Custom Subjects:** Click **`+ ADD`** to create your own subjects (up to 8, auto-colored), click any chip to select it, or click **`DEL`** to remove the selected one.
- **Tasks Tab:** Click the input box (or press **`N`** from anywhere) to add session tasks, check them off with a soft harmonic fifth chime, delete items, or clear completed ones.
- **Sessions Tab:** Review your **14-day pixel consistency strip (`14D`)**, total study time, and recent completed sessions with subject, mode, duration, and purity %.
- **Mixer Tab:** Mix all four `44.1 kHz` ambient stems (`Campfire`, `Rain`, `Wind`, warm `Brown` noise) independently with `420ms` equal-power crossfades and stereo decorrelation, or click **`WORLD`** to restore the current scene's preset. The phase-completion bell rings even while ambient audio is muted.

<p align="center">
  <img src="assets/screenshots/hud-journal.png" width="100%" alt="VIGIL Journal drawer with Knight rank, custom subjects, and 14-day consistency strip" />
</p>

### 4. GNOME Top Bar, Waybar & CLI Integration

`install.sh` automatically installs an event-driven **GNOME Shell Top-Bar extension** (`vigil@ilyemir.github.io`, GNOME 45–51, zero polling while offline) and copies ready-to-use **Waybar** configs to `~/.local/share/vigil/waybar/`.

```bash
vigil --waybar          # Waybar JSON status (verifies PID liveness)
vigil --status          # Compact tmux/Polybar status line
vigil --toggle          # Start/pause running VIGIL (or launch & start)
vigil --break           # Start break remotely
vigil --done            # Finish & log session remotely
vigil --next-world      # Cycle world remotely
vigil --eco-toggle      # Toggle ECO battery-saver mode remotely
vigil --world sakura --mode 25 --start --eco
```

---

## All 6 Animated Worlds

Every world loops seamlessly every **`16.0s`** with quiet study-friendly rest intervals (`32.0s` macro cadence in live mode) and a directional `8x8` Bayer wave-dissolve transition synced to a `420ms` equal-power audio crossfade:

**1. Campfire** — *Smoldering cliffside coals, clean crescent moon & drifting embers*
![Campfire](assets/screenshots/world-campfire.gif)

**2. Sakura** — *Stop-and-go morning train over the bay & drifting petals*
![Sakura](assets/screenshots/world-sakura.gif)

**3. Dusk** — *Hilltop streetlamp, smooth orbiting moths & valley lights*
![Dusk](assets/screenshots/world-dusk.gif)

**4. Midnight** — *Quiet snowfall & utility pole beacon*
![Midnight](assets/screenshots/world-midnight.gif)

**5. Payphone** — *Calm rainy booth, surface-terminated rain & puddle ripples*
![Payphone](assets/screenshots/world-payphone.gif)

**6. Shiro** — *Unlit misty mountain keep & gliding flock*
![Shiro](assets/screenshots/world-shiro.gif)

---

## Install

### Prebuilt Linux Release (Recommended)

Download `vigil-v1.5.0-linux-x86_64.tar.gz` from [Releases](https://github.com/ilyemir/vigil/releases):

```bash
tar -xzf vigil-v1.5.0-linux-x86_64.tar.gz
cd vigil-v1.5.0-linux-x86_64
./install.sh
```

`install.sh` installs the binary, scenes, audio, Waybar snippet, icons, desktop launcher, and GNOME Shell top-bar extension (`--desktop`, `--no-desktop`, `--no-gnome-bar`, and `--uninstall` are supported).

### For Windows Users (No Setup Required)

1. Open the [latest VIGIL release](https://github.com/ilyemir/vigil/releases/latest).
2. Download **`vigil-v1.5.0-windows-setup.exe`** (or **`Install-VIGIL.bat`** from the repo's `windows/` folder — no admin rights or command prompt needed).
3. Double-click the downloaded file to install VIGIL, create Desktop and Start Menu shortcuts, and launch it right away.

*Using the portable `.zip` instead?* Right-click the zip, choose **Extract All**, open the folder, and double-click **`Launch-VIGIL.bat`** (or `vigil.exe`).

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
| `E` | Toggle `ECO` battery-saver mode |
| `H` | Toggle HUD-free wallpaper mode |
| `?` / `F1` | Open quick-start guide |
| `M` / `+` / `-` | Toggle sound or adjust volume (scroll wheel also works) |
| `D` | Log a distraction |
| `L` | Switch English / Turkish |
| `F` / `F11` | Toggle fullscreen |
| `Esc` / `Q` | Close overlay or quit |

## Credits & License

MIT License — see [LICENSE](LICENSE). Artwork and CC0 audio attributions are listed in [CREDITS.md](CREDITS.md).
