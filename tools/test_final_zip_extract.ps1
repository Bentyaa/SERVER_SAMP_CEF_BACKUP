# Uji akhir: ekstrak ZIP final ke folder GTA tiruan, lalu jalankan PASANG_KOMPONEN_KIRP.bat
# yang HANYA berasal dari isi arsip (bukan dari tools/package_assets).
$ErrorActionPreference = 'Stop'
$zip = 'D:\SERVER_SAMP_CEF\dist-share\KIRP_Client_Patch_03DL_CEF.zip'
$root = 'C:\Users\Pongo\AppData\Local\Temp\kirp_finaltest'
$gta = Join-Path $root 'gta'

Remove-Item -Recurse -Force $root -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $gta | Out-Null
Expand-Archive -LiteralPath $zip -DestinationPath $gta -Force

$stat = Get-ChildItem $gta -Recurse -File | Measure-Object -Property Length -Sum
Write-Host ("EKSTRAK FINAL ZIP OK -> {0} file, {1:N0} byte" -f $stat.Count, $stat.Sum)

# Mod bentrok tiruan (ENB JGRP) dibuat SETELAH ekstraksi, seperti skenario teman.
$mods = @('d3d9.dll', 'enblocal.ini', 'enbseries.ini', 'enbeffect.fx', 'enbeffectprepass.fx', 'enblens.fx',
    'mastereffect_by_martymcfly.ini', 'disableenbnotice.txt', 'samp-client-compat.asi',
    'SAMPGraphicRestore.asi', 'V_HUD_by_DK22Pac.asi')
foreach ($m in $mods) { Set-Content -Path (Join-Path $gta $m) -Value 'dummy' }

Write-Host ''
Write-Host '--- Menjalankan PASANG_KOMPONEN_KIRP.bat dari ISI ARSIP ---' -ForegroundColor Cyan
cmd /c "cd /d `"$gta`" && echo. | PASANG_KOMPONEN_KIRP.bat" 2>&1 | ForEach-Object { Write-Host $_ }

$backup = Join-Path $gta '_kirp_backup\disabled_mods'
$moved = @(Get-ChildItem -LiteralPath $backup -File -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Name)
$left = @(Get-ChildItem -LiteralPath $gta -File | Where-Object { $mods -contains $_.Name } | Select-Object -ExpandProperty Name)

Write-Host ''
Write-Host '=== HASIL UJI FINAL ===' -ForegroundColor Cyan
Write-Host ("File dipindah ke backup : {0} / {1}" -f $moved.Count, $mods.Count)
Write-Host ("File masih di root      : {0} {1}" -f $left.Count, ($left -join ', '))

# Cek isi folder cef hasil ekstraksi
$cefFiles = @(Get-ChildItem (Join-Path $gta 'cef') -Recurse -File)
Write-Host ("File di cef\            : {0}" -f $cefFiles.Count)

$ok = ($moved.Count -eq $mods.Count -and $left.Count -eq 0 -and $cefFiles.Count -eq 234)
Write-Host ''
Write-Host ("TOTAL: " + $(if ($ok) { 'LULUS - arsip siap dikirim' } else { 'GAGAL' }))

Remove-Item -Recurse -Force $root -ErrorAction SilentlyContinue
