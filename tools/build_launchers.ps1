<#
.SYNOPSIS
    Build dua varian Launcher EVOSTATE Roleplay (Player & Developer) + verifikasi.

.DESCRIPTION
    Varian **Player**   -> build TANPA feature Cargo `dev-tools`.
                            Installer: dist_mediafire\EVOSTATE Roleplay Launcher_0.1.1_x64-setup.exe
                            Build Player TIDAK PERNAH menampilkan bagian konfigurasi
                            infrastruktur (URL / alamat server) ke pemain.

    Varian **Developer** -> build DENGAN feature Cargo `dev-tools`.
                            Installer: dist_developer\EVOSTATE Roleplay Launcher Dev_0.1.1_x64-setup.exe
                            Menampilkan seluruh 6 bagian konfigurasi infrastruktur +
                            tombol "Salin JSON launcher-update.json".
                            TIDAK boleh masuk ke dist_mediafire\.

    Skrip ini juga menjalankan:
      1. `cargo test` (termasuk tes parse `remote_config`, override build Player,
         dan guard `is_developer_build`).
      2. `node --check launcher/frontend/main.js`.
      3. `cargo test --features dev-tools` (guard build Developer).
      4. Cetak ukuran byte + SHA-256 kedua installer hasil build.

.PARAMETER SkipTests
    Lewati seluruh rangkaian tes (hanya build).

.PARAMETER SkipDeveloper
    Lewati varian Developer (hanya build Player).

.PARAMETER SkipPlayer
    Lewati varian Player (hanya build Developer).

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File "D:\SERVER_SAMP_CEF\tools\build_launchers.ps1"

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File "D:\SERVER_SAMP_CEF\tools\build_launchers.ps1" -SkipTests
#>
param(
    [switch]$SkipTests,
    [switch]$SkipDeveloper,
    [switch]$SkipPlayer
)

$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$launcherRoot = Join-Path $repoRoot "launcher"
$tauriDir = Join-Path $launcherRoot "src-tauri"

$playerOutDir = Join-Path $repoRoot "dist_mediafire"
$devOutDir = Join-Path $repoRoot "dist_developer"

$version = "0.1.1"
$playerInstallerName = "EVOSTATE Roleplay Launcher_${version}_x64-setup.exe"
$devInstallerName = "EVOSTATE Roleplay Launcher Dev_${version}_x64-setup.exe"

# ---------------------------------------------------------------------------
# 1. Toolchain: WAJIB pakai GCC asli WinLibs (bukan LLVM-MinGW/clang).
#    LLVM-MinGW memakai clang/lld sebagai "gcc" sehingga tidak membawa
#    libgcc.a / libgcc_eh.a -> error linking "unable to find library -lgcc".
# ---------------------------------------------------------------------------
$winlibs = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*" -Directory -ErrorAction SilentlyContinue |
ForEach-Object { Join-Path $_.FullName "mingw64\bin" } |
Where-Object { Test-Path (Join-Path $_ "x86_64-w64-mingw32-gcc.exe") } |
Select-Object -First 1

if (-not $winlibs) {
    throw "MinGW-w64 (WinLibs) tidak ditemukan. Pasang paket BrechtSanders.WinLibs lewat winget."
}

$env:PATH = "$winlibs;$env:PATH"
Write-Host "[BUILD] MinGW-w64 WinLibs: $winlibs"
Write-Host "[BUILD] Linker: $((Get-Command x86_64-w64-mingw32-gcc).Source)"

# Ikon NSIS wajib ada sebelum bundle.
if (-not (Test-Path (Join-Path $tauriDir "icons\icon.ico"))) {
    node (Join-Path $launcherRoot "scripts\gen-icons.mjs")
}

# ---------------------------------------------------------------------------
# 2. Tes (opsional)
# ---------------------------------------------------------------------------
if (-not $SkipTests) {
    Push-Location $tauriDir
    try {
        Write-Host "[BUILD] Menjalankan cargo test (build Player / tanpa dev-tools)..."
        cargo test -- --nocapture
        if ($LASTEXITCODE -ne 0) { throw "cargo test (Player) gagal (exit $LASTEXITCODE)" }

        Write-Host "[BUILD] Menjalankan cargo test --features dev-tools (build Developer)..."
        cargo test --features dev-tools -- --nocapture
        if ($LASTEXITCODE -ne 0) { throw "cargo test (Developer) gagal (exit $LASTEXITCODE)" }
    }
    finally {
        Pop-Location
    }

    Write-Host "[BUILD] Memeriksa sintaks frontend (node --check)..."
    node --check (Join-Path $launcherRoot "frontend\main.js")
    if ($LASTEXITCODE -ne 0) { throw "node --check launcher/frontend/main.js gagal (exit $LASTEXITCODE)" }
}

# ---------------------------------------------------------------------------
# 3. Build varian Player & Developer
# ---------------------------------------------------------------------------
function Invoke-TauriBuild {
    param(
        [string[]]$Features = @(),
        [string]$Label,
        [string]$TargetDir
    )

    # Build release butuh direktori target yang stabil; bila ada proses lain
    # (antivirus / Launcher yang masih berjalan) sedang memegang
    # `libresource.a`, retry beberapa kali dengan jeda sebelum menyerah.
    #
    # `CARGO_TARGET_DIR` dipakai (bukan `--target-dir`) karena Tauri CLI v2
    # hanya menerima `--target`; env var ini honoured oleh Cargo sehingga
    # kedua varian build terpisah foldernya (tidak saling berebut lock).
    $maxAttempts = 3
    for ($attempt = 1; $attempt -le $maxAttempts; $attempt++) {
        Push-Location $launcherRoot
        try {
            $env:CARGO_TARGET_DIR = $TargetDir
            if ($Features.Count -gt 0) {
                Write-Host "[BUILD] npm run tauri build -- --features $($Features -join ',') ($Label) [percobaan $attempt/$maxAttempts]..."
                npm run tauri build -- --features ($Features -join ",")
            }
            else {
                Write-Host "[BUILD] npm run tauri build ($Label) [percobaan $attempt/$maxAttempts]..."
                npm run tauri build
            }
            $exit = $LASTEXITCODE
        }
        finally {
            Pop-Location
        }

        if ($exit -eq 0) { return }

        if ($attempt -lt $maxAttempts) {
            Write-Host "[BUILD] Build $Label gagal (exit $exit). Menunggu 15 detik sebelum retry..."
            Start-Sleep -Seconds 15
            continue
        }
        throw "tauri build ($Label) gagal (exit $exit)"
    }
}

# Direktori target TERPISAH per varian:
# mencegah perebutan lock `libresource.a` antar build & memastikan biner
# Player TIDAK PERNAH tertukar dengan biner Developer.
$playerTargetDir = Join-Path $tauriDir "target\release-player"
$devTargetDir = Join-Path $tauriDir "target\release-developer"

function Get-VariantInstaller {
    param([string]$TargetDir)

    # `CARGO_TARGET_DIR` = <target>\release-player -> bundle di
    # <target>\release-player\release\bundle\nsis
    $nsis = Join-Path $TargetDir "release\bundle\nsis"
    if (-not (Test-Path $nsis)) {
        throw "Folder NSIS tidak ditemukan: $nsis"
    }
    $found = Get-ChildItem $nsis -Filter "*.exe" |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1
    if (-not $found) {
        throw "Installer NSIS tidak ditemukan di $nsis"
    }
    return $found
}

# Build Player -> TANPA feature dev-tools.
if (-not $SkipPlayer) {
    Invoke-TauriBuild -Features @() -Label "Player (tanpa dev-tools)" -TargetDir $playerTargetDir

    $playerInstaller = Get-VariantInstaller -TargetDir $playerTargetDir
    if (-not (Test-Path $playerOutDir)) {
        New-Item -ItemType Directory -Path $playerOutDir -Force | Out-Null
    }
    $playerDest = Join-Path $playerOutDir $playerInstallerName
    Copy-Item $playerInstaller.FullName $playerDest -Force
    Write-Host "[BUILD] Installer Player -> $playerDest"
}

# Build Developer -> DENGAN feature dev-tools.
if (-not $SkipDeveloper) {
    Invoke-TauriBuild -Features @("dev-tools") -Label "Developer (dev-tools)" -TargetDir $devTargetDir

    $devInstaller = Get-VariantInstaller -TargetDir $devTargetDir
    if (-not (Test-Path $devOutDir)) {
        New-Item -ItemType Directory -Path $devOutDir -Force | Out-Null
    }
    $devDest = Join-Path $devOutDir $devInstallerName
    Copy-Item $devInstaller.FullName $devDest -Force
    Write-Host "[BUILD] Installer Developer -> $devDest"

    # Proteksi: installer Developer TIDAK BOLEH bocor ke folder pemain.
    $leak = Join-Path $playerOutDir $devInstallerName
    if (Test-Path $leak) {
        Remove-Item $leak -Force
        Write-Host "[BUILD] Installer Developer yang bocor ke dist_mediafire DIHAPUS."
    }
}

# ---------------------------------------------------------------------------
# 4. Verifikasi: ukuran byte + SHA-256 kedua installer
# ---------------------------------------------------------------------------
Write-Host ""
Write-Host "===================== RINGKASAN BUILD ====================="

$summary = @()
foreach ($entry in @(
        @{ Label = "Player"; Path = (Join-Path $playerOutDir $playerInstallerName) },
        @{ Label = "Developer"; Path = (Join-Path $devOutDir $devInstallerName) }
    )) {
    if (-not (Test-Path $entry.Path)) {
        Write-Host "[$($entry.Label)] LEWATI (tidak dibangun): $($entry.Path)"
        continue
    }
    $item = Get-Item $entry.Path
    $hash = (Get-FileHash $entry.Path -Algorithm SHA256).Hash
    $summary += [pscustomobject]@{
        Varian = $entry.Label
        File   = $item.Name
        Bytes  = $item.Length
        MB     = [math]::Round($item.Length / 1MB, 2)
        SHA256 = $hash
        Lokasi = $entry.Path
    }
}

if ($summary.Count -gt 0) {
    $summary | Format-Table -AutoSize | Out-String | Write-Host
    if (-not (Test-Path $devOutDir)) {
        New-Item -ItemType Directory -Path $devOutDir -Force | Out-Null
    }
    $summary | ConvertTo-Json -Depth 3 | Set-Content -Path (Join-Path $devOutDir "build-summary.json") -Encoding UTF8
}

Write-Host "[BUILD] Selesai."
