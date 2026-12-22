# SD card backup and verification

> **Status: not done for your SD card yet.**
> The project author and the assistant cannot reach your 3DS, your SD card or
> your PC. You must run one of the scripts below on your own computer before
> you install WinDS 95. Nothing in this repository has changed your SD card.

## Why a full backup first

Your SD card holds saves (`Nintendo 3DS/`), CFW files (`luma/`, `boot.firm`),
the Homebrew Launcher (`boot.3dsx`), homebrew apps (`3ds/`), photos (`DCIM/`)
and themes. A full, verified copy lets you undo any mistake.

Rules used by this project:

1. Back up the whole SD card to a **separate** place (another disk).
2. Verify that the copy is readable and matches the original, file by file.
3. Do not continue if the backup fails.
4. Make a second backup before any later change that could delete files.
5. Keep the backup separate from the SD card. A copy on the same card is not a
   backup.

## What the scripts do

`tools/backup_sd.ps1` (Windows PowerShell 5.1+) and `tools/backup_sd.sh`
(Linux/macOS bash) do the same steps:

1. Check the source folder looks like a 3DS SD card (has `Nintendo 3DS`,
   `3ds`, `DCIM` or `luma`).
2. Refuse a destination inside the SD card, and refuse an SD card inside the
   destination.
3. Check free space on the destination (with 5% extra headroom).
4. Copy every file into `DEST/WinDS-SD-backup-<date-time>/` with `cp -a` /
   `Copy-Item`, keeping the folder structure.
5. Write a SHA-256 manifest `DEST/WinDS-SD-backup-<date-time>.sha256` from the
   **source** files, and an `.info.txt` summary.
6. Verify the copy:
   - hash every file in the backup and compare the list with the manifest;
   - compare file count and total size;
   - read the manifest file back and check every backup file against it again.
7. Print `BACKUP VERIFIED` and exit 0 only if every check passes. On any
   error, print `BACKUP FAILED ... Do not continue`, exit 1, and write nothing
   to the SD card.

The SD card is never written to. Close games and FBI before you start, so no
file changes on the card during the copy.

## Windows

1. Turn the 3DS off, take out the SD card, and put it in a card reader on
   your PC. Note the drive letter (for example `E:`).
2. Open PowerShell in the repository folder.
3. Run:

   ```powershell
   powershell -ExecutionPolicy Bypass -File tools\backup_sd.ps1 -Source E:\ -Dest D:\3DS-Backups
   ```

4. Wait. Large cards take a few minutes. The script hashes every file twice.
5. Check the last lines:

   ```
   BACKUP VERIFIED: 1234 files, 5678.9 MB, every SHA-256 hash matched.
   Backup folder: D:\3DS-Backups\WinDS-SD-backup-2026-12-22_180000
   ```

6. Run `echo $LASTEXITCODE` in PowerShell. It must be `0`. If it is `1`, the
   backup failed: do not continue. Read the message, fix the cause, and run it
   again.

The PowerShell script was not executed in the Linux build environment used to
make this project. It uses standard PowerShell 5.1 commands (`Get-FileHash`,
`Get-ChildItem`, `Copy-Item`, `[System.IO.DriveInfo]`). Check the
`BACKUP VERIFIED` line and the exit code before you trust the backup.

## Linux and macOS

1. Turn the 3DS off, take out the SD card, and put it in a card reader.
2. Find the mount path (for example `/media/$USER/SDCARD` or `/Volumes/SDCARD`).
   Do not use the internal disk.
3. Run:

   ```sh
   tools/backup_sd.sh /media/$USER/SDCARD ~/3DS-Backups
   ```

4. Check the last lines:

   ```
   BACKUP VERIFIED: 1234 files, every SHA-256 hash matched.
   Backup folder: /home/you/3DS-Backups/WinDS-SD-backup-2026-12-22_180000
   ```

5. Check `echo $?`. It must be `0`. If it is not, the backup failed: do not
   continue.

The bash script was tested on a synthetic SD card tree: normal copy and
verification, duplicate files, file names with spaces, an empty file, a
destination inside the source, a folder that is not a 3DS card, a missing
source, and an unwritable destination. All passed or failed as expected.

## Check a backup again later

Linux: `cd <backup folder> && sha256sum -c ../WinDS-SD-backup-<date-time>.sha256`

macOS: `cd <backup folder> && shasum -a 256 -c ../WinDS-SD-backup-<date-time>.sha256`

Every line must print `OK`. The manifest paths start with `./`, so run the
command from the backup folder (or from the SD card root after a restore).

## Restore

See [RECOVERY.md](RECOVERY.md), section 4.

## What is not covered

- **NAND (system memory) backup.** WinDS cannot change NAND. A NAND backup
  made with GodMode9 is optional extra safety and is not part of this tool.
- **Bad sectors.** Hashing finds copy errors and unreadable files. It does not
  repair a failing SD card. If hashing fails or files cannot be read, stop and
  use another card.
- **A backup on the same SD card.** It is not a backup. Use another disk.
