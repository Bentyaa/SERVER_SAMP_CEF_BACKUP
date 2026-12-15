@echo off
rem ============================================================
rem  PULIHKAN_MOD_ASLI.bat
rem  Kota Impian Roleplay - Pemulih 1-Klik Mod & File Asli
rem  Mengembalikan seluruh file inti, mod, konfigurasi, dan
rem  Registry dari _kirp_backup\ ke kondisi sebelum pemasangan.
rem ============================================================
setlocal EnableExtensions
cd /d "%~dp0"

if not exist "%~dp0PASANG_KOMPONEN_KIRP.ps1" (
    echo [ERROR] PASANG_KOMPONEN_KIRP.ps1 tidak ditemukan di folder ini.
    if not "%KIRP_NO_PAUSE%"=="1" pause
    exit /b 1
)

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0PASANG_KOMPONEN_KIRP.ps1" -GtaDir "%~dp0." -Restore
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    if not "%KIRP_NO_PAUSE%"=="1" (
        echo.
        echo [PERINGATAN] Pemulihan berhenti dengan kode error %RC%.
        pause
    )
)
exit /b %RC%
