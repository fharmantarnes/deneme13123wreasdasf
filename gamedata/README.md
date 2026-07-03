# XAI-System gamedata

`common.games.txt` is the required flat-file fallback. Core normally loads
`common.games/master.games.txt`, which selects the engine signatures used for
disconnect forwards and cvar hooks on dedicated and listen servers.

The package verifier treats all three files as runtime-critical.
