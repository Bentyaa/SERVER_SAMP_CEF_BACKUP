# Unduh Pawn.CMD 3.4.0-omp Linux resmi (versi yang cocok dengan Pawn.CMD.inc lokal v3.4.0)
$ErrorActionPreference = "Stop"
$dl = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_dl"
New-Item -ItemType Directory -Force -Path $dl | Out-Null

$tgz = Join-Path $dl "pawncmd-3.4.0-omp-linux.tar.gz"
if (-not (Test-Path $tgz)) {
    Write-Host "[DL] Pawn.CMD 3.4.0-omp Linux ..."
    Invoke-WebRequest -Uri "https://github.com/katursis/Pawn.CMD/releases/download/3.4.0-omp/pawncmd-3.4.0-omp-linux.tar.gz" -OutFile $tgz -UseBasicParsing -TimeoutSec 300
}
Write-Host ("  Ukuran: " + [math]::Round((Get-Item $tgz).Length / 1KB, 1) + " KB")

$out = Join-Path $dl "pawncmd_omp"
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force -Path $out | Out-Null
& tar -xzf $tgz -C $out
if ($LASTEXITCODE -ne 0) { throw "Ekstrak pawncmd gagal" }

Write-Host ""
Write-Host "=== Isi paket pawncmd Linux ==="
Get-ChildItem $out -Recurse -File | ForEach-Object {
    Write-Host ("  " + $_.FullName.Replace($out, "") + "  (" + $_.Length + " B)")
}

Write-Host ""
Write-Host "=== Deteksi entry-point tiap .so ==="
Get-ChildItem $out -Recurse -File -Filter *.so | ForEach-Object {
    $b = [System.IO.File]::ReadAllBytes($_.FullName)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    $isElf = ($b[0] -eq 0x7f -and $b[1] -eq 0x45 -and $b[2] -eq 0x4c -and $b[3] -eq 0x46)
    $class = if ($isElf -and $b[4] -eq 1) { "ELF32" } else { "?" }
    $machine = if ($isElf) { [BitConverter]::ToUInt16($b[18..19], 0) } else { 0 }
    Write-Host ("  " + $_.Name + "  " + $class + " machine=" + $machine + "  " + $_.Length + " B")
    foreach ($k in @("ComponentEntryPoint", "amx_Register", "Supports", "pawncmd_version")) {
        Write-Host ("      " + $k.PadRight(22) + $(if ($t.Contains($k)) { "ADA" } else { "-" }))
    }
    Write-Host ("      SHA256: " + (Get-FileHash $_.FullName -Algorithm SHA256).Hash)
}
