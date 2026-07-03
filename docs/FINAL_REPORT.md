# XAI-System v1.1.0-fable5-production-runtime final report

## Release gates

| Gate | Result | Evidence |
|---|---|---|
| Clean Win32 SSE3/x86 build | PASS | 20 required build artifacts |
| Deterministic package staging | PASS | 81 files, 117 ZIP entries |
| Source/package/binary audit | PASS | Zero audit findings |
| Focused PowerShell/native tests | PASS | Contracts, config fixtures, menu/router, runtime movement |
| Runtime package verifier | PASS | Exact extraction tree, 25 waypoints, 85 command rows |

Release archive:

```text
C:\Users\MONSTER\Desktop\xai-system\package\XAI-System-1.1.0-win32-sse3.zip
```

- Bytes: `2,844,329`
- SHA-256:
  `65C64C244701A304266EBEE8B81CFDA3E12D51FC86FE1DF36FF09C7AE6A4BF49`

## Live-log issue disposition

### Install and gamedata

The archive contains:

```text
addons/xai-system/data/gamedata/common.games.txt
addons/xai-system/data/gamedata/common.games/master.games.txt
addons/xai-system/data/gamedata/common.games/functions.engine.txt
```

The Core parser path, disconnect-forward status, and cvar-hook status are
reported by `xai-system gamedata`. The verifier confirmed all files and the
required signatures are present. A live engine must still report whether each
signature/hook is available for its exact build.

<!-- XAI-INSTALL-CLEANUP-BEGIN -->
Cleanup result: `addons/xai/` is not read, written, created, packaged, or
probed. An existing copy is ignored. The sole allowed reference is the marked
manual cleanup note in `INSTALLATION.md`; no automatic deletion occurs.
<!-- XAI-INSTALL-CLEANUP-END -->

### Commands and configuration

The bot runtime is the sole public `xai` owner. Core is the sole `xai-system`
owner. Ten plugins no longer register the root command, so unknown commands
produce one response and config reload does not fall through into plugins.

The command matrix has 85 unique rows, one owner per command, and a passing
handler contract for each documented command.

The shipped bot configuration parses with unique keys. Native fixtures prove:

- valid config reload/save round-trip: PASS;
- malformed line rejection with line and reason: PASS;
- duplicate key rejection with line and key: PASS;
- previous active settings retained after rejection: PASS.

The live `xai config reload` response remains part of the required smoke test;
offline tests do not claim a live server reload occurred.

### Bots and waypoints

Bot add now validates lifecycle, map, engine, config, manual-control cvar,
reserved slots, profile/model, fake-client API, game-DLL connect, and internal
capacity. Fake-client flags and local address are set before the game-DLL
connect call. A failed add reports the recorded reason instead of only zero.

No live fake client was created in the offline gate environment. Therefore the
bot-add release result is: implementation and diagnostics PASS; live creation
PENDING. `xai selftest bots` and `xai bot add 1` are the acceptance checks.

All 25 packaged waypoint files pass gzip, `xaibot` magic, version 5, node-count,
and payload-length validation. Crossfire is an official validated file;
map-object generation is reported only as `fallback-mapobject`.

### Menu, teamplay, Battleground, and movement

- Menu: one raw GoldSrc owner, per-player state, nine main entries, five items
  per page, bounded key handling, next/previous/back/close callbacks, and
  guest Admin hiding pass offline contracts. Live number-key delivery is
  PENDING.
- Teamplay: worldspawn detection, one-second `mp_teamplay` polling, and manual
  refresh are implemented. Raw/effective/source diagnostics are present.
  Live cvar transitions are PENDING.
- Battleground: authorized start/stop, virtual-team assignment, scoring, HUD,
  rewards, debug output, and virtual-team targeting authority are implemented.
  Same-team friendship/different-team hostility pass the native contract. Live
  multi-client behavior is PENDING.
- Bunny/bhop: player and bot gates are separate and persistent. Disabled,
  ladder, water, elevator, and use states clear movement latches. Player
  autojump and bot grounded re-jump runtime tests pass. Live map-transition
  behavior is PENDING.

### Assistant, shop, HUD, and accounts

- Assistant: disabled by default, asynchronous transport, anchored
  direct-address triggers, per-player/global cooldowns, full-nick response
  prefix, and secret-safe status are implemented and tested. Real HTTP is
  disabled until explicitly configured; network behavior is PENDING.
- Shop: supported health, armor, shield, glow, and movement effects use guarded
  transactions. Unsupported or unavailable effects reject before debit;
  plugin refund/no-debit and catalog path/schema contracts pass.
- Extra shop: validated bounded JSON, supported/disabled item reporting, and
  admin reload are implemented. Attachment-only examples stay disabled.
- HUD/account/auth: runtime ownership is enabled, plugin HUD ownership is
  disabled, human and bot authority are separated, and human-admin checks
  exclude fake clients.

## Remaining engine limitations

- Real loader order and signature resolution require the target GoldSrc build.
- Fake-client creation, scoreboard appearance, spawn, and team assignment
  require a live map and game DLL.
- `ShowMenu` rendering and physical number-key delivery require a human client.
- Map entities, damage hooks, and multi-client BG behavior require live play.
- Assistant HTTP requires an operator key, explicit enablement, and network
  access.
- Native tests emit non-fatal constness warnings from vendored SDK headers.

These are live-verification limits, not offline PASS claims.

## Exact install and live test

1. Extract the ZIP to the mod root.
2. Ensure Metamod is installed.
3. Append exactly the two lines from
   `addons/xai-system/configs/metamod-loader.ini` to
   `addons/metamod/plugins.ini`, preserving order.
4. Start the game/server and run:

```text
meta list
xai-system version
xai-system modules
xai-system plugins
xai-system gamedata
xai diagnostics full
xai selftest install
xai selftest commands
xai selftest config
xai selftest gamedata
xai selftest bots
xai selftest menu
xai selftest team
xai selftest bg
xai selftest bunny
xai bot status
xai bot add 1
xai bot add 5
xai bot list
xai menu
xai shop
xai bg status
xai team status
xai config reload
```

Full expected results and player-side checks are in `LIVE_SMOKE_TEST.md`.
