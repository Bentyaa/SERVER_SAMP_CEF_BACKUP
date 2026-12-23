[CmdletBinding()]
param([string]$ApplicationId)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$botDir = Join-Path $repoRoot 'bot'
$dbPath = Join-Path $repoRoot 'server/scriptfiles/db.ini'
$db = @{}
Get-Content -LiteralPath $dbPath | ForEach-Object {
    if ($_ -match '^\s*(\w+)\s*=\s*(.*?)\s*$') {
        $db[$Matches[1]] = $Matches[2]
    }
}

if ($db.hostname -ne '127.0.0.1' -or $db.database -ne 'samp_cef_rp_stage2' -or -not $db.username) {
    throw 'OAuth staging harus menggunakan DB loopback samp_cef_rp_stage2 dari konfigurasi open.mp.'
}
if (Get-NetTCPConnection -LocalPort 3791 -State Listen -ErrorAction SilentlyContinue) {
    throw 'Port OAuth staging 3791 sudah digunakan.'
}

# Test the actual game account before asking for the Discord secret.
$probe = @'
const mysql = require('mysql2/promise');
const db = JSON.parse(require('fs').readFileSync(0, 'utf8').replace(/^\uFEFF/, ''));
(async () => {
    const conn = await mysql.createConnection({
        host: db.hostname, port: Number(db.server_port || 3306),
        user: db.username, password: db.password, database: db.database
    });
    try {
        for (const table of ['auth_sessions', 'evo_tickets', 'admin_reports']) {
            await conn.query('SELECT 1 FROM ' + table + ' LIMIT 0');
        }
    } finally { await conn.end(); }
})().catch(e => { console.error('MariaDB:', e.code, e.errno); process.exit(1); });
'@
Push-Location $botDir
try {
    $db | ConvertTo-Json -Compress | & node.exe -e $probe
    if ($LASTEXITCODE) { throw 'Periksa koneksi dan izin tabel samp_cef_rp_stage2. Error 1142 berarti akses database ditolak.' }
} finally { Pop-Location }

$appId = if ($ApplicationId) { $ApplicationId } else { Read-Host 'Application ID Discord EVOSTATE Local' }
if ($appId -notmatch '^\d{15,22}$') {
    throw 'Application ID Discord tidak valid.'
}
$botEnv = Join-Path $botDir '.env'
$liveAppId = Select-String -LiteralPath $botEnv -Pattern '^DISCORD_CLIENT_ID\s*=\s*(\d+)\s*$' |
    Select-Object -First 1
if ($liveAppId -and $appId -eq $liveAppId.Matches[0].Groups[1].Value) {
    throw 'Gunakan Application ID staging yang berbeda dari aplikasi bot live.'
}
$secret = Read-Host 'Client Secret Discord EVOSTATE Local' -AsSecureString
if ($secret.Length -eq 0) { throw 'Client secret kosong.' }
$secretPtr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secret)

try {
    # .env supplies the existing guild bot credential for role reads. The staging
    # database connection and OAuth app credentials override values from .env.
    $env:DISCORD_CLIENT_ID = $appId
    $env:DISCORD_CLIENT_SECRET = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($secretPtr)
    $env:DISCORD_GUILD_ID = '1564110460700069888'
    $env:VERIFY_ROLE_ID = '1583338431466184745'
    $env:DISCORD_OWNER_ROLE_ID = '1564133160013267024'
    $env:EVO_AUTH_ORIGIN = 'https://auth-stage.novastate.my.id'
    $env:EVO_AUTH_MAINTENANCE = '0'
    $env:DB_HOST = $db.hostname
    $env:DB_PORT = if ($db.server_port) { $db.server_port } else { '3306' }
    $env:DB_NAME = $db.database
    $env:DB_USER = $db.username
    $env:DB_PASSWORD = $db.password

    $logBase = Join-Path $env:TEMP 'evostate-local-oauth'
    $node = (Get-Command node.exe).Source
    $oauth = Start-Process -FilePath $node -ArgumentList 'src/oauth-main.js' -WorkingDirectory $botDir `
        -WindowStyle Hidden -RedirectStandardOutput "$logBase.out" -RedirectStandardError "$logBase.err" -PassThru
    for ($attempt = 0; $attempt -lt 15; $attempt++) {
        if ($oauth.HasExited) { throw "OAuth staging berhenti. Periksa $logBase.err." }
        try {
            $health = Invoke-RestMethod 'http://127.0.0.1:3791/health' -TimeoutSec 2
        } catch {
            Start-Sleep -Seconds 1
            continue
        }
        if (!$health.ready) { throw 'OAuth staging berjalan tetapi tabel atau role gate belum siap.' }
        Write-Host "OAuth staging siap (PID $($oauth.Id))." -ForegroundColor Green
        return
    }
    throw "OAuth staging belum merespons. Periksa $logBase.err."
} finally {
    Remove-Item Env:DISCORD_CLIENT_SECRET, Env:DB_PASSWORD -ErrorAction SilentlyContinue
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($secretPtr)
    $secret.Dispose()
}
