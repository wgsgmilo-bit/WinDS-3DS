# Remove WinDS 95

WinDS 95 can be removed completely with FBI and the SD card. No other title,
save file or firmware file is touched.

Before you remove anything, read [BACKUP.md](BACKUP.md) and make sure you have
a verified backup. If you plan to delete other files to free space, make a
second backup first.

## 1. Remove the HOME Menu title (CIA method)

1. Open FBI.
2. Choose **Titles**.
3. Find **WinDS 95** in the list (product code `CTR-P-WNDS`, about 0.3 MB).
4. Select it and choose **Delete Title**, then confirm.
5. Press HOME. The icon is gone. All other titles, saves, themes and folders
   stay as they were.

If you cannot find the title in FBI, check the list again after a HOME Menu
restart. Do not use System Settings > Data Management for other titles; it
also shows them, but the FBI Titles list is clearer.

## 2. Remove the 3DSX file (Homebrew Launcher method)

Delete `sdmc:/3ds/WinDS.3dsx` from the SD card on your PC (or any folder where
you copied it). Nothing else is needed.

## 3. Remove the settings file (optional)

WinDS writes only one file:

- `sdmc:/3ds/WinDS/settings.cfg` (less than 1 KB)

You can keep it (it is harmless) or delete it on the SD card from your PC.
The folder `sdmc:/3ds/WinDS/` can be deleted too if it is empty.

## 4. List of everything removed

| Item | Location | Size |
|---|---|---|
| Home Menu title "WinDS 95" | System title list on SD card, installed by FBI | about 0.3 MB |
| 3DSX build (only if you used method C) | `sdmc:/3ds/WinDS.3dsx` | about 0.24 MB |
| Settings (optional) | `sdmc:/3ds/WinDS/settings.cfg` | under 1 KB |

Nothing else is added or changed by WinDS 95. See [CHANGES.md](CHANGES.md).

## 5. If something looks wrong after removal

See [RECOVERY.md](RECOVERY.md). Your verified SD card backup can bring the card
back to its state before the install.
