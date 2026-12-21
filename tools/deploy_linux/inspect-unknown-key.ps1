# Cek apakah omp-server menolak kunci config yang tidak dikenal
$ErrorActionPreference = "Stop"
$exe = "D:\SERVER_SAMP_CEF\server\omp-server.exe"
$bytes = [System.IO.File]::ReadAllBytes($exe)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)

Write-Host "=== Konteks di sekitar 'unsupported key' ==="
$idx = 0
$count = 0
while ((($idx = $text.IndexOf('unsupported key', $idx)) -ge 0) -and $count -lt 6) {
    $start = [Math]::Max(0, $idx - 220)
    $len = [Math]::Min(420, $text.Length - $start)
    $snip = $text.Substring($start, $len) -replace '[^\x20-\x7E]', '.'
    Write-Host ("  ..." + $snip + "...")
    Write-Host ""
    $idx += 14
    $count++
}

Write-Host "=== Huruf besar 'Unsupported' / 'Unknown' / 'Invalid key' ==="
foreach ($kw in @('Unsupported key', 'unsupported key', 'Unknown key', 'unknown key', 'Invalid key', 'invalid key', 'Ignoring')) {
    $n = ([regex]::Matches($text, [regex]::Escape($kw))).Count
    Write-Host ("  {0,-18} -> {1}" -f $kw, $n)
}

Write-Host ""
Write-Host "=== Does open.mp expose 'database' config key? ==="
foreach ($kw in @('database', 'mysql', 'db.ini')) {
    $n = ([regex]::Matches($text, [regex]::Escape($kw), 'IgnoreCase')).Count
    Write-Host ("  {0,-18} -> {1}" -f $kw, $n)
}
