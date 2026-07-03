# XAI-System change inventory

This inventory describes the consolidated standalone tree.

## Final root layout

- `core/`: 416 files
- `modules/`: 242 files
- `plugins/`: 11 files
- `configs/`: 17 files
- `assets/`: 34 files
- `docs/`: 7 files
- `tools/`: 1681 files
- `tests/`: 2 files
- `package/`: 1 file
- `README.md`
- `XAI-System.version`

## Consolidation

- Bot runtime source is owned by `modules/xai_bot_engine/`.
- Assistant bridge contracts are owned by `modules/xai_groq_bridge/`.
- Build-only SDKs and toolchain inputs are owned by `tools/dependencies/`.
- Canonical runtime configuration is owned directly by `configs/`.
- Bot navigation assets are owned by `assets/bots/waypoints/`.
- Generated builds and release staging are excluded from the final tree.

## XAI modules

- `xai_bot_engine`
- `xai_glow_engine`
- `xai_groq_bridge`
- `xai_hazard_engine`
- `xai_shield_engine`

## XAI plugins

- `xai_admin`
- `xai_auth`
- `xai_battleground`
- `xai_events`
- `xai_extra_shop`
- `xai_friends`
- `xai_groq`
- `xai_hud`
- `xai_menu`
- `xai_shop`

## Product integration files

- `assets/bots/waypoints/boot_camp.wpt`
- `assets/bots/waypoints/bounce.wpt`
- `assets/bots/waypoints/crossfire.wpt`
- `assets/bots/waypoints/datacore.wpt`
- `assets/bots/waypoints/frenzy.wpt`
- `assets/bots/waypoints/gasworks.wpt`
- `assets/bots/waypoints/lambda_bunker.wpt`
- `assets/bots/waypoints/op4_bootcamp.wpt`
- `assets/bots/waypoints/op4_datacore.wpt`
- `assets/bots/waypoints/op4_demise.wpt`
- `assets/bots/waypoints/op4_disposal.wpt`
- `assets/bots/waypoints/op4_gasworks.wpt`
- `assets/bots/waypoints/op4_kbase.wpt`
- `assets/bots/waypoints/op4_kndyone.wpt`
- `assets/bots/waypoints/op4_meanie.wpt`
- `assets/bots/waypoints/op4_outpost.wpt`
- `assets/bots/waypoints/op4_park.wpt`
- `assets/bots/waypoints/op4_repent.wpt`
- `assets/bots/waypoints/op4_rubble.wpt`
- `assets/bots/waypoints/op4_xendance.wpt`
- `assets/bots/waypoints/rapidcore.wpt`
- `assets/bots/waypoints/snark_pit.wpt`
- `assets/bots/waypoints/stalkyard.wpt`
- `assets/bots/waypoints/subtransit.wpt`
- `assets/bots/waypoints/undertow.wpt`
- `assets/extra-shop/models/capes/.keep`
- `assets/extra-shop/models/hats/.keep`
- `assets/extra-shop/models/items/.keep`
- `assets/extra-shop/models/skins/.keep`
- `assets/extra-shop/sounds/.keep`
- `assets/extra-shop/sprites/glow/.keep`
- `assets/extra-shop/sprites/tails/.keep`
- `assets/extra-shop/textures/.keep`
- `assets/README.txt`
- `configs/bot-engine.cfg`
- `configs/bot-engine/chat.txt`
- `configs/bot-engine/logo.cfg`
- `configs/bot-engine/names.txt`
- `configs/core.ini`
- `configs/extra-shop/ek-itemler.json`
- `configs/extra-shop/ek-pelerin.json`
- `configs/extra-shop/ek-sapka.json`
- `configs/extra-shop/ek-skin.json`
- `configs/extra-shop/ek-tail.json`
- `configs/groq-api-key.json.example`
- `configs/maps/crossfire.cfg`
- `configs/maps/README.txt`
- `configs/metamod-loader.ini`
- `configs/modules.ini`
- `configs/plugins.ini`
- `configs/xai-system.cfg`
- `docs/ARCHITECTURE.md`
- `docs/BUILDING.md`
- `docs/FINAL_REPORT.md`
- `docs/INSTALLATION.md`
- `docs/XAI_SYSTEM_MIGRATION_AUDIT.md`
- `docs/XAI_SYSTEM_REBRAND_AUDIT.md`
- `modules/xai_groq_bridge/xai_groq_bridge.h`
- `plugins/include/xai_system.inc`
- `plugins/xai_admin.sma`
- `plugins/xai_auth.sma`
- `plugins/xai_battleground.sma`
- `plugins/xai_events.sma`
- `plugins/xai_extra_shop.sma`
- `plugins/xai_friends.sma`
- `plugins/xai_groq.sma`
- `plugins/xai_hud.sma`
- `plugins/xai_menu.sma`
- `plugins/xai_shop.sma`
- `tests/xai-policy-regression-tests.ps1`
- `tests/xai-system-contract-tests.ps1`
- `tools/audit-xai-system.ps1`
- `tools/build-xai-system.ps1`
- `tools/package-xai-system.ps1`
- `tools/test-xai-system.ps1`
- `tools/write-change-inventory.ps1`
