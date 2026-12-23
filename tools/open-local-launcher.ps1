[CmdletBinding()]
param([switch]$CheckOnly)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$launcher = Join-Path $root 'launcher/release/EVOSTATE-Local-0.1.3.exe'
function Test-EvostateReady([string]$Origin) {
    try {
        $reply = Invoke-RestMethod "$Origin/health" -TimeoutSec 4
        return ($reply.ok -eq $true -and $reply.ready -eq $true)
    } catch { return $false }
}
$local = 'http://127.0.0.1:3791'
$stage = 'https://auth-stage.novastate.my.id'
if (!(Test-Path -LiteralPath $launcher)) { throw 'Launcher lokal tidak ditemukan.' }
if (!(Get-NetTCPConnection -State Listen -LocalPort 3306 -ErrorAction SilentlyContinue)) { throw 'Jalankan MySQL XAMPP dahulu.' }
$server = Get-Process omp-server -ErrorAction SilentlyContinue | Where-Object Path -eq (Join-Path $root 'server/omp-server.exe')
if (!$server -or !(Get-NetUDPEndpoint -LocalPort 7777 -OwningProcess $server.Id -ErrorAction SilentlyContinue)) {
    throw 'Jalankan open.mp lokal pada port 7777 dahulu.'
}
$backend = Test-EvostateReady $local
$publicReady = Test-EvostateReady $stage
if ($CheckOnly) {
    Write-Host "Game OK | OAuth lokal $backend | OAuth HTTPS $publicReady"
    return
}
if (!$backend) {
    & "$PSScriptRoot/start-local-oauth.ps1" -ApplicationId 1584974815079563467
}
if (!(Test-EvostateReady $stage)) {
    $running = Get-CimInstance Win32_Process -Filter "Name = 'node.exe'" |
        Where-Object { $_.CommandLine -match 'tunnels\s+run\s+evostate-local-oauth' }
    if (!$running) {
        Start-Process -FilePath (Get-Command npx.cmd).Source -WindowStyle Hidden -WorkingDirectory $root -ArgumentList '--yes --package=cf@1.3.0 cf tunnels run evostate-local-oauth --log-level warn'
    }
    for ($i=0; $i -lt 15; $i++) {
        Start-Sleep -Seconds 2
        if (Test-EvostateReady $stage) { break }
    }
}
if (!(Test-EvostateReady $stage)) { throw 'OAuth HTTPS belum siap. Periksa koneksi tunnel evostate-local-oauth dan login cf CLI.' }
if (!(Get-Process -Name 'EVOSTATE-Local-0.1.3' -ErrorAction SilentlyContinue | Where-Object Path -eq $launcher)) {
    Start-Process -FilePath $launcher -WorkingDirectory (Split-Path $launcher)
}
Write-Host 'Login lokal siap. Klik MAIN di EVOSTATE Local.' -ForegroundColor Green
