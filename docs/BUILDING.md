# Building XAI-System

## Windows prerequisites

- Visual Studio 2022 x86 C++ toolchain
- Python 3
- MSYS2 MinGW32 at `C:\msys64`
- NASM 2.16.03

Required build inputs are under `tools/dependencies/`.

## Release gates

Run from the repository root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\package-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\audit-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\test-xai-system.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\verify-runtime-package.ps1
```

The build produces Win32 SSE3 bot runtime and x86 Core artifacts, eight
modules, and ten plugins. Packaging creates:

```text
package/XAI-System-1.1.0-win32-sse3.zip
```

The package script is deterministic and removes its staging directory and
compiled build cache after the ZIP is created. The runtime verifier opens and
extracts the ZIP into a temporary workspace directory, validates its exact
root, required gamedata/config/module/plugin files, bot config keys, waypoint
headers, documentation command coverage, and single-owner command matrix, then
removes the extraction directory.

The focused test gate runs PowerShell policy/contracts and native C++ tests,
including malformed and duplicate bot configuration fixtures. A successful
offline gate does not replace the live GoldSrc checklist in
`docs/LIVE_SMOKE_TEST.md`.
