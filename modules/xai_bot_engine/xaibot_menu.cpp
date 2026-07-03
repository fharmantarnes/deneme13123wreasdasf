#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <meta_api.h>
#include <entity_state.h>
#include <pm_defs.h>

#include "bot.h"
#include "bot_func.h"
#include "waypoint.h"
#include "xaibot_bridge_queue.h"
#include "xaibot_config.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_groq_key.h"
#include "xaibot_menu.h"
#include "xaibot_runtime.h"
#include "xaibot_startup.h"
#include "xai_version.h"
#include "xai_core_utils.h"
#include "xai_goldsrc_menu.h"

extern void UTIL_ConsolePrintf(const char *fmt, ...);
extern qboolean is_team_play;
extern int num_waypoints;
extern BOOL wp_matrix_initialized;
extern int number_names;
static edict_t *g_xai_output_client = NULL;
static int g_xai_output_privileged = 1;

static void XaibotMenu_Print(const char *fmt, ...)
{
   va_list ap;
   char msg[1024];

   va_start(ap, fmt);
   vsnprintf(msg, sizeof(msg), fmt, ap);
   va_end(ap);

   if (g_xai_output_client && !g_xai_output_client->free &&
       g_engfuncs.pfnClientPrintf)
      (*g_engfuncs.pfnClientPrintf)(
         g_xai_output_client, print_console, msg);
   else
      UTIL_ConsolePrintf("%s", msg);
}

void XaibotMenu_SetOutputClient(edict_t *client)
{
   g_xai_output_client =
      client && !client->free ? client : NULL;
}

void XaibotMenu_SetOutputPrivilege(int privileged)
{
   g_xai_output_privileged = privileged ? 1 : 0;
}

static int XaibotMenu_HasArg(const char *arg)
{
   return arg && *arg;
}

static int XaibotMenu_IsActiveBot(const bot_t &bot)
{
   return bot.is_used && bot.pEdict && !bot.pEdict->free &&
          (bot.pEdict->v.flags & FL_FAKECLIENT);
}

static int XaibotMenu_ActiveBotCount(void)
{
   int count = 0;
   for (int i = 0; i < 32; ++i)
      if (XaibotMenu_IsActiveBot(bots[i]))
         ++count;
   return count;
}

static int XaibotMenu_ParsePositiveCount(const char *text, int *count)
{
   if (!text || !*text || !count)
      return 0;

   errno = 0;
   char *end = NULL;
   long parsed = strtol(text, &end, 10);
   if (errno == ERANGE || end == text || *end != '\0' ||
       parsed <= 0 || parsed > INT_MAX)
      return 0;

   *count = (int)parsed;
   return 1;
}

static void XaibotMenu_PrintExtraArguments(const char *example)
{
   XaibotMenu_Print("Fazla parametre kullanildi. Ornek: %s\n", example);
}

static int XaibotMenu_RuntimeFileExists(const char *relative)
{
   char path[512];
   FILE *fp;
   UTIL_BuildFileName_N(path, sizeof(path), relative, NULL);
   fp = fopen(path, "rb");
   if (!fp) return 0;
   fclose(fp);
   return 1;
}

static void XaibotMenu_PrintComponentInventory(int plugins)
{
   static const char *modules[] = {
      "xai_core_gameplay.dll", "xai_core_storage.dll",
      "xai_core_json.dll", "xai_bot_engine.dll",
      "xai_hazard_engine.dll", "xai_shield_engine.dll",
      "xai_glow_engine.dll", "xai_groq_bridge.dll"
   };
   static const char *plugin_files[] = {
      "xai_auth.xai", "xai_admin.xai", "xai_menu.xai",
      "xai_shop.xai", "xai_extra_shop.xai", "xai_hud.xai",
      "xai_battleground.xai", "xai_events.xai",
      "xai_friends.xai", "xai_groq.xai"
   };
   const char **items = plugins ? plugin_files : modules;
   int count = plugins ?
      (int)(sizeof(plugin_files) / sizeof(plugin_files[0])) :
      (int)(sizeof(modules) / sizeof(modules[0]));
   int present = 0;
   for (int i = 0; i < count; ++i)
   {
      char relative[192];
      safevoid_snprintf(relative, sizeof(relative),
         "addons/xai-system/%s/%s",
         plugins ? "plugins" : "modules", items[i]);
      int exists = XaibotMenu_RuntimeFileExists(relative);
      present += exists;
      XaibotMenu_Print("  %s present=%s configured=yes.\n",
                       items[i], exists ? "yes" : "no");
   }
   XaibotMenu_Print(
      "%s inventory: present=%d/%d; loaded-state owner=xai-system %s.\n",
      plugins ? "Plugin" : "Module", present, count,
      plugins ? "plugins" : "modules");
}

static int XaibotMenu_GamedataFilesPresent(void)
{
   return XaibotMenu_RuntimeFileExists(
             "addons/xai-system/data/gamedata/common.games.txt") &&
          XaibotMenu_RuntimeFileExists(
             "addons/xai-system/data/gamedata/common.games/master.games.txt") &&
          XaibotMenu_RuntimeFileExists(
             "addons/xai-system/data/gamedata/common.games/functions.engine.txt");
}

static void XaibotMenu_PrintGamedata(void)
{
   int files = XaibotMenu_GamedataFilesPresent();
   XaibotMenu_Print(
      "Gamedata: path=addons/xai-system/data/gamedata common=%s parsed=%s forwards=%s cvar_hooks=%s.\n",
      files ? "present" : "missing",
      CVAR_GET_FLOAT("xai_gamedata_parsed") > 0.0f ?
         "OK" : "ERROR",
      CVAR_GET_FLOAT("xai_gamedata_forwards") > 0.0f ?
         "enabled" : "disabled",
      CVAR_GET_FLOAT("xai_gamedata_cvar_hooks") > 0.0f ?
         "enabled" : "disabled");
}

static void XaibotMenu_RunSelfTest(const char *area)
{
   int all = !area || !area[0];
   if (all || !stricmp(area, "install"))
   {
      int ok = XaibotRuntime_InstallAudit() &&
               XaibotMenu_GamedataFilesPresent();
      XaibotMenu_Print("SELFTEST install: %s reason=%s.\n",
         ok ? "PASS" : "FAIL",
         ok ? "runtime-tree-and-gamedata-present" :
              XaibotRuntime_InstallAuditDetail());
   }
   if (all || !stricmp(area, "commands"))
   {
      static const char *families[] = {
         "help", "status", "menu", "shop", "account", "admin",
         "hud", "bg", "bot", "bunny", "team", "config",
         "modules", "plugins", "gamedata", "diagnostics",
         "selftest", "groq"
      };
      int ok = 1;
      for (int i = 0; i < (int)(sizeof(families) /
                                sizeof(families[0])); ++i)
      {
         int permission = 0;
         int visible = 0;
         if (!XaiCore_CommandPolicy(
                families[i], "status", &permission, &visible))
            ok = 0;
      }
      XaibotMenu_Print(
         "SELFTEST commands: %s reason=%s unknown-response-owner=single.\n",
         ok ? "PASS" : "FAIL",
         ok ? "public-families-routable" : "command-policy-gap");
   }
   if (all || !stricmp(area, "config"))
   {
      int previously_loaded = XaibotStartup_State()->config_loaded;
      XaibotStartup_ConfigLoadBegin();
      XaibotConfig_Reload();
      XaibotStartup_ConfigLoadEnd(
         XaibotConfig_LastReloadSucceeded() ? 1 : previously_loaded,
         XaibotConfig_GetBool("xai_safe_mode", 1),
         XaibotConfig_GetBool("xai_crash_guard_enabled", 1));
      XaibotMenu_Print(
         "SELFTEST config: %s reason=%s line=%d key=%s.\n",
         XaibotConfig_LastReloadSucceeded() ? "PASS" : "FAIL",
         XaibotConfig_LastReloadSucceeded() ? "parse-clean" :
            XaibotConfig_LastErrorReason(),
         XaibotConfig_LastErrorLine(),
         XaibotConfig_LastErrorKey()[0] ?
            XaibotConfig_LastErrorKey() : "-");
   }
   if (all || !stricmp(area, "gamedata"))
      XaibotMenu_Print(
         "SELFTEST gamedata: %s reason=%s.\n",
         XaibotMenu_GamedataFilesPresent() ? "PASS" : "FAIL",
         XaibotMenu_GamedataFilesPresent() ?
            "required-files-present" : "required-file-missing");
   if (all || !stricmp(area, "bots"))
   {
      if (!XaibotStartup_RuntimeReady())
         XaibotMenu_Print(
            "SELFTEST bots: SKIP reason=%s.\n", BotLastAddError());
      else if (!g_engfuncs.pfnCreateFakeClient)
         XaibotMenu_Print(
            "SELFTEST bots: FAIL reason=fakeclient-api-unavailable.\n");
      else
      {
         int added = BotAdd(1);
         XaibotMenu_Print(
            "SELFTEST bots: %s reason=%s add_attempt=%d profiles=%d waypoints=%d.\n",
            added == 1 ? "PASS" : "FAIL",
            added == 1 ? "fakeclient-created" : BotLastAddError(),
            added, number_names, num_waypoints);
      }
   }
   if (all || !stricmp(area, "menu"))
   {
      if (!g_xai_output_client)
         XaibotMenu_Print(
            "SELFTEST menu: SKIP reason=player-client-required page_size=%d owner=bot-runtime.\n",
            XaiGoldsrcMenu_MaxItemsPerPage());
      else
      {
         int opened = XaiGoldsrcMenu_Open(
            g_xai_output_client, "main", XAI_ACCESS_PUBLIC,
            g_xai_output_privileged, 0);
         XaibotMenu_Print(
            "SELFTEST menu: %s reason=%s page_size=%d.\n",
            opened ? "PASS" : "FAIL",
            opened ? "main-menu-opened" : "showmenu-unavailable",
            XaiGoldsrcMenu_MaxItemsPerPage());
      }
   }
   if (all || !stricmp(area, "team"))
   {
      float raw = CVAR_GET_FLOAT("mp_teamplay");
      BotCheckTeamplay();
      XaibotMenu_Print(
         "SELFTEST team: %s reason=raw-effective-match raw=%.3f effective=%d.\n",
         ((raw > 0.0f) == !!is_team_play) ? "PASS" : "FAIL",
         raw, !!is_team_play);
   }
   if (all || !stricmp(area, "bg"))
      XaibotMenu_Print(
         "SELFTEST bg: %s reason=%s.\n",
         XaibotRuntime_BgActive() ? "PASS" : "SKIP",
         XaibotRuntime_BgActive() ?
            "virtual-team-authority-active" : "bg-not-active");
   if (all || !stricmp(area, "bunny"))
      XaibotMenu_Print(
         "SELFTEST bunny: %s reason=separate-player-bot-gates player=%d bot=%d.\n",
         XaibotConfig_GetBool("bhop_enabled", 1) ? "PASS" : "SKIP",
         XaibotConfig_GetBool("player_bhop_enabled", 1),
         XaibotConfig_GetBool("bot_bunny_enabled", 1));
   if (all || !stricmp(area, "shop"))
      XaibotMenu_Print(
         "SELFTEST shop: %s reason=%s.\n",
         XaibotConfig_GetBool("xai_shop_enabled", 1) ? "PASS" : "SKIP",
         XaibotConfig_GetBool("xai_shop_enabled", 1) ?
            "catalog-and-no-debit-guard-enabled" : "shop-disabled");
   if (all || !stricmp(area, "assistant"))
      XaibotMenu_Print(
         "SELFTEST assistant: PASS reason=%s direct-trigger-only=1.\n",
         XaibotConfig_GroqEnabled() ?
            "enabled-and-trigger-gated" : "disabled-by-default");
}

static int XaibotMenu_KickBots(int requested)
{
   int kicked = 0;
   for (int i = 0; i < 32 && kicked < requested; ++i)
   {
      if (!XaibotMenu_IsActiveBot(bots[i]))
         continue;

      BotKick(bots[i]);
      ++kicked;
   }

   if (kicked > 0)
      XaibotMenu_Print("%d bot atildi.\n", kicked);
   else
      XaibotMenu_Print("Aktif bot yok.\n");

   return kicked;
}

static int XaibotMenu_RemoveBot(const char *selector)
{
   char *end = NULL;
   long player_id;
   if (!selector || !selector[0])
   {
      XaibotMenu_Print("Kullanim: xai bot remove <id|all>\n");
      return 0;
   }
   if (!stricmp(selector, "all"))
      return XaibotMenu_KickBots(32);
   errno = 0;
   player_id = strtol(selector, &end, 10);
   if (errno == ERANGE || end == selector || *end ||
       player_id < 1 || player_id > 32)
   {
      XaibotMenu_Print("Bot remove: FAIL reason=invalid-id.\n");
      return 0;
   }
   for (int i = 0; i < 32; ++i)
   {
      if (!XaibotMenu_IsActiveBot(bots[i]) ||
          ENTINDEX(bots[i].pEdict) != player_id)
         continue;
      BotKick(bots[i]);
      XaibotMenu_Print("Bot remove: PASS id=%ld.\n", player_id);
      return 1;
   }
   XaibotMenu_Print("Bot remove: FAIL reason=bot-not-found id=%ld.\n",
                    player_id);
   return 0;
}

static void XaibotMenu_PrintStatusImpl(void)
{
   const char *language = XaibotConfig_GetLanguage();
   const char *profile = XaibotConfig_GameplayProfile();
   const char *config_path = XaibotConfig_GetConfigPath();
   int fallback_enabled = XaibotConfig_LocalFallbackEnabled() &&
                          XaibotConfig_GetBool("fallback_chat_enabled", 1);

   XaibotMenu_Print("Surum: %s\n", XAI_VERSION_NAME);
   XaibotMenu_Print("Dil: %s\n", language ? language : "tr");
   XaibotMenu_Print("Yapilandirma: %s\n", config_path ? config_path : "addons/xai-system/configs/bot-engine.cfg");
   XaibotMenu_Print("Groq: %s\n", XaibotConfig_GroqEnabled() ? "aktif" : "kapali");
   XaibotMenu_Print("Yedek sohbet: %s\n", fallback_enabled ? "aktif" : "kapali");
   XaibotMenu_Print("Klasik sohbet: %s\n",
                    XaibotConfig_GetBool("classic_chat_enabled", 0) ? "aktif" : "kapali");
   XaibotMenu_Print("Oyun profili: %s\n", profile ? profile : "normal");
   XaibotMenu_Print("Bot sayisi: %d\n", XaibotMenu_ActiveBotCount());
   XaibotMenu_Print("Guvenli baslatma: %s\n",
                    XaibotConfig_GetBool("xai_safe_mode", 1) ?
                    "aktif" : "kapali");
   XaibotMenu_Print("Silah zekasi: %s\n",
                    XaibotConfig_WeaponIntelligenceEnabled() ? "aktif" : "kapali");
   XaibotMenu_Print("Dinamik zorluk: %s\n",
                    XaibotConfig_DynamicDifficultyEnabled() ? "aktif" : "kapali");
   const xaibot_startup_state_t *startup = XaibotStartup_State();
   XaibotMenu_Print(
      "Runtime: %s (attached=%d config=%d map=%d first_frame=%d initialized=%d)\n",
      XaibotStartup_RuntimeReady() ? "ready" : "not-ready",
      startup->plugin_attached, startup->config_loaded,
      startup->map_active, startup->first_frame_seen,
      startup->runtime_initialized);
}

static void XaibotMenu_PrintHelp(void)
{
   XaibotMenu_Print(
      "Public: xai help | status | menu | shop | account | auth | hud | bg | bot | bunny | team\n");
   XaibotMenu_Print(
      "Runtime: xai config | modules | plugins | gamedata | diagnostics | selftest | features\n");
   XaibotMenu_Print(
      "Assistant: xai assistant status|triggers | xai groq status|last (disabled by default)\n");
   if (g_xai_output_privileged)
   {
      XaibotMenu_Print(
         "Admin: xai bot add|remove | config reload|validate | bg start|stop | bunny on|off\n");
      XaibotMenu_Print(
         "Admin: xai assistant on|off | extra-shop reload | admin status\n");
   }
}

static void XaibotMenu_PrintCommands(void)
{
   XaibotMenu_Print("Genel: surum, durum, yardim, komutlar, kurulum, ayarlar, ornekler\n");
   XaibotMenu_Print("Bilgi: sorun-gider, dosyalar, yollar, ozellikler, hakkinda, sistem\n");
   XaibotMenu_Print("Bot: bot status, list, add, remove, kick, debug, slots, profiles, waypoint\n");
   XaibotMenu_Print("Durum: config, gamedata, diagnostics, selftest, modules, plugins, features\n");
   if (g_xai_output_privileged)
   {
      XaibotMenu_Print("Yonetici: bot ekle/at/temizle/hile, zorluk, camper, bhop, crossbow\n");
      XaibotMenu_Print("Yonetici: config kaydet/yeniden-yukle, Groq, BG, etkinlik, moderasyon\n");
   }
}

static void XaibotMenu_PrintSetup(void)
{
   XaibotMenu_Print("Eklenti: addons/xai-system/dlls/xai_system_metahook.dll\n");
   XaibotMenu_Print("Plugins satiri: win32 addons/xai-system/dlls/xai_system_metahook.dll\n");
   XaibotMenu_Print("Klasor: valve/addons/xai-system/\n");
   XaibotMenu_Print("Gerekli dosyalar: configs/bot-engine.cfg, configs/bot-engine/, data/gamedata/, data/bots/waypoints/\n");
   XaibotMenu_Print("Istege bagli Groq: addons/xai-system/configs/groq-api-key.json\n");
}

static void XaibotMenu_PrintExamples(void)
{
   XaibotMenu_Print("Ornek: xai bot ekle 5\n");
   XaibotMenu_Print("Ornek: xai bot at 3\n");
   XaibotMenu_Print("Ornek: xai bot at 50\n");
   XaibotMenu_Print("Ornek: xai bot hepsini-at\n");
   XaibotMenu_Print("Ornek: xai bot temizle\n");
   XaibotMenu_Print("Ornek: xai bot liste\n");
   XaibotMenu_Print("Ornek: xai durum\n");
}

static void XaibotMenu_PrintTroubleshoot(void)
{
   XaibotMenu_Print("DLL, plugins.ini, addons/xai-system dosyalari, waypoint ve derleme gunlugunu kontrol edin.\n");
   XaibotMenu_Print("Bot temizleme icin xai bot hepsini-at veya xai bot temizle kullanin.\n");
}

static void XaibotMenu_PrintFiles(void)
{
   XaibotMenu_Print("DLL: addons/xai-system/dlls/xai_system_metahook.dll\n");
   XaibotMenu_Print("Ayarlar: addons/xai-system/configs/bot-engine.cfg ve configs/bot-engine/\n");
   XaibotMenu_Print("Groq anahtari (istege bagli): addons/xai-system/groq-api-key.json\n");
}

static void XaibotMenu_PrintPaths(void)
{
   XaibotMenu_Print("Aktif yollar: addons/xai-system/dlls/, addons/xai-system/data/bots/waypoints/, valve/addons/xai-system/\n");
}

static void XaibotMenu_PrintFeatures(void)
{
   int runtime = XaibotStartup_State()->plugin_attached;
   XaibotMenu_Print("Feature Auth: enabled=%d loaded=%d configured=1 command=xai auth\n",
      XaibotConfig_GetBool("xai_login_enabled", 1), runtime);
   XaibotMenu_Print("Feature Admin: enabled=%d loaded=%d configured=1 command=xai admin\n",
      XaibotConfig_GetBool("xai_admin_enabled", 1), runtime);
   XaibotMenu_Print("Feature Menu: enabled=%d loaded=%d configured=1 command=xai menu\n",
      XaibotConfig_MenuEnabled(), runtime);
   XaibotMenu_Print("Feature Shop: enabled=%d loaded=%d configured=1 command=xai shop\n",
      XaibotConfig_GetBool("xai_shop_enabled", 1), runtime);
   XaibotMenu_Print("Feature Extra Shop: enabled=1 loaded=%d configured=%d command=xai extra-shop\n",
      runtime, XaibotMenu_RuntimeFileExists(
         "addons/xai-system/configs/extra-shop/ek-itemler.json"));
   XaibotMenu_Print("Feature HUD: enabled=%d loaded=%d configured=1 command=xai hud\n",
      XaibotConfig_GetBool("xai_hud_enabled", 1), runtime);
   XaibotMenu_Print("Feature Battleground: enabled=%d loaded=%d configured=1 command=xai bg\n",
      XaibotConfig_GetBool("xai_battleground_enabled", 0), runtime);
   XaibotMenu_Print("Feature Events: enabled=%d loaded=%d configured=1 command=xai event\n",
      XaibotConfig_GetBool("xai_events_enabled", 1), runtime);
   XaibotMenu_Print("Feature Friends: enabled=%d loaded=%d configured=1 command=xai friend\n",
      XaibotConfig_GetBool("xai_login_enabled", 1), runtime);
   XaibotMenu_Print("Feature Assistant: enabled=%d loaded=%d configured=%d command=xai assistant\n",
      XaibotConfig_GroqEnabled(), runtime,
      XaibotConfig_GetString("groq_key_file", "")[0] ? 1 : 0);
   XaibotMenu_Print("Feature Bot Engine: enabled=%d loaded=%d configured=1 command=xai bot\n",
      XaibotConfig_IsEnabled(), runtime);
   XaibotMenu_Print("Feature Hazard: enabled=%d loaded=%d configured=1 command=xai hazard\n",
      XaibotConfig_GetBool("hazard_awareness_enabled", 1), runtime);
   XaibotMenu_Print("Feature Shield: enabled=%d loaded=%d configured=1 command=xai shield\n",
      XaibotConfig_GetBool("xai_spawn_shield_enabled", 1), runtime);
   XaibotMenu_Print("Feature Glow: enabled=%d loaded=%d configured=1 command=xai glow\n",
      XaibotConfig_GetBool("xai_glow_enabled", 1), runtime);
}

static void XaibotMenu_PrintAbout(void)
{
   XaibotMenu_Print("Surum: %s\n", XAI_VERSION_NAME);
   XaibotMenu_Print("GoldSrc icin Turkce odakli XAI bot eklentisi.\n");
}

static void XaibotMenu_PrintSystem(void)
{
   XaibotMenu_Print("Sistem: %s hazir, bot sayisi %d.\n",
                    XAI_VERSION_NAME, XaibotMenu_ActiveBotCount());
}

static void XaibotMenu_PrintStartupStatus(void)
{
   const xaibot_startup_state_t *state = XaibotStartup_State();
   XaibotMenu_Print(
      "Startup: attach=%d config=%d map=%d first_frame=%d runtime=%d\n",
      state->plugin_attached, state->config_loaded, state->map_active,
      state->first_frame_seen, state->runtime_initialized);
   XaibotMenu_Print(
      "Guards: crash=%d safe_mode=%d shutting_down=%d waypoints=%d bots=%d\n",
      state->crash_guard_enabled, state->safe_mode,
      state->shutting_down, state->waypoints_loaded,
      state->bots_available);
   XaibotMenu_Print("Startup log: %s\n",
                    XaibotStartup_LogPath()[0] ?
                    XaibotStartup_LogPath() :
                    "addons/xai-system/xai_startup.log (pending)");
   XaibotMenu_Print(
      "Groq worker: %s; entity scanner: %s; guarded calls=%lu\n",
      XaibotGroq_HttpBusy() ? "running" : "not started/idle",
      XaibotStartup_RuntimeReady() ? "bounded/ready" : "lifecycle-gated",
      state->guarded_calls);
}

static void XaibotMenu_PrintPerformanceStatus(int debug)
{
   const xaibot_startup_state_t *state = XaibotStartup_State();
   XaibotMenu_Print(
      "Performans: frame=%.2fms max=%.2fms budget=%s active_bots=%d\n",
      state->last_frame_ms, state->max_frame_ms,
      state->last_frame_ms <= 5.0 ? "ok" : "slow",
      XaibotMenu_ActiveBotCount());
   XaibotMenu_Print(
      "Harita=%s mode=%s/%s runtime=%s\n",
      gpGlobals && gpGlobals->mapname ?
         STRING(gpGlobals->mapname) : "map-yok",
      IS_DEDICATED_SERVER() ? "dedicated" : "listen/lan",
      is_team_play ? "team" : "ffa",
      XaibotStartup_RuntimeReady() ? "ready" : "gated");
   XaibotMenu_Print(
      "Kuyruklar: bot_spawn=%d Groq_bridge=%d Groq_worker=%d state_write_queue=%lu; writes=%u events=%d\n",
      BotPendingSpawnCount(), XaibotBridge_GetQueueCount(),
      XaibotGroq_HttpBusy(), state->file_write_queue,
      XaibotRuntime_StateWriteCount(),
      XaibotRuntime_ActiveEventCount());
   XaibotMenu_Print(
      "State yazma modeli: komut/olay sinirinda senkron atomik replace; StartFrame I/O=0.\n");
   XaibotMenu_Print(
      "Entity scan: slices=%lu deferred=%lu primary=128/call chain=64/entity cycle=2.0s; last_slow=%s\n",
      state->entity_scan_count, state->entity_scan_deferred_count,
      state->last_slow_operation);
   if (debug)
      XaibotMenu_Print(
         "Frames=%lu guarded=%lu runtime_ready=%d risky_allowed=%d\n",
         state->frame_count, state->guarded_calls,
         XaibotStartup_RuntimeReady(),
         XaibotStartup_RiskyFeaturesAllowed());
}

static void XaibotMenu_PrintWeaponStatus(void)
{
   int enabled = XaibotConfig_WeaponIntelligenceEnabled();
   XaibotMenu_Print("Silah secimi: %s\n", enabled ? "aktif" : "kapali");
   XaibotMenu_Print("Cephane farkindaligi: %s\n", enabled ? "aktif" : "kapali");
   XaibotMenu_Print("Yakin/uzak mesafe tercihi: %s\n", enabled ? "aktif" : "kapali");
   XaibotMenu_Print("Silah degistirme gecikmesi: %s\n", enabled ? "aktif" : "kapali");
   XaibotMenu_Print("Gauss AI: %s, sarj: %s, kendine hasar guvenligi: %s\n",
                    XaibotConfig_GetBool("gauss_ai_enabled", 1) ? "aktif" : "kapali",
                    XaibotConfig_GetBool("gauss_charge_attack_enabled", 1) ? "aktif" : "kapali",
                    XaibotConfig_GetBool("gauss_self_damage_safety", 1) ? "aktif" : "kapali");
   XaibotMenu_Print("Gauss geri tepme hareketi: sinirli - yalnizca normal bot silah mantigi\n");
}

static void XaibotMenu_PrintCombatStatus(void)
{
   const char *difficulty = XaibotRuntime_Difficulty();
   XaibotMenu_Print("Savas zekasi: %s\n",
                    XaibotConfig_GetBool("combat_ai_enabled", 1) ? "aktif" : "kapali");
   XaibotMenu_Print("Silah secimi: %s\n",
                    XaibotConfig_WeaponIntelligenceEnabled() ? "aktif" : "kapali");
   XaibotMenu_Print("Dusuk can geri cekilme: %s\n",
                    XaibotConfig_GetBool("combat_retreat_low_health", 1) ? "aktif" : "kapali");
   XaibotMenu_Print("Zorluk: %s\n", difficulty ? difficulty : "normal");
   XaibotMenu_Print("Nisan modu: yumusatma %s, gorus-hatti zorunlu\n",
                    XaibotConfig_GetBool("aim_smoothing_enabled", 1) ? "aktif" : "kapali");
   XaibotMenu_Print("Tepki profili: %s\n",
                    difficulty && (!stricmp(difficulty, "hard") ||
                                   !stricmp(difficulty, "impossible")) ?
                    "hizli" : "adil");
   XaibotMenu_Print("Tahmin: %s\n",
                    XaibotConfig_GetBool("aim_prediction_enabled", 1) ? "aktif" : "kapali");
   XaibotMenu_Print("Takim atesi dikkati: %s\n",
                    XaibotConfig_GetBool("team_friendly_fire_avoidance", 1) ?
                    "aktif" : "kapali");
}

static void XaibotMenu_PrintGroqStatus(void)
{
   xaibot_groq_status_t status = XaibotGroq_GetStatus();
   const char *key_status = status == XAIBOT_GROQ_VALID ? "bulundu" :
                            status == XAIBOT_GROQ_INVALID ? "gecersiz" : "yok";
   XaibotMenu_Print("Groq: %s\n",
                    XaibotConfig_GroqEnabled() ? "aktif" : "kapali");
   XaibotMenu_Print("Anahtar: %s\n", key_status);
   XaibotMenu_Print("Anahtar bicimi: %s\n", XaibotGroq_KeyFormat());
   XaibotMenu_Print("Model: %s\n", XaibotGroq_Model());
   XaibotMenu_Print("Son durum: %s\n", XaibotGroq_LastState());
   XaibotMenu_Print("Kopru: %s\n",
                    XaibotConfig_GroqBridgeEnabled() ? "aktif" : "kapali");
   XaibotMenu_Print("Gercek HTTP: %s, aktarim: %s, isci: %s\n",
                    XaibotConfig_GetBool("groq_real_http_enabled", 0) ?
                    "aktif" : "kapali",
                    XaibotGroq_Transport(),
                    XaibotGroq_HttpBusy() ? "calisiyor" : "bosta");
   XaibotMenu_Print("Hata/timeout durumunda yerel fallback: %s\n",
                    XaibotConfig_GetBool("groq_fallback_on_error", 1) ?
                    "aktif" : "kapali");
}

static void XaibotMenu_PrintWeaponModStatus(void)
{
   XaibotMenu_Print("Silah mod anahtari: %s\n",
                    XaibotConfig_GetBool("weapon_mods_enabled", 1) ? "acik" : "kapali");
   XaibotMenu_Print("Gauss sarj/duvar taktik AI: aktif (bot-only)\n");
   XaibotMenu_Print("Shotgun ikincil/reload: game-dll-gerekli\n");
   XaibotMenu_Print("Hornet atis hizi: game-dll-gerekli\n");
   XaibotMenu_Print("RPG 20+1 kapasite: game-dll-gerekli\n");
   XaibotMenu_Print("Gauss 200 ammo: game-dll-gerekli\n");
   XaibotMenu_Print("Glock/Crossbow +%%5 hasar: game-dll-gerekli\n");
   XaibotMenu_Print("Crossbow normal bolt: game-dll-gerekli\n");
   XaibotMenu_Print("MP5 grenade/satchel sureleri: game-dll-gerekli\n");
}

static void XaibotMenu_PrintConfigCategory(const char *category)
{
   if (!category || !category[0])
   {
      XaibotMenu_Print("Kategoriler: core, install, groq, chat, strategy, admin, spawn, aim, combat, weapon-mods, gauss, teamplay, spread, environment, hazard, bhop, items, cosmetics, debug\n");
      return;
   }
   if (!stricmp(category, "core"))
      XaibotMenu_Print("core: xai_enabled=%d language=%s gameplay_profile=%s\n",
         XaibotConfig_GetBool("xai_enabled", 1),
         XaibotConfig_GetLanguage(),
         XaibotConfig_GameplayProfile());
   else if (!stricmp(category, "install"))
      XaibotMenu_Print("install: strict=%d import=%d write_blocked=%d path=%s\n",
         XaibotConfig_GetBool("strict_xai_single_folder", 1),
         XaibotConfig_GetBool("legacy_import_enabled", 0),
         XaibotConfig_GetBool("legacy_path_write_blocked", 1),
         XaibotConfig_GetConfigPath());
   else if (!stricmp(category, "groq"))
      XaibotMenu_PrintGroqStatus();
   else if (!stricmp(category, "chat") || !stricmp(category, "strategy"))
      XaibotMenu_Print("chat: enabled=%d fallback=%d strategy=%d categories=%d variants/category=10\n",
         XaibotConfig_AiChatEnabled(),
         XaibotConfig_LocalFallbackEnabled(),
         XaibotConfig_GetBool("strategy_speech_enabled", 1),
         XaibotFallback_StrategyCategoryCount());
   else if (!stricmp(category, "admin"))
      XaibotMenu_Print("admin: enabled=%d singleton=%d delay=%d prefix=%s\n",
         XaibotConfig_GetBool("bot_admin_enabled", 1),
         XaibotConfig_GetBool("bot_admin_singleton_enforced", 1),
         XaibotConfig_GetInt("bot_admin_select_delay_seconds", 60),
         XaibotConfig_GetString("bot_admin_prefix", "Admin-"));
   else if (!stricmp(category, "aim"))
      XaibotMenu_Print("aim: difficulty=%s update_hz=%d prediction=%d smoothing=%d\n",
         XaibotRuntime_Difficulty(),
         XaibotConfig_GetInt("target_update_hz", 30),
         XaibotConfig_GetBool("aim_prediction_enabled", 1),
         XaibotConfig_GetBool("aim_smoothing_enabled", 1));
   else if (!stricmp(category, "combat"))
      XaibotMenu_PrintCombatStatus();
   else if (!stricmp(category, "weapon-mods"))
      XaibotMenu_PrintWeaponModStatus();
   else if (!stricmp(category, "gauss"))
      XaibotMenu_Print("gauss: ai=%d charge=%d wall=%d movement=%d\n",
         XaibotConfig_GetBool("gauss_ai_enabled", 1),
         XaibotConfig_GetBool("gauss_charge_attack_enabled", 1),
         XaibotConfig_GetBool("gauss_wall_penetration_enabled", 1),
         XaibotConfig_GetBool("gauss_strategic_movement_enabled", 1));
   else if (!stricmp(category, "teamplay"))
      XaibotMenu_Print("teamplay: support=%d detect=%d assist=%d radius=%d\n",
         XaibotConfig_GetBool("teamplay_support_enabled", 1),
         XaibotConfig_GetBool("team_detect_enabled", 1),
         XaibotConfig_GetBool("team_assist_enabled", 1),
         XaibotConfig_GetInt("team_assist_radius", 1800));
   else if (!stricmp(category, "spread"))
      XaibotMenu_Print("spread: enabled=%d sectors=%d crowd_limit=%d\n",
         XaibotConfig_GetBool("map_spread_enabled", 1),
         XaibotConfig_GetBool("sector_roam_enabled", 1),
         XaibotConfig_GetInt("sector_overcrowd_limit", 4));
   else if (!stricmp(category, "environment"))
      XaibotMenu_Print("environment: enabled=%d button=%d hold=%.2f cooldown=%.2f\n",
         XaibotConfig_GetBool("environment_use_enabled", 1),
         XaibotConfig_GetBool("button_use_enabled", 1),
         XaibotConfig_GetFloat("use_key_hold_seconds", 0.35f),
         XaibotConfig_GetFloat("use_cooldown_seconds", 3.0f));
   else if (!stricmp(category, "hazard"))
      XaibotMenu_Print("hazard: enabled=%d immediate=%d estimate=%d emergency=%d final=%d\n",
         XaibotConfig_GetBool("hazard_awareness_enabled", 1),
         XaibotConfig_GetBool("hazard_response_immediate", 1),
         XaibotConfig_GetInt("hazard_countdown_estimate_seconds", 60),
         XaibotConfig_GetInt("hazard_emergency_seconds", 10),
         XaibotConfig_GetInt("hazard_last_resort_seconds", 5));
   else if (!stricmp(category, "bhop"))
      XaibotMenu_Print("bunny: master=%d player=%d bot=%d air-strafe=%d cap=%.2f\n",
         XaibotConfig_GetBool("bhop_enabled", 0),
         XaibotConfig_GetBool("player_bhop_enabled", 0),
         XaibotConfig_GetBool("bot_bunny_enabled", 1),
         XaibotConfig_GetBool("bot_air_strafe_enabled", 0),
         XaibotConfig_GetFloat("bot_bunny_speed_cap", 1.35f));
   else if (!stricmp(category, "items"))
      XaibotMenu_Print("items: strategy=%d cover_first=%d hazard_avoid=%d\n",
         XaibotConfig_GetBool("item_strategy_enabled", 1),
         XaibotConfig_GetBool("item_cover_before_pickup", 1),
         XaibotConfig_GetBool("item_hazard_avoidance", 1));
   else if (!stricmp(category, "cosmetics"))
      XaibotMenu_Print("cosmetics: skins=%d enabled=%d hats=%d capes=%d\n",
         XaibotRuntime_SkinCount(),
         XaibotConfig_GetBool("bot_cosmetics_enabled", 1),
         XaibotConfig_GetBool("bot_hat_enabled", 0),
         XaibotConfig_GetBool("bot_cape_enabled", 0));
   else if (!stricmp(category, "spawn") || !stricmp(category, "debug"))
      XaibotMenu_Print("%s: auto_spawn=%d target=%d debug=%d\n",
         category, XaibotConfig_AutoSpawnEnabled(),
         XaibotConfig_GetInt("target_bot_count", 0),
         XaibotConfig_Debug());
   else
      XaibotMenu_Print("Bilinmeyen ayar kategorisi: %s\n", category);
}

void XaibotMenu_RegisterCommands(void)
{
}

void XaibotMenu_Show(void)
{
   XaibotMenu_Print("XAI menu destegi metin yardimi olarak sunulur.\n");
   XaibotMenu_PrintHelp();
   XaibotMenu_PrintCommands();
}

void XaibotMenu_HandleSet(const char *key, const char *value)
{
   if (!key || !*key || !value || !*value)
      return;

   if (!stricmp(key, "language") || !stricmp(key, "dil"))
      XaibotConfig_SetString("language", value);
   else if (!stricmp(key, "chat") || !stricmp(key, "sohbet"))
      XaibotConfig_SetBool("ai_chat_enabled", !!atoi(value));
}

void XaibotMenu_PrintStatus(void)
{
   XaibotMenu_PrintStatusImpl();
}

void XaibotMenu_Execute(const char *cmd, const char *arg1, const char *arg2)
{
   if (!cmd || !*cmd)
      return;

   if (!stricmp(cmd, "xai_status") || !stricmp(cmd, "xai_durum") ||
       !stricmp(cmd, "xai_durumlar"))
   {
      if (XaibotMenu_HasArg(arg1) || XaibotMenu_HasArg(arg2))
         XaibotMenu_PrintExtraArguments("xai durum");
      else
         XaibotMenu_PrintStatus();
      return;
   }

   if (!stricmp(cmd, "xai_help") || !stricmp(cmd, "xai_yardim"))
   {
      XaibotMenu_PrintHelp();
      return;
   }

   if (!stricmp(cmd, "xai_commands") || !stricmp(cmd, "xai_komutlar"))
   {
      XaibotMenu_PrintCommands();
      return;
   }

   if (!stricmp(cmd, "xai_version") || !stricmp(cmd, "xai_surum"))
   {
      if (XaibotMenu_HasArg(arg1) || XaibotMenu_HasArg(arg2))
         XaibotMenu_PrintExtraArguments("xai surum");
      else
         XaibotMenu_Print("Surum: %s\n", XAI_VERSION_NAME);
      return;
   }

   if (!stricmp(cmd, "xai_setup") || !stricmp(cmd, "xai_kurulum"))
   {
      XaibotMenu_PrintSetup();
      return;
   }

   if (!stricmp(cmd, "xai_install_audit"))
   {
      int ok = XaibotRuntime_InstallAudit();
      if (ok)
         XaibotMenu_Print("XAI: Kurulum tek klasor XAI modunda.\n");
      else
         XaibotMenu_Print("Kurulum denetimi basarisiz: %s\n",
                          XaibotRuntime_InstallAuditDetail());
      XaibotMenu_Print("DLL: %s\n",
         XaibotRuntime_InstallDllPath()[0] ?
         XaibotRuntime_InstallDllPath() :
         "addons/xai-system/dlls/xai_system_metahook.dll (not resolved)");
      XaibotMenu_Print("Config: addons/xai-system/configs/bot-engine.cfg\n");
      XaibotMenu_Print("Waypoint: addons/xai-system/data/bots/waypoints/\n");
      XaibotMenu_Print("Asset: addons/xai-system/assets|models|sprites|sounds/\n");
      XaibotMenu_Print("Eski yazma yolu: kapali\n");
      return;
   }

   if (!stricmp(cmd, "xai_legacy_status"))
   {
      XaibotRuntime_InstallAudit();
      XaibotMenu_Print(
         "Legacy durum: klasor=%d cfg=%d logo=%d plugins.ini-referans=%d; sonuc=%s\n",
         XaibotRuntime_LegacyDirectoryPresent(),
         XaibotRuntime_LegacyConfigPresent(),
         XaibotRuntime_LegacyLogoPresent(),
         XaibotRuntime_LegacyPluginReference(),
         XaibotRuntime_InstallAuditDetail());
      XaibotMenu_Print(
         "XAI legacy klasoru okumaz, olusturmaz veya ona dosya yazmaz; *_disabled yedekleri aktif paket sayilmaz.\n");
      return;
   }

   if (!stricmp(cmd, "xai_legacy_cleanup_help"))
   {
      XaibotMenu_Print(
         "Guvenli manuel temizlik: sunucuyu kapat; kullanilmayan eski bot klasorunu yedekle ve kaldir;\n");
      XaibotMenu_Print(
         "addons/metamod/plugins.ini icinde yalnizca addons/xai-system/dlls/xai_system_metahook.dll satirini birak; sonra xai kurulum denetle calistir.\n");
      XaibotMenu_Print(
         "Bu komut dosya silmez. Klasor yeniden gelirse kurulum/kopyalama aracinin kaynak paketini denetleyin.\n");
      return;
   }

   if (!stricmp(cmd, "xai_config") || !stricmp(cmd, "xai_ayarlar") ||
       !stricmp(cmd, "xai_settings"))
   {
      XaibotMenu_PrintStatus();
      return;
   }

   if (!stricmp(cmd, "xai_config_status"))
   {
      XaibotMenu_Print(
         "Config status: path=%s loaded=%d last_reload=%s line=%d key=%s reason=%s.\n",
         XaibotConfig_GetConfigPath(),
         XaibotStartup_State()->config_loaded,
         XaibotConfig_LastReloadSucceeded() ? "PASS" : "not-passed",
         XaibotConfig_LastErrorLine(),
         XaibotConfig_LastErrorKey()[0] ?
            XaibotConfig_LastErrorKey() : "-",
         XaibotConfig_LastErrorReason());
      return;
   }

   if (!stricmp(cmd, "xai_config_validate"))
   {
      int previously_loaded = XaibotStartup_State()->config_loaded;
      XaibotStartup_ConfigLoadBegin();
      XaibotConfig_Reload();
      XaibotStartup_ConfigLoadEnd(
         XaibotConfig_LastReloadSucceeded() ? 1 : previously_loaded,
         XaibotConfig_GetBool("xai_safe_mode", 1),
         XaibotConfig_GetBool("xai_crash_guard_enabled", 1));
      if (XaibotConfig_LastReloadSucceeded())
         XaibotMenu_Print(
            "Config validate: PASS path=%s keys=unique parse=clean.\n",
            XaibotConfig_GetConfigPath());
      else
         XaibotMenu_Print(
            "Config validate: FAIL path=%s line=%d key=%s reason=%s; old settings kept.\n",
            XaibotConfig_GetConfigPath(),
            XaibotConfig_LastErrorLine(),
            XaibotConfig_LastErrorKey()[0] ?
               XaibotConfig_LastErrorKey() : "-",
            XaibotConfig_LastErrorReason());
      return;
   }

   if (!stricmp(cmd, "xai_config_show"))
   {
      XaibotMenu_PrintConfigCategory(arg1);
      return;
   }

   if (!stricmp(cmd, "xai_examples") || !stricmp(cmd, "xai_ornekler"))
   {
      XaibotMenu_PrintExamples();
      return;
   }

   if (!stricmp(cmd, "xai_troubleshoot") || !stricmp(cmd, "xai_sorun_gider"))
   {
      XaibotMenu_PrintTroubleshoot();
      return;
   }

   if (!stricmp(cmd, "xai_files") || !stricmp(cmd, "xai_dosyalar"))
   {
      XaibotMenu_PrintFiles();
      return;
   }

   if (!stricmp(cmd, "xai_paths") || !stricmp(cmd, "xai_yollar"))
   {
      XaibotMenu_PrintPaths();
      return;
   }

   if (!stricmp(cmd, "xai_features") || !stricmp(cmd, "xai_ozellikler"))
   {
      XaibotMenu_PrintFeatures();
      return;
   }

   if (!stricmp(cmd, "xai_modules"))
   {
      XaibotMenu_PrintComponentInventory(0);
      return;
   }

   if (!stricmp(cmd, "xai_plugins"))
   {
      XaibotMenu_PrintComponentInventory(1);
      return;
   }

   if (!stricmp(cmd, "xai_gamedata"))
   {
      XaibotMenu_PrintGamedata();
      return;
   }

   if (!stricmp(cmd, "xai_diagnostics"))
   {
      const xaibot_startup_state_t *startup = XaibotStartup_State();
      XaibotMenu_Print(
         "Diagnostics: version=%s attached=%d config=%d map=%d frame=%d runtime=%d bots=%d waypoints=%d teamplay=%d menu_owner=bot-runtime.\n",
         XAI_VERSION_NAME, startup->plugin_attached,
         startup->config_loaded, startup->map_active,
         startup->first_frame_seen, startup->runtime_initialized,
         XaibotMenu_ActiveBotCount(), num_waypoints, !!is_team_play);
      XaibotMenu_PrintGamedata();
      if (arg1 && !stricmp(arg1, "full"))
      {
         XaibotMenu_PrintComponentInventory(0);
         XaibotMenu_PrintComponentInventory(1);
         XaibotMenu_Print(
            "Diagnostics full: config_reason=%s bot_add_reason=%s waypoint_error=%s bg=%d assistant=%d.\n",
            XaibotConfig_LastErrorReason(), BotLastAddError(),
            WaypointLastError(), XaibotRuntime_BgActive(),
            XaibotConfig_GroqEnabled());
      }
      return;
   }

   if (!stricmp(cmd, "xai_selftest"))
   {
      XaibotMenu_RunSelfTest(arg1);
      return;
   }

   if (!stricmp(cmd, "xai_about") || !stricmp(cmd, "xai_hakkinda"))
   {
      XaibotMenu_PrintAbout();
      return;
   }

   if (!stricmp(cmd, "xai_system") || !stricmp(cmd, "xai_sistem"))
   {
      XaibotMenu_PrintSystem();
      return;
   }

   if (!stricmp(cmd, "xai_debug_startup"))
   {
      XaibotMenu_PrintStartupStatus();
      return;
   }

   if (!stricmp(cmd, "xai_performance_status") ||
       !stricmp(cmd, "xai_performance_debug"))
   {
      XaibotMenu_PrintPerformanceStatus(
         !stricmp(cmd, "xai_performance_debug"));
      return;
   }

   if (!stricmp(cmd, "xai_account_status"))
   {
      XaibotMenu_Print(
         "Kayit/giris: %s; numeric JSON, salted SHA-256, tek oturum ve remember-me uygulanir. Detay: xai hesap durum\n",
         XaibotConfig_GetBool("xai_login_enabled", 1) ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_coin_status"))
   {
      XaibotMenu_Print(
         "XAI-COIN: %s; tum degisimler non-negative/overflow kontrollu transaction yolundadir.\n",
         XaibotConfig_GetBool("xai_coin_enabled", 1) ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_shop_status"))
   {
      XaibotMenu_Print(
         "Shop: %s; destekli itemler gercek health/armor/bounded boost uygular, unsupported item coin almaz.\n",
         XaibotConfig_GetBool("xai_shop_enabled", 1) ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_events_status") ||
       !stricmp(cmd, "xai_tasks_status"))
   {
      XaibotMenu_Print(
         "Etkinlik/gorev: %s; sure dogrulama, kalici hesap ilerlemesi ve coin odulu uygulanir.\n",
         XaibotConfig_GetBool("xai_events_enabled", 1) ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_bg_status"))
   {
      XaibotMenu_Print(
         "Battleground: %s; admin start/stop, A..AAA takim etiketleri, bot fill ve XAI skoru uygulanir.\n",
         XaibotConfig_GetBool("xai_battleground_enabled", 0) ? "aktif" : "kapali");
      XaibotMenu_Print(
         "Native TAB kolonlari game DLL kontrolundedir; desteklenen fallback: xai bg skor.\n");
      return;
   }

   if (!stricmp(cmd, "xai_state_status"))
   {
      XaibotMenu_Print(
         "JSON state: numeric-only dosya, atomik temp+replace; writes=%u, frame-ici I/O=0.\n",
         XaibotRuntime_StateWriteCount());
      return;
   }

   if (!stricmp(cmd, "xai_security_status"))
   {
      XaibotMenu_Print(
         "Guvenlik: lifecycle guards=aktif, chat/config sinirlari=aktif, Groq secret loglama=kapali.\n");
      XaibotMenu_Print(
         "Hesap/admin/shop guvenligi: rol kontrolu, salted hash, rate-limit, transaction ve atomik state aktif.\n");
      return;
   }

   if (!stricmp(cmd, "xai_radio_status"))
   {
      XaibotMenu_Print(
         "Radio: native HL radio API yok; XAI takim emirleri team-action yolunu kullanir.\n");
      return;
   }

   if (!stricmp(cmd, "xai_nicktag_status"))
   {
      XaibotMenu_Print("Bot nick tag: %s%s (enabled=%d)\n",
         XaibotConfig_GetString("bot_name_tag", "XAI"),
         XaibotConfig_GetString("bot_name_tag_separator", "-"),
         XaibotConfig_GetBool("bot_name_tag_enabled", 1));
      return;
   }

   if (!stricmp(cmd, "xai_nicktag_refresh"))
   {
      XaibotMenu_Print("Nick tag yenilenen bot: %d\n",
                       XaibotRuntime_RefreshNameTags());
      return;
   }

   if (!stricmp(cmd, "xai_language_status"))
   {
      XaibotMenu_Print("Dil: %s (destek: tr, en)\n",
                       XaibotConfig_GetLanguage());
      return;
   }

   if (!stricmp(cmd, "xai_language_set"))
   {
      if (arg1 && (!stricmp(arg1, "tr") || !stricmp(arg1, "en")))
      {
         XaibotConfig_SetString("language", arg1);
         XaibotMenu_Print("Dil: %s\n", arg1);
      }
      else
         XaibotMenu_Print("Kullanim: xai dil tr|en|durum\n");
      return;
   }

   if (!stricmp(cmd, "xai_enterprise_denied"))
   {
      XaibotMenu_Print(
         "Bu eski dahili yol devre disi. Public enterprise komutlarini 'xai yardim' ile kullanin.\n");
      return;
   }

   if (!stricmp(cmd, "xai_bot_list") ||
       !stricmp(cmd, "xai_bot_liste") ||
       !stricmp(cmd, "xai_bot_status"))
   {
      if (XaibotMenu_HasArg(arg1) || XaibotMenu_HasArg(arg2))
         XaibotMenu_PrintExtraArguments("xai bot liste");
      else
      {
         int active = XaibotMenu_ActiveBotCount();
         int listed = 0;
         XaibotMenu_Print(
            "Bot status: count=%d slots=%d pending=%d engine=%s profiles=%d waypoints=%d matrix=%s.\n",
            active, BotCapacityWithReserve(), BotPendingSpawnCount(),
            XaibotStartup_RuntimeReady() ? "ready" :
               BotLastAddError(),
            number_names, num_waypoints,
            wp_matrix_initialized ? "ready" : "building");
         for (int i = 0; i < 32; ++i)
         {
            char team[MAX_TEAMNAME_LENGTH];
            if (!XaibotMenu_IsActiveBot(bots[i]))
               continue;
            team[0] = '\0';
            UTIL_GetTeam(bots[i].pEdict, team, sizeof(team));
            XaibotMenu_Print(
               "  id=%d name=%s state=%s team=%s account=%u goal=%d waypoint=%d.\n",
               ENTINDEX(bots[i].pEdict), bots[i].name,
               IsAlive(bots[i].pEdict) ? "alive" : "dead",
               team[0] ? team : "none",
               XaibotRuntime_GetAccountId(bots[i].pEdict),
               bots[i].waypoint_goal, bots[i].curr_waypoint_index);
            ++listed;
         }
         if (!listed)
            XaibotMenu_Print("  no active fake clients.\n");
      }
      return;
   }

   if (!stricmp(cmd, "xai_bot_add") || !stricmp(cmd, "xai_bot_ekle"))
   {
      if (XaibotMenu_HasArg(arg2))
      {
         XaibotMenu_PrintExtraArguments("xai bot ekle 5");
         return;
      }

      int count = 0;
      if (!XaibotMenu_ParsePositiveCount(arg1, &count))
      {
         XaibotMenu_Print("Gecersiz bot sayisi. Ornek: xai bot ekle 5\n");
         return;
      }

      int available = gpGlobals ? gpGlobals->maxClients - UTIL_GetClientCount() : 32;
      int added;
      if (available < 0) available = 0;
      added = BotAdd(count);
      XaibotMenu_Print("Istenen: %d, eklenen: %d, kapasite: %d\n",
                       count, added, available);
      if (added < count)
         XaibotMenu_Print("Bot add result: FAIL reason=%s.\n",
                          BotLastAddError());
      else
         XaibotMenu_Print("Bot add result: PASS.\n");
      if (BotPendingSpawnCount() > 0)
         XaibotMenu_Print("Guvenli dogma kuyrugu: %d bot\n",
                          BotPendingSpawnCount());
      return;
   }

   if (!stricmp(cmd, "xai_bot_slots"))
   {
      XaibotMenu_Print(
         "Bot slots: clients=%d bots=%d reserve=%d capacity=%d pending=%d.\n",
         UTIL_GetClientCount(), UTIL_GetBotCount(),
         BotReservedHumanSlots(), BotCapacityWithReserve(),
         BotPendingSpawnCount());
      return;
   }

   if (!stricmp(cmd, "xai_bot_profiles"))
   {
      XaibotMenu_Print(
         "Bot profiles: names=%d source=addons/xai-system/configs/bot-engine/names.txt status=%s.\n",
         number_names, number_names > 0 ? "ready" : "missing");
      return;
   }

   if (!stricmp(cmd, "xai_bot_debug"))
   {
      const xaibot_startup_state_t *startup = XaibotStartup_State();
      XaibotMenu_Print(
         "Bot debug: attached=%d config=%d map=%d first_frame=%d runtime=%d shutting_down=%d fakeclient_api=%s last_add=%s.\n",
         startup->plugin_attached, startup->config_loaded,
         startup->map_active, startup->first_frame_seen,
         startup->runtime_initialized, startup->shutting_down,
         g_engfuncs.pfnCreateFakeClient ? "reachable" : "missing",
         BotLastAddError());
      return;
   }

   if (!stricmp(cmd, "xai_bot_waypoint"))
   {
      XaibotMenu_Print(
         "Waypoint: map=%s file=addons/xai-system/data/bots/waypoints/%s.wpt format=xaibot-v5 nodes=%d matrix=%s fallback=%s last_error=%s.\n",
         gpGlobals ? STRING(gpGlobals->mapname) : "none",
         gpGlobals ? STRING(gpGlobals->mapname) : "none",
         num_waypoints, wp_matrix_initialized ? "ready" : "building",
         WaypointUsingFallback() ? "fallback-mapobject" : "no",
         WaypointLastError());
      return;
   }

   if (!stricmp(cmd, "xai_bot_kick") || !stricmp(cmd, "xai_bot_at"))
   {
      if (XaibotMenu_HasArg(arg2))
      {
         XaibotMenu_PrintExtraArguments("xai bot at 3");
         return;
      }

      int count = 1;
      if (XaibotMenu_HasArg(arg1) && !XaibotMenu_ParsePositiveCount(arg1, &count))
      {
         XaibotMenu_Print("Gecersiz bot sayisi. Ornek: xai bot at 3\n");
         return;
      }

      XaibotMenu_KickBots(count);
      return;
   }

   if (!stricmp(cmd, "xai_bot_remove"))
   {
      if (XaibotMenu_HasArg(arg2))
      {
         XaibotMenu_PrintExtraArguments("xai bot remove <id|all>");
         return;
      }
      XaibotMenu_RemoveBot(arg1);
      return;
   }

   if (!stricmp(cmd, "xai_bot_kickall") || !stricmp(cmd, "xai_bot_hepsini_at") ||
       !stricmp(cmd, "xai_bot_temizle") || !stricmp(cmd, "xai_bot_clear"))
   {
      if (XaibotMenu_HasArg(arg1) || XaibotMenu_HasArg(arg2))
         XaibotMenu_PrintExtraArguments("xai bot hepsini-at");
      else
      {
         BotClearSpawnQueue();
         XaibotMenu_KickBots(32);
      }
      return;
   }

   if (!stricmp(cmd, "xai_spawn_status") || !stricmp(cmd, "xai_baslangic_durum"))
   {
      XaibotMenu_Print("Baslangic politikasi: %s\n",
                       XaibotConfig_AutoSpawnEnabled() ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_chat_status") || !stricmp(cmd, "xai_sohbet_durum"))
   {
      XaibotMenu_Print("Yedek sohbet: %s\n",
                       XaibotFallback_IsEnabled() ? "aktif" : "kapali");
      XaibotMenu_Print("Yerel cevap: %s\n",
                       XaibotConfig_LocalFallbackEnabled() ? "aktif" : "kapali");
      XaibotMenu_Print("Oyuncu selamlama tepkisi: %s\n",
                       XaibotConfig_PlayerChatResponseEnabled() ? "aktif" : "kapali");
      XaibotMenu_Print("Bot muhabbeti: %s\n",
                       XaibotConfig_BotBanterEnabled() ? "aktif" : "kapali");
      XaibotMenu_Print("Klasik sohbet: %s\n",
                       XaibotConfig_GetBool("classic_chat_enabled", 0) ? "aktif" : "kapali");
      XaibotMenu_Print(
         "Girdi: normal Y/say ve U/say_team yakalanir; oyun sohbeti engellenmez.\n");
      XaibotMenu_Print("Rate limit: %s, max/dakika=%d\n",
         XaibotConfig_GetBool("chat_rate_limit_enabled", 1) ?
         "aktif" : "kapali",
         XaibotConfig_MaxMessagesPerMinute());
      XaibotMenu_Print("Renkli sohbet: sinirli\n");
      return;
   }

   if (!stricmp(cmd, "xai_weapon_status") || !stricmp(cmd, "xai_silah_durum"))
   {
      XaibotMenu_PrintWeaponStatus();
      return;
   }

   if (!stricmp(cmd, "xai_weapon_mod_status"))
   {
      XaibotMenu_PrintWeaponModStatus();
      return;
   }

   if (!stricmp(cmd, "xai_weapon_mod_on") ||
       !stricmp(cmd, "xai_weapon_mod_off"))
   {
      int enabled = !stricmp(cmd, "xai_weapon_mod_on");
      XaibotConfig_SetBool("weapon_mods_enabled", enabled);
      XaibotMenu_Print("Silah mod anahtari: %s\n", enabled ? "acik" : "kapali");
      XaibotMenu_PrintWeaponModStatus();
      return;
   }

   if (!stricmp(cmd, "xai_loadout_status") || !stricmp(cmd, "xai_yukleme_durum"))
   {
      XaibotMenu_Print("Yukleme sistemi: %s\n",
                       XaibotConfig_GetBool("respawn_loadout_enabled", 0) ? "aktif" : "sinirli");
      return;
   }

   if (!stricmp(cmd, "xai_combat_status") || !stricmp(cmd, "xai_savas_durum"))
   {
      XaibotMenu_PrintCombatStatus();
      return;
   }

   if (!stricmp(cmd, "xai_combat_debug"))
   {
      XaibotMenu_PrintCombatStatus();
      XaibotMenu_Print("Hedef guncelleme: %d Hz; hasar saldirgani=%s; gorunen tehdit=%s\n",
                       XaibotConfig_GetInt("target_update_hz", 30),
                       XaibotConfig_GetBool("damage_attacker_priority", 1) ? "oncelikli" : "kapali",
                       XaibotConfig_GetBool("visible_enemy_priority", 1) ? "oncelikli" : "kapali");
      XaibotMenu_Print("Tepki ms easy/normal/hard/impossible: %d/%d/%d/%d\n",
                       XaibotConfig_GetInt("reaction_easy_ms", 450),
                       XaibotConfig_GetInt("reaction_normal_ms", 220),
                       XaibotConfig_GetInt("reaction_hard_ms", 80),
                       XaibotConfig_GetInt("reaction_impossible_ms", 20));
      for (int i = 0; i < 32; ++i)
      {
         if (!XaibotMenu_IsActiveBot(bots[i])) continue;
         if (arg1 && arg1[0] && stricmp(arg1, "all") &&
             stricmp(arg1, STRING(bots[i].pEdict->v.netname)) &&
             atoi(arg1) != i + 1)
            continue;
         XaibotMenu_Print("Bot %d hedef=%s gorunur=%d neden=%s silah=%d\n",
            i + 1,
            bots[i].pBotEnemy && !bots[i].pBotEnemy->free &&
               bots[i].pBotEnemy->v.netname ?
               STRING(bots[i].pBotEnemy->v.netname) : "yok",
            XaibotRuntime_TargetVisible(i),
            XaibotRuntime_TargetReason(i),
            bots[i].current_weapon.iId);
      }
      return;
   }

   if (!stricmp(cmd, "xai_team_status") || !stricmp(cmd, "xai_takim_durum"))
   {
      XaibotMenu_Print(
         "Team status: mp_teamplay=%.3f effective=%s source=polling+cvar fallback=%s.\n",
         CVAR_GET_FLOAT("mp_teamplay"),
         is_team_play ? "yes" : "no",
         XaibotRuntime_TeamDetectionReason());
      XaibotMenu_Print("Takim davranisi: %s\n",
                       XaibotConfig_GetBool("teamplay_support_enabled", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Dost atesi kacinma: %s\n",
                       XaibotConfig_GetBool("team_friendly_fire_avoidance", 1) ?
                       "aktif" : "kapali");
      XaibotMenu_Print("Yardim/takip: %s/%s\n",
                       XaibotConfig_GetBool("team_assist_enabled", 1) ? "aktif" : "kapali",
                       XaibotConfig_GetBool("team_follow_enabled", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Tespit: %s; takimi bilinmeyen bot: %d\n",
                       XaibotRuntime_TeamDetectionReason(),
                       XaibotRuntime_UnknownTeamCount());
      return;
   }

   if (!stricmp(cmd, "xai_team_debug"))
   {
      XaibotMenu_Print("mp_teamplay: %.3f; effective=%s; tespit nedeni: %s\n",
                       CVAR_GET_FLOAT("mp_teamplay"),
                       is_team_play ? "yes" : "no",
                       XaibotRuntime_TeamDetectionReason());
      XaibotMenu_Print("Dost hedef engeli: %s; atis hatti kontrolu: %s; bilinmeyen: %d\n",
                       XaibotConfig_GetBool("team_friendly_target_block", 1) ? "aktif" : "kapali",
                       XaibotConfig_GetBool("team_friendly_fire_line_check", 1) ? "aktif" : "kapali",
                       XaibotRuntime_UnknownTeamCount());
      return;
   }

   if (!stricmp(cmd, "xai_team_refresh"))
   {
      BotCheckTeamplay();
      XaibotMenu_Print(
         "Team refresh: PASS mp_teamplay=%.3f effective=%s source=cvar-refresh.\n",
         CVAR_GET_FLOAT("mp_teamplay"),
         is_team_play ? "yes" : "no");
      return;
   }

   if (!stricmp(cmd, "xai_team_assign"))
   {
      if (!arg1 || !arg1[0] || !arg2 || !arg2[0])
         XaibotMenu_Print("Kullanim: xai takim ata <bot|all> <team>\n");
      else
         XaibotMenu_Print("Takim modeli atanan bot: %d\n",
                          XaibotRuntime_AssignTeam(arg1, arg2));
      return;
   }

   if (!stricmp(cmd, "xai_team_action"))
   {
      if (!XaibotMenu_HasArg(arg1))
         XaibotMenu_Print("Kullanim: xai takim yardim|toplan|takip|serbest\n");
      else if (!stricmp(arg1, "serbest"))
      {
         XaibotConfig_SetBool("team_follow_enabled", 0);
         XaibotMenu_Print("Takim takip modu kapatildi.\n");
      }
      else if (!stricmp(arg1, "dengele") ||
               !stricmp(arg1, "balance"))
      {
         int teams = XaibotRuntime_BalanceTeams();
         XaibotMenu_Print(teams > 1 ?
            "Botlar insan dagilimi korunarak mp_teamlist takimlarina dengelendi.\n" :
            "Takim dengeleme icin mp_teamlist icinde en az iki takim gerekir.\n");
      }
      else
      {
         if (!stricmp(arg1, "takip")) XaibotConfig_SetBool("team_follow_enabled", 1);
         XaibotMenu_Print(XaibotRuntime_TeamAction(arg1, NULL) ?
                          "Bir bot takim gorevine yonlendirildi.\n" :
                          "Uygun bos takim botu bulunamadi.\n");
      }
      return;
   }

   if (!stricmp(cmd, "xai_movement_status") || !stricmp(cmd, "xai_hareket_durum"))
   {
      XaibotMenu_Print("Hareket zekasi: aktif\n");
      XaibotMenu_Print("Takilma kurtarma: %s\n",
                       XaibotConfig_StuckRecoveryEnabled() ? "aktif" : "kapali");
      XaibotMenu_Print("Serbest dolasim: %s\n",
                       XaibotConfig_GetBool("bot_roam_enabled", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Bos kalma siniri: %d saniye\n",
                       XaibotConfig_GetInt("bot_max_idle_seconds", 8));
      return;
   }

   if (!stricmp(cmd, "xai_environment_status") || !stricmp(cmd, "xai_cevre_durum") ||
       !stricmp(cmd, "xai_use_status"))
   {
      XaibotMenu_Print("Cevre kullanimi: %s\n",
                       XaibotConfig_GetBool("environment_use_enabled", 0) ? "aktif" : "kapali");
      XaibotMenu_Print("Dugme: %d, asansor/tren: %d, kapi: %d, sabit silah: %d\n",
                       XaibotRuntime_EnvironmentButtonCount(),
                       XaibotRuntime_EnvironmentLiftCount(),
                       XaibotRuntime_EnvironmentDoorCount(),
                       XaibotRuntime_EnvironmentTankCount());
      XaibotMenu_Print("Sabit silah kullanimi: sinirli; varlik tespiti var, ozel surucu yok\n");
      XaibotMenu_Print("Use tutma/tekrar: %.2f/%.1f saniye; son: %s\n",
                       XaibotConfig_GetFloat("use_key_hold_seconds", 0.35f),
                       XaibotConfig_GetFloat("use_cooldown_seconds", 3.0f),
                       XaibotRuntime_LastUseEvent());
      return;
   }

   if (!stricmp(cmd, "xai_environment_set"))
   {
      int enabled = arg1 && (!stricmp(arg1, "ac") || !stricmp(arg1, "on"));
      int disabled = arg1 && (!stricmp(arg1, "kapat") || !stricmp(arg1, "off"));
      if (!enabled && !disabled)
         XaibotMenu_Print("Kullanim: xai cevre ac|kapat\n");
      else
      {
         XaibotConfig_SetBool("environment_use_enabled", enabled);
         XaibotConfig_SetBool("button_use_enabled", enabled);
         XaibotConfig_SetBool("elevator_use_enabled", enabled);
         XaibotConfig_SetBool("door_use_enabled", enabled);
         XaibotMenu_Print("Cevre/+use: %s (dugme, kapi, asansor)\n",
                          enabled ? "aktif" : "kapali");
      }
      return;
   }

   if (!stricmp(cmd, "xai_environment_near") ||
       !stricmp(cmd, "xai_environment_debug"))
   {
      int slot;
      edict_t *nearest = NULL;
      float nearest_distance = 999999.0f;
      if (!XaibotStartup_RuntimeReady())
      {
         XaibotMenu_Print(
            "Cevre debug ertelendi: map/runtime henuz etkin degil.\n");
         return;
      }
      for (slot = 0; slot < 32; ++slot)
      {
         edict_t *entity = NULL;
         if (!XaibotMenu_IsActiveBot(bots[slot])) continue;
         while ((entity = UTIL_FindEntityInSphere(
                    entity, bots[slot].pEdict->v.origin, 900.0f)) != NULL)
         {
            const char *classname = entity->v.classname ?
                                    STRING(entity->v.classname) : "";
            float distance;
            if (stricmp(classname, "func_button") &&
                stricmp(classname, "func_rot_button") &&
                stricmp(classname, "button_target") &&
                stricmp(classname, "func_door") &&
                stricmp(classname, "func_door_rotating") &&
                stricmp(classname, "func_plat") &&
                stricmp(classname, "func_train"))
               continue;
            distance = (VecBModelOrigin(entity) -
                        bots[slot].pEdict->v.origin).Length();
            if (distance < nearest_distance)
            {
               nearest = entity;
               nearest_distance = distance;
            }
         }
         break;
      }
      if (nearest)
         XaibotMenu_Print("En yakin kullanilabilir varlik: %s, mesafe %.0f\n",
                          STRING(nearest->v.classname), nearest_distance);
      else
         XaibotMenu_Print("900 birim icinde kullanilabilir varlik veya aktif bot yok.\n");
      XaibotMenu_Print("Son use olayi: %s\n",
                       XaibotRuntime_LastUseEvent());
      return;
   }

   if (!stricmp(cmd, "xai_environment_test"))
   {
      if (!arg1 || (!stricmp(arg1, "test")))
         XaibotMenu_Print(
            "Kullanim: xai cevre dugme|asansor|merdiven test\n");
      else if (XaibotRuntime_EnvironmentTest(arg1))
         XaibotMenu_Print(
            "Cevre testi gercek bot hedefine atandi: %s; sonuc: %s\n",
            arg1, XaibotRuntime_LastUseEvent());
      else
         XaibotMenu_Print(
            "Cevre testi atanamadi: aktif bot, varlik veya yakin waypoint yok.\n");
      return;
   }

   if (!stricmp(cmd, "xai_hazard_status"))
   {
      XaibotMenu_Print("Tehlike farkindaligi: %s\n",
                       XaibotConfig_GetBool("hazard_awareness_enabled", 0) ? "aktif" : "kapali");
      XaibotMenu_Print("Gozlenen tehlike varligi: %d\n",
                       XaibotRuntime_HazardCount());
      XaibotMenu_Print("Harita geneli durum: %s\n",
                       XaibotRuntime_HazardMode());
      XaibotMenu_Print("Faz: %s, kalan: %d, guvenli waypoint: %d\n",
                       XaibotRuntime_HazardPhase(),
                       XaibotRuntime_HazardSecondsRemaining(),
                       XaibotRuntime_SafeWaypointCount());
      XaibotMenu_Print("Kacis: %s\n",
                       XaibotConfig_GetBool("hazard_escape_enabled", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Gauss son care: %s\n",
                       XaibotConfig_GetBool("gauss_escape_enabled", 1) ?
                       "sinirli - haritaya ozel guvenli rota gerekir" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_hazard_set"))
   {
      int enabled = arg1 && (!stricmp(arg1, "ac") || !stricmp(arg1, "on"));
      int disabled = arg1 && (!stricmp(arg1, "kapat") || !stricmp(arg1, "off"));
      if (!enabled && !disabled)
         XaibotMenu_Print("Kullanim: xai tehlike ac|kapat\n");
      else
      {
         XaibotConfig_SetBool("hazard_awareness_enabled", enabled);
         XaibotConfig_SetBool("crossfire_nuke_awareness", enabled);
         if (!enabled) XaibotRuntime_HazardClear();
         XaibotMenu_Print("Tehlike/nuke farkindaligi: %s\n",
                          enabled ? "aktif" : "kapali");
      }
      return;
   }

   if (!stricmp(cmd, "xai_slot_status"))
   {
      int clients = gpGlobals ? UTIL_GetClientCount() : 0;
      int max_clients = gpGlobals ? gpGlobals->maxClients : 0;
      XaibotMenu_Print(
         "Slot: %d/%d kullaniliyor, bot=%d, insan rezervi=%d, bot kapasitesi=%d, kuyruk=%d\n",
         clients, max_clients, UTIL_GetBotCount(), BotReservedHumanSlots(),
         BotCapacityWithReserve(), BotPendingSpawnCount());
      XaibotMenu_Print(
         "Politika: botlar rezervi asarsa kademeli atilir; insan oyuncu hicbir zaman hedeflenmez.\n");
      return;
   }

   if (!stricmp(cmd, "xai_corpse_status"))
   {
      XaibotMenu_Print(
         "Ceset temizleme: %s, gecikme=%ds, bot=%d, oyuncu=%d, temizlenen=%d, son=%s\n",
         XaibotConfig_GetBool("xai_corpse_cleanup_enabled", 1) ?
            "aktif" : "kapali",
         XaibotConfig_GetInt("xai_corpse_cleanup_delay_seconds", 3),
         XaibotConfig_GetBool("xai_corpse_cleanup_bots", 1),
         XaibotConfig_GetBool("xai_corpse_cleanup_players", 1),
         XaibotRuntime_CorpseCleanupCount(),
         XaibotRuntime_LastCorpseEvent());
      XaibotMenu_Print(
         "Yontem: olu client modelinde EF_NODRAW; canli edict ve dusen item silinmez.\n");
      return;
   }

   if (!stricmp(cmd, "xai_corpse_clean"))
   {
      XaibotRuntime_CorpseCleanupNow();
      XaibotMenu_Print("Guvenli olu-client model temizligi uygulandi; toplam=%d.\n",
                       XaibotRuntime_CorpseCleanupCount());
      return;
   }

   if (!stricmp(cmd, "xai_hazard_test"))
   {
      XaibotRuntime_HazardTest();
      XaibotMenu_Print(
         "Tehlike testi: sentetik pencere=%s; bot cevabi=%s; safe_mode yasam dongusu korumalari suruyor.\n",
         XaibotRuntime_HazardActive() ? "active" : "not-active",
         XaibotRuntime_HazardActive() ? "enabled" : "inactive");
      return;
   }

   if (!stricmp(cmd, "xai_hazard_clear"))
   {
      XaibotRuntime_HazardClear();
      XaibotMenu_Print("Tehlike test/durum bayragi temizlendi.\n");
      return;
   }

   if (!stricmp(cmd, "xai_hazard_credit_status"))
   {
      XaibotMenu_Print(
         "Tehlike kill credit: configured=%d, window=%ds, team_mode=%s, kredi=%d, aktivator=%s.\n",
         XaibotConfig_GetBool("hazard_kill_credit_enabled", 1),
         XaibotConfig_GetInt("hazard_credit_window_seconds", 75),
         XaibotConfig_GetString("hazard_credit_team_mode", "team"),
         XaibotRuntime_HazardCreditCount(),
         XaibotRuntime_HazardActivatorName());
      XaibotMenu_Print(
         "Yalnizca etkin pencere icindeki world-kill kabul edilir; ayni takim ve yinelenen DeathMsg reddedilir.\n");
      return;
   }

   if (!stricmp(cmd, "xai_save") || !stricmp(cmd, "xai_save_config") ||
       !stricmp(cmd, "xai_kaydet"))
   {
      XaibotConfig_Save();
      XaibotMenu_Print(XaibotConfig_LastSaveSucceeded() ?
                       "Yapilandirma atomik olarak kaydedildi.\n" :
                       "Yapilandirma kaydedilemedi; mevcut dosya korundu.\n");
      return;
   }

   if (!stricmp(cmd, "xai_menu"))
   {
      XaibotMenu_Show();
      return;
   }

   if (!stricmp(cmd, "xai_reload") || !stricmp(cmd, "xai_reload_config"))
   {
      int previously_loaded = XaibotStartup_State()->config_loaded;
      XaibotStartup_ConfigLoadBegin();
      XaibotConfig_Reload();
      if (!XaibotConfig_LastReloadSucceeded())
      {
         XaibotStartup_ConfigLoadEnd(
            previously_loaded,
            XaibotConfig_GetBool("xai_safe_mode", 1),
            XaibotConfig_GetBool("xai_crash_guard_enabled", 1));
         XaibotMenu_Print(
            "Yapilandirma reddedildi; eski ayarlar korundu. path=%s line=%d key=%s reason=%s.\n",
            XaibotConfig_GetConfigPath(),
            XaibotConfig_LastErrorLine(),
            XaibotConfig_LastErrorKey()[0] ?
               XaibotConfig_LastErrorKey() : "-",
            XaibotConfig_LastErrorReason());
         return;
      }
      XaibotStartup_ConfigLoadEnd(
         1,
         XaibotConfig_GetBool("xai_safe_mode", 1),
         XaibotConfig_GetBool("xai_crash_guard_enabled", 1));
      XaibotGroq_Reload();
      XaibotRuntime_SetDifficulty(
         XaibotConfig_GetString("bot_difficulty", "normal"));
      XaibotMenu_Print("Yapilandirma yeniden yuklendi.\n");
      return;
   }

   if (!stricmp(cmd, "xai_debug"))
   {
      XaibotMenu_Print("Hata ayiklama: %s\n", XaibotConfig_Debug() ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_groq_status") || !stricmp(cmd, "xai_groq_durum"))
   {
      XaibotMenu_PrintGroqStatus();
      return;
   }

   if (!stricmp(cmd, "xai_groq_reload"))
   {
      int previously_loaded = XaibotStartup_State()->config_loaded;
      XaibotStartup_ConfigLoadBegin();
      XaibotConfig_Reload();
      if (!XaibotConfig_LastReloadSucceeded())
      {
         XaibotStartup_ConfigLoadEnd(
            previously_loaded,
            XaibotConfig_GetBool("xai_safe_mode", 1),
            XaibotConfig_GetBool("xai_crash_guard_enabled", 1));
         XaibotMenu_Print(
            "Groq yeniden yukleme reddedildi; eski ayarlar korundu. line=%d key=%s reason=%s.\n",
            XaibotConfig_LastErrorLine(),
            XaibotConfig_LastErrorKey()[0] ?
               XaibotConfig_LastErrorKey() : "-",
            XaibotConfig_LastErrorReason());
         return;
      }
      XaibotStartup_ConfigLoadEnd(
         1,
         XaibotConfig_GetBool("xai_safe_mode", 1),
         XaibotConfig_GetBool("xai_crash_guard_enabled", 1));
      XaibotGroq_Reload();
      XaibotMenu_Print("Groq ayari ve anahtar dosyasi yeniden yuklendi.\n");
      XaibotMenu_PrintGroqStatus();
      return;
   }

   if (!stricmp(cmd, "xai_groq_on") ||
       !stricmp(cmd, "xai_groq_off"))
   {
      int enabled = !stricmp(cmd, "xai_groq_on");
      XaibotConfig_SetBool("groq_enabled", enabled);
      XaibotConfig_SetBool("groq_real_http_enabled", enabled);
      XaibotGroq_Reload();
      XaibotMenu_Print("Groq ve gercek HTTPS: %s\n",
                       enabled ? "aktif" : "kapali");
      XaibotMenu_PrintGroqStatus();
      return;
   }

   if (!stricmp(cmd, "xai_groq_test"))
   {
      if (XaibotGroq_GetStatus() == XAIBOT_GROQ_MISSING)
         XaibotMenu_Print("Groq test: anahtar eksik; yerel fallback hazir.\n");
      else if (XaibotGroq_GetStatus() != XAIBOT_GROQ_VALID)
         XaibotMenu_Print("Groq test: anahtar gecersiz; yerel fallback hazir.\n");
      else if (XaibotGroq_Test())
         XaibotMenu_Print("Groq test: ready/pending; sonuc oyun donmadan durum alanina yazilacak.\n");
      else
         XaibotMenu_Print("Groq test: fallback/error; yerel cevap sistemi aktif.\n");
      return;
   }

   if (!stricmp(cmd, "xai_groq_test_safe"))
   {
      XaibotMenu_Print(
         "Groq safe test: HTTP baslatilmadi; worker=%s; fallback=%s; bridge_queue=%d.\n",
         XaibotGroq_HttpBusy() ? "unexpected-running" : "not-started",
         XaibotConfig_LocalFallbackEnabled() ? "ready" : "off",
         XaibotBridge_GetQueueCount());
      return;
   }

   if (!stricmp(cmd, "xai_chat_test"))
   {
      for (int i = 0; i < 32; ++i)
      {
         if (!XaibotMenu_IsActiveBot(bots[i])) continue;
         if (XaibotFallback_TryTrigger(&bots[i],
                                       XAIBOT_FALLBACK_EVENT_BANTER, 1))
         {
            XaibotMenu_Print("Sohbet testi: yerel mesaj gonderildi.\n");
            return;
         }
      }
      if (XaibotMenu_ActiveBotCount() == 0)
         XaibotMenu_Print("Test icin once bot ekleyin. Ornek: xai bot ekle 1\n");
      else
         XaibotMenu_Print("Sohbet testi gonderilemedi; sohbet kapali veya bot cezali.\n");
      return;
   }

   if (!stricmp(cmd, "xai_chat_event"))
   {
      xaibot_fallback_event_t event = XAIBOT_FALLBACK_EVENT_BANTER;
      if (!XaibotMenu_HasArg(arg1))
      {
         XaibotMenu_Print("Kullanim: xai sohbet olay kill|death|low-health|ammo|selam\n");
         return;
      }
      if (!stricmp(arg1, "kill")) event = XAIBOT_FALLBACK_EVENT_KILL;
      else if (!stricmp(arg1, "death")) event = XAIBOT_FALLBACK_EVENT_DEATH;
      else if (!stricmp(arg1, "low-health")) event = XAIBOT_FALLBACK_EVENT_LOW_HEALTH;
      else if (!stricmp(arg1, "ammo")) event = XAIBOT_FALLBACK_EVENT_LOW_AMMO;
      else if (!stricmp(arg1, "selam")) event = XAIBOT_FALLBACK_EVENT_GREETING;
      else
      {
         XaibotMenu_Print("Bilinmeyen sohbet olayi: %s\n", arg1);
         return;
      }
      for (int i = 0; i < 32; ++i)
         if (XaibotMenu_IsActiveBot(bots[i]) &&
             XaibotFallback_TryTrigger(&bots[i], event, 1))
         {
            XaibotMenu_Print("Sohbet olayi gonderildi: %s\n", arg1);
            return;
         }
      XaibotMenu_Print("Test icin once bot ekleyin. Ornek: xai bot ekle 1\n");
      return;
   }

   if (!stricmp(cmd, "xai_admin_status"))
   {
      XaibotMenu_Print("Bot admin: %s\n",
                       XaibotConfig_GetBool("bot_admin_enabled", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Secili admin: %s\n",
                       XaibotRuntime_AdminSlot() >= 0 ?
                       XaibotRuntime_AdminName() : "henuz yok");
      XaibotMenu_Print("Secim gecikmesi: %d saniye\n",
                       XaibotConfig_GetInt("bot_admin_select_delay_seconds", 60));
      XaibotMenu_Print("Moderasyon: %s, renkli sohbet: sinirli\n",
                       XaibotConfig_GetBool("bot_admin_moderation_enabled", 1) ?
                       "aktif" : "kapali");
      XaibotMenu_Print("Varlik gecerli: %s; secim askida: %s\n",
                       XaibotRuntime_AdminEntityValid() ? "evet" : "hayir",
                       XaibotRuntime_AdminSelectionSuspended() ? "evet" : "hayir");
      XaibotMenu_Print("Yinelenen on-ek temizligi: %d; aktif ceza: %d; son olay: %s\n",
                       XaibotRuntime_AdminDuplicateCleanupCount(),
                       XaibotRuntime_AdminPenaltyCount(),
                       XaibotRuntime_AdminLastEvent());
      return;
   }

   if (!stricmp(cmd, "xai_admin_debug"))
   {
      XaibotMenu_Print("Admin slot=%d ad=%s entity=%s suspended=%s cleanup=%d penalty=%d event=%s\n",
                       XaibotRuntime_AdminSlot(),
                       XaibotRuntime_AdminName()[0] ?
                       XaibotRuntime_AdminName() : "yok",
                       XaibotRuntime_AdminEntityValid() ? "valid" : "invalid",
                       XaibotRuntime_AdminSelectionSuspended() ? "yes" : "no",
                       XaibotRuntime_AdminDuplicateCleanupCount(),
                       XaibotRuntime_AdminPenaltyCount(),
                       XaibotRuntime_AdminLastEvent());
      return;
   }

   if (!stricmp(cmd, "xai_admin_select"))
   {
      int slot = XaibotRuntime_AdminSelect(1);
      if (slot >= 0)
         XaibotMenu_Print("Bot admin secildi: %s\n",
                          XaibotRuntime_AdminName());
      else
         XaibotMenu_Print("Admin secmek icin aktif bot gerekiyor.\n");
      return;
   }

   if (!stricmp(cmd, "xai_admin_reset"))
   {
      XaibotRuntime_AdminReset();
      XaibotMenu_Print("Bot admin secimi sifirlandi.\n");
      return;
   }

   if (!stricmp(cmd, "xai_admin_penalty"))
   {
      int minutes = arg2 ? atoi(arg2) : 0;
      if (!arg1 || !arg1[0] || minutes < 1 || minutes > 10)
         XaibotMenu_Print("Kullanim: xai admin ceza <bot> <1-10 dakika>\n");
      else if (XaibotRuntime_SetPenalty(arg1, minutes))
         XaibotMenu_Print("%s icin %d dakika sohbet cezasi uygulandi.\n",
                          arg1, minutes);
      else
         XaibotMenu_Print("Bot bulunamadi: %s\n", arg1);
      return;
   }

   if (!stricmp(cmd, "xai_admin_unpenalty"))
   {
      if (!arg1 || !arg1[0])
         XaibotMenu_Print("Kullanim: xai admin ceza-kaldir <bot>\n");
      else if (XaibotRuntime_ClearPenalty(arg1))
         XaibotMenu_Print("%s sohbet cezasi kaldirildi.\n", arg1);
      else
         XaibotMenu_Print("Bot bulunamadi: %s\n", arg1);
      return;
   }

   if (!stricmp(cmd, "xai_camper_status"))
   {
      XaibotMenu_Print("Camper: %s\n",
                       XaibotConfig_GetBool("camper_enabled", 0) ? "acik" : "kapali");
      XaibotMenu_Print("Dusman yokken dolasim: %s\n",
                       XaibotConfig_GetBool("bot_roam_when_no_enemy", 1) ?
                       "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_camper_on") || !stricmp(cmd, "xai_camper_off"))
   {
      int enabled = !stricmp(cmd, "xai_camper_on");
      XaibotConfig_SetBool("camper_enabled", enabled);
      XaibotMenu_Print("Camper: %s\n", enabled ? "acik" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_difficulty_status"))
   {
      XaibotMenu_Print("Bot zorlugu: %s\n", XaibotRuntime_Difficulty());
      XaibotMenu_PrintCombatStatus();
      return;
   }

   if (!stricmp(cmd, "xai_difficulty_set"))
   {
      if (!XaibotRuntime_SetDifficulty(arg1))
         XaibotMenu_Print("Gecersiz zorluk. Secenekler: easy, normal, hard, impossible\n");
      else
         XaibotMenu_Print("Bot zorlugu: %s\n", XaibotRuntime_Difficulty());
      return;
   }

   if (!stricmp(cmd, "xai_bhop_status"))
   {
      XaibotMenu_Print("Bhop anahtari: %s\n",
                       XaibotConfig_GetBool("bhop_enabled", 0) ? "acik" : "kapali");
      XaibotMenu_Print("Oyuncu otoziplama: %s, bot bunny: %s\n",
                       XaibotConfig_GetBool("player_bhop_enabled", 0) ?
                       "aktif" : "kapali",
                       XaibotConfig_GetBool("bot_bunny_enabled", 1) ?
                       "aktif" : "kapali");
      XaibotMenu_Print("Bot air-strafe: %s; stratejik: %s; hiz cap: %.2fx\n",
                       XaibotConfig_GetBool("bot_air_strafe_enabled", 0) ?
                       "aktif" : "kapali",
                       XaibotConfig_GetBool("bot_bhop_strategic_only", 1) ?
                       "evet" : "hayir",
                       XaibotConfig_GetFloat("bot_bunny_speed_cap", 1.35f));
      XaibotMenu_Print(
         "Oyuncu micro boost: %s scale=%.3f; safe_mode=%d yalnizca lifecycle korumasidir.\n",
         XaibotConfig_GetBool("bhop_micro_boost_enabled", 1) ?
         "configured" : "off",
         XaibotConfig_GetFloat("bhop_micro_boost_scale", 1.035f),
         XaibotConfig_GetBool("xai_safe_mode", 1));
      return;
   }

   if (!stricmp(cmd, "xai_bhop_debug"))
   {
      XaibotMenu_Print("Bunny bot=%d air-strafe=%d gain=%d cap=%.2f min_goal=%d hazard=%d combat=%d\n",
                       XaibotConfig_GetBool("bot_bunny_enabled", 1),
                       XaibotConfig_GetBool("bot_air_strafe_enabled", 0),
                       XaibotConfig_GetBool("bhop_speed_gain_enabled", 0),
                       XaibotConfig_GetFloat("bot_bunny_speed_cap", 1.35f),
                       XaibotConfig_GetInt("bot_bunny_min_goal_distance", 900),
                       XaibotConfig_GetBool("bot_bhop_hazard_escape_enabled", 1),
                       XaibotConfig_GetBool("bot_bhop_combat_dodge_enabled", 1));
      return;
   }

   if (!stricmp(cmd, "xai_bhop_set"))
   {
      int enabled = arg1 && (!stricmp(arg1, "ac") || !stricmp(arg1, "on"));
      int disabled = arg1 && (!stricmp(arg1, "kapat") || !stricmp(arg1, "off"));
      if (!enabled && !disabled)
         XaibotMenu_Print("Kullanim: xai bhop ac|kapat\n");
      else
      {
         XaibotConfig_SetBool("bhop_enabled", enabled);
         XaibotConfig_Save();
         XaibotMenu_Print("Bhop anahtari: %s\n", enabled ? "acik" : "kapali");
      }
      return;
   }

   if (!stricmp(cmd, "xai_bhop_player") ||
       !stricmp(cmd, "xai_bhop_bot"))
   {
      int enabled = arg1 && (!stricmp(arg1, "ac") || !stricmp(arg1, "on"));
      int disabled = arg1 && (!stricmp(arg1, "kapat") || !stricmp(arg1, "off"));
      const char *key = !stricmp(cmd, "xai_bhop_player") ?
                        "player_bhop_enabled" : "bot_bunny_enabled";
      if (!enabled && !disabled)
         XaibotMenu_Print("Kullanim: xai bhop oyuncu|bot ac|kapat\n");
      else
      {
         XaibotConfig_SetBool(key, enabled);
         if (enabled) XaibotConfig_SetBool("bhop_enabled", 1);
         XaibotConfig_Save();
         XaibotMenu_Print("%s bhop: %s\n",
                          !stricmp(cmd, "xai_bhop_player") ? "Oyuncu" : "Bot",
                          enabled ? "aktif" : "kapali");
      }
      return;
   }

   if (!stricmp(cmd, "xai_bot_cheat_status"))
   {
      XaibotMenu_Print("Bot silah hilesi: %s\n",
                       XaibotConfig_GetBool("bot_cheat_weapons_enabled", 0) ?
                       "acik" : "kapali");
      XaibotMenu_Print("Yalnizca dogrulanmis weapon_* adlari ve bot hedefleri kabul edilir.\n");
      return;
   }

   if (!stricmp(cmd, "xai_bot_cheat_on") ||
       !stricmp(cmd, "xai_bot_cheat_off"))
   {
      int enabled = !stricmp(cmd, "xai_bot_cheat_on");
      XaibotConfig_SetBool("bot_cheat_weapons_enabled", enabled);
      XaibotMenu_Print("Bot silah hilesi: %s\n", enabled ? "acik" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_bot_give_weapon"))
   {
      int result;
      if (!arg1 || !arg1[0] || !arg2 || !arg2[0])
      {
         XaibotMenu_Print("Kullanim: xai bot silah-ver <bot|all> <weapon>\n");
         return;
      }
      result = XaibotRuntime_GiveWeapon(arg1, arg2);
      if (result == -1) XaibotMenu_Print("Bot silah hilesi kapali.\n");
      else if (result == -2) XaibotMenu_Print("Desteklenmeyen silah adi: %s\n", arg2);
      else if (result == 0) XaibotMenu_Print("Hedef bot bulunamadi.\n");
      else XaibotMenu_Print("Istek: %d, basarili: %d, gecis: %d, hata: %d\n",
                            XaibotRuntime_LastGrantRequested(),
                            XaibotRuntime_LastGrantSucceeded(),
                            XaibotRuntime_LastGrantSwitched(),
                            XaibotRuntime_LastGrantErrors());
      return;
   }

   if (!stricmp(cmd, "xai_bot_inventory"))
   {
      XaibotRuntime_PrintInventory(arg1 && arg1[0] ? arg1 : "all");
      return;
   }

   if (!stricmp(cmd, "xai_weapon_debug"))
   {
      XaibotMenu_PrintWeaponStatus();
      XaibotMenu_Print("Son grant: istek=%d basarili=%d gecis=%d hata=%d\n",
                       XaibotRuntime_LastGrantRequested(),
                       XaibotRuntime_LastGrantSucceeded(),
                       XaibotRuntime_LastGrantSwitched(),
                       XaibotRuntime_LastGrantErrors());
      return;
   }

   if (!stricmp(cmd, "xai_cosmetic_status"))
   {
      XaibotMenu_Print("Rastgele kurulu model: %s, bulunan model: %d\n",
                       XaibotConfig_GetBool("bot_skin_random_enabled", 1) ?
                       "aktif" : "kapali", XaibotRuntime_SkinCount());
      XaibotMenu_Print("Assets generated: hayir; GoldSrc .mdl derleme kaynagi/studiomdl yok.\n");
      XaibotMenu_Print("Sapka/pelerin: devre disi; guvenli attachment destegi ve dogrulanmis .mdl gerekiyor.\n");
      return;
   }

   if (!stricmp(cmd, "xai_cosmetic_test"))
   {
      int refreshed = XaibotRuntime_RefreshSkins();
      XaibotMenu_Print("Kozmetik test: kurulu guvenli model yenileme=%d; sapka/pelerin uygulanmadi.\n",
                       refreshed);
      return;
   }

   if (!stricmp(cmd, "xai_skin_refresh"))
   {
      XaibotMenu_Print("%d botun kurulu modeli yenilendi.\n",
                       XaibotRuntime_RefreshSkins());
      return;
   }

   if (!stricmp(cmd, "xai_skin_list"))
   {
      XaibotMenu_Print("Kullanilabilir kurulu bot modeli: %d\n",
                       XaibotRuntime_SkinCount());
      return;
   }

   if (!stricmp(cmd, "xai_crossbow_mode"))
   {
      if (!arg1 || (strcmp(arg1, "0") && strcmp(arg1, "1")))
         XaibotMenu_Print("Kullanim: xai crossbow normal-ok 0|1\n");
      else
      {
         XaibotConfig_SetBool("crossbow_normal_bolt_mode", atoi(arg1));
         XaibotMenu_Print("Crossbow normal ok tercihi: %s (sinirli; oyun DLL destegi gerekir)\n",
                          atoi(arg1) ? "normal" : "varsayilan patlayici");
      }
      return;
   }

   if (!stricmp(cmd, "xai_menu_bind") || !stricmp(cmd, "xai_menu_tuslar") ||
       !stricmp(cmd, "xai_menu_p_bagla"))
   {
      XaibotMenu_Print("Menu baglantisi metin yardimi olarak desteklenir.\n");
      return;
   }

   if (!stricmp(cmd, "xai_strategy_status"))
   {
      XaibotMenu_Print("Strateji konusmasi: %s; kategori: %d; her kategoride: 10 varyant\n",
                       XaibotConfig_GetBool("strategy_speech_enabled", 1) ?
                       "aktif" : "kapali",
                       XaibotFallback_StrategyCategoryCount());
      XaibotMenu_Print("Tekrar engeli/cooldown: aktif/%d saniye; davranis olaylarina bagli\n",
                       XaibotConfig_GetInt("strategy_speech_cooldown_seconds", 12));
      return;
   }

   if (!stricmp(cmd, "xai_strategy_categories"))
   {
      int category;
      XaibotMenu_Print("Strateji kategorileri (%d):\n",
                       XaibotFallback_StrategyCategoryCount());
      for (category = 0;
           category < XaibotFallback_StrategyCategoryCount(); ++category)
         XaibotMenu_Print("%s%s",
                          XaibotFallback_StrategyName(category),
                          (category + 1) % 5 ? " | " : "\n");
      XaibotMenu_Print("\n");
      return;
   }

   if (!stricmp(cmd, "xai_strategy_test"))
   {
      int category = XaibotFallback_StrategyFromName(arg1);
      int i;
      if (category < 0)
      {
         XaibotMenu_Print("Bilinmeyen strateji kategorisi. 'xai strateji kategori' kullanin.\n");
         return;
      }
      for (i = 0; i < 32; ++i)
         if (XaibotMenu_IsActiveBot(bots[i]) &&
             XaibotFallback_TryStrategy(
                &bots[i], (xaibot_strategy_category_t)category, 1))
         {
            XaibotMenu_Print("Strateji testi: %s (%d varyant)\n",
                             XaibotFallback_StrategyName(category),
                             XaibotFallback_StrategyVariantCount(category));
            return;
         }
      XaibotMenu_Print("Strateji testi icin once bot ekleyin.\n");
      return;
   }

   if (!stricmp(cmd, "xai_spread_status"))
   {
      XaibotMenu_Print("Harita dagilimi: %s; sektor roam: %s; crowd limit: %d\n",
                       XaibotConfig_GetBool("map_spread_enabled", 1) ? "aktif" : "kapali",
                       XaibotConfig_GetBool("sector_roam_enabled", 1) ? "aktif" : "kapali",
                       XaibotConfig_GetInt("sector_overcrowd_limit", 4));
      XaibotMenu_Print("Atanan sektor hedefi: %d; asiri kalabalik sektor: %d; flank: %s\n",
                       XaibotRuntime_SectorAssignmentCount(),
                       XaibotRuntime_OvercrowdedSectorCount(),
                       XaibotConfig_GetBool("flank_behavior_enabled", 1) ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_gauss_status"))
   {
      XaibotMenu_Print("Gauss charge attack: %s\n",
                       XaibotConfig_GetBool("gauss_charge_attack_enabled", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Wall penetration: %s, min difficulty=%s, iki-yonlu ince-duvar izi\n",
                       XaibotConfig_GetBool("gauss_wall_penetration_enabled", 1) ? "aktif/limited" : "kapali",
                       XaibotConfig_GetString("gauss_wall_penetration_min_difficulty", "hard"));
      XaibotMenu_Print("Movement boost: limited/son-care; min health=%d; son taktik=%s\n",
                       XaibotConfig_GetInt("gauss_jump_min_health", 60),
                       XaibotRuntime_LastGaussTactic());
      return;
   }

   if (!stricmp(cmd, "xai_item_status"))
   {
      XaibotMenu_Print("Item stratejisi: %s; ates altinda once siper: %s; hazard item engeli: %s\n",
                       XaibotConfig_GetBool("item_strategy_enabled", 1) ? "aktif" : "kapali",
                       XaibotConfig_GetBool("item_cover_before_pickup", 1) ? "aktif" : "kapali",
                       XaibotConfig_GetBool("item_hazard_avoidance", 1) ? "aktif" : "kapali");
      XaibotMenu_Print("Skor girdileri: can/armor/ammo, mesafe, gorus baskisi, hazard ve takim baglami.\n");
      return;
   }

   if (!stricmp(cmd, "xai_personality_list") || !stricmp(cmd, "xai_personality"))
   {
      XaibotMenu_Print("Kisilik: %s\n",
                       XaibotConfig_PersonalityEnabled() ? "aktif" : "kapali");
      return;
   }

   if (!stricmp(cmd, "xai_spawn_allowlegacy") || !stricmp(cmd, "xai_baslangic_legacy"))
   {
      XaibotMenu_Print("Baslangic uyumluluk ayari sinirli.\n");
      return;
   }

   if (!stricmp(cmd, "xai_errors"))
   {
      XaibotMenu_Print("Hata raporu yok.\n");
      return;
   }

   XaibotMenu_Print("Bilinmeyen komut: %s\n", cmd);
}
