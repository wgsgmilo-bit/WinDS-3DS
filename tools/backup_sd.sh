#!/usr/bin/env bash
# WinDS 95 - SD card backup and verification for Linux and macOS.
#
# What it does:
#   1. Checks that the source looks like a 3DS SD card and that the backup
#      goes to a separate place (not inside the SD card).
#   2. Copies every file (with cp -a) to DEST/WinDS-SD-backup-<date-time>/.
#   3. Hashes every source file and every copied file with SHA-256 and
#      compares the two lists. Then reads the written manifest back and
#      checks the backup against it a second time.
#   4. Writes WinDS-SD-backup-<date-time>.sha256 and .info.txt next to the
#      backup folder, so the backup can be checked again later.
#   5. Exits 0 only if every check passes. Otherwise it exits 1 and prints
#      BACKUP FAILED. The SD card is never written to.
#
# Usage (close games and FBI first):
#   tools/backup_sd.sh /media/$USER/SDCARD ~/3DS-Backups
#
# Environment:
#   WINDS_SKIP_CARD_CHECK=1   skip the "does this look like a 3DS SD card" check

set -u

fail() {
    printf '\nBACKUP FAILED: %s\nDo not continue with any changes. Your SD card has not been changed.\n' "$1" >&2
    exit 1
}

[ $# -ge 2 ] || fail "Usage: $0 SOURCE_SD_CARD DEST_FOLDER"

SOURCE=$1
DEST=$2
[ -d "$SOURCE" ] || fail "Source '$SOURCE' is not a folder."
SRC=$(cd "$SOURCE" && pwd -P) || fail "Cannot read source '$SOURCE'."
mkdir -p "$DEST" || fail "Cannot create destination '$DEST'."
DESTABS=$(cd "$DEST" && pwd -P) || fail "Cannot read destination '$DEST'."

case "$DESTABS/" in
    "$SRC"/*) fail "Destination '$DEST' is inside the SD card. Choose a folder on another disk." ;;
esac
case "$SRC/" in
    "$DESTABS"/*) fail "The SD card '$SOURCE' must not be inside the destination folder." ;;
esac

if [ "${WINDS_SKIP_CARD_CHECK:-0}" != "1" ]; then
    looks=0
    for d in "Nintendo 3DS" "3ds" "DCIM" "luma"; do
        [ -e "$SRC/$d" ] && looks=1
    done
    [ "$looks" = "1" ] || fail "'$SOURCE' does not look like a 3DS SD card (no 'Nintendo 3DS', '3ds', 'DCIM' or 'luma' folder). Set WINDS_SKIP_CARD_CHECK=1 only if you are sure."
fi

if command -v sha256sum >/dev/null 2>&1; then
    HASH="sha256sum"
elif command -v shasum >/dev/null 2>&1; then
    HASH="shasum -a 256"
else
    fail "Need 'sha256sum' (Linux) or 'shasum' (macOS) to verify the backup."
fi

STAMP=$(date +%Y-%m-%d_%H%M%S)
TARGET="$DESTABS/WinDS-SD-backup-$STAMP"
[ -e "$TARGET" ] && fail "Backup folder already exists: $TARGET"
MANIFEST="$DESTABS/WinDS-SD-backup-$STAMP.sha256"
INFO="$DESTABS/WinDS-SD-backup-$STAMP.info.txt"
TMP1=$(mktemp) || fail "Cannot create a temporary file."
TMP2=$(mktemp) || fail "Cannot create a temporary file."
trap 'rm -f "$TMP1" "$TMP2"' EXIT

NEED_KB=$(du -sk "$SRC" | awk '{print $1}')
AVAIL_KB=$(df -Pk "$DESTABS" | awk 'NR==2 { print $4 }')
[ -n "$AVAIL_KB" ] || fail "Cannot read free space on '$DESTABS'."
if [ "$AVAIL_KB" -lt $((NEED_KB + NEED_KB / 20 + 1024)) ]; then
    fail "Not enough free space in '$DESTABS': need about $((NEED_KB / 1024)) MB."
fi

mkdir -p "$TARGET" || fail "Cannot create backup folder '$TARGET'."
printf 'Copying %s -> %s ...\n' "$SRC" "$TARGET"
cp -a "$SRC/." "$TARGET/" || fail "Copy failed (disk full or read error)."

# 1. Manifest from the SOURCE: one "hash *path" line per file, sorted by path.
list_hashes() {
    ( cd "$1" && find . -type f -print0 | LC_ALL=C sort -z | xargs -0 $HASH ) > "$2"
}
list_hashes "$SRC" "$TMP1" || fail "Could not hash the source files."
cp "$TMP1" "$MANIFEST" || fail "Could not write the manifest '$MANIFEST'."
chmod 644 "$MANIFEST" 2>/dev/null || true

# 2. Verify the copy: hash every file in the backup and compare with the manifest.
printf 'Verifying the backup (SHA-256 of every file)...\n'
list_hashes "$TARGET" "$TMP2" || fail "Could not hash the backup files."
if ! diff -u "$MANIFEST" "$TMP2" > "$TMP1" 2>&1; then
    head -40 "$TMP1" >&2
    fail "Backup files do not match the source (see differences above). The backup is NOT valid."
fi
SRC_COUNT=$(wc -l < "$MANIFEST" | tr -d ' ')
DST_COUNT=$(cd "$TARGET" && find . -type f | wc -l | tr -d ' ')
[ "$SRC_COUNT" = "$DST_COUNT" ] || fail "File count mismatch: source $SRC_COUNT, backup $DST_COUNT."
SRC_BYTES=$(du -sk "$SRC" | awk '{print $1}')
DST_BYTES=$(du -sk "$TARGET" | awk '{print $1}')
printf 'Files: %s, size: %s KB (source) / %s KB (backup)\n' "$SRC_COUNT" "$SRC_BYTES" "$DST_BYTES"

# 3. Read the manifest back and check the backup against it (second pass).
while IFS= read -r line; do
    rel=${line#*  }
    rel=${rel#\*}
    want=${line%% *}
    got=$(cd "$TARGET" && $HASH "./$rel" | awk '{print $1}') || fail "Read-back check failed for $rel"
    [ "$want" = "$got" ] || fail "Read-back check failed for $rel"
done < "$MANIFEST"

{
    printf 'WinDS 95 SD card backup\n'
    printf 'Date       : %s\n' "$(date '+%Y-%m-%d %H:%M:%S')"
    printf 'Source     : %s\n' "$SRC"
    printf 'Backup     : %s\n' "$TARGET"
    printf 'Files      : %s\n' "$SRC_COUNT"
    printf 'Manifest   : %s\n' "$MANIFEST"
    printf 'Verification: SHA-256 of every file matched (source vs backup, plus manifest read-back).\n'
} > "$INFO" || fail "Could not write '$INFO'."

printf '\nBACKUP VERIFIED: %s files, every SHA-256 hash matched.\n' "$SRC_COUNT"
printf 'Backup folder: %s\n' "$TARGET"
printf 'Manifest     : %s\n' "$MANIFEST"
printf 'Keep this backup separate from the SD card. Do not change the SD card if any check failed.\n'
exit 0
