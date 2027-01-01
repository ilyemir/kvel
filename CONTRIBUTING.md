# Contributing to KVEL

Thank you for your interest in improving KVEL. Bug fixes, pixel-art worlds, translations, and UX polish are welcome.

## Prerequisites

- Linux x86-64 with [Blood](https://blood-lang.org) (`v0.0.28`), Clang 16+, `libx11-dev`, `libpulse-dev`, and `dpkg-dev`.

## Local Checks

```bash
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test
blood build -o kvel
./kvel --smoke-test
./packaging/build-deb.sh
```

## Guidelines

- Bump the SemVer version in `package.blood` and update `CHANGELOG.md` for every release (see [AGENTS.md](AGENTS.md)).
- Keep UI copy concise in both English (`EN`) and Turkish (`TR`), with bare world names and no scene flavor subtitles.
- Keep rendering and hit-testing unified in `hud.blood` (`build_hud_boxes`).
- Keep visual design flat, crisp, and integer-scaled with zero neon glow or unnecessary gradients.
- Do not commit compiled binaries, `.deb` files, temporary dumps, or personal `~/.config/kvel/journal.ini` files.
