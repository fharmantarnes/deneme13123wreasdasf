#include <stdio.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <meta_api.h>

#include "bot.h"
#include "safe_snprintf.h"
#include "util.h"
#include "xai_core_utils.h"
#include "xai_goldsrc_menu.h"

#define XAI_MENU_SLOTS 32
#define XAI_MENU_PAGE_SIZE 5
#define XAI_MENU_TEXT_MAX 512

typedef struct
{
   const char *label_tr;
   const char *label_en;
   const char *command;
   const char *target_page;
   int access;
   int human_admin_only;
} xai_menu_item_t;

typedef struct
{
   const char *id;
   const char *title_tr;
   const char *title_en;
   const char *parent;
   const xai_menu_item_t *items;
   int item_count;
} xai_menu_page_t;

typedef struct
{
   int active;
   int page_index;
   int selected_item;
   int last_key;
   int callback_result;
   double expires_at;
   char page_id[24];
} xai_menu_state_t;

static xai_menu_state_t g_xai_menu_state[XAI_MENU_SLOTS];

static const xai_menu_item_t g_main_items[] = {
   {"Hesap", "Account", NULL, "profile", XAI_ACCESS_PUBLIC, 0},
   {"Bot Kontrol", "Bot Control", NULL, "bots",
    XAI_ACCESS_PUBLIC, 1},
   {"Magaza", "Shop", NULL, "shop", XAI_ACCESS_PUBLIC, 0},
   {"Ek Magaza", "Extra Shop", NULL, "extra",
    XAI_ACCESS_REGISTERED, 0},
   {"HUD", "HUD", NULL, "hud", XAI_ACCESS_PUBLIC, 0},
   {"Battleground", "Battleground", NULL, "bg",
    XAI_ACCESS_PUBLIC, 0},
   {"Asistan", "Assistant", NULL, "assistant",
    XAI_ACCESS_PUBLIC, 0},
   {"Ayarlar", "Settings", NULL, "settings",
    XAI_ACCESS_PUBLIC, 0},
   {"Yonetici Menusu", "Admin Menu", NULL, "admin",
    XAI_ACCESS_PUBLIC, 1}
};

static const xai_menu_item_t g_profile_items[] = {
   {"Hesap Bilgisi", "Account Info", "hesap durum", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Coin Durumu", "Coin Status", "coin durum", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"DM Gelen Kutusu", "DM Inbox", "dm kutu", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Arkadas Istekleri", "Friend Requests", "arkadas istekler", NULL,
    XAI_ACCESS_REGISTERED, 0},
   {"Arkadas Listesi", "Friend List", "arkadas liste", NULL,
    XAI_ACCESS_REGISTERED, 0}
};

static const xai_menu_item_t g_shop_items[] = {
   {"Medkit - 25", "Medkit - 25", "satin-al medkit", NULL,
    XAI_ACCESS_REGISTERED, 0},
   {"Zirh - 30", "Armor - 30", "satin-al armor", NULL,
    XAI_ACCESS_REGISTERED, 0},
   {"Saglik Yukseltme - 45", "Health Upgrade - 45",
    "satin-al health-upgrade", NULL, XAI_ACCESS_REGISTERED, 0},
   {"Zirh Yukseltme - 45", "Armor Upgrade - 45",
    "satin-al armor-upgrade", NULL, XAI_ACCESS_REGISTERED, 0},
   {"Tehlike Kalkani - 60", "Hazard Shield - 60",
    "satin-al hazard-shield", NULL, XAI_ACCESS_REGISTERED, 0},
   {"Bunny Takviyesi - 50", "Bunny Boost - 50",
    "satin-al bhop-boost", NULL, XAI_ACCESS_REGISTERED, 0},
   {"Dogus Kalkani +3sn - 40", "Spawn Shield +3s - 40",
    "satin-al spawn-shield-extension", NULL, XAI_ACCESS_REGISTERED, 0},
   {"Kisisel Glow - 35", "Personal Glow - 35",
    "satin-al personal-glow", NULL, XAI_ACCESS_REGISTERED, 0}
};

static const xai_menu_item_t g_bot_items[] = {
   {"Bot Durumu", "Bot Status", "bot status", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Bir Bot Ekle", "Add One Bot", "bot add 1", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Bes Bot Ekle", "Add Five Bots", "bot add 5", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Bot Listesi", "Bot List", "bot list", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Bot Debug", "Bot Debug", "bot debug", NULL,
    XAI_ACCESS_PUBLIC, 1}
};

static const xai_menu_item_t g_extra_items[] = {
   {"Durum", "Status", "extra-shop status", NULL,
    XAI_ACCESS_REGISTERED, 0},
   {"Urun Listesi", "Item List", "extra-shop list", NULL,
    XAI_ACCESS_REGISTERED, 0}
};

static const xai_menu_item_t g_hud_items[] = {
   {"HUD Ac", "HUD On", "hud on", NULL, XAI_ACCESS_PUBLIC, 0},
   {"HUD Kapat", "HUD Off", "hud off", NULL, XAI_ACCESS_PUBLIC, 0},
   {"HUD Durumu", "HUD Status", "hud status", NULL,
    XAI_ACCESS_PUBLIC, 0}
};

static const xai_menu_item_t g_bg_items[] = {
   {"BG Durumu", "BG Status", "bg status", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Takimlar", "Teams", "bg teams", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Skor", "Score", "bg score", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"BG Baslat", "Start BG", "bg start", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"BG Durdur", "Stop BG", "bg stop", NULL,
    XAI_ACCESS_PUBLIC, 1}
};

static const xai_menu_item_t g_assistant_items[] = {
   {"Asistan Durumu", "Assistant Status", "assistant status", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Tetikleyiciler", "Triggers", "assistant triggers", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Son Groq Sonucu", "Last Groq Result", "groq last", NULL,
    XAI_ACCESS_PUBLIC, 0}
};

static const xai_menu_item_t g_settings_items[] = {
   {"Yapilandirma Durumu", "Config Status", "config status", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Takim Durumu", "Team Status", "team status", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Bunny Durumu", "Bunny Status", "bunny status", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Ozellikler", "Features", "features", NULL,
    XAI_ACCESS_PUBLIC, 0},
   {"Tani", "Diagnostics", "diagnostics", NULL,
    XAI_ACCESS_PUBLIC, 0}
};

static const xai_menu_item_t g_moderator_items[] = {
   {"Rol Durumu", "Role Status", "mod durum", NULL,
    XAI_ACCESS_MODERATOR, 0},
   {"Guvenlik Ozeti", "Security Summary", "guvenlik durum", NULL,
    XAI_ACCESS_MODERATOR, 0},
   {"Battleground Durumu", "Battleground Status", "bg durum", NULL,
    XAI_ACCESS_MODERATOR, 0}
};

static const xai_menu_item_t g_admin_items[] = {
   {"Router Debug", "Router Debug", "router debug", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Kimlik Debug", "Identity Debug", "kimlik debug", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Yetki Debug", "Permission Debug", "yetki debug", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"BG Baslat", "Start BG", "bg baslat", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"BG Durdur", "Stop BG", "bg durdur", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Kalkani Ac", "Enable Shield", "kalkan ac", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Kalkani Kapat", "Disable Shield", "kalkan kapat", NULL,
    XAI_ACCESS_PUBLIC, 1},
   {"Cekirdegi Yeniden Yukle", "Reload Core",
    "cekirdek yeniden-yukle", NULL, XAI_ACCESS_PUBLIC, 1}
};

static const xai_menu_page_t g_pages[] = {
   {"main", "XAI Ana Menu", "XAI Main Menu", NULL, g_main_items,
    (int)(sizeof(g_main_items) / sizeof(g_main_items[0]))},
   {"profile", "XAI Profil", "XAI Profile", "main", g_profile_items,
    (int)(sizeof(g_profile_items) / sizeof(g_profile_items[0]))},
   {"shop", "XAI Magaza", "XAI Shop", "main", g_shop_items,
    (int)(sizeof(g_shop_items) / sizeof(g_shop_items[0]))},
   {"bots", "XAI Bot Kontrol", "XAI Bot Control", "main", g_bot_items,
    (int)(sizeof(g_bot_items) / sizeof(g_bot_items[0]))},
   {"extra", "XAI Ek Magaza", "XAI Extra Shop", "main", g_extra_items,
    (int)(sizeof(g_extra_items) / sizeof(g_extra_items[0]))},
   {"hud", "XAI HUD", "XAI HUD", "main", g_hud_items,
    (int)(sizeof(g_hud_items) / sizeof(g_hud_items[0]))},
   {"bg", "XAI Battleground", "XAI Battleground", "main", g_bg_items,
    (int)(sizeof(g_bg_items) / sizeof(g_bg_items[0]))},
   {"assistant", "XAI Asistan", "XAI Assistant", "main",
    g_assistant_items,
    (int)(sizeof(g_assistant_items) / sizeof(g_assistant_items[0]))},
   {"settings", "XAI Ayarlar", "XAI Settings", "main",
    g_settings_items,
    (int)(sizeof(g_settings_items) / sizeof(g_settings_items[0]))},
   {"moderator", "XAI Moderator", "XAI Moderator", "main",
    g_moderator_items,
    (int)(sizeof(g_moderator_items) / sizeof(g_moderator_items[0]))},
   {"admin", "XAI Yonetici", "XAI Admin", "main", g_admin_items,
    (int)(sizeof(g_admin_items) / sizeof(g_admin_items[0]))}
};

static int menu_slot(edict_t *player)
{
   int slot = player ? ENTINDEX(player) - 1 : -1;
   return slot >= 0 && slot < XAI_MENU_SLOTS ? slot : -1;
}

static const xai_menu_page_t *find_page(const char *id)
{
   int i;
   const char *wanted = id && id[0] ? id : "main";
   for (i = 0; i < (int)(sizeof(g_pages) / sizeof(g_pages[0])); ++i)
      if (!stricmp(g_pages[i].id, wanted)) return &g_pages[i];
   return &g_pages[0];
}

static int item_visible(const xai_menu_item_t *item, int role_level,
                        int human_admin)
{
   if (!item) return 0;
   if (item->human_admin_only) return human_admin ? 1 : 0;
   return XaiCore_CommandVisible(item->access, role_level,
                                 human_admin, 0);
}

static int collect_visible(const xai_menu_page_t *page, int role_level,
                           int human_admin, int *indices, int capacity)
{
   int count = 0;
   int i;
   if (!page || !indices || capacity < 1) return 0;
   for (i = 0; i < page->item_count && count < capacity; ++i)
      if (item_visible(&page->items[i], role_level, human_admin))
         indices[count++] = i;
   return count;
}

static void append_text(char *buffer, int size, const char *text)
{
   int used;
   if (!buffer || size < 1 || !text) return;
   used = (int)strlen(buffer);
   if (used >= size - 1) return;
   safevoid_snprintf(buffer + used, size - used, "%s", text);
}

static void send_menu(edict_t *player, const xai_menu_page_t *page,
                      xai_menu_state_t *state, int role_level,
                      int human_admin, int english)
{
   int visible[32];
   int visible_count;
   int page_count;
   int first;
   int shown;
   int keys = 1 << 9;
   int message_id;
   char text[XAI_MENU_TEXT_MAX];
   char line[112];
   if (!player || !page || !state) return;
   state->expires_at = UTIL_GetSecs() + 30.0;
   visible_count = collect_visible(page, role_level, human_admin,
                                   visible, 32);
   page_count = visible_count > 0 ?
      (visible_count + XAI_MENU_PAGE_SIZE - 1) / XAI_MENU_PAGE_SIZE : 1;
   if (state->page_index < 0) state->page_index = 0;
   if (state->page_index >= page_count) state->page_index = page_count - 1;
   first = state->page_index * XAI_MENU_PAGE_SIZE;
   text[0] = '\0';
   safevoid_snprintf(text, sizeof(text), "\\y%s\\w [%d/%d]\n\n",
                     english ? page->title_en : page->title_tr,
                     state->page_index + 1, page_count);
   for (shown = 0; shown < XAI_MENU_PAGE_SIZE &&
                   first + shown < visible_count; ++shown)
   {
      const xai_menu_item_t *item =
         &page->items[visible[first + shown]];
      safevoid_snprintf(line, sizeof(line), "%d. %s\n", shown + 1,
                        english ? item->label_en : item->label_tr);
      append_text(text, sizeof(text), line);
      keys |= 1 << shown;
   }
   append_text(text, sizeof(text), "\n");
   if (state->page_index > 0)
   {
      append_text(text, sizeof(text), "6. Onceki / Previous\n");
      keys |= 1 << 5;
   }
   if (state->page_index + 1 < page_count)
   {
      append_text(text, sizeof(text), "7. Sonraki / Next\n");
      keys |= 1 << 6;
   }
   if (page->parent)
   {
      append_text(text, sizeof(text), "8. Geri / Back\n");
      keys |= 1 << 7;
   }
   append_text(text, sizeof(text), "0. Kapat / Close");

   message_id = GET_USER_MSG_ID(PLID, "ShowMenu", NULL);
   if (message_id <= 0 && g_engfuncs.pfnRegUserMsg)
      message_id = REG_USER_MSG("ShowMenu", -1);
   if (message_id > 0 && g_engfuncs.pfnMessageBegin &&
       g_engfuncs.pfnWriteShort && g_engfuncs.pfnWriteChar &&
       g_engfuncs.pfnWriteByte && g_engfuncs.pfnWriteString &&
       g_engfuncs.pfnMessageEnd)
   {
      MESSAGE_BEGIN(MSG_ONE, message_id, NULL, player);
      WRITE_SHORT(keys);
      WRITE_CHAR(30);
      WRITE_BYTE(0);
      WRITE_STRING(text);
      MESSAGE_END();
   }
   else if (g_engfuncs.pfnClientPrintf)
   {
      (*g_engfuncs.pfnClientPrintf)(player, print_center,
                                    "XAI menu: konsolu kontrol edin");
      (*g_engfuncs.pfnClientPrintf)(player, print_console, text);
   }
}

int XaiGoldsrcMenu_Open(edict_t *player, const char *page_id,
                        int role_level, int human_admin, int english)
{
   int slot = menu_slot(player);
   const xai_menu_page_t *page;
   if (slot < 0 || !player || player->free ||
       (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return 0;
   page = find_page(page_id);
   if (!stricmp(page->id, "admin") && !human_admin) return 0;
   if (!stricmp(page->id, "moderator") &&
       !XaiCore_AccessAllowed(XAI_ACCESS_MODERATOR, role_level,
                              human_admin, 0))
      return 0;
   memset(&g_xai_menu_state[slot], 0, sizeof(g_xai_menu_state[slot]));
   g_xai_menu_state[slot].active = 1;
   g_xai_menu_state[slot].expires_at = UTIL_GetSecs() + 30.0;
   safe_strcopy(g_xai_menu_state[slot].page_id,
                sizeof(g_xai_menu_state[slot].page_id), page->id);
   send_menu(player, page, &g_xai_menu_state[slot],
             role_level, human_admin, english);
   return 1;
}

int XaiGoldsrcMenu_HandleSelection(edict_t *player, int selection,
                                   int role_level, int human_admin,
                                   int english, char *command,
                                   int command_size)
{
   int slot = menu_slot(player);
   xai_menu_state_t *state;
   const xai_menu_page_t *page;
   int visible[32];
   int visible_count;
   int page_count;
   int selected;
   int navigation;
   if (command && command_size > 0) command[0] = '\0';
   if (slot < 0 || selection < 0 || selection > 10) return 0;
   state = &g_xai_menu_state[slot];
   if (!state->active) return 0;
   state->last_key = selection;
   state->selected_item = -1;
   state->callback_result = XAI_MENU_ACTION_REFRESH;
   page = find_page(state->page_id);
   visible_count = collect_visible(page, role_level, human_admin,
                                   visible, 32);
   page_count = visible_count > 0 ?
      (visible_count + XAI_MENU_PAGE_SIZE - 1) / XAI_MENU_PAGE_SIZE : 1;
   navigation = XaiCore_MenuNavigationAction(
      selection, &state->page_index, page_count,
      page->parent != NULL);
   if (navigation == XAI_MENU_ACTION_CLOSE)
   {
      XaiGoldsrcMenu_Close(player);
      return 1;
   }
   if (navigation == XAI_MENU_ACTION_PREVIOUS ||
       navigation == XAI_MENU_ACTION_NEXT)
   {
      send_menu(player, page, state, role_level, human_admin, english);
      state->callback_result = navigation;
      return 1;
   }
   if (navigation == XAI_MENU_ACTION_BACK)
      return XaiGoldsrcMenu_Open(player, page->parent, role_level,
                                 human_admin, english);
   if (navigation != XAI_MENU_ACTION_ITEM)
   {
      send_menu(player, page, state, role_level, human_admin, english);
      return 1;
   }
   selected = state->page_index * XAI_MENU_PAGE_SIZE + selection - 1;
   state->selected_item = selected;
   if (selected < 0 || selected >= visible_count)
   {
      send_menu(player, page, state, role_level, human_admin, english);
      return 1;
   }
   {
      const xai_menu_item_t *item = &page->items[visible[selected]];
      state->callback_result = XAI_MENU_ACTION_ITEM;
      if (item->target_page)
         return XaiGoldsrcMenu_Open(player, item->target_page,
                                    role_level, human_admin, english);
      if (item->command && command && command_size > 0)
      {
         safe_strcopy(command, command_size, item->command);
         XaiGoldsrcMenu_Close(player);
         return 2;
      }
   }
   send_menu(player, page, state, role_level, human_admin, english);
   return 1;
}

int XaiGoldsrcMenu_IsActive(edict_t *player)
{
   int slot = menu_slot(player);
   if (slot < 0 || !g_xai_menu_state[slot].active) return 0;
   if (UTIL_GetSecs() > g_xai_menu_state[slot].expires_at)
   {
      XaiGoldsrcMenu_Close(player);
      return 0;
   }
   return 1;
}

void XaiGoldsrcMenu_Close(edict_t *player)
{
   int slot = menu_slot(player);
   if (slot >= 0) memset(&g_xai_menu_state[slot], 0,
                         sizeof(g_xai_menu_state[slot]));
}

void XaiGoldsrcMenu_Disconnect(edict_t *player)
{
   XaiGoldsrcMenu_Close(player);
}

int XaiGoldsrcMenu_MaxItemsPerPage(void)
{
   return XAI_MENU_PAGE_SIZE;
}

int XaiGoldsrcMenu_Debug(edict_t *player, char *buffer, int length)
{
   int slot = menu_slot(player);
   xai_menu_state_t *state;
   if (!buffer || length < 1)
      return 0;
   buffer[0] = '\0';
   if (slot < 0)
      return 0;
   state = &g_xai_menu_state[slot];
   safevoid_snprintf(
      buffer, length,
      "menu_id=%s page=%d selected=%d last_key=%d owner=bot-runtime callback=%d active=%d",
      state->page_id[0] ? state->page_id : "none",
      state->page_index, state->selected_item, state->last_key,
      state->callback_result, state->active);
   return 1;
}
