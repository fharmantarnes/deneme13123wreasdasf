# XAI-System Core source

This is the internal source tree for XAI-System Core, the GoldSrc
plugin/module runtime.

Public runtime identity:

```text
XAI-System
addons/xai-system/
xai_system_mm.dll
```

The tree supplies plugin loading, module loading, native and forward
registration, commands, admin flags, cvars/configuration, menus, HUD/messages,
language dictionaries, logging, tasks, storage, and GoldSrc lifecycle hooks.

Build-only identifiers retained for compiler/module ABI compatibility stay
inside this directory and are excluded from public paths and release identity.

## Build

XAI-System Core uses AMBuild2 and requires 32-bit Metamod HL1, HLSDK, NASM, and
AMTL dependencies. See the workspace-level `docs/BUILDING.md`.
