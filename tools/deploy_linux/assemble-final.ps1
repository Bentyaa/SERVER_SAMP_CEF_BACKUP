# =============================================================================
# Perakitan FINAL Paket Deployment Linux — Kota Impian Roleplay
#
# Pemisahan biner (dibuktikan lewat uji empiris omp-server v1.6.7.3218):
#   components/ -> dimuat OTOMATIS (punya symbol ComponentEntryPoint)
#                  24 komponen open.mp + Cef.so (omp-cef) + sscanf.so + pawncmd.so
#   plugins/     -> dimuat lewat pawn.legacy_plugins (format plugin SA-MP)
#                  mysql.so + streamer.so + crashdetect.so + samp_bcrypt.so
# =============================================================================
$ErrorActionPreference = "Stop"

$RepoRoot = "D:\SERVER_SAMP_CEF"
$ServerRoot = Join-Path $RepoRoot "server"
$DeployRoot = Join-Path $RepoRoot "deploy_linux"
$OmpExtract = Join-Path $RepoRoot "tools\deploy_linux\_omp_linux\extract\Server"
$OmpComp = Join-Path $OmpExtract "components"
$DlRoot = Join-Path $RepoRoot "tools\deploy_linux\_dl"

Write-Host "[1/9] Struktur folder ..."
foreach ($d in @("gamemodes", "filterscripts", "models", "plugins", "components",
        "scriptfiles\cef\rp_ui", "scriptfiles", "npcmodes\recordings")) {
    New-Item -ItemType Directory -Force -Path (Join-Path $DeployRoot $d) | Out-Null
}

Write-Host "[2/9] Skrip Pawn ter-compile (.amx) ..."
Copy-Item (Join-Path $ServerRoot "gamemodes\main.amx")             (Join-Path $DeployRoot "gamemodes\main.amx") -Force
Copy-Item (Join-Path $ServerRoot "filterscripts\mapping.amx")      (Join-Path $DeployRoot "filterscripts\mapping.amx") -Force
Copy-Item (Join-Path $ServerRoot "filterscripts\ferris_wheels.amx")(Join-Path $DeployRoot "filterscripts\ferris_wheels.amx") -Force

Write-Host "[3/9] Model GTA SA ..."
Get-ChildItem (Join-Path $ServerRoot "models") -File |
ForEach-Object { Copy-Item $_.FullName (Join-Path $DeployRoot "models\$($_.Name)") -Force }

Write-Host "[4/9] UI CEF -> scriptfiles/cef/rp_ui ..."
Copy-Item (Join-Path $ServerRoot "scriptfiles\cef\rp_ui\*") (Join-Path $DeployRoot "scriptfiles\cef\rp_ui") -Recurse -Force
Write-Host ("      -> " + (Get-ChildItem (Join-Path $DeployRoot "scriptfiles\cef\rp_ui") -Recurse -File).Count + " file UI")

Write-Host "[5/9] components/ : 24 komponen open.mp Linux x86 ..."
Get-ChildItem $OmpComp -File -Filter *.so | ForEach-Object {
    Copy-Item $_.FullName (Join-Path $DeployRoot "components\$($_.Name)") -Force
}

Write-Host "[6/9] components/ : Cef.so (omp-cef CUSTOM feat/kota-impian-custom) + sscanf.so + pawncmd.so (Pawn.CMD 3.4.0-omp) ..."
# Cef.so WAJIB dari fork custom `feat/kota-impian-custom` (mapping port produksi
# 7022 -> 8022 via src/shared/cef_port.hpp). Rilis resmi omp-cef v1.4.1 TIDAK
# kompatibel dengan port produksi 8022 -> TIDAK BOLEH dipakai di sini.
$CefCustom = Join-Path $DlRoot "cef_custom_x86\components\Cef.so"
if (-not (Test-Path $CefCustom)) { throw "Cef.so custom tidak ditemukan: $CefCustom (build via WSL: tools/deploy_linux/build-cef-linux.sh)" }
Copy-Item $CefCustom                                                    (Join-Path $DeployRoot "components\Cef.so") -Force
Copy-Item "D:\Projects\GM_HOPEINDO\components\sscanf.so"             (Join-Path $DeployRoot "components\sscanf.so") -Force
Copy-Item (Join-Path $DlRoot "pawncmd_omp\pawncmd.so")                (Join-Path $DeployRoot "components\pawncmd.so") -Force
Write-Host ("      -> total komponen: " + (Get-ChildItem (Join-Path $DeployRoot "components") -File -Filter *.so).Count)

Write-Host "[7/9] plugins/ : plugin SA-MP Linux x86 (MySQL static + log-core) ..."
$pluginMap = [ordered]@{
    "mysql_static.so" = (Join-Path $DlRoot "mysql_static\plugins\mysql.so")
    "streamer.so"     = "D:\Projects\GM_HOPEINDO\plugins\streamer.so"
    "crashdetect.so"  = "D:\Projects\GM_HOPEINDO\plugins\crashdetect.so"
    "samp_bcrypt.so"  = (Join-Path $DlRoot "bcrypt\plugins\samp_bcrypt.so")
}
foreach ($k in $pluginMap.Keys) {
    $src = $pluginMap[$k]
    if (-not (Test-Path $src)) { throw "Biner plugin Linux tidak ditemukan: $src (jalankan fetch-dl.ps1 lebih dulu)" }
    Copy-Item $src (Join-Path $DeployRoot "plugins\$k") -Force
    Write-Host ("      OK plugins/{0}" -f $k)
}

# log-core.so = runtime log SA-MP. WAJIB ada karena mysql_static.so punya
# NEEDED "log-core.so". Disalin ke plugins/ (RPATH $ORIGIN/..:$ORIGIN/) DAN
# ke root server (cadangan untuk process yangcwd-nya root).
$logCoreSrc = Join-Path $DlRoot "mysql_static\log-core.so"
if (-not (Test-Path $logCoreSrc)) { throw "log-core.so tidak ditemukan: $logCoreSrc (jalankan fetch-dl.ps1 lebih dulu)" }
Copy-Item $logCoreSrc (Join-Path $DeployRoot "plugins\log-core.so") -Force
Copy-Item $logCoreSrc (Join-Path $DeployRoot "log-core.so") -Force
Write-Host "      OK plugins/log-core.so + /log-core.so"

# mysql.so (varian lama, non-static) TIDAK boleh ikut: akan dobel-load native
# mysql_* yang sama dengan mysql_static.so -> bentrok & runtime error.
$stale = Join-Path $DeployRoot "plugins\mysql.so"
if (Test-Path $stale) { Remove-Item $stale -Force; Write-Host "      (plugins/mysql.so dibuang: digantikan mysql_static.so)" }

# pawncmd.so versi SA-MP lawas (tanpa ComponentEntryPoint) TIDAK boleh ada di plugins/
# karena Pawn.CMD 3.4.0-omp sudah berada di components/ (dimuat otomatis).
$stalePawncmd = Join-Path $DeployRoot "plugins\pawncmd.so"
if (Test-Path $stalePawncmd) {
    Remove-Item $stalePawncmd -Force
    Write-Host "      (plugins/pawncmd.so dibuang: versi lawas; Pawn.CMD 3.4.0-omp ada di components/)"
}

Write-Host "[8/9] bans.json + cef.inc + npcmodes recordings ..."
Copy-Item (Join-Path $ServerRoot "bans.json")     (Join-Path $DeployRoot "bans.json") -Force
Copy-Item (Join-Path $DlRoot "cef_x86\cef.inc") (Join-Path $DeployRoot "cef.inc") -Force
Get-ChildItem (Join-Path $OmpExtract "npcmodes\recordings") -File -ErrorAction SilentlyContinue |
ForEach-Object { Copy-Item $_.FullName (Join-Path $DeployRoot "npcmodes\recordings\$($_.Name)") -Force }

Write-Host "[9/9] Membersihkan artefak sementara ..."
foreach ($t in @("_dl", "_build")) {
    $p = Join-Path $DeployRoot $t
    if (Test-Path $p) { Remove-Item $p -Recurse -Force }
}

Write-Host ""
Write-Host "=== Ringkasan paket ==="
Get-ChildItem $DeployRoot -Recurse -File |
Group-Object { $_.Directory.FullName.Replace($DeployRoot, ".") } |
Sort-Object Name |
ForEach-Object { Write-Host ("  {0,-46} {1,4} file" -f $_.Name, $_.Count) }
$all = Get-ChildItem $DeployRoot -Recurse -File
Write-Host ("  TOTAL: {0} file, {1} MB" -f $all.Count, [math]::Round((($all | Measure-Object Length -Sum).Sum) / 1MB, 2))
