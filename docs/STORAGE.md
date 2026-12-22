# Storage management

The goal: keep as much free space as possible **without deleting anything**
unless you decide to.

## How much space WinDS 95 uses

| Item | Size | Notes |
|---|---|---|
| Home Menu title (CIA installed by FBI) | about 0.3 MB | `WinDS.cia` is 291,776 bytes in the local devkitARM r68 build |
| 3DSX build (Homebrew Launcher) | about 0.24 MB | one file, `sdmc:/3ds/WinDS.3dsx` |
| Settings file | under 1 KB | `sdmc:/3ds/WinDS/settings.cfg` |

WinDS is very small compared with themes, videos, photos or games. Installing
it will not fill your SD card. If the card is already full, the cause is
something else. Find it first.

## Step 1: measure, do not guess

Use the read-only report tool on your PC (card reader):

```sh
python3 tools/sd_storage_report.py /media/$USER/SDCARD
# Windows:
python tools/sd_storage_report.py E:\
```

It only reads. It prints:

- total size and file count;
- the folders that use the most space (top level);
- the largest files;
- size by file type;
- duplicate files (same size and same SHA-256 hash) and how much space one
  copy of each would save;
- safe suggestions.

It works on a copy of the SD card too. It has options `--top N`, `--dup-min
BYTES` and `--out FILE`.

## Step 2: prefer hiding and organizing

### HOME Menu folders (built-in, non-destructive)

The 3DS HOME Menu can group icons in folders. Icons in a folder stay
installed and can be opened as usual. Nothing is deleted.

1. On the HOME Menu, tap an empty icon space, then tap **Create Folder**.
2. Tap and hold the stylus on the icon you want to hide.
3. Drag the icon over the folder, then lift the stylus to drop it.
4. To rename or delete a folder: select it, then touch **Settings**.

Facts from Nintendo Support:

- Each folder holds up to 60 icons.
- You can create up to 60 folders, one for each free icon space (the system
  manual gives 60 folders, 60 icons each).
- The Game Card, Nintendo eShop and System Settings icons cannot be moved
  into folders, and a folder cannot hold another folder.
- Folders with icons inside cannot be deleted until you move the icons out.

Sources:

- <https://en-americas-support.nintendo.com/app/answers/detail/a_id/183> (Create a New Folder)
- <https://en-americas-support.nintendo.com/app/answers/detail/a_id/182> (Move an Icon into a Folder)
- <https://en-americas-support.nintendo.com/app/answers/detail/a_id/525> (How Many Icons Can Each Folder Hold?)
- <https://en-americas-support.nintendo.com/app/answers/detail/a_id/14454> (Save and Load HOME Menu Layouts)

You can also save the current icon layout, theme and folders with **HOME Menu
Layouts**, so a tidy layout can be restored later.

### Move old files to your PC backup

Photos (`DCIM/`), videos, unused ROMs and old homebrew files are often the
largest items. After a verified backup (see [BACKUP.md](BACKUP.md)), you may
delete them from the SD card if you do not need them on the 3DS. Keep the
backup until you are sure.

### Duplicates

The report tool lists duplicate files. Copying photos twice, or keeping two
copies of the same homebrew, is common. Remove duplicates only after the
backup is verified, and only the copy you do not need.

## Step 3: if removing a title is necessary

Ask first, back up first, and keep a list:

1. Make a second verified backup right before the removal.
2. Remove only the title you chose (System Settings > Data Management, or FBI
   > Titles > Delete Title). Never remove system titles.
3. Write down what you removed and why (keep your own list; add it to your
   copy of [CHANGES.md](CHANGES.md)).
4. Never delete `Nintendo 3DS/` (saves), `luma/`, `boot.firm` or `boot.3dsx`
   to free space.

## Step 4: what WinDS 95 changes on the SD card

| Action | File or title | How to undo |
|---|---|---|
| Install CIA with FBI | HOME Menu title "WinDS 95" (about 0.3 MB) | FBI > Titles > Delete Title |
| Copy 3DSX (optional) | `sdmc:/3ds/WinDS.3dsx` | Delete the file |
| Change a setting | `sdmc:/3ds/WinDS/settings.cfg` | Delete the file |

WinDS never deletes files. Hiding a desktop icon in Settings changes only
`settings.cfg`; the app behind it stays installed.

## A clear list of changes

Keep [CHANGES.md](CHANGES.md) with your backup. It lists what this project
adds and what installation changes. So far, nothing has been changed on your
3DS or SD card by this project.
