#if defined _xai_system_included
  #endinput
#endif
#define _xai_system_included

#pragma rational Float

#define XAI_SYSTEM_VERSION "1.1.0"
#define MAX_PLAYERS 32
#define charsmax(%1) (sizeof(%1) - 1)

#define PLUGIN_CONTINUE 0
#define PLUGIN_HANDLED 1
#define MENU_EXIT -3
#define MPROP_PERPAGE 1
#define MPROP_EXITNAME 4
#define FCVAR_NONE 0
#define FCVAR_SERVER 4
#define FCVAR_PROTECTED 32

#define ADMIN_KICK (1<<2)
#define ADMIN_BAN (1<<3)
#define ADMIN_SLAY (1<<4)
#define ADMIN_MAP (1<<5)
#define ADMIN_CVAR (1<<6)
#define ADMIN_CFG (1<<7)
#define ADMIN_CHAT (1<<8)
#define ADMIN_VOTE (1<<9)
#define ADMIN_PASSWORD (1<<10)
#define ADMIN_RCON (1<<11)
#define ADMIN_LEVEL_A (1<<12)
#define ADMIN_ADMIN (1<<24)

enum XAIRole
{
  XAI_ROLE_GUEST = 0,
  XAI_ROLE_REGISTERED,
  XAI_ROLE_MODERATOR,
  XAI_ROLE_ADMIN,
  XAI_ROLE_OWNER,
  XAI_ROLE_SERVER_CONSOLE,
  XAI_ROLE_BOT,
  XAI_ROLE_BOT_ADMIN,
  XAI_ROLE_DEVELOPER_DEBUG
};

enum
{
  print_notify = 1,
  print_console,
  print_chat,
  print_center
};

enum JSONType
{
  JSONError = -1,
  JSONNull = 1,
  JSONString,
  JSONNumber,
  JSONObject,
  JSONArray,
  JSONBoolean
};

enum JSON
{
  Invalid_JSON = -1
};

native register_plugin(const name[], const version[], const author[], const url[] = "", const description[] = "");
native register_library(const library[]);
native register_native(const name[], const handler[], style = 0);
native register_clcmd(const command[], const handler[], flags = -1, const info[] = "", manager = -1, bool:info_ml = false);
native register_concmd(const command[], const handler[], flags = -1, const info[] = "", manager = -1, bool:info_ml = false);
native register_event(const event[], const handler[], const flags[], const condition[] = "", ...);
native register_cvar(const name[], const value[], flags = FCVAR_NONE, Float:unused = 0.0);
native get_pcvar_num(cvar);
native Float:get_pcvar_float(cvar);
native get_pcvar_string(cvar, output[], len);
native set_pcvar_num(cvar, value);
native get_localinfo(const name[], output[], len);
native client_print(id, destination, const message[], any:...);
native console_print(id, const message[], any:...);
native client_cmd(id, const command[], any:...);
native server_cmd(const command[], any:...);
native log_amx(const message[], any:...);
native set_task(Float:delay, const handler[], id = 0, const any:data[] = "", len = 0, const flags[] = "", repeat = 0);
native remove_task(id = 0, outside = 0);
native get_maxplayers();
native get_players(players[MAX_PLAYERS], &count, const flags[] = "", const team[] = "");
native get_playersnum(flag = 0);
native is_user_connected(id);
native is_user_authorized(id);
native is_user_alive(id);
native is_user_bot(id);
native get_user_flags(id, set = 0);
native get_user_authid(id, output[], len);
native get_user_name(id, output[], len);
native get_user_health(id);
native get_user_armor(id);
native get_user_menu(id, &menu, &keys);
native get_systime(offset = 0);
native read_argc();
native read_argv(position, output[], len);
native read_args(output[], len);
native read_data(position, any:...);
native strlen(const value[]);
native strtolower(value[]);
native trim(value[]);
native remove_quotes(value[]);
native contain(const source[], const search[]);
native containi(const source[], const search[]);
native equali(const left[], const right[], count = 0);
native copy(output[], len, const input[]);
native formatex(output[], len, const format[], any:...);
native format(output[], len, const format[], any:...);
native num_to_str(value, output[], len);
native str_to_num(const value[]);
native menu_create(const title[], const handler[], bool:multilingual = false);
native menu_additem(menu, const title[], const info[] = "", access = 0, callback = -1);
native menu_display(id, menu, page = 0, time = -1);
native menu_item_getinfo(menu, item, &access = 0, info[] = "", info_len = 0, name[] = "", name_len = 0, &callback = 0);
native menu_destroy(menu);
native menu_setprop(menu, property, any:...);
native set_hudmessage(red = 200, green = 100, blue = 0, Float:x = -1.0, Float:y = 0.35, effects = 0, Float:fx = 6.0, Float:hold = 12.0, Float:fade_in = 0.1, Float:fade_out = 0.2, channel = -1);
native show_hudmessage(id, const message[], any:...);
native file_exists(const path[], bool:use_game_fs = false);
native file_size(const path[], option = 0, bool:use_game_fs = false, const game_path[] = "GAME");
native set_user_health(id, health);
native set_user_armor(id, armor);
native give_item(id, const classname[]);

native nvault_open(const name[]);
native nvault_get(vault, const key[], any:...);
native nvault_lookup(vault, const key[], value[], len, &timestamp);
native nvault_set(vault, const key[], const value[]);
native nvault_close(vault);

native JSON:json_parse(const source[], bool:is_file = false, bool:with_comments = false);
native JSONType:json_get_type(const JSON:value);
native bool:json_free(&JSON:value);
native JSON:json_object_get_value(const JSON:object, const name[], bool:dot_not = false);
native json_object_get_string(const JSON:object, const name[], output[], len, bool:dot_not = false);
native json_object_get_number(const JSON:object, const name[], bool:dot_not = false);
native bool:json_object_get_bool(const JSON:object, const name[], bool:dot_not = false);
native bool:json_object_has_value(const JSON:object, const name[], JSONType:type = JSONError, bool:dot_not = false);
native JSON:json_array_get_value(const JSON:array, index);
native json_array_get_count(const JSON:array);

native xai_account_id(id);
native xai_role_level(id);
native xai_role_allows(id, XAIRole:required_role);
native xai_coin_get(id);
native xai_coin_credit(id, amount);
native xai_coin_spend(id, amount);
native xai_bg_active();
native xai_bg_team(id);
native xai_bg_score(team);
native xai_event_active();
native xai_event_ticket(id);

native xai_bot_add(count);
native xai_bot_remove(id);
native xai_bot_count();
native xai_bot_get_account(id);
native xai_bot_set_goal(id, goal);
native xai_bot_set_bg_team(id, team);
native xai_bot_get_stats(id, buffer[], len);
native xai_bot_force_login(id);
native xai_bot_shop_tick(id);
native xai_bot_coin_get(id);
native xai_bot_coin_credit(id, amount);
native xai_bot_coin_spend(id, amount);
native xai_bot_config_reload();
native xai_bot_bridge_ready();

native xai_shield_apply(player, Float:seconds, flags = 0);
native xai_shield_remove(player);
native xai_shield_active(player);
native xai_hazard_active();
native xai_hazard_count();
native xai_hazard_safezone_count();
native xai_hazard_safezone_get(index, Float:origin[3]);
native xai_glow_apply(player, red, green, blue, Float:duration);
native xai_glow_clear(player);
native xai_groq_submit(player, const prompt[]);
native xai_groq_poll(buffer[], len, &player);
native xai_groq_busy();
