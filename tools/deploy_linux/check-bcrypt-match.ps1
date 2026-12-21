# Cek kecocokan include vs biner samp_bcrypt (WAJIB cocok agar native terdaftar)
$ErrorActionPreference = "Stop"

function Get-Strings([string]$Path, [int]$Min = 4) {
    $b = [System.IO.File]::ReadAllBytes($Path)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    foreach ($m in [regex]::Matches($t, "[\x20-\x7E]{$Min,120}")) { $m.Value }
}

$localInc = "D:\SERVER_SAMP_CEF\server\include\samp_bcrypt.inc"
$dlInc = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_dl\bcrypt\includes\samp_bcrypt.inc"
$dlSo = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_dl\bcrypt\plugins\samp_bcrypt.so"
$localDll = "D:\SERVER_SAMP_CEF\server\plugins\samp_bcrypt.dll"

Write-Host "=== A. Native yang dideklarasikan di include LOKAL (server/include) ==="
Select-String -Path $localInc -Pattern "^\s*native" | ForEach-Object { Write-Host ("  " + $_.Line.Trim()) }

Write-Host ""
Write-Host "=== B. Native yang dideklarasikan di include UNDUHAN (0.4.2) ==="
if (Test-Path $dlInc) {
    Select-String -Path $dlInc -Pattern "^\s*native" | ForEach-Object { Write-Host ("  " + $_.Line.Trim()) }
}

Write-Host ""
Write-Host "=== C. Perbedaan kedua include ==="
$a = Get-Content $localInc
$b = Get-Content $dlInc
$diff = Compare-Object $a $b
if ($diff) {
    $diff | Select-Object -First 30 | ForEach-Object {
        Write-Host ("  " + $_.SideIndicator + " " + $_.InputObject.Trim())
    }
}
else { Write-Host "  IDENTIK" }

Write-Host ""
Write-Host "=== D. Ukuran ==="
foreach ($f in @($localInc, $dlInc, $dlSo, $localDll)) {
    if (Test-Path $f) { Write-Host ("  " + (Split-Path $f -Leaf) + " (" + (Split-Path (Split-Path $f -Parent) -Leaf) + ")  " + (Get-Item $f).Length + " B") }
}

Write-Host ""
Write-Host "=== E. Simbol/nama bcrypt di biner Linux .so ==="
if (Test-Path $dlSo) {
    Get-Strings $dlSo | Where-Object { $_ -match '(?i)bcrypt' } | Sort-Object -Unique | Select-Object -First 25 | ForEach-Object { Write-Host ("  " + $_) }
}

Write-Host ""
Write-Host "=== F. Indikator entry-point plugin di .so Linux ==="
if (Test-Path $dlSo) {
    $s = Get-Strings $dlSo
    foreach ($k in @("amx_Register", "Supports", "PLUGIN_CALL", "samp_bcrypt", "Unload", "Load")) {
        Write-Host ("  {0,-16} -> {1}" -f $k, $(if ($s -contains $k -or ($s | Where-Object { $_ -like "*$k*" })) { "ADA" } else { "-" }))
    }
}

Write-Host ""
Write-Host "=== G. Indikator entry-point di .dll Windows lokal ==="
if (Test-Path $localDll) {
    $s = Get-Strings $localDll
    foreach ($k in @("amx_Register", "Supports", "PLUGIN_CALL", "bcrypt_hash", "bcrypt_verify")) {
        Write-Host ("  {0,-16} -> {1}" -f $k, $(if ($s | Where-Object { $_ -like "*$k*" }) { "ADA" } else { "-" }))
    }
}
