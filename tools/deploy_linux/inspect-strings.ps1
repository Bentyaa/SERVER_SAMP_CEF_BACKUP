# Helper audit string biner open.mp & plugin (sementara, tidak ikut zip)
param([string]$Target = "D:\SERVER_SAMP_CEF\server\omp-server.exe")

function Get-Strings {
    param([string]$Path, [int]$Min = 4, [int]$Max = 90)
    $bytes = [System.IO.File]::ReadAllBytes($Path)
    $text = [System.Text.Encoding]::ASCII.GetString($bytes)
    $matches = [regex]::Matches($text, "[\x20-\x7E]{$Min,$Max}")
    foreach ($m in $matches) { $m.Value }
}

Write-Output "=== STRINGS containing script/plugin/component keys in $Target ==="
Get-Strings -Path $Target | Where-Object {
    $_ -match '(?i)^(pawn\.)?[a-z_]*(script|plugin|component)[a-z_]*$' -or
    $_ -match '(?i)^pawn\.' -or
    $_ -match '(?i)^(main_scripts|side_scripts|legacy_plugins|components|main_scripts)='
} | Sort-Object -Unique | Select-Object -First 60

Write-Output ""
Write-Output "=== streamer version (local windows dll) ==="
Get-Strings -Path "D:\SERVER_SAMP_CEF\server\plugins\streamer.dll" |
    Where-Object { $_ -match '(?i)streamer plugin v|incognito' } | Sort-Object -Unique | Select-Object -First 5

Write-Output ""
Write-Output "=== streamer version (linux .so) ==="
Get-Strings -Path "D:\Projects\GM_HOPEINDO\plugins\streamer.so" |
    Where-Object { $_ -match '(?i)streamer plugin v|incognito' } | Sort-Object -Unique | Select-Object -First 5

Write-Output ""
Write-Output "=== crashdetect version markers (linux .so) ==="
Get-Strings -Path "D:\Projects\GM_HOPEINDO\plugins\crashdetect.so" |
    Where-Object { $_ -match '(?i)crashdetect|crash detect' } | Sort-Object -Unique | Select-Object -First 8

Write-Output ""
Write-Output "=== pawncmd version markers (linux .so) ==="
Get-Strings -Path "D:\Projects\GM_HOPEINDO\plugins\pawncmd.so" |
    Where-Object { $_ -match '(?i)pawncmd|version' } | Sort-Object -Unique | Select-Object -First 8

Write-Output ""
Write-Output "=== open.mp exe version info ==="
(Get-Item "D:\SERVER_SAMP_CEF\server\omp-server.exe").VersionInfo |
    Format-List ProductVersion, FileVersion, ProductName, CompanyName
