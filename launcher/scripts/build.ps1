param(
    [switch]$Release,
    [switch]$TestOnly
)

$ErrorActionPreference = "Stop"
$launcherRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$tauriDir = Join-Path $launcherRoot "src-tauri"

# Prioritaskan WinLibs MinGW-w64 jika LLVM-MinGW juga ada di PATH
$winlibs = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*" -Directory -ErrorAction SilentlyContinue |
    ForEach-Object { Join-Path $_.FullName "mingw64\bin" } |
    Where-Object { Test-Path $_ } |
    Select-Object -First 1

if ($winlibs) {
    $env:PATH = "$winlibs;$env:PATH"
    Write-Host "[LAUNCHER BUILD] Menggunakan MinGW-w64 WinLibs: $winlibs"
}

if (-not (Test-Path (Join-Path $tauriDir "icons\icon.ico"))) {
    node (Join-Path $launcherRoot "scripts\gen-icons.mjs")
}

Push-Location $tauriDir
try {
    if ($TestOnly) {
        cargo test -- --nocapture
    } elseif ($Release) {
        cargo build --release
    } else {
        cargo test -- --nocapture
        if ($LASTEXITCODE -ne 0) { throw "cargo test gagal" }
        cargo build
    }
    if ($LASTEXITCODE -ne 0) { throw "cargo gagal dengan exit code $LASTEXITCODE" }
} finally {
    Pop-Location
}
