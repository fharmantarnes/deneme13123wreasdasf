param(
  [string]$Version = ""
)

$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$packageDir = Join-Path $root "package"
if (-not $Version) {
  $Version = (Get-Content -Raw -LiteralPath (
    Join-Path $root "XAI-System.version")).Trim()
}
if ($Version -notmatch "^\d+\.\d+\.\d+$") {
  throw "Version must use semantic version format: $Version"
}

$name = "XAI-System-$Version-win32-sse3"
$stage = Join-Path $packageDir ".$name.stage"
$archive = Join-Path $packageDir "$name.zip"
$runtime = Join-Path $stage "addons\xai-system"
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

function Copy-RequiredFile(
  [string]$SourceRelative,
  [string]$DestinationRelative
) {
  $source = Join-Path $root $SourceRelative
  $destination = Join-Path $stage $DestinationRelative
  if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
    throw "Required package input is missing: $SourceRelative"
  }
  $parent = Split-Path -Parent $destination
  if (-not (Test-Path -LiteralPath $parent)) {
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
  }
  Copy-Item -LiteralPath $source -Destination $destination
}

New-Item -ItemType Directory -Path $packageDir -Force | Out-Null
$packageDir = Assert-WorkspacePath $packageDir
Get-ChildItem -LiteralPath $packageDir -Force | ForEach-Object {
  $candidate = Assert-WorkspacePath $_.FullName
  Remove-Item -LiteralPath $candidate -Recurse -Force
}

$runtimeDirectories = @(
  "dlls",
  "modules",
  "plugins",
  "configs",
  "data",
  "data\accounts",
  "data\bots",
  "data\bots\waypoints",
  "data\gamedata",
  "data\sessions",
  "data\coin",
  "data\ai-memory",
  "logs",
  "assets",
  "assets\extra-shop",
  "assets\models",
  "assets\sprites",
  "assets\sounds",
  "assets\textures"
)
foreach ($relative in $runtimeDirectories) {
  New-Item -ItemType Directory -Path (Join-Path $runtime $relative) -Force |
    Out-Null
}

$fileMap = [ordered]@{
  "modules\xai_bot_engine\xai_system_metahook.dll" =
    "addons\xai-system\dlls\xai_system_metahook.dll"
  "core\obj-windows\modules\fun\fun_xai\fun_xai.dll" =
    "addons\xai-system\modules\xai_core_gameplay.dll"
  "core\obj-windows\modules\nvault\nvault_xai\nvault_xai.dll" =
    "addons\xai-system\modules\xai_core_storage.dll"
  "core\obj-windows\modules\json\json_xai\json_xai.dll" =
    "addons\xai-system\modules\xai_core_json.dll"
  "core\obj-windows\modules\xai_bot_engine\xai_bot_engine\xai_bot_engine.dll" =
    "addons\xai-system\modules\xai_bot_engine.dll"
  "core\obj-windows\modules\xai_hazard_engine\xai_hazard_engine\xai_hazard_engine.dll" =
    "addons\xai-system\modules\xai_hazard_engine.dll"
  "core\obj-windows\modules\xai_shield_engine\xai_shield_engine\xai_shield_engine.dll" =
    "addons\xai-system\modules\xai_shield_engine.dll"
  "core\obj-windows\modules\xai_glow_engine\xai_glow_engine\xai_glow_engine.dll" =
    "addons\xai-system\modules\xai_glow_engine.dll"
  "core\obj-windows\modules\xai_groq_bridge\xai_groq_bridge\xai_groq_bridge.dll" =
    "addons\xai-system\modules\xai_groq_bridge.dll"
  "core\obj-windows\plugins\xai_auth.xai" =
    "addons\xai-system\plugins\xai_auth.xai"
  "core\obj-windows\plugins\xai_admin.xai" =
    "addons\xai-system\plugins\xai_admin.xai"
  "core\obj-windows\plugins\xai_menu.xai" =
    "addons\xai-system\plugins\xai_menu.xai"
  "core\obj-windows\plugins\xai_shop.xai" =
    "addons\xai-system\plugins\xai_shop.xai"
  "core\obj-windows\plugins\xai_extra_shop.xai" =
    "addons\xai-system\plugins\xai_extra_shop.xai"
  "core\obj-windows\plugins\xai_hud.xai" =
    "addons\xai-system\plugins\xai_hud.xai"
  "core\obj-windows\plugins\xai_battleground.xai" =
    "addons\xai-system\plugins\xai_battleground.xai"
  "core\obj-windows\plugins\xai_events.xai" =
    "addons\xai-system\plugins\xai_events.xai"
  "core\obj-windows\plugins\xai_friends.xai" =
    "addons\xai-system\plugins\xai_friends.xai"
  "core\obj-windows\plugins\xai_groq.xai" =
    "addons\xai-system\plugins\xai_groq.xai"
  "README.md" = "README.md"
  "XAI-System.version" = "XAI-System.version"
  "docs\ARCHITECTURE.md" = "docs\ARCHITECTURE.md"
  "docs\BUILDING.md" = "docs\BUILDING.md"
  "docs\INSTALLATION.md" = "docs\INSTALLATION.md"
  "docs\XAI_COMMAND_MATRIX.md" = "docs\XAI_COMMAND_MATRIX.md"
  "docs\LIVE_SMOKE_TEST.md" = "docs\LIVE_SMOKE_TEST.md"
}
$fileMap[
  "core\obj-windows\$internalCoreDirectory\xai_system_mm\xai_system_mm.dll"
] = "addons\xai-system\dlls\xai_system_mm.dll"
foreach ($entry in $fileMap.GetEnumerator()) {
  Copy-RequiredFile $entry.Key $entry.Value
}

foreach ($item in Get-ChildItem -LiteralPath (Join-Path $root "configs") -Force) {
  Copy-Item -LiteralPath $item.FullName `
    -Destination (Join-Path $runtime "configs") -Recurse
}
foreach ($item in Get-ChildItem -LiteralPath (
    Join-Path $root "assets\extra-shop") -Force) {
  Copy-Item -LiteralPath $item.FullName `
    -Destination (Join-Path $runtime "assets\extra-shop") -Recurse
}
foreach ($item in Get-ChildItem -LiteralPath (
    Join-Path $root "assets\bots\waypoints") -File -Force) {
  Copy-Item -LiteralPath $item.FullName `
    -Destination (Join-Path $runtime "data\bots\waypoints")
}
foreach ($item in Get-ChildItem -LiteralPath (
    Join-Path $root "gamedata") -Force) {
  Copy-Item -LiteralPath $item.FullName `
    -Destination (Join-Path $runtime "data\gamedata") -Recurse
}

$releaseTimestamp = [DateTimeOffset]::new(
  2026, 1, 1, 0, 0, 0, [TimeSpan]::Zero)
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stageResolved = [IO.Path]::GetFullPath($stage)
$archiveStream = [IO.File]::Open(
  $archive,
  [IO.FileMode]::CreateNew,
  [IO.FileAccess]::Write,
  [IO.FileShare]::None
)
$zipWriter = [IO.Compression.ZipArchive]::new(
  $archiveStream,
  [IO.Compression.ZipArchiveMode]::Create,
  $false
)
try {
  $items = Get-ChildItem -LiteralPath $stage -Recurse -Force |
    Sort-Object {
      $_.FullName.Substring($stageResolved.Length + 1).Replace("\", "/")
    }
  foreach ($item in $items) {
    $relative = $item.FullName.Substring(
      $stageResolved.Length + 1).Replace("\", "/")
    if ($item.PSIsContainer) {
      $relative += "/"
    }
    $entry = $zipWriter.CreateEntry(
      $relative,
      [IO.Compression.CompressionLevel]::Optimal
    )
    $entry.LastWriteTime = $releaseTimestamp
    if (-not $item.PSIsContainer) {
      $inputStream = $item.OpenRead()
      try {
        $outputStream = $entry.Open()
        try {
          $inputStream.CopyTo($outputStream)
        } finally {
          $outputStream.Dispose()
        }
      } finally {
        $inputStream.Dispose()
      }
    }
  }
} finally {
  $zipWriter.Dispose()
  $archiveStream.Dispose()
  if (Test-Path -LiteralPath $stage) {
    Remove-Item -LiteralPath (Assert-WorkspacePath $stage) -Recurse -Force
  }
}

$cleanupPaths = @(
  (Join-Path $root "core\obj-windows"),
  (Join-Path $root "modules\xai_bot_engine\obj"),
  (Join-Path $root "modules\xai_bot_engine\xai_system_metahook.dll")
)
foreach ($path in $cleanupPaths) {
  if (Test-Path -LiteralPath $path) {
    Remove-Item -LiteralPath (Assert-WorkspacePath $path) -Recurse -Force
  }
}

& (Join-Path $root "tools\audit-xai-system.ps1") -ArchivePath $archive
if ($LASTEXITCODE) {
  throw "Release archive audit failed."
}

$zip = [IO.Compression.ZipFile]::OpenRead($archive)
try {
  $fileCount = @($zip.Entries | Where-Object { $_.Name }).Count
  $entryCount = $zip.Entries.Count
} finally {
  $zip.Dispose()
}
$archiveItem = Get-Item -LiteralPath $archive
$sha256 = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash

Write-Host "[PASS] Deterministic XAI-System package created." -ForegroundColor Green
Write-Host "ZIP_PATH=$archive"
Write-Host "ZIP_FILE_COUNT=$fileCount"
Write-Host "ZIP_ENTRY_COUNT=$entryCount"
Write-Host "ZIP_BYTES=$($archiveItem.Length)"
Write-Host "ZIP_SHA256=$sha256"
