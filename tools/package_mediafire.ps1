<#
.SYNOPSIS
    Siapkan satu paket siap unggah ke MediaFire untuk Mode B "EVOSTATE Roleplay Launcher".

.DESCRIPTION
    Skrip ini melakukan 4 langkah:

      1. Menyalin folder GTA San Andreas sumber (default `D:\gta\GTA SAMP ORI`) ke
         folder staging, dengan mengecualikan:
           - file log sementara (`.log`, `*.log.*`, `logs/`)
           - crash dump (`.dmp`, `crashes/`)
           - `cef/client.log` (log runtime CEF)
           - screenshot pribadi (`screenshot*`, `Screenshot*`, `*.png` di root Desktop-like)
           - backup biner (`*.bak`, `*.old`) — bukan bagian dari paket final

      2. Mengompres staging menjadi SATU arsip
         `dist_mediafire\KotaImpian_GTA_Base.zip`.
         Bila `-SplitSizeMB` diisi, arsip dipecah menjadi beberapa part
         (`KotaImpian_GTA_Base.zip.001`, `.002`, ...) sesuai batas ~1 GB.

      3. Menghitung ukuran byte + SHA-256 tiap file hasil.

      4. Menyalin installer Launcher
         (`EVOSTATE Roleplay Launcher_0.1.0_x64-setup.exe`) ke folder
         `dist_mediafire\` yang sama, lalu mencetak ringkasan JSON siap tempel
         ke manifest/config Launcher (`base_game`).

    CATATAN HAK CIPTA:
    File GTA dasar TIDAK boleh masuk ke repositori publik
    `Bent009/gta-clean-cef`. Repo tersebut hanya menampung file CEF/modifikasi
    (`cef/client.dll` dan `cef/renderer.exe`) lewat GitHub Release.
    Folder `dist_mediafire/` otomatis di-ignore Git.

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File "D:\SERVER_SAMP_CEF\tools\package_mediafire.ps1"

.EXAMPLE
    # Pecah arsip menjadi part ~1 GB (untuk MediaFire yang membatasi ukuran berkas)
    powershell -NoProfile -ExecutionPolicy Bypass -File "D:\SERVER_SAMP_CEF\tools\package_mediafire.ps1" -SplitSizeMB 1024
#>
[CmdletBinding()]
param(
    # Folder sumber GTA San Andreas yang sudah berisi gta_sa.exe + SA-MP + CEF.
    [string]$SourceDir = "D:\gta\GTA SAMP ORI",

    # Folder output paket siap unggah (default: <repo>\dist_mediafire).
    [string]$OutputDir = "",

    # Folder staging kerja (dibuat & dibersihkan otomatis).
    [string]$StagingDir = "",

    # Pecah arsip menjadi part berukuran tertentu (MB). 0 = satu arsip penuh.
    [int]$SplitSizeMB = 0,

    # Lewati tahap pengemasan bila arsip target sudah ada (idempoten).
    [switch]$ReuseExistingArchive
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$Script:ArchiveName = "KotaImpian_GTA_Base.zip"

# Akar repositori (folder induk dari folder `tools`).
$script:RepoRoot = Split-Path -Parent $PSScriptRoot

# Default path (dihitung di body, karena $PSScriptRoot belum tersedia di blok param).
if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $script:RepoRoot "dist_mediafire"
}
if ([string]::IsNullOrWhiteSpace($StagingDir)) {
    $StagingDir = Join-Path $env:TEMP "ki_mediafire_staging"
}

# ---------------------------------------------------------------------------
# Fungsi bantu
# ---------------------------------------------------------------------------

function Write-Step {
    param([string]$Message)
    Write-Host "[PACKAGE] $Message" -ForegroundColor Cyan
}

function Write-Warn {
    param([string]$Message)
    Write-Host "[PACKAGE] PERINGATAN: $Message" -ForegroundColor Yellow
}

function Write-Err {
    param([string]$Message)
    Write-Host "[PACKAGE] ERROR: $Message" -ForegroundColor Red
}

function Format-Bytes {
    param([long]$Bytes)
    if ($Bytes -le 0) { return "0 B" }
    $units = @("B", "KB", "MB", "GB", "TB")
    $value = [double]$Bytes
    $idx = 0
    while ($value -ge 1024 -and $idx -lt ($units.Count - 1)) {
        $value = $value / 1024
        $idx++
    }
    $decimals = if ($value -ge 10 -or $idx -eq 0) { 0 } else { 2 }
    return ("{0:N$decimals} {1}" -f $value, $units[$idx])
}

# Alias tanpa tanda hubung (dipakai di dalam subexpression "$()" yang aman).
function ConvertTo-HumanSize {
    param([long]$Bytes)
    if ($Bytes -le 0) { return "0 B" }
    $units = @("B", "KB", "MB", "GB", "TB")
    $value = [double]$Bytes
    $idx = 0
    while ($value -ge 1024 -and $idx -lt ($units.Count - 1)) {
        $value = $value / 1024
        $idx++
    }
    $decimals = if ($value -ge 10 -or $idx -eq 0) { 0 } else { 2 }
    return ("{0:N$decimals} {1}" -f $value, $units[$idx])
}

function Get-Sha256 {
    param([string]$Path)
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
}

# ---------------------------------------------------------------------------
# Aturan pengecualian
# ---------------------------------------------------------------------------

# Nama folder yang dibuang seluruh isinya.
$ExcludedDirNames = @(
    "crashes",
    "logs",
    "log",
    "_releases",
    ".git",
    ".github",
    ".launcher_staging",
    ".ki_base_staging",
    ".ki_base_tmp",
    "__pycache__"
)

# Nama file (tanpa ekstensi / pola) yang dibuang.
$ExcludedFilePatterns = @(
    "*.dmp",
    "*.mdmp",
    "*.hdmp",
    "*.log",
    "*.log.*",
    "*.bak",
    "*.old",
    "*.tmp",
    "*.lock",
    "screenshot*",
    "Screenshot*",
    "Screenshot*.*",
    "screen shot*",
    "Screen Shot*",
    "*.lnk"
)

# Path relatif yang dibuang (dibandingkan case-insensitive, memakai separator `\`).
$ExcludedRelativePaths = @(
    "cef\client.log",
    "cef\debug.log",
    "cef\logs"
)

function Test-Excluded {
    param(
        [System.IO.FileSystemInfo]$Item,
        [string]$RelativePath
    )

    if ($Item.PSIsContainer) {
        return ($ExcludedDirNames -contains $Item.Name.ToLowerInvariant())
    }

    $name = $Item.Name

    # Abaikan file bila salah satu folder induknya ada di daftar pengecualian
    # (mis. `.git\config`, `crashes\crash-01.dmp`, `_releases\client.dll`).
    $dirSegments = ($RelativePath -split '[\\/]')[0..([Math]::Max(0, ($RelativePath -split '[\\/]').Count - 2))]
    foreach ($segment in $dirSegments) {
        if ([string]::IsNullOrWhiteSpace($segment)) { continue }
        if ($ExcludedDirNames -contains $segment.ToLowerInvariant()) {
            return $true
        }
    }

    # `cef/client.log` & friends.
    if ($ExcludedRelativePaths -contains $RelativePath.ToLowerInvariant()) {
        return $true
    }

    foreach ($pattern in $ExcludedFilePatterns) {
        if ($name -like $pattern) {
            return $true
        }
    }

    # Screenshot pribadi di root folder game (png/jpg hasil tangkapan layar).
    if ($RelativePath -notmatch "[\\/]") {
        if ($name -match "^(screenshot|screen shot|ss)\s*\d*\.(png|jpg|jpeg)$") {
            return $true
        }
    }

    return $false
}

# ---------------------------------------------------------------------------
# Tahap 0 — Validasi
# ---------------------------------------------------------------------------

Write-Step "Memvalidasi sumber: $SourceDir"

if (-not (Test-Path -LiteralPath $SourceDir -PathType Container)) {
    Write-Err "Folder sumber tidak ditemukan: $SourceDir"
    exit 1
}

$gtaExe = Join-Path $SourceDir "gta_sa.exe"
if (-not (Test-Path -LiteralPath $gtaExe -PathType Leaf)) {
    Write-Err "gta_sa.exe tidak ditemukan di folder sumber: $SourceDir"
    exit 1
}

$sourceRoot = (Resolve-Path -LiteralPath $SourceDir).Path

New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null
$outputRoot = (Resolve-Path -LiteralPath $OutputDir).Path

# ---------------------------------------------------------------------------
# Tahap 1 — Copy ke staging (dengan pengecualian)
# ---------------------------------------------------------------------------

Write-Step "Membersihkan folder staging: $StagingDir"
if (Test-Path -LiteralPath $StagingDir) {
    Remove-Item -LiteralPath $StagingDir -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $StagingDir | Out-Null

Write-Step "Menyalin '$sourceRoot' -> '$StagingDir' (dengan pengecualian)..."

$copiedFiles = 0
$copiedBytes = [long]0
$skippedFiles = 0

$allItems = Get-ChildItem -LiteralPath $sourceRoot -Recurse -Force -File |
Sort-Object { $_.FullName.Length }

foreach ($file in $allItems) {
    $relative = $file.FullName.Substring($sourceRoot.Length).TrimStart('\', '/')
    $relativeWin = $relative -replace '/', '\'

    if (Test-Excluded -Item $file -RelativePath $relativeWin) {
        $skippedFiles++
        continue
    }

    $target = Join-Path $StagingDir $relativeWin
    $targetDir = Split-Path -Parent $target
    if (-not (Test-Path -LiteralPath $targetDir)) {
        New-Item -ItemType Directory -Force -Path $targetDir | Out-Null
    }

    Copy-Item -LiteralPath $file.FullName -Destination $target -Force
    $copiedFiles++
    $copiedBytes += $file.Length

    if (($copiedFiles % 200) -eq 0) {
        Write-Host "[PACKAGE]   ... $copiedFiles file"
    }
}

$stagedHuman = ConvertTo-HumanSize -Bytes $copiedBytes
Write-Step "Salin selesai: $copiedFiles file ($stagedHuman), $skippedFiles file dikecualikan."

if (-not (Test-Path -LiteralPath (Join-Path $StagingDir "gta_sa.exe") -PathType Leaf)) {
    Write-Err "gta_sa.exe tidak ada di staging setelah pen-copy. Batal."
    exit 1
}

# ---------------------------------------------------------------------------
# Tahap 2 — Kompres menjadi satu arsip (atau part berurutan)
# ---------------------------------------------------------------------------

$archivePath = Join-Path $outputRoot $Script:ArchiveName
$partFiles = @()

if ($ReuseExistingArchive -and (Test-Path -LiteralPath $archivePath)) {
    Write-Step "Arsip sudah ada dan -ReuseExistingArchive dipakai: $archivePath"
}
else {
    # Hapus arsip lama (dan part part lama bila ada).
    Get-ChildItem -LiteralPath $outputRoot -Filter "$($Script:ArchiveName)*" -File -ErrorAction SilentlyContinue |
    Remove-Item -Force -ErrorAction SilentlyContinue

    Write-Step "Mengompres staging -> $archivePath (level: Optimal)..."
    $sw = [System.Diagnostics.Stopwatch]::StartNew()

    if ($SplitSizeMB -gt 0) {
        # Pecah menjadi beberapa part: 7z format .001, .002, ...
        $sevenZip = Get-Command 7z.exe -ErrorAction SilentlyContinue
        if (-not $sevenZip) {
            Write-Err "7z.exe tidak ditemukan di PATH. Install 7-Zip untuk mode -SplitSizeMB."
            exit 1
        }
        $partSizeArg = "-v$($SplitSizeMB)m"
        & $sevenZip.Source a -tzip -mx=5 $partSizeArg $archivePath "$StagingDir\*" | Out-Null
        if ($LASTEXITCODE -ne 0) {
            Write-Err "7-Zip gagal mengarsipkan (exit $LASTEXITCODE)."
            exit 1
        }
        $partFiles = Get-ChildItem -LiteralPath $outputRoot -Filter "$($Script:ArchiveName).*" -File |
        Sort-Object { [int]($_.Name -replace '^.*\.(\d+)$', '$1') }
        Write-Step "Arsip dipecah menjadi $($partFiles.Count) part (maks ~$SplitSizeMB MB/part)."
    }
    else {
        # CATATAN: `ZipFile::CreateFromDirectory` pada .NET Framework Windows
        # menulis separator BACKSLASH (`cef\client.dll`) yang NON-STANDAR untuk
        # format ZIP (specifier ZIP981 mewajibkan forward slash). MediaFire &
        # beberapa ekstraktor dapat salah memprosesnya, sehingga arsip dibuat
        # manual lewat `ZipArchive` dengan separator forward slash.
        Add-Type -AssemblyName System.IO.Compression -ErrorAction SilentlyContinue
        Add-Type -AssemblyName System.IO.Compression.FileSystem -ErrorAction SilentlyContinue

        $zipStream = [System.IO.File]::Open($archivePath, [System.IO.FileMode]::Create)
        try {
            $archive = New-Object System.IO.Compression.ZipArchive($zipStream, [System.IO.Compression.ZipArchiveMode]::Create)
            try {
                $stageRoot = (Resolve-Path -LiteralPath $StagingDir).Path.TrimEnd('\')
                $entries = Get-ChildItem -LiteralPath $stageRoot -Recurse -Force -File | Sort-Object FullName
                $count = 0
                foreach ($entry in $entries) {
                    $rel = $entry.FullName.Substring($stageRoot.Length).TrimStart('\', '/')
                    # Forward slash WAJIB (standar ZIP981).
                    $entryName = $rel -replace '\\', '/'
                    [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                        $archive,
                        $entry.FullName,
                        $entryName,
                        [System.IO.Compression.CompressionLevel]::Optimal
                    ) | Out-Null
                    $count++
                }
                Write-Step "Arsip tunggal selesai: $archivePath ($count entri, separator forward slash)"
            }
            finally {
                $archive.Dispose()
            }
        }
        finally {
            $zipStream.Dispose()
        }
    }

    $sw.Stop()
    Write-Step "Kompresi selesai dalam $([math]::Round($sw.Elapsed.TotalSeconds, 1)) detik."
}

# ---------------------------------------------------------------------------
# Tahap 3 — Hitung ukuran + SHA-256
# ---------------------------------------------------------------------------

$archiveInfo = @()

if ($partFiles.Count -gt 0) {
    foreach ($part in $partFiles) {
        $archiveInfo += [pscustomobject]@{
            filename   = $part.Name
            size_bytes = $part.Length
            size_human = Format-Bytes $part.Length
            sha256     = Get-Sha256 $part.FullName
        }
    }
}
elseif (Test-Path -LiteralPath $archivePath) {
    $item = Get-Item -LiteralPath $archivePath
    $archiveInfo += [pscustomobject]@{
        filename   = $item.Name
        size_bytes = $item.Length
        size_human = Format-Bytes $item.Length
        sha256     = Get-Sha256 $item.FullName
    }
}

# ---------------------------------------------------------------------------
# Tahap 4 — Salin installer Launcher ke folder output
# ---------------------------------------------------------------------------

Write-Step "Menyalin installer Launcher ke '$outputRoot'..."

$launcherBundleDir = Join-Path $script:RepoRoot "launcher\src-tauri\target\release\bundle\nsis"
$installerSource = Get-ChildItem -LiteralPath $launcherBundleDir -Filter "*_x64-setup.exe" -File -ErrorAction SilentlyContinue |
Sort-Object LastWriteTime -Descending |
Select-Object -First 1

$installerInfo = $null
if ($installerSource) {
    $installerDest = Join-Path $outputRoot $installerSource.Name
    Copy-Item -LiteralPath $installerSource.FullName -Destination $installerDest -Force
    $installerItem = Get-Item -LiteralPath $installerDest
    $installerInfo = [pscustomobject]@{
        filename   = $installerItem.Name
        size_bytes = $installerItem.Length
        size_human = Format-Bytes $installerItem.Length
        sha256     = Get-Sha256 $installerDest
    }
    $installerHuman = ConvertTo-HumanSize -Bytes $installerItem.Length
    Write-Step "Installer disalin: $($installerItem.Name) ($installerHuman)"
}
else {
    Write-Warn "Installer NSIS tidak ditemukan di '$launcherBundleDir'. Jalankan build-nsis.ps1 lebih dulu."
}

# ---------------------------------------------------------------------------
# Tahap 5 — Ringkasan JSON siap tempel ke manifest/config Launcher
# ---------------------------------------------------------------------------

$primary = $archiveInfo[0]
$totalArchiveBytes = ($archiveInfo | Measure-Object -Property size_bytes -Sum).Sum

$baseGameConfig = [ordered]@{
    filename   = $Script:ArchiveName
    url        = ""            # <- Tempel URL halaman MediaFire setelah unggah.
    size_bytes = $totalArchiveBytes
    sha256     = $primary.sha256
    parts      = @()
}

if ($partFiles.Count -gt 1) {
    $partList = @()
    $idx = 0
    foreach ($part in $archiveInfo) {
        $idx++
        $partList += [ordered]@{
            filename   = $part.filename
            url        = ""        # <- Tempel URL halaman MediaFire per part.
            size_bytes = $part.size_bytes
            sha256     = $part.sha256
        }
    }
    $baseGameConfig["parts"] = $partList
}

$summary = [ordered]@{
    generated_at       = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    source_dir         = $sourceRoot
    output_dir         = $outputRoot
    staging_dir        = $StagingDir
    files_copied       = $copiedFiles
    files_excluded     = $skippedFiles
    bytes_staged       = $copiedBytes
    split_size_mb      = $SplitSizeMB
    base_game          = $baseGameConfig
    archive_files      = @($archiveInfo)
    launcher_installer = $installerInfo
    notes              = @(
        "Upload setiap file archive_files ke MediaFire, lalu tempel URL halaman MediaFire ke base_game.url (dan parts[].url bila memakai part).",
        "JANGAN masukkan arsip GTA dasar ke repo Bent009/gta-clean-cef. GitHub Release repo tersebut hanya untuk cef/client.dll & cef/renderer.exe.",
        "Launcher memverifikasi SHA-256 arsip sebelum ekstraksi; bila hash tidak cocok, instalasi dibatalkan."
    )
}

$summaryJson = $summary | ConvertTo-Json -Depth 8
$summaryPath = Join-Path $outputRoot "mediafire_summary.json"
Set-Content -LiteralPath $summaryPath -Value $summaryJson -Encoding UTF8

# ---------------------------------------------------------------------------
# Laporan akhir
# ---------------------------------------------------------------------------

Write-Host ""
Write-Host "==========================================================" -ForegroundColor Green
Write-Host " RINGKASAN PAKET SIAP UNGGAH (MediaFire)" -ForegroundColor Green
Write-Host "==========================================================" -ForegroundColor Green
Write-Host ""
Write-Host "Folder output : $outputRoot"
Write-Host "File disalin  : $copiedFiles (dikecualikan: $skippedFiles)"
Write-Host "Ukuran staging: $(Format-Bytes $copiedBytes)"
Write-Host ""
Write-Host "-- Arsip GTA Dasar --" -ForegroundColor Yellow
foreach ($f in $archiveInfo) {
    Write-Host ("  {0}" -f $f.filename)
    Write-Host ("     ukuran : {0} ({1} byte)" -f $f.size_human, $f.size_bytes)
    Write-Host ("     sha256 : {0}" -f $f.sha256)
}
Write-Host ""
if ($installerInfo) {
    Write-Host "-- Installer Launcher --" -ForegroundColor Yellow
    Write-Host ("  {0}" -f $installerInfo.filename)
    Write-Host ("     ukuran : {0} ({1} byte)" -f $installerInfo.size_human, $installerInfo.size_bytes)
    Write-Host ("     sha256 : {0}" -f $installerInfo.sha256)
}
Write-Host ""
Write-Host "-- JSON siap tempel ke config Launcher (base_game) --" -ForegroundColor Yellow
Write-Host $summaryJson
Write-Host ""
Write-Host "Ringkasan lengkap disimpan di: $summaryPath" -ForegroundColor Green
Write-Host "==========================================================" -ForegroundColor Green
