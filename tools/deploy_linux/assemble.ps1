# =============================================================================
# Script perakitan Paket Deployment Linux — Kota Impian Roleplay
# Menghasilkan folder D:\SERVER_SAMP_CEF\deploy_linux\ siap unggah ke Pterodactyl.
# =============================================================================
$ErrorActionPreference = "Stop"

$RepoRoot = "D:\SERVER_SAMP_CEF"
$ServerRoot = Join-Path $RepoRoot "server"
$DeployRoot = Join-Path $RepoRoot "deploy_linux"
$Downloaded = Join-Path $DeployRoot "_dl"

Write-Host "[1/9] Menyiapkan struktur folder deploy_linux ..."
$dirs = @(
    "gamemodes",
    "filterscripts",
    "models",
    "plugins",
    "components",
    "scriptfiles\cef\rp_ui",
    "scriptfiles\cef",
    "scriptfiles"
)
foreach ($d in $dirs) {
    $p = Join-Path $DeployRoot $d
    New-Item -ItemType Directory -Force -Path $p | Out-Null
}

Write-Host "[2/9] Menyalin skrip Pawn ter-compile (.amx) ..."
Copy-Item (Join-Path $ServerRoot "gamemodes\main.amx")            (Join-Path $DeployRoot "gamemodes\main.amx") -Force
Copy-Item (Join-Path $ServerRoot "filterscripts\mapping.amx")     (Join-Path $DeployRoot "filterscripts\mapping.amx") -Force
Copy-Item (Join-Path $ServerRoot "filterscripts\ferris_wheels.amx")(Join-Path $DeployRoot "filterscripts\ferris_wheels.amx") -Force

Write-Host "[3/9] Menyalin model GTA SA (custom skin) ..."
Get-ChildItem (Join-Path $ServerRoot "models") -File -ErrorAction SilentlyContinue |
ForEach-Object { Copy-Item $_.FullName (Join-Path $DeployRoot "models\$($_.Name)") -Force }

Write-Host "[4/9] Menyalin UI CEF ke scriptfiles/cef/rp_ui ..."
$uiSrc = Join-Path $ServerRoot "scriptfiles\cef\rp_ui"
$uiDst = Join-Path $DeployRoot "scriptfiles\cef\rp_ui"
if (Test-Path $uiSrc) {
    Copy-Item (Join-Path $uiSrc "*") $uiDst -Recurse -Force
}
else {
    throw "Folder UI CEF tidak ditemukan: $uiSrc (jalankan 'npm run build' di ui/ terlebih dahulu)"
}
$uiCount = (Get-ChildItem $uiDst -Recurse -File).Count
Write-Host "      -> $uiCount file UI disalin"

Write-Host "[5/9] Menyalin plugin Linux 32-bit (.so) ke plugins/ ..."
# Sumber: biner .so Linux x86 (ELF32) yang sudah tervalidasi di mesin lokal.
# CATATAN: plugin MySQL memakai biner resmi SA-MP-MySQL R41-4 varian
# "Debian-static" (MariaDB client ter-link statis). Biner ini tetap butuh
# pustaka runtime "log-core.so", jadi log-core.so ikut disalin.
$pluginMap = [ordered]@{
    "mysql_static.so" = (Join-Path $Downloaded "mysql_static\plugins\mysql.so")
    "streamer.so"     = "D:\Projects\GM_HOPEINDO\plugins\streamer.so"
    "crashdetect.so"  = "D:\Projects\GM_HOPEINDO\plugins\crashdetect.so"
    "pawncmd.so"      = "D:\Projects\GM_HOPEINDO\plugins\pawncmd.so"
    "samp_bcrypt.so"  = (Join-Path $Downloaded "bcrypt\plugins\samp_bcrypt.so")
}
foreach ($k in $pluginMap.Keys) {
    $src = $pluginMap[$k]
    if (-not (Test-Path $src)) { throw "Biner plugin Linux tidak ditemukan: $src" }
    Copy-Item $src (Join-Path $DeployRoot "plugins\$k") -Force
    Write-Host ("      OK plugins/{0}" -f $k)
}

# log-core.so (runtime log SA-MP) -> plugins/ (RPATH $ORIGIN/..:$ORIGIN/) & root.
$logCoreSrc = Join-Path $Downloaded "mysql_static\log-core.so"
if (-not (Test-Path $logCoreSrc)) { throw "log-core.so tidak ditemukan: $logCoreSrc" }
Copy-Item $logCoreSrc (Join-Path $DeployRoot "plugins\log-core.so") -Force
Copy-Item $logCoreSrc (Join-Path $DeployRoot "log-core.so") -Force
Write-Host "      OK plugins/log-core.so + /log-core.so"

# mysql.so varian lama dibuang (doblel-load native dengan mysql_static.so).
$staleMysql = Join-Path $DeployRoot "plugins\mysql.so"
if (Test-Path $staleMysql) { Remove-Item $staleMysql -Force; Write-Host "      (plugins/mysql.so dibuang: digantikan mysql_static.so)" }

Write-Host "[6/9] Menyalin komponen Linux 32-bit (.so) ke components/ ..."
# Cef.so WAJIB dari fork custom `feat/kota-impian-custom` (mapping port produksi
# 7022 -> 8022 via src/shared/cef_port.hpp). Rilis resmi omp-cef v1.4.1 TIDAK
# kompatibel dengan port produksi 8022 -> TIDAK BOLEH dipakai di sini.
$componentMap = [ordered]@{
    "sscanf.so" = "D:\Projects\GM_HOPEINDO\components\sscanf.so"
    "Cef.so"    = (Join-Path $RepoRoot "tools\deploy_linux\_dl\cef_custom_x86\components\Cef.so")
}
foreach ($k in $componentMap.Keys) {
    $src = $componentMap[$k]
    if (-not (Test-Path $src)) { throw "Biner komponen Linux tidak ditemukan: $src" }
    Copy-Item $src (Join-Path $DeployRoot "components\$k") -Force
    Write-Host ("      OK components/{0}" -f $k)
}

Write-Host "[7/9] Menyalin bans.json & template db.ini ..."
Copy-Item (Join-Path $ServerRoot "bans.json") (Join-Path $DeployRoot "bans.json") -Force
Copy-Item (Join-Path $ServerRoot "scriptfiles\db.example.ini") (Join-Path $DeployRoot "scriptfiles\db.ini.template") -Force

Write-Host "[8/9] Menyalin cef.inc (include native omp-cef) ..."
$cefIncCandidates = @(
    (Join-Path $Downloaded "cef_x86\cef.inc"),
    (Join-Path $ServerRoot "include\cef.inc")
)
$cefInc = $cefIncCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
Copy-Item $cefInc (Join-Path $DeployRoot "cef.inc") -Force
Write-Host "      OK cef.inc (dari $cefInc)"

Write-Host "[9/9] Membersihkan folder kerja sementara dari paket ..."
foreach ($tmp in @("_dl", "_build")) {
    $p = Join-Path $DeployRoot $tmp
    if (Test-Path $p) { Remove-Item $p -Recurse -Force }
}

Write-Host ""
Write-Host "[SELESAI] Struktur deploy_linux:"
Get-ChildItem $DeployRoot -Recurse -File |
Group-Object { $_.Directory.FullName.Replace($DeployRoot, ".") } |
Sort-Object Name |
ForEach-Object { Write-Host ("  {0,-42} {1,4} file" -f $_.Name, $_.Count) }
