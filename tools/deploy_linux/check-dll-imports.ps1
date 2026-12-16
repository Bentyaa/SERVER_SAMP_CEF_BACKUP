# Konfirmasi: kegagalan load mysql.dll di sandbox = masalah dependency DLL Windows,
# BUKAN format plugin. Cek import table mysql.dll vs isi sandbox.
$ErrorActionPreference = "Stop"

$winlibs = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*" -Directory -ErrorAction SilentlyContinue |
ForEach-Object { Join-Path $_.FullName "mingw64\bin" } | Where-Object { Test-Path $_ } | Select-Object -First 1
$objdump = if ($winlibs) { Join-Path $winlibs "objdump.exe" } else { "objdump" }

Write-Host "=== 1. Import table server/plugins/mysql.dll ==="
if (Test-Path $objdump) {
    $out = & $objdump -p "D:\SERVER_SAMP_CEF\server\plugins\mysql.dll" 2>&1
    $out | Select-String -Pattern "DLL Name:" | ForEach-Object { Write-Host ("   " + $_.Line.Trim()) }
}
else {
    Write-Host "   (objdump tidak tersedia)"
    $t = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes("D:\SERVER_SAMP_CEF\server\plugins\mysql.dll"))
    [regex]::Matches($t, "[A-Za-z0-9_\.\-]+\.dll") | ForEach-Object { $_.Value } | Sort-Object -Unique | ForEach-Object { Write-Host ("   " + $_) }
}

Write-Host ""
Write-Host "=== 2. DLL yang ada di folder server/ (lokasi load normal) ==="
Get-ChildItem "D:\SERVER_SAMP_CEF\server" -File -Filter *.dll | ForEach-Object { Write-Host ("   " + $_.Name + "  " + $_.Length + " B") }

Write-Host ""
Write-Host "=== 3. DLL yang ada di sandbox uji ==="
Get-ChildItem "D:\SERVER_SAMP_CEF\tools\deploy_linux\_mysqltest" -File -Filter *.dll -ErrorAction SilentlyContinue |
ForEach-Object { Write-Host ("   " + $_.Name + "  " + $_.Length + " B") }

Write-Host ""
Write-Host "=== 4. Import table libmariadb.dll (yang kita salin) ==="
if (Test-Path $objdump) {
    $out2 = & $objdump -p "D:\SERVER_SAMP_CEF\server\libmariadb.dll" 2>&1
    $out2 | Select-String -Pattern "DLL Name:" | ForEach-Object { Write-Host ("   " + $_.Line.Trim()) }
}

Write-Host ""
Write-Host "=== 5. Uji ulang: salin libmariadb.dll + jalankan ulang sandbox mysql ==="
$sandbox = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_mysqltest"
Copy-Item "D:\SERVER_SAMP_CEF\server\libmariadb.dll" (Join-Path $sandbox "libmariadb.dll") -Force
$p = Start-Process -FilePath (Join-Path $sandbox "omp-server.exe") -WorkingDirectory $sandbox `
    -RedirectStandardOutput (Join-Path $sandbox "out2.log") -RedirectStandardError (Join-Path $sandbox "err2.log") `
    -PassThru -NoNewWindow
Start-Sleep -Seconds 7
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
Get-Content (Join-Path $sandbox "out2.log") -ErrorAction SilentlyContinue |
Where-Object { $_ -match "(?i)Loading plugin|mysql|Could not load" } | Select-Object -First 12 |
ForEach-Object { Write-Host ("   " + $_.Trim()) }
