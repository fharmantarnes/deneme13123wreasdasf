$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$failures = [Collections.Generic.List[string]]::new()

function Require-Match([string]$relative, [string]$pattern, [string]$label) {
  $path = Join-Path $root $relative
  if (-not (Test-Path -LiteralPath $path) -or
      [IO.File]::ReadAllText($path) -notmatch $pattern) {
    $failures.Add($label)
  }
}

Require-Match "plugins\xai_menu.sma" "MPROP_PERPAGE,\s*5" "menu pagination is not five items"
Require-Match "plugins\xai_auth.sma" "is_user_bot\(id\)[\s\S]*xai_bot_coin_get" "bot coin reads bypass the shared API"
Require-Match "plugins\xai_auth.sma" "current\s*>\s*XAI_MAX_COINS\s*-\s*amount" "coin overflow guard missing"
Require-Match "plugins\xai_auth.sma" "role\s*<=\s*XAI_ROLE_OWNER" "special roles can inherit human administration"
Require-Match "plugins\xai_auth.sma" "!is_user_bot\(id\)" "fake clients can inherit human administration"
Require-Match "plugins\xai_admin.sma" "xai_role_allows\(id,\s*XAI_ROLE_OWNER\)" "owner-only core authority missing"
Require-Match "plugins\xai_shop.sma" "Effect failed; coin refunded" "shop failure refund missing"
Require-Match "plugins\xai_shop.sma" "Bunny Boost is unavailable; no coin charged" "unsupported bunny item can debit coin"
Require-Match "plugins\xai_extra_shop.sma" "XAI_EXTRA_MAX_FILE_SIZE\s+65536" "catalog file bound missing"
Require-Match "plugins\xai_extra_shop.sma" 'contain\(path,\s*"\.\."\)' "catalog traversal guard missing"
Require-Match "plugins\xai_extra_shop.sma" "asset_path[\s\S]*model_path[\s\S]*sprite_path[\s\S]*sound_path" "catalog asset fields are not all validated"
Require-Match "plugins\xai_groq.sma" 'direct_prefix\(message,\s*"hey asistan"\)' "assistant trigger is not anchored"
Require-Match "plugins\xai_groq.sma" "new next = message\[length\]" "assistant trigger has no token boundary"
Require-Match "plugins\xai_battleground.sma" "xai_bot_set_bg_team" "BG teams are not exported to bot AI"
Require-Match "plugins\xai_battleground.sma" "xai_role_allows\(id,\s*XAI_ROLE_ADMIN\)" "BG start/stop is not admin-only"
Require-Match "plugins\xai_friends.sma" 'equali\(action,\s*"reject"\)' "friend request rejection missing"
Require-Match "plugins\xai_friends.sma" 'equali\(action,\s*"list"\)' "friend list action missing"
Require-Match "plugins\xai_hud.sma" "xai_hud_update_seconds" "HUD interval configuration missing"
Require-Match "core\modules\xai_hazard_engine\xai_hazard_engine.cpp" "XAI_HAZARD_MAX_ENTITIES\s+256" "hazard scan is not bounded"
Require-Match "core\modules\xai_hazard_engine\xai_hazard_engine.cpp" "bool visited\[XAI_HAZARD_MAX_ENTITIES\]" "hazard graph cycle guard missing"
Require-Match "core\modules\xai_hazard_engine\xai_hazard_engine.cpp" "xai_hazard_safezone_get" "hazard safe-zone state API missing"
Require-Match "core\modules\xai_shield_engine\xai_shield_engine.cpp" "DAMAGE_NO" "all-damage shield state missing"
Require-Match "core\modules\xai_shield_engine\xai_shield_engine.cpp" "IN_ATTACK\s*\|\s*IN_ATTACK2" "shield attack cancellation missing"
Require-Match "core\modules\xai_glow_engine\xai_glow_engine.cpp" "saved_color" "glow render restore state missing"
Require-Match "modules\xai_bot_engine\xai_groq_bridge_export.cpp" "XaibotGroq_QueuePrompt" "assistant does not use the async queue"
Require-Match "modules\xai_bot_engine\xaibot_runtime.cpp" "xai_system_platform_services" "duplicate platform ownership guard missing"
Require-Match "modules\xai_bot_engine\commands.cpp" "XaiBuildDirectRoot" "central command router missing"
Require-Match "modules\xai_bot_engine\commands.cpp" "BotLastAddError" "bot add reason propagation missing"
Require-Match "modules\xai_bot_engine\xai_goldsrc_menu.cpp" "XaiGoldsrcMenu_Debug" "menu state diagnostics missing"
Require-Match "modules\xai_bot_engine\dll.cpp" "next_teamplay_poll" "teamplay polling fallback missing"
$coreCommandPath = "core\" + ("am" + "xmodx") + "\srvcmd.cpp"
Require-Match $coreCommandPath 'strcmp\(cmd,\s*"gamedata"\)' "system gamedata command missing"

$pluginRootOwners = @(
  Get-ChildItem -LiteralPath (Join-Path $root "plugins") -Filter *.sma -File |
    Where-Object {
      [IO.File]::ReadAllText($_.FullName) -match
        'register_clcmd\(\s*"xai"'
    }
)
if ($pluginRootOwners.Count) {
  $failures.Add(
    "duplicate plugin xai root owners: $($pluginRootOwners.Name -join ', ')")
}

$extraShop = [IO.File]::ReadAllText((Join-Path $root "plugins\xai_extra_shop.sma"))
if ($extraShop -match "server_cmd|server_exec|client_cmd") {
  $failures.Add("extra-shop can execute commands")
}

if ($failures.Count) {
  $failures | ForEach-Object { Write-Host "[FAIL] $_" -ForegroundColor Red }
  exit 1
}
Write-Host "[PASS] XAI-System architecture and safety contract tests passed." -ForegroundColor Green
