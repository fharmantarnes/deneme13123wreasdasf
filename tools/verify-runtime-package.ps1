param(
  [string]$ArchivePath = ""
)

$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$version = (Get-Content -Raw -LiteralPath (
  Join-Path $root "XAI-System.version")).Trim()
if (-not $ArchivePath) {
  $ArchivePath = Join-Path $root (
    "package\XAI-System-$version-win32-sse3.zip")
}
$ArchivePath = [IO.Path]::GetFullPath($ArchivePath)
$failures = [Collections.Generic.List[string]]::new()
$extractRoot = Join-Path $root ".runtime-package-verify-$PID"

function Add-Failure([string]$message) {
  if (-not $failures.Contains($message)) {
    $failures.Add($message)
  }
}

function Require-File([string]$base, [string]$relative) {
  $path = Join-Path $base $relative
  if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
    Add-Failure "missing required package file: $($relative.Replace('\', '/'))"
  }
}

function Test-KeyValueConfig([string]$path) {
  $seen = @{}
  $lineNumber = 0
  foreach ($line in [IO.File]::ReadAllLines($path)) {
    $lineNumber++
    $trimmed = $line.Trim()
    if (-not $trimmed -or $trimmed.StartsWith("#") -or
        $trimmed.StartsWith(";")) {
      continue
    }
    $equals = $trimmed.IndexOf("=")
    if ($equals -lt 1) {
      Add-Failure "config parse error: $([IO.Path]::GetFileName($path)):$lineNumber missing '='"
      continue
    }
    $key = $trimmed.Substring(0, $equals).Trim()
    if ($key -notmatch "^[A-Za-z0-9_]+$") {
      Add-Failure "config key error: $([IO.Path]::GetFileName($path)):$lineNumber key=$key"
      continue
    }
    $normalized = $key.ToLowerInvariant()
    if ($seen.ContainsKey($normalized)) {
      Add-Failure "duplicate config key: $([IO.Path]::GetFileName($path)):$lineNumber key=$key"
    } else {
      $seen[$normalized] = $lineNumber
    }
  }
}

function Test-Waypoint([string]$path) {
  try {
    $input = [IO.File]::OpenRead($path)
    try {
      $gzip = [IO.Compression.GZipStream]::new(
        $input, [IO.Compression.CompressionMode]::Decompress)
      try {
        $memory = [IO.MemoryStream]::new()
        $gzip.CopyTo($memory)
        $payload = $memory.ToArray()
        $memory.Dispose()
      } finally {
        $gzip.Dispose()
      }
    } finally {
      $input.Dispose()
    }
  } catch {
    Add-Failure "waypoint gzip error: $([IO.Path]::GetFileName($path))"
    return
  }
  $magic = [byte[]](0x78, 0x61, 0x69, 0x62, 0x6f, 0x74, 0x00, 0x00)
  if ($payload.Length -lt 56) {
    Add-Failure "truncated waypoint: $([IO.Path]::GetFileName($path))"
    return
  }
  for ($i = 0; $i -lt $magic.Length; $i++) {
    if ($payload[$i] -ne $magic[$i]) {
      Add-Failure "invalid waypoint magic: $([IO.Path]::GetFileName($path))"
      return
    }
  }
  $formatVersion = [BitConverter]::ToInt32($payload, 8)
  $nodes = [BitConverter]::ToInt32($payload, 20)
  if ($formatVersion -ne 5 -or $nodes -lt 1 -or $nodes -gt 1024) {
    Add-Failure "unsupported waypoint header: $([IO.Path]::GetFileName($path)) version=$formatVersion nodes=$nodes"
  }
  if ($payload.Length -lt 56 + (32 * $nodes)) {
    Add-Failure "waypoint node payload is truncated: $([IO.Path]::GetFileName($path))"
  }
}

function Get-MatrixCommands([string]$matrixPath) {
  $rows = [Collections.Generic.List[object]]::new()
  foreach ($line in [IO.File]::ReadAllLines($matrixPath)) {
    if ($line -notmatch '^\|\s*`(?<command>xai(?:-system)?\s+[^`]+)`\s*\|\s*(?<owner>[^|]+)\|\s*(?<permission>[^|]+)\|\s*(?<output>[^|]+)\|\s*(?<status>[^|]+)\|') {
      continue
    }
    $rows.Add([pscustomobject]@{
      Command = $Matches.command.Replace("\|", "|").Trim()
      Owner = $Matches.owner.Trim()
      Permission = $Matches.permission.Trim()
      Output = $Matches.output.Trim()
      Status = $Matches.status.Trim()
    })
  }
  return $rows
}

if (-not (Test-Path -LiteralPath $ArchivePath -PathType Leaf)) {
  throw "Runtime package does not exist: $ArchivePath"
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead($ArchivePath)
try {
  $names = @($zip.Entries | ForEach-Object {
    $_.FullName.Replace("\", "/")
  })
  $duplicates = @($names | Group-Object | Where-Object Count -gt 1)
  foreach ($duplicate in $duplicates) {
    Add-Failure "duplicate ZIP entry: $($duplicate.Name)"
  }
  $retiredPath = "addons/" + "xai/"
  foreach ($name in $names) {
    if ($name.StartsWith($retiredPath,
        [StringComparison]::OrdinalIgnoreCase) -or
        $name.IndexOf("/$retiredPath",
          [StringComparison]::OrdinalIgnoreCase) -ge 0) {
      Add-Failure "retired runtime tree in ZIP: $name"
    }
    if ($name -match "(?i)(^|/)(obj|obj-windows|__pycache__)(/|$)" -or
        $name -match "(?i)[.](pdb|obj|o|lib|exp|bak|zip|log)$") {
      Add-Failure "build/stale artifact in ZIP: $name"
    }
  }
} finally {
  $zip.Dispose()
}

try {
  if (Test-Path -LiteralPath $extractRoot) {
    throw "Verifier extraction path already exists: $extractRoot"
  }
  [IO.Compression.ZipFile]::ExtractToDirectory($ArchivePath, $extractRoot)

  $expectedRoots = @("addons", "docs", "README.md", "XAI-System.version")
  $actualRoots = @(Get-ChildItem -LiteralPath $extractRoot -Force |
    ForEach-Object Name)
  foreach ($name in $actualRoots) {
    if ($name -notin $expectedRoots) {
      Add-Failure "unexpected extracted root: $name"
    }
  }
  foreach ($name in $expectedRoots) {
    if ($name -notin $actualRoots) {
      Add-Failure "missing extracted root: $name"
    }
  }

  $addons = Join-Path $extractRoot "addons"
  $addonChildren = @(Get-ChildItem -LiteralPath $addons -Force |
    ForEach-Object Name)
  if ($addonChildren.Count -ne 1 -or
      $addonChildren[0] -ne "xai-system") {
    Add-Failure "addons must contain exactly xai-system"
  }

  $runtime = Join-Path $addons "xai-system"
  $requiredFiles = @(
    "dlls\xai_system_metahook.dll",
    "dlls\xai_system_mm.dll",
    "configs\bot-engine.cfg",
    "configs\xai-system.cfg",
    "configs\metamod-loader.ini",
    "configs\modules.ini",
    "configs\plugins.ini",
    "data\gamedata\common.games.txt",
    "data\gamedata\common.games\master.games.txt",
    "data\gamedata\common.games\functions.engine.txt"
  )
  foreach ($relative in $requiredFiles) {
    Require-File $runtime $relative
  }
  foreach ($relative in @(
      "docs\ARCHITECTURE.md", "docs\BUILDING.md",
      "docs\INSTALLATION.md", "docs\XAI_COMMAND_MATRIX.md",
      "docs\LIVE_SMOKE_TEST.md")) {
    Require-File $extractRoot $relative
  }

  $moduleCount = @(Get-ChildItem -LiteralPath (
    Join-Path $runtime "modules") -Filter *.dll -File).Count
  $pluginCount = @(Get-ChildItem -LiteralPath (
    Join-Path $runtime "plugins") -Filter *.xai -File).Count
  if ($moduleCount -ne 8) {
    Add-Failure "expected 8 modules, found $moduleCount"
  }
  if ($pluginCount -ne 10) {
    Add-Failure "expected 10 plugins, found $pluginCount"
  }

  $botConfig = Join-Path $runtime "configs\bot-engine.cfg"
  if (Test-Path -LiteralPath $botConfig -PathType Leaf) {
    Test-KeyValueConfig $botConfig
    $configText = [IO.File]::ReadAllText($botConfig)
    foreach ($setting in @(
        "xai_version = 1.1.0-fable5-production-runtime",
        "xai_system_platform_services = 0",
        "menu_enabled = 1",
        "groq_enabled = 0",
        "xai_battleground_auto_start = 0")) {
      if ($configText -notmatch "(?m)^\s*$([regex]::Escape($setting))\s*$") {
        Add-Failure "required bot config setting missing: $setting"
      }
    }
  }

  $master = Join-Path $runtime (
    "data\gamedata\common.games\master.games.txt")
  $functions = Join-Path $runtime (
    "data\gamedata\common.games\functions.engine.txt")
  if ((Test-Path -LiteralPath $master -PathType Leaf) -and
      ([IO.File]::ReadAllText($master) -notmatch '"Game Master"')) {
    Add-Failure "gamedata master has no Game Master section"
  }
  if (Test-Path -LiteralPath $functions -PathType Leaf) {
    $gamedataText = [IO.File]::ReadAllText($functions)
    foreach ($signature in @("SV_DropClient", "Cvar_DirectSet")) {
      if ($gamedataText -notmatch [regex]::Escape($signature)) {
        Add-Failure "gamedata signature missing: $signature"
      }
    }
  }

  $waypoints = @(Get-ChildItem -LiteralPath (
    Join-Path $runtime "data\bots\waypoints") -Filter *.wpt -File)
  if (-not $waypoints.Count) {
    Add-Failure "no packaged waypoint files"
  }
  foreach ($waypoint in $waypoints) {
    Test-Waypoint $waypoint.FullName
  }

  $matrixPath = Join-Path $extractRoot "docs\XAI_COMMAND_MATRIX.md"
  $rows = @(Get-MatrixCommands $matrixPath)
  if ($rows.Count -lt 60) {
    Add-Failure "command matrix is incomplete: $($rows.Count) rows"
  }
  foreach ($group in $rows | Group-Object { $_.Command.ToLowerInvariant() }) {
    if ($group.Count -ne 1) {
      Add-Failure "duplicate command owner in matrix: $($group.Name)"
    }
  }
  foreach ($row in $rows) {
    if (-not $row.Owner -or $row.Status -notmatch "^PASS \(handler\)") {
      Add-Failure "command has no passing handler entry: $($row.Command)"
    }
  }

  $requiredCommands = @(
    "xai-system version", "xai-system modules", "xai-system plugins",
    "xai-system gamedata", "xai-system diagnostics",
    "xai help", "xai status", "xai menu", "xai shop",
    "xai account", "xai auth", "xai admin", "xai hud status",
    "xai bg status", "xai bg start", "xai bg stop", "xai bg teams",
    "xai bot status", "xai bot list", "xai bot add <count>",
    "xai bot remove <id|all>", "xai bot debug", "xai bunny status",
    "xai team status", "xai config status", "xai config reload",
    "xai config validate", "xai config paths", "xai modules",
    "xai plugins", "xai gamedata", "xai diagnostics",
    "xai selftest", "xai assistant status", "xai groq status"
  )
  $matrixCommands = @($rows | ForEach-Object Command)
  foreach ($command in $requiredCommands) {
    if ($command -notin $matrixCommands) {
      Add-Failure "required command missing from matrix: $command"
    }
  }

  foreach ($docName in @("INSTALLATION.md", "LIVE_SMOKE_TEST.md")) {
    $docPath = Join-Path $extractRoot "docs\$docName"
    foreach ($line in [IO.File]::ReadAllLines($docPath)) {
      $candidate = $line.Trim()
      if ($candidate -match "^(xai(?:-system)?\s+.+)$") {
        $candidate = $Matches[1].Trim()
        if ($candidate -notin $matrixCommands) {
          Add-Failure "documented command has no matrix handler entry: $candidate"
        }
      }
    }
  }
} finally {
  if (Test-Path -LiteralPath $extractRoot) {
    $resolvedExtract = [IO.Path]::GetFullPath($extractRoot)
    if (-not $resolvedExtract.StartsWith(
        $root + [IO.Path]::DirectorySeparatorChar,
        [StringComparison]::OrdinalIgnoreCase)) {
      throw "Unsafe verifier cleanup path: $resolvedExtract"
    }
    Remove-Item -LiteralPath $resolvedExtract -Recurse -Force
  }
}

if ($failures.Count) {
  $failures | ForEach-Object {
    Write-Host "[FAIL] $_" -ForegroundColor Red
  }
  exit 1
}

$sha256 = (Get-FileHash -LiteralPath $ArchivePath -Algorithm SHA256).Hash
Write-Host "[PASS] Runtime package content and extracted tree verified." -ForegroundColor Green
Write-Host "RUNTIME_PACKAGE=$ArchivePath"
Write-Host "RUNTIME_PACKAGE_SHA256=$sha256"
Write-Host "RUNTIME_WAYPOINTS=$($waypoints.Count)"
Write-Host "RUNTIME_COMMANDS=$($rows.Count)"
