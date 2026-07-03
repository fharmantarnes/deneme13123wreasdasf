$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$failures = [Collections.Generic.List[string]]::new()
$matrixPath = Join-Path $root "docs\XAI_COMMAND_MATRIX.md"
$matrix = [IO.File]::ReadAllText($matrixPath)
$commandsSource = [IO.File]::ReadAllText(
  (Join-Path $root "modules\xai_bot_engine\commands.cpp"))
$runtimeSource = [IO.File]::ReadAllText(
  (Join-Path $root "modules\xai_bot_engine\xaibot_runtime.cpp"))
$menuSource = [IO.File]::ReadAllText(
  (Join-Path $root "modules\xai_bot_engine\xai_goldsrc_menu.cpp"))
$policySource = [IO.File]::ReadAllText(
  (Join-Path $root "modules\xai_bot_engine\xai_core_utils.cpp"))

function Fail([string]$message) {
  if (-not $failures.Contains($message)) {
    $failures.Add($message)
  }
}

$rows = @()
foreach ($line in [IO.File]::ReadAllLines($matrixPath)) {
  if ($line -match '^\|\s*`(?<command>xai(?:-system)?\s+[^`]+)`\s*\|\s*(?<owner>[^|]+)\|[\s\S]*\|\s*(?<status>[^|]+)\|') {
    $rows += [pscustomobject]@{
      Command = $Matches.command.Replace("\|", "|").Trim()
      Owner = $Matches.owner.Trim()
      Status = $Matches.status.Trim()
    }
  }
}
if ($rows.Count -lt 60) {
  Fail "command matrix has fewer than 60 handler rows"
}
foreach ($group in $rows | Group-Object { $_.Command.ToLowerInvariant() }) {
  if ($group.Count -gt 1) {
    Fail "duplicate command row: $($group.Name)"
  }
}
foreach ($row in $rows) {
  if ($row.Status -notmatch "^PASS \(handler\)" -or -not $row.Owner) {
    Fail "non-passing handler row: $($row.Command)"
  }
}

foreach ($family in @(
    "help", "status", "menu", "shop", "account", "auth", "admin",
    "hud", "bg", "bot", "bunny", "team", "config", "modules",
    "plugins", "gamedata", "diagnostics", "selftest", "assistant",
    "groq")) {
  if ($matrix -notmatch [regex]::Escape("xai $family")) {
    Fail "required matrix family missing: $family"
  }
}

foreach ($rootCommand in @(
    "menu", "shop", "account", "admin", "hud", "bg", "bot",
    "bunny", "team", "config", "modules", "plugins", "gamedata",
    "diagnostics", "selftest", "groq")) {
  if ($policySource -notmatch (
      '\{"' + [regex]::Escape($rootCommand) + '",')) {
    Fail "central policy family missing: $rootCommand"
  }
}

foreach ($routeToken in @(
    "xai_modules", "xai_plugins", "xai_gamedata", "xai_diagnostics",
    "xai_selftest", "xai_config_validate", "xai_bot_status",
    "xai_bot_remove", "xai_bot_waypoint", "xai_team_refresh")) {
  if ($commandsSource -notmatch [regex]::Escape($routeToken)) {
    Fail "central route target missing: $routeToken"
  }
}
foreach ($runtimeToken in @(
    "xai_bg_command", "xai_shop_purchase", "XaibotRuntime_BgActive",
    "same-virtual-friendly,different-virtual-enemy")) {
  if ($runtimeSource -notmatch [regex]::Escape($runtimeToken)) {
    Fail "runtime handler missing: $runtimeToken"
  }
}

$mainMenu = [regex]::Match(
  $menuSource,
  '(?s)static const xai_menu_item_t g_main_items\[\] = \{(?<body>.*?)\n\};')
if (-not $mainMenu.Success -or
    ([regex]::Matches($mainMenu.Groups["body"].Value, '\{"')).Count -ne 9) {
  Fail "main menu does not expose exactly nine declared feature entries"
}
foreach ($page in @(
    "main", "profile", "bots", "shop", "extra", "hud", "bg",
    "assistant", "settings", "admin")) {
  if ($menuSource -notmatch (
      '\{"' + [regex]::Escape($page) + '",')) {
    Fail "required menu page missing: $page"
  }
}
foreach ($menuContract in @(
    "#define XAI_MENU_PAGE_SIZE 5",
    'if \(!stricmp\(page->id, "admin"\) && !human_admin\) return 0;',
    "selection < 0 || selection > 10",
    "XaiCore_MenuNavigationAction",
    "state->last_key = selection",
    "state->callback_result")) {
  if ($menuSource -notmatch $menuContract) {
    Fail "menu navigation/authority contract missing: $menuContract"
  }
}

$pluginOwners = @(
  Get-ChildItem -LiteralPath (Join-Path $root "plugins") -Filter *.sma -File |
    Where-Object {
      [IO.File]::ReadAllText($_.FullName) -match
        'register_(?:cl|con)cmd\(\s*"xai"'
    }
)
if ($pluginOwners.Count) {
  Fail "duplicate plugin root owners: $($pluginOwners.Name -join ', ')"
}

$configPath = Join-Path $root "configs\bot-engine.cfg"
$keys = @{}
$lineNumber = 0
foreach ($line in [IO.File]::ReadAllLines($configPath)) {
  $lineNumber++
  $trimmed = $line.Trim()
  if (-not $trimmed -or $trimmed.StartsWith("#") -or
      $trimmed.StartsWith(";")) {
    continue
  }
  $equals = $trimmed.IndexOf("=")
  if ($equals -lt 1) {
    Fail "shipped bot config parse error on line $lineNumber"
    continue
  }
  $key = $trimmed.Substring(0, $equals).Trim().ToLowerInvariant()
  if ($keys.ContainsKey($key)) {
    Fail "shipped bot config duplicate key on line ${lineNumber}: $key"
  } else {
    $keys[$key] = $lineNumber
  }
}

if ($failures.Count) {
  $failures | ForEach-Object {
    Write-Host "[FAIL] $_" -ForegroundColor Red
  }
  exit 1
}
Write-Host "[PASS] Command matrix, owner, route, and config contracts passed." -ForegroundColor Green
