# XAI-System consolidation audit

| Area | Final owner | Release verification |
|---|---|---|
| Core runtime | `core/` | Clean x86 build |
| Bot and gameplay runtime | `modules/xai_bot_engine/` | Win32 SSE3 build and native tests |
| Native adapters | `core/modules/xai_*` | Eight packaged module DLLs |
| Policy/API plugins | `plugins/` | Ten compiled plugins without public root ownership |
| Configuration | `configs/` | One packaged tree and transactional parser test |
| Gamedata | `gamedata/` | Standard parser layout and archive presence |
| Waypoints | `assets/bots/waypoints/` | Gzip header/version/node validation |
| Runtime menu | XAI Bot Engine | One `ShowMenu` owner and per-player state |
| Public commands | XAI Bot Engine and Core | Unique owner matrix and handler gate |
| Runtime package | `addons/xai-system/` | Exact extracted tree verification |
| Release | `package/XAI-System-1.1.0-win32-sse3.zip` | Deterministic package and SHA-256 |

Duplicate plugin root registrations are removed. The bot runtime owns public
menu, account, shop, HUD, BG, assistant, diagnostic, and gameplay routing
through `xai_system_platform_services = 0`; plugins continue to provide their
bounded native/API functionality.

Configuration, state, logs, bot profiles, gamedata, and waypoint paths resolve
inside the single runtime directory. Existing unrelated directories are not
probed or modified.

Live engine checks remain mandatory for loader order, fake-client acceptance,
menu key delivery, map entities, and assistant network access. The exact
procedure is `docs/LIVE_SMOKE_TEST.md`.
