# Audit template Pterodactyl open.mp (struktur folder yang diharapkan di /home/container)
$ErrorActionPreference = "Stop"

function Show-Repo($owner, $repo) {
    Write-Host ("=== " + $owner + "/" + $repo + " ===")
    try {
        $r = Invoke-WebRequest -Uri ("https://api.github.com/repos/" + $owner + "/" + $repo + "/git/trees/main?recursive=1") -UseBasicParsing -TimeoutSec 40
        $j = $r.Content | ConvertFrom-Json
        foreach ($n in $j.tree) {
            if ($n.type -eq "blob") { Write-Output ("  FILE  " + $n.path) }
            else { Write-Output ("  DIR   " + $n.path) }
        }
    }
    catch {
        Write-Host ("  ERROR: " + $_.Exception.Message)
    }
    Write-Host ""
}

Show-Repo "openmultiplayer" "pterodactyl"
Show-Repo "openmultiplayer" "open.mp-docker"
