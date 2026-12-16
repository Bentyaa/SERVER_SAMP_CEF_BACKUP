# Unduh ulang artefak biner yang dibutuhkan perakitan (sementara, di tools/)
$ErrorActionPreference = "Stop"
$dl = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_dl"
New-Item -ItemType Directory -Force -Path $dl | Out-Null

$cefZip = Join-Path $dl "cef-omp-v1.4.1-x86.zip"
if (-not (Test-Path $cefZip)) {
    Write-Host "[DL] omp-cef v1.4.1 Linux x86 ..."
    Invoke-WebRequest -Uri "https://github.com/aurora-mp/omp-cef/releases/download/v1.4.1/cef-omp-v1.4.1-x86.zip" -OutFile $cefZip -UseBasicParsing -TimeoutSec 300
}
$cefDir = Join-Path $dl "cef_x86"
if (-not (Test-Path (Join-Path $cefDir "components\Cef.so"))) {
    if (Test-Path $cefDir) { Remove-Item $cefDir -Recurse -Force }
    Expand-Archive -Path $cefZip -DestinationPath $cefDir -Force
}
Write-Host ("  OK Cef.so  : " + (Get-Item (Join-Path $cefDir "components\Cef.so")).Length + " B")

$bcZip = Join-Path $dl "samp-bcrypt-linux-x86.zip"
if (-not (Test-Path $bcZip)) {
    Write-Host "[DL] samp-bcrypt 0.4.2 Linux x86 ..."
    Invoke-WebRequest -Uri "https://github.com/Sreyas-Sreelal/samp-bcrypt/releases/download/0.4.2/samp-bcrypt-linux-x86.zip" -OutFile $bcZip -UseBasicParsing -TimeoutSec 300
}
$bcDir = Join-Path $dl "bcrypt"
if (-not (Test-Path (Join-Path $bcDir "plugins\samp_bcrypt.so"))) {
    if (Test-Path $bcDir) { Remove-Item $bcDir -Recurse -Force }
    Expand-Archive -Path $bcZip -DestinationPath $bcDir -Force
}
Write-Host ("  OK samp_bcrypt.so : " + (Get-Item (Join-Path $bcDir "plugins\samp_bcrypt.so")).Length + " B")

# -----------------------------------------------------------------------------
# SA-MP MySQL R41-4 (pBlueG) - paket Linux x86 (32-bit) "Debian-static".
# CATATAN PENTING (terverifikasi via readelf):
#   - mysql.so varian "Debian-static" TIDAK membundel log-core secara statis;
#     NEEDED tetap memuat "log-core.so" (runtime log SA-MP).
#   - "Static" pada varian ini berarti MariaDB client (libmariadb) di-link
#     statis di dalam .so, sehingga tidak butuh libmariadb di host Linux.
#   - Paket resmi TIDAK menyediakan file bernama "mysql_static.so"; kita simpan
#     biner resminya sebagai plugins/mysql_static.so (nama bebas, yang penting
#     sama dengan entri pawn.legacy_plugins di config.json).
#   - log-core.so (SONAME log-core.so) WAJIB ikut disertakan; disalin ke
#     plugins/ (RPATH biner = $ORIGIN/..:$ORIGIN/) dan ke root server.
# -----------------------------------------------------------------------------
$mysqlTgz = Join-Path $dl "mysql-R41-4-Debian-static.tar.gz"
if (-not (Test-Path $mysqlTgz)) {
    Write-Host "[DL] SA-MP MySQL R41-4 (Debian-static, Linux x86) ..."
    Invoke-WebRequest -Uri "https://github.com/pBlueG/SA-MP-MySQL/releases/download/R41-4/mysql-R41-4-Debian-static.tar.gz" -OutFile $mysqlTgz -UseBasicParsing -TimeoutSec 300
}
$mysqlDir = Join-Path $dl "mysql_static"
if (-not (Test-Path (Join-Path $mysqlDir "plugins\mysql.so"))) {
    if (Test-Path $mysqlDir) { Remove-Item $mysqlDir -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $mysqlDir | Out-Null
    & tar -xzf $mysqlTgz -C $mysqlDir
    if ($LASTEXITCODE -ne 0) { throw "Gagal ekstrak $mysqlTgz" }
    # Arsip resmi memuat subfolder "mysql-R41-4-Debian/" -> diratakan agar
    # struktur lokal: mysql_static/plugins/mysql.so + mysql_static/log-core.so
    $inner = Get-ChildItem $mysqlDir -Directory | Select-Object -First 1
    if ($inner) {
        Get-ChildItem $inner.FullName -Force | ForEach-Object {
            Move-Item $_.FullName (Join-Path $mysqlDir $_.Name) -Force
        }
        Remove-Item $inner.FullName -Recurse -Force
    }
}
if (-not (Test-Path (Join-Path $mysqlDir "plugins\mysql.so"))) { throw "plugins/mysql.so tidak ditemukan setelah ekstrak $mysqlTgz" }
if (-not (Test-Path (Join-Path $mysqlDir "log-core.so"))) { throw "log-core.so tidak ditemukan setelah ekstrak $mysqlTgz" }
Write-Host ("  OK mysql_static : " + (Get-Item (Join-Path $mysqlDir "plugins\mysql.so")).Length + " B")
Write-Host ("  OK log-core.so  : " + (Get-Item (Join-Path $mysqlDir "log-core.so")).Length + " B")

Write-Host ""
Write-Host "=== SHA-256 biner kunci ==="
foreach ($f in @(
        (Join-Path $cefDir "components\Cef.so"),
        (Join-Path $bcDir "plugins\samp_bcrypt.so"),
        (Join-Path $mysqlDir "plugins\mysql.so"),
        (Join-Path $mysqlDir "log-core.so")
    )) {
    Write-Host ("  " + (Split-Path $f -Leaf) + "  " + (Get-FileHash $f -Algorithm SHA256).Hash)
}
