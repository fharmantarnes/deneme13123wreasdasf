# XAI-System modules

`xai_bot_engine/` contains the bot runtime and its versioned bridge contract.
`xai_groq_bridge/` contains the asynchronous assistant bridge contract.

Native adapters compile inside `core/modules/xai_*` so they can use the Core
module SDK without duplicating it. Their public artifacts are:

- `xai_bot_engine.dll`
- `xai_hazard_engine.dll`
- `xai_shield_engine.dll`
- `xai_glow_engine.dll`
- `xai_groq_bridge.dll`
