# Changelog

All notable changes to VIGIL are documented in this file. Versioning follows [Semantic Versioning](https://semver.org/) (`MAJOR.MINOR.PATCH`) per [AGENTS.md](AGENTS.md).

## [1.2.1] - 2026-12-31

### Changed
- Added a combined 6-world back-to-back showcase reel (`assets/screenshots/vigil-reel.gif`) at the top of `README.md`.
- Rewrote `README.md` with a clear step-by-step usage walkthrough and full-width sequential GIFs for all 6 animated worlds.

## [1.2.0] - 2026-12-30

### Added
- Restored right-side frosted **Journal drawer** (`J`) with Knight Rank & XP, streak & purity %, adjustable daily goal (`-/+`), interactive **Tasks** checklist with live keyboard typing (`N`), **Sessions** history, and **4-Channel Ambient Mixer** (`campfire`, `rain`, `wind`, `brown`).
- 1-click custom **Subject management** inside the Journal (`+ ADD` / `DEL`, up to 8 subjects in a 2-row chip grid, persistent colors and session history snapshots).
- Pure HUD-free wallpaper toggle (`H`) and dynamic ~75% screen-width 16:9 centered startup window.
- Interactive Linux installer (`install.sh`) with Desktop shortcut prompt and install-dir asset fallback (`~/.local/share/vigil/assets`).
- Crisp 16x16 obsidian/crimson/ember pixel-art app icon (`assets/logo.png`, `assets/logo.svg`).
- Repository versioning and release policy (`AGENTS.md`).

### Changed
- Replaced centered idle timer card and auto-fullscreen with a full-bleed unobstructed wallpaper view and a razor-thin bottom bar that collapses to a slim focus sliver.
- Streamlined `README.md` and `CONTRIBUTING.md` for the Blood release.

## [1.1.0] - 2026-12-30

### Added
- Frosted-glass HUD panels with 2-pass box blur, crisp `5x7` bitmap font, hover underlines, and world-switch caption toast.
- Smooth idle-to-focus lighting transition and single-source-of-truth `HitBox` click handling.

## [1.0.0] - 2026-12-30

### Added
- Complete rewrite from Rust/egui to **Blood (`v0.0.28`)** with a minimal C11 X11/PulseAudio host (`~390 KB` native binary).
- Six mathematically seamless `8.0s` looping pixel-art worlds (`Campfire`, `Sakura`, `Dusk`, `Midnight`, `Payphone`, `Shiro`) and `44.1 kHz` ambient PCM stems.

## [0.3.0] - 2026-12-24

### Added
- Cross-platform Windows and macOS support:
  - Atomic file replacement helper (`replace_file_atomic`) fixing Windows `fs::rename` overwrite errors.
  - Portable `std::env::temp_dir()` fallback for `vigil-live.json`.
  - Cross-platform desktop notifications (`notify-send` on Linux, `osascript` on macOS, hidden PowerShell `NotifyIcon` on Windows with `CREATE_NO_WINDOW`).
  - Linux-only `eframe` display features (`wayland`, `x11`) scoped under `[target.'cfg(target_os = "linux")'.dependencies]`.
  - PowerShell build and install script at `scripts/install-windows.ps1`.
- Global English default interface across GUI, Braille TUI, CLI, and Markdown reports.
- Instant `EN / TR` language toggle inside the drawer header (persisted in `journal.json`) plus `--lang en|tr` CLI flag.
- Community health documentation (`CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, `SECURITY.md`, issue and PR templates).

### Changed
- Default subjects, knight rank titles, weekday labels, and demo screenshots updated to English.
- Enriched `Cargo.toml` metadata (`authors`, `repository`, `homepage`, `readme`, `keywords`, `categories`).

## [0.2.0] - 2026-12-24

### Added
- Renamed project from `KADRAN` to `VIGIL` with automatic read-migration from legacy `kadran/journal.json`.
- Upgraded all five pixel-art worlds to HD `640x360` (160-color palette) with exact integer scaling (`2x` on `1280x720`, `1x` on `640x360` Zen).
- Replaced Library with the 5th world: **Orbit** (starship observation cabin with ringed planet, live CRT telemetry, console LEDs, meteor, and steaming mug).
- Added pixel-locked subject animations (cat breathing, blinking/waking eyes, ear twitch, tail and ivy sway; knight armor breathing, boiling multi-tongue campfire, shooting star; Night City highway traffic, scanline billboards, puddle ripples; Station train steam and alternating crossing lights).
- Added interactive scene clicks and smooth ~260 ms world crossfades.
- Upgraded audio engine to a 6-channel real-time procedural DSP mixer including a new 26 Hz rhythmic cat purr synthesizer, soft-limited stereo summing, and interaction chimes.
- Added persisted study task checklist inside the drawer (`Tasks` tab) with focus-note linking.

## [0.1.0] - 2026-12-24

### Added
- Initial Rust study chronometer with Flowmodoro (5:1 + `1.25x` Deep Flow bonus), Pomodoro (50/10), and Rattrapante lap stopwatch.
- Procedural 48 kHz stereo ambient audio, 12-week heatmap, session journal, Waybar JSON status, and Ratatui Braille TUI.
