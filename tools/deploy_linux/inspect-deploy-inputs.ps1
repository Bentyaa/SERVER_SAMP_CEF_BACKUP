# Audit input deploy (sementara, tidak ikut zip)
$exe = "D:\SERVER_SAMP_CEF\server\omp-server.exe"
$bytes = [System.IO.File]::ReadAllBytes($exe)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)

Write-Output "=== 'log-core' / 'log_core' / '.pak' / 'query' / 'rcon' di omp-server.exe ==="
foreach ($kw in @('log-core', 'log_core', 'logcore', '.pak', 'announce', 'rcon.password', 'pawn.main_scripts')) {
    $n = ([regex]::Matches($text, [regex]::Escape($kw))).Count
    Write-Output ("  {0,-22} -> {1} kemunculan" -f $kw, $n)
}

Write-Output ""
Write-Output "=== Filter path relatif di omp-server.exe ==="
$matches = [regex]::Matches($text, '[\x20-\x7E]{0,30}(log-core|components/|plugins/|gamemodes/|filterscripts/|scriptfiles/)[^\x00-\x1f]{0,30}')
foreach ($m in $matches) {
    $v = $m.Value.Trim()
    if ($v.Length -gt 3) { Write-Output ("  " + $v) }
}
$matches | ForEach-Object { $_.Value.Trim() } | Sort-Object -Unique | Select-Object -First 30

Write-Output ""
Write-Output "=== bans.json ==="
Get-Content "D:\SERVER_SAMP_CEF\server\bans.json" -TotalCount 10

Write-Output ""
Write-Output "=== Daftar SQL (urut nama) ==="
Get-ChildItem "D:\SERVER_SAMP_CEF\server\sql" -Filter *.sql | Sort-Object Name | ForEach-Object {
    Write-Output ("  {0,-45} {1,8} B" -f $_.Name, $_.Length)
}

Write-Output ""
Write-Output "=== Deteksi CREATE DATABASE / USE / SET dalam SQL ==="
Get-ChildItem "D:\SERVER_SAMP_CEF\server\sql" -Filter *.sql | Sort-Object Name | ForEach-Object {
    $hits = Select-String -Path $_.FullName -Pattern '^\s*(CREATE DATABASE|USE |CREATE SCHEMA|DROP DATABASE)' -ErrorAction SilentlyContinue
    if ($hits) {
        Write-Output ("  " + $_.Name + ":")
        $hits | ForEach-Object { Write-Output ("      L" + $_.LineNumber + ": " + $_.Line.Trim()) }
    }
}
