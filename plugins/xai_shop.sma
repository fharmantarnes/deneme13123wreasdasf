#include <xai_system>

#pragma reqlib xai_auth
#pragma reqlib xai_shield_engine
#pragma reqlib xai_glow_engine
#pragma reqlib xai_battleground
#pragma reqlib xai_events

public plugin_init()
{
  register_plugin("XAI Shop", XAI_SYSTEM_VERSION, "XAI-System Team");
}

public command_xai(id)
{
  new section[24], action[24];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "shop") && !equali(section, "magaza"))
    return PLUGIN_CONTINUE;
  read_argv(2, action, charsmax(action));
  if (!action[0])
    open_shop(id);
  else
    purchase(id, action);
  return PLUGIN_HANDLED;
}

stock open_shop(id)
{
  if (xai_account_id(id) <= 0)
  {
    client_print(id, print_chat, "[XAI] Shop requires a registered account.");
    return;
  }
  new title[64];
  formatex(title, charsmax(title), "XAI Shop | %d coin", xai_coin_get(id));
  new menu = menu_create(title, "shop_handler");
  menu_setprop(menu, MPROP_PERPAGE, 5);
  menu_additem(menu, "Medkit (+50 HP) - 25", "medkit");
  menu_additem(menu, "Armor (+50 AP) - 30", "armor");
  menu_additem(menu, "Hazard Shield (45s) - 60", "hazard-shield");
  menu_additem(menu, "Spawn Shield (8s) - 50", "spawn-shield");
  menu_additem(menu, "Personal Glow (60s) - 35", "personal-glow");
  menu_additem(menu, "Ammo Pack - 20", "ammo-pack");
  menu_additem(menu, "Weapon Pack - 75", "weapon-pack");
  menu_additem(menu, "Bunny Boost - unavailable", "bunny-boost");
  menu_additem(menu, "BG Team Supply - 45", "team-item");
  menu_additem(menu, "Event Ticket - 30", "event-ticket");
  menu_display(id, menu);
}

public shop_handler(id, menu, item)
{
  if (item == MENU_EXIT)
  {
    menu_destroy(menu);
    return PLUGIN_HANDLED;
  }
  new access, callback, info[32];
  menu_item_getinfo(menu, item, access, info, charsmax(info), "", 0, callback);
  menu_destroy(menu);
  purchase(id, info);
  return PLUGIN_HANDLED;
}

stock purchase(id, const item[])
{
  if (!is_user_alive(id) || xai_account_id(id) <= 0)
  {
    client_print(id, print_chat, "[XAI] You must be alive and registered.");
    return 0;
  }

  new price;
  if (equali(item, "medkit")) price = 25;
  else if (equali(item, "armor")) price = 30;
  else if (equali(item, "hazard-shield")) price = 60;
  else if (equali(item, "spawn-shield")) price = 50;
  else if (equali(item, "personal-glow")) price = 35;
  else if (equali(item, "ammo-pack")) price = 20;
  else if (equali(item, "weapon-pack")) price = 75;
  else if (equali(item, "bunny-boost"))
  {
    client_print(id, print_chat,
      "[XAI] Bunny Boost is unavailable; no coin charged.");
    return 0;
  }
  else if (equali(item, "team-item")) price = 45;
  else if (equali(item, "event-ticket")) price = 30;
  else
  {
    client_print(id, print_chat, "[XAI] Unsupported item; no coin charged.");
    return 0;
  }

  if (!xai_coin_spend(id, price))
  {
    client_print(id, print_chat, "[XAI] Not enough coin.");
    return 0;
  }

  new applied;
  if (equali(item, "medkit"))
  {
    new health = get_user_health(id) + 50;
    if (health > 250) health = 250;
    applied = set_user_health(id, health);
  }
  else if (equali(item, "armor"))
  {
    new armor = get_user_armor(id) + 50;
    if (armor > 250) armor = 250;
    applied = set_user_armor(id, armor);
  }
  else if (equali(item, "hazard-shield"))
    applied = xai_shield_apply(id, 45.0, 1);
  else if (equali(item, "spawn-shield"))
    applied = xai_shield_apply(id, 8.0, 0);
  else if (equali(item, "personal-glow"))
    applied = xai_glow_apply(id, 40, 180, 255, 60.0);
  else if (equali(item, "ammo-pack"))
    applied = apply_ammo_pack(id);
  else if (equali(item, "weapon-pack"))
    applied = apply_weapon_pack(id);
  else if (equali(item, "team-item"))
    applied = apply_team_supply(id);
  else if (equali(item, "event-ticket"))
    applied = xai_event_ticket(id);

  if (!applied)
  {
    xai_coin_credit(id, price);
    client_print(id, print_chat, "[XAI] Effect failed; coin refunded.");
    return 0;
  }
  client_print(id, print_chat, "[XAI] Purchased %s for %d coin.", item, price);
  return 1;
}

stock apply_ammo_pack(id)
{
  new applied;
  if (give_item(id, "ammo_9mmclip") > 0) applied = 1;
  if (give_item(id, "ammo_buckshot") > 0) applied = 1;
  if (give_item(id, "ammo_357") > 0) applied = 1;
  return applied;
}

stock apply_weapon_pack(id)
{
  new applied;
  if (give_item(id, "weapon_9mmhandgun") > 0) applied = 1;
  if (give_item(id, "weapon_shotgun") > 0) applied = 1;
  return applied;
}

stock apply_team_supply(id)
{
  new team = xai_bg_team(id);
  if (!xai_bg_active() || team <= 0)
    return 0;
  new players[MAX_PLAYERS], count, applied;
  get_players(players, count, "h");
  for (new index = 0; index < count; index++)
  {
    new target = players[index];
    if (!is_user_alive(target) || xai_bg_team(target) != team)
      continue;
    new armor = get_user_armor(target) + 25;
    if (armor > 250) armor = 250;
    if (set_user_armor(target, armor))
      applied++;
  }
  return applied;
}
