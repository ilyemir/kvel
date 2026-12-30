# Credits

## Pixel-Art Scenes

All six `640×360` scenes were sourced from Wallhaven and preprocessed locally (static particle/bird cleanup and aspect scaling) for seamless looping animation:

- **Campfire** (`assets/scenes/campfire.png`): https://wallhaven.cc/w/qdjg57
- **Sakura** (`assets/scenes/sakura.png`): https://wallhaven.cc/w/exd3w8
- **Dusk** (`assets/scenes/dusk.png`): https://wallhaven.cc/w/pomo69
- **Midnight** (`assets/scenes/midnight.png`): https://wallhaven.cc/w/6lgq3l (artist mark preserved)
- **Payphone** (`assets/scenes/payphone.png`): https://wallhaven.cc/w/oxzo55
- **Shiro** (`assets/scenes/shiro.png`): https://wallhaven.cc/w/ymp23d

## Audio

All ambient audio stems are CC0 / Public Domain or procedurally filtered with `ffmpeg` (`44100 Hz` mono `s16le`, warm-EQ, seamlessly crossfaded loops):

- **Campfire** (`assets/audio/campfire.pcm` / `campfire.ogg`): *Fireplace Sound Loop* by PagDev (CC0) — https://opengameart.org/content/fireplace-sound-loop
- **Rain** (`assets/audio/rain.pcm` / `rain.ogg`): *Rain on Window Loop* by alxl (CC0) — https://opengameart.org/content/rain-on-window-loop
- **Wind / Ambient** (`assets/audio/wind.pcm` / `ambient_deep.ogg`): *wind1* by Luke.RUSTLTD (CC0) — https://opengameart.org/content/wind1
- **Brown Noise** (`assets/audio/brown.pcm`): Warm low-pass filtered brown noise generated with `ffmpeg` (`anoisesrc=color=brown`, `lowpass=f=580`, crossfaded seamless loop).
- **Bell Chime** (`assets/audio/bell.pcm` / `bell.ogg`): *Pleasing Bell* by Spring Spring (CC0) — https://opengameart.org/content/pleasing-bell-sound-effect
