# VIGIL Design Direction (`v1.4.0`)

## Identity & Mood
VIGIL is a minimalist, zero-bloat native Linux study timer framed as a quiet `640x360` pixel-art sanctuary written in **Blood (`v0.0.28`)** with a small C11 X11/PulseAudio host (`~570 KB` stripped binary). Every session sits inside one of six calm, seamlessly looping `16.0s` worlds rendered on strict integer pixels with `32.0s` live rest intervals so focal events breathe calmly instead of competing for peripheral attention.

## Anti-Slop Design Decisions
- **Full-bleed canvas instead of dashboard boxes:** The pixel-art scene fills the viewport edge-to-edge. Controls live in a slim frosted top strip and razor-thin bottom bar that collapses into a tiny clock sliver during focus.
- **Flat `ECO` fallback:** Battery-saver mode (`E`) replaces blur passes with sharp flat obsidian panels (`border: 1px` hairline) and integer-fast atmosphere tinting, dropping idle rendering to `1.0 FPS` (`0.0%` CPU when hidden).
- **One deliberate accent per world:** Each world derives its accent directly from its focal light source (campfire ember, sakura coral, dusk amber, midnight gold, payphone cream, shiro brass). Neutral darks hold the chrome.
- **Zero decorative clutter:** Zero emojis in UI copy, zero fake metrics, zero punitive gamification, zero glow borders.
- **Crisp built-in `5x7` bitmap pixel font:** Exact integer alignment with `640x360` pixel art and full English/Turkish (`EN` / `TR`) labels.

## Worlds & Tokens
| World | Slug | Accent | Deep Flow / Overflow | HUD Base | Light Sky |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Campfire | `campfire` | `#E85D3F` | `#F5B84C` | `#0E0C0C` | No |
| Sakura | `sakura` | `#E88D88` | `#6F8BA0` | `#161B22` | Yes |
| Dusk | `dusk` | `#F0A565` | `#E87DA0` | `#101424` | No |
| Midnight | `midnight` | `#F0C886` | `#E06C62` | `#0B1018` | No |
| Payphone | `payphone` | `#F0D89C` | `#58B8B0` | `#0A1013` | No |
| Shiro | `shiro` | `#C9A66B` | `#7DB4B8` | `#0E1418` | No |

## Audio Architecture
- Four `44.1 kHz` CC0 / filtered PCM stems (`campfire`, `rain`, `wind`, `brown`) + `bell.pcm`.
- `420ms` equal-power (`sin`/`cos`) stem crossfading synced directly to the `420ms` directional `8x8` Bayer wave dissolve.
- Large macro-offset (`43%` of buffer length) stereo decorrelation for warm headphone space with zero comb-filtering.
- Adaptive `60%` ambient ducking during breaks; phase-completion bell decoupled from ambient mute.
- On-demand PulseAudio playback: closes/sleeps completely when silent (`0.0%` idle audio CPU).
- Four low-passed (`~1.8 kHz`) tactile procedural micro-SFX (UI woody thock, start tack, pause/distraction thud, harmonic fifth task chime).
