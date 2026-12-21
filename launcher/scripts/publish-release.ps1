# PowerShell 7, Node 22+, Tauri CLI and Wrangler OAuth.
[CmdletBinding()]
param(
    [version]$Version,
    [string]$RuntimeDir = "$PSScriptRoot\..\worker\public\runtime\1.4.1.0",
    [switch]$StageOnly,
    [switch]$PublishStaged
)
$ErrorActionPreference = "Stop"
$PSNativeCommandUseErrorActionPreference = $true
if ($StageOnly -and $PublishStaged) { throw "Choose one mode" }
Push-Location "$PSScriptRoot\.."
try {
    $current = [version](Get-Content package.json -Raw | ConvertFrom-Json).version
    if (!$Version) {
        $Version = if ($PublishStaged) { $current } else { [version]::new($current.Major,$current.Minor,$current.Build+1) }
    }
    if ($Version -lt $current -or ($PublishStaged -and $Version -ne $current)) { throw "Invalid release version" }
    $env:EVO_AUTH_ORIGIN = "https://auth.novastate.my.id"
    $env:CI = "true"
    $gcc = Get-ChildItem "$env:LOCALAPPDATA/Microsoft/WinGet/Packages/BrechtSanders.WinLibs*/mingw64/bin/gcc.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($gcc) { $env:PATH = "$($gcc.DirectoryName);$env:PATH" }
    $key = "D:\EVOSTATE-local-backups\signing\player.key"
    $cli = "$PWD\node_modules\.bin\tauri.cmd"
    if (!$PublishStaged) {
        if (!(Test-Path $key)) { throw "Signing key missing" }
        $runtime = (Resolve-Path $RuntimeDir).Path
        New-Item -ItemType Directory -Force release | Out-Null
        node worker/prepare.mjs bump $Version $runtime
        node --check frontend/main.js
        cargo test --manifest-path src-tauri/Cargo.toml
        cargo test --manifest-path src-tauri/Cargo.toml --features dev-tools
        & $cli build --ci --no-bundle --features dev-tools
        Copy-Item src-tauri/target/release/kota-impian-rp-launcher.exe "release/EVOSTATE-Developer-$Version.exe"
        $env:TAURI_SIGNING_PRIVATE_KEY_PASSWORD = ""
        $env:TAURI_SIGNING_PRIVATE_KEY = $key
        & $cli build --ci --bundles nsis *> $null
        $env:TAURI_SIGNING_PRIVATE_KEY = $null
        node worker/prepare.mjs package $Version
        node worker/build.mjs $runtime
        & $cli signer sign -f $key --app-version $Version worker/public/release.json *> $null
    }
    & "$PSScriptRoot/check-resources.ps1" -Paths @("src-tauri/target/release/kota-impian-rp-launcher.exe", "release/EVOSTATE-Developer-$Version.exe")
    node --test manifest-tools/manifest-tools.test.mjs worker/release.test.mjs
    cargo test --manifest-path src-tauri/Cargo.toml staged_release_round_trip -- --ignored
    if ($StageOnly) { return }
    $wr = (Get-ChildItem "$env:LOCALAPPDATA/npm-cache/_npx/*/node_modules/.bin/wrangler.cmd" | Where-Object {
        (Get-Content "$($_.DirectoryName)/../wrangler/package.json" -Raw | ConvertFrom-Json).version -eq "4.175.0"
    } | Select-Object -First 1).FullName
    if (!$wr) { npx --yes wrangler@4.175.0 --version; $wr = (Get-ChildItem "$env:LOCALAPPDATA/npm-cache/_npx/*/node_modules/.bin/wrangler.cmd" | Sort-Object LastWriteTime -Descending | Select-Object -First 1).FullName }
    $config = "worker/wrangler.jsonc"
    & $wr versions upload --dry-run --config $config
    $upload = & $wr versions upload --config $config --message "EVOSTATE $Version"
    $match = [regex]::Match(($upload -join " "),'Version ID:\s*([0-9a-f-]{36})')
    if (!$match.Success) { throw "Upload version ID not found" }
    $id = $match.Groups[1].Value
    Write-Host "Worker version $id"
    & $wr versions deploy "$id@100%" --yes --config $config --message "EVOSTATE $Version"
    node worker/verify.mjs
} finally {
    $env:TAURI_SIGNING_PRIVATE_KEY = $null
    $env:TAURI_SIGNING_PRIVATE_KEY_PASSWORD = $null
    Pop-Location
}
