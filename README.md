# WinDS 95

WinDS 95 is a retro, Windows 95/98-style desktop environment for the Nintendo 3DS.
It is one small homebrew application, written in C with devkitARM and libctru.

![WinDS 95 desktop](docs/screenshots/01-desktop-teal.png)

## Status for v1.0.0

- **Built for the 3DS.** The `.3dsx`, `.smdh` and `.cia` files build with
  devkitARM (ARM11, ARMv6K, hard-float) and libctru. The CIA passes makerom.
- **Logic checked on a PC.** `make preview` renders the same C code with gcc and
  runs 30 checks: Start menu, File Manager, Notepad, Settings save and reload,
  drag, maximize, restore, Shut Down, hide icon, restart. All 30 pass.
- **Not checked on a real 3DS yet.** Touch input, button feel, the screen look
  and the banner sound were not tried on hardware. Please test it after you
  make your SD card backup.
- **No 3DS, SD card, firmware or save file was touched** while making this
  project. See [docs/CHANGES.md](docs/CHANGES.md).

## Features

- **Desktop** with 4 wallpapers: Teal Classic, Bliss, Sunset, Midnight.
- **3 themes**: Classic Navy, Slate Blue, Plum.
- **Desktop icons**: My 3DS, Settings, SD Card Info, Read Me. Each icon can be
  hidden in Settings. Hiding does not delete anything.
- **Taskbar** with a Start button, window buttons and a clock (12 h or 24 h).
- **Start menu**: File Manager, Settings, SD Card Info, Read Me, Shut Down...
- **Window management**: up to 5 windows, drag, maximize, minimize, close,
  focus, z-order. Tap a taskbar button to focus or minimize its window.
- **File Manager**: read-only SD card browser with folders, file sizes,
  scrollbar, `..` row and a free-space status bar.
- **Notepad**: read-only viewer for text files up to 64 KB (`.txt`, `.md`,
  `.cfg`, `.ini`, `.log`, `.json`, `.yml`, `.yaml`, `.csv`, `.c`, `.h`, `.rsf`,
  `.sh`, `.py`, `.conf`, `.xml`, `.bat`, `.ps1`). Double-tap a text file in
  File Manager to open it.
- **Settings**: Desktop (icon visibility), Look (wallpaper, theme, 24-hour
  clock), Storage (SD card free/used space), About.
- **Shut Down dialog**: Cancel or Shut Down (returns to the HOME Menu).
- **Sound**: a short 4-note chime plays on the 3DS HOME Menu banner
  (browser only, the app itself is silent).
- **Touchscreen and buttons**: touch the bottom screen like a mouse, or use
  the Circle Pad, D-pad and buttons.

## Screenshots

All screenshots come from the host preview (`make preview`). The top screen is
400x240 and the bottom screen is 320x240. Each image shows the top screen on
the left and the bottom screen on the right.

| | |
|---|---|
| ![Start menu](docs/screenshots/02-start-menu.png) Start menu | ![File Manager](docs/screenshots/03-file-manager.png) File Manager |
| ![Notepad](docs/screenshots/05-notepad.png) Read-only Notepad | ![Settings](docs/screenshots/08-settings-look-bliss.png) Settings: wallpaper and theme |
| ![Hide icons](docs/screenshots/12-settings-icon-hidden.png) Hide desktop icons | ![Shut Down](docs/screenshots/16-shutdown-dialog.png) Shut Down dialog |
| ![Sunset wallpaper](docs/screenshots/17-desktop-sunset.png) Sunset wallpaper | ![Midnight wallpaper](docs/screenshots/18-desktop-midnight.png) Midnight wallpaper |

## Controls

| Input | Action |
|---|---|
| Stylus on the bottom screen mirror | Move the pointer and click. Drag to move a window, drag a scrollbar thumb, or press a button. |
| Bottom buttons: Start, Desktop, Close, Next | Start menu, show desktop (minimize all), close active window, next window. |
| Circle Pad or D-pad | Move the pointer. |
| A | Click at the pointer. |
| B | Close the active window, or go back (Start menu, dialog). |
| X | Open the Start menu. |
| Y or R | Next window. |
| L | Previous window. |
| SELECT | Show desktop (minimize every window). |
| START | Open the Shut Down dialog. |

## Install

Read [docs/INSTALL.md](docs/INSTALL.md) first. The short version:

1. **Make a verified SD card backup.** See [docs/BACKUP.md](docs/BACKUP.md).
   The backup has **not** been made for you: this project cannot reach your SD
   card. Run `tools/backup_sd.ps1` (Windows) or `tools/backup_sd.sh`
   (Linux/macOS) on your own PC. Continue only if it prints `BACKUP VERIFIED`.
2. **FBI QR code (CIA, adds a HOME Menu icon).** Open FBI, choose
   Remote Install, then Scan QR Code, and scan the QR code below. It holds
   `https://github.com/wgsgmilo-bit/WinDS-3DS/releases/latest/download/WinDS.cia`.

   ![FBI QR code for WinDS.cia](docs/qr-cia.png)

3. **Offline CIA:** copy `WinDS.cia` to the SD card (for example
   `sdmc:/cias/WinDS.cia`), then in FBI choose SD and install it.
4. **3DSX (no install):** copy `WinDS.3dsx` to `sdmc:/3ds/WinDS/` and start it
   from the Homebrew Launcher. The 3DSX QR code ([docs/qr-3dsx.png](docs/qr-3dsx.png))
   holds `https://github.com/wgsgmilo-bit/WinDS-3DS/releases/latest/download/WinDS.3dsx`.

The CIA build is unsigned. It needs CFW that allows unsigned titles, such as
Luma3DS. Nothing installs automatically, and WinDS never changes firmware.

## Safety: what WinDS reads and writes

| | |
|---|---|
| Reads | SD card folder lists and file sizes (File Manager, Storage page), and the contents of text files you open in Notepad. |
| Writes | Only `sdmc:/3ds/WinDS/settings.cfg` when you change a setting. The folder is created on first save. |
| Never does | Delete, rename or write SD files; touch saves, other titles, `Nintendo 3DS`, `luma`, `boot.firm` or `boot.3dsx`; use the network; change firmware or system memory. |

Removal and recovery:

- [docs/REMOVAL.md](docs/REMOVAL.md): remove the CIA title with FBI, delete the
  optional settings file, remove the 3DSX file.
- [docs/RECOVERY.md](docs/RECOVERY.md): what to do if the app freezes, if the
  SD card is damaged, or if the 3DS does not start normally.
- [docs/CHANGES.md](docs/CHANGES.md): full list of changes.

## SD card backup tools

| File | Use |
|---|---|
| `tools/backup_sd.ps1` | Windows PowerShell backup + verification. Copies the whole SD card to a separate folder, hashes every file with SHA-256 on both sides, reads the manifest back, and exits 1 on any failure. |
| `tools/backup_sd.sh` | Same for Linux and macOS (bash, `sha256sum` or `shasum`). |
| `tools/sd_storage_report.py` | Read-only report: largest folders and files, duplicate files by SHA-256, file types, safe ways to free space. |

The bash script was tested on a synthetic SD card tree (copy, manifest,
duplicate detection, failure paths). The PowerShell script was not run here
(no PowerShell in the build environment); it uses the same steps and standard
PowerShell 5.1 commands. Both scripts **refuse** a destination inside the SD
card and stop on the first failed check. See [docs/BACKUP.md](docs/BACKUP.md).

Storage guidance is in [docs/STORAGE.md](docs/STORAGE.md). The short list:
hide shortcuts in HOME Menu folders instead of deleting titles, move old files
to your PC backup, and never delete `Nintendo 3DS` save data, `luma`,
`boot.firm` or `boot.3dsx`.

## Research: KolibriOS and MenuetOS

Both were studied before any code was written. Both are x86/x86-64 assembly
operating systems; the 3DS uses an ARM11 (ARMv6K) CPU, so neither system can
run on or be ported to the 3DS. WinDS 95 borrows their desktop ideas only:
taskbar with a main menu button and a clock, a small window manager, built-in
small apps, and a very small footprint. Details and sources are in
[docs/RESEARCH.md](docs/RESEARCH.md).

Open-source tools used: devkitARM (GCC), libctru, 3dstools (`3dsxtool`,
`smdhtool`), makerom (Project_CTR), bannertool, Pillow and `qrcode`. No
KolibriOS or MenuetOS code is used.

## Build from source

Needs devkitPro with devkitARM and libctru (the CI uses the
`devkitpro/devkitarm` Docker image), plus `makerom` v0.18.4 and `bannertool`
for the CIA. The GitHub Actions workflow does all of this on every push.

```sh
make                 # WinDS.3dsx, WinDS.smdh and WinDS.cia (OUT=. by default)
make 3dsx            # Homebrew Launcher build only
make cia             # installable build only
make cia-tools       # download makerom and bannertool into build/tools
make preview         # host preview + 30 logic checks (needs gcc)
make assets          # regenerate icon, banner, chime and QR codes
make clean
```

## Repository layout

```
source/            C source: main.c (libctru front end), ui.c (settings,
                   wallpapers, icons, Start menu), desktop.c (taskbar, window
                   manager, input routing, rendering), apps.c (File Manager,
                   Notepad, Settings, About, Shut Down), draw.c/.h (clipped
                   framebuffer drawing, 8x8 font from font8.h)
tools/             preview.c (host harness), gen_gfx.py, compose_shots.py,
                   backup_sd.ps1, backup_sd.sh, sd_storage_report.py
gfx/               icon48.png, banner256.png, banner.wav
docs/              INSTALL, REMOVAL, RECOVERY, BACKUP, STORAGE, RESEARCH, CHANGES,
                   screenshots/, qr-cia.png, qr-3dsx.png
 cia.rsf            CIA metadata (title "WinDS 95", product code CTR-P-WNDS)
Makefile           build, preview and asset targets
.github/workflows/build.yml   CI: build, QR codes, SHA256SUMS, release v1.0.0
```

## Credits and license

Made by wsgmilo-bit. Not affiliated with Microsoft or Nintendo. "Windows" is
named only to describe the visual style.

MIT License, Copyright (c) 2026 wsgmilo-bit. See [LICENSE](LICENSE).
