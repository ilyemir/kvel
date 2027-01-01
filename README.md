<p align="center">
  <img src="assets/logo.png" width="64" alt="KVEL icon" />
</p>

<h1 align="center">KVEL</h1>

<p align="center">
  A minimalist pixel-art study timer and ambient focus desktop app written in <a href="https://github.com/anomalyco/blood">Blood</a>.
</p>

<p align="center">
  <img src="assets/screenshots/kvel-reel.gif" width="100%" alt="KVEL: all 7 animated pixel-art worlds back-to-back" />
</p>

---

## Overview

KVEL runs as a native desktop window (X11/XWayland + PulseAudio on Linux, Win32 + `winmm` on Windows) with seven seamless `640x360` pixel-art worlds, a 4-stem `44.1 kHz` ambient mixer, Flowmodoro/Pomodoro modes, a persistent Study Journal, Auto-DND, AFK idle protection, and portable JSON/CSV backups.

- **`FLOW`** (Flowmodoro): study continuously, enter **Deep Flow** after 25 min, and earn a `1:5` break automatically.
- **`25/5`** & **`50/10`** (Pomodoro): reaching `00:00` rings the bell and enters **Overflow (`+MM:SS`)** instead of interrupting your focus; press `B` or `DONE` to log every extra second.
- **`STOP`**: open-ended stopwatch.

<p align="center">
  <img src="assets/screenshots/hud-idle.png" width="100%" alt="KVEL launch screen with 7 worlds, DND toggle, and compact bottom bar" />
</p>

---

## Key Features

### Focus Chrome & `ECO` Mode
Press **`Space`** (or click **`START`**) to begin. Top-bar controls fade out and the bottom bar shrinks into a slim clock sliver.
- **State-Reactive Worlds:** `IDLE` softly dims the viewport, `FLOW` opens full clarity, `DEEP FLOW` shifts calmly toward `accent_alt`, `PAUSED` slows/pauses ambient motion, and `BREAK` shifts cool while ducking ambient audio to `60%`.
- **Battery-Saver `ECO` Mode (`E`):** Drops idle rendering to `1.0 FPS` (`4.0 FPS` while interacting), skips unnecessary transitions, and pauses rendering completely when hidden on another workspace.
- **Pure Wallpaper Mode (`H`)** and **Fullscreen (`F` / `F11`)**.

<p align="center">
  <img src="assets/screenshots/hud-campfire.png" width="49%" alt="KVEL focus mode with slim bottom sliver" />
  <img src="assets/screenshots/hud-sakura.png" width="49%" alt="KVEL Sakura world" />
</p>

### Study Journal (`J`) & Backups
- **Knight Rank & Daily Goal:** Passive XP from focus time (`Lv.1 Ember Keeper` to `Lv.6 Arcane Sage`), epoch-day streak tracking across year boundaries, focus purity %, and 30-minute daily goal controls.
- **Custom Subjects:** Create up to 8 auto-colored subjects (`+ ADD` / `DEL`).
- **Tasks Tab:** Click the input box (or press **`N`**) to add session tasks, check them off, delete, or clear completed items.
- **Sessions Tab:** Review your **14-day pixel consistency strip (`14D`)**, total study time, and recent session log.
- **Mixer Tab:** Blend all four `44.1 kHz` ambient stems (`Campfire`, `Rain`, `Wind`, `Brown`) with `420ms` equal-power crossfades and stereo decorrelation, or click **`WORLD`** to load the current scene preset.
- **Legacy Data Migration:** On first launch, if `~/.config/kvel/journal.ini` or `~/.local/share/kvel/` does not exist yet while older data does, KVEL migrates your Journal, XP/Knight Rank, streaks, and custom subjects automatically.

<p align="center">
  <img src="assets/screenshots/hud-journal.png" width="100%" alt="KVEL Journal drawer with Knight rank, custom subjects, and 14-day consistency strip" />
</p>

### Auto-DND Hook (`--dnd` / Top-Bar `DND`)
Enable **`DND`** in the top bar (or launch with `kvel --dnd`) to suppress desktop notifications during active focus sessions (`FLOW`, `25/5`, `50/10`) via:
- GNOME (`gsettings set org.gnome.desktop.notifications show-banners false`)
- Dunst (`dunstctl set-paused true`)
- Mako (`makoctl mode -a do-not-disturb`)

Your previous notification state is captured and restored automatically on `BREAK`, `PAUSED`, AFK pause, normal quit, or `SIGINT`/`SIGTERM` cleanup.

### AFK / Idle Protection
To stop forgotten `FLOW` or `STOP` timers from inflating XP or purity, KVEL queries OS idle time (`libXss` on X11 when installed, `GetLastInputInfo` on Windows). If you remain idle for 15+ minutes during an open-ended or overflow session, KVEL pauses upon your return and asks whether to **DISCARD (`Enter`)** or **KEEP (`K`)** the idle duration.

### Journal Backup CLI (`--export` / `--import`)
```bash
kvel --export json                      # print JSON backup to stdout
kvel --export csv backup.csv            # write CSV backup to file
kvel --export json kvel-backup.json     # write JSON backup to file
kvel --import kvel-backup.json          # restore backup (JSON, CSV, or INI)
```

### GNOME Top Bar, Waybar, Hyprland & IPC
- **GNOME Shell Extension:** `kvel@ilyemir.github.io` (GNOME 45-51, event-driven with zero polling while offline).
- **Waybar Module:** Installed to `~/.local/share/kvel/waybar/` (or `/usr/share/kvel/waybar/` with `.deb`).
- **Hyprland Snippet:** Ready-to-use `windowrulev2` rules (float, size, pin) installed to `~/.local/share/kvel/hyprland/kvel.conf` (or `/usr/share/kvel/hyprland/kvel.conf` with `.deb`).

```bash
kvel --waybar
kvel --status
kvel --toggle
kvel --break
kvel --done
kvel --next-world
kvel --eco-toggle
kvel --dnd-toggle
kvel --show
kvel --world alcove --mode 25 --start --dnd --eco
```

---

## All 7 Animated Worlds

Every world loops seamlessly every **`16.0s`** (`32.0s` macro cadence in live mode) with directional `8x8` Bayer wave-dissolve transitions and `420ms` equal-power audio crossfades:

**1. Campfire**
![Campfire](assets/screenshots/world-campfire.gif)

**2. Sakura**
![Sakura](assets/screenshots/world-sakura.gif)

**3. Dusk**
![Dusk](assets/screenshots/world-dusk.gif)

**4. Midnight**
![Midnight](assets/screenshots/world-midnight.gif)

**5. Payphone**
![Payphone](assets/screenshots/world-payphone.gif)

**6. Shiro**
![Shiro](assets/screenshots/world-shiro.gif)

**7. Alcove** (nocturnal wooden windowsill, amber desk lamp, rainy panes, two unnamed cats with calm breathing and break-time interaction; `Rain` + low `Brown` + faint `Wind` audio preset)
![Alcove](assets/screenshots/world-alcove.gif)

---

## Install

### Debian / Ubuntu (`.deb`, Recommended)

Download `kvel_2.0.2_amd64.deb` from [Releases](https://github.com/ilyemir/kvel/releases):

```bash
sudo apt install ./kvel_2.0.2_amd64.deb
```

Installs `/usr/bin/kvel`, `/usr/share/kvel/` (scenes, audio, Waybar and Hyprland snippets, GNOME extension bundle), `/usr/share/applications/kvel.desktop`, and icons in `/usr/share/icons/hicolor/`.

### Linux Tarball

Download `kvel-v2.0.2-linux-x86_64.tar.gz` from [Releases](https://github.com/ilyemir/kvel/releases):

```bash
tar -xzf kvel-v2.0.2-linux-x86_64.tar.gz
cd kvel-v2.0.2-linux-x86_64
./install.sh
```

`install.sh` installs the binary, assets, Waybar and Hyprland snippets, icons, launcher, and GNOME Shell extension (`--desktop`, `--no-desktop`, `--no-gnome-bar`, and `--uninstall` supported).

### Windows

1. Open the [latest KVEL release](https://github.com/ilyemir/kvel/releases/latest).
2. Download **`kvel-2.0.2-windows-setup.exe`** (or run **`windows/Install-KVEL.bat`**, no admin rights needed).
3. For the portable `.zip`, extract all files and run **`Launch-KVEL.bat`** (or `kvel.exe`).

### Build from Source

Requires Linux x86-64 with Clang 16+, `libx11-dev`, `libpulse-dev`, and `dpkg-dev` (for `.deb` builds).

```bash
curl -fsSL https://blood-lang.org/install.sh | sh
export PATH="$HOME/.blood/bin:$PATH"

git clone https://github.com/ilyemir/kvel.git
cd kvel
blood check && blood test && blood build -o kvel
./install.sh
```

To build the Debian package locally:

```bash
./packaging/build-deb.sh
# Outputs dist/kvel_2.0.2_amd64.deb
```

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `Space` | Start or pause timer |
| `Tab` | Cycle `FLOW`, `25/5`, `50/10`, `STOP` |
| `1` - `7` | Switch pixel-art world |
| `B` | Start earned break |
| `J` | Open or close Journal drawer |
| `N` | Jump straight into adding a task |
| `E` | Toggle `ECO` battery-saver mode |
| `H` | Toggle HUD-free wallpaper mode |
| `?` / `F1` | Open quick-start guide |
| `M` / `+` / `-` | Toggle sound or adjust volume |
| `D` | Log a distraction |
| `L` | Switch English / Turkish |
| `F` / `F11` | Toggle fullscreen |
| `Esc` / `Q` | Close overlay or quit |

During the AFK return prompt: `Enter` / `Backspace` / `D` discards idle time, `K` / `Esc` keeps it.

---

## Paths & Config

- Journal & preferences: `~/.config/kvel/journal.ini` (Windows: `%APPDATA%\kvel\journal.ini`)
- User assets, Waybar, Hyprland: `~/.local/share/kvel/` (`.deb`: `/usr/share/kvel/`)
- IPC status/command files: `$XDG_RUNTIME_DIR/kvel-status.json` & `$XDG_RUNTIME_DIR/kvel.cmd`

## Credits & License

MIT License. See [LICENSE](LICENSE) and [CREDITS.md](CREDITS.md).
