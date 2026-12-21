$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$deploy = Join-Path $root "deploy_linux"
$zipPath = Join-Path $deploy "kota_impian_server_linux.zip"

if (-not (Test-Path $deploy)) { throw "Folder deploy_linux tidak ditemukan: $deploy" }
if (Test-Path $zipPath) { Remove-Item $zipPath -Force }

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

Write-Host "[ZIP] Mengarsipkan isi deploy_linux/ (tanpa file .sql)..."

$files = Get-ChildItem -Path $deploy -Recurse -File | Where-Object {
    $_.Extension -ne ".sql" -and $_.FullName -ne $zipPath
}

$zip = [System.IO.Compression.ZipFile]::Open($zipPath, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($f in $files) {
        # Selalu pakai forward slash sebagai separator entri ZIP.
        # Pemisah backslash akan diekstrak sebagai karakter literal di Linux.
        $rel = $f.FullName.Substring($deploy.Length + 1).Replace('\', '/')
        $entry = $zip.CreateEntry($rel, [System.IO.Compression.CompressionLevel]::Optimal)
        $entry.LastWriteTime = $f.LastWriteTime
        $src = [System.IO.File]::OpenRead($f.FullName)
        try {
            $dst = $entry.Open()
            try { $src.CopyTo($dst) } finally { $dst.Dispose() }
        }
        finally { $src.Dispose() }
    }
}
finally { $zip.Dispose() }

$info = Get-Item $zipPath
Write-Host "[ZIP] Selesai: $($info.FullName)"
Write-Host ("[ZIP] Ukuran: {0} byte ({1} MB)" -f $info.Length, [math]::Round($info.Length / 1MB, 2))

# --- Verifikasi isi zip (WAJIB: separator harus '/') ---
$archive = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
try {
    $entries = @($archive.Entries | Where-Object { $_.Name -ne "" })
    $sqlEntries = @($entries | Where-Object { $_.FullName -like "*.sql" })
    $backslashEntries = @($entries | Where-Object { $_.FullName -like "*\*" })
    $soEntries = @($entries | Where-Object { $_.FullName -like "*.so" })
    $amxEntries = @($entries | Where-Object { $_.FullName -like "*.amx" })

    Write-Host "[ZIP] Entri total: $($entries.Count)"
    Write-Host "[ZIP] Entri .sql (harus 0): $($sqlEntries.Count)"
    Write-Host "[ZIP] Entri memakai backslash (harus 0): $($backslashEntries.Count)"
    Write-Host "[ZIP] Biner .so: $($soEntries.Count)"
    Write-Host "[ZIP] Skrip .amx: $($amxEntries.Count) -> $(($amxEntries | ForEach-Object { $_.FullName }) -join ', ')"

    $top = $entries | ForEach-Object { ($_.FullName -split "/")[0] } | Sort-Object -Unique
    Write-Host "[ZIP] Folder teratas: $($top -join ', ')"

    # Cek file kunci
    # CATATAN: plugin MySQL = plugins/mysql_static.so (+ log-core.so runtime).
    # plugins/mysql.so TIDAK boleh ada (doblel-load native mysql_*).
    $mustHave = @(
        "config.json", "gamemodes/main.amx", "filterscripts/mapping.amx",
        "filterscripts/ferris_wheels.amx", "components/Cef.so",
        "plugins/mysql_static.so", "plugins/log-core.so", "log-core.so",
        "scriptfiles/db.ini", "scriptfiles/cef/rp_ui/pages/login/index.html"
    )
    $names = $entries | ForEach-Object { $_.FullName }
    $missing = $mustHave | Where-Object { $names -notcontains $_ }
    if ($missing) { throw "[ZIP] File wajib hilang dari arsip: $($missing -join ', ')" }
    Write-Host "[ZIP] Semua file wajib ADA."
}
finally { $archive.Dispose() }

Write-Host ("[ZIP] SHA-256: " + (Get-FileHash $zipPath -Algorithm SHA256).Hash)
