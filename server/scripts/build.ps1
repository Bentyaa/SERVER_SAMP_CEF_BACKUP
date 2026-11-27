param(
    [string]$Source = "gamemodes\main.pwn",
    [string]$Output = "gamemodes\main.amx"
)

$ErrorActionPreference = "Stop"
$serverRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$compiler = Join-Path $serverRoot "compiler\pawncc.exe"
$includeDir = Join-Path $serverRoot "include"
$srcDir = Join-Path $serverRoot "src"
$srcFile = Join-Path $serverRoot $Source
$outFile = Join-Path $serverRoot $Output

if (-not (Test-Path $compiler)) {
    throw "Compiler tidak ditemukan: $compiler"
}
if (-not (Test-Path $srcFile)) {
    throw "Source gamemode tidak ditemukan: $srcFile"
}

Write-Host "[BUILD] Compiling $srcFile -> $outFile"
$argsList = @(
    $srcFile,
    "-o$outFile",
    "-i$includeDir",
    "-i$srcDir",
    "-O1",
    "-;+",
    "-(+",
    "-d3"
)

& $compiler @argsList
$code = $LASTEXITCODE
if ($code -ne 0) {
    throw "Kompilasi gagal dengan exit code $code"
}

Write-Host "[BUILD] Sukses: $outFile"
