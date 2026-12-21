# Cek pesan artwork / C-API / HTTP di log uji + string di $CAPI.so
$ErrorActionPreference = "Stop"

Write-Host "=== Pesan artwork/web/C-API/http di log uji #2 ==="
$hits = Select-String -Path "D:\SERVER_SAMP_CEF\tools\deploy_linux\_cfgtest2\out.log" -Pattern "(?i)artwork|web server|C-API|http server" -ErrorAction SilentlyContinue
if ($hits) {
    $hits | Select-Object -First 20 | ForEach-Object {
        Write-Host ("  L" + $_.LineNumber + ": " + $_.Line.Trim())
    }
}
else {
    Write-Host "  (tidak ada pesan artwork/web di log)"
}

Write-Host ""
Write-Host "=== String kunci di $CAPI.so (Linux) ==="
$bytes = [System.IO.File]::ReadAllBytes("D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\components\`$CAPI.so")
$text = [System.Text.Encoding]::ASCII.GetString($bytes)
foreach ($k in @("artwork", "Artwork", "web_server", "web_server_bind", "models_path", "http")) {
    $n = ([regex]::Matches($text, [regex]::Escape($k))).Count
    Write-Host ("  {0,-20} -> {1}" -f $k, $n)
}

Write-Host ""
Write-Host "=== Kunci artwork.* yang dibaca open.mp (C-API) ==="
foreach ($k in @("artwork.enable", "artwork.cdn", "artwork.port", "artwork.models_path", "artwork.web_server_bind")) {
    $n = ([regex]::Matches($text, [regex]::Escape($k))).Count
    Write-Host ("  {0,-24} -> {1}" -f $k, $n)
}

Write-Host ""
Write-Host "=== Pesan 'Listening' / 'bind' di log uji ==="
$log = Get-Content "D:\SERVER_SAMP_CEF\tools\deploy_linux\_cfgtest2\out.log"
$log | Where-Object { $_ -match "(?i)listen|bind|started on port|server started" } |
Select-Object -First 15 | ForEach-Object { Write-Host ("  " + $_.Trim()) }
