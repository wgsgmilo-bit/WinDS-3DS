#!/usr/bin/env python3
"""WinDS 95 - read-only SD card storage report.

This tool only READS the given folder. It never deletes, moves or changes
any file. It prints a report that helps you free space safely:

  * total size and file count
  * the folders that use the most space
  * the largest files
  * duplicate files (same size and same SHA-256 hash), with the space that
    could be recovered by keeping one copy
  * safe suggestions (hide HOME Menu shortcuts in folders, move old files
    to your PC backup, never delete game saves)

Usage:
  python3 tools/sd_storage_report.py /media/$USER/SDCARD
  python3 tools/sd_storage_report.py E:\\ --top 15 --out storage-report.md
"""

import argparse
import hashlib
import os
import stat
import sys
from collections import defaultdict

HASH_CHUNK = 1024 * 1024


def human(n):
    n = float(n)
    for unit in ("B", "KB", "MB", "GB", "TB"):
        if abs(n) < 1024.0 or unit == "TB":
            return ("%d %s" % (n, unit)) if unit == "B" else ("%.1f %s" % (n, unit))
        n /= 1024.0
    return "%.1f TB" % n


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(HASH_CHUNK)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def scan(root):
    """Return (files, folders, errors).

    files   : list of (relpath, abspath, size)
    folders : dict rel-dir -> total size below it
    errors  : list of (relpath, message)
    """
    files = []
    errors = []
    folders = defaultdict(int)

    def walk(abs_dir, rel_dir):
        try:
            entries = sorted(os.scandir(abs_dir), key=lambda e: e.name.lower())
        except OSError as exc:
            errors.append((rel_dir or ".", str(exc)))
            return
        for entry in entries:
            rel = entry.name if not rel_dir else rel_dir + "/" + entry.name
            try:
                st = entry.stat(follow_symlinks=False)
            except OSError as exc:
                errors.append((rel, str(exc)))
                continue
            if stat.S_ISLNK(st.st_mode):
                continue
            if stat.S_ISDIR(st.st_mode):
                walk(entry.path, rel)
            elif stat.S_ISREG(st.st_mode):
                files.append((rel, entry.path, st.st_size))
                parts = rel.split("/")[:-1]
                for i in range(1, len(parts) + 1):
                    folders["/".join(parts[:i])] += st.st_size

    walk(root, "")
    return files, folders, errors


def find_duplicates(files):
    """Group files by size first, then hash only same-size candidates."""
    by_size = defaultdict(list)
    for rel, absp, size in files:
        if size > 0:
            by_size[size].append((rel, absp))
    groups = []
    for size, items in by_size.items():
        if len(items) < 2:
            continue
        by_hash = defaultdict(list)
        for rel, absp in items:
            try:
                digest = sha256_of(absp)
            except OSError:
                continue
            by_hash[digest].append(rel)
        for digest, paths in by_hash.items():
            if len(paths) > 1:
                groups.append((size, sorted(paths)))
    groups.sort(key=lambda g: -(g[0] * (len(g[1]) - 1)))
    return groups


def build_report(root, top, dup_min_size):
    files, folders, errors = scan(root)
    total = sum(size for _, _, size in files)

    # Top-level folders and their size.
    top_dirs = sorted(folders.items(), key=lambda kv: -kv[1])
    top_dirs = [(name, size) for name, size in top_dirs if "/" not in name][:top]

    largest = sorted(files, key=lambda f: -f[2])[:top]

    dup_groups = [g for g in find_duplicates(files) if g[0] >= dup_min_size]
    waste = sum(size * (len(paths) - 1) for size, paths in dup_groups)

    # Size by file extension (top 8).
    by_ext = defaultdict(int)
    for rel, _, size in files:
        ext = os.path.splitext(rel)[1].lower() or "(none)"
        by_ext[ext] += size
    ext_list = sorted(by_ext.items(), key=lambda kv: -kv[1])[:8]

    out = []
    w = out.append
    w("# SD card storage report")
    w("")
    w("Folder scanned: `%s`  " % root)
    w("Files: %d   Total size: %s" % (len(files), human(total)))
    w("")
    w("This report is read-only. Nothing was deleted, moved or changed.")
    w("")
    w("## Largest folders")
    w("")
    w("| Folder | Size |")
    w("|---|---|")
    for name, size in top_dirs:
        w("| `%s` | %s |" % (name, human(size)))
    w("")
    w("## Largest files")
    w("")
    w("| File | Size |")
    w("|---|---|")
    for rel, _, size in largest:
        w("| `%s` | %s |" % (rel, human(size)))
    w("")
    w("## Size by file type")
    w("")
    w("| Extension | Size |")
    w("|---|---|")
    for ext, size in ext_list:
        w("| `%s` | %s |" % (ext, human(size)))
    w("")
    w("## Duplicate files (same size and same SHA-256 hash)")
    w("")
    if not dup_groups:
        w("No duplicate files of %s or more were found." % human(dup_min_size))
    else:
        w("%d duplicate group(s). Keeping one copy of each would save up to **%s**."
          % (len(dup_groups), human(waste)))
        w("")
        for size, paths in dup_groups[:top * 2]:
            w("- %s each, %d copies (keep 1, save %s):" % (human(size), len(paths), human(size * (len(paths) - 1))))
            for p in paths:
                w("  - `%s`" % p)
    w("")
    if errors:
        w("## Paths that could not be read")
        w("")
        for rel, msg in errors[:20]:
            w("- `%s`: %s" % (rel, msg))
        w("")
    w("## Safe ways to free space")
    w("")
    w("1. Move old photos, videos, ROMs and unused homebrew files to your PC")
    w("   backup. Check the backup first (tools/backup_sd.ps1 or backup_sd.sh).")
    w("2. Hide HOME Menu shortcuts instead of deleting titles: on the HOME")
    w("   Menu, press and hold an icon with the stylus, then drop it on")
    w("   another icon to make a folder. Hidden and folded icons stay")
    w("   installed and keep working.")
    w("3. Remove unused HOME Menu folders only after checking what is inside.")
    w("4. Never delete `Nintendo 3DS` save data, `luma`, `boot.3dsx` or")
    w("   `boot.firm` to save space.")
    w("5. WinDS 95 writes only one small file: `sdmc:/3ds/WinDS/settings.cfg`.")
    w("")
    return "\n".join(out) + "\n"


def main(argv):
    ap = argparse.ArgumentParser(description="Read-only SD card storage report for WinDS 95.")
    ap.add_argument("root", help="SD card root folder or drive (for example E:\\ on Windows)")
    ap.add_argument("--top", type=int, default=10, help="number of rows in tables (default 10)")
    ap.add_argument("--dup-min", type=int, default=1024 * 1024,
                    help="only report duplicates of at least this many bytes (default 1048576)")
    ap.add_argument("--out", help="also write the report to this markdown file")
    args = ap.parse_args(argv)

    if not os.path.isdir(args.root):
        print("error: '%s' is not a folder." % args.root, file=sys.stderr)
        return 2
    top = max(1, args.top)
    report = build_report(args.root, top, max(0, args.dup_min))
    sys.stdout.write(report)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(report)
        print("report written to %s" % args.out, file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
