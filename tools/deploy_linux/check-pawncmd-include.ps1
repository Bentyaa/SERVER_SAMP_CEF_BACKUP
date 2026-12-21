# Verifikasi kecocokan Pawn.CMD.inc (rilis omp) vs include lokal server/include
$ErrorActionPreference = "Stop"

$local = "D:\SERVER_SAMP_CEF\server\include\Pawn.CMD.inc"
$dl = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_dl\pawncmd_omp\Pawn.CMD.inc"

Write-Host "=== Ukuran ==="
foreach ($f in @($local, $dl)) {
    if (Test-Path $f) { Write-Host ("  " + (Split-Path (Split-Path $f -Parent) -Leaf) + "\" + (Split-Path $f -Leaf) + "  " + (Get-Item $f).Length + " B") }
}

Write-Host ""
Write-Host "=== Versi yang dideklarasikan ==="
foreach ($f in @($local, $dl)) {
    Write-Host ("  " + (Split-Path $f -Leaf) + " (" + (Split-Path (Split-Path $f -Parent) -Leaf) + "):")
    Select-String -Path $f -Pattern "PAWNCMD_VERSION|PAWNCMD_INCLUDE_VERSION" |
    Select-Object -First 3 | ForEach-Object { Write-Host ("      " + $_.Line.Trim()) }
}

Write-Host ""
Write-Host "=== Perbandingan baris (Difference) ==="
$a = Get-Content $local
$b = Get-Content $dl
$diff = Compare-Object $a $b
if ($diff) {
    Write-Host ("  Total perbedaan baris: " + $diff.Count)
    $diff | Select-Object -First 25 | ForEach-Object {
        Write-Host ("    " + $_.SideIndicator + " " + $_.InputObject.Trim())
    }
}
else {
    Write-Host "  IDENTIK"
}
