param(
  [string]$PackageRoot = "",
  [string]$ArchivePath = ""
)

$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$version = (Get-Content -Raw -LiteralPath (
  Join-Path $root "XAI-System.version")).Trim()
$expectedArchiveName = "XAI-System-$version-win32-sse3.zip"
if (-not $ArchivePath) {
  $ArchivePath = Join-Path $root "package\$expectedArchiveName"
}
$failures = [Collections.Generic.List[string]]::new()

$historicalLong = "A" + "MX Mod X"
$historicalCompact = "am" + "xmodx"
$historicalShort = "am" + "xx"
$historicalBotPath = "jk" + "_botti"
$historicalBotSymbol = "jk" + "botti"
$historicalBotPackage = "bot" + "10k"
$restrictedPhrases = @(
  ("private" + " license"),
  ("license" + " purchased"),
  ("special" + " source"),
  ("bought" + " source"),
  ("derived" + " from"),
  ("fork" + " of")
)
$brandTerms = @(
  $historicalLong,
  $historicalCompact,
  $historicalBotPath,
  $historicalBotSymbol,
  $historicalBotPackage
)
$brandPattern = "(?i)(" +
  (($brandTerms | ForEach-Object { [regex]::Escape($_) }) -join "|") +
  "|(?<![A-Za-z0-9_])" + [regex]::Escape($historicalShort) +
  "(?![A-Za-z0-9_]))"
$restrictedPattern = "(?i)(" +
  (($restrictedPhrases | ForEach-Object { [regex]::Escape($_) }) -join "|") +
  ")"
$forbiddenTextPattern = "$brandPattern|$restrictedPattern"
$forbiddenPathPattern = "(?i)(" +
  ((@(
    $historicalCompact,
    $historicalShort,
    $historicalBotPath,
    $historicalBotSymbol,
    $historicalBotPackage
  ) | ForEach-Object { [regex]::Escape($_) }) -join "|") +
  ")"
$secretPattern = "gsk_[A-Za-z0-9_-]{20,}"
$retiredRuntimePathPattern =
  "(?i)(?:valve[\\/])?addons[\\/]xai[\\/]|xai_logo[.]cfg"

function Add-Failure([string]$Message) {
  if (-not $failures.Contains($Message)) {
    $failures.Add($Message)
  }
}

function Get-RelativePath([string]$Base, [string]$Path) {
  return [IO.Path]::GetFullPath($Path).Substring(
    [IO.Path]::GetFullPath($Base).TrimEnd("\").Length
  ).TrimStart("\").Replace("\", "/")
}

function Test-TextContent([string]$Label, [string]$Text) {
  $runtimePathScan = $Text
  if ($Label -in @("docs/INSTALLATION.md", "docs/FINAL_REPORT.md")) {
    $runtimePathScan = [regex]::Replace(
      $runtimePathScan,
      "(?s)<!-- XAI-INSTALL-CLEANUP-BEGIN -->.*?" +
        "<!-- XAI-INSTALL-CLEANUP-END -->",
      ""
    )
  }
  if ($runtimePathScan -match $retiredRuntimePathPattern) {
    Add-Failure "retired runtime path outside marked cleanup note: $Label"
  }
  if ($Text -match $forbiddenTextPattern) {
    Add-Failure "forbidden branding or restricted wording: $Label"
  }
  if ($Text -match $secretPattern) {
    Add-Failure "possible hardcoded API secret: $Label"
  }
}

$allowedRootDirectories = @(
  ".git", "assets", "configs", "core", "docs", "modules",
  "gamedata", "package", "plugins", "tests", "tools"
)
Get-ChildItem -LiteralPath $root -Force -Directory | ForEach-Object {
  if ($_.Name -notin $allowedRootDirectories) {
    Add-Failure "unexpected root directory: $($_.Name)"
  }
}
foreach ($requiredRootFile in @(
    "README.md", "XAI-System.version"
  )) {
  if (-not (Test-Path -LiteralPath (
      Join-Path $root $requiredRootFile) -PathType Leaf)) {
    Add-Failure "missing root file: $requiredRootFile"
  }
}

$artifactDirectoryNames = @(
  ".git", ".svn", ".hg", "__pycache__", ".pytest_cache",
  "obj", "obj-windows", "backup", "backups", "compat",
  "migration", "legacy", "tmp", "temp"
)
Get-ChildItem -LiteralPath $root -Recurse -Force -Directory |
  Where-Object {
    $_.FullName -notlike (Join-Path $PSScriptRoot "dependencies\*") -and
    $_.FullName -ne (Join-Path $root ".git") -and
    $_.FullName -notlike (Join-Path $root ".git\*") -and
    $_.Name.ToLowerInvariant() -in $artifactDirectoryNames
  } |
  ForEach-Object {
    Add-Failure "generated or obsolete directory: $(
      Get-RelativePath $root $_.FullName)"
  }

$artifactExtensions = @(
  ".bak", ".old", ".orig", ".rej", ".pdb", ".obj", ".o", ".pyc"
)
Get-ChildItem -LiteralPath $root -Recurse -Force -File |
  Where-Object {
    $_.FullName -notlike (Join-Path $PSScriptRoot "dependencies\*") -and
    $_.FullName -notlike (Join-Path $root "package\*") -and
    ($_.Extension.ToLowerInvariant() -in $artifactExtensions -or
      $_.Name.EndsWith("~"))
  } |
  ForEach-Object {
    Add-Failure "generated or backup file: $(
      Get-RelativePath $root $_.FullName)"
  }

$publicTextFiles = [Collections.Generic.List[IO.FileInfo]]::new()
foreach ($source in @(
    "README.md", "docs", "configs", "plugins", "tests", "tools"
  )) {
  $path = Join-Path $root $source
  if (Test-Path -LiteralPath $path -PathType Leaf) {
    $publicTextFiles.Add((Get-Item -LiteralPath $path))
    continue
  }
  Get-ChildItem -LiteralPath $path -Recurse -File -Force |
    Where-Object {
      $_.FullName -notlike (Join-Path $PSScriptRoot "dependencies\*")
    } |
    ForEach-Object { $publicTextFiles.Add($_) }
}

Get-ChildItem -LiteralPath (Join-Path $root "modules\xai_bot_engine") `
  -File -Force |
  Where-Object {
    $_.Extension.ToLowerInvariant() -in @(
      ".c", ".cpp", ".h", ".hpp", ".md", ".txt", ".cfg", ".json"
    )
  } |
  ForEach-Object { $publicTextFiles.Add($_) }
Get-ChildItem -LiteralPath (Join-Path $root "modules\xai_groq_bridge") `
  -Recurse -File -Force |
  ForEach-Object { $publicTextFiles.Add($_) }
Get-ChildItem -LiteralPath (Join-Path $root "core\modules") `
  -Recurse -File -Force |
  Where-Object {
    $_.FullName -match "[\\/]xai_[^\\/]+[\\/]" -and
    $_.Extension.ToLowerInvariant() -in @(".c", ".cpp", ".h", ".hpp", ".txt")
  } |
  ForEach-Object { $publicTextFiles.Add($_) }

$textExtensions = @(
  ".c", ".cpp", ".h", ".hpp", ".md", ".ps1", ".sma", ".inc",
  ".cfg", ".ini", ".json", ".txt", ".yml", ".yaml", ".py", ".sh"
)
foreach ($file in $publicTextFiles | Sort-Object FullName -Unique) {
  if ($file.Extension.ToLowerInvariant() -notin $textExtensions) {
    continue
  }
  $relative = Get-RelativePath $root $file.FullName
  Test-TextContent $relative ([IO.File]::ReadAllText($file.FullName))
  if ($relative -match $forbiddenPathPattern) {
    Add-Failure "forbidden product-source path: $relative"
  }
}

Get-ChildItem -LiteralPath (Join-Path $root "plugins") -Filter "*.sma" -File |
  ForEach-Object {
    $text = [IO.File]::ReadAllText($_.FullName)
    foreach ($match in [regex]::Matches(
        $text, 'register_(?:cl|con)cmd\("([^"]+)"')) {
      if ($match.Groups[1].Value -notin @("xai", "say", "say_team")) {
        Add-Failure "unscoped public command: $($_.Name)"
      }
    }
    if ($_.Name -eq "xai_extra_shop.sma" -and
        $text -match "server_exec|server_cmd\s*\(|client_cmd\s*\(") {
      Add-Failure "extra-shop can execute commands"
    }
  }

foreach ($requiredConfig in @(
    "xai-system.cfg", "core.ini", "plugins.ini", "modules.ini",
    "bot-engine.cfg", "metamod-loader.ini",
    "extra-shop\ek-itemler.json",
    "extra-shop\ek-skin.json",
    "extra-shop\ek-tail.json",
    "extra-shop\ek-sapka.json",
    "extra-shop\ek-pelerin.json"
  )) {
  if (-not (Test-Path -LiteralPath (
      Join-Path $root "configs\$requiredConfig") -PathType Leaf)) {
    Add-Failure "missing canonical config: $requiredConfig"
  }
}

$catalogRoot = Join-Path $root "configs\extra-shop"
Get-ChildItem -LiteralPath $catalogRoot -Filter "*.json" -File |
  ForEach-Object {
    if ($_.Length -gt 65536) {
      Add-Failure "extra-shop catalog exceeds 64 KiB: $($_.Name)"
      return
    }
    try {
      $catalog = Get-Content -Raw -LiteralPath $_.FullName | ConvertFrom-Json
    } catch {
      Add-Failure "invalid extra-shop JSON: $($_.Name)"
      return
    }
    if ($catalog.schema_version -ne 1 -or $catalog.items.Count -gt 64) {
      Add-Failure "invalid extra-shop schema/count: $($_.Name)"
    }
    foreach ($item in $catalog.items) {
      foreach ($property in @(
          "asset_path", "model_path", "sprite_path", "sound_path"
        )) {
        $value = [string]$item.$property
        if ($value -and (
            $value -match "(^[/\\]|^[A-Za-z]:|(^|[/\\])\.\.([/\\]|$))" -or
            $value -match "[\x00-\x1F\x7F]" -or
            $value -notmatch "^(models|sprites|sounds|textures)/"
          )) {
          Add-Failure "unsafe catalog path in $($_.Name): $property"
        }
      }
    }
  }

$expectedFiles = @(
  "addons/xai-system/dlls/xai_system_mm.dll",
  "addons/xai-system/dlls/xai_system_metahook.dll",
  "addons/xai-system/modules/xai_core_gameplay.dll",
  "addons/xai-system/modules/xai_core_storage.dll",
  "addons/xai-system/modules/xai_core_json.dll",
  "addons/xai-system/modules/xai_bot_engine.dll",
  "addons/xai-system/modules/xai_hazard_engine.dll",
  "addons/xai-system/modules/xai_shield_engine.dll",
  "addons/xai-system/modules/xai_glow_engine.dll",
  "addons/xai-system/modules/xai_groq_bridge.dll",
  "addons/xai-system/plugins/xai_auth.xai",
  "addons/xai-system/plugins/xai_admin.xai",
  "addons/xai-system/plugins/xai_menu.xai",
  "addons/xai-system/plugins/xai_shop.xai",
  "addons/xai-system/plugins/xai_extra_shop.xai",
  "addons/xai-system/plugins/xai_hud.xai",
  "addons/xai-system/plugins/xai_battleground.xai",
  "addons/xai-system/plugins/xai_events.xai",
  "addons/xai-system/plugins/xai_friends.xai",
  "addons/xai-system/plugins/xai_groq.xai",
  "addons/xai-system/configs/xai-system.cfg",
  "addons/xai-system/configs/core.ini",
  "addons/xai-system/configs/plugins.ini",
  "addons/xai-system/configs/modules.ini",
  "addons/xai-system/configs/bot-engine.cfg",
  "addons/xai-system/data/gamedata/common.games.txt",
  "addons/xai-system/data/gamedata/common.games/master.games.txt",
  "addons/xai-system/data/gamedata/common.games/functions.engine.txt",
  "README.md",
  "XAI-System.version",
  "docs/ARCHITECTURE.md",
  "docs/BUILDING.md",
  "docs/INSTALLATION.md",
  "docs/XAI_COMMAND_MATRIX.md",
  "docs/LIVE_SMOKE_TEST.md"
)
$allowedRuntimeBinaries = @(
  "addons/xai-system/dlls/xai_system_mm.dll",
  "addons/xai-system/dlls/xai_system_metahook.dll",
  "addons/xai-system/modules/xai_core_gameplay.dll",
  "addons/xai-system/modules/xai_core_storage.dll",
  "addons/xai-system/modules/xai_core_json.dll",
  "addons/xai-system/modules/xai_bot_engine.dll",
  "addons/xai-system/modules/xai_hazard_engine.dll",
  "addons/xai-system/modules/xai_shield_engine.dll",
  "addons/xai-system/modules/xai_glow_engine.dll",
  "addons/xai-system/modules/xai_groq_bridge.dll"
)
$allowedPlugins = @(
  "xai_auth.xai", "xai_admin.xai", "xai_menu.xai", "xai_shop.xai",
  "xai_extra_shop.xai", "xai_hud.xai", "xai_battleground.xai",
  "xai_events.xai", "xai_friends.xai", "xai_groq.xai"
) | ForEach-Object { "addons/xai-system/plugins/$_" }

function Test-PackageEntry(
  [string]$Name,
  [byte[]]$Bytes,
  [bool]$IsDirectory
) {
  $normalized = $Name.Replace("\", "/")
  if ($normalized -match $forbiddenPathPattern) {
    Add-Failure "forbidden package path: $normalized"
  }
  if ($IsDirectory) {
    return
  }
  if ($normalized -match "(?i)\.(pdb|lib|exp|obj|o|pyc|zip|bak|log)$") {
    Add-Failure "build or temporary artifact in package: $normalized"
  }
  if ($normalized.StartsWith("addons/xai-system/dlls/") -or
      $normalized.StartsWith("addons/xai-system/modules/")) {
    if ($normalized -notin $allowedRuntimeBinaries) {
      Add-Failure "unexpected runtime binary: $normalized"
    }
  }
  if ($normalized.StartsWith("addons/xai-system/plugins/") -and
      $normalized -notin $allowedPlugins) {
    Add-Failure "unexpected runtime plugin: $normalized"
  }
  $extension = [IO.Path]::GetExtension($normalized).ToLowerInvariant()
  if ($extension -in @(
      ".cfg", ".ini", ".txt", ".json", ".md", ".sma", ".inc", ".ps1"
    )) {
    Test-TextContent $normalized ([Text.Encoding]::UTF8.GetString($Bytes))
  }
  if ($extension -in @(".dll", ".exe", ".xai")) {
    $ascii = [Text.Encoding]::ASCII.GetString($Bytes)
    if ($ascii -match $brandPattern) {
      Add-Failure "forbidden runtime binary string: $normalized"
    }
    if ($ascii -match $secretPattern) {
      Add-Failure "possible runtime API secret: $normalized"
    }
  }
}

$packageNames = [Collections.Generic.List[string]]::new()
if ($PackageRoot) {
  $resolvedPackageRoot = [IO.Path]::GetFullPath($PackageRoot)
  if (-not (Test-Path -LiteralPath $resolvedPackageRoot -PathType Container)) {
    Add-Failure "package staging root does not exist: $resolvedPackageRoot"
  } else {
    Get-ChildItem -LiteralPath $resolvedPackageRoot -Recurse -Force |
      ForEach-Object {
        $name = Get-RelativePath $resolvedPackageRoot $_.FullName
        if ($_.PSIsContainer) {
          $packageNames.Add($name.TrimEnd("/") + "/")
          Test-PackageEntry $name @() $true
        } else {
          $packageNames.Add($name)
          Test-PackageEntry $name ([IO.File]::ReadAllBytes($_.FullName)) $false
        }
      }
  }
} else {
  if (-not (Test-Path -LiteralPath $ArchivePath -PathType Leaf)) {
    Add-Failure "release archive is missing: $ArchivePath"
  } else {
    if ([IO.Path]::GetFileName($ArchivePath) -ne $expectedArchiveName) {
      Add-Failure "unexpected release archive name: $(
        [IO.Path]::GetFileName($ArchivePath))"
    }
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::OpenRead(
      [IO.Path]::GetFullPath($ArchivePath))
    try {
      foreach ($entry in $zip.Entries) {
        $name = $entry.FullName.Replace("\", "/")
        $packageNames.Add($name)
        $isDirectory = -not $entry.Name
        $bytes = @()
        if (-not $isDirectory) {
          $memory = [IO.MemoryStream]::new()
          $stream = $entry.Open()
          try {
            $stream.CopyTo($memory)
            $bytes = $memory.ToArray()
          } finally {
            $stream.Dispose()
            $memory.Dispose()
          }
        }
        Test-PackageEntry $name $bytes $isDirectory
      }
    } finally {
      $zip.Dispose()
    }
  }
}

foreach ($required in $expectedFiles) {
  if ($required -notin $packageNames) {
    Add-Failure "missing package file: $required"
  }
}

if (-not $PackageRoot) {
  $packageItems = @(Get-ChildItem -LiteralPath (
    Join-Path $root "package") -Force)
  $unexpected = @($packageItems | Where-Object {
    $_.PSIsContainer -or $_.Name -ne $expectedArchiveName
  })
  if ($unexpected.Count) {
    Add-Failure "package directory contains non-release artifacts"
  }
}

if ($failures.Count) {
  $failures | ForEach-Object {
    Write-Host "[FAIL] $_" -ForegroundColor Red
  }
  exit 1
}

Write-Host (
  "[PASS] XAI-System source, structure, command, config, secret, " +
  "package-path, and binary-string audits passed."
) -ForegroundColor Green
