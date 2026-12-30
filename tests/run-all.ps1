# Kindle Desk V36 test runner (Windows x64 native harnesses + Node/browser tests).
#
# Requirements:
#   - Node.js 24.22.3 (package.json devDependencies installed with npm ci)
#   - Zig 0.13.0: on PATH or ZIG=<path to zig.exe>
#   - Playwright WebKit browser installed; Microsoft Edge for the Chromium runs
#   - Generated headers from a successful `node tools/build.mjs`
#
# The runner never looks in a personal node_modules directory. Use NODE_PATH
# only if your pinned dependencies live somewhere other than this project.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root

$zig = $env:ZIG
if (-not $zig) {
  $zigCommand = Get-Command zig -ErrorAction SilentlyContinue
  if ($zigCommand) { $zig = $zigCommand.Source }
}
if (-not $zig -or -not (Test-Path -LiteralPath $zig)) {
  throw 'Zig 0.13.0 not found. Install it on PATH or set ZIG to zig.exe.'
}
if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
  throw 'Node.js 24.22.3 is required.'
}
& node -e "for (const m of ['playwright','jsqr','pngjs']) require(m)"
if ($LASTEXITCODE -ne 0) {
  throw 'Missing pinned test dependencies. Run `npm ci` and `npx playwright install webkit` first.'
}

$bin = Join-Path $root 'build\test-bin'
if (Test-Path -LiteralPath $bin) { Remove-Item -LiteralPath $bin -Recurse -Force }
New-Item -ItemType Directory -Path $bin -Force | Out-Null
$env:KD36_BIN = $bin

function Build {
  param([string]$Name, [string]$Source, [string[]]$Extra = @())
  $out = Join-Path $bin ($Name + '.exe')
  Write-Host "== build $Name.exe <- $Source"
  $argsList = @(
    'cc', '-target', 'x86_64-windows-gnu', '-O1', '-UNDEBUG', '-DKD32_TEST_CLOCK',
    '-I', (Join-Path $root 'src\core'),
    '-I', (Join-Path $root 'src\platform\pw4'),
    '-I', (Join-Path $root 'src\generated'),
    '-I', (Join-Path $root 'config\regions\cn'),
    '-I', (Join-Path $root 'tests\winposix')
  ) + $Extra + @('-o', $out, (Join-Path $root $Source), '-lm')
  & $zig @argsList
  if ($LASTEXITCODE -ne 0) { throw "compile failed: $Source" }
}

foreach ($name in @('check', 'bridge', 'verify', 'day', 'qrtest', 'weather35_exec', 'focus35_seed', 'focus35_test', 'pure35_test')) {
  Build -Name $name -Source "tests\native\$name.c"
}
Build -Name 'service35_cli' -Source 'tests\native\service35_cli.c' -Extra @('-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections')

function RunIn {
  param([string]$Name, [string]$Exe)
  $dir = Join-Path $root "build\test-runs\$Name"
  if (Test-Path -LiteralPath $dir) { Remove-Item -LiteralPath $dir -Recurse -Force }
  New-Item -ItemType Directory -Path $dir -Force | Out-Null
  Push-Location -LiteralPath $dir
  try {
    Write-Host "== $Name"
    & $Exe
    if ($LASTEXITCODE -ne 0) { throw "failed: $Name" }
  } finally { Pop-Location }
}

RunIn -Name 'verify' -Exe (Join-Path $bin 'verify.exe')
RunIn -Name 'day' -Exe (Join-Path $bin 'day.exe')
RunIn -Name 'focus35-test' -Exe (Join-Path $bin 'focus35_test.exe')
RunIn -Name 'pure35-test' -Exe (Join-Path $bin 'pure35_test.exe')

function NodeRun {
  param([string]$Script)
  Write-Host "== $Script"
  & node $Script
  if ($LASTEXITCODE -ne 0) { throw "failed: $Script" }
}
foreach ($t in @(
  'tests\glyph36_test.cjs',
  'tests\api35_test.cjs',
  'tests\weather35_test.cjs',
  'tests\qr35_test.cjs',
  'tests\qr_screen35_test.cjs',
  'tests\http35_test.cjs',
  'tests\migrate36_test.cjs',
  'tests\qa32.cjs',
  'tests\sort.cjs',
  'tests\phone35_test.cjs'
)) { NodeRun -Script $t }

Write-Host '== tests\phone35_test.cjs (WebKit / Safari engine)'
$env:BROWSER = 'webkit'
try { NodeRun -Script 'tests\phone35_test.cjs' }
finally { Remove-Item Env:BROWSER -ErrorAction SilentlyContinue }

Write-Host 'ALL V36 TESTS PASS'
