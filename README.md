# XAI-System

XAI-System is an integrated GoldSrc server platform with one runtime, one
configuration tree, and one module/plugin ecosystem.

The release installs entirely below:

```text
addons/xai-system/
```

Its core provides plugin and module loading, commands, roles, configuration,
menus, HUD primitives, logging, tasks, storage, and lifecycle services. The
bot engine, hazard detection, shields, glow, and asynchronous assistant bridge
are isolated modules. Human-facing policy stays in the ten XAI plugins.

## Build and release

Run these commands from the workspace root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\package-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\audit-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\test-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\verify-runtime-package.ps1
```

The single install archive is:

```text
package/XAI-System-1.1.0-win32-sse3.zip
```

See `docs/ARCHITECTURE.md`, `docs/INSTALLATION.md`,
`docs/XAI_COMMAND_MATRIX.md`, and `docs/LIVE_SMOKE_TEST.md`.
