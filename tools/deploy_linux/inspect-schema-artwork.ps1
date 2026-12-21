# 1) Cek apakah open.mp menolak kunci config asing (melalui log/error strings)
# 2) Cek perilaku port artwork (HTTP server internal)
$ErrorActionPreference = "Stop"
$exeWin = "D:\SERVER_SAMP_CEF\server\omp-server.exe"
$exeLin = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\omp-server"

function Get-Strings([string]$Path, [int]$Min = 4, [int]$Max = 120) {
    $b = [System.IO.File]::ReadAllBytes($Path)
    $t = [System.Text.Encoding]::ASCII.GetString($b)
    foreach ($m in [regex]::Matches($t, "[\x20-\x7E]{$Min,$Max}")) { $m.Value }
}

Write-Host "=== A. Pesan terkait parsing config di omp-server Linux ==="
Get-Strings $exeLin | Where-Object {
    $_ -match '(?i)(config\.json|failed to (read|parse|load) config|invalid config|unknown (key|option|field)|unrecognized)'
} | Sort-Object -Unique | Select-Object -First 25

Write-Host ""
Write-Host "=== B. Pesan artwork di omp-server Linux ==="
Get-Strings $exeLin | Where-Object {
    $_ -match '(?i)artwork'
} | Sort-Object -Unique | Select-Object -First 25

Write-Host ""
Write-Host "=== C. Kunci artwork.* yang dibaca ==="
foreach ($k in @('artwork.enable', 'artwork.cdn', 'artwork.port', 'artwork.models_path', 'artwork.web_server_bind')) {
    $n = (Get-Strings $exeLin | Where-Object { $_ -eq $k }).Count
    Write-Host ("  {0,-24} -> {1}" -f $k, $n)
}

Write-Host ""
Write-Host "=== D. Pesan terkait bind/listen port artwork ==="
Get-Strings $exeLin | Where-Object {
    $_ -match '(?i)(artwork|web server|http server)' -and $_ -match '(?i)(port|bind|listen|start|server)'
} | Sort-Object -Unique | Select-Object -First 25
