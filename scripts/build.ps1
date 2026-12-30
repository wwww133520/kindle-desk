$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
 throw 'Node.js 24.22.3 is required (see tools/versions.json)'
}
& node tools/build.mjs
if ($LASTEXITCODE -ne 0) { throw "V36 build failed (exit $LASTEXITCODE)" }
