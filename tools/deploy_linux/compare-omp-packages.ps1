# Bandingkan paket open.mp Linux resmi vs paket Windows resmi vs folder server/ lokal
$ErrorActionPreference = "Stop"
$tmp = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux"
New-Item -ItemType Directory -Force -Path $tmp | Out-Null

Write-Host "=== 1. Pohon lengkap paket Linux resmi (tanpa components/) ==="
$extract = Join-Path $tmp "extract"
Get-ChildItem $extract -Recurse | Where-Object {
    $_.FullName -notlike "*\components\*" -and $_.FullName -notlike "*\gamemodes\*" -and $_.FullName -notlike "*\filterscripts\*"
} | ForEach-Object {
    $rel = $_.FullName.Replace($extract, "")
    if ($_.PSIsContainer) { Write-Output ("  DIR   " + $rel) }
    else { Write-Output ("  FILE  " + $rel + "   (" + [math]::Round($_.Length / 1KB, 1) + " KB)") }
}

Write-Host ""
Write-Host "=== 2. Unduh paket Windows resmi v1.6.7.3218 untuk pembanding ==="
$zip = Join-Path $tmp "open.mp-win-x86.zip"
if (-not (Test-Path $zip)) {
    Invoke-WebRequest -Uri "https://github.com/openmultiplayer/open.mp/releases/download/v1.6.7.3218/open.mp-win-x86.zip" -OutFile $zip -UseBasicParsing -TimeoutSec 600
}
$winExtract = Join-Path $tmp "win"
if (Test-Path $winExtract) { Remove-Item $winExtract -Recurse -Force }
Expand-Archive -Path $zip -DestinationPath $winExtract -Force

Write-Host ""
Write-Host "=== 3. Root paket Windows resmi ==="
Get-ChildItem $winExtract -Recurse -Depth 1 | ForEach-Object {
    $rel = $_.FullName.Replace($winExtract, "")
    if ($_.PSIsContainer) { Write-Output ("  DIR   " + $rel) }
    else { Write-Output ("  FILE  " + $rel + "   (" + [math]::Round($_.Length / 1KB, 1) + " KB)") }
}

Write-Host ""
Write-Host "=== 4. Komponen Windows resmi vs folder server/components lokal ==="
$winComp = Get-ChildItem $winExtract -Recurse -Directory -Filter "components" | Select-Object -First 1
$winNames = @()
if ($winComp) {
    $winNames = Get-ChildItem $winComp.FullName -File | ForEach-Object { $_.Name }
    Write-Host "  Komponen resmi Windows:"
    $winNames | Sort-Object | ForEach-Object { Write-Output ("    " + $_) }
}
$localComp = "D:\SERVER_SAMP_CEF\server\components"
$localNames = @()
if (Test-Path $localComp) {
    $localNames = Get-ChildItem $localComp -File | ForEach-Object { $_.Name }
    Write-Host ""
    Write-Host "  Komponen LOKAL (server/components):"
    $localNames | Sort-Object | ForEach-Object { Write-Output ("    " + $_) }
}
Write-Host ""
Write-Host "  HANYA DI RESMI (tidak ada di lokal):"
($winNames | Where-Object { $localNames -notcontains $_ }) | Sort-Object | ForEach-Object { Write-Output ("    - " + $_) }
Write-Host "  HANYA DI LOKAL (tidak ada di resmi):"
($localNames | Where-Object { $winNames -notcontains $_ }) | Sort-Object | ForEach-Object { Write-Output ("    + " + $_) }
