#include <xai_system>

#pragma reqlib xai_auth

new g_active;
new g_ends_at;
new g_event_name[32];
new g_reward;
new g_ticket[MAX_PLAYERS + 1];

public plugin_natives()
{
  register_library("xai_events");
  register_native("xai_event_active", "native_event_active", 1);
  register_native("xai_event_ticket", "native_event_ticket", 1);
}

public plugin_init()
{
  register_plugin("XAI Events", XAI_SYSTEM_VERSION, "XAI-System Team");
  register_event("DeathMsg", "event_death", "a");
  g_reward = register_cvar("xai_event_kill_reward", "10", FCVAR_PROTECTED);
  set_task(1.0, "event_tick", 9301, "", 0, "b");
}

public native_event_active()
{
  return g_active;
}

public native_event_ticket(id)
{
  if (!g_active || id < 1 || id > MAX_PLAYERS
      || !is_user_connected(id) || g_ticket[id])
    return 0;
  g_ticket[id] = 1;
  return 1;
}

public client_disconnected(id)
{
  g_ticket[id] = 0;
}

public command_xai(id)
{
  new section[24], action[16];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "events") && !equali(section, "event")
      && !equali(section, "etkinlik"))
    return PLUGIN_CONTINUE;
  read_argv(2, action, charsmax(action));
  if (!action[0] || equali(action, "status"))
  {
    client_print(id, print_chat, "[XAI] Event=%s name=%s remaining=%d",
      g_active ? "on" : "off", g_active ? g_event_name : "none",
      g_active ? g_ends_at - get_systime() : 0);
    return PLUGIN_HANDLED;
  }
  if (!xai_role_allows(id, XAI_ROLE_ADMIN))
  {
    client_print(id, print_chat, "[XAI] Human admin permission required.");
    return PLUGIN_HANDLED;
  }
  if (equali(action, "start"))
  {
    new name[32], duration_text[16];
    read_argv(3, name, charsmax(name));
    read_argv(4, duration_text, charsmax(duration_text));
    new duration = str_to_num(duration_text);
    if (!name[0] || duration < 30 || duration > 3600)
    {
      client_print(id, print_chat, "[XAI] Usage: xai events start <name> <30..3600>");
      return PLUGIN_HANDLED;
    }
    copy(g_event_name, charsmax(g_event_name), name);
    for (new player = 1; player <= MAX_PLAYERS; player++)
      g_ticket[player] = 0;
    g_ends_at = get_systime() + duration;
    g_active = 1;
    client_print(0, print_chat, "[XAI] Event started: %s", g_event_name);
  }
  else if (equali(action, "stop"))
    stop_event();
  return PLUGIN_HANDLED;
}

public event_tick()
{
  if (g_active && get_systime() >= g_ends_at)
    stop_event();
}

stock stop_event()
{
  if (g_active)
    client_print(0, print_chat, "[XAI] Event ended: %s", g_event_name);
  g_active = 0;
  g_ends_at = 0;
  g_event_name[0] = 0;
  for (new player = 1; player <= MAX_PLAYERS; player++)
    g_ticket[player] = 0;
}

public event_death()
{
  if (!g_active)
    return;
  new killer = read_data(1), victim = read_data(2);
  if (killer > 0 && killer <= MAX_PLAYERS && killer != victim)
  {
    new reward = get_pcvar_num(g_reward);
    if (g_ticket[killer])
      reward += 5;
    if (reward > 0 && reward <= 10000)
      xai_coin_credit(killer, reward);
  }
}
