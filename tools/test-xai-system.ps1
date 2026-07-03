$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$bash = "C:\msys64\usr\bin\bash.exe"
$botTests = Join-Path $root "modules\xai_bot_engine\tests"

foreach ($test in @(
    "tests\xai-system-contract-tests.ps1",
    "tests\xai-policy-regression-tests.ps1",
    "tests\xai-command-matrix-tests.ps1"
  )) {
  & (Join-Path $root $test)
  if ($LASTEXITCODE) {
    throw "Focused PowerShell test failed: $test"
  }
}

& (Join-Path $root "tools\audit-xai-system.ps1")
if ($LASTEXITCODE) {
  throw "XAI-System audit gate failed during tests."
}

if (-not (Test-Path -LiteralPath $bash)) {
  throw "MSYS2 bash is required for native bot-engine tests: $bash"
}
$rootUnix = $root.Replace("\", "/")
$rootUnix = "/" + $rootUnix.Substring(0, 1).ToLowerInvariant() +
  $rootUnix.Substring(2)
$testCommand = @"
cd '$rootUnix/modules/xai_bot_engine/tests'
export PATH=/mingw32/bin:/usr/bin:`$PATH
make clean
make CXX=g++ test_name_sanitize test_posdata_list test_xaibot_menu test_xaibot_groq_key test_xai_v146 test_xai_core_utils test_xaibot_config test_xaibot_startup test_xaibot_runtime -j4
./test_name_sanitize
./test_posdata_list
./test_xaibot_menu
./test_xaibot_groq_key
./test_xai_v146
./test_xai_core_utils
./test_xaibot_config
./test_xaibot_startup
./test_xaibot_runtime
make clean
"@
& $bash -lc $testCommand
if ($LASTEXITCODE) {
  & $bash -lc "cd '$rootUnix/modules/xai_bot_engine/tests' && make clean"
  throw "Native bot-engine regression suite failed with exit code $LASTEXITCODE."
}

$leftovers = @(
  Get-ChildItem -LiteralPath $botTests -File -Force |
    Where-Object {
      $_.Extension -in @(".exe", ".o") -or
      (-not $_.Extension -and $_.Name -like "test_*")
    }
)
if ($leftovers.Count) {
  throw "Native test cleanup left generated files: $($leftovers.Name -join ', ')"
}

Write-Host "[PASS] XAI-System focused regression suite passed." -ForegroundColor Green
