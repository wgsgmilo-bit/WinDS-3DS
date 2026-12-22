# Install WinDS 95

## 1. Before you install: make a verified backup

Do this first. A wrong step or a bad SD card can cost you saves and homebrew.
The backup has **not** been made for you: this project cannot reach your SD
card or your PC. Run the backup script yourself on your own computer.

- Read [BACKUP.md](BACKUP.md).
- Windows: `powershell -ExecutionPolicy Bypass -File tools\backup_sd.ps1 -Source E:\ -Dest D:\3DS-Backups`
- Linux/macOS: `tools/backup_sd.sh /media/$USER/SDCARD ~/3DS-Backups`
- Continue only when the script prints `BACKUP VERIFIED` and exits with code 0.
- Keep the backup folder separate from the SD card (another disk).
- Make a second backup before any later change that could delete files.

## 2. What you need

- A Nintendo 3DS family system with custom firmware that allows unsigned
  homebrew, for example Luma3DS.
- For method A and B: FBI.
- For method C: the Homebrew Launcher (`boot.3dsx`).
- For method A: the 3DS connected to the internet (2.4 GHz Wi-Fi).
- For method B and C: a card reader or a way to copy files to the SD card.

## 3. Method A: FBI QR code (CIA, adds a HOME Menu icon)

Files: `docs/qr-cia.png` (QR code) and `WinDS.cia` (about 0.3 MB).

1. Close running games and apps.
2. Open FBI on the 3DS.
3. Choose **Remote Install**, then **Scan QR Code**.
4. Show `docs/qr-cia.png` on your PC or phone screen (or print it). Point the
   3DS camera at the QR code, inside the camera frame.
5. FBI reads this URL and downloads the file:

   `https://github.com/wgsgmilo-bit/WinDS-3DS/releases/latest/download/WinDS.cia`

6. When FBI asks, confirm the install. Wait for "Install finished".
7. Press HOME. The **WinDS 95** icon appears on the HOME Menu.

The build is unsigned. It runs only on a system with CFW that permits unsigned
titles. Compare the file with `SHA256SUMS.txt` from the release page if you
want to check the download:
<https://github.com/wgsgmilo-bit/WinDS-3DS/releases/latest>

The QR code points at the "latest" release. If the release is missing, FBI
shows a download error and nothing is installed. The project author cannot
install anything on your 3DS.

## 4. Method B: FBI with the CIA file on the SD card (offline)

1. Download `WinDS.cia` from the release page.
2. Copy it to the SD card, for example to `sdmc:/cias/WinDS.cia`.
3. Put the SD card back in the 3DS. Open FBI.
4. Choose **SD**, open the folder, select `WinDS.cia`, choose **Install CIA**,
   and confirm.
5. Press HOME. The **WinDS 95** icon appears on the HOME Menu.

## 5. Method C: 3DSX with the Homebrew Launcher (no install)

1. Copy `WinDS.3dsx` to the SD card at `sdmc:/3ds/WinDS/WinDS.3dsx`.
2. Open the Homebrew Launcher and start **WinDS 95**.

This method does not add a HOME Menu title and does not change the title
database. It needs the Homebrew Launcher (`boot.3dsx`) as usual.

The 3DSX QR code (`docs/qr-3dsx.png`) holds:

`https://github.com/wgsgmilo-bit/WinDS-3DS/releases/latest/download/WinDS.3dsx`

FBI Remote Install can also download 3DSX files. Put the file in
`sdmc:/3ds/WinDS/` yourself if FBI saves it somewhere else.

## 6. First run

- The top screen shows the 400x240 desktop. The bottom screen shows a 0.8x
  touch copy of the desktop and four buttons: Start, Desktop, Close, Next.
- Tap icons, menu items and buttons with the stylus, or move the pointer with
  the Circle Pad / D-pad and press A to click.
- On the first settings change, WinDS creates `sdmc:/3ds/WinDS/settings.cfg`
  and saves your wallpaper, theme, clock and icon visibility there.
- File Manager opens at `sdmc:/` (the SD card root). Double-tap a text file to
  read it in Notepad. Both apps are read-only.
- Press START for the Shut Down dialog. **Shut Down** closes WinDS and returns
  to the HOME Menu. Your settings are already saved when you change them.

Controls:

| Input | Action |
|---|---|
| Stylus (bottom screen) | Move pointer, click, drag |
| Circle Pad / D-pad | Move pointer |
| A | Click |
| B | Close active window / back |
| X | Start menu |
| Y or R | Next window |
| L | Previous window |
| SELECT | Show desktop (minimize all) |
| START | Shut Down dialog |
| Bottom strip: Start / Desktop / Close / Next | Start menu / show desktop / close window / next window |

## 7. Troubleshooting

| Problem | What to do |
|---|---|
| FBI: "Scan QR Code" does not find the code | Make the QR image larger on the screen, reduce glare, or use method B. |
| FBI: remote install fails | Check the 3DS internet connection. On a PC, open the URL above and check that the download starts. |
| FBI: install fails or the title does not start | The build is unsigned. Make sure CFW (for example Luma3DS) is active. |
| "Title already exists" or an old version is present | Remove the old WinDS 95 title first (see [REMOVAL.md](REMOVAL.md)), then install again. |
| SD card is full | Free space safely first (see [STORAGE.md](STORAGE.md)). |
| The app freezes | Press HOME. If nothing happens, hold POWER until the 3DS turns off, then turn it on again. See [RECOVERY.md](RECOVERY.md). |
| The HOME Menu icon does not appear | Press HOME once more or restart the 3DS. Check the title list in FBI (Titles). |

Do not update or reinstall firmware to fix a WinDS problem. WinDS cannot change
firmware.
