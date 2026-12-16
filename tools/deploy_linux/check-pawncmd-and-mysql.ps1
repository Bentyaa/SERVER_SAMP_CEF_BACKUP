# Verifikasi: (1) pemakaian native Pawn.CMD di source Pawn, (2) prasyarat lib mysql
$ErrorActionPreference = "Stop"

Write-Host "=== 1. Rujukan Pawn.CMD / PawnCMD di source Pawn ==="
$files = @()
$files += Get-ChildItem "D:\SERVER_SAMP_CEF\server\src" -Recurse -Include *.inc -File
$files += Get-ChildItem "D:\SERVER_SAMP_CEF\server\gamemodes" -Include *.pwn -File
$files += Get-ChildItem "D:\SERVER_SAMP_CEF\server\filterscripts" -Include *.pwn -File
$total = 0
foreach ($f in $files) {
    $hits = Select-String -Path $f.FullName -Pattern "Pawn\.CMD|PawnCMD|pawncmd" -ErrorAction SilentlyContinue
    if ($hits -and $hits.Count -gt 0) {
        Write-Host ("  " + $f.FullName.Replace("D:\SERVER_SAMP_CEF\server\", "") + " -> " + $hits.Count + " rujukan")
        $hits | Select-Object -First 3 | ForEach-Object { Write-Host ("      L" + $_.LineNumber + ": " + $_.Line.Trim()) }
        $total += $hits.Count
    }
}
if ($total -eq 0) { Write-Host "  TIDAK ADA rujukan Pawn.CMD sama sekali di source Pawn." }
Write-Host ("  TOTAL rujukan: " + $total)

Write-Host ""
Write-Host "=== 2. Include Pawn.CMD di main.pwn? ==="
Select-String -Path "D:\SERVER_SAMP_CEF\server\gamemodes\main.pwn" -Pattern "#include" |
ForEach-Object { Write-Host ("  L" + $_.LineNumber + ": " + $_.Line.Trim()) }

Write-Host ""
Write-Host "=== 3. Prasyarat pustaka mysql_static.so (Linux) ==="
$so = "D:\SERVER_SAMP_CEF\deploy_linux\plugins\mysql_static.so"
if (-not (Test-Path $so)) { $so = "D:\SERVER_SAMP_CEF\deploy_linux\plugins\mysql.so" }
$bytes = [System.IO.File]::ReadAllBytes($so)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)
$needs = [regex]::Matches($text, 'lib[a-zA-Z0-9_+.\-]*\.so[0-9.]*') | ForEach-Object { $_.Value } | Sort-Object -Unique
Write-Host ("  FILE : " + $so)
Write-Host ("  NEEDS: " + ($needs -join ", "))
if ($needs -contains "libmariadb.so" -or $needs -contains "libmariadb.so.3") {
    Write-Host "  -> MEMBUTUHKAN libmariadb.so (harus ada di host Linux)"
}
else {
    Write-Host "  -> STATIC (MariaDB client ter-link statis, tidak butuh libmariadb di host)"
}
if ($needs -contains "log-core.so") {
    Write-Host "  -> MEMBUTUHKAN log-core.so (runtime log SA-MP) -> WAJIB disertakan di plugins/ + root server"
}
else {
    Write-Host "  -> tidak butuh log-core.so"
}

Write-Host ""
Write-Host "=== 4. libmariadb.dll di server/ (untuk info) ==="
Get-ChildItem "D:\SERVER_SAMP_CEF\server" -File -Filter "libmariadb*" -ErrorAction SilentlyContinue |
ForEach-Object { Write-Host ("  " + $_.Name + "  " + $_.Length + " B") }

Write-Host ""
Write-Host "=== 5. Ringkasan komponen yang WAJIB ada di components/ ==="
Write-Host "  open.mp v1.6.7.3218 (24 .so) + Cef.so (omp-cef 1.4.1) + sscanf.so"
Write-Host "  (pawncmd TIDAK punya ComponentEntryPoint di Linux -> harus di plugins/ + legacy_plugins)"
