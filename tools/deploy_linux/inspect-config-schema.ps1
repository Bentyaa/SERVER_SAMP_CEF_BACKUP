# Audit skema config open.mp dari biner omp-server.exe (sementara, tidak ikut zip)
$exe = "D:\SERVER_SAMP_CEF\server\omp-server.exe"
$bytes = [System.IO.File]::ReadAllBytes($exe)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)

function Get-Strings {
    param([string]$Path, [int]$Min = 3, [int]$Max = 120)
    $b = [System.IO.File]::ReadAllBytes($Path)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    foreach ($m in [regex]::Matches($t, "[\x20-\x7E]{$Min,$Max}")) { $m.Value }
}

Write-Output "=== Kunci config pawn.* / components / plugins di omp-server.exe ==="
Get-Strings -Path $exe | Where-Object {
    $_ -match '(?i)^pawn\.' -or
    $_ -match '(?i)^(main_scripts|side_scripts|legacy_plugins|components|plugins)$' -or
    $_ -match '(?i)(components/|plugins/|gamemodes/|filterscripts/)'
} | Sort-Object -Unique | Select-Object -First 40

Write-Output ""
Write-Output "=== Kata 'plugin' / 'component' berdekatan (load path) ==="
Get-Strings -Path $exe | Where-Object {
    $_ -match '(?i)(load|loading|found|cannot|failed).{0,30}(plugin|component)' -or
    $_ -match '(?i)(plugin|component).{0,30}(folder|directory|not found)'
} | Sort-Object -Unique | Select-Object -First 30

Write-Output ""
Write-Output "=== Pola path relatif yang dibaca server ==="
Get-Strings -Path $exe | Where-Object {
    $_ -match '^[A-Za-z0-9_\-/]{1,60}/[A-Za-z0-9_\-/\.]{1,60}$' -and
    $_ -match '(?i)(plugin|component|script|amx|pak|ini|json|txt)'
} | Sort-Object -Unique | Select-Object -First 40
