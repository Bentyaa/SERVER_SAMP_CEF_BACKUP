<#
.SYNOPSIS
    Pemasang & Pemulih Cerdas EVOSTATE Roleplay (SA-MP 0.3.DL-R1 + CEF)
    Mempertahankan ENBSeries, ReShade, Modloader, CLEO, dan .asi aman 100%,
    sambil mengkarantina plugin khusus 0.3.7 secara non-destruktif.
#>
[CmdletBinding()]
param(
    [string]$GtaDir = $PSScriptRoot,
    [switch]$Restore,
    [switch]$NoPause,
    [string]$ExpectedClientHash = '34AF7FDAC5D3A3C4899E75E4CDAAA170B9EB62A2D8B73593D305140249F86156',
    # Daftar SHA-256 (uppercase) untuk sampvoice.asi khusus 0.3.DL-R1 yang terverifikasi aman.
    # sampvoice.asi versi 0.3.7-R1 atau tanpa bassopus.dll tetap dikarantina otomatis.
    [string[]]$AllowedSampVoice03dlSha256 = @()
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

if ([string]::IsNullOrWhiteSpace($GtaDir)) { $GtaDir = $PSScriptRoot }
if ([string]::IsNullOrWhiteSpace($GtaDir)) { $GtaDir = (Get-Location).Path }
$GtaDir = (Resolve-Path -LiteralPath $GtaDir).Path.TrimEnd('\')
$PayloadDir = Join-Path $GtaDir '_kirp_payload'
$BackupRoot = Join-Path $GtaDir '_kirp_backup'
$BackupCore = Join-Path $BackupRoot 'original_core'
$BackupMods = Join-Path $BackupRoot 'disabled_mods'
$BackupCefForeign = Join-Path $BackupMods 'cef_foreign'
$BackupConfigs = Join-Path $BackupRoot 'original_configs'
$ManifestPath = Join-Path $BackupRoot 'manifest.json'

function Write-Ok { param([string]$m) Write-Host "  [OK]     $m" -ForegroundColor Green }
function Write-Info { param([string]$m) Write-Host "  [INFO]   $m" -ForegroundColor Cyan }
function Write-Warn { param([string]$m) Write-Host "  [WARN]   $m" -ForegroundColor Yellow }
function Write-Err { param([string]$m) Write-Host "  [ERROR]  $m" -ForegroundColor Red }
function Write-Keep { param([string]$m) Write-Host "  [AKTIF]  $m" -ForegroundColor Magenta }

function Stop-GameProcesses {
    $names = @('gta_sa', 'samp', 'renderer', 'SoundizeServer')
    $stopped = @()
    foreach ($n in $names) {
        $procs = @(Get-Process -Name $n -ErrorAction SilentlyContinue)
        foreach ($p in $procs) {
            try {
                Stop-Process -Id $p.Id -Force -ErrorAction Stop
                $stopped += "$n (PID $($p.Id))"
            }
            catch {
                Write-Warn "Tidak bisa menutup proses $n (PID $($p.Id)): $($_.Exception.Message)"
            }
        }
    }
    if ($stopped.Count -gt 0) {
        Write-Info ("Proses ditutup: " + ($stopped -join ', '))
        Start-Sleep -Milliseconds 600
    }
}

function Get-Sha256 {
    param([string]$Path)
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant()
}

function Test-IsWhitelistedSampVoice03dl {
    param(
        [string]$RootDir,
        [string[]]$AllowedHashes
    )
    if ($null -eq $AllowedHashes -or $AllowedHashes.Count -eq 0) { return $false }
    $svAsi = Join-Path $RootDir 'sampvoice.asi'
    $bassOpus = Join-Path $RootDir 'bassopus.dll'
    if (-not (Test-Path -LiteralPath $svAsi -PathType Leaf)) { return $false }
    if (-not (Test-Path -LiteralPath $bassOpus -PathType Leaf)) { return $false }
    try {
        $hash = Get-Sha256 $svAsi
        foreach ($h in $AllowedHashes) {
            if (-not [string]::IsNullOrWhiteSpace($h) -and ($h.Trim().ToUpperInvariant() -eq $hash)) {
                return $true
            }
        }
    }
    catch {}
    return $false
}

function Ensure-Dir {
    param([string]$Path)
    if ([string]::IsNullOrWhiteSpace($Path)) { return }
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) {
        New-Item -ItemType Directory -Path $Path -Force | Out-Null
    }
}

function Move-ItemSafely {
    param(
        [string]$Source,
        [string]$Dest
    )
    if ([string]::IsNullOrWhiteSpace($Source) -or [string]::IsNullOrWhiteSpace($Dest)) {
        throw "Move-ItemSafely dipanggil dengan path kosong (Source='$Source', Dest='$Dest')."
    }
    $parent = Split-Path -Parent $Dest
    if (-not [string]::IsNullOrWhiteSpace($parent)) {
        Ensure-Dir $parent
    }
    if (Test-Path -LiteralPath $Dest) {
        Remove-Item -LiteralPath $Dest -Recurse -Force
    }
    Move-Item -LiteralPath $Source -Destination $Dest -Force
}

function Invoke-RestoreMode {
    Write-Host ""
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host "  EVOSTATE ROLEPLAY - PULIHKAN MOD & FILE ASLI" -ForegroundColor Cyan
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host ""

    if (-not (Test-Path -LiteralPath $ManifestPath -PathType Leaf)) {
        Write-Err "File backup manifest tidak ditemukan: $ManifestPath"
        Write-Info "Tidak ada perubahan yang perlu dipulihkan, atau PASANG_KOMPONEN_KIRP.bat belum pernah dijalankan."
        return 1
    }

    Stop-GameProcesses

    $manifest = Get-Content -LiteralPath $ManifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $restoredCount = 0

    # 1. Hapus file baru yang sebelumnya tidak ada di folder pemain
    if ($manifest.PSObject.Properties.Name -contains 'newly_added_files' -and $manifest.newly_added_files) {
        foreach ($rel in @($manifest.newly_added_files)) {
            if ([string]::IsNullOrWhiteSpace([string]$rel)) { continue }
            $target = Join-Path $GtaDir ([string]$rel)
            if (Test-Path -LiteralPath $target -PathType Leaf) {
                Remove-Item -LiteralPath $target -Force -ErrorAction SilentlyContinue
            }
        }
        # Hapus folder cef jika sebelumnya tidak ada dan kini kosong
        if ($manifest.PSObject.Properties.Name -contains 'cef_dir_existed' -and (-not $manifest.cef_dir_existed)) {
            $cefPath = Join-Path $GtaDir 'cef'
            if (Test-Path -LiteralPath $cefPath -PathType Container) {
                Remove-Item -LiteralPath $cefPath -Recurse -Force -ErrorAction SilentlyContinue
            }
        }
    }

    # 2. Pulihkan file inti asli pemain
    if ($manifest.PSObject.Properties.Name -contains 'original_core_files' -and $manifest.original_core_files) {
        foreach ($rel in @($manifest.original_core_files)) {
            if ([string]::IsNullOrWhiteSpace([string]$rel)) { continue }
            $src = Join-Path $BackupCore ([string]$rel)
            $dst = Join-Path $GtaDir ([string]$rel)
            if (Test-Path -LiteralPath $src) {
                Move-ItemSafely -Source $src -Dest $dst
                Write-Ok "Pulihkan inti: $rel"
                $restoredCount++
            }
        }
    }

    # 3. Pulihkan file asing di folder cef\
    if ($manifest.PSObject.Properties.Name -contains 'cef_foreign_items' -and $manifest.cef_foreign_items) {
        foreach ($rel in @($manifest.cef_foreign_items)) {
            if ([string]::IsNullOrWhiteSpace([string]$rel)) { continue }
            $src = Join-Path $BackupCefForeign ([string]$rel)
            $dst = Join-Path (Join-Path $GtaDir 'cef') ([string]$rel)
            if (Test-Path -LiteralPath $src) {
                Move-ItemSafely -Source $src -Dest $dst
                Write-Ok "Pulihkan cef\$rel"
                $restoredCount++
            }
        }
    }

    # 4. Pulihkan konfigurasi yang disanitasi (mis. ReShade.ini)
    if ($manifest.PSObject.Properties.Name -contains 'modified_configs' -and $manifest.modified_configs) {
        foreach ($cfg in @($manifest.modified_configs)) {
            if ($null -eq $cfg -or -not ($cfg.PSObject.Properties.Name -contains 'relative_path')) { continue }
            $rel = [string]$cfg.relative_path
            if ([string]::IsNullOrWhiteSpace($rel)) { continue }
            $src = Join-Path $BackupConfigs $rel
            $dst = Join-Path $GtaDir $rel
            if (Test-Path -LiteralPath $src) {
                Move-ItemSafely -Source $src -Dest $dst
                Write-Ok "Pulihkan konfigurasi: $rel"
                $restoredCount++
            }
        }
    }

    # 5. Pulihkan mod/plugin yang dikarantina
    if ($manifest.PSObject.Properties.Name -contains 'quarantined_items' -and $manifest.quarantined_items) {
        foreach ($item in @($manifest.quarantined_items)) {
            if ($null -eq $item -or -not ($item.PSObject.Properties.Name -contains 'relative_path')) { continue }
            $rel = [string]$item.relative_path
            if ([string]::IsNullOrWhiteSpace($rel)) { continue }
            $src = Join-Path $BackupMods $rel
            $dst = Join-Path $GtaDir $rel
            if (Test-Path -LiteralPath $src) {
                Move-ItemSafely -Source $src -Dest $dst
                Write-Ok "Pulihkan mod: $rel"
                $restoredCount++
            }
        }
    }

    # 6. Pulihkan Registry HKCU:\Software\SAMP\gta_sa_exe
    if ($manifest.PSObject.Properties.Name -contains 'previous_registry_gta_sa_exe') {
        $prevReg = $manifest.previous_registry_gta_sa_exe
        $regPath = 'HKCU:\Software\SAMP'
        if ($null -ne $prevReg -and $prevReg -ne '') {
            if (-not (Test-Path $regPath)) { New-Item -Path $regPath -Force | Out-Null }
            Set-ItemProperty -Path $regPath -Name 'gta_sa_exe' -Value $prevReg -Type String
            Write-Ok "Pulihkan Registry gta_sa_exe -> $prevReg"
        }
        elseif ($manifest.PSObject.Properties.Name -contains 'registry_existed_before' -and (-not $manifest.registry_existed_before)) {
            if (Test-Path $regPath) {
                Remove-ItemProperty -Path $regPath -Name 'gta_sa_exe' -ErrorAction SilentlyContinue
            }
        }
    }

    # 7. Bersihkan folder _kirp_backup
    Remove-Item -LiteralPath $BackupRoot -Recurse -Force -ErrorAction SilentlyContinue

    Write-Host ""
    Write-Host "============================================================" -ForegroundColor Green
    Write-Host "  PEMULIHAN SELESAI ($restoredCount item dipulihkan)." -ForegroundColor Green
    Write-Host "============================================================" -ForegroundColor Green
    return 0
}

function Invoke-InstallMode {
    Write-Host ""
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host "  EVOSTATE ROLEPLAY - PASANG KOMPONEN KIRP (v2 ENB/ReShade)" -ForegroundColor Cyan
    Write-Host "  SA-MP 0.3.DL-R1 + Custom CEF (Port 7022 -> 8022)" -ForegroundColor Cyan
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host ""

    # 1. Validasi lokasi folder GTA
    $gtaExe = Join-Path $GtaDir 'gta_sa.exe'
    if (-not (Test-Path -LiteralPath $gtaExe -PathType Leaf)) {
        Write-Err "gta_sa.exe TIDAK ditemukan di folder ini:"
        Write-Host "           $GtaDir" -ForegroundColor Yellow

        # Deteksi subfolder tingkat-1 (contoh kasus MODPACK FS JUDE V4)
        $subCandidates = @(Get-ChildItem -LiteralPath $GtaDir -Directory -ErrorAction SilentlyContinue | Where-Object {
                Test-Path -LiteralPath (Join-Path $_.FullName 'gta_sa.exe') -PathType Leaf
            })
        if ($subCandidates.Count -gt 0) {
            Write-Host ""
            Write-Warn "Folder GTA sebenarnya terdeteksi di SUBFOLDER berikut:"
            foreach ($sc in $subCandidates) {
                Write-Host "           -> $($sc.FullName)" -ForegroundColor Green
            }
            Write-Host ""
            Write-Info "Ekstrak ulang isi KIRP_Client_Patch_03DL_CEF.zip ke DALAM subfolder di atas,"
            Write-Info "lalu jalankan PASANG_KOMPONEN_KIRP.bat dari sana."
        }
        else {
            Write-Host ""
            Write-Info "Pastikan Anda mengekstrak ZIP ke folder utama GTA yang berisi gta_sa.exe."
        }
        return 1
    }
    Write-Ok "Folder GTA valid: $GtaDir"

    # 2. Validasi folder _kirp_payload
    if (-not (Test-Path -LiteralPath $PayloadDir -PathType Container)) {
        Write-Err "Folder _kirp_payload tidak ditemukan di: $GtaDir"
        Write-Info "Pastikan seluruh isi KIRP_Client_Patch_03DL_CEF.zip (termasuk folder _kirp_payload) ikut diekstrak."
        return 1
    }

    $payloadClientDll = Join-Path $PayloadDir 'cef\client.dll'
    if (-not (Test-Path -LiteralPath $payloadClientDll -PathType Leaf)) {
        Write-Err "Payload tidak lengkap: _kirp_payload\cef\client.dll tidak ditemukan."
        return 1
    }
    $payloadSamparDll = Join-Path $PayloadDir 'sampar.dll'
    if (-not (Test-Path -LiteralPath $payloadSamparDll -PathType Leaf)) {
        Write-Err "Payload tidak lengkap: _kirp_payload\sampar.dll tidak ditemukan (wajib bersama samp.dll 0.3.DL-R1)."
        return 1
    }
    $actualHash = Get-Sha256 $payloadClientDll
    if ($actualHash -ne $ExpectedClientHash) {
        Write-Err "Hash _kirp_payload\cef\client.dll tidak cocok!"
        Write-Host "           Aktual  : $actualHash" -ForegroundColor Red
        Write-Host "           Harusan : $ExpectedClientHash" -ForegroundColor Red
        return 1
    }
    Write-Ok "Payload CEF terverifikasi (SHA-256: $($actualHash.Substring(0,16))...)."

    # 3. Tutup proses yang mungkin mengunci file
    Stop-GameProcesses

    # 4. Muat manifest lama jika pernah dijalankan sebelumnya (idempoten)
    Ensure-Dir $BackupRoot
    Ensure-Dir $BackupCore
    Ensure-Dir $BackupMods
    Ensure-Dir $BackupConfigs

    $existingManifest = $null
    if (Test-Path -LiteralPath $ManifestPath -PathType Leaf) {
        try {
            $existingManifest = Get-Content -LiteralPath $ManifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
        }
        catch {
            $existingManifest = $null
        }
    }

    $originalCoreFiles = New-Object System.Collections.Generic.List[string]
    $newlyAddedFiles = New-Object System.Collections.Generic.List[string]
    $cefForeignItems = New-Object System.Collections.Generic.List[string]
    $quarantinedItems = New-Object System.Collections.Generic.List[object]
    $modifiedConfigs = New-Object System.Collections.Generic.List[object]

    $cefDirExisted = Test-Path -LiteralPath (Join-Path $GtaDir 'cef') -PathType Container
    $regPath = 'HKCU:\Software\SAMP'
    $prevRegVal = ''
    $regExistedBefore = $false
    try {
        if (Test-Path $regPath) {
            $prop = Get-ItemProperty -Path $regPath -Name 'gta_sa_exe' -ErrorAction SilentlyContinue
            if ($null -ne $prop -and $null -ne $prop.gta_sa_exe) {
                $prevRegVal = [string]$prop.gta_sa_exe
                $regExistedBefore = $true
            }
        }
    }
    catch {}

    if ($null -ne $existingManifest) {
        if ($existingManifest.PSObject.Properties.Name -contains 'cef_dir_existed') {
            $cefDirExisted = [bool]$existingManifest.cef_dir_existed
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'previous_registry_gta_sa_exe') {
            $prevRegVal = [string]$existingManifest.previous_registry_gta_sa_exe
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'registry_existed_before') {
            $regExistedBefore = [bool]$existingManifest.registry_existed_before
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'original_core_files') {
            foreach ($x in @($existingManifest.original_core_files)) { if (-not [string]::IsNullOrWhiteSpace([string]$x)) { $originalCoreFiles.Add([string]$x) } }
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'newly_added_files') {
            foreach ($x in @($existingManifest.newly_added_files)) { if (-not [string]::IsNullOrWhiteSpace([string]$x)) { $newlyAddedFiles.Add([string]$x) } }
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'cef_foreign_items') {
            foreach ($x in @($existingManifest.cef_foreign_items)) { if (-not [string]::IsNullOrWhiteSpace([string]$x)) { $cefForeignItems.Add([string]$x) } }
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'quarantined_items') {
            foreach ($x in @($existingManifest.quarantined_items)) { if ($null -ne $x) { $quarantinedItems.Add($x) } }
        }
        if ($existingManifest.PSObject.Properties.Name -contains 'modified_configs') {
            foreach ($x in @($existingManifest.modified_configs)) { if ($null -ne $x) { $modifiedConfigs.Add($x) } }
        }
    }

    # 5. Backup file inti asli & salin seluruh file dari _kirp_payload\
    Write-Host ""
    Write-Info "Memasang file inti SA-MP 0.3.DL-R1 + CEF dari _kirp_payload\ ..."
    $payloadFiles = @(Get-ChildItem -LiteralPath $PayloadDir -Recurse -File)
    $payloadRelSet = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)

    foreach ($pf in $payloadFiles) {
        $rel = $pf.FullName.Substring($PayloadDir.Length + 1)
        [void]$payloadRelSet.Add($rel)

        $dst = Join-Path $GtaDir $rel
        $bak = Join-Path $BackupCore $rel
        $dstParent = Split-Path -Parent $dst
        if (-not [string]::IsNullOrWhiteSpace($dstParent)) { Ensure-Dir $dstParent }

        $dstExists = Test-Path -LiteralPath $dst -PathType Leaf
        $dstMovedToBackup = $false

        if ($dstExists) {
            if (-not (Test-Path -LiteralPath $bak -PathType Leaf) -and -not ($newlyAddedFiles -contains $rel)) {
                $bakParent = Split-Path -Parent $bak
                if (-not [string]::IsNullOrWhiteSpace($bakParent)) { Ensure-Dir $bakParent }

                # Pindahkan (Move-Item -Force) lebih dulu, bukan Copy-Item:
                # Windows GDI mengizinkan rename/move file .ttf yang masih ter-register di tabel
                # font (mis. sampaux3.ttf) walaupun menolak Copy-Item -Force ke file yang sama.
                try {
                    Move-Item -LiteralPath $dst -Destination $bak -Force -ErrorAction Stop
                    $dstMovedToBackup = $true
                }
                catch {
                    Write-Warn "Move backup gagal untuk $rel ($($_.Exception.Message)); mencoba Copy-Item."
                    try {
                        Copy-Item -LiteralPath $dst -Destination $bak -Force -ErrorAction Stop
                    }
                    catch {
                        Write-Warn "Backup awal $rel dilewati: $($_.Exception.Message)"
                    }
                }
                if ((Test-Path -LiteralPath $bak -PathType Leaf) -and (-not ($originalCoreFiles -contains $rel))) {
                    $originalCoreFiles.Add($rel)
                }
            }
        }
        else {
            if (-not ($newlyAddedFiles -contains $rel) -and -not ($originalCoreFiles -contains $rel)) {
                $newlyAddedFiles.Add($rel)
            }
        }

        if (-not $dstMovedToBackup -and (Test-Path -LiteralPath $dst -PathType Leaf)) {
            # Tujuan masih ada di tempat: file terkunci (mis. font GDI aktif) dengan isi yang
            # sudah identik payload -> lewati tanpa error.
            try {
                if ((Get-Sha256 $dst) -eq (Get-Sha256 $pf.FullName)) {
                    Write-Info "Lewati $rel (hash sudah identik dengan payload)."
                    continue
                }
            }
            catch {}
        }

        try {
            Copy-Item -LiteralPath $pf.FullName -Destination $dst -Force -ErrorAction Stop
        }
        catch {
            $srcHash = Get-Sha256 $pf.FullName
            $dstIdentical = $false
            try {
                if ((Test-Path -LiteralPath $dst -PathType Leaf) -and ((Get-Sha256 $dst) -eq $srcHash)) {
                    $dstIdentical = $true
                }
            }
            catch {}
            if ($dstIdentical) {
                Write-Info "File terkunci namun sudah identik dengan payload, dilewati: $rel"
            }
            else {
                if ($dstMovedToBackup -and (Test-Path -LiteralPath $bak -PathType Leaf) -and (-not (Test-Path -LiteralPath $dst -PathType Leaf))) {
                    try {
                        Move-Item -LiteralPath $bak -Destination $dst -Force -ErrorAction Stop
                        [void]$originalCoreFiles.Remove($rel)
                    }
                    catch {}
                }
                throw "Gagal menyalin payload '$rel' -> '$dst': $($_.Exception.Message)"
            }
        }
    }
    Write-Ok "$($payloadFiles.Count) file inti & runtime CEF terpasang."

    # 6. Bersihkan file asing di dalam folder cef\ (mis. sisa CEF lama/dev)
    $cefDir = Join-Path $GtaDir 'cef'
    if (Test-Path -LiteralPath $cefDir -PathType Container) {
        $existingCefFiles = @(Get-ChildItem -LiteralPath $cefDir -Recurse -File)
        foreach ($cf in $existingCefFiles) {
            $relFromGta = $cf.FullName.Substring($GtaDir.Length + 1)
            if (-not $payloadRelSet.Contains($relFromGta)) {
                $relFromCef = $cf.FullName.Substring($cefDir.Length + 1)
                $bakDst = Join-Path $BackupCefForeign $relFromCef
                Move-ItemSafely -Source $cf.FullName -Dest $bakDst
                if (-not ($cefForeignItems -contains $relFromCef)) {
                    $cefForeignItems.Add($relFromCef)
                }
                Write-Warn "Karantina file asing di cef\: $relFromCef"
            }
        }
    }

    # 7. Deteksi & Pertahankan ENBSeries / ReShade (100% AKTIF)
    Write-Host ""
    Write-Info "Memeriksa mod grafis (ENBSeries & ReShade) ..."
    $hasEnb = (Test-Path -LiteralPath (Join-Path $GtaDir 'enbseries.ini')) -or
    (Test-Path -LiteralPath (Join-Path $GtaDir 'enblocal.ini')) -or
    (Test-Path -LiteralPath (Join-Path $GtaDir 'enbseries.asi')) -or
    (Test-Path -LiteralPath (Join-Path $GtaDir 'enbseries') -PathType Container)
    $hasReshade = (Test-Path -LiteralPath (Join-Path $GtaDir 'ReShade.ini')) -or
    (Test-Path -LiteralPath (Join-Path $GtaDir 'reshade-shaders') -PathType Container) -or
    (Test-Path -LiteralPath (Join-Path $GtaDir 'dxgi.dll'))
    $hasLocalD3d9 = Test-Path -LiteralPath (Join-Path $GtaDir 'd3d9.dll') -PathType Leaf

    if ($hasEnb) { Write-Keep "ENBSeries terdeteksi -> DIPERTAHANKAN AKTIF (kompatibel via System D3D9 hook)." }
    if ($hasReshade) { Write-Keep "ReShade terdeteksi -> DIPERTAHANKAN AKTIF." }
    if ($hasLocalD3d9 -and (-not $hasEnb) -and (-not $hasReshade)) {
        Write-Keep "Wrapper grafis d3d9.dll lokal terdeteksi -> DIPERTAHANKAN AKTIF."
    }
    if (-not $hasEnb -and -not $hasReshade -and -not $hasLocalD3d9) {
        Write-Info "Tidak ada ENB/ReShade lokal (mode vanilla DirectX 9)."
    }

    # 8. Karantina Selektif Non-Destruktif (Kategori C: khusus 0.3.7 / konflik CEF)
    Write-Host ""
    Write-Info "Memeriksa plugin khusus 0.3.7 / konflik CEF ..."

    $blacklistFiles = [ordered]@{
        'SAMPFUNCS.asi'          = 'Plugin khusus SA-MP 0.3.7 (crash di 0.3.DL-R1)'
        'anticrasher037.asi'     = 'Patch memori SA-MP 0.3.7 (crash di 0.3.DL-R1)'
        'sampvoice.asi'          = 'Plugin voice SA-MP 0.3.7 (bentrok dengan 0.3.DL-R1)'
        'SAMP-GPS.asi'           = 'Plugin GPS SA-MP 0.3.7 (bentrok dengan 0.3.DL-R1)'
        'samp-client-compat.asi' = 'Hook kompatibilitas SA-MP bentrok dengan CEF 0.3.DL-R1'
        'SAMPGraphicRestore.asi' = 'Rawan bentrok hook D3D9 dengan CEF'
        'V_HUD_by_DK22Pac.asi'   = 'Custom HUD bentrok dengan HUD CEF KIRP'
        'samp.asi'               = 'Plugin SA-MP bentrok dengan 0.3.DL-R1'
        'rcon.asi'               = 'Plugin tambahan tidak kompatibel'
        'BulletTrace.asi'        = 'Terikat offset memori SA-MP 0.3.7'
        'crashes.asi'            = 'Crash-handler lama bentrok dengan 0.3.DL-R1 + CEF'
        'crashes.cfg'            = 'Konfigurasi crashes.asi'
        'InterfaceEditor.asi'    = 'Modifikasi HUD bentrok dengan UI CEF KIRP'
        'InterfaceEditor.ini'    = 'Konfigurasi InterfaceEditor.asi'
        'dinput8.dll'                   = 'ASI Loader ganda (sudah memakai vorbisFile.dll + vorbisHooked.dll)'
        'cleo\anticrasher037.cs'        = 'Skrip CLEO anticrasher khusus 0.3.7'
        'cleo\C_HUD.cs'                 = 'Skrip CLEO custom HUD/SAMPFUNCS (hang/bentrok HUD CEF di 0.3.DL-R1)'
        'cleo\damageinformer.cs'        = 'Skrip CLEO damage informer khusus 0.3.7/SAMPFUNCS (crash di 0.3.DL-R1)'
        'cleo\Health by SampHack.cs'    = 'Skrip CLEO HUD HP khusus 0.3.7/SAMPFUNCS (hang loading di 0.3.DL-R1)'
        'cleo\Render.cs'                = 'Skrip CLEO render helper SAMPFUNCS (hang loading tanpa SAMPFUNCS.asi)'
        'cleo\samp++.cs'                = 'Skrip CLEO SAMPFUNCS 0AFA/0AF8 (hang loading tanpa SAMPFUNCS.asi)'
    }

    $blacklistDirs = [ordered]@{
        'SAMPFUNCS'        = 'Folder plugin SAMPFUNCS khusus 0.3.7'
        'sampvoice_custom' = 'Folder plugin sampvoice khusus 0.3.7'
    }

    $newQuarantineCount = 0

    $sampVoice03dlAllowed = Test-IsWhitelistedSampVoice03dl -RootDir $GtaDir -AllowedHashes $AllowedSampVoice03dlSha256
    if ($sampVoice03dlAllowed) {
        Write-Keep "sampvoice.asi (0.3.DL-R1 terverifikasi SHA-256 + bassopus.dll) -> DIPERTAHANKAN AKTIF."
    }

    foreach ($kv in $blacklistFiles.GetEnumerator()) {
        $rel = $kv.Key
        if ($sampVoice03dlAllowed -and ($rel -ieq 'sampvoice.asi')) {
            continue
        }
        $full = Join-Path $GtaDir $rel
        if (Test-Path -LiteralPath $full -PathType Leaf) {
            $dst = Join-Path $BackupMods $rel
            Move-ItemSafely -Source $full -Dest $dst
            $quarantinedItems.Add([pscustomobject]@{
                    relative_path = $rel
                    kind          = 'file'
                    reason        = $kv.Value
                    timestamp     = (Get-Date).ToString('o')
                })
            Write-Warn "Karantina file: $rel ($($kv.Value))"
            $newQuarantineCount++
        }
    }

    foreach ($kv in $blacklistDirs.GetEnumerator()) {
        $rel = $kv.Key
        $full = Join-Path $GtaDir $rel
        if (Test-Path -LiteralPath $full -PathType Container) {
            $dst = Join-Path $BackupMods $rel
            Move-ItemSafely -Source $full -Dest $dst
            $quarantinedItems.Add([pscustomobject]@{
                    relative_path = $rel
                    kind          = 'directory'
                    reason        = $kv.Value
                    timestamp     = (Get-Date).ToString('o')
                })
            Write-Warn "Karantina folder: $rel\ ($($kv.Value))"
            $newQuarantineCount++
        }
    }

    # Heuristik aman: cek file .asi lain di root (kecuali cef.asi, modloader.asi, CLEO.asi, enbseries.asi)
    $protectedAsi = @('cef.asi', 'modloader.asi', 'cleo.asi', 'enbseries.asi')
    if ($sampVoice03dlAllowed) { $protectedAsi += 'sampvoice.asi' }
    $rootAsis = @(Get-ChildItem -LiteralPath $GtaDir -Filter '*.asi' -File -ErrorAction SilentlyContinue)
    foreach ($asi in $rootAsis) {
        if ($protectedAsi -contains $asi.Name.ToLowerInvariant()) { continue }
        $reason = $null
        if ($asi.Name -match '(?i)(sampfuncs|anticrasher|037|sampvoice|samp.?gps)') {
            $reason = 'Nama plugin mengindikasikan ketergantungan SA-MP 0.3.7'
        }
        else {
            try {
                if ($asi.Length -le 2MB) {
                    $bytes = [System.IO.File]::ReadAllBytes($asi.FullName)
                    $ascii = [System.Text.Encoding]::ASCII.GetString($bytes)
                    if ($ascii -match 'SAMPFUNCS\.asi|SFPlugin|0\.3\.7-R1') {
                        $reason = 'Signature biner mengindikasikan plugin khusus SA-MP 0.3.7'
                    }
                }
            }
            catch {}
        }
        if ($reason) {
            $dst = Join-Path $BackupMods $asi.Name
            Move-ItemSafely -Source $asi.FullName -Dest $dst
            $quarantinedItems.Add([pscustomobject]@{
                    relative_path = $asi.Name
                    kind          = 'file'
                    reason        = $reason
                    timestamp     = (Get-Date).ToString('o')
                })
            Write-Warn "Karantina heuristik: $($asi.Name) ($reason)"
            $newQuarantineCount++
        }
    }

    if ($newQuarantineCount -eq 0) {
        Write-Ok "Tidak ada plugin konflik 0.3.7 baru yang ditemukan."
    }

    # 9. Sanitasi ReShade.ini (perbaiki IntermediateCachePath hardcoded milik pembuat modpack)
    $reshadeIni = Join-Path $GtaDir 'ReShade.ini'
    if (Test-Path -LiteralPath $reshadeIni -PathType Leaf) {
        $rawIni = [System.IO.File]::ReadAllText($reshadeIni)
        $m = [regex]::Match($rawIni, '(?m)^IntermediateCachePath=(.+)$')
        if ($m.Success) {
            $curVal = $m.Groups[1].Value.Trim()
            if ($curVal -match '^[A-Za-z]:\\Users\\' -and (-not (Test-Path -LiteralPath $curVal -PathType Container))) {
                $bakIni = Join-Path $BackupConfigs 'ReShade.ini'
                if (-not (Test-Path -LiteralPath $bakIni -PathType Leaf)) {
                    Copy-Item -LiteralPath $reshadeIni -Destination $bakIni -Force
                }
                $newIni = [regex]::Replace($rawIni, '(?m)^IntermediateCachePath=.*$', 'IntermediateCachePath=%TEMP%\ReShade')
                [System.IO.File]::WriteAllText($reshadeIni, $newIni, (New-Object System.Text.UTF8Encoding($false)))
                $alreadyRecorded = $false
                foreach ($mc in $modifiedConfigs) { if ($mc.relative_path -eq 'ReShade.ini') { $alreadyRecorded = $true } }
                if (-not $alreadyRecorded) {
                    $modifiedConfigs.Add([pscustomobject]@{
                            relative_path = 'ReShade.ini'
                            change        = "IntermediateCachePath: $curVal -> %TEMP%\ReShade"
                            timestamp     = (Get-Date).ToString('o')
                        })
                }
                Write-Ok "Sanitasi ReShade.ini: IntermediateCachePath diubah ke %TEMP%\ReShade"
            }
        }
    }

    # 10. Perbarui Registry HKCU:\Software\SAMP\gta_sa_exe
    try {
        if (-not (Test-Path $regPath)) {
            New-Item -Path $regPath -Force | Out-Null
        }
        Set-ItemProperty -Path $regPath -Name 'gta_sa_exe' -Value $gtaExe -Type String
        Write-Ok "Registry HKCU:\Software\SAMP\gta_sa_exe -> $gtaExe"
    }
    catch {
        Write-Warn "Gagal memperbarui Registry SA-MP: $($_.Exception.Message)"
    }

    # 11. Simpan _kirp_backup\manifest.json (skema v2)
    $manifestObj = [ordered]@{
        schema_version               = 2
        updated_at                   = (Get-Date).ToString('o')
        gta_dir                      = $GtaDir
        client_dll_sha256            = $actualHash
        cef_dir_existed              = [bool]$cefDirExisted
        registry_existed_before      = [bool]$regExistedBefore
        previous_registry_gta_sa_exe = [string]$prevRegVal
        original_core_files          = $originalCoreFiles.ToArray()
        newly_added_files            = $newlyAddedFiles.ToArray()
        cef_foreign_items            = $cefForeignItems.ToArray()
        quarantined_items            = $quarantinedItems.ToArray()
        modified_configs             = $modifiedConfigs.ToArray()
    }
    $jsonText = $manifestObj | ConvertTo-Json -Depth 6
    [System.IO.File]::WriteAllText($ManifestPath, $jsonText, (New-Object System.Text.UTF8Encoding($false)))

    Write-Host ""
    Write-Host "============================================================" -ForegroundColor Green
    Write-Host "  PEMASANGAN SELESAI!" -ForegroundColor Green
    Write-Host "============================================================" -ForegroundColor Green
    Write-Host "  Folder GTA       : $GtaDir"
    Write-Host "  SA-MP & CEF      : 0.3.DL-R1 + Custom CEF (ENB/ReShade Ready)"
    Write-Host "  Mod dikarantina  : $($quarantinedItems.Count) item -> _kirp_backup\disabled_mods\"
    Write-Host "  Pemulihan 1-klik : jalankan PULIHKAN_MOD_ASLI.bat kapan saja."
    Write-Host ""
    Write-Host "  LANGKAH BERIKUTNYA:" -ForegroundColor Cyan
    Write-Host "    1. Buka Launcher EVOSTATE Roleplay (atau samp.exe 0.3.DL-R1)."
    Write-Host "    2. Arahkan folder GTA ke: $GtaDir"
    Write-Host "    3. Klik MAIN SEKARANG."
    Write-Host ""
    return 0
}

$code = 0
try {
    if ($Restore) {
        $code = Invoke-RestoreMode
    }
    else {
        $code = Invoke-InstallMode
    }
}
catch {
    Write-Host ""
    Write-Host "[ERROR] $($_.Exception.Message)" -ForegroundColor Red
    if ($_.InvocationInfo -and $_.InvocationInfo.ScriptLineNumber) {
        Write-Host "        (Baris $($_.InvocationInfo.ScriptLineNumber): $($_.InvocationInfo.Line.Trim()))" -ForegroundColor DarkGray
    }
    $code = 1
}

if (-not $NoPause -and $env:KIRP_NO_PAUSE -ne '1') {
    Write-Host ""
    Write-Host "Tekan tombol apa saja untuk menutup jendela ini..." -ForegroundColor DarkGray
    try {
        $null = $Host.UI.RawUI.ReadKey('NoEcho,IncludeKeyDown')
    }
    catch {
        Read-Host "Tekan ENTER untuk menutup" | Out-Null
    }
}
exit $code
