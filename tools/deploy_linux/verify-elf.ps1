# Verifikasi biner Linux: class ELF, machine, dan simbol antarmuka open.mp
$ErrorActionPreference = "Stop"

function Get-ElfInfo([string]$Path) {
    $bytes = [System.IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 20) { return $null }
    $isElf = ($bytes[0] -eq 0x7f -and $bytes[1] -eq 0x45 -and $bytes[2] -eq 0x4c -and $bytes[3] -eq 0x46)
    if (-not $isElf) { return @{ Elf = $false } }
    $class = switch ($bytes[4]) { 1 { "ELF32" } 2 { "ELF64" } default { "ELF?" } }
    $machine = [BitConverter]::ToUInt16($bytes[18..19], 0)
    $machineName = switch ($machine) { 3 { "x86 (i386)" } 62 { "x86_64" } 40 { "ARM" } default { "machine=$machine" } }
    $text = [System.Text.Encoding]::ASCII.GetString($bytes)
    $hasComponent = $text.Contains("ComponentEntryPoint")
    $hasAmx = $text.Contains("AMX_") -or $text.Contains("amx_")
    return @{
        Elf = $true; Class = $class; Machine = $machineName
        Component = $hasComponent; Amx = $hasAmx
        Size = $bytes.Length
    }
}

$targets = @(
    "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_linux\extract\Server\components",
    "D:\SERVER_SAMP_CEF\deploy_linux\components",
    "D:\SERVER_SAMP_CEF\deploy_linux\plugins"
)

$all = @()
foreach ($t in $targets) {
    if (-not (Test-Path $t)) { continue }
    Get-ChildItem $t -File -Filter *.so | ForEach-Object {
        $info = Get-ElfInfo $_.FullName
        $all += [PSCustomObject]@{
            Name      = $_.Name
            Size      = $_.Length
            Elf       = $info.Elf
            Class     = $info.Class
            Machine   = $info.Machine
            Component = $info.Component
            Amx       = $info.Amx
            Path      = $_.FullName
        }
    }
}

Write-Host ("{0,-22} {1,10}  {2,-7} {3,-12} {4,-10} {5}" -f "FILE", "SIZE", "CLASS", "MACHINE", "COMPONENT", "AMX")
Write-Host ("-" * 90)
foreach ($f in $all | Sort-Object Name) {
    Write-Host ("{0,-22} {1,10}  {2,-7} {3,-12} {4,-10} {5}" -f `
            $f.Name, $f.Size, $f.Class, $f.Machine, $(if ($f.Component) { "YES" } else { "-" }), $(if ($f.Amx) { "YES" } else { "-" }))
}

Write-Host ""
$bad = $all | Where-Object { -not $_.Elf -or $_.Class -ne "ELF32" -or $_.Machine -ne "x86 (i386)" }
if ($bad) {
    Write-Host "[PERINGATAN] Biner bukan ELF32 x86:"
    $bad | ForEach-Object { Write-Host ("  - " + $_.Name + " (" + $_.Path + ")") }
}
else {
    Write-Host "[OK] Semua biner .so terdeteksi ELF32 x86 (i386) - cocok dengan omp-server Linux x86."
}
