# Recovery

## 1. What WinDS 95 can and cannot change

WinDS 95 is a normal user application. It runs in the 3DS application sandbox
and cannot write to system memory (NAND) or firmware.

- It reads folders and file sizes on the SD card, and the text files you open.
- It writes only `sdmc:/3ds/WinDS/settings.cfg`.
- If you install the CIA with FBI, FBI adds the title "WinDS 95" (about
  0.3 MB) to the SD card title database.
- It has no delete, rename, move or write function for SD files. It does not
  use the network. It does not touch saves, themes, other titles, `Nintendo 3DS`,
  `luma`, `boot.firm` or `boot.3dsx`.

## 2. If WinDS freezes or does not respond

1. Press **HOME** to return to the HOME Menu.
2. If the 3DS does not respond, hold **POWER** until the console turns off.
3. Turn the 3DS on again. Your HOME Menu and games are not changed.

Nothing in WinDS writes on exit, so a freeze cannot leave a half-written
title or save. At worst `settings.cfg` keeps the last saved values.

## 3. If the HOME Menu is full or crowded

Hide shortcuts in a folder instead of deleting titles: hold the stylus on an
icon, drag it onto a folder, and lift. See [STORAGE.md](STORAGE.md). To remove
WinDS itself, use [REMOVAL.md](REMOVAL.md).

## 4. Restore the SD card from your verified backup

Do this if files on the SD card are lost or damaged, or if you want to return
to the exact state before a change.

1. Do not format or write to the SD card until you have checked it.
2. Put the SD card in your PC (card reader).
3. Copy anything that is still readable from the SD card to a new folder
   first, if you want to keep it.
4. Format the SD card as FAT32 with a card tool (for example SD Card Formatter).
5. Copy the contents of your backup folder (`WinDS-SD-backup-<date-time>/`)
   to the SD card root. The root must contain `boot.firm`, `boot.3dsx`,
   `Nintendo 3DS/`, `luma/`, `3ds/` and your other folders, as in the backup.
6. Verify the restored card against the manifest before you use it:

   Linux:

   ```sh
   cd /media/$USER/SDCARD
   sha256sum -c /path/to/WinDS-SD-backup-<date-time>.sha256
   ```

   macOS:

   ```sh
   cd /Volumes/SDCARD
   shasum -a 256 -c /path/to/WinDS-SD-backup-<date-time>.sha256
   ```

   Every line must say `OK`. The manifest was written by the backup script
   with paths relative to the SD card root.
7. Put the SD card back in the 3DS and turn it on.

On Windows, run `tools\backup_sd.ps1` again on the restored card to a new
destination folder and compare the new manifest with the old one, or check
the files with `certutil -hashfile <file> SHA256`.

## 5. If the 3DS does not start normally

- **Black screen with CFW (Luma3DS):** the most common cause is a missing or
  bad `boot.firm` on the SD card root, or a bad `boot.3dsx` for the Homebrew
  Launcher. Turn the 3DS off, check the SD card on your PC, and restore
  `boot.firm` / `boot.3dsx` / the rest of the card from your verified backup.
- **Card not readable on the PC:** try another card reader. If nothing helps,
  use the backup on a spare FAT32 card and continue from there.
- **Stock recovery mode:** Nintendo documents a recovery mode (hold L + R + A
  + D-pad Up while pressing POWER) for stock systems. It is for official
  system updates and is not needed for WinDS 95 problems. Do not use it as a
  first step on a CFW system.
- **Do not** update, downgrade or reinstall firmware to fix a WinDS problem.
  WinDS cannot modify firmware.

## 6. Extra safety: NAND backup (optional, advanced)

A NAND backup made with GodMode9 lets you restore the whole system if an
unrelated change goes wrong. Keep one offline and separate from the SD card.
This project does not instruct you to modify firmware and does not need a
NAND backup to install or remove WinDS 95.

## 7. Where to look next

- [BACKUP.md](BACKUP.md): how the backup and verification work.
- [REMOVAL.md](REMOVAL.md): remove WinDS 95.
- [CHANGES.md](CHANGES.md): every change this project makes on your 3DS.
- <https://hacks.guide/>: general 3DS CFW guides.
- <https://www.3dbrew.org/>: technical 3DS documentation.
