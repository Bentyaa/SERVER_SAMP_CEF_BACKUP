# Konfirmasi akhir: (1) mysql.dll load dengan log-core.dll, (2) toolchain Tauri/NSIS
$ErrorActionPreference = "Continue"

Write-Host "=== 1. mysql.dll dengan log-core.dll ( sandbox uji ) ==="
$sandbox = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_mysqltest"
Copy-Item "D:\SERVER_SAMP_CEF\server\log-core.dll" (Join-Path $sandbox "log-core.dll") -Force
$p = Start-Process -FilePath (Join-Path $sandbox "omp-server.exe") -WorkingDirectory $sandbox `
    -RedirectStandardOutput (Join-Path $sandbox "out3.log") -RedirectStandardError (Join-Path $sandbox "err3.log") `
    -PassThru -NoNewWindow
Start-Sleep -Seconds 7
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
Get-Content (Join-Path $sandbox "out3.log") -ErrorAction SilentlyContinue |
Where-Object { $_ -match "(?i)Loading plugin|mysql|Could not load" } | Select-Object -First 10 |
ForEach-Object { Write-Host ("   " + $_.Trim()) }

Write-Host ""
Write-Host "=== 2. mysql_static.so (Linux) dependency check ulang ==="
$mySo = "D:\SERVER_SAMP_CEF\deploy_linux\plugins\mysql_static.so"
if (-not (Test-Path $mySo)) { $mySo = "D:\SERVER_SAMP_CEF\deploy_linux\plugins\mysql.so" }
$b = [System.IO.File]::ReadAllBytes($mySo)
$t = [System.Text.Encoding]::ASCII.GetString($b)
$needs = [regex]::Matches($t, "lib[a-zA-Z0-9_+.\-]*\.so[0-9.]*") | ForEach-Object { $_.Value } | Sort-Object -Unique
Write-Host ("   FILE  : " + $mySo)
Write-Host ("   NEEDS: " + ($needs -join ", "))
Write-Host ("   butuh log-core.so? " + $(if ($needs -contains "log-core.so") { "YA (WAJIB disertakan: plugins/log-core.so + /log-core.so)" } else { "TIDAK -> mandiri penuh" }))
foreach ($lc in @("D:\SERVER_SAMP_CEF\deploy_linux\plugins\log-core.so", "D:\SERVER_SAMP_CEF\deploy_linux\log-core.so")) {
    Write-Host ("   " + $(if (Test-Path $lc) { "ADA   " } else { "HILANG" }) + " " + $lc)
}

Write-Host ""
Write-Host "=== 3. Toolchain Launcher: node/npm/cargo/rustc ==="
foreach ($c in @("node", "npm", "cargo", "rustc")) {
    $cmd = Get-Command $c -ErrorAction SilentlyContinue
    if ($cmd) {
        $v = (& $c --version 2>&1 | Select-Object -First 1)
        Write-Host ("   {0,-6} -> {1}   ({2})" -f $c, $v, $cmd.Source)
    }
    else { Write-Host ("   {0,-6} -> TIDAK ADA" -f $c) }
}

Write-Host ""
Write-Host "=== 4. NSIS / WiX tool Tauri butuh ==="
foreach ($c in @("makensis", "candle", "light")) {
    $cmd = Get-Command $c -ErrorAction SilentlyContinue
    Write-Host ("   {0,-10} -> {1}" -f $c, $(if ($cmd) { $cmd.Source } else { "tidak ada di PATH (Tauri bisa unduh sendiri)" }))
}

Write-Host ""
Write-Host "=== 5. node_modules launcher / tauri CLI ==="
foreach ($d in @("D:\SERVER_SAMP_CEF\launcher\node_modules", "D:\SERVER_SAMP_CEF\launcher\package.json")) {
    Write-Host ("   {0,-46} {1}" -f $d, $(if (Test-Path $d) { "ADA" } else { "BELUM ADA" }))
}
$cache = "$env:LOCALAPPDATA\tauri"
Write-Host ("   cache tauri: " + $(if (Test-Path $cache) { Get-ChildItem $cache -Recurse -Directory -ErrorAction SilentlyContinue | Select-Object -First 5 -ExpandProperty FullName } else { "BELUM ADA" }))

Write-Host ""
Write-Host "=== 6. Rust toolchain & target Tauri ==="
& rustup target list --installed 2>&1 | ForEach-Object { Write-Host ("   " + $_) }
& rustup --version 2>&1 | ForEach-Object { Write-Host ("   " + $_) }
