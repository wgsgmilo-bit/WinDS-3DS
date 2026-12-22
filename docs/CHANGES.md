# List of changes to your 3DS and SD card

## Status: no changes yet to your console

Nothing in this repository has been installed, copied or changed on your
Nintendo 3DS or SD card. The project author and the assistant have no access
to your console or card. All checks ran on a cloud computer (host preview and
cross-compile) or in GitHub Actions. See [BACKUP.md](BACKUP.md).

## What this project created on GitHub

| Item | Detail |
|---|---|
| New repository | `wgsgmilo-bit/WinDS-3DS` (public, MIT). New repo, not a change to an existing one. |
| Source | `source/`, `tools/`, `Makefile`, `cia.rsf`, `.github/workflows/build.yml` |
| Graphics and sounds | `gfx/icon48.png`, `gfx/banner256.png`, `gfx/banner.wav` |
| Docs and screenshots | `README.md`, `docs/*.md`, `docs/screenshots/*.png` (host preview renders) |
| QR codes | `docs/qr-cia.png`, `docs/qr-3dsx.png` (hold the release URLs) |
| Release v1.0.0 | `WinDS.cia`, `WinDS.3dsx`, `WinDS.smdh`, `qr-cia.png`, `qr-3dsx.png`, `SHA256SUMS.txt` |

Existing repositories (`Win11DS`, `3ds-file-eraser`, `fortbrew`, `tiktok-3ds`
and others) were only read for reference and were not modified.

## What changes on your 3DS when you install WinDS 95

| Action | What changes | Where | How to undo |
|---|---|---|---|
| FBI QR / CIA install | The title list gets "WinDS 95" (`CTR-P-WNDS`, about 0.3 MB) and a HOME Menu icon | Title database on the SD card, done by FBI | FBI > Titles > Delete Title |
| Homebrew Launcher method | One file is copied | `sdmc:/3ds/WinDS.3dsx` (about 0.24 MB) | Delete the file |
| Change a setting in WinDS | One small text file is created or updated | `sdmc:/3ds/WinDS/settings.cfg` (under 1 KB) | Delete the file |
| Remove WinDS | Title or 3DSX file and the optional settings file are removed | See [REMOVAL.md](REMOVAL.md) | Reinstall |

No other file, save, theme, folder, title or firmware is changed.

## What WinDS 95 never does

- No delete, rename, move or write function for SD files.
- No write outside `sdmc:/3ds/WinDS/settings.cfg`.
- No network access.
- No change to firmware, system memory (NAND), saves, or other titles.
- No automatic install. You install it yourself with FBI or the Homebrew
  Launcher.

## What was done while building this project

1. Inspected the existing GitHub repositories (read-only) and reused patterns:
   the devkitARM Docker build, makerom/bannertool setup and release step from
   `3ds-file-eraser` and `fortbrew`; the 8x8 drawing code and font from
   `3ds-file-eraser`. `Win11DS` was not modified.
2. Researched KolibriOS and MenuetOS, confirmed they are x86/x86-64 only and
   have no ARM port (see [RESEARCH.md](RESEARCH.md)).
3. Wrote WinDS 95 (desktop, Start menu, taskbar, icons, window manager, File
   Manager, Notepad, Settings, About, Shut Down) in C for libctru.
4. Built a PC preview and ran 30 logic checks (all pass) and rendered 19
   screenshots from the same C code.
5. Cross-compiled for ARM11 (devkitARM r68, libctru 2.7.1) and packaged
   `WinDS.3dsx`, `WinDS.smdh` and `WinDS.cia` (makerom 0.18.4). The CI builds
   the same files and publishes release v1.0.0.
6. Generated the icon, banner, chime and QR codes.
7. Added the SD card backup scripts (`tools/backup_sd.ps1`,
   `tools/backup_sd.sh`) and the read-only storage report
   (`tools/sd_storage_report.py`). Tests used a synthetic folder tree in
   `/tmp`; no real SD card was touched. The PowerShell script was not run (no
   PowerShell available here).
8. Wrote the docs: install, removal, recovery, backup, storage, research,
   changes.

## What is still open (needs you)

- Run the SD card backup on your PC and keep it separate (`BACKUP.md`).
- Install WinDS 95 on your 3DS and test the hardware input and display. The
  app has not been run on a real 3DS yet.
