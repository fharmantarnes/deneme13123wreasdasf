#include <xai_system>

#pragma reqlib nvault

#define XAI_START_ACCOUNT 100000
#define XAI_START_COINS 100
#define XAI_MAX_COINS 2000000000

new g_vault = -1;
new g_account[MAX_PLAYERS + 1];
new g_bot_login_retries[MAX_PLAYERS + 1];
new g_start_coins;

public plugin_natives()
{
  register_library("xai_auth");
  register_native("xai_account_id", "native_account_id", 1);
  register_native("xai_role_level", "native_role_level", 1);
  register_native("xai_role_allows", "native_role_allows", 1);
  register_native("xai_coin_get", "native_coin_get", 1);
  register_native("xai_coin_credit", "native_coin_credit", 1);
  register_native("xai_coin_spend", "native_coin_spend", 1);
}

public plugin_init()
{
  register_plugin("XAI Auth", XAI_SYSTEM_VERSION, "XAI-System Team");
  g_start_coins = register_cvar("xai_coin_start_amount", "100", FCVAR_PROTECTED);
  g_vault = nvault_open("xai-system-accounts");
  if (g_vault < 0)
    log_amx("[XAI] Account vault could not be opened; accounts are disabled.");
}

public plugin_end()
{
  if (g_vault >= 0)
    nvault_close(g_vault);
}

public client_authorized(id)
{
  set_task(0.2, "load_account_task", id);
}

public client_putinserver(id)
{
  if (!g_account[id])
    set_task(0.5, "load_account_task", id);
}

public client_disconnected(id)
{
  remove_task(id);
  g_account[id] = 0;
  g_bot_login_retries[id] = 0;
}

public load_account_task(id)
{
  if (!is_user_connected(id) || g_vault < 0)
    return;

  if (is_user_bot(id))
  {
    g_account[id] = xai_bot_get_account(id);
    if (!g_account[id])
      xai_bot_force_login(id);
    g_account[id] = xai_bot_get_account(id);
    if (!g_account[id] && g_bot_login_retries[id]++ < 10)
      set_task(1.0, "load_account_task", id);
    return;
  }

  new auth[48];
  get_user_authid(id, auth, charsmax(auth));
  if (!auth[0] || equali(auth, "STEAM_ID_PENDING") || equali(auth, "VALVE_ID_PENDING"))
  {
    set_task(1.0, "load_account_task", id);
    return;
  }

  new key[64], value[32];
  formatex(key, charsmax(key), "account:%s", auth);
  if (nvault_get(g_vault, key, value, charsmax(value)) > 0)
  {
    g_account[id] = str_to_num(value);
    return;
  }

  new next_value[32];
  new next_id = nvault_get(g_vault, "meta:next-account", next_value, charsmax(next_value)) > 0
    ? str_to_num(next_value) : XAI_START_ACCOUNT;
  if (next_id < XAI_START_ACCOUNT || next_id >= XAI_MAX_COINS)
    next_id = XAI_START_ACCOUNT;

  g_account[id] = next_id;
  num_to_str(next_id, value, charsmax(value));
  nvault_set(g_vault, key, value);
  num_to_str(next_id + 1, next_value, charsmax(next_value));
  nvault_set(g_vault, "meta:next-account", next_value);

  new coin_key[48];
  formatex(coin_key, charsmax(coin_key), "coin:%d", next_id);
  new start = get_pcvar_num(g_start_coins);
  if (start < 0) start = 0;
  if (start > XAI_MAX_COINS) start = XAI_MAX_COINS;
  num_to_str(start, value, charsmax(value));
  nvault_set(g_vault, coin_key, value);
}

public native_account_id(id)
{
  if (id < 1 || id > MAX_PLAYERS || !is_user_connected(id))
    return 0;
  return g_account[id];
}

public XAIRole:native_role_level(id)
{
  if (id == 0)
    return XAI_ROLE_SERVER_CONSOLE;
  if (id < 1 || id > MAX_PLAYERS || !is_user_connected(id))
    return XAI_ROLE_GUEST;
  if (is_user_bot(id))
    return XAI_ROLE_BOT;

  new flags = get_user_flags(id);
  if (flags & ADMIN_RCON)
    return XAI_ROLE_OWNER;
  if (flags & (ADMIN_ADMIN | ADMIN_CFG | ADMIN_CVAR))
    return XAI_ROLE_ADMIN;
  if (flags & (ADMIN_KICK | ADMIN_BAN | ADMIN_SLAY))
    return XAI_ROLE_MODERATOR;
  return g_account[id] ? XAI_ROLE_REGISTERED : XAI_ROLE_GUEST;
}

public native_role_allows(id, XAIRole:required_role)
{
  if (required_role < XAI_ROLE_GUEST || required_role > XAI_ROLE_OWNER)
    return 0;

  new XAIRole:role = XAIRole:native_role_level(id);
  if (role == XAI_ROLE_SERVER_CONSOLE)
    return id == 0;

  return id > 0 && id <= MAX_PLAYERS && is_user_connected(id)
    && !is_user_bot(id) && role >= required_role && role <= XAI_ROLE_OWNER;
}

stock coin_key_for_player(id, key[], length)
{
  if (id < 1 || id > MAX_PLAYERS || !is_user_connected(id) || !g_account[id])
    return 0;
  formatex(key, length, "coin:%d", g_account[id]);
  return 1;
}

public native_coin_get(id)
{
  if (id >= 1 && id <= MAX_PLAYERS && is_user_connected(id)
      && is_user_bot(id))
    return xai_bot_coin_get(id);
  new key[48], value[32];
  if (g_vault < 0 || !coin_key_for_player(id, key, charsmax(key)))
    return 0;
  if (nvault_get(g_vault, key, value, charsmax(value)) <= 0)
    return 0;
  new coins = str_to_num(value);
  return coins < 0 ? 0 : coins;
}

public native_coin_credit(id, amount)
{
  if (amount <= 0 || amount > XAI_MAX_COINS)
    return 0;
  if (id >= 1 && id <= MAX_PLAYERS && is_user_connected(id)
      && is_user_bot(id))
    return xai_bot_coin_credit(id, amount);
  new current = native_coin_get(id);
  if (current > XAI_MAX_COINS - amount)
    return 0;
  return write_coins(id, current + amount);
}

public native_coin_spend(id, amount)
{
  if (amount <= 0)
    return 0;
  if (id >= 1 && id <= MAX_PLAYERS && is_user_connected(id)
      && is_user_bot(id))
    return xai_bot_coin_spend(id, amount);
  new current = native_coin_get(id);
  if (current < amount)
    return 0;
  return write_coins(id, current - amount);
}

stock write_coins(id, amount)
{
  new key[48], value[32];
  if (g_vault < 0 || amount < 0 || amount > XAI_MAX_COINS
      || !coin_key_for_player(id, key, charsmax(key)))
    return 0;
  num_to_str(amount, value, charsmax(value));
  return nvault_set(g_vault, key, value);
}

public command_xai(id)
{
  new section[24];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "auth") && !equali(section, "login")
      && !equali(section, "remember") && !equali(section, "account")
      && !equali(section, "hesap")
      && !equali(section, "profile") && !equali(section, "profil")
      && !equali(section, "coin"))
    return PLUGIN_CONTINUE;

  client_print(id, print_chat,
    "[XAI] Account=%d role=%d coin=%d; secure ID login is remembered automatically.",
    g_account[id], native_role_level(id), native_coin_get(id));
  return PLUGIN_HANDLED;
}
