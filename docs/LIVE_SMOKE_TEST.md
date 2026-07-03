# XAI-System live smoke test

Run this checklist on a real Half-Life/GoldSrc server after installing the
release ZIP. Offline gates cannot prove engine loader order, fake-client
acceptance, menu key delivery, live map entities, or network reachability.

## Server console

Run in order:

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
xai bg status
xai team status
xai config reload
```

Expected server results:

- Both XAI-System loader entries are running in the configured order.
- Eight modules and ten plugins are present.
- Gamedata files are present and parsed. Forward and hook fields report their
  actual engine state.
- Every self-test prints `PASS`, `FAIL`, or `SKIP` with a reason.
- Bot add succeeds when the engine accepts fake clients; otherwise it prints a
  specific lifecycle, slot, profile, API, or engine rejection reason.
- The config reload prints one success response on an untouched package.
- No documented command prints the unknown response or unrelated plugin text.

## Player console

Join as a real human client, then run:

```text
xai selftest menu
xai menu
xai menu debug
xai shop
xai hud status
xai bg teams
xai team debug
xai bunny debug
xai assistant status
```

For `xai menu`, verify number keys, next, previous, back, nested pages, and
close. Confirm that an unprivileged guest does not see Admin and that menu
state does not transfer between two connected players.

## Teamplay and Battleground

With BG stopped, change `mp_teamplay` between `0` and `1`, wait at most one
second, and run `xai team status` after each change. Effective state must
follow the cvar. Then, as a real human admin:

```text
xai bg start
xai bg debug
xai bg score
xai bg hud on
xai bg stop
```

While BG is active, same virtual-team members must be friendly and different
virtual-team members must be enemies even when native teamplay is enabled.

## Acceptance record

Record the map, engine build, Metamod version, every FAIL/SKIP reason, and the
complete bot-add result. Do not convert an engine-dependent SKIP into PASS
without repeating the test in the required live state.
