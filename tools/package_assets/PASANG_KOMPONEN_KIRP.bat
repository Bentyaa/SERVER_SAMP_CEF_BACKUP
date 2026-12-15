@echo off
rem ============================================================
rem  PASANG_KOMPONEN_KIRP.bat
rem  Kota Impian Roleplay - Client Patch SA-MP 0.3.DL-R1 + CEF v2
rem  Mempertahankan ENBSeries & ReShade aktif, mengkarantina
rem  plugin khusus 0.3.7 secara aman & dapat dipulihkan 1-klik.
rem ============================================================
setlocal EnableExtensions
cd /d "%~dp0"

if not exist "%~dp0PASANG_KOMPONEN_KIRP.ps1" (
    echo [ERROR] PASANG_KOMPONEN_KIRP.ps1 tidak ditemukan di folder ini.
    echo         Pastikan seluruh isi ZIP diekstrak utuh.
    if not "%KIRP_NO_PAUSE%"=="1" pause
    exit /b 1
)

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0PASANG_KOMPONEN_KIRP.ps1" -GtaDir "%~dp0."
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    if not "%KIRP_NO_PAUSE%"=="1" (
        echo.
        echo [PERINGATAN] Pemasangan berhenti dengan kode error %RC%.
        pause
    )
)
exit /b %RC%
