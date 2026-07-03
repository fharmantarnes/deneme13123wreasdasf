# XAI-System architecture

## Runtime authority

XAI-System has two public command entry points:

- XAI Bot Engine owns the single `xai` router, permissions, runtime menus,
  gameplay services, bot control, diagnostics, and self-tests.
- XAI-System Core owns the `xai-system` server command and reports Core,
  module, plugin, gamedata, and hook state.

The ten policy plugins expose bounded APIs and feature logic but do not
register the public `xai` root. This prevents command fall-through, duplicate
responses, and competing menu owners. The raw GoldSrc `ShowMenu` implementation
in the bot runtime is the only public menu owner.

## Runtime layout

```text
addons/xai-system/
  dlls/
    xai_system_metahook.dll
    xai_system_mm.dll
  modules/
    xai_core_gameplay.dll
    xai_core_storage.dll
    xai_core_json.dll
    xai_bot_engine.dll
    xai_hazard_engine.dll
    xai_shield_engine.dll
    xai_glow_engine.dll
    xai_groq_bridge.dll
  plugins/
    xai_auth.xai
    xai_admin.xai
    xai_menu.xai
    xai_shop.xai
    xai_extra_shop.xai
    xai_hud.xai
    xai_battleground.xai
    xai_events.xai
    xai_friends.xai
    xai_groq.xai
  configs/
  data/
    gamedata/
      common.games.txt
      common.games/master.games.txt
      common.games/functions.engine.txt
    bots/waypoints/
    accounts/
    sessions/
    coin/
    ai-memory/
  logs/
  assets/
```

No other runtime directory is read, written, or created.

## Lifecycle and configuration

Bot creation is gated by plugin attachment, parsed configuration, active map,
first frame, initialized runtime, fake-client API availability, profiles,
names, and free slots. Every rejected add records a concrete reason.

Configuration reload is transactional. A candidate file is parsed and
validated first. Invalid input reports file, line, key, and reason while the
previous active settings and lifecycle-ready state are retained.

Core loads standard GoldSrc gameconfig files and publishes actual parsed,
disconnect-forward, and cvar-hook status. Teamplay uses `mp_teamplay` polling
once per second, with immediate manual refresh, so it does not depend solely
on a cvar hook.

## Gameplay state

Battleground virtual teams become authoritative for friendly/enemy targeting
while BG is active. Native teamplay remains visible but does not override BG
targeting. BG is disabled by default and starts only through an authorized
command or explicit auto-start configuration.

Player bhop and bot bunny movement use separate gates. Ladder, water,
elevator, use, and disabled states clear jump/duck state and reset cooldowns.

## Feature disposition

| Feature | Release disposition |
|---|---|
| Auth, account, roles, coin | COMPLETE |
| Central command router | COMPLETE |
| GoldSrc menu navigation | COMPLETE |
| Bot creation and diagnostics | ENGINE_LIMITED_WITH_SAFE_FALLBACK |
| Waypoint pack and map-object fallback | ENGINE_LIMITED_WITH_SAFE_FALLBACK |
| Shop and supported effects | COMPLETE |
| Extra shop | DISABLED_BY_DEFAULT_BUT_WORKING |
| HUD | COMPLETE |
| Battleground | DISABLED_BY_DEFAULT_BUT_WORKING |
| Events and friends | COMPLETE |
| Assistant transport | DISABLED_BY_DEFAULT_BUT_WORKING |
| Hazard, shield, glow | COMPLETE |

Engine-limited items expose a precise runtime failure or fallback reason; they
do not report success without evidence.
