# Unduh paket open.mp Linux x86 resmi v1.6.7.3218 & ekstrak daftar komponen (sementara)
$ErrorActionPreference = "Stop"
$tmp = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux"
New-Item -ItemType Directory -Force -Path $tmp | Out-Null

$url = "https://github.com/openmultiplayer/open.mp/releases/download/v1.6.7.3218/open.mp-linux-x86.tar.gz"
$tgz = Join-Path $tmp "open.mp-linux-x86.tar.gz"

if (-not (Test-Path $tgz)) {
    Write-Host "[DL] Mengunduh open.mp-linux-x86.tar.gz ..."
    Invoke-WebRequest -Uri $url -OutFile $tgz -UseBasicParsing -TimeoutSec 600
}
Write-Host ("[DL] Ukuran: " + [math]::Round((Get-Item $tgz).Length / 1MB, 2) + " MB")

$extract = Join-Path $tmp "extract"
New-Item -ItemType Directory -Force -Path $extract | Out-Null

Write-Host "[EX] Mengekstrak (tar) ..."
& tar -xzf $tgz -C $extract
if ($LASTEXITCODE -ne 0) { throw "Ekstrak tar gagal (exit $LASTEXITCODE)" }

Write-Host ""
Write-Host "=== Struktur tingkat atas ==="
Get-ChildItem $extract -Directory | ForEach-Object { Write-Output ("  DIR  " + $_.Name) }
Get-ChildItem $extract -File | ForEach-Object { Write-Output ("  FILE " + $_.Name + "  (" + [math]::Round($_.Length / 1MB, 2) + " MB)") }

Write-Host ""
Write-Output "=== components/ ==="
$comp = Get-ChildItem $extract -Recurse -Directory -Filter "components" | Select-Object -First 1
if ($comp) {
    Get-ChildItem $comp.FullName -File | ForEach-Object { Write-Output ("  " + $_.Name + "  (" + $_.Length + " B)") }
}

Write-Host ""
Write-Output "=== plugins/ ==="
$plug = Get-ChildItem $extract -Recurse -Directory -Filter "plugins" | Select-Object -First 1
if ($plug) {
    Get-ChildItem $plug.FullName -File | ForEach-Object { Write-Output ("  " + $_.Name + "  (" + $_.Length + " B)") }
}
else { Write-Output "  (tidak ada folder plugins)" }

Write-Host ""
Write-Output "=== config.json bawaan open.mp (jika ada) ==="
$cfg = Get-ChildItem $extract -Recurse -File -Filter "config.json" | Select-Object -First 1
if ($cfg) {
    Write-Output ("  FILE: " + $cfg.FullName)
    Get-Content $cfg.FullName | Select-Object -First 200 | ForEach-Object { Write-Output ("    " + $_) }
}
else { Write-Output "  (tidak ada)" }
