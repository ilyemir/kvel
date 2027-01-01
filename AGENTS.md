# KVEL — Development & Release Rules

## Mandatory Versioning & Release Policy

Every change pushed to this repository MUST bump the version according to Semantic Versioning (`MAJOR.MINOR.PATCH`) in `package.blood`, update `CHANGELOG.md`, and be tagged with a matching GitHub Release.

| Bump | When to use | Examples |
| :--- | :--- | :--- |
| **`PATCH`** (`2.0.x`) | Small fixes, polish, docs, tweaks | Bug fixes, alignment tweaks, README/copy edits, installer fixes |
| **`MINOR`** (`2.x.0`) | New features or meaningful UX upgrades | New HUD panels, new worlds, new timer modes, CLI flags |
| **`MAJOR`** (`x.0.0`) | Rewrites or breaking changes | Rebrand, language rewrite, breaking config format change |

### Release Checklist

1. Decide the bump (`PATCH` / `MINOR` / `MAJOR`).
2. Update `version` in `package.blood` (and package filenames in `README.md`).
3. Prepend an entry to `CHANGELOG.md` under `## [X.Y.Z] - YYYY-MM-DD`.
4. Verify locally with Blood:
   ```bash
   export PATH="$HOME/.blood/bin:$PATH"
   blood check && blood test && blood build -o kvel && ./kvel --smoke-test
   ```
5. Build and inspect the `.deb` package:
   ```bash
   ./packaging/build-deb.sh
   dpkg-deb --info dist/kvel_X.Y.Z_amd64.deb
   dpkg-deb --contents dist/kvel_X.Y.Z_amd64.deb
   ```
6. Commit, push `main`, and tag `vX.Y.Z` so `.github/workflows/release.yml` publishes Linux (`.deb` + `.tar.gz`) and Windows (`.zip` + setup `.exe`) assets.

## Engineering Notes

- Language: **Blood `v0.0.28`** + small C11 host (`c/platform_linux.c`, `c/platform_win.c`).
- Keep `hud.blood` hitboxes and rendering unified in `build_hud_boxes`.
- Keep English and Turkish (`EN` / `TR`) labels aligned and concise.
- Never commit build outputs (`kvel`, `kvel.exe`, `dist/`, `*.deb`), `/tmp` dumps, or personal `~/.config/kvel/journal.ini` files.
- Keep world switcher and HUD free of scene flavor subtitles and cat names.
