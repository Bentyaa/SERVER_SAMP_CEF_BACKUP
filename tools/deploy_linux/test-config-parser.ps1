# Uji empiris parser config.json open.mp v1.6.7:
#   1) Apakah komentar // dan /* */ diizinkan?
#   2) Apakah kunci asing (cef.port, database.*) menyebabkan fatal error?
# Dijalankan di sandbox terisolasi (tidak menyentuh server/ asli).
$ErrorActionPreference = "Stop"

$sandbox = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_cfgtest"
if (Test-Path $sandbox) { Remove-Item $sandbox -Recurse -Force }
New-Item -ItemType Directory -Force -Path $sandbox | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $sandbox "components") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $sandbox "plugins") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $sandbox "gamemodes") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $sandbox "scriptfiles") | Out-Null

Copy-Item "D:\SERVER_SAMP_CEF\server\omp-server.exe" (Join-Path $sandbox "omp-server.exe") -Force
Get-ChildItem "D:\SERVER_SAMP_CEF\server\components" -File -Filter *.dll |
ForEach-Object { Copy-Item $_.FullName (Join-Path $sandbox "components\$($_.Name)") -Force }

# Pakai main.amx yang SUDAH ter-compile (tanpa editasi) supaya tidak perlu compiler.
Copy-Item "D:\SERVER_SAMP_CEF\server\gamemodes\main.amx" (Join-Path $sandbox "gamemodes\test.amx") -Force

# --- Kasus A: komentar + kunci asing ---
$cfgA = @'
{
    // komentar garis tunggal
    /* komentar blok */
    "announce": false,
    "name": "cfgtest-A",
    "network": { "port": 17777 },
    "cef": {
        "debug": false,
        "master_resource_key": "00000000000000000000000000000000",
        "resources_loader_mode": "cef",
        "resources_loader_dialog_id": 32700,
        "port": 17779
    },
    "database": {
        "host": "127.0.0.1",
        "user": "u",
        "pass": "p",
        "name": "d"
    },
    "pawn": {
        "main_scripts": [ "test 1" ],
        "side_scripts": [],
        "legacy_plugins": []
    }
}
'@
Set-Content -Path (Join-Path $sandbox "config.json") -Value $cfgA -Encoding UTF8

Write-Host "=== Menjalankan omp-server.exe dengan config ber-komentar & kunci asing ==="
$p = Start-Process -FilePath (Join-Path $sandbox "omp-server.exe") -WorkingDirectory $sandbox `
    -RedirectStandardOutput (Join-Path $sandbox "out.log") -RedirectStandardError (Join-Path $sandbox "err.log") `
    -PassThru -NoNewWindow
Start-Sleep -Seconds 6
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
Start-Sleep -Milliseconds 500

Write-Host "--- STDOUT ---"
if (Test-Path (Join-Path $sandbox "out.log")) { Get-Content (Join-Path $sandbox "out.log") | Select-Object -First 40 }
Write-Host "--- STDERR ---"
if (Test-Path (Join-Path $sandbox "err.log")) { Get-Content (Join-Path $sandbox "err.log") | Select-Object -First 25 }
Write-Host ""
Write-Host ("ExitCode: " + $p.ExitCode)
