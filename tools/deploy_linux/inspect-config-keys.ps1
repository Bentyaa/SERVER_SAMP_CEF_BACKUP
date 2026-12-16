# Audit kunci config open.mp & port CEF (sementara, tidak ikut zip)
$exe = "D:\SERVER_SAMP_CEF\server\omp-server.exe"
$bytes = [System.IO.File]::ReadAllBytes($exe)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)

Write-Output "=== Semua string berawalan 'pawn.' ==="
$pawnKeys = [regex]::Matches($text, 'pawn\.[a-z_]{2,30}') | ForEach-Object { $_.Value } | Sort-Object -Unique
foreach ($k in $pawnKeys) { Write-Output ("  " + $k) }

Write-Output ""
Write-Output "=== Kandidat kunci config top-level (nama umum) ==="
$candidates = @('main_scripts', 'side_scripts', 'legacy_plugins', 'components', 'pawn_scripts', 'network.port', 'network.bind', 'network.public_addr', 'enable_query', 'announce', 'rcon.password', 'artwork.enable', 'sleep', 'website', 'language', 'name', 'max_players', 'logging.file', 'logging.enable')
foreach ($c in $candidates) {
    $n = ([regex]::Matches($text, [regex]::Escape($c))).Count
    Write-Output ("  {0,-22} -> {1}" -f $c, $n)
}

Write-Output ""
Write-Output "=== Konteks sekitar 'components' (untuk memastikan path folder komponen) ==="
$idx = 0
while (($idx = $text.IndexOf('components', $idx)) -ge 0) {
    $start = [Math]::Max(0, $idx - 60)
    $len = [Math]::Min(140, $text.Length - $start)
    $snippet = $text.Substring($start, $len) -replace '[^\x20-\x7E]', '.'
    Write-Output ("  ..." + $snippet + "...")
    $idx += 10
}

Write-Output ""
Write-Output "=== Pola 'Loaded %i component(s) from %.*s' -> folder path sebelum? ==="
$m = [regex]::Match($text, '.{160}Loaded %i component\(s\) from.{60}')
if ($m.Success) { Write-Output ("  " + ($m.Value -replace '[^\x20-\x7E]', '.')) }
