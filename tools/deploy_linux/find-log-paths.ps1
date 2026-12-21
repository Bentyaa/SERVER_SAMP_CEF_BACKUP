# Cari lokasi folder log SA-MP & CEF yang pasti
$ErrorActionPreference = "Stop"

Write-Host "=== 1. Implementasi GetUserFilesPath di omp-cef-custom ==="
$files = Get-ChildItem "D:\omp-cef-custom\src\client" -Recurse -Include *.cpp, *.hpp -File
foreach ($f in $files) {
    $hits = Select-String -Path $f.FullName -Pattern "GetUserFilesPath" -ErrorAction SilentlyContinue
    if ($hits) {
        Write-Host ("  " + $f.FullName.Replace("D:\omp-cef-custom\src\client\", ""))
        $hits | Select-Object -First 3 | ForEach-Object { Write-Host ("      L" + $_.LineNumber + ": " + $_.Line.Trim()) }
    }
}

Write-Host ""
Write-Host "=== 2. Implementasi GetUserFilesPath (isi fungsi) ==="
foreach ($f in $files) {
    $content = Get-Content $f.FullName -Raw -ErrorAction SilentlyContinue
    if ($content -match "(?s)(std::string[^\n]*GetUserFilesPath\(\)[^\{]*\{.{0,700})") {
        Write-Host ("  --- " + $f.FullName.Replace("D:\omp-cef-custom\src\client\", "") + " ---")
        $matches[1] -split "`n" | Select-Object -First 22 | ForEach-Object { Write-Host ("      " + $_.Trim()) }
    }
}

Write-Host ""
Write-Host "=== 3. Rujukan 'samp_logs' di source omp-cef ==="
foreach ($f in $files) {
    $hits = Select-String -Path $f.FullName -Pattern "samp_logs|samp\.log" -ErrorAction SilentlyContinue
    if ($hits) {
        Write-Host ("  " + $f.FullName.Replace("D:\omp-cef-custom\src\client\", ""))
        $hits | Select-Object -First 4 | ForEach-Object { Write-Host ("      L" + $_.LineNumber + ": " + $_.Line.Trim()) }
    }
}

Write-Host ""
Write-Host "=== 4. Folder log di D:\gta\GTA SAMP ORI ==="
Get-ChildItem "D:\gta\GTA SAMP ORI" -Directory -Recurse -Depth 2 -ErrorAction SilentlyContinue |
Where-Object { $_.Name -match "(?i)log" } | ForEach-Object { Write-Host ("   " + $_.FullName) }

Write-Host ""
Write-Host "=== 5. User files path GTA SA di mesin ini ==="
foreach ($p in @("$env:USERPROFILE\Documents\GTA San Andreas", "$env:USERPROFILE\Documents\GTA San Andreas\cef")) {
    Write-Host ("   " + $p + " -> " + (Test-Path $p))
}

Write-Host ""
Write-Host "=== 6. Hash & ukuran biner omp-cef untuk manifest ==="
foreach ($f in @("D:\gta\GTA SAMP ORI\cef\client.dll", "D:\gta\GTA SAMP ORI\cef\renderer.exe")) {
    if (Test-Path $f) {
        $i = Get-Item $f
        Write-Host ("   " + $i.Name + "  " + $i.Length + " B  SHA256=" + (Get-FileHash $f -Algorithm SHA256).Hash)
    }
}
