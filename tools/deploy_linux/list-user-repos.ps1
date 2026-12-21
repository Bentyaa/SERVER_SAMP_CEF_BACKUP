# Daftar repo milik user Bent009 (sementara, tidak ikut zip)
function Get-Repos($user) {
    try {
        $r = Invoke-WebRequest -Uri ("https://api.github.com/users/" + $user + "/repos?per_page=100") -UseBasicParsing -TimeoutSec 40
        $j = $r.Content | ConvertFrom-Json
        foreach ($repo in $j) {
            Write-Output ("  {0,-34} branch={1,-12} pushed={2}  {3}" -f $repo.full_name, $repo.default_branch, $repo.pushed_at, $repo.description)
        }
    }
    catch {
        Write-Output ("  ERROR " + $user + ": " + $_.Exception.Message)
    }
}

Write-Output "=== Repo milik Bent009 ==="
Get-Repos "Bent009"

Write-Output ""
Write-Output "=== Cek repo gta-clean-cef via API langsung ==="
foreach ($r in @('Bent009/gta-clean-cef', 'Bent009/server-samp-cef')) {
    try {
        $resp = Invoke-WebRequest -Uri ("https://api.github.com/repos/" + $r) -UseBasicParsing -TimeoutSec 30
        $o = $resp.Content | ConvertFrom-Json
        Write-Output ("  OK  " + $r + " | default=" + $o.default_branch + " | pushed=" + $o.pushed_at + " | size=" + $o.size)
    }
    catch {
        Write-Output ("  ERR " + $r + ": " + $_.Exception.Message)
    }
}

Write-Output ""
Write-Output "=== Releases server-samp-cef (untuk hosting manifest) ==="
try {
    $r = Invoke-WebRequest -Uri 'https://api.github.com/repos/Bent009/server-samp-cef/releases' -UseBasicParsing -TimeoutSec 40
    $j = $r.Content | ConvertFrom-Json
    if ($j.Count -eq 0) { Write-Output "  (tidak ada release)" }
    foreach ($rel in $j) {
        Write-Output ("  REL: " + $rel.tag_name)
        foreach ($a in $rel.assets) { Write-Output ("     ASSET: " + $a.name + " | " + $a.browser_download_url) }
    }
}
catch {
    Write-Output ("  ERROR: " + $_.Exception.Message)
}
