param(
    [switch]$SkipTests,
    [switch]$OnlyTest
)

$ErrorActionPreference = "Stop"
$launcherRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$tauriDir = Join-Path $launcherRoot "src-tauri"

# --- Prioritaskan MinGW-w64 GCC asli (WinLibs) sebelum LLVM-MinGW ------------
# LLVM-MinGW memakai clang/lld sebagai "gcc" sehingga tidak membawa libgcc.a /
# libgcc_eh.a -> error linking "unable to find library -lgcc / -lgcc_eh".
$winlibs = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*" -Directory -ErrorAction SilentlyContinue |
ForEach-Object { Join-Path $_.FullName "mingw64\bin" } |
Where-Object { Test-Path (Join-Path $_ "x86_64-w64-mingw32-gcc.exe") } |
Select-Object -First 1

if (-not $winlibs) {
    throw "MinGW-w64 (WinLibs) tidak ditemukan. Pasang paket BrechtSanders.WinLibs lewat winget."
}

$env:PATH = "$winlibs;$env:PATH"
Write-Host "[NSIS BUILD] MinGW-w64 WinLibs diprioritaskan: $winlibs"
Write-Host "[NSIS BUILD] Linker: $((Get-Command x86_64-w64-mingw32-gcc).Source)"

if (-not (Test-Path (Join-Path $tauriDir "icons\icon.ico"))) {
    node (Join-Path $launcherRoot "scripts\gen-icons.mjs")
}

Push-Location $tauriDir
try {
    if (-not $SkipTests) {
        Write-Host "[NSIS BUILD] Menjalankan cargo test..."
        cargo test -- --nocapture
        if ($LASTEXITCODE -ne 0) { throw "cargo test gagal (exit $LASTEXITCODE)" }
    }
}
finally {
    Pop-Location
}

if ($OnlyTest) {
    Write-Host "[NSIS BUILD] Selesai (mode OnlyTest)."
    exit 0
}

Push-Location $launcherRoot
try {
    Write-Host "[NSIS BUILD] Menjalankan npm run tauri build..."
    npm run tauri build
    if ($LASTEXITCODE -ne 0) { throw "tauri build gagal (exit $LASTEXITCODE)" }
}
finally {
    Pop-Location
}

$nsisDir = Join-Path $tauriDir "target\release\bundle\nsis"
if (Test-Path $nsisDir) {
    Get-ChildItem $nsisDir -Filter "*.exe" | ForEach-Object {
        Write-Host "[NSIS BUILD] Installer jadi: $($_.FullName) ($([math]::Round($_.Length/1MB,2)) MB)"
    }
}
else {
    Write-Host "[NSIS BUILD] PERINGATAN: folder NSIS tidak ditemukan: $nsisDir"
}
