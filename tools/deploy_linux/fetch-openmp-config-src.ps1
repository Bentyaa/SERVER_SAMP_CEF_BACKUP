# Ambil source open.mp v1.6.7.3218 terkait parsing config.json & port artwork
$ErrorActionPreference = "Stop"
$tag = "v1.6.7.3218"
$out = "D:\SERVER_SAMP_CEF\tools\deploy_linux\_omp_src"
New-Item -ItemType Directory -Force -Path $out | Out-Null

$files = @(
    "Server/Components/CAPI/Impl/Config/APIs.cpp",
    "Server/Components/CAPI/Impl/Config/APIs.hpp",
    "Server/Components/CAPI/Impl/Config/Config.hpp",
    "Server/Components/CAPI/Impl/Config/Config.cpp",
    "Server/Components/LegacyConfig/config_main.cpp",
    "Server/Components/Artwork/Artwork.cpp",
    "Server/Components/Artwork/Artwork.hpp",
    "Server/Components/Artwork/Http.cpp"
)

foreach ($f in $files) {
    $raw = "https://raw.githubusercontent.com/openmultiplayer/open.mp/$tag/$f"
    try {
        $c = (Invoke-WebRequest -Uri $raw -UseBasicParsing -TimeoutSec 40).Content
        $dest = Join-Path $out ($f -replace '[\\/]', '__')
        [System.IO.File]::WriteAllText($dest, $c)
        Write-Host ("OK   " + $f + "  (" + $c.Length + " char)")
    }
    catch {
        Write-Host ("MISS " + $f)
    }
}

Write-Host ""
Write-Host "=== Cari pola 'unsupported key' / parsing unknown ==="
Get-ChildItem $out -File | ForEach-Object {
    $lines = Get-Content $_.FullName
    for ($i = 0; $i -lt $lines.Count; $i++) {
        if ($lines[$i] -match '(?i)unsupported|unknown key|not supported|no such|invalid key') {
            Write-Host ("--- " + $_.Name + " L" + ($i + 1) + " ---")
            $s = [Math]::Max(0, $i - 8); $e = [Math]::Min($lines.Count - 1, $i + 5)
            for ($k = $s; $k -le $e; $k++) { Write-Host ("   " + $lines[$k].Trim()) }
            Write-Host ""
        }
    }
}
