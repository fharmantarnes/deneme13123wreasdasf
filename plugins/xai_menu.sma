#include <xai_system>

#pragma reqlib xai_auth

new g_language[MAX_PLAYERS + 1];

public plugin_init()
{
  register_plugin("XAI Menu", XAI_SYSTEM_VERSION, "XAI-System Team");
}

public client_putinserver(id)
{
  g_language[id] = 0;
}

public command_xai(id)
{
  new section[24];
  read_argv(1, section, charsmax(section));
  if (!section[0] || equali(section, "menu"))
  {
    open_main_menu(id);
    return PLUGIN_HANDLED;
  }
  if (equali(section, "language") || equali(section, "dil")
      || equali(section, "settings") || equali(section, "ayarlar"))
  {
    open_settings_menu(id);
    return PLUGIN_HANDLED;
  }
  return PLUGIN_CONTINUE;
}

public command_chat(id)
{
  new message[192];
  read_args(message, charsmax(message));
  remove_quotes(message);
  trim(message);
  if (message[0] == '/' || message[0] == '!')
    shift_left(message);
  if (equali(message, "xai") || equali(message, "xai menu"))
  {
    open_main_menu(id);
    return PLUGIN_HANDLED;
  }
  return PLUGIN_CONTINUE;
}

stock shift_left(value[])
{
  new index;
  do
  {
    value[index] = value[index + 1];
    index++;
  }
  while (value[index - 1]);
}

stock open_main_menu(id)
{
  if (!is_user_connected(id))
    return;
  new menu = menu_create("XAI-System", "main_menu_handler");
  menu_setprop(menu, MPROP_PERPAGE, 5);
  menu_setprop(menu, MPROP_EXITNAME, g_language[id] ? "Exit" : "Cikis");
  menu_additem(menu, g_language[id] ? "Profile" : "Profil", "profile");
  menu_additem(menu, g_language[id] ? "Shop" : "Magaza", "shop");
  menu_additem(menu, g_language[id] ? "Extra Shop" : "Ek Magaza", "extra");
  menu_additem(menu, "Battleground", "bg");
  menu_additem(menu, g_language[id] ? "Friends / DM" : "Arkadas / DM", "friends");
  menu_additem(menu, g_language[id] ? "Events" : "Etkinlikler", "events");
  menu_additem(menu, g_language[id] ? "Settings / Language" : "Ayarlar / Dil", "settings");
  if (xai_role_allows(id, XAI_ROLE_MODERATOR))
    menu_additem(menu, "XAI Admin", "admin");
  menu_display(id, menu);
}

public main_menu_handler(id, menu, item)
{
  if (item == MENU_EXIT)
  {
    menu_destroy(menu);
    return PLUGIN_HANDLED;
  }
  new access, callback, info[24];
  menu_item_getinfo(menu, item, access, info, charsmax(info), "", 0, callback);
  menu_destroy(menu);
  if (equali(info, "settings"))
    open_settings_menu(id);
  else
    client_cmd(id, "xai %s", info);
  return PLUGIN_HANDLED;
}

stock open_settings_menu(id)
{
  new menu = menu_create(
    g_language[id] ? "XAI Settings" : "XAI Ayarlari",
    "settings_menu_handler");
  menu_additem(menu, "Turkce", "tr");
  menu_additem(menu, "English", "en");
  menu_display(id, menu);
}

public settings_menu_handler(id, menu, item)
{
  if (item == MENU_EXIT)
  {
    menu_destroy(menu);
    return PLUGIN_HANDLED;
  }
  new access, callback, info[8];
  menu_item_getinfo(menu, item, access, info, charsmax(info), "", 0, callback);
  g_language[id] = equali(info, "en") ? 1 : 0;
  menu_destroy(menu);
  client_print(id, print_chat, "[XAI] Language: %s", g_language[id] ? "English" : "Turkce");
  return PLUGIN_HANDLED;
}
