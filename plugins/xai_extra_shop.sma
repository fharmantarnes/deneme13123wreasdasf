#include <xai_system>

#pragma reqlib json
#pragma reqlib xai_auth
#pragma reqlib xai_shield_engine
#pragma reqlib xai_glow_engine

#define XAI_EXTRA_MAX_ITEMS 64
#define XAI_EXTRA_MAX_FILE_SIZE 65536

new g_item_count;
new g_item_id[XAI_EXTRA_MAX_ITEMS][48];
new g_item_name[XAI_EXTRA_MAX_ITEMS][80];
new g_item_type[XAI_EXTRA_MAX_ITEMS][32];
new g_item_price[XAI_EXTRA_MAX_ITEMS];

public plugin_init()
{
  register_plugin("XAI Extra Shop", XAI_SYSTEM_VERSION, "XAI-System Team");
  load_catalog("ek-itemler.json");
  load_catalog("ek-skin.json");
  load_catalog("ek-tail.json");
  load_catalog("ek-sapka.json");
  load_catalog("ek-pelerin.json");
}

public command_xai(id)
{
  new section[24];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "extra") && !equali(section, "extra-shop")
      && !equali(section, "ek-magaza"))
    return PLUGIN_CONTINUE;
  open_extra_shop(id);
  return PLUGIN_HANDLED;
}

stock load_catalog(const filename[])
{
  if (g_item_count >= XAI_EXTRA_MAX_ITEMS)
    return;
  new configs[160], path[256];
  get_localinfo("xai_configsdir", configs, charsmax(configs));
  formatex(path, charsmax(path), "%s/extra-shop/%s", configs, filename);
  if (!file_exists(path))
    return;
  new size = file_size(path);
  if (size < 2 || size > XAI_EXTRA_MAX_FILE_SIZE)
  {
    log_amx("[XAI] Extra shop rejected %s: invalid size.", filename);
    return;
  }

  new JSON:root = json_parse(path, true, false);
  if (root == Invalid_JSON || json_get_type(root) != JSONObject)
  {
    log_amx("[XAI] Extra shop rejected %s: invalid JSON.", filename);
    return;
  }
  if (!json_object_has_value(root, "schema_version", JSONNumber)
      || json_object_get_number(root, "schema_version") != 1
      || !json_object_has_value(root, "items", JSONArray))
  {
    log_amx("[XAI] Extra shop rejected %s: schema must be version 1.", filename);
    json_free(root);
    return;
  }

  new JSON:items = json_object_get_value(root, "items");
  new count = json_array_get_count(items);
  if (count < 0 || count > XAI_EXTRA_MAX_ITEMS
      || g_item_count + count > XAI_EXTRA_MAX_ITEMS)
  {
    log_amx("[XAI] Extra shop rejected %s: too many entries.", filename);
    json_free(items);
    json_free(root);
    return;
  }

  for (new index = 0; index < count; index++)
  {
    new JSON:item = json_array_get_value(items, index);
    if (item == Invalid_JSON || json_get_type(item) != JSONObject)
    {
      if (item != Invalid_JSON) json_free(item);
      continue;
    }
    parse_catalog_item(item);
    json_free(item);
  }
  json_free(items);
  json_free(root);
}

stock parse_catalog_item(JSON:item)
{
  if (g_item_count >= XAI_EXTRA_MAX_ITEMS
      || !json_object_has_value(item, "id", JSONString)
      || !json_object_has_value(item, "display_name", JSONString)
      || !json_object_has_value(item, "apply_type", JSONString)
      || !json_object_has_value(item, "price", JSONNumber))
    return;

  new enabled;
  if (json_object_has_value(item, "enabled", JSONNumber))
    enabled = json_object_get_number(item, "enabled");
  else if (json_object_has_value(item, "enabled", JSONBoolean))
    enabled = json_object_get_bool(item, "enabled");
  if (!enabled)
    return;

  new id[48], title[80], apply_type[32];
  json_object_get_string(item, "id", id, charsmax(id));
  json_object_get_string(item, "display_name", title, charsmax(title));
  json_object_get_string(item, "apply_type", apply_type, charsmax(apply_type));
  new price = json_object_get_number(item, "price");
  new discount;
  if (json_object_has_value(item, "discount", JSONNumber))
    discount = json_object_get_number(item, "discount");

  if (!safe_id(id) || !safe_display_name(title)
      || !supported_type(apply_type)
      || price < 0 || price > 1000000000
      || discount < 0 || discount > 100
      || !safe_catalog_assets(item)
      || duplicate_id(id))
    return;

  new reduction = (price / 100) * discount
    + ((price % 100) * discount) / 100;
  new final_price = price - reduction;
  if (final_price < 0 || final_price > price)
    return;
  copy(g_item_id[g_item_count], charsmax(g_item_id[]), id);
  copy(g_item_name[g_item_count], charsmax(g_item_name[]), title);
  copy(g_item_type[g_item_count], charsmax(g_item_type[]), apply_type);
  g_item_price[g_item_count] = final_price;
  g_item_count++;
}

stock safe_id(const value[])
{
  new length = strlen(value);
  if (length < 1 || length >= 48)
    return 0;
  for (new index = 0; index < length; index++)
  {
    new ch = value[index];
    if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')
        || ch == '-' || ch == '_'))
      return 0;
  }
  return 1;
}

stock safe_display_name(const value[])
{
  new length = strlen(value);
  if (length < 1 || length >= 80)
    return 0;
  for (new index = 0; index < length; index++)
    if (value[index] < 32 || value[index] == 127)
      return 0;
  return 1;
}

stock safe_catalog_assets(JSON:item)
{
  static const properties[][] = {
    "asset_path", "model_path", "sprite_path", "sound_path"
  };
  new path[160], full_path[256];
  for (new index = 0; index < sizeof(properties); index++)
  {
    if (!json_object_has_value(item, properties[index], JSONString))
      continue;
    json_object_get_string(
      item, properties[index], path, charsmax(path));
    if (!path[0])
      continue;
    if (!safe_asset(path))
      return 0;
    formatex(full_path, charsmax(full_path),
      "addons/xai-system/assets/extra-shop/%s", path);
    if (!file_exists(full_path))
      return 0;
  }
  return 1;
}

stock safe_asset(const path[])
{
  if (!path[0] || path[0] == '/' || path[0] == 92
      || contain(path, "..") >= 0 || contain(path, ":") >= 0)
    return 0;
  if (!equali(path, "models/", 7) && !equali(path, "sprites/", 8)
      && !equali(path, "sounds/", 7) && !equali(path, "textures/", 9))
    return 0;
  for (new index = 0; path[index]; index++)
  {
    new ch = path[index];
    if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
        || (ch >= '0' && ch <= '9') || ch == '/' || ch == '_'
        || ch == '-' || ch == '.'))
      return 0;
  }
  return 1;
}

stock supported_type(const value[])
{
  return equali(value, "health") || equali(value, "armor")
    || equali(value, "hazard-shield") || equali(value, "personal-glow");
}

stock duplicate_id(const value[])
{
  for (new index = 0; index < g_item_count; index++)
    if (equali(g_item_id[index], value))
      return 1;
  return 0;
}

stock open_extra_shop(id)
{
  if (xai_role_level(id) < 1)
  {
    client_print(id, print_chat, "[XAI] Extra shop requires registration.");
    return;
  }
  new menu = menu_create("XAI Extra Shop", "extra_shop_handler");
  menu_setprop(menu, MPROP_PERPAGE, 5);
  for (new index = 0; index < g_item_count; index++)
  {
    new label[112], info[12];
    formatex(label, charsmax(label), "%s - %d", g_item_name[index], g_item_price[index]);
    num_to_str(index, info, charsmax(info));
    menu_additem(menu, label, info);
  }
  if (!g_item_count)
    menu_additem(menu, "No supported catalog items", "-1");
  menu_display(id, menu);
}

public extra_shop_handler(id, menu, item)
{
  if (item == MENU_EXIT)
  {
    menu_destroy(menu);
    return PLUGIN_HANDLED;
  }
  new access, callback, info[12];
  menu_item_getinfo(menu, item, access, info, charsmax(info), "", 0, callback);
  menu_destroy(menu);
  new index = str_to_num(info);
  if (index < 0 || index >= g_item_count)
    return PLUGIN_HANDLED;
  purchase_extra(id, index);
  return PLUGIN_HANDLED;
}

stock purchase_extra(id, index)
{
  if (!is_user_alive(id) || !xai_coin_spend(id, g_item_price[index]))
  {
    client_print(id, print_chat, "[XAI] Purchase rejected.");
    return 0;
  }
  new applied;
  if (equali(g_item_type[index], "health"))
  {
    new health = get_user_health(id) + 25;
    if (health > 250) health = 250;
    applied = set_user_health(id, health);
  }
  else if (equali(g_item_type[index], "armor"))
  {
    new armor = get_user_armor(id) + 25;
    if (armor > 250) armor = 250;
    applied = set_user_armor(id, armor);
  }
  else if (equali(g_item_type[index], "hazard-shield"))
    applied = xai_shield_apply(id, 45.0, 1);
  else if (equali(g_item_type[index], "personal-glow"))
    applied = xai_glow_apply(id, 80, 200, 255, 60.0);
  if (!applied)
  {
    xai_coin_credit(id, g_item_price[index]);
    client_print(id, print_chat, "[XAI] Effect unavailable; coin refunded.");
    return 0;
  }
  client_print(id, print_chat, "[XAI] Extra item applied: %s", g_item_name[index]);
  return 1;
}
