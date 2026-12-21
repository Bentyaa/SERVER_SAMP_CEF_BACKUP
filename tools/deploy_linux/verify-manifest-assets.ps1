# Verifikasi aset manifest auto-updater dari repo Bent009/gta-clean-cef (sementara, tidak ikut zip)
$urls = @(
    'https://raw.githubusercontent.com/Bent009/gta-clean-cef/main/cef/client.dll',
    'https://raw.githubusercontent.com/Bent009/gta-clean-cef/main/cef/renderer.exe'
)

$expected = @{
    'client.dll'   = 'EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5'
    'renderer.exe' = 'A23769438413951C11B693FE07BA166F8B1FF6C14B5F11386609556A5DA2F778'
}

foreach ($u in $urls) {
    $name = Split-Path $u -Leaf
    $tmp = Join-Path $env:TEMP ("ki_" + $name + ".dl")
    try {
        Invoke-WebRequest -Uri $u -OutFile $tmp -UseBasicParsing -TimeoutSec 180
        $hash = (Get-FileHash $tmp -Algorithm SHA256).Hash
        $len = (Get-Item $tmp).Length
        $exp = $expected[$name]
        $status = if ($hash -eq $exp) { 'MATCH' } else { 'MISMATCH' }
        Write-Output ("{0,-14} {1,10} B  SHA256={2}  [{3}]" -f $name, $len, $hash, $status)
        Write-Output ("               expected={0}" -f $exp)
    }
    catch {
        Write-Output ("{0,-14} ERROR: {1}" -f $name, $_.Exception.Message)
    }
    finally {
        if (Test-Path $tmp) { Remove-Item $tmp -Force }
    }
}

Write-Output ""
Write-Output "=== Daftar isi repo Bent009/gta-clean-cef (root) ==="
try {
    $r = Invoke-WebRequest -Uri 'https://api.github.com/repos/Bent009/gta-clean-cef/contents/' -UseBasicParsing -TimeoutSec 40
    $j = $r.Content | ConvertFrom-Json
    $j | ForEach-Object { Write-Output ("  {0,-12} {1}" -f $_.type, $_.name) }
}
catch {
    Write-Output ("  ERROR: " + $_.Exception.Message)
}

Write-Output ""
Write-Output "=== Releases Bent009/gta-clean-cef ==="
try {
    $r = Invoke-WebRequest -Uri 'https://api.github.com/repos/Bent009/gta-clean-cef/releases' -UseBasicParsing -TimeoutSec 40
    $j = $r.Content | ConvertFrom-Json
    foreach ($rel in $j) {
        Write-Output ("  REL: " + $rel.tag_name)
        foreach ($a in $rel.assets) { Write-Output ("     ASSET: " + $a.name + " | " + $a.browser_download_url) }
    }
}
catch {
    Write-Output ("  ERROR: " + $_.Exception.Message)
}
