# Apakah native MySQL (mysql_tquery, mysql_format, ...) disediakan oleh
# komponen Databases.so bawaan open.mp (bukan plugin mysql.so)?
$ErrorActionPreference = "Stop"

function Get-Strings([string]$Path) {
    $b = [System.IO.File]::ReadAllBytes($Path)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    foreach ($m in [regex]::Matches($t, "[\x20-\x7E]{4,120}")) { $m.Value }
}

$targets = [ordered]@{
    "components/Databases.so (open.mp resmi)" = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\components\Databases.so"
    "components/`$CAPI.so (open.mp resmi)"    = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\components\`$CAPI.so"
    "components/Pawn.so (open.mp resmi)"      = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\components\Pawn.so"
    "plugins/mysql.so (SA-MP R41-4)"          = "D:\SERVER_SAMP_CEF\deploy_linux\plugins\mysql.so"
    "server/plugins/mysql.dll (lokal Win)"    = "D:\SERVER_SAMP_CEF\server\plugins\mysql.dll"
}

$natives = @("mysql_tquery", "mysql_format", "mysql_connect", "mysql_error", "mysql_close",
    "mysql_set_charset", "mysql_global_options", "cache_set_result", "cache_insert_id",
    "cache_affected_rows", "cache_get_value_name")

foreach ($k in $targets.Keys) {
    $p = $targets[$k]
    if (-not (Test-Path $p)) { Write-Host ("  MISSING: " + $k); continue }
    $s = Get-Strings $p
    $found = @()
    foreach ($n in $natives) { if ($s -contains $n -or ($s | Where-Object { $_ -like "*$n*" })) { $found += $n } }
    Write-Host ("=== " + $k + " ===")
    Write-Host ("   native mysql ditemukan: " + $(if ($found.Count) { ($found | Sort-Object -Unique) -join ", " } else { "(TIDAK ADA)" }))
}

Write-Host ""
Write-Host "=== Kenapa mysql.dll gagal dimuat di open.mp v1.6.7 (Windows test)? ==="
$dll = "D:\SERVER_SAMP_CEF\server\plugins\mysql.dll"
$s = Get-Strings $dll
Write-Host ("   'amx_Register'      : " + $(if ($s -contains "amx_Register" -or ($s | Where-Object { $_ -like "*amx_Register*" })) { "ADA" } else { "-" }))
Write-Host ("   'Supports'          : " + $(if ($s -contains "Supports" -or ($s | Where-Object { $_ -like "*Supports*" })) { "ADA" } else { "-" }))
Write-Host ("   'PLUGIN_CALL'       : " + $(if ($s -contains "PLUGIN_CALL" -or ($s | Where-Object { $_ -like "*PLUGIN_CALL*" })) { "ADA" } else { "-" }))
Write-Host ("   'mysql_tquery'      : " + $(if ($s -contains "mysql_tquery" -or ($s | Where-Object { $_ -like "*mysql_tquery*" })) { "ADA" } else { "-" }))
Write-Host ("   'Load' / 'Unload'   : " + $(if ($s | Where-Object { $_ -eq "Load" -or $_ -eq "Unload" }) { "ADA" } else { "-" }))
Write-Host ""
Write-Host "  需要一个 'Supports'/'Unload' symbol. open.mp v1.6.x membutuhkan plugin"
Write-Host "   dengan entry point modern (samp-plugin-sdk v13+). Plugin R41-4 lawas"
Write-Host "   (build 2025-08-28) mungkin memakai entry point lama yang ditolak."
