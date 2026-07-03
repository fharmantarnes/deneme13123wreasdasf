#include <xai_system>

#pragma reqlib xai_auth
#pragma reqlib xai_bot_engine

new g_active;
new g_team[MAX_PLAYERS + 1];
new g_score[3];
new g_auto_start;

public plugin_natives()
{
  register_library("xai_battleground");
  register_native("xai_bg_active", "native_bg_active", 1);
  register_native("xai_bg_team", "native_bg_team", 1);
  register_native("xai_bg_score", "native_bg_score", 1);
}

public plugin_init()
{
  register_plugin("XAI Battleground", XAI_SYSTEM_VERSION, "XAI-System Team");
  register_event("DeathMsg", "event_death", "a");
  g_auto_start = register_cvar("xai_battleground_auto_start", "0", FCVAR_PROTECTED);
  set_task(10.0, "auto_start_tick", 9201, "", 0, "b");
}

public client_disconnected(id)
{
  remove_task(9300 + id);
  g_team[id] = 0;
}

public client_putinserver(id)
{
  if (g_active)
    set_task(1.0, "assign_joiner", 9300 + id);
}

public assign_joiner(task_id)
{
  new id = task_id - 9300;
  if (!g_active || id < 1 || id > MAX_PLAYERS || !is_user_connected(id))
    return;
  g_team[id] = g_score[1] <= g_score[2] ? 1 : 2;
  if (is_user_bot(id))
    xai_bot_set_bg_team(id, g_team[id] - 1);
}

public native_bg_active()
{
  return g_active;
}

public native_bg_team(id)
{
  if (id < 1 || id > MAX_PLAYERS)
    return 0;
  return g_team[id];
}

public native_bg_score(team)
{
  return team >= 1 && team <= 2 ? g_score[team] : 0;
}

public command_xai(id)
{
  new section[24], action[16];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "bg") && !equali(section, "battleground"))
    return PLUGIN_CONTINUE;
  read_argv(2, action, charsmax(action));
  if (!action[0] || equali(action, "status"))
  {
    client_print(id, print_chat,
      "[XAI] Battleground=%s team=%d score=%d:%d",
      g_active ? "on" : "off", g_team[id], g_score[1], g_score[2]);
    return PLUGIN_HANDLED;
  }
  if (!xai_role_allows(id, XAI_ROLE_ADMIN))
  {
    client_print(id, print_chat, "[XAI] Human admin permission required.");
    return PLUGIN_HANDLED;
  }
  if (equali(action, "start") || equali(action, "baslat"))
    start_battleground();
  else if (equali(action, "stop") || equali(action, "durdur"))
    stop_battleground();
  return PLUGIN_HANDLED;
}

stock start_battleground()
{
  g_active = 1;
  g_score[1] = g_score[2] = 0;
  new players[MAX_PLAYERS], count;
  get_players(players, count, "h");
  for (new index = 0; index < count; index++)
  {
    new id = players[index];
    g_team[id] = (index % 2) + 1;
    if (is_user_bot(id))
      xai_bot_set_bg_team(id, g_team[id] - 1);
  }
  client_print(0, print_chat, "[XAI] Battleground started.");
}

stock stop_battleground()
{
  g_active = 0;
  for (new id = 1; id <= MAX_PLAYERS; id++)
  {
    if (is_user_connected(id) && is_user_bot(id))
      xai_bot_set_bg_team(id, 0);
    g_team[id] = 0;
  }
  client_print(0, print_chat, "[XAI] Battleground stopped.");
}

public event_death()
{
  if (!g_active)
    return;
  new killer = read_data(1);
  new victim = read_data(2);
  if (killer < 1 || killer > MAX_PLAYERS || killer == victim
      || g_team[killer] == 0 || g_team[killer] == g_team[victim])
    return;
  g_score[g_team[killer]]++;
  xai_coin_credit(killer, 5);
}

public auto_start_tick()
{
  if (!g_active && get_pcvar_num(g_auto_start) && get_playersnum() >= 4)
    start_battleground();
}
