<#
.SYNOPSIS
    Uji otomatis PASANG_KOMPONEN_KIRP.bat + PULIHKAN_MOD_ASLI.bat (v2 _kirp_payload)
    di folder sandbox, termasuk skenario modpack bersarang `GTA PVT 4 FS (R1)` dengan
    `SAMPFUNCS.asi`, folder `SAMPFUNCS\`, ENB/ReShade, dan sisa `_kirp_backup` lama.
#>
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class KirpGdiFont {
    [DllImport("gdi32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    public static extern int AddFontResourceExW(string file, uint fl, IntPtr pdv);
    [DllImport("gdi32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    public static extern bool RemoveFontResourceExW(string file, uint fl, IntPtr pdv);
}
"@
$env:KIRP_NO_PAUSE = '1'

$zipPath = 'D:\SERVER_SAMP_CEF\dist-share\KIRP_Client_Patch_03DL_CEF.zip'
if (-not (Test-Path -LiteralPath $zipPath -PathType Leaf)) {
    throw "ZIP v2 tidak ditemukan: $zipPath"
}

$origReg = (Get-ItemProperty -Path 'HKCU:\Software\SAMP' -Name 'gta_sa_exe' -ErrorAction SilentlyContinue).gta_sa_exe
$root = Join-Path ([System.IO.Path]::GetTempPath()) ("kirp_battest_v2_" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $root | Out-Null

$ok1 = $false
$ok2 = $false
$ok3 = $false
$ok4 = $false

try {
    # Ekstrak sekali untuk dipakai ulang di semua uji
    $zipStage = Join-Path $root '_zip'
    [System.IO.Compression.ZipFile]::ExtractToDirectory($zipPath, $zipStage)

    # ------------------------------------------------------------------
    # UJI 1: Folder induk tanpa gta_sa.exe namun punya subfolder `GTA PVT 4 FS (R1)`
    # ------------------------------------------------------------------
    Write-Host '=== UJI 1: Folder induk tanpa gta_sa.exe (deteksi subfolder GTA PVT 4 FS (R1)) ===' -ForegroundColor Cyan
    $u1 = Join-Path $root 'MODPACK FS JUDE V4'
    $u1Sub = Join-Path $u1 'GTA PVT 4 FS (R1)'
    New-Item -ItemType Directory -Force -Path $u1Sub | Out-Null
    Set-Content -Path (Join-Path $u1Sub 'gta_sa.exe') -Value 'dummy'
    Copy-Item -Path (Join-Path $zipStage '*') -Destination $u1 -Recurse -Force

    $ErrorActionPreference = 'Continue'
    $out1 = & cmd.exe /c "`"$u1\PASANG_KOMPONEN_KIRP.bat`"" 2>&1 | Out-String
    $rc1 = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    $ok1 = ($rc1 -ne 0) -and ($out1 -match 'gta_sa\.exe TIDAK ditemukan') -and ($out1 -match 'GTA PVT 4 FS \(R1\)')
    Write-Host ("  UJI 1: " + $(if ($ok1) { 'LULUS' } else { "GAGAL (rc=$rc1)" }))

    # ------------------------------------------------------------------
    # UJI 2: Modpack bersarang `GTA PVT 4 FS (R1)` dengan SAMPFUNCS.asi + SAMPFUNCS\ + ENB/ReShade + sisa _kirp_backup lama
    # ------------------------------------------------------------------
    Write-Host '=== UJI 2: Modpack bersarang GTA PVT 4 FS (R1) + SAMPFUNCS + sisa _kirp_backup lama ===' -ForegroundColor Cyan
    $u2 = Join-Path $root 'nested\GTA PVT 4 FS (R1)'
    New-Item -ItemType Directory -Force -Path (Join-Path $u2 'SAMPFUNCS') | Out-Null
    New-Item -ItemType Directory -Force -Path (Join-Path $u2 'cleo') | Out-Null
    New-Item -ItemType Directory -Force -Path (Join-Path $u2 '_kirp_backup\disabled_mods') | Out-Null

    Set-Content -Path (Join-Path $u2 'gta_sa.exe') -Value 'orig_gta'
    Set-Content -Path (Join-Path $u2 'samp.exe') -Value 'orig_samp_037'
    Set-Content -Path (Join-Path $u2 'samp.dll') -Value 'orig_samp_dll_037'
    Set-Content -Path (Join-Path $u2 'd3d9.dll') -Value 'enb_d3d9'
    Set-Content -Path (Join-Path $u2 'enblocal.ini') -Value '[GLOBAL]'
    Set-Content -Path (Join-Path $u2 'ReShade.ini') -Value "[GENERAL]`r`nIntermediateCachePath=C:\Users\OldAuthorXYZ\AppData\Local\Temp`r`n"
    Set-Content -Path (Join-Path $u2 'SAMPFUNCS.asi') -Value 'sf_037'
    Set-Content -Path (Join-Path $u2 'SAMPFUNCS\plugin.sf') -Value 'sf_plugin'
    Set-Content -Path (Join-Path $u2 'anticrasher037.asi') -Value 'ac_037'
    Set-Content -Path (Join-Path $u2 'cleo\anticrasher037.cs') -Value 'ac_cs'
    Set-Content -Path (Join-Path $u2 'cleo\C_HUD.cs') -Value 'chud_cs'
    Set-Content -Path (Join-Path $u2 'cleo\samp++.cs') -Value 'spp_cs'
    # Sisa _kirp_backup lama (v1 tanpa manifest.json, plus file sisa lama)
    Set-Content -Path (Join-Path $u2 '_kirp_backup\disabled_mods\old_leftover.asi') -Value 'old'

    Copy-Item -Path (Join-Path $zipStage '*') -Destination $u2 -Recurse -Force

    $ErrorActionPreference = 'Continue'
    $out2 = & cmd.exe /c "`"$u2\PASANG_KOMPONEN_KIRP.bat`"" 2>&1 | Out-String
    $rc2 = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'

    $enbKept = (Test-Path -LiteralPath (Join-Path $u2 'd3d9.dll')) -and (Test-Path -LiteralPath (Join-Path $u2 'enblocal.ini'))
    $samparInstalled = Test-Path -LiteralPath (Join-Path $u2 'sampar.dll')
    $sfGone = (-not (Test-Path -LiteralPath (Join-Path $u2 'SAMPFUNCS.asi'))) -and (-not (Test-Path -LiteralPath (Join-Path $u2 'SAMPFUNCS'))) -and (-not (Test-Path -LiteralPath (Join-Path $u2 'cleo\C_HUD.cs'))) -and (-not (Test-Path -LiteralPath (Join-Path $u2 'cleo\samp++.cs')))
    $sfBackedUp = (Test-Path -LiteralPath (Join-Path $u2 '_kirp_backup\disabled_mods\SAMPFUNCS.asi')) -and (Test-Path -LiteralPath (Join-Path $u2 '_kirp_backup\disabled_mods\SAMPFUNCS\plugin.sf')) -and (Test-Path -LiteralPath (Join-Path $u2 '_kirp_backup\disabled_mods\cleo\samp++.cs'))
    $iniFixed = ([System.IO.File]::ReadAllText((Join-Path $u2 'ReShade.ini')) -match 'IntermediateCachePath=%TEMP%\\ReShade')
    $manifestOk = Test-Path -LiteralPath (Join-Path $u2 '_kirp_backup\manifest.json')
    $ok2 = ($rc2 -eq 0) -and $enbKept -and $samparInstalled -and $sfGone -and $sfBackedUp -and $iniFixed -and $manifestOk
    Write-Host ("  UJI 2: " + $(if ($ok2) { 'LULUS' } else { "GAGAL (rc=$rc2 enb=$enbKept sampar=$samparInstalled sfGone=$sfGone sfBak=$sfBackedUp ini=$iniFixed man=$manifestOk)" }))
    if (-not $ok2) { Write-Host $out2 }

    # ------------------------------------------------------------------
    # UJI 3: Pemulihan 1-klik PULIHKAN_MOD_ASLI.bat + pemulihan Registry
    # ------------------------------------------------------------------
    Write-Host '=== UJI 3: PULIHKAN_MOD_ASLI.bat pada folder bersarang ===' -ForegroundColor Cyan
    $ErrorActionPreference = 'Continue'
    $out3 = & cmd.exe /c "`"$u2\PULIHKAN_MOD_ASLI.bat`"" 2>&1 | Out-String
    $rc3 = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'

    $sfRestored = (Test-Path -LiteralPath (Join-Path $u2 'SAMPFUNCS.asi')) -and (Test-Path -LiteralPath (Join-Path $u2 'SAMPFUNCS\plugin.sf')) -and (Test-Path -LiteralPath (Join-Path $u2 'cleo\C_HUD.cs')) -and (Test-Path -LiteralPath (Join-Path $u2 'cleo\samp++.cs')) -and (-not (Test-Path -LiteralPath (Join-Path $u2 'sampar.dll')))
    $sampRestored = ([System.IO.File]::ReadAllText((Join-Path $u2 'samp.exe')).Trim() -eq 'orig_samp_037')
    $iniRestored = ([System.IO.File]::ReadAllText((Join-Path $u2 'ReShade.ini')) -match 'OldAuthorXYZ')
    $backupCleaned = -not (Test-Path -LiteralPath (Join-Path $u2 '_kirp_backup'))
    $afterReg = (Get-ItemProperty -Path 'HKCU:\Software\SAMP' -Name 'gta_sa_exe' -ErrorAction SilentlyContinue).gta_sa_exe
    $regRestored = ($afterReg -eq $origReg)
    $ok3 = ($rc3 -eq 0) -and $sfRestored -and $sampRestored -and $iniRestored -and $backupCleaned -and $regRestored
    Write-Host ("  UJI 3: " + $(if ($ok3) { 'LULUS' } else { "GAGAL (rc=$rc3 sf=$sfRestored samp=$sampRestored ini=$iniRestored bakClean=$backupCleaned reg=$regRestored)" }))
    if (-not $ok3) { Write-Host $out3 }

    # ------------------------------------------------------------------
    # UJI 4: sampaux3.ttf sudah ada & TERKUNCI GDI (font ter-register) —
    #        Move-Item -Force ke backup harus berhasil, payload terpasang,
    #        dan tidak ada error Copy-Item "being used by another process".
    # ------------------------------------------------------------------
    Write-Host '=== UJI 4: sampaux3.ttf terkunci GDI (font ter-register) ===' -ForegroundColor Cyan
    $u4 = Join-Path $root 'fontlock\GTA PVT 4 FS (R1)'
    New-Item -ItemType Directory -Force -Path $u4 | Out-Null
    Set-Content -Path (Join-Path $u4 'gta_sa.exe') -Value 'orig_gta'
    Copy-Item -Path (Join-Path $zipStage '*') -Destination $u4 -Recurse -Force

    # Tulis original sampaux3.ttf berupa font valid (salinan font sistem) agar bisa di-register GDI.
    $sysFont = Get-ChildItem -LiteralPath (Join-Path $env:WINDIR 'Fonts') -Filter '*.ttf' -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -eq $sysFont) { throw 'Tidak ada font .ttf sistem untuk UJI 4.' }
    $u4Font = Join-Path $u4 'sampaux3.ttf'
    Copy-Item -LiteralPath $sysFont.FullName -Destination $u4Font -Force
    $origFontHash = (Get-FileHash -LiteralPath $u4Font -Algorithm SHA256).Hash.ToUpperInvariant()
    $payloadFontHash = (Get-FileHash -LiteralPath (Join-Path $zipStage '_kirp_payload\sampaux3.ttf') -Algorithm SHA256).Hash.ToUpperInvariant()
    $registered = [KirpGdiFont]::AddFontResourceExW($u4Font, 0x10, [IntPtr]::Zero) -gt 0
    try {
        $ErrorActionPreference = 'Continue'
        $out4 = & cmd.exe /c "`"$u4\PASANG_KOMPONEN_KIRP.bat`"" 2>&1 | Out-String
        $rc4 = $LASTEXITCODE
        $ErrorActionPreference = 'Stop'

        $fontBackupPath = Join-Path $u4 '_kirp_backup\original_core\sampaux3.ttf'
        $fontBackupOk = (Test-Path -LiteralPath $fontBackupPath -PathType Leaf) -and
        ((Get-FileHash -LiteralPath $fontBackupPath -Algorithm SHA256).Hash.ToUpperInvariant() -eq $origFontHash) -and
        ($out4 -notmatch 'being used by another process')
        $fontInstalledOk = (Test-Path -LiteralPath $u4Font -PathType Leaf) -and
        ((Get-FileHash -LiteralPath $u4Font -Algorithm SHA256).Hash.ToUpperInvariant() -eq $payloadFontHash)
        $fontManifestOk = (Test-Path -LiteralPath (Join-Path $u4 '_kirp_backup\manifest.json')) -and
        ((Get-Content -LiteralPath (Join-Path $u4 '_kirp_backup\manifest.json') -Raw) -match 'sampaux3\.ttf')
        $ok4 = $registered -and ($rc4 -eq 0) -and $fontBackupOk -and $fontInstalledOk -and $fontManifestOk
        Write-Host ("  UJI 4: " + $(if ($ok4) { 'LULUS' } else { "GAGAL (reg=$registered rc=$rc4 bak=$fontBackupOk inst=$fontInstalledOk man=$fontManifestOk)" }))
        if (-not $ok4) { Write-Host $out4 }
    }
    finally {
        [void][KirpGdiFont]::RemoveFontResourceExW($u4Font, 0x10, [IntPtr]::Zero)
    }
}
finally {
    if ($origReg) {
        Set-ItemProperty -Path 'HKCU:\Software\SAMP' -Name 'gta_sa_exe' -Value $origReg -Type String -ErrorAction SilentlyContinue
    }
    Remove-Item -Recurse -Force $root -ErrorAction SilentlyContinue
}

Write-Host ''
if ($ok1 -and $ok2 -and $ok3 -and $ok4) {
    Write-Host 'TOTAL: SEMUA UJI (4/4) LULUS' -ForegroundColor Green
    exit 0
}
else {
    Write-Host 'TOTAL: ADA UJI GAGAL' -ForegroundColor Red
    exit 1
}
