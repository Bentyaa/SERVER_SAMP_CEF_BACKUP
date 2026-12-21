<#
.SYNOPSIS
    Verifikasi independen arsip KIRP_Client_Patch_03DL_CEF.zip v2
    (struktur _kirp_payload\, hanya 4 file di root ZIP, SHA-256 file inti,
     dan audit file terlarang seperti .lib/.log/.bak/cache).
#>
[CmdletBinding()]
param(
    [string]$ZipPath = 'D:\SERVER_SAMP_CEF\dist-share\KIRP_Client_Patch_03DL_CEF.zip',
    [string]$Source = 'D:\gta\GTA SAMP ORI',
    [string]$ExpectedHash = '34AF7FDAC5D3A3C4899E75E4CDAAA170B9EB62A2D8B73593D305140249F86156'
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

if (-not (Test-Path -LiteralPath $ZipPath -PathType Leaf)) {
    Write-Host "[FAIL] Arsip tidak ditemukan: $ZipPath" -ForegroundColor Red
    exit 1
}

$zipItem = Get-Item -LiteralPath $ZipPath
Write-Host "=== VERIFIKASI ARSIP v2 ===" -ForegroundColor Cyan
Write-Host "Path   : $($zipItem.FullName)"
Write-Host "Ukuran : $($zipItem.Length) byte ($([math]::Round($zipItem.Length/1MB,2)) MB)"
Write-Host "SHA256 : $((Get-FileHash -LiteralPath $ZipPath -Algorithm SHA256).Hash.ToUpperInvariant())"
Write-Host ""

$zip = [System.IO.Compression.ZipFile]::OpenRead($ZipPath)
try {
    $entries = @($zip.Entries)
    $files = @($entries | Where-Object { $_.Name -ne '' })
    $allOk = $true

    Write-Host "Entri file total : $($files.Count)" -ForegroundColor Cyan
    Write-Host ""

    Write-Host "--- Entri root-level (wajib hanya 4 file) ---" -ForegroundColor Cyan
    $rootFiles = @($files | Where-Object { $_.FullName -notmatch '/' } | Sort-Object FullName)
    foreach ($rf in $rootFiles) {
        Write-Host ("  {0,-28} {1,10:N0} byte" -f $rf.FullName, $rf.Length)
    }
    if ($rootFiles.Count -ne 4) {
        Write-Host "  [FAIL] Jumlah file root bukan 4 ($($rootFiles.Count))" -ForegroundColor Red
        $allOk = $false
    }

    Write-Host ""
    Write-Host "--- Audit file terlarang (.lib/.pdb/.exp/.log/.bak/.old/cache) ---" -ForegroundColor Cyan
    $bad = @($files | Where-Object {
            $_.FullName -match '(?i)(\.lib$|\.pdb$|\.exp$|\.log$|chatlog|screenshot|token|credential|passw|secret|\.bak$|\.old$|\.tmp$|cache/|private_key|\.pem$|\.ini$)' -and
            $_.FullName -notmatch '(?i)^_kirp_payload/cef/locales/' -and
            $_.FullName -notmatch '(?i)^_kirp_payload/cef/vk_swiftshader_icd\.json$'
        })
    if ($bad.Count -gt 0) {
        $bad | ForEach-Object { Write-Host "  [FAIL] File terlarang: $($_.FullName)" -ForegroundColor Red }
        $allOk = $false
    }
    else {
        Write-Host "  [OK] Tidak ada file dev (.lib/.pdb/.exp) maupun log/cache/backup lama." -ForegroundColor Green
    }

    Write-Host ""
    Write-Host "--- SHA-256 file inti di _kirp_payload/ vs SUMBER ---" -ForegroundColor Cyan
    $core = @(
        'gta_sa.exe', 'samp.exe', 'samp.dll', 'sampar.dll', 'samp.saa', 'sampaux3.ttf', 'sampgui.png', 'mouse.png',
        'vorbis.dll', 'vorbisFile.dll', 'vorbisHooked.dll', 'cef.asi',
        'cef/client.dll', 'cef/renderer.exe', 'cef/libcef.dll'
    )
    if ($files | Where-Object { $_.FullName -eq '_kirp_payload/sampvoice.asi' }) {
        $core += 'sampvoice.asi'
        $core += 'bassopus.dll'
    }
    foreach ($c in $core) {
        $zipEntryName = "_kirp_payload/$c"
        $e = $files | Where-Object { $_.FullName -eq $zipEntryName }
        if (-not $e) {
            Write-Host ("  {0,-32} ENTRY HILANG" -f $zipEntryName) -ForegroundColor Red
            $allOk = $false
            continue
        }
        $ms = New-Object System.IO.MemoryStream
        $s = $e.Open(); $s.CopyTo($ms); $s.Dispose()
        $sha = [System.Security.Cryptography.SHA256]::Create()
        $hZip = ([BitConverter]::ToString($sha.ComputeHash($ms.ToArray())) -replace '-', '').ToUpperInvariant()
        $sha.Dispose(); $ms.Dispose()
        $srcPath = Join-Path $Source ($c -replace '/', '\')
        $hSrc = (Get-FileHash -LiteralPath $srcPath -Algorithm SHA256).Hash.ToUpperInvariant()
        $match = if ($hZip -eq $hSrc) { 'SAMA' } else { 'BEDA' }
        if ($hZip -ne $hSrc) { $allOk = $false }
        Write-Host ("  {0,-32} {1,12:N0} B  ZIP={2}  [{3}]" -f $zipEntryName, $e.Length, $hZip.Substring(0, 16), $match)
    }

    $cdll = $files | Where-Object { $_.FullName -eq '_kirp_payload/cef/client.dll' }
    $ms = New-Object System.IO.MemoryStream
    $s = $cdll.Open(); $s.CopyTo($ms); $s.Dispose()
    $sha = [System.Security.Cryptography.SHA256]::Create()
    $h = ([BitConverter]::ToString($sha.ComputeHash($ms.ToArray())) -replace '-', '').ToUpperInvariant()
    $sha.Dispose(); $ms.Dispose()
    Write-Host ""
    Write-Host "SHA-256 _kirp_payload/cef/client.dll: $h"
    if ($h -ne $ExpectedHash) {
        Write-Host "  [FAIL] Tidak cocok dengan hash wajib!" -ForegroundColor Red
        $allOk = $false
    }
    else {
        Write-Host "  [OK] Cocok persis dengan hash wajib." -ForegroundColor Green
    }

    Write-Host ""
    if ($allOk) {
        Write-Host "HASIL: ARSIP v2 VALID & LENGKAP." -ForegroundColor Green
        exit 0
    }
    else {
        Write-Host "HASIL: ADA MASALAH." -ForegroundColor Red
        exit 1
    }
}
finally {
    $zip.Dispose()
}
