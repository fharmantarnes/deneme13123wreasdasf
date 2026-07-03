#include <xai_system>

#pragma reqlib xai_auth
#pragma reqlib xai_bot_engine
#pragma reqlib xai_hazard_engine
#pragma reqlib xai_shield_engine

new g_enabled[MAX_PLAYERS + 1];
new g_next_update[MAX_PLAYERS + 1];
new g_hud_enabled;
new g_hud_interval;

public plugin_init()
{
  register_plugin("XAI HUD", XAI_SYSTEM_VERSION, "XAI-System Team");
  g_hud_enabled = register_cvar("xai_hud_enabled", "1", FCVAR_PROTECTED);
  g_hud_interval = register_cvar(
    "xai_hud_update_seconds", "1", FCVAR_PROTECTED);
  set_task(0.5, "hud_tick", 9101, "", 0, "b");
}

public client_putinserver(id)
{
  g_enabled[id] = 1;
  g_next_update[id] = 0;
}

public command_xai(id)
{
  new section[24], action[16];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "hud"))
    return PLUGIN_CONTINUE;
  read_argv(2, action, charsmax(action));
  if (equali(action, "off") || equali(action, "kapat"))
    g_enabled[id] = 0;
  else if (equali(action, "on") || equali(action, "ac"))
    g_enabled[id] = 1;
  client_print(id, print_chat, "[XAI] HUD: %s", g_enabled[id] ? "on" : "off");
  return PLUGIN_HANDLED;
}

public hud_tick()
{
  if (!get_pcvar_num(g_hud_enabled))
    return;
  new now = get_systime();
  new interval = get_pcvar_num(g_hud_interval);
  if (interval < 1) interval = 1;
  if (interval > 5) interval = 5;
  new players[MAX_PLAYERS], count;
  get_players(players, count, "ch");
  for (new index = 0; index < count; index++)
  {
    new id = players[index], menu, keys;
    if (!g_enabled[id] || !is_user_connected(id)
        || now < g_next_update[id])
      continue;
    get_user_menu(id, menu, keys);
    if (menu)
      continue;
    g_next_update[id] = now + interval;
    set_hudmessage(40, 190, 255, 0.02, 0.18, 0, 0.0, 1.05, 0.0, 0.1, 4);
    show_hudmessage(id,
      "XAI-System^nAccount: %d | Role: %d | Coin: %d^nBG: %s T%d %d:%d | Shield: %s | Hazard: %s (%d safe)^nEvent: %s | Bots: %d",
      xai_account_id(id), xai_role_level(id), xai_coin_get(id),
      xai_bg_active() ? "ON" : "OFF", xai_bg_team(id),
      xai_bg_score(1), xai_bg_score(2),
      xai_shield_active(id) ? "ON" : "OFF",
      xai_hazard_active() ? "ON" : "OFF",
      xai_hazard_safezone_count(),
      xai_event_active() ? "ON" : "OFF", xai_bot_count());
  }
}
