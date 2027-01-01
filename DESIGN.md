# KVEL Design Direction (`v2.0.0`)

## Identity & Mood
KVEL is a minimalist, zero-bloat native desktop study timer framed as a quiet `640x360` integer-scaled pixel-art canvas written in **Blood (`v0.0.28`)** with thin C11 platform hosts (X11/PulseAudio on Linux, Win32/`winmm` on Windows). Seven calm `16.0s` worlds loop seamlessly (`32.0s` live macro cadence) with zero flavor-text subtitles in the HUD.

## Visual Rules
- **Flat dark chrome:** Surfaces `#121014` and `#1B181F`, ink `#F2E9DC`, muted `#9A8F85`, crisp `1px` borders `#2E2933`. No purple-indigo gradients, no neon glow borders, no blur-heavy cards, no bounce/elastic hover effects.
- **Bare world labels:** Top bar and switch toasts show only the bare world name.
- **Crisp integer pixels:** Built-in `5x7` bitmap font aligned directly to the `640x360` pixel grid.
- **Battery-first:** `ECO` mode (`E`) drops idle rendering to `1.0 FPS` (`4.0 FPS` interacting) and pauses completely when hidden.

## Worlds & Tokens
| # | World | Slug | Accent | Alt / Break | HUD Base | Light Sky |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | Campfire | `campfire` | `#E85D3F` | `#F5B84C` | `#0E0C0C` | No |
| 2 | Sakura | `sakura` | `#E88D88` | `#6F8BA0` | `#161B22` | Yes |
| 3 | Dusk | `dusk` | `#F0A565` | `#E87DA0` | `#101424` | No |
| 4 | Midnight | `midnight` | `#F0C886` | `#E06C62` | `#0B1018` | No |
| 5 | Payphone | `payphone` | `#F0D89C` | `#58B8B0` | `#0A1013` | No |
| 6 | Shiro | `shiro` | `#C9A66B` | `#7DB4B8` | `#0E1418` | No |
| 7 | Alcove | `alcove` | `#E08A44` | `#8F99A8` | `#121014` | No |

## Audio Architecture
- Four `44.1 kHz` stems (`campfire`, `rain`, `wind`, `brown`) + decoupled `bell.pcm`.
- `420ms` equal-power (`sin`/`cos`) stem crossfading synced to the `8x8` Bayer wave dissolve.
- `43%` macro-offset stereo decorrelation and `60%` adaptive audio ducking during breaks.
- On-demand audio device sleep when silent.
