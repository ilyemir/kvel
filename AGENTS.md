# VIGIL — Development & Release Rules

## Mandatory Versioning & Release Policy

**Every change pushed to this repository MUST bump the version according to Semantic Versioning (`MAJOR.MINOR.PATCH`) based on the scope of the change, and be pushed with a matching git tag and GitHub Release.**

| Bump | When to use | Examples |
| :--- | :--- | :--- |
| **`PATCH`** (`1.2.x`) | Small fixes, polish, docs, tweaks | Bug fixes, 1-2px alignment tweaks, README/copy edits, installer fixes, audio level tweaks |
| **`MINOR`** (`1.x.0`) | New features or meaningful UX upgrades | New HUD panels/drawers/tabs, new worlds, new timer modes, custom subject management, major layout redesign |
| **`MAJOR`** (`x.0.0`) | Rewrites or breaking changes | Language/architecture rewrite, breaking `~/.config/vigil_blood.ini` format change, platform overhaul |

### Release Checklist (Every Change)

1. Decide the bump (`PATCH` / `MINOR` / `MAJOR`).
2. Update `version` in `package.blood` (and release tarball name in `README.md`).
3. Prepend a short entry to `CHANGELOG.md` under `## [X.Y.Z] - YYYY-MM-DD`.
4. Verify locally with Blood:
   ```bash
   export PATH="$HOME/.blood/bin:$PATH"
   blood check && blood test && blood build -o vigil && ./vigil --smoke-test
   ```
5. If UI/HUD changed, regenerate and visually inspect previews with `./vigil --hud-preview`.
6. Reinstall locally when testing on Linux desktop: `./install.sh --desktop`.
7. Commit, push `main`, tag `vX.Y.Z`, and publish the release tarball:
   ```bash
   git commit -m "chore(release): vX.Y.Z — <short summary>"
   git tag -a vX.Y.Z -m "VIGIL vX.Y.Z"
   git push origin main --tags
   # Package vigil-vX.Y.Z-linux-x86_64.tar.gz and run:
   gh release create vX.Y.Z /tmp/vigil-vX.Y.Z-linux-x86_64.tar.gz --title "VIGIL vX.Y.Z" --notes "<summary>"
   ```

## Engineering Notes

- Language: **Blood `v0.0.28`** + tiny C11 host (`c/platform_linux.c` for X11 + PulseAudio).
- Keep the binary tiny and fast; zero Electron/Chromium/heavy GPU dependencies.
- Keep `hud.blood` hitboxes and rendering derived from the same `build_hud_boxes` source of truth.
- Keep English and Turkish (`EN` / `TR`) labels aligned and concise.
- Never commit build outputs (`vigil`), `/tmp` dumps, or personal `~/.config/vigil_blood.ini` files.
