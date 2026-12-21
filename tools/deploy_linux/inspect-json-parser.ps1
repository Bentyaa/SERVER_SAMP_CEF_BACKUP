# Cek parser config.json open.mp v1.6.7: dukungan komentar & unknown key
$ErrorActionPreference = "Stop"
$tag = "v1.6.7.3218"
$out = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_src"

Write-Host "=== Cari file config di Server/core ==="
$r = Invoke-WebRequest -Uri "https://api.github.com/repos/openmultiplayer/open.mp/git/trees/$tag`?recursive=1" -UseBasicParsing -TimeoutSec 60
$j = $r.Content | ConvertFrom-Json
$cands = $j.tree | Where-Object { $_.type -eq "blob" -and $_.path -match '(?i)config' -and $_.path -match '\.(cpp|hpp)$' }
foreach ($c in $cands) { Write-Host ("  " + $c.path) }

Write-Host ""
Write-Host "=== Ambil & grep parser utama ==="
$coreFiles = $cands | Where-Object { $_.path -match '(?i)Server/core' } | Select-Object -First 6
foreach ($c in $coreFiles) {
    $raw = "https://raw.githubusercontent.com/openmultiplayer/open.mp/$tag/$($c.path)"
    try { $content = (Invoke-WebRequest -Uri $raw -UseBasicParsing -TimeoutSec 40).Content } catch { continue }
    $dest = Join-Path $out ("core__" + ($c.path -replace '[\\/]', '__'))
    [System.IO.File]::WriteAllText($dest, $content)
    $lines = $content -split "`n"
    for ($i = 0; $i -lt $lines.Count; $i++) {
        if ($lines[$i] -match '(?i)(unsupported key|unknown key|comment|jsonc|allow_comment|parse error|failed to parse|invalid json)') {
            Write-Host ("--- " + $c.path + " L" + ($i + 1) + " ---")
            $s = [Math]::Max(0, $i - 6); $e = [Math]::Min($lines.Count - 1, $i + 6)
            for ($k = $s; $k -le $e; $k++) { Write-Host ("   " + $lines[$k].Trim()) }
            Write-Host ""
        }
    }
}
