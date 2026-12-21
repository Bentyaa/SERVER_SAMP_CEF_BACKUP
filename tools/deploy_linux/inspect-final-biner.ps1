# Verifikasi final: duplikasi mysql, simbol plugin pawncmd, artwork di $CAPI
$ErrorActionPreference = "Stop"

function Get-Sha([string]$p) { (Get-FileHash $p -Algorithm SHA256).Hash }

Write-Host "=== A. mysql.so vs mysql_static.so (Linux) ==="
$a = "D:\Projects\GM_HOPEINDO\plugins\mysql.so"
$b = "D:\Projects\GM_HOPEINDO\plugins\mysql_static.so"
Write-Host ("  mysql.so        : " + (Get-Sha $a))
Write-Host ("  mysql_static.so : " + (Get-Sha $b))
if ((Get-Sha $a) -eq (Get-Sha $b)) {
    Write-Host "  -> IDENTIK (hanya salah satu yang perlu dipasang, agar tidak dobel-load native)"
}
else {
    Write-Host "  -> BERBEDA (periksa apakah keduanya plugin stand-alone)"
}

Write-Host ""
Write-Host "=== B. Simbol entry plugin pawncmd.so vs pawncmd.dll ==="
function Find-Marker([string]$p, [string[]]$m) {
    $bytes = [System.IO.File]::ReadAllBytes($p)
    $text = [System.Text.Encoding]::ASCII.GetString($bytes)
    foreach ($k in $m) { Write-Host ("    {0,-24} {1}" -f $k, $(if ($text.Contains($k)) { "ADA" } else { "-" })) }
}
$markers = @("ComponentEntryPoint", "amx_Register", "PLUGIN_EXPORT", "Supports", "pawncmd_version")
Write-Host "  pawncmd.so (Linux):"
Find-Marker "D:\Projects\GM_HOPEINDO\plugins\pawncmd.so" $markers
Write-Host "  pawncmd.dll (Windows):"
Find-Marker "D:\SERVER_SAMP_CEF\server\components\pawncmd.dll" $markers

Write-Host ""
Write-Host "=== C. Simbol plugin legacy lain (untuk memastikanEMUAT via legacy_plugins) ==="
foreach ($f in @("mysql.so", "streamer.so", "crashdetect.so", "samp_bcrypt.so")) {
    $p = "D:\Projects\GM_HOPEINDO\plugins\$f"
    if (-not (Test-Path $p)) { $p = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_dl\bcrypt\plugins\$f" }
    if (Test-Path $p) {
        Write-Host ("  " + $f + ":")
        Find-Marker $p @("ComponentEntryPoint", "amx_Register", "PLUGIN_EXPORT", "Supports")
    }
}

Write-Host ""
Write-Host "=== D. Does $CAPI.so handle artwork? ==="
$bytes = [System.IO.File]::ReadAllBytes("D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\components\`$CAPI.so")
$text = [System.Text.Encoding]::ASCII.GetString($bytes)
foreach ($k in @("artwork", "Artwork", "models_path", "web_server_bind", "cdn")) {
    Write-Host ("    {0,-20} {1}" -f $k, $(if ($text.Contains($k)) { "ADA" } else { "-" }))
}
