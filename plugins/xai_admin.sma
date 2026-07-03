#include <xai_system>

#pragma reqlib xai_auth
#pragma reqlib xai_bot_engine

public plugin_init()
{
  register_plugin("XAI Admin", XAI_SYSTEM_VERSION, "XAI-System Team");
}

public command_xai(id)
{
  new section[24];
  read_argv(1, section, charsmax(section));
  if (equali(section, "admin"))
  {
    client_print(id, print_chat,
      "[XAI] role=%d account=%d human-admin=%d",
      xai_role_level(id), xai_account_id(id), human_admin(id));
    return PLUGIN_HANDLED;
  }
  if (equali(section, "config"))
    return command_config(id);
  if (equali(section, "core"))
    return command_core(id);
  if (equali(section, "coin"))
    return command_coin(id);
  return PLUGIN_CONTINUE;
}

stock human_admin(id)
{
  return xai_role_allows(id, XAI_ROLE_ADMIN);
}

stock command_config(id)
{
  new action[24];
  read_argv(2, action, charsmax(action));
  if (!human_admin(id))
  {
    client_print(id, print_chat, "[XAI] Human admin permission required.");
    return PLUGIN_HANDLED;
  }
  if (!equali(action, "reload"))
  {
    client_print(id, print_chat, "[XAI] Usage: xai config reload");
    return PLUGIN_HANDLED;
  }
  server_cmd("exec addons/xai-system/configs/xai-system.cfg");
  new bot_ok = xai_bot_config_reload();
  client_print(id, print_chat, "[XAI] Configuration reload queued; bot=%s.",
    bot_ok ? "ok" : "unavailable");
  return PLUGIN_HANDLED;
}

stock command_core(id)
{
  new action[24];
  read_argv(2, action, charsmax(action));
  if (!xai_role_allows(id, XAI_ROLE_OWNER))
  {
    client_print(id, print_chat, "[XAI] Owner permission required.");
    return PLUGIN_HANDLED;
  }
  if (equali(action, "reload"))
    client_print(id, print_chat,
      "[XAI] Live core reload is disabled; restart or change map safely.");
  return PLUGIN_HANDLED;
}

stock command_coin(id)
{
  new action[16], target_text[16], amount_text[24];
  read_argv(2, action, charsmax(action));
  if (!equali(action, "give") && !equali(action, "remove")
      && !equali(action, "ver") && !equali(action, "al"))
    return PLUGIN_CONTINUE;
  if (!human_admin(id))
  {
    client_print(id, print_chat, "[XAI] Human admin permission required.");
    return PLUGIN_HANDLED;
  }
  read_argv(3, target_text, charsmax(target_text));
  read_argv(4, amount_text, charsmax(amount_text));
  new target = str_to_num(target_text);
  new amount = str_to_num(amount_text);
  if (target < 1 || target > MAX_PLAYERS || !is_user_connected(target)
      || amount < 1 || amount > 1000000)
  {
    client_print(id, print_chat,
      "[XAI] Usage: xai coin give|remove <player-id> <1..1000000>");
    return PLUGIN_HANDLED;
  }
  new ok = equali(action, "give") || equali(action, "ver")
    ? xai_coin_credit(target, amount) : xai_coin_spend(target, amount);
  client_print(id, print_chat, "[XAI] Coin transaction: %s", ok ? "ok" : "rejected");
  return PLUGIN_HANDLED;
}
