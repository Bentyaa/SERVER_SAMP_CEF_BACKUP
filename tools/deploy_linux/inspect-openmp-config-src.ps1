# Verifikasi otoritatif: apakah open.mp v1.6.7 menolak kunci config.json yang tidak dikenal?
$ErrorActionPreference = "Stop"
$tag = "v1.6.7.3218"

Write-Host "=== Ambil tree repo openmultiplayer/open.mp @ $tag ==="
try {
    $r = Invoke-WebRequest -Uri "https://api.github.com/repos/openmultiplayer/open.mp/git/trees/$tag`?recursive=1" -UseBasicParsing -TimeoutSec 60
    $j = $r.Content | ConvertFrom-Json
    $cfgFiles = $j.tree | Where-Object {
        $_.type -eq "blob" -and $_.path -match '(?i)config' -and $_.path -match '\.(cpp|hpp|h|cc)$'
    }
    foreach ($f in $cfgFiles) { Write-Host ("  " + $f.path) }

    Write-Host ""
    Write-Host "=== Cari file yang handle unknown key / validasi ==="
    foreach ($f in $cfgFiles | Select-Object -First 12) {
        $raw = "https://raw.githubusercontent.com/openmultiplayer/open.mp/$tag/$($f.path)"
        try {
            $c = (Invoke-WebRequest -Uri $raw -UseBasicParsing -TimeoutSec 40).Content
        }
        catch { continue }
        if ($c -match '(?i)unsupported key|unknown key|not supported|invalid config|ignore') {
            Write-Host ("  --- " + $f.path + " ---")
            $lines = $c -split "`n"
            for ($i = 0; $i -lt $lines.Count; $i++) {
                if ($lines[$i] -match '(?i)unsupported key|unknown key|not supported|invalid config') {
                    $s = [Math]::Max(0, $i - 6)
                    $e = [Math]::Min($lines.Count - 1, $i + 6)
                    for ($k = $s; $k -le $e; $k++) { Write-Host ("      " + ($lines[$k].Trim())) }
                    Write-Host ""
                }
            }
        }
    }
}
catch {
    Write-Host ("ERROR: " + $_.Exception.Message)
}
