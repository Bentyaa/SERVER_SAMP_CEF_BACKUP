param(
    [switch]$Release,
    [switch]$TestOnly,
    [string]$TargetDir = ""
)

$ErrorActionPreference = "Stop"
$launcherRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$tauriDir = Join-Path $launcherRoot "src-tauri"
$binaryName = "kota-impian-rp-launcher.exe"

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

$targetArgs = @()
$effectiveTargetDir = Join-Path $tauriDir "target"
if (-not [string]::IsNullOrWhiteSpace($TargetDir)) {
    $targetArgs = @("--target-dir", $TargetDir)
    $effectiveTargetDir = $TargetDir
    Write-Host "[LAUNCHER BUILD] Menggunakan target dir terisolasi: $effectiveTargetDir"
}

Push-Location $tauriDir
try {
    if ($TestOnly) {
        cargo test @targetArgs -- --nocapture
    } elseif ($Release) {
        cargo build --release @targetArgs
        if ($LASTEXITCODE -eq 0) {
            Write-Host "[LAUNCHER BUILD] Binary siap: $(Join-Path $effectiveTargetDir "release\$binaryName")"
        }
    } else {
        cargo test @targetArgs -- --nocapture
        if ($LASTEXITCODE -ne 0) { throw "cargo test gagal" }
        cargo build @targetArgs
        if ($LASTEXITCODE -eq 0) {
            Write-Host "[LAUNCHER BUILD] Binary siap: $(Join-Path $effectiveTargetDir "debug\$binaryName")"
        }
    }
    if ($LASTEXITCODE -ne 0) { throw "cargo gagal dengan exit code $LASTEXITCODE" }
} finally {
    Pop-Location
}
