# XAI-System command matrix

`PASS (handler)` means the command is present in the central policy/dispatch
contract and covered by the offline command-matrix gate. Live behavior still
uses the checklist in `LIVE_SMOKE_TEST.md`.

| Command | Owner | Permission | Expected output | Test status |
|---|---|---|---|---|
| `xai-system version` | XAI-System Core | server console | Product and release version | PASS (handler) |
| `xai-system modules` | XAI-System Core | server console | Loaded module inventory | PASS (handler) |
| `xai-system plugins` | XAI-System Core | server console | Loaded plugin inventory | PASS (handler) |
| `xai-system gamedata` | XAI-System Core | server console | Paths, parse, forwards, hooks | PASS (handler) |
| `xai-system diagnostics` | XAI-System Core | server console | Core runtime counts and hook state | PASS (handler) |
| `xai help` | XAI Bot Engine router | public | Visible command families and permissions | PASS (handler) |
| `xai status` | XAI Bot Engine router | public | Lifecycle and feature summary | PASS (handler) |
| `xai features` | XAI Bot Engine router | public | Enabled, loaded, configured feature inventory | PASS (handler) |
| `xai modules` | XAI Bot Engine router | public | Runtime module file inventory | PASS (handler) |
| `xai plugins` | XAI Bot Engine router | public | Runtime plugin file inventory | PASS (handler) |
| `xai gamedata` | XAI Bot Engine router | public | Gamedata parse and hook state | PASS (handler) |
| `xai diagnostics` | XAI Bot Engine router | public | Concise runtime diagnostics | PASS (handler) |
| `xai diagnostics full` | XAI Bot Engine router | public | Full runtime diagnostics | PASS (handler) |
| `xai selftest` | XAI Bot Engine router | public | All safe self-tests with reasons | PASS (handler) |
| `xai selftest install` | XAI Bot Engine router | public | Runtime tree and gamedata test | PASS (handler) |
| `xai selftest commands` | XAI Bot Engine router | public | Public command registry test | PASS (handler) |
| `xai selftest config` | XAI Bot Engine router | public | Transactional config parse test | PASS (handler) |
| `xai selftest gamedata` | XAI Bot Engine router | public | Required gamedata file test | PASS (handler) |
| `xai selftest bots` | XAI Bot Engine router | human admin | Fake-client add attempt or exact reason | PASS (handler) |
| `xai selftest menu` | XAI Bot Engine router | public player | Main-menu open or player-required SKIP | PASS (handler) |
| `xai selftest team` | XAI Bot Engine router | public | Raw/effective teamplay comparison | PASS (handler) |
| `xai selftest bg` | XAI Bot Engine router | public | BG authority test or inactive SKIP | PASS (handler) |
| `xai selftest bunny` | XAI Bot Engine router | public | Separate player/bot gate test | PASS (handler) |
| `xai selftest shop` | XAI Bot Engine router | public | Shop enabled/no-debit guard test | PASS (handler) |
| `xai selftest assistant` | XAI Bot Engine router | public | Assistant trigger/disabled state test | PASS (handler) |
| `xai menu` | XAI Bot Engine menu | public player | Main GoldSrc menu | PASS (handler) |
| `xai menu debug` | XAI Bot Engine menu | public player | Player menu page/key/callback state | PASS (handler) |
| `xai shop` | XAI Bot Engine menu | public player | Shop menu | PASS (handler) |
| `xai shop status` | XAI Bot Engine runtime | public | Shop availability or login requirement | PASS (handler) |
| `xai shop list` | XAI Bot Engine runtime | registered | Supported and disabled catalog items | PASS (handler) |
| `xai shop buy <item>` | XAI Bot Engine runtime | registered | Applied purchase or no-debit rejection | PASS (handler) |
| `xai extra-shop status` | XAI Bot Engine runtime | registered | Catalog load/schema state | PASS (handler) |
| `xai extra-shop list` | XAI Bot Engine runtime | registered | Validated extra catalog entries | PASS (handler) |
| `xai extra-shop reload` | XAI Bot Engine runtime | human admin | Reloaded catalog validation result | PASS (handler) |
| `xai account` | XAI Bot Engine runtime | public | Current account or guest state | PASS (handler) |
| `xai account status` | XAI Bot Engine runtime | public | Current account or guest state | PASS (handler) |
| `xai auth` | XAI Bot Engine router alias | public | Current account or guest state | PASS (handler) |
| `xai admin` | XAI Bot Engine runtime | public | Visible role/admin state | PASS (handler) |
| `xai hud status` | XAI Bot Engine runtime | public player | HUD state and interval | PASS (handler) |
| `xai hud on` | XAI Bot Engine runtime | public player | HUD enabled for caller | PASS (handler) |
| `xai hud off` | XAI Bot Engine runtime | public player | HUD disabled for caller | PASS (handler) |
| `xai bg status` | XAI Bot Engine runtime | public | Enabled/active/team-size state | PASS (handler) |
| `xai bg start` | XAI Bot Engine runtime | human admin | BG start and virtual-team assignment | PASS (handler) |
| `xai bg stop` | XAI Bot Engine runtime | human admin | BG stop and state cleanup | PASS (handler) |
| `xai bg teams` | XAI Bot Engine runtime | public | Virtual team members and scores | PASS (handler) |
| `xai bg score` | XAI Bot Engine runtime | public | Virtual team scores | PASS (handler) |
| `xai bg hud on` | XAI Bot Engine runtime | public player | BG HUD enabled for caller | PASS (handler) |
| `xai bg hud off` | XAI Bot Engine runtime | public player | BG HUD disabled for caller | PASS (handler) |
| `xai bg debug` | XAI Bot Engine runtime | public | Teams, members, scores, target authority | PASS (handler) |
| `xai bot status` | XAI Bot Engine bot control | public | Count, slots, profiles, waypoint state | PASS (handler) |
| `xai bot list` | XAI Bot Engine bot control | public | Per-bot identity/alive/team/goal state | PASS (handler) |
| `xai bot add <count>` | XAI Bot Engine bot control | human admin | Added count or exact failure reason | PASS (handler) |
| `xai bot add 1` | XAI Bot Engine bot control | human admin | One bot or exact failure reason | PASS (handler) |
| `xai bot add 5` | XAI Bot Engine bot control | human admin | Up to five bots or exact failure reason | PASS (handler) |
| `xai bot remove <id\|all>` | XAI Bot Engine bot control | human admin | Selected fake client removal | PASS (handler) |
| `xai bot kick <id\|all>` | XAI Bot Engine bot control | human admin | Selected fake client removal | PASS (handler) |
| `xai bot debug` | XAI Bot Engine bot control | public | Lifecycle, fake-client API, last error | PASS (handler) |
| `xai bot slots` | XAI Bot Engine bot control | public | Clients, bots, reserve, capacity | PASS (handler) |
| `xai bot profiles` | XAI Bot Engine bot control | public | Name/profile source and count | PASS (handler) |
| `xai bot waypoint` | XAI Bot Engine bot control | public | Map, format, nodes, matrix, fallback, error | PASS (handler) |
| `xai bunny status` | XAI Bot Engine movement | public | Player/bot bunny configuration | PASS (handler) |
| `xai bunny on` | XAI Bot Engine movement | human admin | Persistent bunny enable | PASS (handler) |
| `xai bunny off` | XAI Bot Engine movement | human admin | Persistent bunny disable | PASS (handler) |
| `xai bunny debug` | XAI Bot Engine movement | human admin | Per-bot movement gate and skip reason | PASS (handler) |
| `xai bhop status` | XAI Bot Engine movement | public | Player/bot bhop configuration | PASS (handler) |
| `xai bhop on` | XAI Bot Engine movement | human admin | Persistent bhop enable | PASS (handler) |
| `xai bhop off` | XAI Bot Engine movement | human admin | Persistent bhop disable | PASS (handler) |
| `xai team status` | XAI Bot Engine team control | public | Raw and effective teamplay state | PASS (handler) |
| `xai team debug` | XAI Bot Engine team control | public | Detection source and target guards | PASS (handler) |
| `xai team refresh` | XAI Bot Engine team control | public | Immediate cvar/world-state refresh | PASS (handler) |
| `xai config status` | XAI Bot Engine config | public | Active config path and last parse state | PASS (handler) |
| `xai config reload` | XAI Bot Engine config | human admin | One transactional reload result | PASS (handler) |
| `xai config validate` | XAI Bot Engine config | human admin | Parse result with file/line/key | PASS (handler) |
| `xai config paths` | XAI Bot Engine config | public | Canonical runtime paths | PASS (handler) |
| `xai assistant status` | XAI Bot Engine assistant | public | Enabled/key/transport state without secret | PASS (handler) |
| `xai assistant on` | XAI Bot Engine assistant | human admin | Assistant enabled | PASS (handler) |
| `xai assistant off` | XAI Bot Engine assistant | human admin | Assistant disabled | PASS (handler) |
| `xai assistant triggers` | XAI Bot Engine assistant | human admin | Direct-address trigger list | PASS (handler) |
| `xai assistant debug` | XAI Bot Engine assistant | public | Safe assistant status | PASS (handler) |
| `xai groq status` | XAI Bot Engine assistant | public | Key format and async transport state | PASS (handler) |
| `xai groq last` | XAI Bot Engine assistant | public | Last request result without secret | PASS (handler) |
| `xai yardim` | XAI Bot Engine router alias | public | Same owner as `xai help` | PASS (handler) |
| `xai durum` | XAI Bot Engine router alias | public | Same owner as `xai status` | PASS (handler) |
| `xai hesap` | XAI Bot Engine router alias | public | Same owner as `xai account` | PASS (handler) |
| `xai magaza` | XAI Bot Engine router alias | public player | Same owner as `xai shop` | PASS (handler) |
