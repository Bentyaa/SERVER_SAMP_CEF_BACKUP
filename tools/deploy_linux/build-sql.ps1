# =============================================================================
# Ekspor database gabungan: samp_cef_rp_full.sql
# Menggabungkan seluruh migrasi 001..019 (InnoDB / utf8mb4_unicode_ci)
# =============================================================================
$ErrorActionPreference = "Stop"

$sqlDir = "D:\SERVER_SAMP_CEF\server\sql"
$outFile = "D:\SERVER_SAMP_CEF\deploy_linux\samp_cef_rp_full.sql"

# Urutan ordinal (bukan culture-aware) agar 003a<003b<003c1..003c3<003d & 012_j<012_r
$files = Get-ChildItem $sqlDir -Filter *.sql -File | Sort-Object -Property @{Expression = { $_.Name } } -CaseSensitive

Write-Host "=== File SQL yang digabung (urutan apply) ==="
$files | ForEach-Object { Write-Host ("  " + $_.Name) }

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$sb = New-Object System.Text.StringBuilder

$null = $sb.AppendLine("-- =============================================================================")
$null = $sb.AppendLine("-- KOTA IMPIAN ROLEPLAY (open.mp + omp-cef)")
$null = $sb.AppendLine("-- Ekspor Database Lengkap -samp_cef_rp_full.sql")
$null = $sb.AppendLine("-- Engine  : InnoDB | Charset: utf8mb4 | Collation: utf8mb4_unicode_ci")
$null = $sb.AppendLine("-- Sumber  : server/sql/001_init.sql .. 019_redmoney_item.sql")
$null = $sb.AppendLine("-- Total  : $($files.Count) migrasi ter-gabung berurutan")
$null = $sb.AppendLine("--")
$null = $sb.AppendLine("-- CARA IMPOR (phpMyAdmin SampRyzen):")
$null = $sb.AppendLine("--   1. Buka phpMyAdmin dari tab *Databases* pada server Pterodactyl Anda.")
$null = $sb.AppendLine("--   2. Di sidebar kiri, KLIK database target (mis. u123456_samp_cef_rp).")
$null = $sb.AppendLine("--      -> File ini SENGAJA tidak memakai statement 'USE' supaya import")
$null = $sb.AppendLine("--         masuk ke database yang Anda pilih di sidebar, apa pun namanya.")
$null = $sb.AppendLine("--   3. Klik tab *Import*, pilih file ini, lalu klik *Go* / *Import*.")
$null = $sb.AppendLine("--   4. Setelah selesai, edit scriptfiles/db.ini (nilai DB_HOST/DB_USER/DB_PASS/DB_NAME).")
$null = $sb.AppendLine("--")
$null = $sb.AppendLine("-- CATATAN:")
$null = $sb.AppendLine("--   - Semua tabel dibuat dengan CREATE TABLE IF NOT EXISTS, jadi aman di-import ulang.")
$null = $sb.AppendLine("--   - Kredensial database TIDAK ada di file ini (hanya skema + data katalog).")
$null = $sb.AppendLine("--   - Bila memakai CLI: mysql -u <user> -p <nama_database> < samp_cef_rp_full.sql")
$null = $sb.AppendLine("-- =============================================================================")
$null = $sb.AppendLine("")
$null = $sb.AppendLine("SET NAMES utf8mb4;")
$null = $sb.AppendLine("SET FOREIGN_KEY_CHECKS = 0;")
$null = $sb.AppendLine("")

foreach ($f in $files) {
    $content = [System.IO.File]::ReadAllText($f.FullName, [System.Text.Encoding]::UTF8)
    # Normalisasi akhir baris ke LF agar konsisten di Linux
    $content = $content -replace "`r`n", "`n"
    $null = $sb.AppendLine("-- -----------------------------------------------------------------------------")
    $null = $sb.AppendLine("-- BEGIN " + $f.Name)
    $null = $sb.AppendLine("-- -----------------------------------------------------------------------------")
    $null = $sb.AppendLine($content)
    $null = $sb.AppendLine("-- END " + $f.Name)
    $null = $sb.AppendLine("")
}

$null = $sb.AppendLine("SET FOREIGN_KEY_CHECKS = 1;")
$null = $sb.AppendLine("")
$null = $sb.AppendLine("-- ======================= EKSPOR DATABASE SELESAI =======================")

[System.IO.File]::WriteAllText($outFile, $sb.ToString(), $utf8NoBom)

$len = (Get-Item $outFile).Length
$lines = (Get-Content $outFile).Count
Write-Host ""
Write-Host ("[SELESAI] " + $outFile)
Write-Host ("  Ukuran : " + [math]::Round($len / 1KB, 1) + " KB (" + $len + " B)")
Write-Host ("  Baris  : " + $lines)

Write-Host ""
Write-Host "=== Sanity check ==="
$text = Get-Content $outFile -Raw
Write-Host ("  CREATE TABLE count : " + ([regex]::Matches($text, "(?i)CREATE TABLE")).Count)
Write-Host ("  INSERT count       : " + ([regex]::Matches($text, "(?i)INSERT INTO")).Count)
Write-Host ("  USE statement      : " + ([regex]::Matches($text, "(?im)^\s*USE\s")).Count + "  (harus 0)")
Write-Host ("  DROP DATABASE      : " + ([regex]::Matches($text, "(?i)DROP DATABASE")).Count + "  (harus 0)")
Write-Host ("  ENGINE=InnoDB      : " + ([regex]::Matches($text, "(?i)ENGINE=InnoDB")).Count)
Write-Host ("  utf8mb4_unicode_ci : " + ([regex]::Matches($text, "utf8mb4_unicode_ci")).Count)
