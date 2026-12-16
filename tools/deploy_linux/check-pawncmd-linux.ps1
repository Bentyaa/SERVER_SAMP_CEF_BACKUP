# Cari build resmi Pawn.CMD Linux (komponen open.mp) sebagai alternatif pawncmd.so
$ErrorActionPreference = "Stop"

Write-Host "=== Releases katursis/Pawn.CMD ==="
try {
    $r = Invoke-WebRequest -Uri "https://api.github.com/repos/katursis/Pawn.CMD/releases" -UseBasicParsing -TimeoutSec 40
    $j = $r.Content | ConvertFrom-Json
    if (-not $j -or $j.Count -eq 0) { Write-Host "  (tidak ada release)" }
    foreach ($rel in $j) {
        Write-Host ("  REL: " + $rel.tag_name)
        foreach ($a in $rel.assets) { Write-Host ("     ASSET: " + $a.name + "  ->  " + $a.browser_download_url) }
    }
}
catch {
    Write-Host ("  ERROR: " + $_.Exception.Message)
}

Write-Host ""
Write-Host "=== Tags & isi branch omp (cek file .so / CMake) ==="
try {
    $r = Invoke-WebRequest -Uri "https://api.github.com/repos/katursis/Pawn.CMD/git/trees/omp?recursive=1" -UseBasicParsing -TimeoutSec 40
    $j = $r.Content | ConvertFrom-Json
    $j.tree | Where-Object { $_.path -match "(?i)\.so$|CMake|Makefile|\.linux|plugin" } |
    Select-Object -First 25 | ForEach-Object { Write-Host ("  " + $_.path) }
}
catch {
    Write-Host ("  ERROR: " + $_.Exception.Message)
}

Write-Host ""
Write-Host "=== Ringkasan pawncmd.so yang dipakai paket ini ==="
$so = "D:\SERVER_SAMP_CEF\deploy_linux\plugins\pawncmd.so"
if (Test-Path $so) {
    $b = [System.IO.File]::ReadAllBytes($so)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    Write-Host ("  File  : " + $so + "  (" + $b.Length + " B)")
    Write-Host ("  SHA256: " + (Get-FileHash $so -Algorithm SHA256).Hash)
    foreach ($k in @("ComponentEntryPoint", "amx_Register", "Supports", "pawncmd_version", "Pawn.CMD")) {
        Write-Host ("  {0,-22} -> {1}" -f $k, $(if ($t.Contains($k)) { "ADA" } else { "-" }))
    }
    # Cari string versi
    $m = [regex]::Matches($t, "Pawn\.CMD[ -]?[0-9]+\.[0-9]+(\.[0-9]+)?") | ForEach-Object { $_.Value } | Sort-Object -Unique
    Write-Host ("  Versi terdeteksi : " + ($m -join ", "))
}
else {
    Write-Host "  (belum ada di paket)"
}
