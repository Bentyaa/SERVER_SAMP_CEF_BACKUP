# Diagnosis kenapa plugin mysql gagal dimuat di open.mp v1.6.7
$ErrorActionPreference = "Stop"

Write-Host "=== 1. Konteks log uji validate (sekitar 'Could not load plugin') ==="
$log = Get-Content "D:\SERVER_SAMP_CEF\tools\deploy_linux\_validate\out.log" -ErrorAction SilentlyContinue
for ($i = 0; $i -lt $log.Count; $i++) {
    if ($log[$i] -match "Loading plugin|Could not load plugin") {
        $s = [Math]::Max(0, $i - 3); $e = [Math]::Min($log.Count - 1, $i + 3)
        for ($k = $s; $k -le $e; $k++) { Write-Host ("  L" + ($k + 1) + ": " + $log[$k].Trim()) }
        Write-Host ""
    }
}

Write-Host "=== 2. Log server lokal (server/log.txt) - apakah mysql pernah load? ==="
$localLog = "D:\SERVER_SAMP_CEF\server\log.txt"
if (Test-Path $localLog) {
    $ll = Get-Content $localLog
    Write-Host ("  Baris: " + $ll.Count)
    $ll | Where-Object { $_ -match "(?i)mysql|plugin" } | Select-Object -First 25 | ForEach-Object { Write-Host ("  " + $_.Trim()) }
}
else {
    Write-Host "  (tidak ada server/log.txt)"
}

Write-Host ""
Write-Host "=== 3. Uji terisolasi: HANYA mysql.dll, tanpa plugin lain ==="
$sandbox = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_mysqltest"
if (Test-Path $sandbox) { Remove-Item $sandbox -Recurse -Force }
foreach ($d in @("components", "plugins", "gamemodes", "scriptfiles")) {
    New-Item -ItemType Directory -Force -Path (Join-Path $sandbox $d) | Out-Null
}
Copy-Item "D:\SERVER_SAMP_CEF\server\omp-server.exe" (Join-Path $sandbox "omp-server.exe") -Force
Copy-Item "D:\SERVER_SAMP_CEF\server\libmariadb.dll" (Join-Path $sandbox "libmariadb.dll") -Force
Get-ChildItem "D:\SERVER_SAMP_CEF\server\components" -File -Filter *.dll |
ForEach-Object { Copy-Item $_.FullName (Join-Path $sandbox "components\$($_.Name)") -Force }
Copy-Item "D:\SERVER_SAMP_CEF\server\plugins\mysql.dll" (Join-Path $sandbox "plugins\mysql.dll") -Force
Copy-Item "D:\SERVER_SAMP_CEF\server\gamemodes\main.amx" (Join-Path $sandbox "gamemodes\main.amx") -Force

$cfg = @'
{
    "announce": false,
    "name": "mysqltest",
    "network": { "port": 17790 },
    "pawn": {
        "main_scripts": [ "main 1" ],
        "side_scripts": [],
        "legacy_plugins": [ "mysql" ]
    }
}
'@
Set-Content -Path (Join-Path $sandbox "config.json") -Value $cfg -Encoding UTF8

$p = Start-Process -FilePath (Join-Path $sandbox "omp-server.exe") -WorkingDirectory $sandbox `
    -RedirectStandardOutput (Join-Path $sandbox "out.log") -RedirectStandardError (Join-Path $sandbox "err.log") `
    -PassThru -NoNewWindow
Start-Sleep -Seconds 8
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
Start-Sleep -Milliseconds 400

Write-Host "  --- STDOUT (filter plugin/mysql) ---"
Get-Content (Join-Path $sandbox "out.log") -ErrorAction SilentlyContinue |
Where-Object { $_ -match "(?i)plugin|mysql" } | Select-Object -First 20 | ForEach-Object { Write-Host ("  " + $_.Trim()) }
Write-Host "  --- STDERR ---"
Get-Content (Join-Path $sandbox "err.log") -ErrorAction SilentlyContinue |
Select-Object -First 12 | ForEach-Object { Write-Host ("  " + $_.Trim()) }

Write-Host ""
Write-Host "=== 4. Info file mysql.dll (versi/build) ==="
$mi = Get-Item "D:\SERVER_SAMP_CEF\server\plugins\mysql.dll"
Write-Host ("  Ukuran : " + $mi.Length + " B")
Write-Host ("  SHA256 : " + (Get-FileHash $mi.FullName -Algorithm SHA256).Hash)
Write-Host ("  Tanggal: " + $mi.LastWriteTime)
$mb = [System.IO.File]::ReadAllBytes($mi.FullName)
$mt = [System.Text.Encoding]::ASCII.GetString($mb)
[regex]::Matches($mt, "plugin\.mysql[ -][\x20-\x7E]{0,40}") | ForEach-Object { $_.Value } | Sort-Object -Unique | Select-Object -First 6 |
ForEach-Object { Write-Host ("  " + $_) }
