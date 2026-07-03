//
// XAI Bot Engine - be more human!
//
// commands.cpp
//

#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>
#include <entity_state.h>
#include <pm_defs.h>
#include <time.h>

#include "bot.h"
#include "bot_func.h"
#include "waypoint.h"
#include "bot_skill.h"
#include "bot_weapons.h"

#include "bot_query_hook.h"
#include "bot_trace.h"
#include "xaibot_menu.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_config.h"
#include "xaibot_runtime.h"
#include "xaibot_startup.h"
#include "xai_core_utils.h"
#include "xai_goldsrc_menu.h"

extern char g_argv[1024*3];
extern char g_arg1[1024];
extern char g_arg2[1024];
extern char g_arg3[1024];
extern qboolean g_waypoint_on;
extern qboolean g_auto_waypoint;
extern qboolean g_path_waypoint;
extern qboolean g_path_waypoint_enable;
extern qboolean g_waypoint_updated;
extern int num_waypoints;  // number of waypoints currently in use
extern WAYPOINT waypoints[MAX_WAYPOINTS];
extern float wp_display_time[MAX_WAYPOINTS];
extern bot_t bots[32];
extern qboolean b_observer_mode;
extern qboolean b_botdontshoot;
extern qboolean g_in_intermission;
extern BOOL wp_matrix_save_on_mapend;

extern int team_balancetype;
extern char *team_blockedlist;

extern float bot_check_time;
extern float bot_cfg_pause_time;
extern int randomize_bots_on_mapchange;
extern float bot_think_spf;
extern int min_bots;
extern int max_bots;
extern FILE *bot_cfg_fp;
extern int bot_cfg_linenumber;
extern int submod_id;
extern int debug_minmax;

extern int default_bot_skill;
extern int bot_add_level_tag;
extern int bot_chat_percent;
extern int bot_taunt_percent;
extern int bot_whine_percent;
extern int bot_endgame_percent;
extern int bot_logo_percent;
extern int bot_chat_tag_percent;
extern int bot_chat_drop_percent;
extern int bot_chat_swap_percent;
extern int bot_chat_lower_percent;
extern qboolean b_random_color;
extern int bot_shoot_breakables;
extern qboolean bot_join_after_player;
extern edict_t *listenserver_edict;

qboolean isFakeClientCommand = FALSE;
int fake_arg_count;

int bot_conntimes = 0;
int cfg_bot_record_size = 0;
cfg_bot_record_t * cfg_bot_record;

#define CFGCMD_TYPE 1
#define SRVCMD_TYPE 2
#define CLICMD_TYPE 3

#define PRINTFUNC_INFO 1
#define PRINTFUNC_ERROR 2

typedef void (*printfunc_t)(int printtype, void *arg, char *msg);

static int g_pending_bot_spawns = 0;
static float g_next_pending_bot_spawn = 0.0f;
static char g_bot_add_error[128] = "not-attempted";
static qboolean ProcessXaibotSubcommand(const char *arg1, const char *arg2,
                                        const char *arg3,
                                        const char *arg4);

static int TokenListContains(const char *list, const char *value)
{
   const char *p = list;
   size_t value_length;
   if (!list || !value || !value[0]) return 0;
   value_length = strlen(value);
   while (*p)
   {
      const char *start;
      size_t length;
      while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';') ++p;
      start = p;
      while (*p && *p != ' ' && *p != '\t' && *p != ',' && *p != ';') ++p;
      length = (size_t)(p - start);
      if (length == value_length &&
          !strnicmp(start, value, length))
         return 1;
   }
   return 0;
}

int XaiParseStrictChatPrefix(const char *text, int *prefix_length)
{
   return XaiCore_StrictChatPrefix(text, prefix_length);
}

static int XaiTokenize(const char *text, char tokens[][128], int max_tokens)
{
   int count = 0;
   const char *p = text;
   while (p && *p && count < max_tokens)
   {
      int quoted = 0;
      int length = 0;
      while (*p && isspace((unsigned char)*p)) ++p;
      if (!*p) break;
      if (*p == '"')
      {
         quoted = 1;
         ++p;
      }
      while (*p && length < 127)
      {
         if ((quoted && *p == '"') ||
             (!quoted && isspace((unsigned char)*p)))
            break;
         if ((unsigned char)*p >= 32 && *p != ';')
            tokens[count][length++] = *p;
         ++p;
      }
      tokens[count][length] = '\0';
      if (quoted && *p == '"') ++p;
      if (tokens[count][0]) ++count;
      while (*p && !quoted && !isspace((unsigned char)*p)) ++p;
   }
   return count;
}

static void XaiRoutePrint(edict_t *player, const char *message)
{
   if (player && g_engfuncs.pfnClientPrintf)
      (*g_engfuncs.pfnClientPrintf)(player, print_console, message);
   else
      UTIL_ConsolePrintf("%s", message);
}

static const char *XaiCommandSourceName(int source)
{
   switch (source)
   {
      case XAI_COMMAND_CLIENT_CONSOLE: return "client-console";
      case XAI_COMMAND_CHAT: return "chat";
      case XAI_COMMAND_TEAM_CHAT: return "team-chat";
      case XAI_COMMAND_MENU: return "menu";
      case XAI_COMMAND_BIND: return "bind";
      case XAI_COMMAND_LISTEN_SERVER_CONSOLE:
         return "listen-server-console";
      default: return "server-console";
   }
}

static void XaiNormalizeCommandTokens(int *argc, char tokens[][128])
{
   if (!argc || *argc < 1) return;
   if (!stricmp(tokens[0], "assistant"))
   {
      safe_strcopy(tokens[0], sizeof(tokens[0]), "groq");
      if (*argc >= 2 && !stricmp(tokens[1], "triggers"))
      {
         safe_strcopy(tokens[1], sizeof(tokens[1]), "trigger");
         safe_strcopy(tokens[2], sizeof(tokens[2]), "list");
         if (*argc < 3) *argc = 3;
      }
      else if (*argc >= 2 && !stricmp(tokens[1], "debug"))
         safe_strcopy(tokens[1], sizeof(tokens[1]), "status");
   }
   if (!stricmp(tokens[0], "magaza"))
      safe_strcopy(tokens[0], sizeof(tokens[0]), "shop");
   if (!stricmp(tokens[0], "auth"))
      safe_strcopy(tokens[0], sizeof(tokens[0]), "account");
   if (!stricmp(tokens[0], "cekirdek-yeniden-yukle") ||
       !stricmp(tokens[0], "core-reload"))
   {
      safe_strcopy(tokens[0], sizeof(tokens[0]), "cekirdek");
      if (*argc < 8)
      {
         for (int i = *argc; i > 1; --i)
            safe_strcopy(tokens[i], sizeof(tokens[i]), tokens[i - 1]);
         ++*argc;
      }
      safe_strcopy(tokens[1], sizeof(tokens[1]), "yeniden-yukle");
   }
}

static int HandleXaiClientCommand(edict_t *player, int source, int argc,
                                  char tokens[][128])
{
   const char *command;
   const char *arg1;
   const char *arg2;
   const char *arg3;
   const char *runtime_argv[8];
   xai_command_context_t context;
   int required_permission = XAI_PERMISSION_HIDDEN;
   int command_visible = 0;
   int i;
   XaiNormalizeCommandTokens(&argc, tokens);
   command = argc > 0 ? tokens[0] : NULL;
   arg1 = argc > 1 ? tokens[1] : NULL;
   arg2 = argc > 2 ? tokens[2] : NULL;
   arg3 = argc > 3 ? tokens[3] : NULL;
   XaibotRuntime_ResolveCommandContext(player, source, &context);
   if (player && !XaibotRuntime_AllowClientTraffic(player, 0))
   {
      XaiRoutePrint(player,
         "XAI: Komut hiz siniri; biraz bekleyin.\n");
      return 1;
   }
   if (!XaiCore_CommandPolicy(command, arg1, &required_permission,
                              &command_visible))
   {
      XaiRoutePrint(player,
         "XAI: Bilinmeyen veya gizli komut.\n");
      return 1;
   }
   if (!XaiCore_RoleAllows(context.role_id, required_permission))
   {
      char message[192];
      safevoid_snprintf(message, sizeof(message),
         command_visible ?
            "XAI: Yetki reddedildi; mevcut=%s gerekli=%s.\n" :
            "XAI: Yetki reddedildi; rol=%s gerekli=%s.\n",
         context.role, XaiCore_PermissionName(required_permission));
      XaiRoutePrint(player, message);
      return 1;
   }
   if (command &&
       (!stricmp(command, "router") ||
        !stricmp(command, "kimlik") ||
        !stricmp(command, "yetki")) &&
       arg1 && !stricmp(arg1, "debug"))
   {
      char message[384];
      safevoid_snprintf(message, sizeof(message),
         "XAI Router: source=%s slot=%d account=%u session=%llu role=%s role_level=%d human=%d bot=%d human_admin=%d team=%s lang=%s.\n",
         XaiCommandSourceName(source),
         player ? ENTINDEX(player) : 0,
         context.account_id, context.session_id, context.role,
         context.role_level, context.is_human, context.is_bot,
         context.human_admin, context.team, context.language);
      XaiRoutePrint(player, message);
      return 1;
   }
   if (command &&
       (!stricmp(command, "yetki") ||
        !stricmp(command, "permission")) && arg1)
   {
      if (!stricmp(arg1, "liste") || !stricmp(arg1, "list"))
      {
         XaiRoutePrint(player,
            "XAI Yetki: public=durum/yardim/hesap/menu; registered=shop/dm/arkadas; moderator=mute/warn; human_admin=bot/config/bg; server_console=coin ver/al; tanimsiz=gizli-reddet.\n");
         return 1;
      }
      if (!stricmp(arg1, "test"))
      {
         int tested_permission = XAI_PERMISSION_HIDDEN;
         int tested_visible = 0;
         char message[192];
         int declared = arg2 &&
            XaiCore_CommandPolicy(arg2, arg3, &tested_permission,
                                  &tested_visible);
         if (!declared ||
             (!tested_visible &&
              !XaiCore_RoleAllows(context.role_id, tested_permission)))
         {
            XaiRoutePrint(player,
               "XAI Yetki Test: gizli veya tanimsiz; sonuc=reddedildi.\n");
            return 1;
         }
         safevoid_snprintf(message, sizeof(message),
            "XAI Yetki Test: rol=%s gerekli=%s sonuc=%s.\n",
            context.role, XaiCore_PermissionName(tested_permission),
            XaiCore_RoleAllows(context.role_id, tested_permission) ?
               "izinli" : "reddedildi");
         XaiRoutePrint(player, message);
         return 1;
      }
   }
   if (command &&
       (!stricmp(command, "tuslari") ||
        !stricmp(command, "keys")) && arg1)
   {
      int slot = player ? ENTINDEX(player) - 1 : -1;
      if (slot < 0 || slot >= 32 || context.is_bot)
      {
         XaiRoutePrint(player,
            "XAI: Tus baglari yalnizca insan istemcisinden uygulanir.\n");
         return 1;
      }
      if (!stricmp(arg1, "yukle") || !stricmp(arg1, "install"))
      {
         if (g_engfuncs.pfnClientCommand)
         {
            CLIENT_COMMAND(player, "bind p \"xai menu\"\n");
            CLIENT_COMMAND(player, "bind m \"xai shop\"\n");
         }
         XaiRoutePrint(player,
            "XAI: Yalnizca P/M baglari istendi. Istemci reddederse konsola yazin:\nbind p \"xai menu\"\nbind m \"xai shop\"\n");
         return 1;
      }
      if (!stricmp(arg1, "durum") || !stricmp(arg1, "status"))
      {
         XaiRoutePrint(player,
            "XAI Tuslari: P=\"xai menu\", M=\"xai shop\"; baska otomatik bind yok.\n");
         return 1;
      }
   }
   if (command && !stricmp(command, "menu") && player &&
       arg1 && !stricmp(arg1, "debug"))
   {
      char debug[256];
      if (XaiGoldsrcMenu_Debug(player, debug, sizeof(debug)))
      {
         char message[320];
         safevoid_snprintf(message, sizeof(message),
                           "XAI Menu Debug: %s.\n", debug);
         XaiRoutePrint(player, message);
      }
      else
         XaiRoutePrint(player,
            "XAI Menu Debug: menu state unavailable.\n");
      return 1;
   }
   if (command && !stricmp(command, "menu") && player &&
       (!arg1 || !arg1[0] || !stricmp(arg1, "main") ||
        !stricmp(arg1, "ana") || !stricmp(arg1, "profile") ||
        !stricmp(arg1, "profil") || !stricmp(arg1, "admin") ||
        !stricmp(arg1, "moderator") || !stricmp(arg1, "bots") ||
        !stricmp(arg1, "extra") || !stricmp(arg1, "hud") ||
        !stricmp(arg1, "bg") || !stricmp(arg1, "assistant") ||
        !stricmp(arg1, "settings")))
   {
      const char *page = !arg1 || !arg1[0] ||
                         !stricmp(arg1, "ana") ? "main" :
                         !stricmp(arg1, "profil") ? "profile" : arg1;
      if (!XaiGoldsrcMenu_Open(
             player, page, context.role_level, context.human_admin,
             !stricmp(context.language, "en")))
         XaiRoutePrint(player,
            "XAI: Bu menu rolunuz veya istemci turunuz icin kullanilamaz.\n");
      return 1;
   }
   if (command && !stricmp(command, "shop") && player &&
       (!arg1 || !arg1[0] || !stricmp(arg1, "menu") ||
        !stricmp(arg1, "normal")))
   {
      XaiGoldsrcMenu_Open(player, "shop", context.role_level,
                          context.human_admin,
                          !stricmp(context.language, "en"));
      return 1;
   }
   if (command &&
       (!stricmp(command, "cekirdek") ||
        !stricmp(command, "core")) && arg1 &&
       (!stricmp(arg1, "yeniden-yukle") ||
        !stricmp(arg1, "reload")))
   {
      XaibotMenu_SetOutputClient(player);
      XaibotMenu_SetOutputPrivilege(context.human_admin);
      XaibotMenu_Execute("xai_reload", NULL, NULL);
      XaibotMenu_SetOutputPrivilege(1);
      XaibotMenu_SetOutputClient(NULL);
      return 1;
   }
   if (command && (!stricmp(command, "takim") ||
                   !stricmp(command, "team")) &&
       arg1 && (!stricmp(arg1, "menu") ||
                !stricmp(arg1, "degistir") ||
                !stricmp(arg1, "change")))
   {
      const char *team_list = CVAR_GET_STRING("mp_teamlist");
      if (!stricmp(arg1, "menu") || !arg2 || !arg2[0])
      {
         char message[256];
         safevoid_snprintf(message, sizeof(message),
            "XAI Takim Menusu: mevcut takimlar [%s]. Degistir: xai takim degistir <takim>\n",
            team_list && team_list[0] ? team_list :
            "mp_teamlist bos / FFA");
         XaiRoutePrint(player, message);
         return 1;
      }
      if (!TokenListContains(team_list, arg2))
      {
         XaiRoutePrint(player,
            "XAI: Takim mp_teamlist icinde bulunamadi.\n");
         return 1;
      }
      if (player)
      {
         char *info = GET_INFOKEYBUFFER(player);
         SET_CLIENT_KEYVALUE(ENTINDEX(player), info, "model",
                             const_cast<char *>(arg2));
         XaiRoutePrint(player,
            "XAI: Takim/model degisikligi uygulandi.\n");
      }
      return 1;
   }
   for (i = 0; i < argc && i < 8; ++i)
      runtime_argv[i] = tokens[i];
   if (XaibotRuntime_EnterpriseCommand(
          player, argc, runtime_argv))
      return 1;
   XaibotMenu_SetOutputClient(player);
   XaibotMenu_SetOutputPrivilege(context.human_admin);
   if (!ProcessXaibotSubcommand(command, arg1, arg2, arg3))
      XaiRoutePrint(player, "XAI: Bilinmeyen veya gizli komut.\n");
   XaibotMenu_SetOutputPrivilege(1);
   XaibotMenu_SetOutputClient(NULL);
   return 1;
}

static int HandleXaiChatCommand(edict_t *player, const char *raw_text,
                                int source)
{
   char text[512];
   char tokens[8][128];
   int prefix_length;
   int argc;
   size_t length;
   if (!raw_text) return 0;
   safe_strcopy(text, sizeof(text), raw_text);
   length = strlen(text);
   if (length >= 2 && text[0] == '"' && text[length - 1] == '"')
   {
      memmove(text, text + 1, length - 2);
      text[length - 2] = '\0';
   }
   if (!XaiParseStrictChatPrefix(text, &prefix_length))
      return 0;
   argc = XaiTokenize(text + prefix_length, tokens, 8);
   return HandleXaiClientCommand(player, source, argc, tokens);
}

static int BotAvailableSlots(void)
{
   int clients = UTIL_GetClientCount();
   int reserve = XaibotConfig_GetInt("xai_bot_reserve_human_slots", 2);
   int max_clients = gpGlobals ? gpGlobals->maxClients : 0;
   if (reserve < 0) reserve = 0;
   return XaiCore_BotAvailableSlots(
      max_clients, clients, max_bots, reserve,
      XaibotConfig_GetBool(
         "xai_bot_reserve_applies_to_spawn_queue", 1));
}

int BotReservedHumanSlots(void)
{
   int reserve = XaibotConfig_GetInt("xai_bot_reserve_human_slots", 2);
   if (reserve < 0) reserve = 0;
   if (gpGlobals && reserve > gpGlobals->maxClients)
      reserve = gpGlobals->maxClients;
   return reserve;
}

int BotCapacityWithReserve(void)
{
   int capacity = gpGlobals ?
      gpGlobals->maxClients - BotReservedHumanSlots() : 0;
   if (capacity < 0) capacity = 0;
   return capacity;
}

void BotEnforceHumanReserve(void)
{
   int free_slots;
   int reserve;
   int i;
   if (!gpGlobals ||
       !XaibotConfig_GetBool("xai_bot_auto_kick_for_humans", 1))
      return;
   reserve = BotReservedHumanSlots();
   free_slots = gpGlobals->maxClients - UTIL_GetClientCount();
   if (free_slots >= reserve) return;

   /*
    * Remove at most one fake client per frame.  This cannot target a human,
    * and bounded removal avoids a disconnect burst on a busy public server.
    */
   for (i = 31; i >= 0; --i)
   {
      if (!bots[i].is_used || !bots[i].pEdict ||
          bots[i].pEdict->free ||
          !(bots[i].pEdict->v.flags & FL_FAKECLIENT))
         continue;
      BotKick(bots[i]);
      break;
   }
}

static int BotAddImmediate(int count)
{
   int added = 0;
   for (int i = 0; i < count; i++)
   {
      if (BotAvailableSlots() <= 0) break;
      int before = UTIL_GetBotCount();
      int cfg_bot_index = AddToCfgBotRecord(NULL, NULL, default_bot_skill, -1, -1);
      BotCreate(NULL, NULL, default_bot_skill, -1, -1, cfg_bot_index);
      int created = UTIL_GetBotCount() - before;
      if (created <= 0)
      {
         safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error),
                      BotLastCreateError());
         break;
      }
      added += created;
   }
   return added;
}

int BotAdd(int count)
{
   int available;
   int batch;
   int added;
   const xaibot_startup_state_t *startup = XaibotStartup_State();
   safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error), "none");
   if (count <= 0)
   {
      safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error),
                   "invalid-count");
      return 0;
   }
   if (!XaibotConfig_GetBool("xai_enabled", 1))
   {
      safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error),
                   "bot-engine-disabled");
      return 0;
   }
   if (!XaibotConfig_GetBool("manual_bot_control", 1))
   {
      safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error),
                   "manual-bot-control-disabled");
      return 0;
   }
   if (!XaibotStartup_RuntimeReady())
   {
      const char *reason = !startup->plugin_attached ? "bot-engine-not-loaded" :
         !startup->config_loaded ? "config-not-loaded" :
         !startup->map_active ? "map-not-active" :
         !startup->first_frame_seen ? "engine-first-frame-pending" :
         !startup->runtime_initialized ? "engine-not-ready" :
         startup->shutting_down ? "map-shutting-down" :
         "engine-not-ready";
      safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error), reason);
      return 0;
   }
   available = BotAvailableSlots();
   if (available <= 0)
   {
      safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error),
                   "no-free-slot");
      return 0;
   }
   if (count > available) count = available;
   batch = XaibotConfig_GetBool("bot_mass_spawn_safe_mode", 1) ?
           XaibotConfig_GetInt("bot_spawn_batch_limit", 8) : count;
   if (batch < 1) batch = 1;
   if (batch > count) batch = count;

   added = BotAddImmediate(batch);
   if (added == batch && count > added)
   {
      g_pending_bot_spawns += count - added;
      if (g_pending_bot_spawns > BotAvailableSlots())
         g_pending_bot_spawns = BotAvailableSlots();
      g_next_pending_bot_spawn = gpGlobals->time +
         XaibotConfig_GetFloat("bot_spawn_delay_seconds", 2.0f);
   }

   bot_check_time = gpGlobals->time + 1.0;
   if (added <= 0 && !stricmp(g_bot_add_error, "none"))
      safe_strcopy(g_bot_add_error, sizeof(g_bot_add_error),
                   "fakeclient-creation-failed");
   return added;
}

const char *BotLastAddError(void)
{
   return g_bot_add_error;
}

int BotPendingSpawnCount(void)
{
   return g_pending_bot_spawns;
}

void BotClearSpawnQueue(void)
{
   g_pending_bot_spawns = 0;
   g_next_pending_bot_spawn = 0.0f;
}

void BotProcessSpawnQueue(void)
{
   int batch;
   int added;
   if (g_pending_bot_spawns <= 0 || !gpGlobals ||
       gpGlobals->time < g_next_pending_bot_spawn)
      return;
   if (BotAvailableSlots() <= 0)
   {
      g_pending_bot_spawns = 0;
      return;
   }
   if (g_pending_bot_spawns > BotAvailableSlots())
      g_pending_bot_spawns = BotAvailableSlots();
   batch = XaibotConfig_GetInt("bot_spawn_batch_limit", 8);
   if (batch < 1) batch = 1;
   if (batch > g_pending_bot_spawns) batch = g_pending_bot_spawns;
   added = BotAddImmediate(batch);
   g_pending_bot_spawns -= added;
   if (added <= 0 || g_pending_bot_spawns < 0)
      g_pending_bot_spawns = 0;
   g_next_pending_bot_spawn = gpGlobals->time +
      XaibotConfig_GetFloat("bot_spawn_delay_seconds", 2.0f);
}

static qboolean check_and_set_int(const char *name, int *value,
   const char *arg2, const char *arg3,
   const char *label, char *msg, size_t msgsize,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg2 != NULL) && (*arg2 != 0) && !FStrEq(arg2, name))
      return FALSE;
   if ((arg3 != NULL) && (*arg3 != 0)) {
      int temp = atoi(arg3);
      *value = temp;
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%i'.\n", name, label, "now ", temp);
   } else {
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%i'.\n", name, label, "", *value);
   }
   printfunc(PRINTFUNC_INFO, pfarg, msg);
   return TRUE;
}

static qboolean check_and_set_qboolean(const char *name, qboolean *value,
   const char *arg2, const char *arg3,
   const char *label, char *msg, size_t msgsize,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg2 != NULL) && (*arg2 != 0) && !FStrEq(arg2, name))
      return FALSE;
   if ((arg3 != NULL) && (*arg3 != 0)) {
      qboolean temp;
      if(!stricmp(arg3, "on") || !stricmp(arg3, "true"))
         temp = TRUE;
      else if(!stricmp(arg3, "off") || !stricmp(arg3, "false"))
         temp = FALSE;
      else
         temp = atoi(arg3) ? TRUE : FALSE;
      *value = temp;
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%s'.\n", name, label, "now ", temp ? "on" : "off");
   } else {
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%s'.\n", name, label, "", *value ? "on" : "off");
   }
   printfunc(PRINTFUNC_INFO, pfarg, msg);
   return TRUE;
}

static qboolean check_and_set_float(const char *name, float *value,
   const char *arg2, const char *arg3,
   const char *label, char *msg, size_t msgsize,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg2 != NULL) && (*arg2 != 0) && !FStrEq(arg2, name))
      return FALSE;
   if ((arg3 != NULL) && (*arg3 != 0)) {
      float temp = atof(arg3);
      *value = temp;
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%.4f'.\n", name, label, "now ", temp);
   } else {
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%.4f'.\n", name, label, "", *value);
   }
   printfunc(PRINTFUNC_INFO, pfarg, msg);
   return TRUE;
}

static qboolean check_and_set_float100(const char *name, float *value,
   const char *arg2, const char *arg3,
   const char *label, char *msg, size_t msgsize,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg2 != NULL) && (*arg2 != 0) && !FStrEq(arg2, name))
      return FALSE;
   if ((arg3 != NULL) && (*arg3 != 0)) {
      float temp = atof(arg3)/100;
      *value = temp;
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%.0f'.\n", name, label, "now ", temp*100);
   } else {
      safevoid_snprintf(msg, msgsize, "'%s' for %s is %s'%.0f'.\n", name, label, "", (*value)*100);
   }
   printfunc(PRINTFUNC_INFO, pfarg, msg);
   return TRUE;
}

static void set_bool_toggle(int *value, const char *arg1,
   char *enabled_msg, char *disabled_msg,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg1 != NULL) && (*arg1 != 0))
      *value = atoi(arg1) ? TRUE : FALSE;
   printfunc(PRINTFUNC_INFO, pfarg, *value ? enabled_msg : disabled_msg);
}

static void set_percent_value(const char *name, int *value, const char *arg1,
   char *msg, size_t msgsize,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg1 != NULL) && (*arg1 != 0))
   {
      int temp = atoi(arg1);

      if ((temp < 0) || (temp > 100))
      {
         safevoid_snprintf(msg, msgsize, "invalid %s value!\n", name);
         printfunc(PRINTFUNC_ERROR, pfarg, msg);
      }
      else
         *value = temp;
   }

   safevoid_snprintf(msg, msgsize, "%s is %d\n", name, *value);
   printfunc(PRINTFUNC_INFO, pfarg, msg);
}

static void set_onoff_value(const char *name, int *value, const char *arg1,
   char *msg, size_t msgsize,
   const printfunc_t printfunc, void *pfarg)
{
   if ((arg1 != NULL) && (*arg1 != 0))
      *value = !!atoi(arg1);
   safevoid_snprintf(msg, msgsize, "%s is %s\n", name, (*value ? "on" : "off"));
   printfunc(PRINTFUNC_INFO, pfarg, msg);
}


//
const cfg_bot_record_t * GetUnusedCfgBotRecord(void)
{
   if(cfg_bot_record_size <= 0)
      return (const cfg_bot_record_t *)NULL;

   //
   int *record_indexes = (int *)malloc(cfg_bot_record_size * sizeof(int));
   if(!record_indexes)
      return (const cfg_bot_record_t *)NULL;
   int num_records = 0;

   record_indexes[0] = 0;

   // collect unused records
   for(int cfgindex = 0; cfgindex < cfg_bot_record_size; cfgindex++)
   {
      int used = 0;

      for(int index = 0; index < 32; index++)
      {
         if(bots[index].is_used)
         {
            if(bots[index].cfg_bot_index == cfgindex)
            {
               used = 1;
               break;
            }
         }
      }

      if(used)
         continue;

      record_indexes[num_records++] = cfgindex;
   }

   if(num_records <= 0)
   {
      free(record_indexes);
      return (const cfg_bot_record_t *)NULL;
   }

   // random pick one of unused records
   int pick = RANDOM_LONG2(0, num_records-1);

   //
   const cfg_bot_record_t *result = &cfg_bot_record[record_indexes[pick]];
   free(record_indexes);
   return(result);
}

//
void FreeCfgBotRecord(void)
{
   if(cfg_bot_record_size > 0 && cfg_bot_record_size)
   {
      for(int i = 0; i < cfg_bot_record_size; i++)
      {
         if(cfg_bot_record[i].name)
            free(cfg_bot_record[i].name);
         if(cfg_bot_record[i].skin)
            free(cfg_bot_record[i].skin);
      }

      free(cfg_bot_record);
   }

   cfg_bot_record = NULL;
   cfg_bot_record_size = 0;
}

//
int AddToCfgBotRecord(const char *skin, const char *name, int skill, int top_color, int bottom_color)
{
   int index = cfg_bot_record_size;

   cfg_bot_record_t *tmp = (cfg_bot_record_t*)realloc(cfg_bot_record, sizeof(cfg_bot_record_t) * (cfg_bot_record_size + 1));
   if (!tmp)
      return -1;
   cfg_bot_record = tmp;
   cfg_bot_record_size++;

   cfg_bot_record[index].index = index;
   cfg_bot_record[index].skin = (skin) ? strdup(skin) : NULL;
   cfg_bot_record[index].name = (name) ? strdup(name) : NULL;
   cfg_bot_record[index].skill = skill;
   cfg_bot_record[index].top_color = top_color;
   cfg_bot_record[index].bottom_color = bottom_color;

   return(index);
}

//
static void UTIL_PrintBotInfo(const printfunc_t printfunc, void * arg)
{
   //print out bot info
   char msg[80];
   int bot_index, count = 0;

   for (bot_index = 0; bot_index < gpGlobals->maxClients; bot_index++)
   {
      if (bots[bot_index].is_used) {
         count++;
         safevoid_snprintf(msg, sizeof(msg), "Bot #%d\n", count);
         printfunc(PRINTFUNC_INFO, arg, msg);
         safevoid_snprintf(msg, sizeof(msg), " name: %s\n", bots[bot_index].name);
         printfunc(PRINTFUNC_INFO, arg, msg);
         safevoid_snprintf(msg, sizeof(msg), " skin: %s\n", bots[bot_index].skin);
         printfunc(PRINTFUNC_INFO, arg, msg);
         safevoid_snprintf(msg, sizeof(msg), " skill: %d\n", bots[bot_index].bot_skill + 1);
         printfunc(PRINTFUNC_INFO, arg, msg);
         safevoid_snprintf(msg, sizeof(msg), " got enemy: %s\n", (bots[bot_index].pBotEnemy != 0) ? "true" : "false");
         printfunc(PRINTFUNC_INFO, arg, msg);
         safevoid_snprintf(msg, sizeof(msg), "---\n");
         printfunc(PRINTFUNC_INFO, arg, msg);
      }
   }

   safevoid_snprintf(msg, sizeof(msg), "Total Bots: %d\n", count);
   printfunc(PRINTFUNC_INFO, arg, msg);
}

static void ProcessBotWeaponCommand(const int cmdtype, const printfunc_t printfunc, void * arg, const char * arg1, const char * arg2, const char * arg3)
{
   char msg[128];

   if ((arg1 != NULL) && (*arg1 != 0))
   {
      int select_index = -1;
      bot_weapon_select_t *pSelect = &weapon_select[0];

      while (pSelect[++select_index].iId)
         if (FStrEq(pSelect[select_index].weapon_name, arg1))
            break;

      if(pSelect[select_index].iId)
      {
         qboolean got_match = FALSE;

         got_match |= check_and_set_int("primary_skill_level", &pSelect[select_index].primary_skill_level, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_int("secondary_skill_level", &pSelect[select_index].secondary_skill_level, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_float("aim_speed", &pSelect[select_index].aim_speed, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_qboolean("avoid_this_gun", &pSelect[select_index].avoid_this_gun, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_qboolean("prefer_higher_skill_attack", &pSelect[select_index].prefer_higher_skill_attack, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_float("primary_min_distance", &pSelect[select_index].primary_min_distance, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_float("primary_max_distance", &pSelect[select_index].primary_max_distance, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_float("secondary_min_distance", &pSelect[select_index].secondary_min_distance, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_float("secondary_max_distance", &pSelect[select_index].secondary_max_distance, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_float("opt_distance", &pSelect[select_index].opt_distance, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_int("use_percent", &pSelect[select_index].use_percent, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_qboolean("can_use_underwater", &pSelect[select_index].can_use_underwater, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_int("primary_fire_percent", &pSelect[select_index].primary_fire_percent, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_int("low_ammo_primary", &pSelect[select_index].low_ammo_primary, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         got_match |= check_and_set_int("low_ammo_secondary", &pSelect[select_index].low_ammo_secondary, arg2, arg3, arg1, msg, sizeof(msg), printfunc, arg);
         if(!got_match)
         {
            snprintf(msg, sizeof(msg), "unknown weapon setting %s.\n", arg2);
            printfunc(PRINTFUNC_ERROR, arg, msg);
            if(cmdtype == CLICMD_TYPE || cmdtype == SRVCMD_TYPE)
            {
               printfunc(PRINTFUNC_INFO, arg, "Usage: botweapon <weapon-name> <setting> <value> - set value\n");
               printfunc(PRINTFUNC_INFO, arg, "       botweapon <weapon-name> <setting> - shows setting value\n");
               printfunc(PRINTFUNC_INFO, arg, "       botweapon <weapon-name> - shows all setting values\n");
               printfunc(PRINTFUNC_INFO, arg, "       botweapon weapons - shows weapon-names\n");
            }
         }
      }
      else if(FStrEq("weapons", arg1))
      {
         printfunc(PRINTFUNC_INFO, arg, "List of available weapons:\n");

         select_index = -1;
         pSelect = &weapon_select[0];

         while (pSelect[++select_index].iId)
         {
            safevoid_snprintf(msg, sizeof(msg), "  %s\n", pSelect[select_index].weapon_name);
            printfunc(PRINTFUNC_INFO, arg, msg);
         }
      }
      else if((arg1 != NULL) && (*arg1 != 0) && FStrEq(arg1, "reset"))
      {
         //weapon select init
         InitWeaponSelect(submod_id);
         printfunc(PRINTFUNC_INFO, arg, "Bot weapon settings reset default.\n");
      }
      else
      {
         snprintf(msg, sizeof(msg), "Could not complete request! (unknown arg1: '%s')\n", arg1);
         printfunc(PRINTFUNC_ERROR, arg, msg);
         if(cmdtype == CLICMD_TYPE || cmdtype == SRVCMD_TYPE)
         {
            printfunc(PRINTFUNC_INFO, arg, "Usage: botweapon <weapon-name> <setting> <value> - set value\n");
            printfunc(PRINTFUNC_INFO, arg, "       botweapon <weapon-name> <setting> - shows setting value\n");
            printfunc(PRINTFUNC_INFO, arg, "       botweapon <weapon-name> - shows all setting values\n");
            printfunc(PRINTFUNC_INFO, arg, "       botweapon weapons - shows weapon-names\n");
            printfunc(PRINTFUNC_INFO, arg, "       botweapon reset - reset values back to defaults for all skills\n");
         }
      }
   }
   else
   {
       printfunc(PRINTFUNC_ERROR, arg, "Could not complete request! (arg1 not given)\n");
      if(cmdtype == CLICMD_TYPE || cmdtype == SRVCMD_TYPE)
      {
          printfunc(PRINTFUNC_INFO, arg, "Usage: botweapon <weapon-name> <setting> <value> - set value\n");
         printfunc(PRINTFUNC_INFO, arg, "       botweapon <weapon-name> <setting> - shows setting value\n");
         printfunc(PRINTFUNC_INFO, arg, "       botweapon <weapon-name> - shows all setting values\n");
         printfunc(PRINTFUNC_INFO, arg, "       botweapon weapons - shows weapon-names\n");
         printfunc(PRINTFUNC_INFO, arg, "       botweapon reset - reset values back to defaults for all skills\n");
      }
   }
}

static void ProcessBotSkillSetupCommand(const int cmdtype, const printfunc_t printfunc, void * arg, const char * arg1, const char * arg2, const char * arg3)
{
   char msg[128];

   if ((arg1 != NULL) && (*arg1 != 0) && atoi(arg1) >= 1 && atoi(arg1) <= 5)
   {
      int skill_idx = atoi(arg1)-1;
      qboolean got_match = FALSE;
      char skill_label[16];
      safevoid_snprintf(skill_label, sizeof(skill_label), "skill[%d]", skill_idx+1);

      got_match |= check_and_set_int("pause_frequency", &skill_settings[skill_idx].pause_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float("pause_time_min", &skill_settings[skill_idx].pause_time_min, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("pause_time_max", &skill_settings[skill_idx].pause_time_max, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float100("normal_strafe", &skill_settings[skill_idx].normal_strafe, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float100("battle_strafe", &skill_settings[skill_idx].battle_strafe, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_int("keep_optimal_dist", &skill_settings[skill_idx].keep_optimal_dist, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("shootcone_diameter", &skill_settings[skill_idx].shootcone_diameter, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("shootcone_minangle", &skill_settings[skill_idx].shootcone_minangle, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float("turn_skill", &skill_settings[skill_idx].turn_skill, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("turn_slowness", &skill_settings[skill_idx].turn_slowness, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("updown_turn_ration", &skill_settings[skill_idx].updown_turn_ration, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float("ping_emu_latency", &skill_settings[skill_idx].ping_emu_latency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("ping_emu_speed_varitation", &skill_settings[skill_idx].ping_emu_speed_varitation, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("ping_emu_position_varitation", &skill_settings[skill_idx].ping_emu_position_varitation, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float("hearing_sensitivity", &skill_settings[skill_idx].hearing_sensitivity, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("track_sound_time_min", &skill_settings[skill_idx].track_sound_time_min, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("track_sound_time_max", &skill_settings[skill_idx].track_sound_time_max, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float("respawn_react_delay", &skill_settings[skill_idx].respawn_react_delay, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("react_delay_min", &skill_settings[skill_idx].react_delay_min, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("react_delay_max", &skill_settings[skill_idx].react_delay_max, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_float("weaponchange_rate_min", &skill_settings[skill_idx].weaponchange_rate_min, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("weaponchange_rate_max", &skill_settings[skill_idx].weaponchange_rate_max, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_qboolean("can_longjump", &skill_settings[skill_idx].can_longjump, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("random_jump_frequency", &skill_settings[skill_idx].random_jump_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("random_jump_duck_frequency", &skill_settings[skill_idx].random_jump_duck_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("random_duck_frequency", &skill_settings[skill_idx].random_duck_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("random_longjump_frequency", &skill_settings[skill_idx].random_longjump_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

#if 0
      got_match |= check_and_set_qboolean("can_taujump", &skill_settings[skill_idx].can_taujump, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("attack_taujump_frequency", &skill_settings[skill_idx].attack_taujump_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("flee_taujump_frequency", &skill_settings[skill_idx].flee_taujump_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("attack_taujump_distance", &skill_settings[skill_idx].attack_taujump_distance, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("flee_taujump_distance", &skill_settings[skill_idx].flee_taujump_distance, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("flee_taujump_health", &skill_settings[skill_idx].flee_taujump_health, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_float("flee_taujump_escape_distance", &skill_settings[skill_idx].flee_taujump_escape_distance, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);

      got_match |= check_and_set_qboolean("can_shoot_through_walls", &skill_settings[skill_idx].can_shoot_through_walls, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
      got_match |= check_and_set_int("wallshoot_frequency", &skill_settings[skill_idx].wallshoot_frequency, arg2, arg3, skill_label, msg, sizeof(msg), printfunc, arg);
#endif

      if(!got_match)
      {
         snprintf(msg, sizeof(msg), "unknown skill setting %s.\n", arg2);
         printfunc(PRINTFUNC_ERROR, arg, msg);
         if(cmdtype == CLICMD_TYPE || cmdtype == SRVCMD_TYPE)
         {
             printfunc(PRINTFUNC_INFO, arg, "Usage: bot_skill_setup <skill> <setting> <value> - set value\n");
            printfunc(PRINTFUNC_INFO, arg, "       bot_skill_setup <skill> <setting> - shows setting value\n");
            printfunc(PRINTFUNC_INFO, arg, "       bot_skill_setup <skill> - shows all setting values\n");
            printfunc(PRINTFUNC_INFO, arg, "       bot_skill_setup reset - reset values back to defaults for all skills\n");
         }
      }
   }
   else if((arg1 != NULL) && (*arg1 != 0) && FStrEq(arg1, "reset"))
   {
      ResetSkillsToDefault();
      printfunc(PRINTFUNC_INFO, arg, "Bot skill settings reset default.\n");
   }
   else
   {
      if((arg1 == NULL) || (*arg1 == 0))
          printfunc(PRINTFUNC_ERROR, arg, "Could not complete request! (arg1 not given)\n");
       else
       {
          snprintf(msg, sizeof(msg), "Could not complete request! (invalid skill %d, use 1-5)\n", atoi(arg1));
          printfunc(PRINTFUNC_ERROR, arg, msg);
       }

      if(cmdtype == CLICMD_TYPE || cmdtype == SRVCMD_TYPE)
      {
          printfunc(PRINTFUNC_INFO, arg, "Usage: bot_skill_setup <skill> <setting> <value> - set value\n");
         printfunc(PRINTFUNC_INFO, arg, "       bot_skill_setup <skill> <setting> - shows setting value\n");
         printfunc(PRINTFUNC_INFO, arg, "       bot_skill_setup <skill> - shows all setting values\n");
         printfunc(PRINTFUNC_INFO, arg, "       bot_skill_setup reset - reset values back to defaults for all skills\n");
      }
   }
}

//
static qboolean ProcessXaibotSubcommand(const char *arg1, const char *arg2,
                                        const char *arg3, const char *arg4 = NULL)
{
   if ((arg1 == NULL) || (*arg1 == 0))
   {
      XaibotMenu_Execute("xai_status", NULL, NULL);
      return TRUE;
   }

   if (!stricmp(arg1, "status") || !stricmp(arg1, "durum") || !stricmp(arg1, "durumlar"))
   {
      XaibotMenu_Execute("xai_status", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "komutlar") || !stricmp(arg1, "commands"))
   {
      XaibotMenu_Execute("xai_commands", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "help") || !stricmp(arg1, "yardim") || !stricmp(arg1, "komutlar") || !stricmp(arg1, "commands"))
   {
      XaibotMenu_Execute("xai_help", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "version") || !stricmp(arg1, "surum"))
   {
      XaibotMenu_Execute("xai_version", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "setup") || !stricmp(arg1, "kurulum"))
   {
      if (arg2 && (!stricmp(arg2, "denetle") ||
                   !stricmp(arg2, "audit")))
         XaibotMenu_Execute("xai_install_audit", NULL, NULL);
      else
         XaibotMenu_Execute("xai_setup", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "legacy"))
   {
      if (arg2 && (!stricmp(arg2, "temizle-oner") ||
                   !stricmp(arg2, "cleanup-help")))
         XaibotMenu_Execute("xai_legacy_cleanup_help", NULL, NULL);
      else
         XaibotMenu_Execute("xai_legacy_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "settings") || !stricmp(arg1, "ayarlar") || !stricmp(arg1, "ayar"))
   {
      if (arg2 && (!stricmp(arg2, "yeniden-yukle") ||
                   !stricmp(arg2, "reload")))
         XaibotMenu_Execute("xai_reload", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "kaydet") ||
                        !stricmp(arg2, "save")))
         XaibotMenu_Execute("xai_save", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "goster") ||
                        !stricmp(arg2, "show")))
         XaibotMenu_Execute("xai_config_show", arg3, arg4);
      else
         XaibotMenu_Execute("xai_config", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "examples") || !stricmp(arg1, "ornekler"))
   {
      XaibotMenu_Execute("xai_examples", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "troubleshoot") || !stricmp(arg1, "sorun-gider") || !stricmp(arg1, "sorun_gider") || !stricmp(arg1, "sorun"))
   {
      XaibotMenu_Execute("xai_troubleshoot", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "files") || !stricmp(arg1, "dosyalar"))
   {
      XaibotMenu_Execute("xai_files", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "paths") || !stricmp(arg1, "yollar"))
   {
      XaibotMenu_Execute("xai_paths", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "features") || !stricmp(arg1, "ozellikler"))
   {
      XaibotMenu_Execute("xai_features", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "modules"))
   {
      XaibotMenu_Execute("xai_modules", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "plugins"))
   {
      XaibotMenu_Execute("xai_plugins", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "gamedata"))
   {
      XaibotMenu_Execute("xai_gamedata", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "diagnostics"))
   {
      XaibotMenu_Execute("xai_diagnostics", arg2, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "selftest"))
   {
      XaibotMenu_Execute("xai_selftest", arg2, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "about") || !stricmp(arg1, "hakkinda"))
   {
      XaibotMenu_Execute("xai_about", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "system") || !stricmp(arg1, "sistem"))
   {
      if (arg2 && (!stricmp(arg2, "yenile") ||
                   !stricmp(arg2, "reload")))
         XaibotMenu_Execute("xai_reload", NULL, NULL);
      else
         XaibotMenu_Execute("xai_system", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "runtime"))
   {
      if (arg2 && (!stricmp(arg2, "yenile") ||
                   !stricmp(arg2, "reload")))
         XaibotMenu_Execute("xai_reload", NULL, NULL);
      else
         XaibotMenu_Execute("xai_system", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "menu"))
   {
      if (arg2 && *arg2)
      {
         if (!stricmp(arg2, "ac") || !stricmp(arg2, "on"))
            XaibotMenu_Execute("xai_menu", "ac", NULL);
         else if (!stricmp(arg2, "kapat") || !stricmp(arg2, "off"))
            XaibotMenu_Execute("xai_menu", "kapat", NULL);
         else if (!stricmp(arg2, "yukari") || !stricmp(arg2, "up"))
            XaibotMenu_Execute("xai_menu", "yukari", NULL);
         else if (!stricmp(arg2, "asagi") || !stricmp(arg2, "down"))
            XaibotMenu_Execute("xai_menu", "asagi", NULL);
         else if (!stricmp(arg2, "sol") || !stricmp(arg2, "left"))
            XaibotMenu_Execute("xai_menu", "sol", NULL);
         else if (!stricmp(arg2, "sag") || !stricmp(arg2, "right"))
            XaibotMenu_Execute("xai_menu", "sag", NULL);
         else if (!stricmp(arg2, "sec") || !stricmp(arg2, "select") || !stricmp(arg2, "enter"))
            XaibotMenu_Execute("xai_menu", "sec", NULL);
         else if (!stricmp(arg2, "geri") || !stricmp(arg2, "back"))
            XaibotMenu_Execute("xai_menu", "geri", NULL);
         else if (!stricmp(arg2, "tuslar") || !stricmp(arg2, "keys"))
            XaibotMenu_Execute("xai_menu", "tuslar", NULL);
         else if (!stricmp(arg2, "p-bagla") || !stricmp(arg2, "pbind"))
            XaibotMenu_Execute("xai_menu", "p-bagla", NULL);
         else if (!stricmp(arg2, "durum") || !stricmp(arg2, "status"))
            XaibotMenu_Execute("xai_menu", "durum", NULL);
         else
            XaibotMenu_Execute("xai_menu_bind", arg2, NULL);
         return TRUE;
      }
      XaibotMenu_Execute("xai_menu", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "reload") || !stricmp(arg1, "reload_config") || !stricmp(arg1, "yenile"))
   {
      XaibotMenu_Execute("xai_reload", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "save") || !stricmp(arg1, "save_config") || !stricmp(arg1, "kaydet"))
   {
      XaibotMenu_Execute("xai_save", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "debug"))
   {
      if (arg2 && (!stricmp(arg2, "startup") ||
                   !stricmp(arg2, "baslangic")))
         XaibotMenu_Execute("xai_debug_startup", NULL, NULL);
      else
         XaibotMenu_Execute("xai_debug", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "config") || !stricmp(arg1, "ayar") || !stricmp(arg1, "ayarlar"))
   {
      if (arg2 && (!stricmp(arg2, "yeniden-yukle") ||
                   !stricmp(arg2, "reload")))
         XaibotMenu_Execute("xai_reload", NULL, NULL);
      else if (arg2 && !stricmp(arg2, "validate"))
         XaibotMenu_Execute("xai_config_validate", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "paths") ||
                        !stricmp(arg2, "yollar")))
         XaibotMenu_Execute("xai_paths", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "kaydet") ||
                        !stricmp(arg2, "save")))
         XaibotMenu_Execute("xai_save", NULL, NULL);
      else
         XaibotMenu_Execute("xai_config_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "set") && arg2 && *arg2)
   {
      XaibotMenu_Execute("xai_set", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "get") && arg2 && *arg2)
   {
      XaibotMenu_Execute("xai_get", arg2, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "groq"))
   {
      if ((arg2 == NULL) || (*arg2 == 0) || !stricmp(arg2, "status") || !stricmp(arg2, "durum"))
      {
         XaibotMenu_Execute("xai_groq_status", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "reload") || !stricmp(arg2, "yenile"))
      {
         XaibotMenu_Execute("xai_groq_reload", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "yeniden-yukle"))
      {
         XaibotMenu_Execute("xai_groq_reload", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "test"))
      {
         XaibotMenu_Execute("xai_groq_test", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "test-safe"))
      {
         XaibotMenu_Execute("xai_groq_test_safe", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "test-gercek") ||
               !stricmp(arg2, "test-real"))
      {
         XaibotMenu_Execute("xai_groq_test", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "ac") || !stricmp(arg2, "on"))
      {
         XaibotMenu_Execute("xai_groq_on", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "kapat") || !stricmp(arg2, "off"))
      {
         XaibotMenu_Execute("xai_groq_off", NULL, NULL);
         return TRUE;
      }
   }
   else if (!stricmp(arg1, "chat") || !stricmp(arg1, "sohbet"))
   {
      if (arg2 && (!stricmp(arg2, "status") || !stricmp(arg2, "durum")))
         XaibotMenu_Execute("xai_chat_status", NULL, NULL);
      else if (arg2 && !stricmp(arg2, "debug"))
         XaibotMenu_Execute("xai_chat_status", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "test") || !stricmp(arg2, "testet")))
         XaibotMenu_Execute("xai_chat_test", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "olay") || !stricmp(arg2, "event")))
         XaibotMenu_Execute("xai_chat_event", arg3, arg4);
      else if (arg2 && (!stricmp(arg2, "kategori") ||
                        !stricmp(arg2, "categories")))
         XaibotMenu_Execute("xai_strategy_categories", NULL, NULL);
      else if (!arg2 || !*arg2)
         XaibotMenu_Execute("xai_chat_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "bot"))
   {
      if ((arg2 == NULL) || (*arg2 == 0) ||
          !stricmp(arg2, "status") || !stricmp(arg2, "durum"))
      {
         XaibotMenu_Execute("xai_bot_status", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "list") || !stricmp(arg2, "liste"))
      {
         XaibotMenu_Execute("xai_bot_list", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "add") || !stricmp(arg2, "ekle"))
      {
         XaibotMenu_Execute("xai_bot_add", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "kick") || !stricmp(arg2, "at"))
      {
         XaibotMenu_Execute("xai_bot_remove", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "remove") || !stricmp(arg2, "sil"))
      {
         XaibotMenu_Execute("xai_bot_remove", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "kickall") || !stricmp(arg2, "hepsiniat") || !stricmp(arg2, "hepsini-at") || !stricmp(arg2, "temizle") || !stricmp(arg2, "clear"))
      {
         XaibotMenu_Execute("xai_bot_kickall", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "fill") || !stricmp(arg2, "doldur"))
      {
         XaibotMenu_Execute("xai_bot_fill", arg3, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "auto") || !stricmp(arg2, "otomatik"))
      {
         if (arg3 && *arg3 && (!stricmp(arg3, "off") || !stricmp(arg3, "0") || !stricmp(arg3, "false")))
            XaibotMenu_Execute("xai_bot_auto_off", NULL, NULL);
         else
            XaibotMenu_Execute("xai_bot_auto_on", arg3, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "hile") || !stricmp(arg2, "cheat"))
      {
         if (!arg3 || !*arg3 || !stricmp(arg3, "durum") || !stricmp(arg3, "status"))
            XaibotMenu_Execute("xai_bot_cheat_status", NULL, NULL);
         else if (!stricmp(arg3, "ac") || !stricmp(arg3, "on"))
            XaibotMenu_Execute("xai_bot_cheat_on", NULL, NULL);
         else if (!stricmp(arg3, "kapat") || !stricmp(arg3, "off"))
            XaibotMenu_Execute("xai_bot_cheat_off", NULL, NULL);
         else
            XaibotMenu_Execute("xai_bot_cheat_status", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "silah-ver") || !stricmp(arg2, "give-weapon"))
      {
         XaibotMenu_Execute("xai_bot_give_weapon", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "envanter") ||
               !stricmp(arg2, "inventory"))
      {
         XaibotMenu_Execute("xai_bot_inventory", arg3, arg4);
         return TRUE;
      }
      else if (!stricmp(arg2, "tehdit") ||
               !stricmp(arg2, "threat"))
      {
         XaibotMenu_Execute("xai_combat_debug", arg3, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "kapasite") ||
               !stricmp(arg2, "capacity") ||
               !stricmp(arg2, "slots"))
      {
         XaibotMenu_Execute("xai_bot_slots", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "profiles") ||
               !stricmp(arg2, "profiller"))
      {
         XaibotMenu_Execute("xai_bot_profiles", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "waypoint"))
      {
         XaibotMenu_Execute("xai_bot_waypoint", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "debug"))
      {
         XaibotMenu_Execute("xai_bot_debug", NULL, NULL);
         return TRUE;
      }
      else if (!stricmp(arg2, "skin"))
      {
         if (arg3 && (!stricmp(arg3, "yenile") || !stricmp(arg3, "refresh")))
            XaibotMenu_Execute("xai_skin_refresh", NULL, NULL);
         else
            XaibotMenu_Execute("xai_skin_list", NULL, NULL);
         return TRUE;
      }
   }
   else if (!stricmp(arg1, "spawn") || !stricmp(arg1, "baslangic"))
   {
      if (arg2 && (!stricmp(arg2, "status") || !stricmp(arg2, "durum")))
         XaibotMenu_Execute("xai_spawn_status", NULL, NULL);
      else if (arg2 && !stricmp(arg2, "allowlegacy"))
         XaibotMenu_Execute("xai_spawn_allowlegacy", arg3, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "version") || !stricmp(arg1, "surum"))
   {
      XaibotMenu_Execute("xai_version", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "personality"))
   {
      if ((arg2 == NULL) || (*arg2 == 0) || !stricmp(arg2, "list"))
      {
         XaibotMenu_Execute("xai_personality_list", NULL, NULL);
         return TRUE;
      }
   }
   else if (!stricmp(arg1, "team") || !stricmp(arg1, "takim"))
   {
      if (!arg2 || !*arg2 || !stricmp(arg2, "durum") || !stricmp(arg2, "status"))
         XaibotMenu_Execute("xai_team_status", NULL, NULL);
      else if (!stricmp(arg2, "debug"))
         XaibotMenu_Execute("xai_team_debug", NULL, NULL);
      else if (!stricmp(arg2, "refresh") ||
               !stricmp(arg2, "yenile"))
         XaibotMenu_Execute("xai_team_refresh", NULL, NULL);
      else if (!stricmp(arg2, "ata") || !stricmp(arg2, "assign"))
         XaibotMenu_Execute("xai_team_assign", arg3, arg4);
      else
         XaibotMenu_Execute("xai_team_action", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "weapon") || !stricmp(arg1, "silah"))
   {
      if (arg2 && (!stricmp(arg2, "mod") || !stricmp(arg2, "mods")))
      {
         if (!arg3 || !*arg3 || !stricmp(arg3, "durum") || !stricmp(arg3, "status") ||
             !stricmp(arg3, "debug"))
            XaibotMenu_Execute("xai_weapon_mod_status", NULL, NULL);
         else if (!stricmp(arg3, "ac") || !stricmp(arg3, "on"))
            XaibotMenu_Execute("xai_weapon_mod_on", NULL, NULL);
         else if (!stricmp(arg3, "kapat") || !stricmp(arg3, "off"))
            XaibotMenu_Execute("xai_weapon_mod_off", NULL, NULL);
         else
            XaibotMenu_Execute("xai_weapon_mod_status", NULL, NULL);
      }
      else if (arg2 && !stricmp(arg2, "debug"))
         XaibotMenu_Execute("xai_weapon_debug", NULL, NULL);
      else
         XaibotMenu_Execute("xai_weapon_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "loadout") || !stricmp(arg1, "yukleme"))
   {
      XaibotMenu_Execute("xai_loadout_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "combat") || !stricmp(arg1, "savas"))
   {
      XaibotMenu_Execute(arg2 && !stricmp(arg2, "debug") ?
                         "xai_combat_debug" : "xai_combat_status",
                         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "hedef") ||
            !stricmp(arg1, "target"))
   {
      XaibotMenu_Execute("xai_combat_debug", arg3, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "movement") || !stricmp(arg1, "hareket"))
   {
      XaibotMenu_Execute("xai_movement_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "environment") || !stricmp(arg1, "cevre"))
   {
      if (arg2 && (!stricmp(arg2, "ac") || !stricmp(arg2, "on") ||
                   !stricmp(arg2, "kapat") || !stricmp(arg2, "off")))
         XaibotMenu_Execute("xai_environment_set", arg2, NULL);
      else if (arg2 && (!stricmp(arg2, "yakin") ||
                   !stricmp(arg2, "near")))
         XaibotMenu_Execute("xai_environment_near", NULL, NULL);
      else if (arg2 && !stricmp(arg2, "debug"))
         XaibotMenu_Execute("xai_environment_debug", NULL, NULL);
      else if (arg2 && arg3 &&
               (!stricmp(arg3, "test") ||
                !stricmp(arg3, "testet")))
         XaibotMenu_Execute("xai_environment_test", arg2, NULL);
      else
         XaibotMenu_Execute("xai_environment_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "hazard") || !stricmp(arg1, "tehlike"))
   {
      if (arg2 && (!stricmp(arg2, "ac") || !stricmp(arg2, "on") ||
                   !stricmp(arg2, "kapat") || !stricmp(arg2, "off")))
         XaibotMenu_Execute("xai_hazard_set", arg2, NULL);
      else if (arg2 && (!stricmp(arg2, "kredi") ||
                   !stricmp(arg2, "credit")))
         XaibotMenu_Execute("xai_hazard_credit_status", arg3, arg4);
      else if (arg2 && !stricmp(arg2, "test"))
         XaibotMenu_Execute("xai_hazard_test", NULL, NULL);
      else if (arg2 && (!stricmp(arg2, "temizle") ||
                        !stricmp(arg2, "clear")))
         XaibotMenu_Execute("xai_hazard_clear", NULL, NULL);
      else
         XaibotMenu_Execute("xai_hazard_status", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "slot") || !stricmp(arg1, "kapasite"))
   {
      XaibotMenu_Execute("xai_slot_status", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "corpse") || !stricmp(arg1, "ceset"))
   {
      if (arg2 && (!stricmp(arg2, "temizle") ||
                   !stricmp(arg2, "clean")))
         XaibotMenu_Execute("xai_corpse_clean", NULL, NULL);
      else
         XaibotMenu_Execute("xai_corpse_status", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "admin"))
   {
      if (!arg2 || !*arg2 || !stricmp(arg2, "durum") || !stricmp(arg2, "status"))
         XaibotMenu_Execute("xai_admin_status", NULL, NULL);
      else if (!stricmp(arg2, "debug"))
         XaibotMenu_Execute("xai_admin_debug", NULL, NULL);
      else if (!stricmp(arg2, "sec") || !stricmp(arg2, "select"))
         XaibotMenu_Execute("xai_admin_select", NULL, NULL);
      else if (!stricmp(arg2, "sifirla") || !stricmp(arg2, "reset"))
         XaibotMenu_Execute("xai_admin_reset", NULL, NULL);
      else if (!stricmp(arg2, "ceza") || !stricmp(arg2, "penalty"))
         XaibotMenu_Execute("xai_admin_penalty", arg3, arg4);
      else if (!stricmp(arg2, "ceza-kaldir") || !stricmp(arg2, "unpenalty"))
         XaibotMenu_Execute("xai_admin_unpenalty", arg3, arg4);
      else if (!stricmp(arg2, "yetki") ||
               !stricmp(arg2, "ekle") ||
               !stricmp(arg2, "kaldir"))
         XaibotMenu_Execute("xai_enterprise_denied", NULL, NULL);
      else
         XaibotMenu_Execute("xai_admin_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "camper"))
   {
      if (!arg2 || !*arg2 || !stricmp(arg2, "durum") || !stricmp(arg2, "status"))
         XaibotMenu_Execute("xai_camper_status", NULL, NULL);
      else if (!stricmp(arg2, "ac") || !stricmp(arg2, "on"))
         XaibotMenu_Execute("xai_camper_on", NULL, NULL);
      else if (!stricmp(arg2, "kapat") || !stricmp(arg2, "off"))
         XaibotMenu_Execute("xai_camper_off", NULL, NULL);
      else
         XaibotMenu_Execute("xai_camper_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "difficulty") || !stricmp(arg1, "zorluk"))
   {
      if (!arg2 || !*arg2 || !stricmp(arg2, "durum") || !stricmp(arg2, "status"))
         XaibotMenu_Execute("xai_difficulty_status", NULL, NULL);
      else
         XaibotMenu_Execute("xai_difficulty_set", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "bhop") || !stricmp(arg1, "bunny"))
   {
      if (!arg2 || !*arg2 || !stricmp(arg2, "durum") || !stricmp(arg2, "status"))
         XaibotMenu_Execute("xai_bhop_status", NULL, NULL);
      else if (!stricmp(arg2, "debug"))
         XaibotMenu_Execute("xai_bhop_debug", NULL, NULL);
      else if (!stricmp(arg2, "oyuncu") || !stricmp(arg2, "player"))
         XaibotMenu_Execute("xai_bhop_player", arg3, arg4);
      else if (!stricmp(arg2, "bot"))
         XaibotMenu_Execute("xai_bhop_bot", arg3, arg4);
      else
         XaibotMenu_Execute("xai_bhop_set", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "crossbow"))
   {
      if (arg2 && (!stricmp(arg2, "normal-ok") || !stricmp(arg2, "normal-bolt")))
         XaibotMenu_Execute("xai_crossbow_mode", arg3, arg4);
      else
         XaibotMenu_Execute("xai_weapon_mod_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "cosmetic") || !stricmp(arg1, "kozmetik"))
   {
      XaibotMenu_Execute(arg2 && !stricmp(arg2, "test") ?
                         "xai_cosmetic_test" : "xai_cosmetic_status",
                         arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "strategy") || !stricmp(arg1, "strateji"))
   {
      if (arg2 && !stricmp(arg2, "test"))
         XaibotMenu_Execute("xai_strategy_test", arg3, arg4);
      else if (arg2 && (!stricmp(arg2, "kategori") ||
                        !stricmp(arg2, "categories")))
         XaibotMenu_Execute("xai_strategy_categories", NULL, NULL);
      else
         XaibotMenu_Execute("xai_strategy_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "spread") || !stricmp(arg1, "dagilim"))
   {
      XaibotMenu_Execute("xai_spread_status", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "gauss"))
   {
      XaibotMenu_Execute("xai_gauss_status", arg2, arg3);
      return TRUE;
   }
   else if (!stricmp(arg1, "item") || !stricmp(arg1, "esya"))
   {
      XaibotMenu_Execute("xai_item_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "use") || !stricmp(arg1, "kullanim"))
   {
      XaibotMenu_Execute("xai_use_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "performans") ||
            !stricmp(arg1, "performance"))
   {
      XaibotMenu_Execute(
         arg2 && !stricmp(arg2, "debug") ?
         "xai_performance_debug" : "xai_performance_status",
         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "hesap") ||
            !stricmp(arg1, "account"))
   {
      XaibotMenu_Execute("xai_account_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "kayit") ||
            !stricmp(arg1, "giris") ||
            !stricmp(arg1, "cikis") ||
            !stricmp(arg1, "sifre-sifirla"))
   {
      /* Never echo account arguments: they may contain a password. */
      XaibotMenu_Execute("xai_enterprise_denied", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "coin"))
   {
      XaibotMenu_Execute("xai_coin_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "shop") ||
            !stricmp(arg1, "satin-al"))
   {
      XaibotMenu_Execute(
         !stricmp(arg1, "satin-al") ?
         "xai_enterprise_denied" : "xai_shop_status",
         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "etkinlik") ||
            !stricmp(arg1, "event"))
   {
      XaibotMenu_Execute(
         arg2 && (stricmp(arg2, "durum") && stricmp(arg2, "status")) ?
         "xai_enterprise_denied" : "xai_events_status",
         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "gorev") ||
            !stricmp(arg1, "task"))
   {
      XaibotMenu_Execute("xai_tasks_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "bg") ||
            !stricmp(arg1, "battleground"))
   {
      XaibotMenu_Execute(
         arg2 && (stricmp(arg2, "durum") && stricmp(arg2, "status") &&
                  stricmp(arg2, "takimlar")) ?
         "xai_enterprise_denied" : "xai_bg_status",
         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "state"))
   {
      XaibotMenu_Execute(
         arg2 && (!stricmp(arg2, "yedekle") ||
                  !stricmp(arg2, "backup")) ?
         "xai_enterprise_denied" : "xai_state_status",
         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "guvenlik") ||
            !stricmp(arg1, "security"))
   {
      XaibotMenu_Execute("xai_security_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "radio"))
   {
      XaibotMenu_Execute("xai_radio_status", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "emir"))
   {
      XaibotMenu_Execute("xai_enterprise_denied", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "nicktag"))
   {
      XaibotMenu_Execute(
         arg2 && (!stricmp(arg2, "yenile") ||
                  !stricmp(arg2, "refresh")) ?
         "xai_nicktag_refresh" : "xai_nicktag_status",
         NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "dil") ||
            !stricmp(arg1, "language"))
   {
      if (!arg2 || !*arg2 || !stricmp(arg2, "durum") ||
          !stricmp(arg2, "status"))
         XaibotMenu_Execute("xai_language_status", NULL, NULL);
      else
         XaibotMenu_Execute("xai_language_set", arg2, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "mod") ||
            !stricmp(arg1, "mute") ||
            !stricmp(arg1, "unmute") ||
            !stricmp(arg1, "kick") ||
            !stricmp(arg1, "ban") ||
            !stricmp(arg1, "unban") ||
            !stricmp(arg1, "warn"))
   {
      XaibotMenu_Execute("xai_enterprise_denied", NULL, NULL);
      return TRUE;
   }
   else if (!stricmp(arg1, "emotion"))
   {
      if ((arg2 == NULL) || (*arg2 == 0) || !stricmp(arg2, "list"))
      {
         XaibotMenu_Execute("xai_personality_list", NULL, NULL);
         return TRUE;
      }
   }

   return FALSE;
}

static qboolean ProcessCommand(const int cmdtype, const printfunc_t printfunc, void * arg, const char * pcmd, const char * arg1, const char * arg2, const char * arg3, const char * arg4, const char * arg5)
{
   char msg[128];

   switch(cmdtype) {
      default:
         return FALSE;
      case CFGCMD_TYPE:
      case SRVCMD_TYPE:
      case CLICMD_TYPE:
         break;
   }

   if (FStrEq(pcmd, "info"))
   {
      UTIL_PrintBotInfo(printfunc, arg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "addbot"))
   {
      int cfg_bot_index = -1;
      const char * skin = (arg1 && *arg1) ? arg1 : NULL;
      const char * name = (arg2 && *arg2) ? arg2 : NULL;
      int skill = (arg3 && *arg3) ? atoi(arg3) : default_bot_skill;
      int top_color = (arg4 && *arg4) ? atoi(arg4) : -1;
      int bottom_color = (arg5 && *arg5) ? atoi(arg5) : -1;

      // save bots from config to special buffer
      if(cmdtype == CFGCMD_TYPE)
         cfg_bot_index = AddToCfgBotRecord(skin, name, skill, top_color, bottom_color);

      // only add bots if max_bots not reached
      if(max_bots == -1 || UTIL_GetClientCount() < max_bots)
      {
         BotCreate(skin, name, skill, top_color, bottom_color, cfg_bot_index);

         if(cmdtype == CFGCMD_TYPE)
            bot_cfg_pause_time = gpGlobals->time + 0.5;
      }

      bot_check_time = gpGlobals->time + 1.0;

      return TRUE;
   }
   else if (FStrEq(pcmd, "show_waypoints"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);
         if (temp)
            g_waypoint_on = g_path_waypoint = TRUE;
         else
            g_waypoint_on = g_path_waypoint = FALSE;
      }

      g_path_waypoint = g_waypoint_on;

      if (g_waypoint_on && g_path_waypoint)
         printfunc(PRINTFUNC_INFO, arg, "waypoints are VISIBLE\n");
      else
         printfunc(PRINTFUNC_INFO, arg, "waypoints are HIDDEN\n");

      return TRUE;
   }
   else if (FStrEq(pcmd, "debug_minmax"))
   {
      set_bool_toggle(&debug_minmax, arg1, "debug_minmax mode ENABLED\n", "debug_minmax mode DISABLED\n", printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_trace"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);

         if ((temp < BOT_TRACE_OFF) || (temp > BOT_TRACE_SAY))
            printfunc(PRINTFUNC_ERROR, arg, "invalid bot_trace value! (0=off, 1=log to server log, 2=log via bot say)\n");
         else
         {
            bot_trace_level = temp;
            CVAR_SET_FLOAT("xai_trace", (float)temp);
         }
      }

      safevoid_snprintf(msg, sizeof(msg), "bot_trace is %d (0=off, 1=server log, 2=bot say)\n", bot_trace_level);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "observer"))
   {
      set_bool_toggle((int *)&b_observer_mode, arg1, "observer mode ENABLED\n", "observer mode DISABLED\n", printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "team_balancetype"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);
         if (temp < 0)
            temp = 0;
         if (temp > 1)
            temp = 1;

         team_balancetype = temp;
      }

      safevoid_snprintf(msg, sizeof(msg), "team_balancetype is %d\n", team_balancetype);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }

   else if (FStrEq(pcmd, "team_blockedlist"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         if(team_blockedlist)
            free(team_blockedlist);

         team_blockedlist = strdup(arg1);
      }

      if(!team_blockedlist)
         team_blockedlist = strdup("");

      safevoid_snprintf(msg, sizeof(msg), "team_blockedlist: %s\n", team_blockedlist ? team_blockedlist : "");
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }

   else if (FStrEq(pcmd, "set_team"))
   {
      if ((arg1 != NULL) && (*arg1 != 0) && (arg2 != NULL) && (*arg2 != 0))
      {
         UTIL_SetTeamModelMapping(arg1, arg2);
         safevoid_snprintf(msg, sizeof(msg), "set_team: mapped models \"%s\" to team \"%s\"\n", arg2, arg1);
         printfunc(PRINTFUNC_INFO, arg, msg);
      }
      else if ((arg1 != NULL) && FStrEq(arg1, "clear"))
      {
         UTIL_ClearTeamModelMapping();
         printfunc(PRINTFUNC_INFO, arg, "set_team: cleared all team model mappings\n");
      }
      else
      {
         safevoid_snprintf(msg, sizeof(msg), "set_team: %d model mappings active\n", UTIL_GetTeamModelMappingCount());
         printfunc(PRINTFUNC_INFO, arg, msg);
         printfunc(PRINTFUNC_INFO, arg, "usage: set_team <teamname> \"model1;model2;...\"\n");
         printfunc(PRINTFUNC_INFO, arg, "       set_team clear\n");
      }

      return TRUE;
   }

   else if (FStrEq(pcmd, "botskill"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);

         if ((temp < 1) || (temp > 5))
            printfunc(PRINTFUNC_ERROR, arg, "invalid botskill value!\n");
         else
            default_bot_skill = temp;
      }

      safevoid_snprintf(msg, sizeof(msg), "botskill is %d\n", default_bot_skill);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_conntimes"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);

         if ((temp < 0) || (temp > 1))
            printfunc(PRINTFUNC_ERROR, arg, "invalid bot_conntimes value!\n");
         else
            bot_conntimes = temp;
      }

      if(!IS_DEDICATED_SERVER() && bot_conntimes != 0)
      {
         bot_conntimes = 0;

         printfunc(PRINTFUNC_INFO, arg, "bot_conntimes is not supported on listenserver!");
      }

      safevoid_snprintf(msg, sizeof(msg), "bot_conntimes is %d (%s)\n", bot_conntimes, (bot_conntimes==0?"disabled":"enabled"));
      printfunc(PRINTFUNC_INFO, arg, msg);

      if(bot_conntimes == 0)
         unhook_sendto_function();
      else
         hook_sendto_function();

      return TRUE;
   }
   else if (FStrEq(pcmd, "randomize_bots_on_mapchange"))
   {
      set_onoff_value("randomize_bots_on_mapchange", &randomize_bots_on_mapchange, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_add_level_tag"))
   {
      set_onoff_value("bot_add_level_tag", &bot_add_level_tag, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "botthinkfps"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);

         if ((temp < 1) || (temp > 100))
            printfunc(PRINTFUNC_ERROR, arg, "invalid botthinkfps value!\n");
         else
            bot_think_spf = 1.0 / (float)temp;
      }

      safevoid_snprintf(msg, sizeof(msg), "botthinkfps is %.2f\n", 1.0 / bot_think_spf);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_chat_percent"))
   {
      set_percent_value("bot_chat_percent", &bot_chat_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_taunt_percent"))
   {
      set_percent_value("bot_taunt_percent", &bot_taunt_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_whine_percent"))
   {
      set_percent_value("bot_whine_percent", &bot_whine_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_endgame_percent"))
   {
      set_percent_value("bot_endgame_percent", &bot_endgame_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_chat_tag_percent"))
   {
      set_percent_value("bot_chat_tag_percent", &bot_chat_tag_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_chat_drop_percent"))
   {
      set_percent_value("bot_chat_drop_percent", &bot_chat_drop_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_chat_swap_percent"))
   {
      set_percent_value("bot_chat_swap_percent", &bot_chat_swap_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_chat_lower_percent"))
   {
      set_percent_value("bot_chat_lower_percent", &bot_chat_lower_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_logo_percent"))
   {
      set_percent_value("bot_logo_percent", &bot_logo_percent, arg1, msg, sizeof(msg), printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_shoot_breakables"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         int temp = atoi(arg1);

         if ((temp < 0) || (temp > 2))
            printfunc(PRINTFUNC_ERROR, arg, "invalid bot_shoot_breakables value! (0=never, 1=always, 2=path-blocking only)\n");
         else
            bot_shoot_breakables = temp;
      }

      safevoid_snprintf(msg, sizeof(msg), "bot_shoot_breakables is %d\n", bot_shoot_breakables);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_reaction_time"))
   {
      safevoid_snprintf(msg, sizeof(msg), "bot_reaction_time onceki bir surumde kaldirildi; ayar yok sayildi\n");

      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "random_color"))
   {
      set_bool_toggle(&b_random_color, arg1, "random_color ENABLED\n", "random_color DISABLED\n", printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "botdontshoot"))
   {
      set_bool_toggle(&b_botdontshoot, arg1, "botdontshoot ENABLED\n", "botdontshoot DISABLED\n", printfunc, arg);
      return TRUE;
   }
   else if (FStrEq(pcmd, "min_bots"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         min_bots = atoi( arg1 );

         if ((min_bots < 0) || (min_bots > 31))
            min_bots = -1;
      }

      safevoid_snprintf(msg, sizeof(msg), "min_bots is set to %d\n", min_bots);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "max_bots"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         max_bots = atoi( arg1 );

         if ((max_bots < 0) || (max_bots > 31))
            max_bots = -1;
      }

      safevoid_snprintf(msg, sizeof(msg), "max_bots is set to %d\n", max_bots);
      printfunc(PRINTFUNC_INFO, arg, msg);

      return TRUE;
   }
   else if (FStrEq(pcmd, "pause") && cmdtype == CFGCMD_TYPE)
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         bot_cfg_pause_time = gpGlobals->time + atoi( arg1 );

         if(bot_cfg_pause_time <= 0.0f)
            bot_cfg_pause_time = 0.1f;
      }

      return TRUE;
   }
   else if (FStrEq(pcmd, "autowaypoint"))
   {
      if ((arg1 != NULL) && (*arg1 != 0))
      {
         if (FStrEq(arg1, "on"))
         {
            g_auto_waypoint = TRUE;
         }
         else if (FStrEq(arg1, "off"))
         {
            g_auto_waypoint = FALSE;
         }
         else
         {
            g_auto_waypoint = !!atoi(arg1);
         }

         if (g_auto_waypoint)
         {
            if(cmdtype == CLICMD_TYPE)
               g_waypoint_on = TRUE; //just in case
            printfunc(PRINTFUNC_INFO, arg, "autowaypoint is ON\n");
         }
         else
            printfunc(PRINTFUNC_INFO, arg, "autowaypoint is OFF\n");
      }

      return TRUE;
   }
   else if (FStrEq(pcmd, "botweapon"))
   {
      ProcessBotWeaponCommand(cmdtype, printfunc, arg, arg1, arg2, arg3);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_skill_setup"))
   {
      ProcessBotSkillSetupCommand(cmdtype, printfunc, arg, arg1, arg2, arg3);
      return TRUE;
   }
   else if (FStrEq(pcmd, "bot_join_after_player"))
   {
      set_bool_toggle(&bot_join_after_player, arg1, "bot_join_after_player ENABLED\n", "bot_join_after_player DISABLED\n", printfunc, arg);
      return TRUE;
   }
   else if (!stricmp(pcmd, "xaibot") || !stricmp(pcmd, "xai"))
   {
      return ProcessXaibotSubcommand(arg1, arg2, arg3, arg4);
   }
   else if (!stricmp(pcmd, "xai_status") ||
            !stricmp(pcmd, "xai_durum") ||
            !stricmp(pcmd, "xai_durumlar") ||
            !stricmp(pcmd, "xai_help") ||
            !stricmp(pcmd, "xai_surum") ||
            !stricmp(pcmd, "xai_yardim") ||
            !stricmp(pcmd, "xai_menu") ||
            !stricmp(pcmd, "xai_bot_liste") ||
            !stricmp(pcmd, "xai_bot_list") ||
            !stricmp(pcmd, "xai_bot_ekle") ||
            !stricmp(pcmd, "xai_bot_add") ||
            !stricmp(pcmd, "xai_bot_at") ||
            !stricmp(pcmd, "xai_bot_kick") ||
            !stricmp(pcmd, "xai_bot_hepsini_at") ||
            !stricmp(pcmd, "xai_bot_kickall") ||
            !stricmp(pcmd, "xai_bot_temizle") ||
            !stricmp(pcmd, "xai_kurulum") ||
            !stricmp(pcmd, "xai_ayarlar") ||
            !stricmp(pcmd, "xai_komutlar") ||
            !stricmp(pcmd, "xai_ornekler") ||
            !stricmp(pcmd, "xai_sorun_gider") ||
            !stricmp(pcmd, "xai_dosyalar") ||
            !stricmp(pcmd, "xai_yollar") ||
            !stricmp(pcmd, "xai_ozellikler") ||
            !stricmp(pcmd, "xai_hakkinda") ||
            !stricmp(pcmd, "xai_sistem") ||
            !stricmp(pcmd, "xai_menu_bind") ||
            !stricmp(pcmd, "xai_menu_tuslar") ||
            !stricmp(pcmd, "xai_menu_p_bagla"))
   {
      if (!stricmp(pcmd, "xai_komutlar"))
         return ProcessXaibotSubcommand("commands", NULL, NULL);
      if (!stricmp(pcmd, "xai_surum"))
         return ProcessXaibotSubcommand("version", arg1, arg2, arg3);
      if (!stricmp(pcmd, "xai_status") || !stricmp(pcmd, "xai_durum") || !stricmp(pcmd, "xai_durumlar"))
         return ProcessXaibotSubcommand("status", arg1, arg2, arg3);
      if (!stricmp(pcmd, "xai_help") || !stricmp(pcmd, "xai_yardim") || !stricmp(pcmd, "xai_komutlar"))
         return ProcessXaibotSubcommand("help", NULL, NULL);
      if (!stricmp(pcmd, "xai_menu"))
         return ProcessXaibotSubcommand("menu", NULL, NULL);
      if (!stricmp(pcmd, "xai_kurulum"))
         return ProcessXaibotSubcommand("setup", NULL, NULL);
      if (!stricmp(pcmd, "xai_ayarlar"))
         return ProcessXaibotSubcommand("settings", NULL, NULL);
      if (!stricmp(pcmd, "xai_ornekler"))
         return ProcessXaibotSubcommand("examples", NULL, NULL);
      if (!stricmp(pcmd, "xai_sorun_gider"))
         return ProcessXaibotSubcommand("troubleshoot", NULL, NULL);
      if (!stricmp(pcmd, "xai_dosyalar"))
         return ProcessXaibotSubcommand("files", NULL, NULL);
      if (!stricmp(pcmd, "xai_yollar"))
         return ProcessXaibotSubcommand("paths", NULL, NULL);
      if (!stricmp(pcmd, "xai_ozellikler"))
         return ProcessXaibotSubcommand("features", NULL, NULL);
      if (!stricmp(pcmd, "xai_hakkinda"))
         return ProcessXaibotSubcommand("about", NULL, NULL);
      if (!stricmp(pcmd, "xai_sistem"))
         return ProcessXaibotSubcommand("system", NULL, NULL);
      if (!stricmp(pcmd, "xai_bot_liste") || !stricmp(pcmd, "xai_bot_list"))
         return ProcessXaibotSubcommand("bot", "list", arg1, arg2);
      if (!stricmp(pcmd, "xai_bot_ekle") || !stricmp(pcmd, "xai_bot_add"))
         return ProcessXaibotSubcommand("bot", "add", arg1, arg2);
      if (!stricmp(pcmd, "xai_bot_at") || !stricmp(pcmd, "xai_bot_kick"))
         return ProcessXaibotSubcommand("bot", "kick", arg1, arg2);
      if (!stricmp(pcmd, "xai_bot_hepsini_at") || !stricmp(pcmd, "xai_bot_kickall") || !stricmp(pcmd, "xai_bot_temizle"))
         return ProcessXaibotSubcommand("bot", "kickall", arg1, arg2);
      if (!stricmp(pcmd, "xai_menu_bind"))
         return ProcessXaibotSubcommand("menu", arg1, NULL);
      if (!stricmp(pcmd, "xai_menu_tuslar"))
         return ProcessXaibotSubcommand("menu", "tuslar", NULL);
      if (!stricmp(pcmd, "xai_menu_p_bagla"))
         return ProcessXaibotSubcommand("menu", "p-bagla", NULL);
      return TRUE;
   }
   else if (!stricmp(pcmd, "xaibot_menu") ||
            !stricmp(pcmd, "xaibot_reload_config") ||
            !stricmp(pcmd, "xaibot_save_config") ||
            !stricmp(pcmd, "xaibot_status") ||
            !stricmp(pcmd, "xaibot_debug") ||
            !stricmp(pcmd, "xaibot_personalities") ||
            !stricmp(pcmd, "xaibot_atmosphere") ||
            !stricmp(pcmd, "xaibot_groq_status") ||
            !stricmp(pcmd, "xaibot_set") ||
            !stricmp(pcmd, "xai_status") ||
            !stricmp(pcmd, "xai_help") ||
            !stricmp(pcmd, "xai_menu") ||
            !stricmp(pcmd, "xai_reload") ||
            !stricmp(pcmd, "xai_save") ||
            !stricmp(pcmd, "xai_debug") ||
            !stricmp(pcmd, "xai_config") ||
            !stricmp(pcmd, "xai_get") ||
            !stricmp(pcmd, "xai_set") ||
            !stricmp(pcmd, "xai_bot_list") ||
            !stricmp(pcmd, "xai_bot_add") ||
            !stricmp(pcmd, "xai_bot_kick") ||
            !stricmp(pcmd, "xai_bot_kickall") ||
            !stricmp(pcmd, "xai_bot_fill") ||
            !stricmp(pcmd, "xai_bot_auto_on") ||
            !stricmp(pcmd, "xai_spawn_status") ||
            !stricmp(pcmd, "xai_spawn_allowlegacy") ||
            !stricmp(pcmd, "xai_groq_status") ||
            !stricmp(pcmd, "xai_chat_status") ||
            !stricmp(pcmd, "xai_chat_test") ||
            !stricmp(pcmd, "xai_personality_list") ||
            !stricmp(pcmd, "xai_team_status") ||
            !stricmp(pcmd, "xai_version") ||
            !stricmp(pcmd, "xai_errors") ||
            !stricmp(pcmd, "xai_menu_bind"))
   {
      XaibotMenu_Execute(pcmd, arg1, arg2);
      return TRUE;
   }

   return FALSE;
}

#if _DEBUG
static void print_to_client(int, void *arg, char *msg)
{
   ClientPrint((edict_t *)arg, HUD_PRINTNOTIFY, msg);
}
#endif

static int XaiBuildDirectRoot(const char *public_command,
                              char tokens[][128], int *source)
{
   const char *root = public_command;
   if (!root || !tokens || !source) return -1;
   if (*root == '/' || *root == '!') ++root;
   if (!stricmp(root, "xai")) return 0;
   *source = XAI_COMMAND_BIND;
   if (!stricmp(root, "xai-menu"))
   {
      safe_strcopy(tokens[0], sizeof(tokens[0]), "menu");
      return 1;
   }
   if (!stricmp(root, "xai-shop"))
   {
      safe_strcopy(tokens[0], sizeof(tokens[0]), "shop");
      return 1;
   }
   if (!stricmp(root, "xai-magaza"))
   {
      safe_strcopy(tokens[0], sizeof(tokens[0]), "magaza");
      return 1;
   }
   if (!stricmp(root, "xai-cekirdek-yeniden-yukle"))
   {
      safe_strcopy(tokens[0], sizeof(tokens[0]), "cekirdek");
      safe_strcopy(tokens[1], sizeof(tokens[1]), "yeniden-yukle");
      return 2;
   }
   return -1;
}

FORCE_STACK_ALIGN void ClientCommand( edict_t *pEntity )
{
   // only allow custom commands if deathmatch mode and NOT dedicated server and
   // client sending command is the listen server client...

   if (gpGlobals->deathmatch && pEntity &&
       !(pEntity->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
   {
      const char *public_command = CMD_ARGV(0);
      if (public_command && !stricmp(public_command, "menuselect") &&
          XaiGoldsrcMenu_IsActive(pEntity))
      {
         const char *value = CMD_ARGV(1);
         char *end = NULL;
         long selection = value ? strtol(value, &end, 10) : -1;
         char routed[256];
         char tokens[8][128];
         xai_command_context_t context;
         int result;
         XaibotRuntime_ResolveCommandContext(
            pEntity, XAI_COMMAND_MENU, &context);
         if (!value || end == value || (end && *end) ||
             selection < 0 || selection > 10)
            selection = -1;
         result = XaiGoldsrcMenu_HandleSelection(
            pEntity, (int)selection, context.role_level,
            context.human_admin, !stricmp(context.language, "en"),
            routed, sizeof(routed));
         if (result == 2)
         {
            int argc = XaiTokenize(routed, tokens, 8);
            HandleXaiClientCommand(
               pEntity, XAI_COMMAND_MENU, argc, tokens);
         }
         RETURN_META(MRES_SUPERCEDE);
      }
      {
         char tokens[8][128];
         int source = XAI_COMMAND_CLIENT_CONSOLE;
         int argc = XaiBuildDirectRoot(public_command, tokens, &source);
         if (argc >= 0)
         {
            int source_argc = CMD_ARGC();
            for (int i = 1; i < source_argc && argc < 8; ++i)
            {
               const char *value = CMD_ARGV(i);
               if (!value || !value[0]) continue;
               safe_strcopy(tokens[argc], sizeof(tokens[argc]), value);
               ++argc;
            }
            HandleXaiClientCommand(pEntity, source, argc, tokens);
            RETURN_META(MRES_SUPERCEDE);
         }
      }
      if (public_command &&
          (!stricmp(public_command, "say") ||
           !stricmp(public_command, "say_team")))
      {
         const char *chat_text = CMD_ARGS();
         int source = !stricmp(public_command, "say_team") ?
            XAI_COMMAND_TEAM_CHAT : XAI_COMMAND_CHAT;
         if (HandleXaiChatCommand(pEntity, chat_text, source))
            RETURN_META(MRES_SUPERCEDE);
         if (!XaibotRuntime_AllowClientTraffic(pEntity, 1))
         {
            if (g_engfuncs.pfnClientPrintf)
               (*g_engfuncs.pfnClientPrintf)(
                  pEntity, print_console,
                  "XAI: Sohbet hiz siniri veya mute aktif.\n");
            RETURN_META(MRES_SUPERCEDE);
         }
         XaibotFallback_OnHumanChat(pEntity, chat_text);
         if (chat_text &&
             (strstr(chat_text, "yardim") || strstr(chat_text, "help")))
            XaibotRuntime_TeamAction("yardim", pEntity);
      }
   }

#if _DEBUG
   if ((gpGlobals->deathmatch))
   {
      const char *pcmd = CMD_ARGV (0);
      const char *arg1 = CMD_ARGV (1);
      const char *arg2 = CMD_ARGV (2);
      const char *arg3 = CMD_ARGV (3);
      const char *arg4 = CMD_ARGV (4);
      const char *arg5 = CMD_ARGV (5);

      if(ProcessCommand(CLICMD_TYPE, print_to_client, pEntity, pcmd, arg1, arg2, arg3, arg4, arg5))
      {
         RETURN_META (MRES_SUPERCEDE);
      }
      else if (FStrEq(pcmd, "waypoint"))
      {
         if (FStrEq(arg1, "on"))
         {
            g_waypoint_on = TRUE;

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "waypoints are ON\n");
         }
         else if (FStrEq(arg1, "off"))
         {
            g_waypoint_on = FALSE;

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "waypoints are OFF\n");
         }
         else if (FStrEq(arg1, "add"))
         {
            if (!g_waypoint_on)
               g_waypoint_on = TRUE;  // turn waypoints on if off

            WaypointAdd(pEntity);
         }
         else if (FStrEq(arg1, "delete"))
         {
            if (!g_waypoint_on)
               g_waypoint_on = TRUE;  // turn waypoints on if off

            WaypointDelete(pEntity);
         }
         else if (FStrEq(arg1, "save"))
         {
            WaypointSave();

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "waypoints saved\n");
         }
         else if (FStrEq(arg1, "load"))
         {
            if (WaypointLoad(pEntity))
               ClientPrint(pEntity, HUD_PRINTNOTIFY, "waypoints loaded\n");
         }
         else if (FStrEq(arg1, "info"))
         {
            WaypointPrintInfo(pEntity);
         }
         else if (FStrEq(arg1, "update"))
         {
            ClientPrint(pEntity, HUD_PRINTNOTIFY, "updating waypoint tags...\n");

            WaypointUpdate(pEntity);

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "...update done!  (don't forget to save!)\n");
         }
         else
         {
            if (g_waypoint_on)
               ClientPrint(pEntity, HUD_PRINTNOTIFY, "waypoints are ON\n");
            else
               ClientPrint(pEntity, HUD_PRINTNOTIFY, "waypoints are OFF\n");
         }

         RETURN_META (MRES_SUPERCEDE);
      }
      else if (FStrEq(pcmd, "pathwaypoint"))
      {
         if (FStrEq(arg1, "on"))
         {
            g_path_waypoint = TRUE;
            g_waypoint_on = TRUE;  // turn this on just in case

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "pathwaypoint is ON\n");
         }
         else if (FStrEq(arg1, "off"))
         {
            g_path_waypoint = FALSE;

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "pathwaypoint is OFF\n");
         }
         else if (FStrEq(arg1, "enable"))
         {
            g_path_waypoint_enable = TRUE;

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "pathwaypoint is ENABLED\n");
         }
         else if (FStrEq(arg1, "disable"))
         {
            g_path_waypoint_enable = FALSE;

            ClientPrint(pEntity, HUD_PRINTNOTIFY, "pathwaypoint is DISABLED\n");
         }
         else if (FStrEq(arg1, "create1"))
         {
            WaypointCreatePath(pEntity, 1);
         }
         else if (FStrEq(arg1, "create2"))
         {
            WaypointCreatePath(pEntity, 2);
         }
         else if (FStrEq(arg1, "remove1"))
         {
            WaypointRemovePath(pEntity, 1);
         }
         else if (FStrEq(arg1, "remove2"))
         {
            WaypointRemovePath(pEntity, 2);
         }

         RETURN_META (MRES_SUPERCEDE);
      }
      else if (FStrEq(pcmd, "search"))
      {
         edict_t *pent = NULL;
         float radius = 100;
         char str[80];

         ClientPrint(pEntity, HUD_PRINTNOTIFY, "searching...\n");

         while ((pent = UTIL_FindEntityInSphere( pent, pEntity->v.origin, radius )) != NULL)
         {
            safevoid_snprintf(str, sizeof(str), "Found %s at %5.2f %5.2f %5.2f\n",
                       STRING(pent->v.classname),
                       pent->v.origin.x, pent->v.origin.y,
                       pent->v.origin.z);
            ClientPrint(pEntity, HUD_PRINTNOTIFY, str);

            char debug_path[512];
            UTIL_BuildFileName_N(
               debug_path, sizeof(debug_path),
               "addons/xai-system/logs/xai_debug.log", NULL);
            FILE *fp = fopen(debug_path, "a");
            if (fp)
            {
               fprintf(fp, "ClientCommand: search %s", str);
               fclose(fp);
            }
         }

         RETURN_META (MRES_SUPERCEDE);
      }
      else if (FStrEq(pcmd, "botstop"))
      {
         bot_stop = 1;

         RETURN_META (MRES_SUPERCEDE);
      }
      else if (FStrEq(pcmd, "botstart"))
      {
         bot_stop = 0;

         RETURN_META (MRES_SUPERCEDE);
      }
   }
#endif

   RETURN_META (MRES_IGNORED);
}


void FakeClientCommand(edict_t *pBot, const char *arg1, const char *arg2, const char *arg3)
{
   g_argv[0] = 0;
   g_arg1[0] = 0;
   g_arg2[0] = 0;
   g_arg3[0] = 0;

   if (!arg1 || !*arg1)
   {
      return;
   }

   if (!arg2 || !*arg2)
   {
      safe_strcopy(g_argv, sizeof(g_argv), arg1);
      null_terminate_buffer(g_argv, sizeof(g_argv));

      fake_arg_count = 1;
   }
   else if (!arg3 || !*arg3)
   {
      safevoid_snprintf(g_argv, sizeof(g_argv), "%s %s", arg1, arg2);
      null_terminate_buffer(g_argv, sizeof(g_argv));

      fake_arg_count = 2;
   }
   else
   {
      safevoid_snprintf(g_argv, sizeof(g_argv), "%s %s %s", arg1, arg2, arg3);
      null_terminate_buffer(g_argv, sizeof(g_argv));

      fake_arg_count = 3;
   }

   safe_strcopy(g_arg1, sizeof(g_arg1), arg1);
   null_terminate_buffer(g_arg1, sizeof(g_arg1));

   if (arg2 && *arg2)
   {
      safe_strcopy(g_arg2, sizeof(g_arg2), arg2);
      null_terminate_buffer(g_arg2, sizeof(g_arg2));
   }

   if (arg3 && *arg3)
   {
      safe_strcopy(g_arg3, sizeof(g_arg3), arg3);
      null_terminate_buffer(g_arg3, sizeof(g_arg3));
   }

   // allow the MOD DLL to execute the ClientCommand...
   isFakeClientCommand = TRUE;
   MDLL_ClientCommand(pBot);
   isFakeClientCommand = FALSE;
}


static char * parse_next_token(char *cmd_line, int *cmd_index)
{
   if (cmd_line[*cmd_index] != ' ')
      return NULL;
   cmd_line[(*cmd_index)++] = 0;
   char *token = &cmd_line[*cmd_index];
   while (cmd_line[*cmd_index] != ' ' && cmd_line[*cmd_index] != 0)
      (*cmd_index)++;
   return token;
}

static char * cfg_trim_quotes(char *arg)
{
   if (!arg)
      return arg;
   if (!strcmp(arg, "\"\""))
   {
      *arg = 0;
      return arg;
   }
   if (*arg == '\"')
      arg++;
   size_t len = strlen(arg);
   if (len > 0 && arg[len-1] == '\"')
      arg[len-1] = '\0';
   return arg;
}

static void print_to_console_config(int printtype, void *, char * msg)
{
   if(printtype == PRINTFUNC_ERROR)
      UTIL_ConsolePrintf("satir[%d] yapilandirma hatasi: %s", bot_cfg_linenumber, msg);
}


void ProcessBotCfgFile(void)
{
   int ch;
   char cmd_line[256];
   int cmd_index;
   char server_cmd[80], server_cmd_print[80-1];
   char *cmd, *arg1, *arg2, *arg3, *arg4, *arg5;

   if (bot_cfg_pause_time > gpGlobals->time)
      return;

   if (bot_cfg_fp == NULL)
      return;

   cmd_index = 0;
   cmd_line[cmd_index] = 0;

   ch = fgetc(bot_cfg_fp);

   // skip any leading blanks
   while (ch == ' ')
      ch = fgetc(bot_cfg_fp);

   while ((ch != EOF) && (ch != '\r') && (ch != '\n'))
   {
      if (ch == '\t')  // convert tabs to spaces
         ch = ' ';

      cmd_line[cmd_index] = ch;

      ch = fgetc(bot_cfg_fp);

      // skip multiple spaces in input file
      while ((cmd_line[cmd_index] == ' ') &&
             (ch == ' '))
         ch = fgetc(bot_cfg_fp);

      cmd_index++;

      // prevent buffer overflow on long lines
      if (cmd_index >= (int)sizeof(cmd_line) - 1)
         break;
   }

   if (ch == '\r')  // is it a carriage return?
   {
      ch = fgetc(bot_cfg_fp);  // skip the linefeed
   }

   // if reached end of file, then close it
   if (ch == EOF)
   {
      fclose(bot_cfg_fp);

      bot_cfg_fp = NULL;

      bot_cfg_pause_time = 0.0;
   }

   cmd_line[cmd_index] = 0;  // terminate the command line

   // copy the command line to a server command buffer...
   safevoid_snprintf(server_cmd, sizeof(server_cmd), "%s\n", cmd_line);
   safevoid_snprintf(server_cmd_print, sizeof(server_cmd_print), "%s", cmd_line);
   bot_cfg_linenumber++;

   cmd_index = 0;
   cmd = cmd_line;

   // skip command token
   while ((cmd_line[cmd_index] != ' ') && (cmd_line[cmd_index] != 0))
      cmd_index++;

   arg1 = parse_next_token(cmd_line, &cmd_index);
   arg2 = parse_next_token(cmd_line, &cmd_index);
   arg3 = parse_next_token(cmd_line, &cmd_index);
   arg4 = parse_next_token(cmd_line, &cmd_index);
   arg5 = parse_next_token(cmd_line, &cmd_index);

   if ((cmd_line[0] == '#') || (cmd_line[0] == '/' && cmd_line[1] == '/') || (cmd_line[0] == 0))
      return;  // return if comment or blank line

   arg1 = cfg_trim_quotes(arg1);
   arg2 = cfg_trim_quotes(arg2);
   arg3 = cfg_trim_quotes(arg3);
   arg4 = cfg_trim_quotes(arg4);
   arg5 = cfg_trim_quotes(arg5);

   if(ProcessCommand(CFGCMD_TYPE, print_to_console_config, NULL, cmd, arg1, arg2, arg3, arg4, arg5))
      return;

   UTIL_ConsolePrintf("satir[%d] bilinmeyen komut: '%s' (sunucu komutu olarak deneniyor)\n",
                      bot_cfg_linenumber, server_cmd_print);

   SERVER_COMMAND(server_cmd);
   SERVER_EXECUTE();
}


static void print_to_server_output(int, void *, char * msg)
{
   UTIL_ConsolePrintf("%s", msg);
}


FORCE_STACK_ALIGN void xai_ServerCommand (void)
{
   const char *registered_command = CMD_ARGV(0);
   const char *subcommand = CMD_ARGV(1);
   const char *arg1 = CMD_ARGV(2);
   const char *arg2 = CMD_ARGV(3);
   const char *arg3 = CMD_ARGV(4);
   const char *arg4 = CMD_ARGV(5);
   const char *arg5 = CMD_ARGV(6);
   char tokens[8][128];
   int source = XAI_COMMAND_SERVER_CONSOLE;
   edict_t *requester = NULL;
   int argc = XaiBuildDirectRoot(registered_command, tokens, &source);
   if (argc >= 0)
   {
      int source_argc = CMD_ARGC();
      source = XAI_COMMAND_SERVER_CONSOLE;
      if (!IS_DEDICATED_SERVER() && listenserver_edict &&
          !listenserver_edict->free &&
          !(listenserver_edict->v.flags &
            (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      {
         requester = listenserver_edict;
         source = XAI_COMMAND_LISTEN_SERVER_CONSOLE;
      }
      for (int i = 1; i < source_argc && argc < 8; ++i)
      {
         const char *value = CMD_ARGV(i);
         if (!value || !value[0]) continue;
         safe_strcopy(tokens[argc], sizeof(tokens[argc]), value);
         ++argc;
      }
      HandleXaiClientCommand(requester, source, argc, tokens);
      return;
   }
   if (registered_command &&
       (!strnicmp(registered_command, "xai_", 4) ||
        !strnicmp(registered_command, "xaibot_", 7)))
   {
      UTIL_ConsolePrintf(
         "XAI: Eski internal yol devre disi; 'xai ...' kullanin.\n");
      return;
   }
   if(!ProcessCommand(SRVCMD_TYPE, print_to_server_output, NULL,
                      subcommand, arg1, arg2, arg3, arg4, arg5))
   {
      UTIL_ConsolePrintf("Bilinmeyen komut: %s\n", CMD_ARGS());
   }
}
