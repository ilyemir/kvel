# Changelog

All notable changes to VIGIL are documented in this file. Versioning follows [Semantic Versioning](https://semver.org/) (`MAJOR.MINOR.PATCH`) per [AGENTS.md](AGENTS.md).

## [1.5.0] - 2027-01-01

### Added
- **First-Launch Onboarding Overlay (`hud.blood`, `main.blood`, `journal.blood`):**
  - Automatically displays once on first launch (`has_seen_tutorial=0` in `vigil_blood.ini`; existing users with recorded sessions migrate as already seen).
  - Compact 3-step dark obsidian overlay (`1/3` Welcome, `2/3` real Keyboard Shortcuts cheat sheet, `3/3` Worlds & Audio) in both English and Turkish (`EN` / `TR`).
  - Full keyboard navigation (`Enter` / `Space` / `→` next, `←` back, `Esc` / `Q` dismiss immediately) with complete background keybind and hitbox isolation while open.
  - Reopen anytime with `?`, `F1`, or clicking the compact `?` button in the top-right bar (`H` remains bound to Hide HUD).
- **One-Click Windows Support & Packaging:**
  - Native Win32 + `winmm` host (`c/platform_win.c`) with nearest-neighbor `StretchDIBits`, `F11` fullscreen, on-demand stereo `waveOut` mixer matching Linux (`420ms` equal-power crossfade, `43%` macro-offset decorrelation, break ducking, 4 micro-SFX, decoupled bell), executable-relative asset loading, and cross-platform config paths (`%APPDATA%\vigil\vigil_blood.ini`).
  - Multi-size `assets/logo.ico` embedded in PE metadata via `package.blood`.
  - Non-admin Inno Setup installer (`windows/vigil.iss`), self-contained one-click downloader/launcher (`windows/Install-VIGIL.bat`) with friendly error pauses, portable launcher (`windows/Launch-VIGIL.bat`), and automated `.github/workflows/release-windows.yml` GitHub Actions release pipeline.

## [1.4.0] - 2026-12-31

### Added
- **State-Reactive Living Worlds (`IDLE` / `FOCUS` / `DEEP FLOW` / `PAUSED` / `BREAK`):** Smooth focus lighting veil, calm deep-flow sanctuary shift, gentle `0.5 Hz` breathing dot when paused, and cool twilight break tint paired with **Adaptive Audio Ducking** (ambient stems dip smoothly to `60%` during breaks).
- **Non-Punitive Pomodoro Overflow:** When `25/5` or `50/10` reaches `00:00`, the completion bell rings once and counts up in `accent_alt` (`+MM:SS`) with a calm `BREAK` cue instead of breaking focus; pressing `B` or `DONE` logs every overflow second.
- **Battery-Saver `ECO` Mode (`E` or top-right `ECO` button):** Persists in `~/.config/vigil_blood.ini`, skips blur passes for flat obsidian panels, uses integer-fast atmosphere tinting, drops idle rendering to `1.0 FPS` (`4.0 FPS` while interacting), and pauses all rendering (`0.0%` CPU) when hidden/unmapped via `MapNotify`/`UnmapNotify`/`VisibilityNotify`.
- **14-Day Pixel Consistency Strip:** Crisp `14D` (`14G` in TR) heatmap row inside `Journal -> Sessions` backed by `day_hist=YYYYMMDD|secs`.
- **Linux Top-Bar & CLI Ecosystem:**
  - Native event-driven **GNOME Shell Top-Bar Extension** (`extras/gnome-extension/vigil@ilyemir.github.io`, GNOME 45–51, zero polling while offline) auto-installed by `install.sh`.
  - Ready-to-use **Waybar module** (`extras/waybar/`) plus atomic `$XDG_RUNTIME_DIR/vigil-status.json` IPC, crash-safe `kill(pid, 0)` liveness checks, and zero-script `--waybar` / `--status` readers.
  - Remote control IPC mailbox (`--toggle`, `--break`, `--done`, `--next-world`, `--eco-toggle`, `--show`) and full launch flags (`--world`, `--mode`, `--subject`, `--start`, `--zen`, `--fullscreen`, `--eco`, `--unmute`, `--lang`, `-v`, `-h`).
  - X11 `_NET_WM_ICON` (16x16 ARGB ember icon), `_NET_WM_PID`, and non-blocking `notify-send` desktop notifications on timer thresholds.
- **Audio Engine Polish (`c/platform_linux.c`):** `420ms` equal-power (`sin`/`cos`) stem crossfading synced to world dissolves, macro-offset (`43%` buffer length, zero Haas comb-filtering) stereo decorrelation, 4 low-passed tactile procedural micro-SFX (woody click, start tack, pause/distraction thud, harmonic fifth task chime), and on-demand PulseAudio idle sleep (`0.0%` audio CPU while muted).

### Changed
- **Study-App Breathing Room & Targeted World Fixes (`LOOP_SECS = 16.0s`, `32.0s` live rest cadence; Midnight kept untouched):**
  - **Sakura:** Stop-and-go morning train (cubic ease-out glide → stationary mid-bridge pause → cubic ease-in departure → empty bridge stillness window).
  - **Dusk:** Replaced jittery hover jumps with smooth continuous low-velocity Lissajous/ellipse moth orbits (`< 0.76 px/frame` max) and removed the harsh lamp voltage blink.
  - **Payphone:** Rebuilt rain as a calm 3-plane surface-terminated perspective system (stopping on booth roof, hedges, guardrails, and wet asphalt) with coupled 3-frame V-splashes and reflection-tinted `3:1` elliptical puddle ripples; removed both heavy Bayer booth halos and the double-dip fluorescent strobe.
  - **Shiro:** Removed all keep lantern/window flicker, neutralized baked warm pixels inside the castle gallery, removed the stray roof pennant specks, and gave the bird flock a serene misty rest window.
  - **Campfire:** Removed the circular Bayer halo stamped inside the crescent moon so the moon stays crisp against the night sky.
- **Turkish (`TR`) localization fixes:** Localized world-switch toast subtitles, `ECO` mode strings, `OVER` (`ASIM`), `14D` (`14G`), and Mixer footer shortcut hints.
- **Regenerated visual showcases:** Lean `16.0s` world GIFs (`world-*.gif`, `214–569 KB`), curated `21.6s` `vigil-reel.gif` (`1.2 MB`, capturing Sakura's train glide/pause), and refreshed `v1.4.0` HUD screenshots showing `ECO` and the `14D` Sessions strip.

### Fixed
- **Critical New Year's Eve Streak Bug:** Replaced decimal `YYYYMMDD` subtraction (`gap > 70`) in `journal_rollover_day` with exact Howard Hinnant epoch-day math and separate `last_study_ymd` tracking so `2026-12-31 → 2027-01-01` preserves and increments streaks cleanly, and launching without studying never fakes a study day.
- **Muted Ambient Silenced Pomodoro Bell:** Decoupled phase-completion `bell.pcm` playback from ambient mute so timers ring cleanly even when background stems are muted (silenced only at `0%` master volume).
- **Audio Transient Collision:** Removed duplicate `click()` firing on the same frame as `bell()` when pressing `BREAK` / `DONE`, and replaced full ceremony bells on task check-offs with a quiet harmonic fifth micro-chime.

### Removed
- Purged `~1.5 MB` of unused legacy Rust-era files (`assets/audio/*.ogg`, `assets/fonts/*.ttf`, old `v0.2.0` screenshots, empty `src/`, and obsolete `scripts/install-windows.ps1`).

## [1.3.0] - 2026-12-31

### Changed
- **Deep pixel-art & animation overhaul across all 6 worlds (`canvas.blood`, `scenes.blood`):** strict integer pixel grid, `2x2`/`4x4`/`8x8` ordered Bayer dithering (zero soft alpha halo smear), hue-shifted palettes, `12.5 FPS` pixel cadence, and decoupled harmonic divisors of the seamless `8.0s` loop.
  - **Campfire:** Multi-frequency breathing coals (`1x/3x/5x`), log-settle spark-pop burst, hue-shift decaying embers with ease-out rise and wind sway, `1px` heat shimmer, swaying rim-lit grass tufts, and fire-facing silhouette rim-light.
  - **Sakura:** Reconstructed bridge span with a live passing 3-car morning train (`1x`), horizontal sunlit windows, rippled bay water train + sun reflections, horizon cloud drift, blossom twig sway, and 2-depth petals with 4-frame 3D tumbling silhouettes.
  - **Dusk:** Bayer-dithered streetlamp cone with voltage micro-dip and floating dust motes, 3 erratic hover/dart moths dynamically lit inside the cone and dark silhouettes outside, async harmonic valley lights, gliding distant car headlight, and traveling grass rustle.
  - **Midnight:** 3-layer parallax snowfall with beacon and streetlamp light catch, slow-rise/long ease-out pole beacon with synchronized collar glints, and `1px` catenary wind sag on hanging power lines.
  - **Payphone:** 2-depth diagonal rain with 3-frame V-shaped pixel splashes, stick-slip glass condensation droplets with wet trails, `1px` horizontal puddle ripple distortion (zero booth warp), and moody fluorescent hum reflected on wet glass edges.
  - **Shiro:** 2-plane parallax scrolling Bayer-dithered mist, 6-bird flock with staggered flap-flap-glide poses and vertical bob, flickering keep shoji lanterns, rippling crimson-gold roof pennant, and subtle pine tip breeze.
- **Upgraded world transition:** Directional diagonal wave + native `1x1` `8x8` ordered Bayer dissolve (`420ms`).
- **Crisp GIF showcase pipeline:** Exact `12.5 FPS` (`100` frames × `80ms` = `8.000s`) per-world GIFs with clean noise-free 256-color palettes (`dither=none`), plus a `240`-frame live-engine `vigil-reel.gif` featuring the new Bayer wave dissolves between all 6 worlds.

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
