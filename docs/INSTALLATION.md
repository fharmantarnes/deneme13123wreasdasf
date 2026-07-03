# Installing XAI-System

1. Extract the ZIP to the game/mod root containing `addons`, not into the
   `addons` directory itself.

   ```powershell
   Expand-Archive `
     -LiteralPath .\XAI-System-1.1.0-win32-sse3.zip `
     -DestinationPath <server-mod-root> `
     -Force
   ```

2. Ensure Metamod is installed and active.
3. Append exactly the two loader lines from
   `addons/xai-system/configs/metamod-loader.ini` to
   `addons/metamod/plugins.ini`. Keep their order: bot runtime first, Core
   second.
4. Start the game or server.
5. Run `meta list`.
6. Run `xai-system version`.
7. Run `xai diagnostics`.
8. Run `xai selftest`.

The assistant and Battleground auto-start are disabled by default. To enable
the assistant, create the local key file from the provided example and enable
it in `addons/xai-system/configs/bot-engine.cfg`. Never put the key in a
command line or log.

Optional client binds:

```text
bind p "xai menu"
bind m "xai shop"
```

XAI-System never changes client binds automatically.

## Existing-install cleanup note

<!-- XAI-INSTALL-CLEANUP-BEGIN -->
This section is a manual operator cleanup instruction, not a runtime
dependency. If an existing installation contains `addons/xai/`, stop the
server, back up that directory, and remove it manually after confirming the
backup. XAI-System ignores it and never reads, writes, creates, or deletes it.
<!-- XAI-INSTALL-CLEANUP-END -->

## Verification

Run the complete sequence in [LIVE_SMOKE_TEST.md](LIVE_SMOKE_TEST.md). A valid
installation reports both loader entries, present and parsed gamedata, one
response per documented command, and an exact reason for any runtime-dependent
SKIP or failure.
