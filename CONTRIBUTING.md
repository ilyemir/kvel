# Contributing to VIGIL

Thank you for your interest in improving VIGIL. Contributions of bug fixes, pixel-art worlds, translations, and UX polish are welcome.

## Prerequisites

- Linux x86-64 with [Blood](https://blood-lang.org) (`v0.0.28`), Clang 16+, `libx11-dev`, and `libpulse-dev`.

## Local Checks

Before opening a pull request or pushing changes, run:

```bash
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test
blood build -o vigil
./vigil --smoke-test
```

## Versioning & Releases

Every change must bump the SemVer version (`MAJOR.MINOR.PATCH`) in `package.blood` according to its size (`PATCH` for small fixes/docs/tweaks, `MINOR` for new features/UI upgrades, `MAJOR` for breaking changes/rewrites), update `CHANGELOG.md`, push a matching `vX.Y.Z` tag, and publish the release tarball. See [AGENTS.md](AGENTS.md) for the exact checklist.

## Guidelines

- Keep UI copy concise and clear in both English (`EN`) and Turkish (`TR`).
- Keep rendering and hit-testing unified in `hud.blood` (`build_hud_boxes`).
- Keep visual design clean and anti-slop (sharp pixel edges, frosted glass transparency, minimal chrome).
- Do not commit compiled binaries, temporary dumps, or personal `~/.config/vigil_blood.ini` files.
