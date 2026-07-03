param(
  [ValidateRange(1, 32)]
  [int]$Jobs = 4
)

$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$core = Join-Path $root "core"
$botEngine = Join-Path $root "modules\xai_bot_engine"
$dependencyRoot = Join-Path $PSScriptRoot "dependencies"
$ambuild = Join-Path $dependencyRoot "ambuild"
$metamod = Join-Path $dependencyRoot "metamod-hl1"
$hlsdk = Join-Path $dependencyRoot "hlsdk"
$nasm = Join-Path $dependencyRoot "nasm-2.16.03\nasm.exe"
$bash = "C:\msys64\usr\bin\bash.exe"
$buildFolder = Join-Path $core "obj-windows"
$internalCoreDirectory = "am" + "xmodx"

function Assert-WorkspacePath([string]$Path) {
  $resolved = [IO.Path]::GetFullPath($Path)
  if (-not $resolved.StartsWith(
      $root + [IO.Path]::DirectorySeparatorChar,
      [StringComparison]::OrdinalIgnoreCase)) {
    throw "Path is outside the workspace: $resolved"
  }
  return $resolved
}

function Find-VisualStudioEnvironment {
  $candidates = @(
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
  )
  return $candidates | Where-Object { Test-Path -LiteralPath $_ } |
    Select-Object -First 1
}

$visualStudio = Find-VisualStudioEnvironment
foreach ($path in @(
    $bash, $ambuild, $metamod, $hlsdk, $nasm, $visualStudio
  )) {
  if (-not $path -or -not (Test-Path -LiteralPath $path)) {
    throw "Required build dependency is missing: $path"
  }
}

$buildFolder = Assert-WorkspacePath $buildFolder
if (Test-Path -LiteralPath $buildFolder) {
  Remove-Item -LiteralPath $buildFolder -Recurse -Force
}

$rootUnix = $root.Replace("\", "/")
$rootUnix = "/" + $rootUnix.Substring(0, 1).ToLowerInvariant() +
  $rootUnix.Substring(2)
$botCommand = @"
cd '$rootUnix/modules/xai_bot_engine'
export PATH=/mingw32/bin:/usr/bin:`$PATH
make distclean
make OSTYPE=win32 VARIANT=sse3 -j$Jobs
"@
& $bash -lc $botCommand
if ($LASTEXITCODE) {
  throw "XAI Bot Engine build failed with exit code $LASTEXITCODE."
}

$environment = & cmd.exe /d /c (
  "`"$visualStudio`" -no_logo -arch=x86 -host_arch=x64 >nul && set"
)
if ($LASTEXITCODE) {
  throw "Visual Studio x86 environment initialization failed."
}
foreach ($line in $environment) {
  $separator = $line.IndexOf("=")
  if ($separator -gt 0) {
    [Environment]::SetEnvironmentVariable(
      $line.Substring(0, $separator),
      $line.Substring($separator + 1),
      "Process"
    )
  }
}

$env:PYTHONPATH = $ambuild
Push-Location $core
try {
  python configure.py --enable-optimize --no-mysql `
    --disable-auto-versioning `
    --metamod="$metamod" `
    --hlsdk="$hlsdk" `
    --nasm="$nasm"
  if ($LASTEXITCODE) {
    throw "XAI-System Core configuration failed with exit code $LASTEXITCODE."
  }
} finally {
  Pop-Location
}

Push-Location $buildFolder
try {
  python -c "from ambuild2.run import cli_run; cli_run()" -j $Jobs
  if ($LASTEXITCODE) {
    throw "XAI-System Core build failed with exit code $LASTEXITCODE."
  }
} finally {
  Pop-Location
}

$requiredArtifacts = @(
  "modules\xai_bot_engine\xai_system_metahook.dll",
  "core\obj-windows\$internalCoreDirectory\xai_system_mm\xai_system_mm.dll",
  "core\obj-windows\modules\fun\fun_xai\fun_xai.dll",
  "core\obj-windows\modules\nvault\nvault_xai\nvault_xai.dll",
  "core\obj-windows\modules\json\json_xai\json_xai.dll",
  "core\obj-windows\modules\xai_bot_engine\xai_bot_engine\xai_bot_engine.dll",
  "core\obj-windows\modules\xai_hazard_engine\xai_hazard_engine\xai_hazard_engine.dll",
  "core\obj-windows\modules\xai_shield_engine\xai_shield_engine\xai_shield_engine.dll",
  "core\obj-windows\modules\xai_glow_engine\xai_glow_engine\xai_glow_engine.dll",
  "core\obj-windows\modules\xai_groq_bridge\xai_groq_bridge\xai_groq_bridge.dll",
  "core\obj-windows\plugins\xai_auth.xai",
  "core\obj-windows\plugins\xai_admin.xai",
  "core\obj-windows\plugins\xai_menu.xai",
  "core\obj-windows\plugins\xai_shop.xai",
  "core\obj-windows\plugins\xai_extra_shop.xai",
  "core\obj-windows\plugins\xai_hud.xai",
  "core\obj-windows\plugins\xai_battleground.xai",
  "core\obj-windows\plugins\xai_events.xai",
  "core\obj-windows\plugins\xai_friends.xai",
  "core\obj-windows\plugins\xai_groq.xai"
)
$missing = @($requiredArtifacts | Where-Object {
  -not (Test-Path -LiteralPath (Join-Path $root $_) -PathType Leaf)
})
if ($missing.Count) {
  throw "Build completed without required artifacts: $($missing -join ', ')"
}

Write-Host "[PASS] XAI-System clean Win32 SSE3 build succeeded." -ForegroundColor Green
Write-Host "BUILD_ARTIFACT_COUNT=$($requiredArtifacts.Count)"
