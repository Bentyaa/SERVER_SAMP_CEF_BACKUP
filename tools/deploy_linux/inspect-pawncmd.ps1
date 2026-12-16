# Tentukan apakah pawncmd adalah COMPONENT (dimuat otomatis dari components/)
# atau PLUGIN (harus didaftarkan di pawn.legacy_plugins).
$ErrorActionPreference = "Stop"

function Get-Marker([string]$Path, [string[]]$Needles) {
    $bytes = [System.IO.File]::ReadAllBytes($Path)
    $text = [System.Text.Encoding]::ASCII.GetString($bytes)
    foreach ($n in $Needles) {
        $found = $text.Contains($n)
        Write-Host ("    {0,-28} {1}" -f $n, $(if ($found) { "DITEMUKAN" } else { "-" }))
    }
}

$markers = @(
    "ComponentEntryPoint",
    "component",
    "pawncmd_version",
    "_pawncmd_version",
    "PawnCMD"
)

Write-Host "=== pawncmd.dll (Windows, lokal server/components) ==="
Get-Marker "D:\SERVER_SAMP_CEF\server\components\pawncmd.dll" $markers

Write-Host ""
Write-Host "=== pawncmd.so (Linux) ==="
Get-Marker "D:\Projects\GM_HOPEINDO\plugins\pawncmd.so" $markers

Write-Host ""
Write-Host "=== sscanf.dll (Windows) ==="
Get-Marker "D:\SERVER_SAMP_CEF\server\components\sscanf.dll" $markers

Write-Host ""
Write-Host "=== Cef.dll (Windows) ==="
Get-Marker "D:\SERVER_SAMP_CEF\server\components\Cef.dll" $markers

Write-Host ""
Write-Host "=== mysql.dll (Windows) ==="
Get-Marker "D:\SERVER_SAMP_CEF\server\plugins\mysql.dll" $markers

Write-Host ""
Write-Host "=== Pawn: pemakaian native pawncmd / PawnCMD di server/src + gamemodes ==="
$srcFiles = @()
$srcFiles += Get-ChildItem "D:\SERVER_SAMP_CEF\server\src" -Recurse -Include *.inc -File
$srcFiles += Get-ChildItem "D:\SERVER_SAMP_CEF\server\gamemodes" -Include *.pwn -File
$srcFiles += Get-ChildItem "D:\SERVER_SAMP_CEF\server\filterscripts" -Include *.pwn -File
foreach ($f in $srcFiles) {
    $hits = Select-String -Path $f.FullName -Pattern "PawnCMD|pawncmd|Pawn\.CMD" -ErrorAction SilentlyContinue
    if ($hits) {
        Write-Host ("  " + $f.FullName.Replace("D:\SERVER_SAMP_CEF\server\", ""))
        $hits | Select-Object -First 4 | ForEach-Object { Write-Host ("      L" + $_.LineNumber + ": " + $_.Line.Trim()) }
    }
}

Write-Host ""
Write-Host "=== config.json: pawn.legacy_plugins & side_scripts (aktif) ==="
$cfg = Get-Content "D:\SERVER_SAMP_CEF\server\config.json" -Raw | ConvertFrom-Json
Write-Host ("  legacy_plugins : " + ($cfg.pawn.legacy_plugins -join ", "))
Write-Host ("  main_scripts   : " + ($cfg.pawn.main_scripts -join ", "))
Write-Host ("  side_scripts   : " + ($cfg.pawn.side_scripts -join ", "))
Write-Host ("  network.port   : " + $cfg.network.port)
Write-Host ("  cef.debug      : " + $cfg.cef.debug)
