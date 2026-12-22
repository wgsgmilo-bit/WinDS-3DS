# WinDS 95 - SD card backup and verification for Windows (PowerShell 5.1+).
#
# What it does:
#   1. Checks that the source looks like a 3DS SD card and that the backup
#      goes to a separate place (not inside the SD card).
#   2. Copies every file to DEST\WinDS-SD-backup-<date-time>\.
#   3. Hashes every source file and every copied file with SHA-256 and
#      compares them. Then reads the written manifest back and checks the
#      backup against it a second time.
#   4. Writes WinDS-SD-backup-<date-time>.sha256 and .info.txt next to the
#      backup folder, so the backup can be checked again later.
#   5. Exits with code 0 only if every check passes. Otherwise exits 1 and
#      prints BACKUP FAILED. The SD card is never written to.
#
# Usage (close games and FBI first, then run from the repo folder):
#   powershell -ExecutionPolicy Bypass -File tools\backup_sd.ps1 -Source E:\ -Dest D:\3DS-Backups
#
# -Source : drive letter or folder of the SD card (for example E:\)
# -Dest   : folder on another disk for the backup. It is created if missing.
# -SkipCardCheck : skip the "does this look like a 3DS SD card" check.

param(
    [Parameter(Mandatory = $true)][string]$Source,
    [Parameter(Mandatory = $true)][string]$Dest,
    [switch]$SkipCardCheck
)

$ErrorActionPreference = 'Stop'

function Fail([string]$msg) {
    Write-Host ""
    Write-Host "BACKUP FAILED: $msg"
    Write-Host "Do not continue with any changes. Your SD card has not been changed."
    exit 1
}

function Get-Sha256([string]$path) {
    return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}

function Get-RelFiles([string]$root) {
    # Returns relative paths (with \ separators) of every file below $root.
    $prefixLen = $root.Length
    $list = @()
    Get-ChildItem -LiteralPath $root -Recurse -File -Force | ForEach-Object {
        $list += $_.FullName.Substring($prefixLen)
    }
    return $list
}

try {
    if (-not (Test-Path -LiteralPath $Source -PathType Container)) {
        Fail "Source '$Source' is not a folder or drive letter."
    }
    $src = (Resolve-Path -LiteralPath $Source).Path
    if (-not $src.EndsWith('\')) { $src += '\' }
    if ($src.StartsWith('\\')) { Fail "Network paths are not supported. Use the card reader drive letter." }

    if (-not $SkipCardCheck) {
        $looksLikeCard = $false
        foreach ($name in @('Nintendo 3DS', '3ds', 'DCIM', 'luma')) {
            if (Test-Path -LiteralPath ($src + $name)) { $looksLikeCard = $true }
        }
        if (-not $looksLikeCard) {
            Fail "'$Source' does not look like a 3DS SD card (no 'Nintendo 3DS', '3ds', 'DCIM' or 'luma' folder). Use -SkipCardCheck only if you are sure."
        }
    }

    $destFull = [System.IO.Path]::GetFullPath($Dest)
    if (-not $destFull.EndsWith('\')) { $destFull += '\' }
    $srcCmp = $src.ToLowerInvariant()
    $destCmp = $destFull.ToLowerInvariant()
    if ($destCmp.StartsWith($srcCmp)) { Fail "Destination '$Dest' is inside the SD card. Choose a folder on another disk." }
    if ($srcCmp.StartsWith($destCmp)) { Fail "The SD card '$Source' must not be inside the destination folder." }

    # Collect the source files.
    $files = Get-ChildItem -LiteralPath $src -Recurse -File -Force
    $totalBytes = 0
    foreach ($f in $files) { $totalBytes += $f.Length }

    # Free space check (5% extra headroom).
    if ($destFull.StartsWith('\\')) { Fail "Destination '$Dest' is a network path. Use a folder on a local disk." }
    $destRoot = [System.IO.Path]::GetPathRoot($destFull)
    $drive = [System.IO.DriveInfo]::new($destRoot)
    $need = [int64]($totalBytes * 1.05) + 1MB
    if ($drive.AvailableFreeSpace -lt $need) {
        Fail ("Not enough free space on {0}: need about {1:N0} MB, {2:N0} MB free." -f $destRoot, ($need / 1MB), ($drive.AvailableFreeSpace / 1MB))
    }

    $stamp = Get-Date -Format 'yyyy-MM-dd_HHmmss'
    $target = Join-Path $destFull ("WinDS-SD-backup-" + $stamp)
    if (Test-Path -LiteralPath $target) { Fail "Backup folder already exists: $target" }
    if (-not (Test-Path -LiteralPath $destFull)) { New-Item -ItemType Directory -Path $destFull -Force | Out-Null }
    New-Item -ItemType Directory -Path $target -Force | Out-Null

    Write-Host ("Copying {0} files ({1:N1} MB) from {2} to {3}" -f $files.Count, ($totalBytes / 1MB), $src, $target)

    # 1. Copy every file and build the manifest from the SOURCE.
    $manifestLines = New-Object System.Collections.Generic.List[string]
    $i = 0
    foreach ($f in $files) {
        $rel = $f.FullName.Substring($src.Length)
        $dst = Join-Path $target $rel
        $dstDir = Split-Path -Parent $dst
        if (-not (Test-Path -LiteralPath $dstDir)) { New-Item -ItemType Directory -Path $dstDir -Force | Out-Null }
        Copy-Item -LiteralPath $f.FullName -Destination $dst -Force
        $srcHash = Get-Sha256 $f.FullName
        $manifestLines.Add($srcHash + ' *' + ($rel -replace '\\', '/'))
        $i++
        if (($i % 200) -eq 0) { Write-Host ("  copied $i / " + $files.Count) }
    }
    $manifestPath = Join-Path $destFull ("WinDS-SD-backup-" + $stamp + ".sha256")
    $utf8 = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllLines($manifestPath, $manifestLines, $utf8)

    # 2. Verify the copy: same files, same sizes, same SHA-256 hashes.
    Write-Host "Verifying the backup (SHA-256 of every file)..."
    $bad = 0
    foreach ($f in $files) {
        $rel = $f.FullName.Substring($src.Length)
        $dst = Join-Path $target $rel
        if (-not (Test-Path -LiteralPath $dst -PathType Leaf)) {
            Write-Host ("  MISSING in backup: " + $rel)
            $bad++
            continue
        }
        $dstInfo = Get-Item -LiteralPath $dst
        if ($dstInfo.Length -ne $f.Length) {
            Write-Host ("  SIZE MISMATCH: " + $rel)
            $bad++
            continue
        }
        if ((Get-Sha256 $dst) -ne (Get-Sha256 $f.FullName)) {
            Write-Host ("  HASH MISMATCH: " + $rel)
            $bad++
        }
    }
    $copied = Get-ChildItem -LiteralPath $target -Recurse -File -Force
    if ($copied.Count -ne $files.Count) {
        Write-Host ("  File count mismatch: source {0}, backup {1}" -f $files.Count, $copied.Count)
        $bad++
    }
    $copiedBytes = 0
    foreach ($c in $copied) { $copiedBytes += $c.Length }
    if ($copiedBytes -ne $totalBytes) {
        Write-Host ("  Total size mismatch: source {0}, backup {1}" -f $totalBytes, $copiedBytes)
        $bad++
    }
    if ($bad -gt 0) { Fail "$bad verification problem(s). The backup is NOT valid. Do not delete or change the SD card." }

    # 3. Read the manifest back and check the backup against it (second pass).
    $lines = [System.IO.File]::ReadAllLines($manifestPath)
    if ($lines.Count -ne $files.Count) { Fail "Manifest line count does not match the file count." }
    foreach ($line in $lines) {
        $parts = $line -split ' \*', 2
        if ($parts.Count -ne 2) { Fail "Manifest is not readable: $line" }
        $rel = $parts[1] -replace '/', '\'
        $dst = Join-Path $target $rel
        if ((Get-Sha256 $dst) -ne $parts[0]) { Fail "Read-back check failed for $rel" }
    }

    $infoPath = Join-Path $destFull ("WinDS-SD-backup-" + $stamp + ".info.txt")
    $info = @(
        "WinDS 95 SD card backup",
        ("Date       : " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')),
        ("Source     : " + $src),
        ("Backup     : " + $target),
        ("Files      : " + $files.Count),
        ("Bytes      : " + $totalBytes),
        ("Manifest   : " + $manifestPath),
        "Verification: SHA-256 of every file matched (source vs backup, plus manifest read-back)."
    )
    [System.IO.File]::WriteAllLines($infoPath, $info, $utf8)

    Write-Host ""
    Write-Host ("BACKUP VERIFIED: {0} files, {1:N1} MB, every SHA-256 hash matched." -f $files.Count, ($totalBytes / 1MB))
    Write-Host ("Backup folder: {0}" -f $target)
    Write-Host ("Manifest     : {0}" -f $manifestPath)
    Write-Host "Keep this backup separate from the SD card. Do not change the SD card if any check failed."
    exit 0
}
catch {
    Fail $_.Exception.Message
}
