# =============================================================================
# VALIDASI FINAL paket deploy_linux:
#   A. Uji config.json (JSONC + kunci asing) pada omp-server v1.6.7.3218
#   B. Audit case-sensitivity path Linux vs config.json & skrip Pawn
#   C. Verifikasi kelengkapan biner & struktur
# =============================================================================
$ErrorActionPreference = "Stop"

$RepoRoot = "D:\SERVER_SAMP_CEF"
$ServerRoot = Join-Path $RepoRoot "server"
$DeployRoot = Join-Path $RepoRoot "deploy_linux"

# -----------------------------------------------------------------------------
Write-Host "=== A. UJI EMPIRIS config.json pada omp-server v1.6.7.3218 ===" -ForegroundColor Cyan
$sandbox = Join-Path $RepoRoot "tools\deploy_linux\_validate"
if (Test-Path $sandbox) { Remove-Item $sandbox -Recurse -Force }
foreach ($d in @("components", "plugins", "gamemodes", "filterscripts", "scriptfiles", "models")) {
    New-Item -ItemType Directory -Force -Path (Join-Path $sandbox $d) | Out-Null
}
Copy-Item (Join-Path $ServerRoot "omp-server.exe") (Join-Path $sandbox "omp-server.exe") -Force
Get-ChildItem (Join-Path $ServerRoot "components") -File -Filter *.dll |
ForEach-Object { Copy-Item $_.FullName (Join-Path $sandbox "components\$($_.Name)") -Force }
Get-ChildItem (Join-Path $ServerRoot "plugins") -File -Filter *.dll |
ForEach-Object { Copy-Item $_.FullName (Join-Path $sandbox "plugins\$($_.Name)") -Force }
# PENTING: mysql.dll butuh libmariadb.dll di root server (PENTING untuk uji Windows;
# di Linux mysql.so sudah statically linked).
Copy-Item (Join-Path $ServerRoot "libmariadb.dll") (Join-Path $sandbox "libmariadb.dll") -Force
Copy-Item (Join-Path $DeployRoot "gamemodes\main.amx")       (Join-Path $sandbox "gamemodes\main.amx") -Force
Copy-Item (Join-Path $DeployRoot "filterscripts\mapping.amx")(Join-Path $sandbox "filterscripts\mapping.amx") -Force
Copy-Item (Join-Path $DeployRoot "filterscripts\ferris_wheels.amx") (Join-Path $sandbox "filterscripts\ferris_wheels.amx") -Force
Copy-Item (Join-Path $DeployRoot "config.json") (Join-Path $sandbox "config.json") -Force
Copy-Item (Join-Path $DeployRoot "bans.json")  (Join-Path $sandbox "bans.json") -Force
Copy-Item (Join-Path $DeployRoot "scriptfiles\db.ini") (Join-Path $sandbox "scriptfiles\db.ini") -Force

# Ubah port ke rentang uji agar tidak bentrok dengan server lokal lain
$cfgText = Get-Content (Join-Path $sandbox "config.json") -Raw
$cfgTest = $cfgText -replace '"port": 7022', '"port": 17777' `
    -replace '"port": 7024', '"port": 17779' `
    -replace '"port": 7025', '"port": 17780' `
    -replace '"public_addr": "31\.58\.143\.154"', '"public_addr": "127.0.0.1"'
Set-Content -Path (Join-Path $sandbox "config.json") -Value $cfgTest -Encoding UTF8

$p = Start-Process -FilePath (Join-Path $sandbox "omp-server.exe") -WorkingDirectory $sandbox `
    -RedirectStandardOutput (Join-Path $sandbox "out.log") -RedirectStandardError (Join-Path $sandbox "err.log") `
    -PassThru -NoNewWindow
Start-Sleep -Seconds 12
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
Start-Sleep -Milliseconds 500

$out = Get-Content (Join-Path $sandbox "out.log") -ErrorAction SilentlyContinue
$err = Get-Content (Join-Path $sandbox "err.log") -ErrorAction SilentlyContinue

Write-Host "--- Bukti server start (komponen, plugin, CEF, jaringan) ---"
$out | Where-Object { $_ -match "(?i)(Loaded \d+ component|Loading plugin|Could not load plugin|CEF\]|Legacy Network started|plugin .* loaded|successfully loaded plugin)" } |
Select-Object -First 30 | ForEach-Object { Write-Host ("  " + $_.Trim()) }

$notReg = @($err | Where-Object { $_ -match "not registered" })
Write-Host ""
Write-Host ("  Total error 'Function not registered': " + $notReg.Count + $(if ($notReg.Count -gt 0) { "  <-- MASIH ADA!" } else { "  <-- OK (semua native terdaftar)" }))
if ($notReg.Count -gt 0) { $notReg | Select-Object -First 12 | ForEach-Object { Write-Host ("     " + $_.Trim()) } }

$otherErr = @($err | Where-Object { $_ -notmatch "not registered" })
Write-Host ("  Error lain: " + $otherErr.Count)
$otherErr | Select-Object -First 12 | ForEach-Object { Write-Host ("     " + $_.Trim()) }

# -----------------------------------------------------------------------------
Write-Host ""
Write-Host "=== B. AUDIT CASE-SENSITIVITY PATH ===" -ForegroundColor Cyan

$cfgJson = Get-Content (Join-Path $DeployRoot "config.json") -Raw
$scriptPaths = @()
foreach ($m in [regex]::Matches($cfgJson, '"(main_scripts|side_scripts)"\s*:\s*\[([^\]]*)\]')) {
    $scriptPaths += ($m.Groups[2].Value -split ',') | ForEach-Object { $_.Trim(' ', '"', "`r", "`n", "`t") }
}

Write-Host "  Script yang dirujuk config.json:"
$allOk = $true
foreach ($sp in $scriptPaths) {
    if ([string]::IsNullOrWhiteSpace($sp)) { continue }
    # Format open.mp: "<nama-skrip> <mode-index>". Nama skrip = path relatif tanpa ekstensi.
    $name = ($sp -split '\s+')[0]
    if ($name -like "filterscripts/*") { $amxRel = "$name.amx" }
    else { $amxRel = "gamemodes/$name.amx" }
    $full = Join-Path $DeployRoot ($amxRel -replace '/', '\')
    $exists = Test-Path $full
    if (-not $exists) { $allOk = $false }
    Write-Host ("    config='{0,-32}' -> {1,-42} {2}" -f $sp, $amxRel, $(if ($exists) { "ADA" } else { "HILANG!" }))
}

Write-Host ""
Write-Host "  Resource CEF yang dirujuk skrip Pawn (http://cef/rp_ui/...):"
$cefRefs = Select-String -Path (Join-Path $ServerRoot "src\core\config.inc") -Pattern 'http://cef/(rp_ui/[A-Za-z0-9_/\.\-]+)' |
ForEach-Object { $_.Matches[0].Groups[1].Value } | Sort-Object -Unique
$missingCef = 0
foreach ($r in $cefRefs) {
    $rel = "scriptfiles/cef/$r"
    $full = Join-Path $DeployRoot ($rel -replace '/', '\')
    if (-not (Test-Path $full)) {
        $missingCef++
        Write-Host ("    HILANG: " + $rel)
    }
}
Write-Host ("    Total resource dirujuk: {0} | hilang: {1} {2}" -f $cefRefs.Count, $missingCef, $(if ($missingCef -eq 0) { "(OK)" } else { "<-- PERBAIKAN!" }))
if ($missingCef -gt 0) { $allOk = $false }

Write-Host ""
Write-Host "  Folder wajib di paket:"
foreach ($d in @("gamemodes", "filterscripts", "models", "plugins", "components", "scriptfiles", "scriptfiles\cef", "scriptfiles\cef\rp_ui")) {
    $exists = Test-Path (Join-Path $DeployRoot $d)
    if (-not $exists) { $allOk = $false }
    Write-Host ("    {0,-32} {1}" -f $d, $(if ($exists) { "ADA" } else { "HILANG!" }))
}

# -----------------------------------------------------------------------------
Write-Host ""
Write-Host "=== C. KELENGKAPAN BINER ===" -ForegroundColor Cyan
Write-Host "  components/ (dimuat otomatis, butuh ComponentEntryPoint):"
Get-ChildItem (Join-Path $DeployRoot "components") -File -Filter *.so | Sort-Object Name | ForEach-Object {
    $b = [System.IO.File]::ReadAllBytes($_.FullName)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    $isElf = ($b[0] -eq 0x7f -and $b[1] -eq 0x45)
    $cls = if ($isElf -and $b[4] -eq 1) { "ELF32" } else { "?" }
    $mc = if ($isElf) { [BitConverter]::ToUInt16($b[18..19], 0) } else { 0 }
    $comp = if ($t.Contains("ComponentEntryPoint")) { "COMP" } else { "!!PLUG" }
    $flag = if ($cls -eq "ELF32" -and $mc -eq 3 -and $comp -eq "COMP") { "OK" } else { "!!" }
    Write-Host ("    {0,-24} {1,10} B  {2} {3} {4}" -f $_.Name, $_.Length, $cls, $comp, $flag)
    if ($flag -ne "OK") { $allOk = $false }
}
Write-Host ""
Write-Host "  plugins/ (dimuat via pawn.legacy_plugins, TANPA ComponentEntryPoint):"
Get-ChildItem (Join-Path $DeployRoot "plugins") -File -Filter *.so | Sort-Object Name | ForEach-Object {
    $b = [System.IO.File]::ReadAllBytes($_.FullName)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    $isElf = ($b[0] -eq 0x7f -and $b[1] -eq 0x45)
    $cls = if ($isElf -and $b[4] -eq 1) { "ELF32" } else { "?" }
    $mc = if ($isElf) { [BitConverter]::ToUInt16($b[18..19], 0) } else { 0 }
    $comp = if ($t.Contains("ComponentEntryPoint")) { "!!COMP" } else { "PLUG" }
    $flag = if ($cls -eq "ELF32" -and $mc -eq 3 -and $comp -eq "PLUG") { "OK" } else { "!!" }
    Write-Host ("    {0,-24} {1,10} B  {2} {3} {4}" -f $_.Name, $_.Length, $cls, $comp, $flag)
    if ($flag -ne "OK") { $allOk = $false }
}

# -----------------------------------------------------------------------------
Write-Host ""
Write-Host "=== D. SYMBOL NATIVE plugin Linux ==="
foreach ($f in @("mysql_static.so", "streamer.so", "crashdetect.so", "samp_bcrypt.so")) {
    $p2 = Join-Path $DeployRoot "plugins\$f"
    if (-not (Test-Path $p2)) { continue }
    $t = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes($p2))
    $syms = @()
    foreach ($s in @("mysql_tquery", "mysql_format", "mysql_connect", "mysql_error", "cache_num_rows", "cache_get_value_name", "Streamer_Update", "CrashDetect", "bcrypt_hash", "bcrypt_verify")) {
        if ($t.Contains($s)) { $syms += $s }
    }
    Write-Host ("  {0,-20} simbol: {1}" -f $f, ($syms -join ", "))
}

Write-Host ""
Write-Host "=== D2. RUNTIME MySQL: mysql_static.so + log-core.so ==="
$myStatic = Join-Path $DeployRoot "plugins\mysql_static.so"
$myOld = Join-Path $DeployRoot "plugins\mysql.so"
$logCorePlugins = Join-Path $DeployRoot "plugins\log-core.so"
$logCoreRoot = Join-Path $DeployRoot "log-core.so"

if (Test-Path $myOld) {
    Write-Host "  !! plugins/mysql.so MASIH ADA (doblel-load dengan mysql_static.so) -> HARUS DIHAPUS" -ForegroundColor Red
    $allOk = $false
}
else {
    Write-Host "  OK plugins/mysql.so tidak ada (digantikan mysql_static.so)"
}

if (-not (Test-Path $myStatic)) {
    Write-Host "  !! plugins/mysql_static.so HILANG" -ForegroundColor Red
    $allOk = $false
}
else {
    $need = [regex]::Matches([System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes($myStatic)), 'log-core\.so') |
    ForEach-Object { $_.Value } | Sort-Object -Unique
    Write-Host ("  OK plugins/mysql_static.so (" + (Get-Item $myStatic).Length + " B) | butuh: " + ($need -join ", "))
}

foreach ($lc in @($logCorePlugins, $logCoreRoot)) {
    if (Test-Path $lc) {
        Write-Host ("  OK " + $lc.Replace($DeployRoot, ".") + " (" + (Get-Item $lc).Length + " B)")
    }
    else {
        Write-Host ("  !! " + $lc.Replace($DeployRoot, ".") + " HILANG (wajib ada agar mysql_static.so ter-load)") -ForegroundColor Red
        $allOk = $false
    }
}

# config.json harus mReferring plugin mysql_static, bukan "mysql"
$cfgLegacy = (Get-Content (Join-Path $DeployRoot "config.json") -Raw)
if ($cfgLegacy -match '"mysql_static"') {
    Write-Host "  OK config.json pawn.legacy_plugins memakai \"mysql_static\""
}
else {
    Write-Host "  !! config.json pawn.legacy_plugins TIDAK memuat \"mysql_static\"" -ForegroundColor Red
    $allOk = $false
}

Write-Host ""
if ($allOk) { Write-Host "=== HASIL VALIDASI: SEMUA LULUS ===" -ForegroundColor Green }
else { Write-Host "=== HASIL VALIDASI: ADA MASALAH (lihat tanda !! / HILANG!) ===" -ForegroundColor Red }
