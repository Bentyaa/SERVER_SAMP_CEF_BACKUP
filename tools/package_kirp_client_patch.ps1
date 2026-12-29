<#
.SYNOPSIS
    Kemas Client Patch v2 EVOSTATE Roleplay (SA-MP 0.3.DL-R1 + CEF ENB/ReShade Ready)
    menjadi arsip .zip dengan struktur aman `_kirp_payload\`.

.DESCRIPTION
    - Sumber data READ-ONLY dari D:\gta\GTA SAMP ORI (tidak diubah/dihapus/dipindahkan).
    - Verifikasi SHA-256 wajib cef\client.dll sebelum mengemas; jika tidak cocok, proses DIHENTIKAN.
    - Root ZIP hanya berisi 4 file:
        PASANG_KOMPONEN_KIRP.bat, PASANG_KOMPONEN_KIRP.ps1, PULIHKAN_MOD_ASLI.bat, BACA_SAYA.txt
    - Seluruh file inti timpaan (gta_sa.exe, samp.exe, samp.dll, sampar.dll, samp.saa, sampaux3.ttf,
      sampgui.png, mouse.png, vorbis.dll, vorbisFile.dll, vorbisHooked.dll, cef.asi, cef\*)
      ditempatkan di dalam `_kirp_payload\` agar skrip pemasang dapat menutup proses &
      mem-backup file asli pemain terlebih dahulu.
    - Mengecualikan file dev/sampah (.lib, .exp, .pdb, .log, .bak, .old, .tmp, .dmp, cache).
#>
[CmdletBinding()]
param(
    [string]$Source = 'D:\gta\GTA SAMP ORI',
    [string]$OutDir = 'D:\SERVER_SAMP_CEF\dist-share',
    [string]$ZipName = 'KIRP_Client_Patch_03DL_CEF.zip',
    [string]$AssetDir = 'D:\SERVER_SAMP_CEF\tools\package_assets',
    [string]$ExpectedHash = '34AF7FDAC5D3A3C4899E75E4CDAAA170B9EB62A2D8B73593D305140249F86156',
    [string[]]$AllowedSampVoice03dlSha256 = @()
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

function Write-Step { param([string]$m) Write-Host "`n=== $m ===" -ForegroundColor Cyan }
function Write-Ok { param([string]$m) Write-Host "  [OK]   $m" -ForegroundColor Green }
function Write-Warn { param([string]$m) Write-Host "  [WARN] $m" -ForegroundColor Yellow }
function Write-Err { param([string]$m) Write-Host "  [FAIL] $m" -ForegroundColor Red }

function Get-Sha256 {
    param([string]$Path)
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant()
}

# 1. Validasi sumber (READ-ONLY)
Write-Step '1. Validasi folder sumber (READ-ONLY)'
if (-not (Test-Path -LiteralPath $Source -PathType Container)) {
    Write-Err "Folder sumber tidak ditemukan: $Source"
    exit 1
}
Write-Ok "Sumber: $Source"

# 2. Daftar file inti wajib (termasuk samp.exe 0.3.DL-R1 & vorbis.dll)
Write-Step '2. Verifikasi file inti tersedia di sumber'
$coreFiles = @(
    'gta_sa.exe',
    'samp.exe',
    'samp.dll',
    'sampar.dll',
    'samp.saa',
    'sampaux3.ttf',
    'sampgui.png',
    'mouse.png',
    'vorbis.dll',
    'vorbisFile.dll',
    'vorbisHooked.dll',
    'cef.asi'
)
# Opsional: sertakan klien SampVoice 0.3.DL-R1 (sampvoice.asi + bassopus.dll) hanya bila SHA-256 terverifikasi.
if ($AllowedSampVoice03dlSha256.Count -gt 0) {
    $svPath = Join-Path $Source 'sampvoice.asi'
    $boPath = Join-Path $Source 'bassopus.dll'
    if ((Test-Path -LiteralPath $svPath -PathType Leaf) -and (Test-Path -LiteralPath $boPath -PathType Leaf)) {
        $svHash = Get-Sha256 $svPath
        if ($AllowedSampVoice03dlSha256 -contains $svHash) {
            $coreFiles += 'sampvoice.asi'
            $coreFiles += 'bassopus.dll'
            Write-Ok "Klien SampVoice 0.3.DL-R1 terverifikasi ($($svHash.Substring(0,16))...) + bassopus.dll akan dibundel."
        }
        else {
            Write-Warn "sampvoice.asi ditemukan tetapi SHA-256 ($svHash) tidak masuk whitelist 0.3.DL-R1 — dilewati."
        }
    }
}
$missing = @()
foreach ($f in $coreFiles) {
    $p = Join-Path $Source $f
    if (Test-Path -LiteralPath $p -PathType Leaf) {
        $len = (Get-Item -LiteralPath $p).Length
        Write-Ok ("{0,-18} {1,12:N0} byte" -f $f, $len)
    }
    else {
        Write-Err "TIDAK DITEMUKAN: $f"
        $missing += $f
    }
}

$cefSrc = Join-Path $Source 'cef'
if (-not (Test-Path -LiteralPath $cefSrc -PathType Container)) {
    Write-Err "Folder CEF tidak ditemukan: $cefSrc"
    $missing += 'cef\'
}
else {
    foreach ($f in @('client.dll', 'renderer.exe', 'libcef.dll')) {
        $p = Join-Path $cefSrc $f
        if (Test-Path -LiteralPath $p -PathType Leaf) {
            $len = (Get-Item -LiteralPath $p).Length
            Write-Ok ("cef\{0,-14} {1,12:N0} byte" -f $f, $len)
        }
        else {
            Write-Err "TIDAK DITEMUKAN: cef\$f"
            $missing += "cef\$f"
        }
    }
}

if ($missing.Count -gt 0) {
    Write-Err "Ada $($missing.Count) file wajib yang tidak ditemukan. Arsip DIBATALKAN."
    exit 1
}

# 3. Verifikasi hash WAJIB cef\client.dll
Write-Step '3. Verifikasi SHA-256 wajib cef\client.dll'
$clientDll = Join-Path $cefSrc 'client.dll'
$actualHash = Get-Sha256 $clientDll
Write-Host "  Aktual  : $actualHash"
Write-Host "  Harusan : $ExpectedHash"
if ($actualHash -ne $ExpectedHash) {
    Write-Err 'HASH TIDAK COCOK. Pembuatan arsip DIHENTIKAN.'
    exit 1
}
Write-Ok 'Hash cocok persis. Lanjut mengemas.'

# 4. Pola pengecualian saat menyalin folder cef\ (termasuk file dev .lib/.exp/.pdb)
$excludeExt = @('.log', '.bak', '.old', '.tmp', '.dmp', '.lib', '.exp', '.pdb')
$excludeDirNames = @('cache', 'gpucache', 'gpudrivercache', 'code cache', 'shadercache', 'crashpad')

function Test-Excluded {
    param([System.IO.FileSystemInfo]$Item)
    if ($Item.PSIsContainer) {
        return ($excludeDirNames -contains $Item.Name.ToLowerInvariant())
    }
    return ($excludeExt -contains $Item.Extension.ToLowerInvariant())
}

# 5. Staging dengan struktur _kirp_payload\
Write-Step '4. Menyiapkan folder staging (_kirp_payload\ + 4 file root)'
$stage = Join-Path ([System.IO.Path]::GetTempPath()) ("kirp_stage_v2_" + [Guid]::NewGuid().ToString('N'))
$stagePayload = Join-Path $stage '_kirp_payload'
$stageCef = Join-Path $stagePayload 'cef'
New-Item -ItemType Directory -Path $stageCef -Force | Out-Null
Write-Ok "Staging: $stage"

foreach ($f in $coreFiles) {
    Copy-Item -LiteralPath (Join-Path $Source $f) -Destination (Join-Path $stagePayload $f) -Force
}
Write-Ok "$($coreFiles.Count) file inti disalin ke _kirp_payload\."

$copied = 0
$skipped = @()
$allCef = Get-ChildItem -LiteralPath $cefSrc -Recurse -Force | Sort-Object FullName
foreach ($item in $allCef) {
    if (Test-Excluded -Item $item) {
        $rel = $item.FullName.Substring($cefSrc.Length + 1)
        $skipped += $rel
        continue
    }
    $dest = Join-Path $stageCef $item.FullName.Substring($cefSrc.Length + 1)
    if ($item.PSIsContainer) {
        New-Item -ItemType Directory -Path $dest -Force | Out-Null
    }
    else {
        $parent = Split-Path -Parent $dest
        if (-not (Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Path $parent -Force | Out-Null }
        Copy-Item -LiteralPath $item.FullName -Destination $dest -Force
        $copied++
    }
}
Write-Ok "$copied file runtime CEF disalin ke _kirp_payload\cef\."
if ($skipped.Count -gt 0) {
    Write-Warn "$($skipped.Count) file dikecualikan (dev/log/cache):"
    foreach ($s in ($skipped | Select-Object -First 20)) { Write-Host "         - $s" -ForegroundColor DarkGray }
}

# 4 file root ZIP
$rootAssets = @('PASANG_KOMPONEN_KIRP.bat', 'PASANG_KOMPONEN_KIRP.ps1', 'PULIHKAN_MOD_ASLI.bat', 'BACA_SAYA.txt')
foreach ($a in $rootAssets) {
    $srcPath = Join-Path $AssetDir $a
    if (-not (Test-Path -LiteralPath $srcPath -PathType Leaf)) {
        Write-Err "Aset pengemas tidak ditemukan: $srcPath"
        exit 1
    }
    $dstPath = Join-Path $stage $a
    if ($a -match '\.bat$') {
        $text = [System.IO.File]::ReadAllText($srcPath)
        $text = ($text -replace "`r`n", "`n") -replace "`n", "`r`n"
        [System.IO.File]::WriteAllText($dstPath, $text, (New-Object System.Text.UTF8Encoding($false)))
    }
    else {
        Copy-Item -LiteralPath $srcPath -Destination $dstPath -Force
    }
}
Write-Ok '4 file root ZIP (PASANG_KOMPONEN_KIRP.bat/.ps1, PULIHKAN_MOD_ASLI.bat, BACA_SAYA.txt) disalin.'

# 6. Membuat arsip ZIP
Write-Step '5. Membuat arsip ZIP v2'
if (-not (Test-Path -LiteralPath $OutDir -PathType Container)) {
    New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
}
$zipPath = Join-Path $OutDir $ZipName
if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }

$files = Get-ChildItem -LiteralPath $stage -Recurse -File | Sort-Object { $_.FullName.Substring($stage.Length + 1) }
Write-Host "  Total entri file: $($files.Count)"

$zip = [System.IO.Compression.ZipFile]::Open($zipPath, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    $i = 0
    foreach ($f in $files) {
        $rel = $f.FullName.Substring($stage.Length + 1).Replace('\', '/')
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip, $f.FullName, $rel, [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        $i++
        if ($i % 50 -eq 0) { Write-Host "  ... $i / $($files.Count)" }
    }
}
finally {
    $zip.Dispose()
}
Write-Ok "Arsip dibuat: $zipPath"

# 7. Verifikasi akhir: baca ulang arsip
Write-Step '6. Verifikasi akhir (baca ulang arsip)'
$zip = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
try {
    $entries = @($zip.Entries | Where-Object { $_.Name -ne '' })
    Write-Ok "Entri file terbaca: $($entries.Count)"

    $rootOnly = @($entries | Where-Object { $_.FullName -notmatch '/' } | ForEach-Object { $_.FullName } | Sort-Object)
    $expectedRoot = @($rootAssets | Sort-Object)
    if (($rootOnly -join '|') -ne ($expectedRoot -join '|')) {
        Write-Err "Entri root ZIP tidak sesuai! Aktual: $($rootOnly -join ', ')"
        exit 1
    }
    Write-Ok ("Root ZIP bersih (hanya 4 file): " + ($rootOnly -join ', '))

    $requiredEntries = @(
        '_kirp_payload/gta_sa.exe', '_kirp_payload/samp.exe', '_kirp_payload/samp.dll',
        '_kirp_payload/sampar.dll', '_kirp_payload/samp.saa', '_kirp_payload/sampaux3.ttf',
        '_kirp_payload/sampgui.png', '_kirp_payload/mouse.png', '_kirp_payload/vorbis.dll',
        '_kirp_payload/vorbisFile.dll', '_kirp_payload/vorbisHooked.dll', '_kirp_payload/cef.asi',
        '_kirp_payload/cef/client.dll', '_kirp_payload/cef/renderer.exe', '_kirp_payload/cef/libcef.dll'
    )
    $names = @($entries | ForEach-Object { $_.FullName })
    $notFound = @()
    foreach ($r in $requiredEntries) {
        if ($names -contains $r) { Write-Ok "entri ada: $r" }
        else { Write-Err "entri HILANG: $r"; $notFound += $r }
    }
    if ($notFound.Count -gt 0) { Write-Err 'Arsip tidak lengkap.'; exit 1 }

    # Pastikan tidak ada libcef.lib di dalam arsip
    if ($names -contains '_kirp_payload/cef/libcef.lib') {
        Write-Err 'libcef.lib terdeteksi di dalam arsip! Harus dikecualikan.'
        exit 1
    }

    Write-Host ""
    Write-Host '  SHA-256 file inti (dihitung dari isi arsip):' -ForegroundColor Cyan
    $coreInZip = @('_kirp_payload/gta_sa.exe', '_kirp_payload/samp.exe', '_kirp_payload/samp.dll', '_kirp_payload/sampar.dll', '_kirp_payload/cef.asi', '_kirp_payload/cef/client.dll', '_kirp_payload/cef/renderer.exe')
    $zipHashes = @{}
    foreach ($c in $coreInZip) {
        $e = $entries | Where-Object { $_.FullName -eq $c }
        $ms = New-Object System.IO.MemoryStream
        $s = $e.Open(); $s.CopyTo($ms); $s.Dispose()
        $sha = [System.Security.Cryptography.SHA256]::Create()
        $h = ([BitConverter]::ToString($sha.ComputeHash($ms.ToArray())) -replace '-', '').ToUpperInvariant()
        $sha.Dispose(); $ms.Dispose()
        $zipHashes[$c] = $h
        Write-Host ("    {0,-32} {1,14:N0} byte  {2}" -f $c, $e.Length, $h)
    }

    if ($zipHashes['_kirp_payload/cef/client.dll'] -ne $ExpectedHash) {
        Write-Err 'SHA-256 _kirp_payload/cef/client.dll DI DALAM ARSIP tidak cocok.'
        exit 1
    }
    Write-Ok 'SHA-256 _kirp_payload/cef/client.dll di dalam arsip cocok persis.'
}
finally {
    $zip.Dispose()
}

Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue

$zipItem = Get-Item -LiteralPath $zipPath
$zipHash = Get-Sha256 $zipPath
$mb = [math]::Round($zipItem.Length / 1MB, 2)

Write-Host ''
Write-Step 'RINGKASAN AKHIR'
Write-Host "  Path    : $($zipItem.FullName)"
Write-Host "  Ukuran  : $($zipItem.Length) byte ($mb MB)"
Write-Host "  SHA-256 : $zipHash"
Write-Host ''
Write-Ok 'Arsip Client Patch v2 siap digunakan.'
