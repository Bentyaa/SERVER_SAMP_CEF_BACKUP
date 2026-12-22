<#
.SYNOPSIS
    Sinkronisasi otomatis non-destruktif dari workspace kerja (D:\SERVER_SAMP_CEF & D:\omp-cef-custom)
    ke folder hub terpusat D:\New-Project\PROJECT-SAMP-EVOSTATE\.

.DESCRIPTION
    - Kompatibel dengan Windows PowerShell 5.1 (powershell.exe) maupun PowerShell 7+ (pwsh).
    - Tidak pernah menyentuh folder 99-PRIVATE-DO-NOT-SHARE\ atau mencetak rahasia apa pun.
    - Aman dipanggil dari .git/hooks/post-commit (membersihkan env GIT_* warisan hook, tidak gagal keras).
    - Mendukung mode -DryRun (0 perubahan file, Git cermin, maupun SYNC_LOG.md).
#>
[CmdletBinding()]
param(
    [ValidateSet("commit", "push", "deploy", "release", "manual")]
    [string]$Event = "manual",

    [ValidateSet("server", "cef", "all")]
    [string]$Repo = "server",

    [string]$HubPath = "",

    [string]$ServerSrcPath = "D:\SERVER_SAMP_CEF",
    [string]$CefSrcPath = "D:\omp-cef-custom",

    [string]$ProductionMainAmx = "",
    [string]$ProductionClientDll = "",
    [string]$ExpectedSha256 = "",
    [string]$ExpectedClientSha256 = "",
    [string]$BackupTag = "",

    [string]$SyncLauncherPlayer = "",
    [string]$SyncLauncherDev = "",
    [string]$ExpectedPlayerSha256 = "",
    [string]$ExpectedDevSha256 = "",

    [switch]$DryRun
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

# Bersihkan variabel environment Git yang diwariskan saat dipanggil dari .git/hooks/post-commit
foreach ($gv in @(
    "GIT_DIR",
    "GIT_WORK_TREE",
    "GIT_INDEX_FILE",
    "GIT_OBJECT_DIRECTORY",
    "GIT_ALTERNATE_OBJECT_DIRECTORIES",
    "GIT_QUARANTINE_PATH",
    "GIT_PREFIX"
)) {
    Remove-Item "Env:$gv" -ErrorAction SilentlyContinue
}

if ([string]::IsNullOrWhiteSpace($HubPath)) {
    if (-not [string]::IsNullOrWhiteSpace($env:EVOSTATE_HUB_DIR)) {
        $HubPath = $env:EVOSTATE_HUB_DIR
    } else {
        $HubPath = "D:\New-Project\PROJECT-SAMP-EVOSTATE"
    }
}

if (-not (Test-Path -LiteralPath $HubPath)) {
    Write-Host "[SYNC-HUB][INFO] Hub tidak ditemukan di '$HubPath'; lewati sinkronisasi."
    exit 0
}

function Get-WibTimestamp {
    $utcNow = [DateTime]::UtcNow
    $wib = $utcNow.AddHours(7)
    return ($wib.ToString("yyyy-MM-dd HH:mm:ss") + " WIB")
}

function Invoke-GitCmd {
    param(
        [string]$WorkDir,
        [string[]]$GitArgs
    )
    $out = & git -C $WorkDir @GitArgs 2>&1
    $ec = $LASTEXITCODE
    return [PSCustomObject]@{
        ExitCode = $ec
        Output   = ($out -join "`n").Trim()
    }
}

function Verify-ArtifactFile {
    param(
        [string]$PathToFile,
        [string]$ExpectedHash,
        [string]$Label
    )
    if (-not (Test-Path -LiteralPath $PathToFile -PathType Leaf)) {
        throw "Artefak $Label tidak ditemukan: $PathToFile"
    }
    $actual = (Get-FileHash -LiteralPath $PathToFile -Algorithm SHA256).Hash.ToUpperInvariant()
    if (-not [string]::IsNullOrWhiteSpace($ExpectedHash)) {
        $normExp = $ExpectedHash.Trim().ToUpperInvariant()
        if ($actual -ne $normExp) {
            throw "SHA-256 $Label TIDAK COCOK! Diharapkan=$normExp, Aktual=$actual"
        }
    }
    return $actual
}

function Update-ReleaseSha256Sums {
    param([string]$HubRoot)
    $pubDir = Join-Path $HubRoot "02-RELEASES\PUBLIK-PLAYER"
    $devDir = Join-Path $HubRoot "02-RELEASES\INTERNAL-DEV"
    $srvDir = Join-Path $HubRoot "02-RELEASES\SERVER-ARTIFACTS"

    $targets = @()
    foreach ($f in @("main.amx", "client.dll")) {
        $p = Join-Path $srvDir $f
        if (Test-Path -LiteralPath $p -PathType Leaf) { $targets += $p }
    }
    if (Test-Path -LiteralPath $pubDir) {
        $targets += (Get-ChildItem -LiteralPath $pubDir -File -Filter "*.exe" | Sort-Object Name | ForEach-Object { $_.FullName })
    }
    if (Test-Path -LiteralPath $devDir) {
        $targets += (Get-ChildItem -LiteralPath $devDir -File -Filter "*.exe" | Sort-Object Name | ForEach-Object { $_.FullName })
    }

    $lines = @()
    foreach ($tf in $targets) {
        $h = (Get-FileHash -LiteralPath $tf -Algorithm SHA256).Hash.ToUpperInvariant()
        $rel = $tf.Substring($HubRoot.Length + 1).Replace("\", "/")
        $lines += "$h  $rel"
    }
    $sumsFile = Join-Path $srvDir "SHA256SUMS.txt"
    Set-Content -LiteralPath $sumsFile -Value ($lines -join "`r`n") -Encoding UTF8
}

function Test-HubLeakFree {
    param([string]$HubRoot)

    $skipDirNames = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
    foreach ($sd in @(".git", "node_modules", "target", "build", "deps", "vcpkg", "dist", "dist-share", "vendor")) {
        [void]$skipDirNames.Add($sd)
    }

    $anomalies = New-Object System.Collections.Generic.List[string]

    # Cek folder AETHER tidak boleh masuk ke 01-REPOS\SERVER_SAMP_CEF\tools\ai-tester
    $aetherInRepo = Join-Path $HubRoot "01-REPOS\SERVER_SAMP_CEF\tools\ai-tester"
    if (Test-Path -LiteralPath $aetherInRepo) {
        $anomalies.Add("Folder AETHER ditemukan di 01-REPOS: $aetherInRepo")
    }

    # Cek config.json lokal terlarang di 01-REPOS\SERVER_SAMP_CEF
    foreach ($badCfg in @(
        "01-REPOS\SERVER_SAMP_CEF\server\config.json",
        "01-REPOS\SERVER_SAMP_CEF\deploy_linux\config.json",
        "01-REPOS\SERVER_SAMP_CEF\tools\deploy_linux\_validate\config.json"
    )) {
        $fullBad = Join-Path $HubRoot $badCfg
        if (Test-Path -LiteralPath $fullBad) {
            $anomalies.Add("Config lokal sensitif ditemukan: $fullBad")
        }
    }

    $checkRoots = @(
        "00-DOKUMENTASI-HANDOFF",
        "01-REPOS",
        "02-RELEASES",
        "03-ASSETS-DAN-MAPPING",
        "04-TOOLS-DAN-SCRIPTS",
        "05-ARSIP-AETHER-NON-MAIN"
    )

    $queue = New-Object System.Collections.Generic.Queue[string]
    foreach ($cr in $checkRoots) {
        $p = Join-Path $HubRoot $cr
        if (Test-Path -LiteralPath $p -PathType Container) {
            $queue.Enqueue($p)
        }
    }

    while ($queue.Count -gt 0) {
        $cur = $queue.Dequeue()
        $entries = @(Get-ChildItem -LiteralPath $cur -Force -ErrorAction SilentlyContinue)
        foreach ($e in $entries) {
            if ($e.PSIsContainer) {
                if (-not $skipDirNames.Contains($e.Name)) {
                    $queue.Enqueue($e.FullName)
                }
            } else {
                $n = $e.Name
                $isBad = $false
                if ($n -ieq ".env" -or ($n -ilike ".env.*" -and $n -inotlike "*.example")) { $isBad = $true }
                elseif ($n -ieq "db.ini" -or $n -ieq "svlog.txt" -or $n -ieq ".dev.vars" -or $n -ieq "id_rsa") { $isBad = $true }
                elseif ($n -imatch "\.(key|pem)$") { $isBad = $true }

                if ($isBad) {
                    $anomalies.Add($e.FullName)
                }
            }
        }
    }

    return $anomalies
}

$repoTargets = @()
if ($Repo -eq "server" -or $Repo -eq "all") {
    $repoTargets += [PSCustomObject]@{
        Key       = "server"
        SrcDir    = $ServerSrcPath
        MirrorDir = (Join-Path $HubPath "01-REPOS\SERVER_SAMP_CEF")
    }
}
if ($Repo -eq "cef" -or $Repo -eq "all") {
    $repoTargets += [PSCustomObject]@{
        Key       = "cef"
        SrcDir    = $CefSrcPath
        MirrorDir = (Join-Path $HubPath "01-REPOS\omp-cef-custom")
    }
}

$branchHashNotes = @()
$artifactNotes = @()
$statusParts = @()

try {
    # Tolak penyalinan artefak pada event commit/push (anti-polusi EVO_LOCAL_TEST & kandidat rilis)
    if ($Event -in @("commit", "push")) {
        if (-not [string]::IsNullOrWhiteSpace($ProductionMainAmx) -or
            -not [string]::IsNullOrWhiteSpace($ProductionClientDll) -or
            -not [string]::IsNullOrWhiteSpace($SyncLauncherPlayer) -or
            -not [string]::IsNullOrWhiteSpace($SyncLauncherDev)) {
            Write-Warning "[SYNC-HUB] Parameter artefak diabaikan pada -Event $Event (hanya diizinkan pada deploy/release)."
            $ProductionMainAmx = ""
            $ProductionClientDll = ""
            $SyncLauncherPlayer = ""
            $SyncLauncherDev = ""
        }
    }

    # 1. Sinkronisasi Git Cermin (01-REPOS\)
    foreach ($rt in $repoTargets) {
        if (-not (Test-Path -LiteralPath $rt.MirrorDir)) {
            Write-Warning "[SYNC-HUB] Repo cermin tidak ditemukan: $($rt.MirrorDir)"
            $branchHashNotes += "$($rt.Key):MISSING"
            $statusParts += "$($rt.Key)=MISSING"
            continue
        }

        $dirtyRes = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("status", "--porcelain")
        if ($dirtyRes.ExitCode -ne 0 -or -not [string]::IsNullOrWhiteSpace($dirtyRes.Output)) {
            Write-Warning "[SYNC-HUB] Repo cermin '$($rt.MirrorDir)' sedang kotor (dirty); lewati update working tree."
            $curHead = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "HEAD")).Output
            $branchHashNotes += "$($rt.Key):DIRTY@$curHead"
            $statusParts += "$($rt.Key)=SKIP_DIRTY"
            continue
        }

        $mirrorBranch = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("symbolic-ref", "--short", "-q", "HEAD")).Output
        $beforeHash = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "HEAD")).Output

        $upBefore = ""
        if ($rt.Key -eq "cef") {
            $upRes = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "upstream-v1.4.2")
            if ($upRes.ExitCode -eq 0) { $upBefore = $upRes.Output }
        }

        if ($Event -eq "commit") {
            if (-not (Test-Path -LiteralPath $rt.SrcDir)) {
                Write-Warning "[SYNC-HUB] Repo sumber tidak ditemukan: $($rt.SrcDir)"
                $statusParts += "$($rt.Key)=SRC_MISSING"
                continue
            }
            $srcBranch = (Invoke-GitCmd -WorkDir $rt.SrcDir -GitArgs @("symbolic-ref", "--short", "-q", "HEAD")).Output
            $srcHash = (Invoke-GitCmd -WorkDir $rt.SrcDir -GitArgs @("rev-parse", "--short", "HEAD")).Output

            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] git -C '$($rt.MirrorDir)' fetch '$($rt.SrcDir)' 'refs/heads/*:refs/remotes/local-src/*'"
                if ($mirrorBranch -eq "main") {
                    Write-Host "[SYNC-HUB][DRY-RUN] Cek & fast-forward main cermin ($beforeHash) -> local-src/main (src=${srcBranch}@${srcHash})"
                }
                $branchHashNotes += "$($rt.Key):${mirrorBranch}@${beforeHash}->${srcHash}(dry)"
                $statusParts += "$($rt.Key)=DRY_OK"
            } else {
                $fRes = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("fetch", $rt.SrcDir, "refs/heads/*:refs/remotes/local-src/*", "--quiet")
                if ($fRes.ExitCode -ne 0) {
                    throw "Gagal fetch local-src untuk $($rt.Key): $($fRes.Output)"
                }
                if ($mirrorBranch -eq "main") {
                    $hasLocalMain = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--verify", "--quiet", "refs/remotes/local-src/main")
                    if ($hasLocalMain.ExitCode -eq 0) {
                        $isAnc = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("merge-base", "--is-ancestor", "HEAD", "refs/remotes/local-src/main")
                        $targetMainShort = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "refs/remotes/local-src/main")).Output
                        if ($isAnc.ExitCode -eq 0 -and $beforeHash -ne $targetMainShort) {
                            $mRes = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("merge", "--ff-only", "refs/remotes/local-src/main", "--quiet")
                            if ($mRes.ExitCode -ne 0) {
                                throw "Gagal fast-forward local-src/main untuk $($rt.Key): $($mRes.Output)"
                            }
                        }
                    }
                }
                $afterHash = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "HEAD")).Output
                if ($beforeHash -ne $afterHash) {
                    $branchHashNotes += "$($rt.Key):main@${beforeHash}->${afterHash}"
                } else {
                    $branchHashNotes += "$($rt.Key):main@${afterHash}(src=${srcBranch}@${srcHash})"
                }
                $statusParts += "$($rt.Key)=OK"
            }
        } else {
            # Event: push | deploy | release | manual -> sinkron terhadap origin
            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] git -C '$($rt.MirrorDir)' fetch origin --prune"
                if ($mirrorBranch -eq "main") {
                    Write-Host "[SYNC-HUB][DRY-RUN] git -C '$($rt.MirrorDir)' merge --ff-only origin/main (bila fast-forward dari $beforeHash)"
                }
                $branchHashNotes += "$($rt.Key):${mirrorBranch}@${beforeHash}(dry)"
                $statusParts += "$($rt.Key)=DRY_OK"
            } else {
                $foRes = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("fetch", "origin", "--prune", "--quiet")
                if ($foRes.ExitCode -ne 0) {
                    throw "Gagal fetch origin untuk $($rt.Key): $($foRes.Output)"
                }
                if ($mirrorBranch -eq "main") {
                    $isAnc = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("merge-base", "--is-ancestor", "HEAD", "origin/main")
                    $origShort = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "origin/main")).Output
                    if ($isAnc.ExitCode -eq 0 -and $beforeHash -ne $origShort) {
                        $moRes = Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("merge", "--ff-only", "origin/main", "--quiet")
                        if ($moRes.ExitCode -ne 0) {
                            throw "Gagal fast-forward origin/main untuk $($rt.Key): $($moRes.Output)"
                        }
                    }
                }
                $afterHash = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "HEAD")).Output
                if ($beforeHash -ne $afterHash) {
                    $branchHashNotes += "$($rt.Key):main@${beforeHash}->${afterHash}"
                } else {
                    $branchHashNotes += "$($rt.Key):main@${afterHash}"
                }
                $statusParts += "$($rt.Key)=OK"
            }
        }

        if ($rt.Key -eq "cef" -and -not [string]::IsNullOrWhiteSpace($upBefore)) {
            $upAfter = (Invoke-GitCmd -WorkDir $rt.MirrorDir -GitArgs @("rev-parse", "--short", "upstream-v1.4.2")).Output
            if ($upAfter -ne $upBefore) {
                throw "Invarian gagal: branch upstream-v1.4.2 berubah dari $upBefore ke $upAfter!"
            }
        }
    }

    # 2. Khusus -Event deploy: artefak produksi terverifikasi
    $needSumsRefresh = $false
    $srvArtDir = Join-Path $HubPath "02-RELEASES\SERVER-ARTIFACTS"

    if (-not [string]::IsNullOrWhiteSpace($BackupTag)) {
        $artifactNotes += "backup=$BackupTag"
    }

    if ($Event -eq "deploy") {
        if (-not [string]::IsNullOrWhiteSpace($ProductionMainAmx)) {
            $amxHash = Verify-ArtifactFile -PathToFile $ProductionMainAmx -ExpectedHash $ExpectedSha256 -Label "main.amx"
            $shortAmx = $amxHash.Substring(0, 12)
            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] Salin main.amx ($shortAmx...) -> $srvArtDir\main.amx & update SHA256SUMS.txt"
            } else {
                New-Item -ItemType Directory -Force -Path $srvArtDir | Out-Null
                Copy-Item -LiteralPath $ProductionMainAmx -Destination (Join-Path $srvArtDir "main.amx") -Force
                $needSumsRefresh = $true
            }
            $artifactNotes += "main.amx=$shortAmx"
        }

        if (-not [string]::IsNullOrWhiteSpace($ProductionClientDll)) {
            $expCli = $(if (-not [string]::IsNullOrWhiteSpace($ExpectedClientSha256)) { $ExpectedClientSha256 } elseif ([string]::IsNullOrWhiteSpace($ProductionMainAmx)) { $ExpectedSha256 } else { "" })
            $cliHash = Verify-ArtifactFile -PathToFile $ProductionClientDll -ExpectedHash $expCli -Label "client.dll"
            $shortCli = $cliHash.Substring(0, 12)
            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] Salin client.dll ($shortCli...) -> $srvArtDir\client.dll & update SHA256SUMS.txt"
            } else {
                New-Item -ItemType Directory -Force -Path $srvArtDir | Out-Null
                Copy-Item -LiteralPath $ProductionClientDll -Destination (Join-Path $srvArtDir "client.dll") -Force
                $needSumsRefresh = $true
            }
            $artifactNotes += "client.dll=$shortCli"
        }
    }

    # 3. Khusus -Event release: installer publik Player / Developer + arsip versi lama
    if ($Event -eq "release") {
        $pubDir = Join-Path $HubPath "02-RELEASES\PUBLIK-PLAYER"
        $devDir = Join-Path $HubPath "02-RELEASES\INTERNAL-DEV"
        $oldDir = Join-Path $HubPath "02-RELEASES\ARSIP-LAMA"

        if (-not [string]::IsNullOrWhiteSpace($SyncLauncherPlayer)) {
            $expPl = $(if (-not [string]::IsNullOrWhiteSpace($ExpectedPlayerSha256)) { $ExpectedPlayerSha256 } else { $ExpectedSha256 })
            $plHash = Verify-ArtifactFile -PathToFile $SyncLauncherPlayer -ExpectedHash $expPl -Label "Launcher Player"
            $plName = Split-Path -Leaf $SyncLauncherPlayer
            $shortPl = $plHash.Substring(0, 12)

            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] Arsipkan installer lama di PUBLIK-PLAYER ke ARSIP-LAMA lalu salin $plName ($shortPl...)"
            } else {
                New-Item -ItemType Directory -Force -Path $pubDir, $oldDir, $srvArtDir | Out-Null
                foreach ($oldExe in @(Get-ChildItem -LiteralPath $pubDir -File -Filter "*.exe" -ErrorAction SilentlyContinue)) {
                    $oldH = (Get-FileHash -LiteralPath $oldExe.FullName -Algorithm SHA256).Hash.ToUpperInvariant()
                    if ($oldExe.Name -ne $plName -or $oldH -ne $plHash) {
                        Move-Item -LiteralPath $oldExe.FullName -Destination (Join-Path $oldDir $oldExe.Name) -Force
                    }
                }
                Copy-Item -LiteralPath $SyncLauncherPlayer -Destination (Join-Path $pubDir $plName) -Force
                if (Test-Path -LiteralPath ($SyncLauncherPlayer + ".sig") -PathType Leaf) {
                    Copy-Item -LiteralPath ($SyncLauncherPlayer + ".sig") -Destination (Join-Path $srvArtDir ($plName + ".sig")) -Force
                }
                $needSumsRefresh = $true
            }
            $artifactNotes += "player=$plName($shortPl)"
        }

        if (-not [string]::IsNullOrWhiteSpace($SyncLauncherDev)) {
            $expDv = $(if (-not [string]::IsNullOrWhiteSpace($ExpectedDevSha256)) { $ExpectedDevSha256 } elseif ([string]::IsNullOrWhiteSpace($SyncLauncherPlayer)) { $ExpectedSha256 } else { "" })
            $dvHash = Verify-ArtifactFile -PathToFile $SyncLauncherDev -ExpectedHash $expDv -Label "Launcher Dev"
            $dvName = Split-Path -Leaf $SyncLauncherDev
            $shortDv = $dvHash.Substring(0, 12)

            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] Arsipkan biner lama di INTERNAL-DEV ke ARSIP-LAMA lalu salin $dvName ($shortDv...)"
            } else {
                New-Item -ItemType Directory -Force -Path $devDir, $oldDir, $srvArtDir | Out-Null
                foreach ($oldExe in @(Get-ChildItem -LiteralPath $devDir -File -Filter "*.exe" -ErrorAction SilentlyContinue)) {
                    $oldH = (Get-FileHash -LiteralPath $oldExe.FullName -Algorithm SHA256).Hash.ToUpperInvariant()
                    if ($oldExe.Name -ne $dvName -or $oldH -ne $dvHash) {
                        Move-Item -LiteralPath $oldExe.FullName -Destination (Join-Path $oldDir $oldExe.Name) -Force
                    }
                }
                Copy-Item -LiteralPath $SyncLauncherDev -Destination (Join-Path $devDir $dvName) -Force
                $needSumsRefresh = $true
            }
            $artifactNotes += "dev=$dvName($shortDv)"
        }

        if (-not [string]::IsNullOrWhiteSpace($ProductionClientDll)) {
            $expCli = $(if (-not [string]::IsNullOrWhiteSpace($ExpectedClientSha256)) { $ExpectedClientSha256 } elseif ([string]::IsNullOrWhiteSpace($SyncLauncherPlayer) -and [string]::IsNullOrWhiteSpace($SyncLauncherDev)) { $ExpectedSha256 } else { "" })
            $cliHash = Verify-ArtifactFile -PathToFile $ProductionClientDll -ExpectedHash $expCli -Label "client.dll"
            $shortCli = $cliHash.Substring(0, 12)
            if ($DryRun) {
                Write-Host "[SYNC-HUB][DRY-RUN] Salin client.dll ($shortCli...) -> $srvArtDir\client.dll"
            } else {
                New-Item -ItemType Directory -Force -Path $srvArtDir | Out-Null
                Copy-Item -LiteralPath $ProductionClientDll -Destination (Join-Path $srvArtDir "client.dll") -Force
                $needSumsRefresh = $true
            }
            $artifactNotes += "client.dll=$shortCli"
        }
    }

    if ($needSumsRefresh -and -not $DryRun) {
        Update-ReleaseSha256Sums -HubRoot $HubPath
    }

    # 4. Audit Kebocoran Ringan pada folder 00..05 (tanpa menyentuh 99-PRIVATE-DO-NOT-SHARE)
    $leaks = @(Test-HubLeakFree -HubRoot $HubPath)
    if ($leaks.Count -gt 0) {
        Write-Warning "================================================================="
        Write-Warning "[SYNC-HUB][PERINGATAN KERAS] Ditemukan $($leaks.Count) berkas sensitif/terlarang di luar folder 99!"
        foreach ($lk in $leaks) {
            Write-Warning "  -> $lk"
        }
        Write-Warning "================================================================="
        $statusParts += "LEAK_WARN=$($leaks.Count)"
    } else {
        $statusParts += "LEAK=0"
    }

    # 5. Catat ke 00-DOKUMENTASI-HANDOFF\SYNC_LOG.md
    $wibNow = Get-WibTimestamp
    $bhCol = $(if ($branchHashNotes.Count -gt 0) { $branchHashNotes -join ", " } else { "-" })
    $artCol = $(if ($artifactNotes.Count -gt 0) { $artifactNotes -join ", " } else { "-" })
    $stCol = ($statusParts -join "; ")
    $bt = [char]96
    $logRow = "| $wibNow | ${bt}${Event}${bt} | ${bt}${Repo}${bt} | ${bt}${bhCol}${bt} | ${bt}${artCol}${bt} | $stCol |"

    $syncLogFile = Join-Path $HubPath "00-DOKUMENTASI-HANDOFF\SYNC_LOG.md"
    if ($DryRun) {
        Write-Host "[SYNC-HUB][DRY-RUN] Baris SYNC_LOG.md (tidak ditulis): $logRow"
    } else {
        if (-not (Test-Path -LiteralPath $syncLogFile -PathType Leaf)) {
            $header = @(
                "# SYNC_LOG.md — Riwayat Sinkronisasi Otomatis Hub EVOSTATE",
                "",
                "Log non-rahasia hasil eksekusi otomatis ${bt}tools/sync-evostate-hub.ps1${bt} (hook ${bt}post-commit${bt}, ${bt}push${bt}, ${bt}deploy${bt}, dan ${bt}release${bt}).",
                "",
                "| Waktu WIB | Event | Repo | Branch / Hash | BackupTag / Artefak | Status |",
                "|---|---|---|---|---|---|"
            ) -join "`r`n"
            Set-Content -LiteralPath $syncLogFile -Value ($header + "`r`n") -Encoding UTF8
        }
        Add-Content -LiteralPath $syncLogFile -Value $logRow -Encoding UTF8
        Write-Host "[SYNC-HUB] Selesai ($Event / $Repo): $bhCol [$stCol]"
    }
    exit 0
} catch {
    $errMsg = $_.Exception.Message
    if ($Event -eq "commit") {
        Write-Warning "[SYNC-HUB] Peringatan saat post-commit (commit tetap berhasil): $errMsg"
        exit 0
    }
    Write-Error "[SYNC-HUB] Gagal: $errMsg"
    exit 1
}
