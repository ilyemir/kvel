# Changelog

All notable changes to KVEL are documented in this file. Versioning follows [Semantic Versioning](https://semver.org/) (`MAJOR.MINOR.PATCH`).

## [2.0.2] - 2027-01-01

### Changed
- **World 7 (`Alcove` / `Pervaz`) Scene & Palette Upgrade:** Replaced procedural flat room geometry with a richer, quantized `320x180` -> `640x360` pixel-art night study interior (three-pane wooden window with latch, overhead utility wire, layered rainy city skyline, crescent moon, articulated brass lamp, stacked books with steaming ceramic mug, potted plant, drawers, and recessed bookshelf).
- **Darker Cat Palettes & Pixel-Aware Contact Shadows:** Shifted the orange tabby coat to a richer, darker burnt-orange/amber palette (with muted warm buff chin/paw accents) and shifted the grey cat coat to a moodier slate/charcoal grey with a subtle warm lamp-bounce rim and grounded pixel-aware contact shadows.
- **Expanded `Alcove` Rain & Living Accents:** Added 2-plane exterior rain, pause-and-slip glass droplets aligned to the new window panes, subtle distant apartment window twinkle, gentle curling mug steam wisp, and breathing lamp halo centered on the bulb (`(160, 188)`). Refreshed `assets/screenshots/world-alcove.gif` and `assets/screenshots/kvel-reel.gif`.

## [2.0.1] - 2027-01-01

### Fixed
- **World 7 (`Alcove` / `Pervaz`) Pixel-Art Sprites:** Replaced hand-coded ASCII cat rows in `scenes.blood` with palette-quantized, grid-aligned pixel-art cat sprites baked into `assets/scenes/alcove.{png,rgb}` and `assets/scenes/alcove_break.{png,rgb}`. Smoothed the brass gooseneck lamp arm curve, softened contact shadows, centered the lamp, both cats, and crescent moon inside the `960x1080` safe zone, and occluded exterior rain streaks and glass beads behind the lamp shade, moon, and both cats.
- **Responsive Window Resize & Aspect-Ratio Compositor:** Split presentation in `c/platform_linux.c` and `c/platform_win.c` into a cover-scaled `640x360` scene layer (`0.62` vertical focal anchor on short/ultrawide windows) and a separate transparent ARGB HUD layer scaled at exact integer pixel scale (`ui_scale_for`). Added dynamic `(vw, vh)` viewport layout in `canvas.blood` and `hud.blood` (centered 2-row top bar below `560px`, anchored bottom bar, drawer-relative Journal bounds with dynamic row caps, centered modals), lowered minimum window size to `380x260` for narrow tiling, and switched X11 fullscreen toggle to `_NET_WM_STATE_TOGGLE` (`2`).
- **Media & Tests:** Regenerated `assets/screenshots/world-alcove.gif`, `assets/screenshots/kvel-reel.gif`, and `assets/screenshots/hud-*.png`. Added multi-viewport hitbox bounds test covering `(480, 540)`, `(380, 260)`, `(640, 360)`, `(640, 400)`, and `(854, 360)`.

## [2.0.0] - 2027-01-01

### Added
- **Complete Rebrand to KVEL:** Renamed binary (`kvel`), CLI flags, IPC paths (`kvel-status.json`, `kvel.cmd`), X11 `WM_CLASS` (`kvel`/`KVEL`), PulseAudio client name, desktop launcher, GNOME Shell extension (`kvel@ilyemir.github.io`), Waybar module (`custom/kvel`), Windows tooling (`Install-KVEL.bat`, `Launch-KVEL.bat`, `kvel.iss`, `kvel.exe`), config/data paths (`~/.config/kvel/journal.ini`, `~/.local/share/kvel/`), and documentation.
- **Automatic Legacy Migration:** Startup check copies legacy Journal data, XP/Knight Rank, streaks, and custom subjects automatically when `kvel` paths do not exist yet.
- **7th Pixel-Art World (`Alcove` / `Pervaz`):** Integer-scaled `640x360` nocturnal windowsill scene with dark rainy glass, warm brass desk lamp, and two unnamed cats (`IDLE`/`FLOW`/`DEEP FLOW`/`PAUSED`/`BREAK` state reactivity, `16.0s` seamless loop, `32.0s` live cadence, `8x8` Bayer dissolve, `420ms` equal-power audio crossfade, `Rain` + low `Brown` + faint `Wind` preset, `1.0 FPS` idle `ECO` mode).
- **Auto-DND Hook (`--dnd` + top-bar `DND` toggle + `--dnd-toggle`):** Suppresses GNOME (`gsettings`), Dunst (`dunstctl`), or Mako (`makoctl`) notifications during active focus sessions and restores the previous state on break, pause, AFK prompt, or exit/signal cleanup.
- **AFK / Idle Protection:** Detects 15+ minute OS idle periods (`libXss` on Linux via `dlopen`, `GetLastInputInfo` on Windows) and prompts on return to discard or keep the idle duration.
- **Journal Backup CLI:** Added `kvel --export json|csv [file]` and `kvel --import <file>` for portable JSON, CSV, and INI backups.
- **Hyprland Snippet:** Added `extras/hyprland/kvel.conf` with `windowrulev2` rules installed to `~/.local/share/kvel/hyprland/` and `/usr/share/kvel/hyprland/`.
- **Debian Packaging & Unified Release Pipeline:** Added reproducible `packaging/build-deb.sh` generating `kvel_<version>_amd64.deb` and updated `.github/workflows/release.yml` to build and attach Linux (`.deb` + `.tar.gz`) and Windows (`.zip` + setup `.exe`) release artifacts.

### Changed
- **Strict UI & Copy Cleanup:** Removed all scene flavor subtitles from world switching toasts and HUD strings across all 7 worlds, displaying only bare world names. Replaced blur-heavy panels with flat `#121014`/`#1B181F` surfaces, crisp `1px` `#2E2933` borders, and `#E08A44` / `#8F99A8` tokens.
- **Updated Media & Docs:** Added `assets/screenshots/world-alcove.gif`, replaced reel with 7-world `assets/screenshots/kvel-reel.gif`, regenerated HUD screenshots, and rewrote `README.md`.

## [1.5.0] - 2027-01-01
- Added first-launch 3-step onboarding overlay and native Win32 Windows build support.

## [1.4.0] - 2026-12-31
- Added state-reactive worlds, non-punitive Pomodoro overflow, `ECO` battery-saver mode, 14-day consistency strip, GNOME Shell extension, Waybar module, and `420ms` equal-power stereo audio crossfades.

## [1.3.0] - 2026-12-31
- Deep pixel-art animation pass across the initial six worlds and directional `8x8` Bayer wave-dissolve transitions.

## [1.2.0] - 2026-12-30
- Added Journal drawer, custom subject management, tasks checklist, and 4-channel ambient mixer.

## [1.0.0] - 2026-12-30
- Native Blood (`v0.0.28`) rewrite with C11 X11/PulseAudio host.
