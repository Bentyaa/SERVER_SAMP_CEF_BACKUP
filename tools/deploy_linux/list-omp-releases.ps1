# Audit rilis resmi open.mp untuk biner Linux + komponen (sementara, tidak ikut paket)
function Show-Json($url) {
    try {
        $r = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 40
        $j = $r.Content | ConvertFrom-Json
        foreach ($rel in $j) {
            Write-Output ("REL: " + $rel.tag_name + "  (published " + $rel.published_at + ")")
            foreach ($a in $rel.assets) {
                Write-Output ("   ASSET: " + $a.name + "  |  " + [math]::Round($a.size / 1MB, 2) + " MB")
                Write-Output ("          " + $a.browser_download_url)
            }
        }
    }
    catch {
        Write-Output ("ERROR " + $url + ": " + $_.Exception.Message)
    }
}

Write-Output "=== Releases openmultiplayer/open.mp ==="
Show-Json "https://api.github.com/repos/openmultiplayer/open.mp/releases?per_page=5"

Write-Output ""
Write-Output "=== Releases openmultiplayer/open.mp-linux ==="
Show-Json "https://api.github.com/repos/openmultiplayer/open.mp-linux/releases?per_page=5"
