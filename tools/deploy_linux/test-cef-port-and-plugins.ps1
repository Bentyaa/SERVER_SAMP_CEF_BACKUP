# Uji empiris #2 (sandbox terisolasi):
#  A) Tentukan PASTI port CEF: apakah network.port+2 atau kunci "cef.port"?
#     -> config TANPA "cef.port", network.port = 17777. CEF harus start di 17779.
#  B) Verifikasi plugin legacy dimuat dari folder plugins/ saat didaftarkan di pawn.legacy_plugins
#  C) Cek apakah main.pwn benar-benar memakai native Pawn.CMD
$ErrorActionPreference = "Stop"

$sandbox = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_cfgtest2"
if (Test-Path $sandbox) { Remove-Item $sandbox -Recurse -Force }
foreach ($d in @("components", "plugins", "gamemodes", "filterscripts", "scriptfiles", "scriptfiles\cef\rp_ui")) {
    New-Item -ItemType Directory -Force -Path (Join-Path $sandbox $d) | Out-Null
}
Copy-Item "D:\SERVER_SAMP_CEF\server\omp-server.exe" (Join-Path $sandbox "omp-server.exe") -Force
Get-ChildItem "D:\SERVER_SAMP_CEF\server\components" -File -Filter *.dll |
ForEach-Object { Copy-Item $_.FullName (Join-Path $sandbox "components\$($_.Name)") -Force }
Get-ChildItem "D:\SERVER_SAMP_CEF\server\plugins" -File -Filter *.dll |
ForEach-Object { Copy-Item $_.FullName (Join-Path $sandbox "plugins\$($_.Name)") -Force }
Copy-Item "D:\SERVER_SAMP_CEF\server\gamemodes\main.amx" (Join-Path $sandbox "gamemodes\main.amx") -Force
Copy-Item "D:\SERVER_SAMP_CEF\server\filterscripts\mapping.amx" (Join-Path $sandbox "filterscripts\mapping.amx") -Force
Copy-Item "D:\SERVER_SAMP_CEF\server\filterscripts\ferris_wheels.amx" (Join-Path $sandbox "filterscripts\ferris_wheels.amx") -Force

# --- Config tanpa "cef.port" (uji apakah CEF = network.port + 2) ---
$cfg = @'
{
    "announce": false,
    "name": "cfgtest-B",
    "network": { "port": 17777 },
    "cef": {
        "debug": false,
        "master_resource_key": "00000000000000000000000000000000",
        "resources_loader_mode": "cef",
        "resources_loader_dialog_id": 32700
    },
    "pawn": {
        "main_scripts": [ "main 1" ],
        "side_scripts": [ "filterscripts/mapping", "filterscripts/ferris_wheels" ],
        "legacy_plugins": [ "crashdetect", "mysql", "samp_bcrypt", "streamer" ]
    }
}
'@
Set-Content -Path (Join-Path $sandbox "config.json") -Value $cfg -Encoding UTF8

Write-Host "=== Menjalankan omp-server.exe (network.port=17777, TANPA cef.port) ==="
$p = Start-Process -FilePath (Join-Path $sandbox "omp-server.exe") -WorkingDirectory $sandbox `
    -RedirectStandardOutput (Join-Path $sandbox "out.log") -RedirectStandardError (Join-Path $sandbox "err.log") `
    -PassThru -NoNewWindow
Start-Sleep -Seconds 8
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
Start-Sleep -Milliseconds 500

$log = Get-Content (Join-Path $sandbox "out.log")
Write-Host ""
Write-Host "=== Baris kunci ==="
$log | Where-Object { $_ -match '(?i)(CEF|port|plugin|loaded component \(|Loaded \d+ component)' } | Select-Object -First 40

Write-Host ""
Write-Host "=== ERRORS (menyaring 'not registered') ==="
$err = Get-Content (Join-Path $sandbox "err.log") -ErrorAction SilentlyContinue
$notReg = $err | Where-Object { $_ -match 'not registered' }
if ($notReg) {
    Write-Host ("  TOTAL 'not registered': " + $notReg.Count)
    $notReg | Select-Object -First 12
}
else {
    Write-Host "  TIDAK ADA native yang belum terdaftar."
}
$other = $err | Where-Object { $_ -notmatch 'not registered' } | Select-Object -First 15
if ($other) { Write-Host ""; Write-Host "--- error lain ---"; $other }

Write-Host ""
Write-Host "=== C. Apakah main.pwn / mapping.pwn memakai native Pawn.CMD? ==="
foreach ($f in @("D:\SERVER_SAMP_CEF\server\gamemodes\main.pwn", "D:\SERVER_SAMP_CEF\server\filterscripts\mapping.pwn", "D:\SERVER_SAMP_CEF\server\filterscripts\ferris_wheels.pwn")) {
    $hits = Select-String -Path $f -Pattern "Pawn\.CMD|PawnCMD|pawncmd" -ErrorAction SilentlyContinue
    Write-Host ("  " + (Split-Path $f -Leaf) + " -> " + $(if ($hits) { $hits.Count + " rujukan" } else { "TIDAK ADA rujukan Pawn.CMD" }))
}
Write-Host ""
Write-Host "=== components/pawncmd.cfg ==="
Get-Content "D:\SERVER_SAMP_CEF\server\components\pawncmd.cfg" -ErrorAction SilentlyContinue
