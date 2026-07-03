#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#ifdef SERVER_EXECUTE
#undef SERVER_EXECUTE
#endif
#ifndef _WIN32
#include <unistd.h>
#endif
#endif

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "bot_func.h"
#include "bot_skill.h"
#include "bot_weapons.h"
#include "safe_snprintf.h"
#include "util.h"
#include "waypoint.h"
#include "xaibot_config.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_groq_key.h"
#include "xaibot_runtime.h"
#include "xaibot_startup.h"
#include "xai_core_utils.h"
#include "xai_goldsrc_menu.h"

#define XAI_BOT_SLOTS 32
#define XAI_SAFE_WAYPOINTS 12
#define XAI_SECTOR_AXIS 4
#define XAI_SECTOR_COUNT (XAI_SECTOR_AXIS * XAI_SECTOR_AXIS)

extern bot_t bots[XAI_BOT_SLOTS];
extern skin_t bot_skins[MAX_SKINS];
extern int number_skins;
extern int default_bot_skill;
extern int num_waypoints;
extern WAYPOINT waypoints[MAX_WAYPOINTS];
extern qboolean is_team_play;
extern qboolean checked_teamplay;

static int g_admin_slot = -1;
static edict_t *g_admin_entity = NULL;
static int g_admin_userid = 0;
static double g_admin_select_at = 0.0;
static double g_next_admin_check = 0.0;
static char g_admin_original_name[BOT_NAME_LEN + 1] = "";
static int g_admin_selection_suspended = 0;
static int g_admin_duplicate_cleanup_count = 0;
static int g_admin_penalty_events = 0;
static int g_admin_last_active_penalties = 0;
static char g_admin_last_event[96] = "harita-baslangici";

static Vector g_last_origins[XAI_BOT_SLOTS];
static double g_last_move_time[XAI_BOT_SLOTS];
static double g_next_recovery_time[XAI_BOT_SLOTS];
static double g_next_target_update[XAI_BOT_SLOTS];
static edict_t *g_last_damage_attacker[XAI_BOT_SLOTS];
static double g_last_damage_time[XAI_BOT_SLOTS];
static char g_target_reason[XAI_BOT_SLOTS][64];
static int g_target_visible[XAI_BOT_SLOTS];
static double g_next_sector_assignment[XAI_BOT_SLOTS];
static int g_sector_assignment[XAI_BOT_SLOTS];
static double g_use_hold_until[XAI_BOT_SLOTS];
static double g_next_use_time[XAI_BOT_SLOTS];
static double g_next_heal_cover[XAI_BOT_SLOTS];
static int g_bhop_direction[XAI_BOT_SLOTS];
static int g_bunny_was_grounded[XAI_BOT_SLOTS];
static double g_bunny_air_started[XAI_BOT_SLOTS];
static double g_bunny_next_jump[XAI_BOT_SLOTS];
static double g_bunny_last_landing[XAI_BOT_SLOTS];
static double g_bunny_last_jump[XAI_BOT_SLOTS];
static float g_bunny_goal_distance[XAI_BOT_SLOTS];
static int g_bunny_boost_applied[XAI_BOT_SLOTS];
static char g_bunny_skip_reason[XAI_BOT_SLOTS][48];
static int g_gauss_boost_state[XAI_BOT_SLOTS];
static double g_gauss_boost_started[XAI_BOT_SLOTS];
static double g_gauss_boost_cooldown[XAI_BOT_SLOTS];
static double g_player_bhop_next[XAI_BOT_SLOTS];
static int g_player_bhop_was_grounded[XAI_BOT_SLOTS];
static double g_player_bhop_last_landing[XAI_BOT_SLOTS];
static double g_player_bhop_last_jump[XAI_BOT_SLOTS];
static double g_bot_shop_next[XAI_BOT_SLOTS];
static int g_bot_shop_purchases[XAI_BOT_SLOTS];
static char g_bot_shop_last_item[XAI_BOT_SLOTS][32];
static double g_dead_since[XAI_BOT_SLOTS];
static int g_corpse_hidden[XAI_BOT_SLOTS];
static double g_next_corpse_scan = 0.0;
static int g_corpse_cleanup_count = 0;
static char g_last_corpse_event[96] = "yok";
static int g_spawn_shield_active[XAI_BOT_SLOTS];
static int g_spawn_shield_last_alive[XAI_BOT_SLOTS];
static double g_spawn_shield_until[XAI_BOT_SLOTS];
static int g_spawn_shield_saved_godmode[XAI_BOT_SLOTS];
static int g_spawn_shield_saved_renderfx[XAI_BOT_SLOTS];
static float g_spawn_shield_saved_renderamt[XAI_BOT_SLOTS];
static Vector g_spawn_shield_saved_rendercolor[XAI_BOT_SLOTS];
static double g_guest_rename_next[XAI_BOT_SLOTS];
static char g_connection_address[XAI_BOT_SLOTS][64];
static char g_bot_profile_name[XAI_BOT_SLOTS][64];
static char g_groq_last_result[256] = "henuz-sonuc-yok";
static char g_groq_last_emitted[256] = "";
static char g_groq_requester_name[64] = "";
static double g_groq_last_emitted_at = -1000.0;

static int g_button_count = 0;
static int g_lift_count = 0;
static int g_door_count = 0;
static int g_tank_count = 0;
static int g_hazard_count = 0;
static int g_hazard_active = 0;
static int g_crossfire_map = 0;
static int g_safe_waypoints[XAI_SAFE_WAYPOINTS];
static int g_safe_waypoint_count = 0;
static int g_override_safe_waypoints[XAI_SAFE_WAYPOINTS];
static int g_override_safe_waypoint_count = 0;
static int g_objective_button_waypoint = -1;
static double g_hazard_started_at = 0.0;
static double g_hazard_ends_at = 0.0;
static char g_hazard_source[64] = "yok";
static edict_t *g_hazard_activator = NULL;
static int g_hazard_activator_userid = 0;
static double g_hazard_activator_time = 0.0;
static int g_hazard_credit_count = 0;
static double g_next_environment_scan = 0.0;
static int g_environment_scan_cursor = 0;
static char g_last_use_event[96] = "yok";

static Vector g_sector_min;
static Vector g_sector_max;
static int g_sector_density[XAI_SECTOR_COUNT];
static int g_overcrowded_sector_count = 0;
static int g_sector_assignment_count = 0;
static double g_next_sector_scan = 0.0;

static int g_last_grant_requested = 0;
static int g_last_grant_succeeded = 0;
static int g_last_grant_switched = 0;
static int g_last_grant_errors = 0;
static char g_last_gauss_tactic[96] = "henuz-yok";
static char g_team_detection_reason[96] = "mp_teamplay-denetlenmedi";
static int g_unknown_team_count = 0;
static char g_install_dll_path[512] = "";
static char g_install_audit_detail[128] = "not-run";
static int g_legacy_directory_present = 0;
static int g_legacy_cfg_present = 0;
static int g_legacy_logo_present = 0;
static int g_legacy_plugin_reference = 0;

static int active_bot(int slot)
{
   return slot >= 0 && slot < XAI_BOT_SLOTS && bots[slot].is_used &&
          bots[slot].pEdict && !bots[slot].pEdict->free &&
          (bots[slot].pEdict->v.flags & FL_FAKECLIENT);
}

static int runtime_player_slot(edict_t *player)
{
   int slot = player ? ENTINDEX(player) - 1 : -1;
   return slot >= 0 && slot < XAI_BOT_SLOTS ? slot : -1;
}

void XaibotRuntime_SetConnectionAddress(edict_t *player,
                                        const char *address)
{
   int slot = runtime_player_slot(player);
   int i;
   if (slot < 0) return;
   g_connection_address[slot][0] = '\0';
   if (!address) return;
   safe_strcopy(g_connection_address[slot],
                sizeof(g_connection_address[slot]), address);
   for (i = 0; g_connection_address[slot][i]; ++i)
   {
      unsigned char c =
         (unsigned char)g_connection_address[slot][i];
      if (c < 32 || c == ';' || c == '"' || c == '\\')
      {
         g_connection_address[slot][i] = '\0';
         break;
      }
   }
   {
      char *colon = strrchr(g_connection_address[slot], ':');
      if (colon && strchr(g_connection_address[slot], '.') &&
          colon[1] >= '0' && colon[1] <= '9')
         *colon = '\0';
   }
}

static void spawn_shield_restore(edict_t *player, int slot)
{
   if (!player || slot < 0 || slot >= XAI_BOT_SLOTS ||
       !g_spawn_shield_active[slot])
      return;
   if (!g_spawn_shield_saved_godmode[slot])
      player->v.flags &= ~FL_GODMODE;
   if (player->v.renderfx == kRenderFxGlowShell &&
       player->v.rendercolor.x == 40.0f &&
       player->v.rendercolor.y == 180.0f &&
       player->v.rendercolor.z == 255.0f)
   {
      player->v.renderfx = g_spawn_shield_saved_renderfx[slot];
      player->v.renderamt = g_spawn_shield_saved_renderamt[slot];
      player->v.rendercolor = g_spawn_shield_saved_rendercolor[slot];
   }
   g_spawn_shield_active[slot] = 0;
   g_spawn_shield_until[slot] = 0.0;
}

static int spawn_shield_allowed(edict_t *player)
{
   if (!player || player->free ||
       !XaibotConfig_GetBool("xai_spawn_shield_enabled", 1))
      return 0;
   if (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT))
      return XaibotConfig_GetBool("xai_spawn_shield_bots", 1);
   return XaibotConfig_GetBool("xai_spawn_shield_humans", 1);
}

static void spawn_shield_activate(edict_t *player, double extra_seconds)
{
   int slot = runtime_player_slot(player);
   double seconds;
   double maximum;
   double now = UTIL_GetSecs();
   if (slot < 0 || !spawn_shield_allowed(player) ||
       player->v.health <= 0 || player->v.deadflag != DEAD_NO)
      return;
   seconds = XaibotConfig_GetFloat("xai_spawn_shield_seconds", 5.0f);
   maximum = XaibotConfig_GetFloat(
      "xai_spawn_shield_max_seconds", 15.0f);
   if (seconds < 0.1) seconds = 0.1;
   if (maximum < 0.1) maximum = 0.1;
   if (maximum > 30.0) maximum = 30.0;
   seconds += extra_seconds;
   if (seconds > maximum) seconds = maximum;
   if (g_spawn_shield_active[slot])
      spawn_shield_restore(player, slot);
   g_spawn_shield_saved_godmode[slot] =
      !!(player->v.flags & FL_GODMODE);
   g_spawn_shield_saved_renderfx[slot] = player->v.renderfx;
   g_spawn_shield_saved_renderamt[slot] = player->v.renderamt;
   g_spawn_shield_saved_rendercolor[slot] = player->v.rendercolor;
   player->v.flags |= FL_GODMODE;
   if (XaibotConfig_GetBool("xai_spawn_shield_visual_glow", 1))
   {
      player->v.renderfx = kRenderFxGlowShell;
      player->v.renderamt = 18.0f;
      player->v.rendercolor = Vector(40.0f, 180.0f, 255.0f);
   }
   g_spawn_shield_active[slot] = 1;
   g_spawn_shield_until[slot] = now + seconds;
   g_spawn_shield_last_alive[slot] = 1;
}

static void spawn_shield_tick(edict_t *player)
{
   int slot = runtime_player_slot(player);
   int alive;
   if (slot < 0 || !player || player->free) return;
   alive = player->v.health > 0 && player->v.deadflag == DEAD_NO;
   if (!alive)
   {
      spawn_shield_restore(player, slot);
      g_spawn_shield_last_alive[slot] = 0;
      return;
   }
   if (!g_spawn_shield_last_alive[slot])
      spawn_shield_activate(player, 0.0);
   g_spawn_shield_last_alive[slot] = 1;
   if (g_spawn_shield_active[slot] &&
       UTIL_GetSecs() >= g_spawn_shield_until[slot])
      spawn_shield_restore(player, slot);
}

void XaibotRuntime_OnPlayerSpawn(edict_t *player)
{
   int slot = runtime_player_slot(player);
   if (slot < 0 || !player || player->free) return;
   spawn_shield_restore(player, slot);
   if (XaibotConfig_GetBool("xai_system_platform_services", 0) &&
       !(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return;
   g_bot_shop_purchases[slot] = 0;
   g_bot_shop_next[slot] = UTIL_GetSecs() + 5.0;
   g_spawn_shield_last_alive[slot] = 0;
   spawn_shield_activate(player, 0.0);
}

void XaibotRuntime_OnClientCommandStart(edict_t *player,
                                        unsigned short buttons)
{
   int slot = runtime_player_slot(player);
   int cancel = buttons & (IN_ATTACK | IN_ATTACK2);
   if (slot < 0 || !g_spawn_shield_active[slot]) return;
   if (!XaibotConfig_GetBool(
          "xai_spawn_shield_disable_on_attack", 1))
      cancel = 0;
   if ((buttons & IN_USE) &&
       XaibotConfig_GetBool("xai_spawn_shield_disable_on_use", 0))
      cancel = 1;
   if (cancel) spawn_shield_restore(player, slot);
}

int XaibotRuntime_SpawnShieldActive(edict_t *player)
{
   int slot = runtime_player_slot(player);
   return slot >= 0 && g_spawn_shield_active[slot];
}

int XaibotRuntime_SpawnShieldRemaining(edict_t *player)
{
   int slot = runtime_player_slot(player);
   double remaining;
   if (slot < 0 || !g_spawn_shield_active[slot]) return 0;
   remaining = g_spawn_shield_until[slot] - UTIL_GetSecs();
   return remaining > 0.0 ? (int)(remaining + 0.999) : 0;
}

static const char *live_name(int slot)
{
   const char *name;
   if (!active_bot(slot)) return "";
   name = bots[slot].pEdict->v.netname ?
          STRING(bots[slot].pEdict->v.netname) : "";
   return name && name[0] ? name : bots[slot].name;
}

static int first_active_bot(void)
{
   int i;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (active_bot(i))
         return i;
   return -1;
}

static int find_bot(const char *name)
{
   int i;
   char *end = NULL;
   long numeric;
   if (!name || !name[0]) return -1;
   numeric = strtol(name, &end, 10);
   if (end != name && *end == '\0')
   {
      if (numeric >= 1 && numeric <= XAI_BOT_SLOTS &&
          active_bot((int)numeric - 1))
         return (int)numeric - 1;
      if (numeric >= 0 && numeric < XAI_BOT_SLOTS &&
          active_bot((int)numeric))
         return (int)numeric;
   }
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (active_bot(i) &&
          ((!stricmp(live_name(i), name)) ||
           (bots[i].name[0] && !stricmp(bots[i].name, name))))
         return i;
   return -1;
}

static void rename_bot(int slot, const char *name)
{
   char *info;
   if (!active_bot(slot) || !name || !name[0]) return;
   info = GET_INFOKEYBUFFER(bots[slot].pEdict);
   SET_CLIENT_KEYVALUE(ENTINDEX(bots[slot].pEdict), info, "name",
                       const_cast<char *>(name));
   safe_strcopy(bots[slot].name, sizeof(bots[slot].name), name);
}

static int starts_with(const char *text, const char *prefix)
{
   size_t length;
   if (!text || !prefix || !prefix[0]) return 0;
   length = strlen(prefix);
   return !strnicmp(text, prefix, length);
}

static int contains_case_insensitive(const char *text, const char *needle)
{
   char lhs[192];
   char rhs[64];
   int i;
   if (!text || !needle) return 0;
   safe_strcopy(lhs, sizeof(lhs), text);
   safe_strcopy(rhs, sizeof(rhs), needle);
   for (i = 0; lhs[i]; ++i) lhs[i] = (char)tolower((unsigned char)lhs[i]);
   for (i = 0; rhs[i]; ++i) rhs[i] = (char)tolower((unsigned char)rhs[i]);
   return strstr(lhs, rhs) != NULL;
}

static int has_hazard_word(const char *text)
{
   static const char *const words[] = {
      "nuke", "blast", "kill", "apocalypse", "apoc", "radiation",
      "atomic", "bomb", "deton", NULL
   };
   int i;
   if (!text) return 0;
   for (i = 0; words[i]; ++i)
      if (contains_case_insensitive(text, words[i]))
         return 1;
   return 0;
}

static int has_safe_word(const char *text)
{
   return contains_case_insensitive(text, "bunker") ||
          contains_case_insensitive(text, "shelter") ||
          contains_case_insensitive(text, "safe");
}

static void add_safe_waypoint(int waypoint)
{
   XaiCore_AddUniqueIndex(
      waypoint, num_waypoints, g_safe_waypoints,
      &g_safe_waypoint_count, XAI_SAFE_WAYPOINTS);
}

static int target_chain_is_hazard_bounded(edict_t *entity, int depth,
                                          int *budget)
{
   const char *target;
   edict_t *child = NULL;
   if (!entity || entity->free || depth > 3 ||
       !budget || *budget <= 0)
      return 0;
   if (has_hazard_word(entity->v.targetname ?
                       STRING(entity->v.targetname) : "") ||
       has_hazard_word(entity->v.target ? STRING(entity->v.target) : ""))
      return 1;
   target = entity->v.target ? STRING(entity->v.target) : "";
   if (!target || !target[0] || !g_engfuncs.pfnFindEntityByString) return 0;
   while ((child = g_engfuncs.pfnFindEntityByString(
              child, "targetname", target)) != NULL && !child->free)
   {
      const char *classname = child->v.classname ?
                              STRING(child->v.classname) : "";
      if (--(*budget) < 0) return 0;
      if (has_hazard_word(child->v.targetname ?
                          STRING(child->v.targetname) : "") ||
          has_hazard_word(child->v.target ? STRING(child->v.target) : "") ||
          (!stricmp(classname, "multi_manager") &&
           (g_crossfire_map ||
            target_chain_is_hazard_bounded(
               child, depth + 1, budget))) ||
          target_chain_is_hazard_bounded(
             child, depth + 1, budget))
         return 1;
   }
   return 0;
}

static int target_chain_is_hazard(edict_t *entity, int depth)
{
   int budget = 64;
   return target_chain_is_hazard_bounded(entity, depth, &budget);
}

static void calculate_sector_bounds(void)
{
   int i;
   int found = 0;
   g_sector_min = Vector(0, 0, 0);
   g_sector_max = Vector(0, 0, 0);
   for (i = 0; i < num_waypoints; ++i)
   {
      if (waypoints[i].flags & W_FL_DELETED) continue;
      if (!found)
      {
         g_sector_min = g_sector_max = waypoints[i].origin;
         found = 1;
      }
      else
      {
         if (waypoints[i].origin.x < g_sector_min.x)
            g_sector_min.x = waypoints[i].origin.x;
         if (waypoints[i].origin.y < g_sector_min.y)
            g_sector_min.y = waypoints[i].origin.y;
         if (waypoints[i].origin.x > g_sector_max.x)
            g_sector_max.x = waypoints[i].origin.x;
         if (waypoints[i].origin.y > g_sector_max.y)
            g_sector_max.y = waypoints[i].origin.y;
      }
   }
}

static int sector_for_origin(const Vector &origin)
{
   float width = g_sector_max.x - g_sector_min.x;
   float height = g_sector_max.y - g_sector_min.y;
   int x;
   int y;
   if (width < 1.0f || height < 1.0f) return 0;
   x = (int)(((origin.x - g_sector_min.x) / width) * XAI_SECTOR_AXIS);
   y = (int)(((origin.y - g_sector_min.y) / height) * XAI_SECTOR_AXIS);
   if (x < 0) x = 0;
   if (y < 0) y = 0;
   if (x >= XAI_SECTOR_AXIS) x = XAI_SECTOR_AXIS - 1;
   if (y >= XAI_SECTOR_AXIS) y = XAI_SECTOR_AXIS - 1;
   return y * XAI_SECTOR_AXIS + x;
}

static void update_sector_density(void)
{
   int i;
   int limit = XaibotConfig_GetInt("sector_overcrowd_limit", 4);
   memset(g_sector_density, 0, sizeof(g_sector_density));
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (active_bot(i))
         ++g_sector_density[sector_for_origin(bots[i].pEdict->v.origin)];
   g_overcrowded_sector_count = 0;
   for (i = 0; i < XAI_SECTOR_COUNT; ++i)
      if (g_sector_density[i] > limit)
         ++g_overcrowded_sector_count;
}

static void discover_covered_safe_waypoints(void)
{
   int i;
   int step;
   if (g_safe_waypoint_count > 0 || num_waypoints <= 0) return;
   step = num_waypoints / (XAI_SAFE_WAYPOINTS * 3);
   if (step < 1) step = 1;
   for (i = 0; i < num_waypoints &&
               g_safe_waypoint_count < XAI_SAFE_WAYPOINTS; i += step)
   {
      TraceResult tr;
      Vector start;
      Vector end;
      if (waypoints[i].flags & W_FL_DELETED) continue;
      start = waypoints[i].origin + Vector(0, 0, 24);
      end = start + Vector(0, 0, 768);
      UTIL_TraceLine(start, end, ignore_monsters, NULL, &tr);
      if (tr.flFraction < 0.45f)
         add_safe_waypoint(i);
   }
}

void XaibotRuntime_LoadMapOverrides(void)
{
   char relative[256];
   char path[512];
   const char *map_name =
      gpGlobals && gpGlobals->mapname ? STRING(gpGlobals->mapname) : "";
   FILE *file;
   char line[256];
   g_override_safe_waypoint_count = 0;
   if (!map_name || !map_name[0]) return;
   safevoid_snprintf(relative, sizeof(relative),
                     "addons/xai-system/configs/maps/%s.cfg", map_name);
   UTIL_BuildFileName_N(path, sizeof(path), relative, NULL);
   file = fopen(path, "rb");
   if (!file) return;
   while (fgets(line, sizeof(line), file) &&
          g_override_safe_waypoint_count < XAI_SAFE_WAYPOINTS)
   {
      int waypoint = -1;
      float x, y, z;
      char *comment = strchr(line, '#');
      if (comment) *comment = '\0';
      if (sscanf(line, " safe_waypoint = %d", &waypoint) == 1 ||
          sscanf(line, "safe_waypoint=%d", &waypoint) == 1)
      {
         if (waypoint >= 0 && waypoint < num_waypoints &&
             !(waypoints[waypoint].flags & W_FL_DELETED))
            g_override_safe_waypoints[
               g_override_safe_waypoint_count++] = waypoint;
      }
      else if (sscanf(line, " safe_origin = %f %f %f", &x, &y, &z) == 3 ||
               sscanf(line, "safe_origin=%f %f %f", &x, &y, &z) == 3)
      {
         waypoint = WaypointFindNearest(Vector(x, y, z), NULL, 1600);
         if (waypoint >= 0)
            g_override_safe_waypoints[
               g_override_safe_waypoint_count++] = waypoint;
      }
   }
   fclose(file);
}

static void activate_hazard(const char *source)
{
   double now = UTIL_GetSecs();
   int seconds = XaibotConfig_GetInt(
      "hazard_countdown_estimate_seconds", 60);
   int was_active = g_hazard_active;
   if (seconds < 10) seconds = 10;
   if (seconds > 180) seconds = 180;
   g_hazard_active = 1;
   g_hazard_started_at = now;
   g_hazard_ends_at = now + seconds;
   safe_strcopy(g_hazard_source, sizeof(g_hazard_source),
                source && source[0] ? source : "harita-tetikleyicisi");
   if (!was_active)
   {
      int speaker = g_admin_slot >= 0 ? g_admin_slot : first_active_bot();
      safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                   "tehlike-uyarisi");
      if (speaker >= 0)
         XaibotFallback_TryStrategy(
            &bots[speaker], XAIBOT_STRATEGY_HAZARD_WARNING, 1);
   }
}

static int scan_environment(void)
{
   int processed = 0;
   const char *map_name;
   if (!gpGlobals || gpGlobals->maxEntities <= 0)
      return 1;

   map_name = gpGlobals->mapname ? STRING(gpGlobals->mapname) : "";
   if (g_environment_scan_cursor <= gpGlobals->maxClients ||
       g_environment_scan_cursor >= gpGlobals->maxEntities)
   {
      g_environment_scan_cursor = gpGlobals->maxClients + 1;
      g_button_count = g_lift_count = g_door_count = 0;
      g_tank_count = g_hazard_count = 0;
      g_crossfire_map = map_name && !stricmp(map_name, "crossfire");
      g_safe_waypoint_count = 0;
      g_objective_button_waypoint = -1;
      calculate_sector_bounds();
   }

   while (g_environment_scan_cursor < gpGlobals->maxEntities &&
          processed++ < 128)
   {
      edict_t *entity = INDEXENT(g_environment_scan_cursor++);
      const char *classname;
      const char *targetname;
      const char *target;
      int waypoint;
      if (!entity || entity->free) continue;
      classname = entity->v.classname ? STRING(entity->v.classname) : "";
      targetname = entity->v.targetname ?
                   STRING(entity->v.targetname) : "";
      target = entity->v.target ? STRING(entity->v.target) : "";

      if (!stricmp(classname, "func_button") ||
          !stricmp(classname, "func_rot_button") ||
          !stricmp(classname, "button_target"))
         ++g_button_count;
      else if (!stricmp(classname, "func_plat") ||
               !stricmp(classname, "func_train") ||
               !stricmp(classname, "func_tracktrain"))
         ++g_lift_count;
      else if (!stricmp(classname, "func_door") ||
               !stricmp(classname, "func_door_rotating"))
         ++g_door_count;
      else if (!stricmp(classname, "func_tank") ||
               !stricmp(classname, "func_tankmortar") ||
               !stricmp(classname, "func_tankrocket"))
         ++g_tank_count;
      else if (!stricmp(classname, "trigger_hurt") ||
               !stricmp(classname, "env_explosion") ||
               !stricmp(classname, "env_beam"))
         ++g_hazard_count;

      if (has_safe_word(targetname) || has_safe_word(target))
      {
         waypoint = WaypointFindNearest(
            FIsClassname(entity, "func_door") ||
            FIsClassname(entity, "func_button") ?
            VecBModelOrigin(entity) : entity->v.origin,
            entity, 1200);
         add_safe_waypoint(waypoint);
      }

      if ((!stricmp(classname, "func_button") ||
           !stricmp(classname, "func_rot_button") ||
           !stricmp(classname, "button_target")) &&
          target_chain_is_hazard(entity, 0))
      {
         waypoint = WaypointFindNearest(
            VecBModelOrigin(entity), entity, 1200);
         if (g_objective_button_waypoint < 0)
            g_objective_button_waypoint = waypoint;
      }

      if (!stricmp(classname, "multi_manager") &&
          (has_hazard_word(targetname) || has_hazard_word(target)) &&
          entity->v.nextthink > gpGlobals->time &&
          entity->v.nextthink <= gpGlobals->time + 180.0f)
         activate_hazard("multi-manager");
   }

   if (g_environment_scan_cursor < gpGlobals->maxEntities)
      return 0;
   discover_covered_safe_waypoints();
   for (int override_index = 0;
        override_index < g_override_safe_waypoint_count;
        ++override_index)
      add_safe_waypoint(g_override_safe_waypoints[override_index]);
   g_environment_scan_cursor = 0;
   return 1;
}

static void clean_duplicate_admin_prefixes(void)
{
   const char *prefix;
   size_t prefix_length;
   int i;
   if (!XaibotConfig_GetBool("bot_admin_duplicate_cleanup", 1)) return;
   prefix = XaibotConfig_GetString("bot_admin_prefix", "Admin-");
   if (!prefix || !prefix[0]) return;
   prefix_length = strlen(prefix);
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      const char *name;
      char cleaned[BOT_NAME_LEN + 1];
      if (!active_bot(i) || i == g_admin_slot) continue;
      name = live_name(i);
      if (!starts_with(name, prefix)) continue;
      while (starts_with(name, prefix)) name += prefix_length;
      if (!name[0])
         safevoid_snprintf(cleaned, sizeof(cleaned), "XAI-Bot-%d", i + 1);
      else
         safe_strcopy(cleaned, sizeof(cleaned), name);
      rename_bot(i, cleaned);
      ++g_admin_duplicate_cleanup_count;
      safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                   "yinelenen-admin-on-eki-temizlendi");
   }
}

static void invalidate_admin(const char *reason, int delayed)
{
   g_admin_slot = -1;
   g_admin_entity = NULL;
   g_admin_userid = 0;
   g_admin_original_name[0] = '\0';
   g_admin_selection_suspended = 0;
   g_admin_select_at = UTIL_GetSecs() +
      (delayed ? XaibotConfig_GetInt(
          "bot_admin_select_delay_seconds", 60) : 0);
   safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                reason ? reason : "admin-gecersiz");
}

static void validate_admin(void)
{
   const char *prefix = XaibotConfig_GetString("bot_admin_prefix", "Admin-");
   if (g_admin_slot < 0)
   {
      clean_duplicate_admin_prefixes();
      return;
   }
   if (!active_bot(g_admin_slot) ||
       bots[g_admin_slot].pEdict != g_admin_entity ||
       (g_admin_userid > 0 && bots[g_admin_slot].userid != g_admin_userid))
   {
      invalidate_admin("admin-atildi-veya-gecersiz",
         XaibotConfig_GetBool("bot_admin_reselect_on_kick", 1));
      clean_duplicate_admin_prefixes();
      return;
   }
   if (XaibotConfig_GetBool("bot_admin_reselect_on_rename", 1) &&
       !starts_with(live_name(g_admin_slot), prefix))
   {
      invalidate_admin("admin-haricen-yeniden-adlandirildi", 1);
      clean_duplicate_admin_prefixes();
      return;
   }
   g_admin_selection_suspended =
      XaibotConfig_GetBool(
         "bot_admin_selection_suspended_after_pick", 1);
   clean_duplicate_admin_prefixes();
}

static int relation_same_team(edict_t *left, edict_t *right, int *known)
{
   char left_team[MAX_TEAMNAME_LENGTH];
   char right_team[MAX_TEAMNAME_LENGTH];
   int bg_known = 0;
   int bg_same = XaibotRuntime_AreFriendly(
      left, right, &bg_known);
   if (bg_known)
   {
      if (known) *known = 1;
      return bg_same;
   }
   if (known) *known = 1;
   if (!is_team_play) return 0;
   if (!left || !right)
   {
      if (known) *known = 0;
      return 0;
   }
   if (left->v.team > 0 && right->v.team > 0)
      return left->v.team == right->v.team;
   UTIL_GetTeam(left, left_team, sizeof(left_team));
   UTIL_GetTeam(right, right_team, sizeof(right_team));
   if (!left_team[0] || !right_team[0])
   {
      if (known) *known = 0;
      return 0;
   }
   return !stricmp(left_team, right_team);
}

static void update_team_detection_status(void)
{
   int i;
   g_unknown_team_count = 0;
   if (!checked_teamplay)
      safe_strcopy(g_team_detection_reason,
                   sizeof(g_team_detection_reason),
                   "mp_teamplay-henuz-denetlenmedi");
   else if (!is_team_play)
      safe_strcopy(g_team_detection_reason,
                   sizeof(g_team_detection_reason), "mp_teamplay-kapali");
   else
   {
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
      {
         char team[MAX_TEAMNAME_LENGTH];
         if (!active_bot(i)) continue;
         UTIL_GetTeam(bots[i].pEdict, team, sizeof(team));
         if (bots[i].pEdict->v.team <= 0 && !team[0])
            ++g_unknown_team_count;
      }
      safe_strcopy(g_team_detection_reason,
         sizeof(g_team_detection_reason),
         g_unknown_team_count ?
            "oyuncu-modeli-ve-team-alani-bos" :
            "mp_teamplay-ve-model/team-alani");
   }
}

static float reaction_delay_seconds(void)
{
   const char *difficulty = XaibotConfig_GetString(
      "bot_difficulty", "normal");
   int milliseconds;
   if (!stricmp(difficulty, "easy"))
      milliseconds = XaibotConfig_GetInt("reaction_easy_ms", 500);
   else if (!stricmp(difficulty, "hard"))
      milliseconds = XaibotConfig_GetInt("reaction_hard_ms", 100);
   else if (!stricmp(difficulty, "impossible"))
      milliseconds = XaibotConfig_GetInt("reaction_impossible_ms", 25);
   else
      milliseconds = XaibotConfig_GetInt("reaction_normal_ms", 250);
   if (milliseconds < 0) milliseconds = 0;
   if (milliseconds > 2000) milliseconds = 2000;
   return milliseconds / 1000.0f;
}

static void set_priority_enemy(bot_t *bot, edict_t *enemy, int emergency)
{
   if (!bot || !enemy || enemy->free || !IsAlive(enemy)) return;
   if (bot->pBotEnemy != enemy)
   {
      bot->pBotEnemy = enemy;
      bot->f_bot_see_enemy_time = gpGlobals->time;
      bot->v_bot_see_enemy_origin = enemy->v.origin;
      bot->waypoint_goal = -1;
      bot->wpt_goal_type = WPT_GOAL_ENEMY;
      XaibotFallback_TryStrategy(
         bot, XAIBOT_STRATEGY_ENEMY_SPOTTED, 0);
   }
   bot->f_reaction_target_time = gpGlobals->time +
      (emergency ? reaction_delay_seconds() * 0.35f :
                   reaction_delay_seconds());
}

static void update_threat(bot_t *bot, int slot)
{
   edict_t *best = NULL;
   float best_score = -FLT_MAX;
   float best_distance = FLT_MAX;
   float current_distance = FLT_MAX;
   int current_visible = 0;
   int current_valid = 0;
   int close_distance = XaibotConfig_GetInt(
      "visible_close_enemy_distance", 640);
   int i;
   int hz = XaibotConfig_GetInt("target_update_hz", 30);
   double now = UTIL_GetSecs();
   if (!XaibotConfig_GetBool("combat_ai_enabled", 1)) return;
   if (hz < 5) hz = 5;
   if (hz > 60) hz = 60;
   if (now < g_next_target_update[slot]) return;
   g_next_target_update[slot] = now + 1.0 / hz;
   if (close_distance < 96) close_distance = 96;
   if (close_distance > 1600) close_distance = 1600;

   if (bot->pBotEnemy && !bot->pBotEnemy->free &&
       IsAlive(bot->pBotEnemy))
   {
      int known = 0;
      current_valid = 1;
      if (is_team_play &&
          XaibotConfig_GetBool("team_friendly_target_block", 1) &&
          (relation_same_team(
              bot->pEdict, bot->pBotEnemy, &known) || !known))
         current_valid = 0;
      if (current_valid)
      {
         Vector current_target = bot->pBotEnemy->v.origin +
                                 bot->pBotEnemy->v.view_ofs * 0.5f;
         current_distance =
            (current_target - bot->pEdict->v.origin).Length();
         current_visible = FVisibleEnemy(
            current_target, bot->pEdict, bot->pBotEnemy);
      }
   }
   if (!current_valid)
      bot->pBotEnemy = NULL;

   for (i = 1; gpGlobals && i <= gpGlobals->maxClients; ++i)
   {
      edict_t *candidate = INDEXENT(i);
      Vector target;
      float distance;
      float score;
      int known = 0;
      int attacking;
      if (!candidate || candidate->free || candidate == bot->pEdict ||
          !IsAlive(candidate) || (candidate->v.flags & FL_PROXY))
         continue;
      if (is_team_play &&
          XaibotConfig_GetBool("team_friendly_target_block", 1))
      {
         int same = relation_same_team(
            bot->pEdict, candidate, &known);
         if (same || !known) continue;
      }
      target = candidate->v.origin + candidate->v.view_ofs * 0.5f;
      distance = (target - bot->pEdict->v.origin).Length();
      attacking = !!(candidate->v.button & (IN_ATTACK | IN_ATTACK2));
      if (!FVisibleEnemy(target, bot->pEdict, candidate))
         continue;
      if (!FInViewCone(target, bot->pEdict) &&
          !(XaibotConfig_GetBool(
               "visible_close_enemy_retarget", 1) &&
            distance <= close_distance) &&
          !(attacking && distance < 700.0f) &&
          candidate != g_last_damage_attacker[slot])
         continue;
      score = 5000.0f - distance;
      if (attacking) score += 3500.0f;
      if (candidate == bot->pBotEnemy) score += 500.0f;
      if (candidate == g_last_damage_attacker[slot] &&
          now - g_last_damage_time[slot] < 3.0)
         score += 9000.0f;
      if (score > best_score)
      {
         best = candidate;
         best_score = score;
         best_distance = distance;
      }
   }
   g_target_visible[slot] = best ? 1 : current_visible;
   if (!best)
   {
      safe_strcopy(g_target_reason[slot],
                   sizeof(g_target_reason[slot]),
                   current_visible ? "mevcut-hedef-gorunur" :
                                     "gorunur-hedef-yok");
      return;
   }

   {
      int attacker = best == g_last_damage_attacker[slot] &&
                     now - g_last_damage_time[slot] < 3.0;
      int attacking = !!(best->v.button & (IN_ATTACK | IN_ATTACK2));
      int stale = !current_visible &&
                  bot->f_bot_see_enemy_time < gpGlobals->time - 0.35f;
      int close_emergency =
         XaibotConfig_GetBool("visible_close_enemy_retarget", 1) &&
         best_distance <= close_distance &&
         (!current_visible || best_distance + 96.0f < current_distance);
      if (best == bot->pBotEnemy ||
          XaiCore_ShouldRetarget(
             bot->pBotEnemy != NULL, current_visible, current_distance,
             best_distance, attacking, attacker, stale,
             XaibotConfig_GetBool("visible_close_enemy_retarget", 1),
             (float)close_distance))
      {
         safe_strcopy(g_target_reason[slot],
            sizeof(g_target_reason[slot]),
            attacker ? "son-saldirgan" :
            close_emergency ? "yakin-gorunur-acil-hedef" :
            attacking ? "ates-eden-gorunur-hedef" :
            stale ? "gizli-bayat-hedef-degistirildi" :
            "en-yuksek-gorunur-tehdit");
         set_priority_enemy(bot, best, attacker || close_emergency);
      }
   }
}

static int find_safe_goal(bot_t *bot)
{
   int i;
   int best = -1;
   float best_distance = FLT_MAX;
   for (i = 0; i < g_safe_waypoint_count; ++i)
   {
      int waypoint = g_safe_waypoints[i];
      float distance;
      if (waypoint < 0 || waypoint >= num_waypoints ||
          (waypoints[waypoint].flags & W_FL_DELETED))
         continue;
      distance = (waypoints[waypoint].origin -
                  bot->pEdict->v.origin).Length();
      if (distance < best_distance)
      {
         best = waypoint;
         best_distance = distance;
      }
   }
   return best;
}

static int choose_waypoint_in_sector(int sector, int slot)
{
   int candidates[64];
   int count = 0;
   int i;
   int start = num_waypoints > 0 ?
               (slot * 37 + g_sector_assignment_count * 11) %
               num_waypoints : 0;
   for (i = 0; i < num_waypoints && count < 64; ++i)
   {
      int waypoint = (start + i) % num_waypoints;
      if (waypoints[waypoint].flags & W_FL_DELETED) continue;
      if (sector_for_origin(waypoints[waypoint].origin) == sector)
         candidates[count++] = waypoint;
   }
   return count ? candidates[RANDOM_LONG2(0, count - 1)] : -1;
}

static void assign_spread_goal(bot_t *bot, int slot)
{
   int current_sector;
   int min_density = 999;
   int options[XAI_SECTOR_COUNT];
   int option_count = 0;
   int sector;
   int goal;
   double now = UTIL_GetSecs();
   if (!XaibotConfig_GetBool("map_spread_enabled", 1) ||
       !XaibotConfig_GetBool("sector_roam_enabled", 1) ||
       num_waypoints <= 0 || now < g_next_sector_assignment[slot])
      return;
   current_sector = sector_for_origin(bot->pEdict->v.origin);
   if (g_sector_density[current_sector] <=
          XaibotConfig_GetInt("sector_overcrowd_limit", 4) &&
       bot->waypoint_goal >= 0)
      return;
   for (sector = 0; sector < XAI_SECTOR_COUNT; ++sector)
   {
      if (g_sector_density[sector] < min_density)
      {
         min_density = g_sector_density[sector];
         option_count = 0;
         options[option_count++] = sector;
      }
      else if (g_sector_density[sector] == min_density)
         options[option_count++] = sector;
   }
   if (!option_count) return;
   sector = options[(slot + g_sector_assignment_count) % option_count];
   goal = choose_waypoint_in_sector(sector, slot);
   if (goal < 0) return;
   bot->waypoint_goal = goal;
   bot->wpt_goal_type = WPT_GOAL_LOCATION;
   bot->f_waypoint_goal_time = gpGlobals->time;
   bot->f_pause_time = 0.0f;
   g_sector_assignment[slot] = sector;
   g_next_sector_assignment[slot] = now + 10.0 + (slot % 4);
   ++g_sector_assignment_count;
   XaibotFallback_TryStrategy(
      bot, XAIBOT_STRATEGY_MAP_SPREAD, 0);
}

static void recover_idle_bot(bot_t *bot, int slot)
{
   int goal = -1;
   if (num_waypoints > 0)
      goal = WaypointFindRandomGoal(bot->pEdict, 0);
   bot->waypoint_goal = goal;
   bot->wpt_goal_type = goal >= 0 ? WPT_GOAL_LOCATION : WPT_GOAL_NONE;
   bot->f_waypoint_goal_time = gpGlobals->time;
   bot->f_look_for_waypoint_time = gpGlobals->time;
   bot->f_pause_time = 0.0f;
   bot->pBotPickupItem = NULL;
   bot->pEdict->v.ideal_yaw = UTIL_WrapAngle(
      bot->pEdict->v.ideal_yaw + RANDOM_FLOAT2(75.0f, 180.0f));
   BotFixIdealYaw(bot->pEdict);
   g_next_recovery_time[slot] = UTIL_GetSecs() +
      XaibotConfig_GetInt("bot_stuck_recovery_seconds", 3);
}

static void handle_hazard(bot_t *bot, int slot)
{
   int goal;
   int remaining;
   int emergency;
   int last_resort;
   if (!g_hazard_active ||
       !XaibotConfig_GetBool("hazard_awareness_enabled", 1))
      return;
   remaining = XaibotRuntime_HazardSecondsRemaining();
   emergency = remaining <=
      XaibotConfig_GetInt("hazard_emergency_seconds", 10);
   last_resort = remaining <=
      XaibotConfig_GetInt("hazard_last_resort_seconds", 5);

   goal = find_safe_goal(bot);
   if (goal >= 0)
   {
      bot->waypoint_goal = goal;
      bot->wpt_goal_type = WPT_GOAL_LOCATION;
      bot->f_waypoint_goal_time = gpGlobals->time;
      bot->f_pause_time = 0.0f;
      bot->pBotPickupItem = NULL;
      XaibotFallback_TryStrategy(
         bot, XAIBOT_STRATEGY_BUNKER_CALL, 0);
   }
   else if (UTIL_GetSecs() >= g_next_recovery_time[slot])
      recover_idle_bot(bot, slot);

   bot->f_move_speed = bot->f_max_speed;
   if (emergency)
   {
      bot->f_pause_time = 0.0f;
   }
   if (last_resort &&
       XaibotConfig_GetBool("gauss_hazard_escape_enabled", 1) &&
       bot->current_weapon.iId == VALVE_WEAPON_GAUSS)
      safe_strcopy(g_last_gauss_tactic, sizeof(g_last_gauss_tactic),
                   "tehlike-son-care-rotasi-degerlendirildi");
}

static void handle_gauss_hazard_boost(bot_t *bot, int slot)
{
   int goal;
   double now = UTIL_GetSecs();
   Vector destination;
   Vector route;
   float distance;
   if (!g_hazard_active ||
       XaibotRuntime_HazardSecondsRemaining() >
          XaibotConfig_GetInt("hazard_last_resort_seconds", 5) ||
       !XaibotConfig_GetBool("gauss_strategic_movement_enabled", 1) ||
       !XaibotConfig_GetBool("gauss_hazard_escape_enabled", 1) ||
       bot->current_weapon.iId != VALVE_WEAPON_GAUSS ||
       bot->pEdict->v.health <
          XaibotConfig_GetInt("gauss_jump_min_health", 60))
      return;

   if (g_gauss_boost_state[slot] == 1)
   {
      if (now - g_gauss_boost_started[slot] < 0.65)
      {
         bot->pEdict->v.button |= IN_ATTACK2;
         bot->f_move_speed = 0.0f;
         return;
      }
      g_gauss_boost_state[slot] = 2;
      g_gauss_boost_cooldown[slot] = now +
         XaibotConfig_GetInt("gauss_jump_cooldown_seconds", 8);
      safe_strcopy(g_last_gauss_tactic, sizeof(g_last_gauss_tactic),
                   "nuke-son-care-kontrollu-recoil");
      return; /* button release fires the charged shot */
   }
   if (g_gauss_boost_state[slot] == 2)
   {
      g_gauss_boost_state[slot] = 0;
      return;
   }
   if (now < g_gauss_boost_cooldown[slot]) return;

   goal = find_safe_goal(bot);
   if (goal < 0) return;
   route = waypoints[goal].origin - bot->pEdict->v.origin;
   distance = route.Length();
   if (distance < 700.0f) return; /* normal route is still plausible */
   route = route.Normalize();
   destination = bot->pEdict->v.origin + route * 240.0f;
   {
      TraceResult clear_trace;
      TraceResult floor_trace;
      Vector aim_point;
      Vector aim_angle;
      UTIL_TraceLine(bot->pEdict->v.origin + Vector(0, 0, 24),
                     destination + Vector(0, 0, 24),
                     ignore_monsters, bot->pEdict, &clear_trace);
      UTIL_TraceLine(destination + Vector(0, 0, 64),
                     destination - Vector(0, 0, 256),
                     ignore_monsters, bot->pEdict, &floor_trace);
      if (clear_trace.flFraction < 0.95f ||
          floor_trace.flFraction >= 1.0f)
         return;
      aim_point = bot->pEdict->v.origin - route * 256.0f -
                  Vector(0, 0, 160);
      aim_angle = UTIL_VecToAngles(
         aim_point - GetGunPosition(bot->pEdict));
      bot->pEdict->v.ideal_yaw = UTIL_WrapAngle(aim_angle.y);
      bot->pEdict->v.idealpitch = UTIL_WrapAngle(aim_angle.x);
      BotFixIdealYaw(bot->pEdict);
      BotFixIdealPitch(bot->pEdict);
   }
   g_gauss_boost_state[slot] = 1;
   g_gauss_boost_started[slot] = now;
   bot->pEdict->v.button |= IN_ATTACK2;
   bot->f_move_speed = 0.0f;
   XaibotFallback_TryStrategy(
      bot, XAIBOT_STRATEGY_GAUSS_TACTIC, 0);
}

static void handle_objective_button(bot_t *bot, int slot)
{
   double now = UTIL_GetSecs();
   if (g_hazard_active || g_objective_button_waypoint < 0 ||
       !XaibotConfig_GetBool("objective_button_seek_enabled", 1) ||
       bot->pBotEnemy || (slot % 4) != 0)
      return;
   if (bot->waypoint_goal < 0 && now >= g_next_sector_assignment[slot])
   {
      bot->waypoint_goal = g_objective_button_waypoint;
      bot->wpt_goal_type = WPT_GOAL_LOCATION;
      bot->f_waypoint_goal_time = gpGlobals->time;
      g_next_sector_assignment[slot] = now + 15.0;
      XaibotFallback_TryStrategy(
         bot, XAIBOT_STRATEGY_OBJECTIVE_MOVE, 0);
   }
}

static void handle_use_hold(bot_t *bot, int slot)
{
   double now = UTIL_GetSecs();
   if (now < g_use_hold_until[slot])
   {
      bot->pEdict->v.button |= IN_USE;
      bot->f_move_speed = 0.0f;
      bot->f_strafe_direction = 0.0f;
      return;
   }
   if (bot->b_use_button &&
       bot->f_use_button_time > gpGlobals->time - 0.10f &&
       now >= g_next_use_time[slot])
   {
      float hold = XaibotConfig_GetFloat("use_key_hold_seconds", 0.35f);
      if (hold < 0.10f) hold = 0.10f;
      if (hold > 1.0f) hold = 1.0f;
      g_use_hold_until[slot] = now + hold;
      g_next_use_time[slot] = now +
         XaibotConfig_GetFloat("use_cooldown_seconds", 3.0f);
      bot->pEdict->v.button |= IN_USE;
      safevoid_snprintf(g_last_use_event, sizeof(g_last_use_event),
                        "%s dugme/asansor kullandi", live_name(slot));
      XaibotFallback_TryStrategy(
         bot, XAIBOT_STRATEGY_ENVIRONMENT_USE, 0);
   }
}

static void handle_strategic_bhop(bot_t *bot, int slot)
{
   int strategic = 0;
   int was_grounded = g_bunny_was_grounded[slot];
   float goal_distance = 0.0f;
   double now = UTIL_GetSecs();
   g_bunny_boost_applied[slot] = 0;
   g_bunny_goal_distance[slot] = 0.0f;
   if (!XaibotConfig_GetBool("bhop_enabled", 1) ||
       !XaibotConfig_GetBool(
          "bot_bunny_enabled",
          XaibotConfig_GetBool("bot_bhop_enabled", 1)))
   {
      bot->pEdict->v.button &= ~(IN_JUMP | IN_DUCK);
      g_bunny_was_grounded[slot] = bot->b_on_ground ? 1 : 0;
      g_bunny_air_started[slot] = 0.0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]), "disabled");
      return;
   }
   if (bot->b_on_ladder)
   {
      bot->pEdict->v.button &= ~(IN_JUMP | IN_DUCK);
      g_bunny_was_grounded[slot] = bot->b_on_ground ? 1 : 0;
      g_bunny_air_started[slot] = 0.0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]), "ladder");
      return;
   }
   if (bot->b_in_water)
   {
      bot->pEdict->v.button &= ~(IN_JUMP | IN_DUCK);
      g_bunny_was_grounded[slot] = bot->b_on_ground ? 1 : 0;
      g_bunny_air_started[slot] = 0.0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]), "water");
      return;
   }
   if (bot->b_use_button || bot->b_use_health_station ||
       bot->b_use_HEV_station)
   {
      bot->pEdict->v.button &= ~(IN_JUMP | IN_DUCK);
      g_bunny_was_grounded[slot] = bot->b_on_ground ? 1 : 0;
      g_bunny_air_started[slot] = 0.0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]), "use-interaction");
      return;
   }
   if (!FNullEnt(bot->pEdict->v.groundentity) &&
       !bot->pEdict->v.groundentity->v.velocity.is_zero_vector())
   {
      bot->pEdict->v.button &= ~(IN_JUMP | IN_DUCK);
      g_bunny_was_grounded[slot] = bot->b_on_ground ? 1 : 0;
      g_bunny_air_started[slot] = 0.0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]), "elevator");
      return;
   }
   if (bot->waypoint_goal >= 0 && bot->waypoint_goal < num_waypoints)
      goal_distance = (waypoints[bot->waypoint_goal].origin -
                       bot->pEdict->v.origin).Length();
   g_bunny_goal_distance[slot] = goal_distance;
   if (g_hazard_active &&
       XaibotConfig_GetBool("bot_bhop_hazard_escape_enabled", 1) &&
       goal_distance > 180.0f)
      strategic = 1;
   else if (goal_distance >=
            XaibotConfig_GetInt(
               "bot_bunny_min_goal_distance",
               XaibotConfig_GetInt("bot_bhop_min_goal_distance", 900)))
      strategic = 1;
   else if (bot->pBotEnemy &&
            XaibotConfig_GetBool("bot_bhop_combat_dodge_enabled", 1))
   {
      float enemy_distance = (bot->pBotEnemy->v.origin -
                              bot->pEdict->v.origin).Length();
      strategic = enemy_distance >= 320.0f && enemy_distance <= 900.0f;
   }
   if (!strategic)
   {
      g_bunny_was_grounded[slot] = bot->b_on_ground ? 1 : 0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]),
                   "not-strategic");
      return;
   }

   if (bot->b_on_ground)
   {
      float horizontal = Vector(bot->pEdict->v.velocity.x,
                                bot->pEdict->v.velocity.y, 0).Length();
      float cap = bot->f_max_speed *
         XaibotConfig_GetFloat("bot_bunny_speed_cap", 1.35f);
      float boost = XaibotConfig_GetFloat(
         "bhop_micro_boost_scale", 1.035f);
      if (!was_grounded)
         g_bunny_last_landing[slot] = now;
      if (horizontal < 80.0f)
         safe_strcopy(g_bunny_skip_reason[slot],
                      sizeof(g_bunny_skip_reason[slot]), "stuck-or-slow");
      else if (now < g_bunny_next_jump[slot])
         safe_strcopy(g_bunny_skip_reason[slot],
                      sizeof(g_bunny_skip_reason[slot]), "cooldown");
      else if (!XaibotConfig_GetBool("bot_bunny_auto_rejump", 1))
         safe_strcopy(g_bunny_skip_reason[slot],
                      sizeof(g_bunny_skip_reason[slot]),
                      "auto-rejump-disabled");
      else
      {
         if (boost < 1.0f) boost = 1.0f;
         if (boost > 1.05f) boost = 1.05f;
         if (XaibotConfig_GetBool("bhop_speed_gain_enabled", 1) &&
             horizontal < cap)
         {
            float applied = boost;
            if (horizontal * applied > cap)
               applied = cap / horizontal;
            bot->pEdict->v.velocity.x *= applied;
            bot->pEdict->v.velocity.y *= applied;
            g_bunny_boost_applied[slot] = applied > 1.0001f;
         }
         /* Clear the game-DLL jump latch before RunPlayerMove. */
         bot->pEdict->v.oldbuttons &= ~IN_JUMP;
         bot->pEdict->v.button |= IN_JUMP;
         g_bunny_last_jump[slot] = now;
         g_bunny_next_jump[slot] = now + 0.08;
         safe_strcopy(g_bunny_skip_reason[slot],
                      sizeof(g_bunny_skip_reason[slot]),
                      was_grounded ? "ground-rejump" : "landing-rejump");
         XaibotFallback_TryStrategy(
            bot, XAIBOT_STRATEGY_BHOP_FAST_MOVE, 0);
      }
      g_bunny_was_grounded[slot] = 1;
   }
   else
   {
      Vector velocity = bot->pEdict->v.velocity;
      float horizontal = Vector(velocity.x, velocity.y, 0).Length();
      float cap = bot->f_max_speed *
         XaibotConfig_GetFloat("bot_bunny_speed_cap",
            XaibotConfig_GetFloat("bhop_speed_cap_scale", 1.35f));
      if (g_bunny_was_grounded[slot])
         g_bunny_air_started[slot] = now;
      g_bunny_was_grounded[slot] = 0;
      safe_strcopy(g_bunny_skip_reason[slot],
                   sizeof(g_bunny_skip_reason[slot]),
                   "airborne-carry");
      if (XaibotConfig_GetBool("bot_bunny_duck_timing", 1) &&
          now - g_bunny_air_started[slot] >= 0.10 &&
          now - g_bunny_air_started[slot] <= 0.28)
         bot->pEdict->v.button |= IN_DUCK;
      if (horizontal > cap && horizontal > 0.0f)
      {
         float scale = cap / horizontal;
         bot->pEdict->v.velocity.x *= scale;
         bot->pEdict->v.velocity.y *= scale;
      }
   }
}

static void poll_groq_response(void)
{
   char response[256];
   char tagged[256];
   int result = XaibotGroq_PollResponse(response, sizeof(response));
   int speaker;
   double now;
   if (result <= 0 || !response[0]) return;
   if (g_groq_requester_name[0])
   {
      safevoid_snprintf(tagged, sizeof(tagged), "@%s %s",
                        g_groq_requester_name, response);
      safe_strcopy(response, sizeof(response), tagged);
   }
   g_groq_requester_name[0] = '\0';
   safe_strcopy(g_groq_last_result, sizeof(g_groq_last_result), response);
   if (!XaibotConfig_GroqEnabled())
      return;
   now = UTIL_GetSecs();
   if (!strcmp(response, g_groq_last_emitted) &&
       now - g_groq_last_emitted_at <
          XaibotConfig_GetInt("chat_global_cooldown_seconds", 8))
      return;
   speaker = g_admin_slot >= 0 ? g_admin_slot : first_active_bot();
   if (speaker < 0) return;
   safe_strcopy(bots[speaker].bot_say_msg,
                sizeof(bots[speaker].bot_say_msg), response);
   bots[speaker].b_bot_say = TRUE;
   bots[speaker].f_bot_say = gpGlobals->time + 0.10f;
   safe_strcopy(g_groq_last_emitted, sizeof(g_groq_last_emitted),
                response);
   g_groq_last_emitted_at = now;
}

void XaibotRuntime_SetGroqRequester(edict_t *player)
{
   const char *name = player && player->v.netname ?
      STRING(player->v.netname) : "";
   safe_strcopy(g_groq_requester_name,
                sizeof(g_groq_requester_name), name);
   for (int i = 0; g_groq_requester_name[i]; ++i)
      if ((unsigned char)g_groq_requester_name[i] < 32 ||
          g_groq_requester_name[i] == '\r' ||
          g_groq_requester_name[i] == '\n')
         g_groq_requester_name[i] = ' ';
}

const char *XaibotRuntime_GroqLastResult(void)
{
   return g_groq_last_result;
}

static void handle_corpse_cleanup(double now, int immediate)
{
   int i;
   int enabled = XaibotConfig_GetBool(
      "xai_corpse_cleanup_enabled", 1);
   int delay = XaibotConfig_GetInt(
      "xai_corpse_cleanup_delay_seconds", 3);
   if (!gpGlobals || !enabled) return;
   if (delay < 0) delay = 0;
   if (delay > 120) delay = 120;
   for (i = 1; i <= gpGlobals->maxClients && i <= XAI_BOT_SLOTS; ++i)
   {
      edict_t *player = INDEXENT(i);
      int slot = i - 1;
      int is_bot;
      if (!player || player->free)
      {
         g_dead_since[slot] = 0.0;
         g_corpse_hidden[slot] = 0;
         continue;
      }
      is_bot = !!(player->v.flags & FL_FAKECLIENT);
      if ((is_bot &&
           !XaibotConfig_GetBool("xai_corpse_cleanup_bots", 1)) ||
          (!is_bot &&
           !XaibotConfig_GetBool("xai_corpse_cleanup_players", 1)))
         continue;
      if (IsAlive(player))
      {
         if (g_corpse_hidden[slot])
         {
            player->v.effects &= ~EF_NODRAW;
            g_corpse_hidden[slot] = 0;
         }
         g_dead_since[slot] = 0.0;
         continue;
      }
      if (g_dead_since[slot] <= 0.0)
         g_dead_since[slot] = now;
      if (!g_corpse_hidden[slot] &&
          (immediate || now - g_dead_since[slot] >= delay))
      {
         /*
          * Never free a client edict.  EF_NODRAW is the portable Metamod
          * fallback: it hides only the dead client model and is cleared on
          * respawn.  Client-side gib/tempentity corpses remain game-DLL owned.
          */
         player->v.effects |= EF_NODRAW;
         g_corpse_hidden[slot] = 1;
         ++g_corpse_cleanup_count;
         safevoid_snprintf(g_last_corpse_event,
            sizeof(g_last_corpse_event), "slot-%d-gizlendi", i);
      }
   }
}

void XaibotRuntime_Init(void)
{
   int i;
   double now = UTIL_GetSecs();
   g_admin_slot = -1;
   g_admin_entity = NULL;
   g_admin_userid = 0;
   g_admin_select_at = 0.0;
   g_next_admin_check = 0.0;
   g_admin_original_name[0] = '\0';
   g_admin_selection_suspended = 0;
   g_admin_duplicate_cleanup_count = 0;
   g_admin_penalty_events = 0;
   g_admin_last_active_penalties = 0;
   safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                "harita-baslangici");
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      g_last_origins[i] = Vector(0, 0, 0);
      g_last_move_time[i] = now;
      g_next_recovery_time[i] = 0.0;
      g_next_target_update[i] = 0.0;
      g_last_damage_attacker[i] = NULL;
      g_last_damage_time[i] = -10000.0;
      safe_strcopy(g_target_reason[i], sizeof(g_target_reason[i]),
                   "henuz-taranmadi");
      g_target_visible[i] = 0;
      g_next_sector_assignment[i] = 0.0;
      g_sector_assignment[i] = -1;
      g_use_hold_until[i] = 0.0;
      g_next_use_time[i] = 0.0;
      g_next_heal_cover[i] = 0.0;
      g_bhop_direction[i] = (i & 1) ? 1 : -1;
      g_bunny_was_grounded[i] = 0;
      g_bunny_air_started[i] = 0.0;
      g_bunny_next_jump[i] = 0.0;
      g_bunny_last_landing[i] = 0.0;
      g_bunny_last_jump[i] = 0.0;
      g_bunny_goal_distance[i] = 0.0f;
      g_bunny_boost_applied[i] = 0;
      safe_strcopy(g_bunny_skip_reason[i],
                   sizeof(g_bunny_skip_reason[i]), "not-run");
      g_gauss_boost_state[i] = 0;
      g_gauss_boost_started[i] = 0.0;
      g_gauss_boost_cooldown[i] = 0.0;
      g_player_bhop_next[i] = 0.0;
      g_player_bhop_was_grounded[i] = 0;
      g_player_bhop_last_landing[i] = 0.0;
      g_player_bhop_last_jump[i] = 0.0;
      g_bot_shop_next[i] = 0.0;
      g_bot_shop_purchases[i] = 0;
      safe_strcopy(g_bot_shop_last_item[i],
                   sizeof(g_bot_shop_last_item[i]), "none");
      g_bot_profile_name[i][0] = '\0';
      g_dead_since[i] = 0.0;
      g_corpse_hidden[i] = 0;
      g_spawn_shield_active[i] = 0;
      g_spawn_shield_last_alive[i] = 0;
      g_spawn_shield_until[i] = 0.0;
      g_spawn_shield_saved_godmode[i] = 0;
      g_guest_rename_next[i] = 0.0;
   }
   g_button_count = g_lift_count = g_door_count = 0;
   g_tank_count = g_hazard_count = g_hazard_active = 0;
   g_crossfire_map = 0;
   g_safe_waypoint_count = 0;
   g_objective_button_waypoint = -1;
   g_hazard_started_at = g_hazard_ends_at = 0.0;
   g_hazard_activator = NULL;
   g_hazard_activator_userid = 0;
   g_hazard_activator_time = 0.0;
   g_hazard_credit_count = 0;
   safe_strcopy(g_hazard_source, sizeof(g_hazard_source), "yok");
   g_next_environment_scan = 0.0;
   g_environment_scan_cursor = 0;
   g_next_sector_scan = 0.0;
   g_sector_assignment_count = 0;
   g_overcrowded_sector_count = 0;
   g_next_corpse_scan = 0.0;
   g_corpse_cleanup_count = 0;
   safe_strcopy(g_last_corpse_event, sizeof(g_last_corpse_event), "yok");
   safe_strcopy(g_last_use_event, sizeof(g_last_use_event), "yok");
   safe_strcopy(g_last_gauss_tactic, sizeof(g_last_gauss_tactic),
                "henuz-yok");
   safe_strcopy(g_groq_last_result, sizeof(g_groq_last_result),
                "henuz-sonuc-yok");
   g_groq_last_emitted[0] = '\0';
   g_groq_requester_name[0] = '\0';
   g_groq_last_emitted_at = -1000.0;
   if (XaibotStartup_State()->waypoints_loaded)
      calculate_sector_bounds();
}

int XaibotRuntime_AdminSelect(int immediate)
{
   int candidates[XAI_BOT_SLOTS];
   int count = 0;
   int i;
   char renamed[BOT_NAME_LEN + 1];
   char original[BOT_NAME_LEN + 1];
   const char *prefix;
   size_t prefix_length;
   if (!XaibotStartup_RuntimeReady())
      return -1;
   validate_admin();
   if (g_admin_slot >= 0)
   {
      int active_penalties = XaibotRuntime_AdminPenaltyCount();
      if (active_penalties > g_admin_last_active_penalties)
      {
         safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                      "otomatik-spam-cezasi");
         XaibotFallback_TryStrategy(
            &bots[g_admin_slot],
            XAIBOT_STRATEGY_ADMIN_MODERATION, 1);
      }
      else if (g_overcrowded_sector_count > 0)
      {
         safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                      "asiri-kume-uyarisi");
         XaibotFallback_TryStrategy(
            &bots[g_admin_slot], XAIBOT_STRATEGY_ADMIN_WARNING, 0);
      }
      g_admin_last_active_penalties = active_penalties;
   }
   if (!XaibotConfig_GetBool("bot_admin_enabled", 1)) return -1;
   if (g_admin_slot >= 0) return g_admin_slot;
   if (!immediate && UTIL_GetSecs() < g_admin_select_at) return -1;
   clean_duplicate_admin_prefixes();
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (active_bot(i))
         candidates[count++] = i;
   if (!count) return -1;

   g_admin_slot = candidates[RANDOM_LONG2(0, count - 1)];
   g_admin_entity = bots[g_admin_slot].pEdict;
   g_admin_userid = bots[g_admin_slot].userid;
   prefix = XaibotConfig_GetString("bot_admin_prefix", "Admin-");
   if (!prefix || !prefix[0]) prefix = "Admin-";
   prefix_length = strlen(prefix);
   safe_strcopy(original, sizeof(original), live_name(g_admin_slot));
   while (starts_with(original, prefix))
      memmove(original, original + prefix_length,
              strlen(original + prefix_length) + 1);
   if (!original[0])
      safevoid_snprintf(original, sizeof(original), "XAI-Bot-%d",
                        g_admin_slot + 1);
   safe_strcopy(g_admin_original_name, sizeof(g_admin_original_name),
                original);
   safevoid_snprintf(renamed, sizeof(renamed), "%s%s", prefix, original);
   rename_bot(g_admin_slot, renamed);
   g_admin_selection_suspended =
      XaibotConfig_GetBool(
         "bot_admin_selection_suspended_after_pick", 1);
   safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                "admin-secildi");
   XaibotFallback_TryStrategy(
      &bots[g_admin_slot], XAIBOT_STRATEGY_ADMIN_MODERATION, 1);
   return g_admin_slot;
}

void XaibotRuntime_AdminReset(void)
{
   if (g_admin_slot >= 0 && active_bot(g_admin_slot) &&
       g_admin_original_name[0])
      rename_bot(g_admin_slot, g_admin_original_name);
   invalidate_admin("admin-sifirlandi", 1);
}

int XaibotRuntime_AdminSlot(void)
{
   validate_admin();
   return g_admin_slot;
}

const char *XaibotRuntime_AdminName(void)
{
   validate_admin();
   return g_admin_slot < 0 ? "" : live_name(g_admin_slot);
}

int XaibotRuntime_AdminEntityValid(void)
{
   validate_admin();
   return g_admin_slot >= 0 && active_bot(g_admin_slot) &&
          bots[g_admin_slot].pEdict == g_admin_entity;
}

int XaibotRuntime_AdminSelectionSuspended(void)
{
   validate_admin();
   return g_admin_selection_suspended;
}

int XaibotRuntime_AdminDuplicateCleanupCount(void)
{
   return g_admin_duplicate_cleanup_count;
}

int XaibotRuntime_AdminPenaltyCount(void)
{
   int count = 0;
   int i;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (active_bot(i) &&
          XaibotFallback_GetPenaltySeconds(&bots[i]) > 0)
         ++count;
   return count;
}

const char *XaibotRuntime_AdminLastEvent(void)
{
   return g_admin_last_event;
}

int XaibotRuntime_SetPenalty(const char *bot_name, int minutes)
{
   int slot = find_bot(bot_name);
   if (slot < 0) return 0;
   if (minutes < 1) minutes = 1;
   if (minutes > 10) minutes = 10;
   XaibotFallback_SetPenalty(&bots[slot], minutes * 60);
   ++g_admin_penalty_events;
   safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                "sohbet-cezasi-uygulandi");
   if (g_admin_slot >= 0 && active_bot(g_admin_slot))
      XaibotFallback_TryTrigger(&bots[g_admin_slot],
                                XAIBOT_FALLBACK_EVENT_SPAM_PENALTY, 1);
   return 1;
}

int XaibotRuntime_ClearPenalty(const char *bot_name)
{
   int slot = find_bot(bot_name);
   if (slot < 0) return 0;
   XaibotFallback_ClearPenalty(&bots[slot]);
   safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                "sohbet-cezasi-kaldirildi");
   return 1;
}

int XaibotRuntime_SetDifficulty(const char *difficulty)
{
   int bot_skill;
   int configured_skill;
   int i;
   if (!difficulty) return 0;
   if (!stricmp(difficulty, "easy"))
   {
      bot_skill = 4;
      configured_skill = 5;
      difficulty = "easy";
   }
   else if (!stricmp(difficulty, "normal"))
   {
      bot_skill = 2;
      configured_skill = 3;
      difficulty = "normal";
   }
   else if (!stricmp(difficulty, "hard"))
   {
      bot_skill = 1;
      configured_skill = 2;
      difficulty = "hard";
   }
   else if (!stricmp(difficulty, "impossible"))
   {
      bot_skill = 0;
      configured_skill = 1;
      difficulty = "impossible";
   }
   else return 0;

   XaibotConfig_SetString("bot_difficulty", difficulty);
   default_bot_skill = configured_skill;

   skill_settings[4].react_delay_min = 0.48f;
   skill_settings[4].react_delay_max = 0.60f;
   skill_settings[4].ping_emu_position_varitation = 28.0f;
   skill_settings[2].react_delay_min = 0.20f;
   skill_settings[2].react_delay_max = 0.30f;
   skill_settings[2].ping_emu_position_varitation = 12.0f;
   skill_settings[1].react_delay_min = 0.075f;
   skill_settings[1].react_delay_max = 0.125f;
   skill_settings[1].ping_emu_position_varitation = 4.0f;
   skill_settings[0].react_delay_min = 0.015f;
   skill_settings[0].react_delay_max = 0.035f;
   skill_settings[0].ping_emu_position_varitation = 1.0f;

   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (active_bot(i))
      {
         bots[i].bot_skill = bot_skill;
         bots[i].f_reaction_target_time =
            gpGlobals->time + reaction_delay_seconds();
      }
   return 1;
}

const char *XaibotRuntime_Difficulty(void)
{
   return XaibotConfig_GetString("bot_difficulty", "normal");
}

int XaibotRuntime_TeamAction(const char *action, edict_t *requester)
{
   int i;
   int chosen = -1;
   float best_distance = FLT_MAX;
   if (!XaibotStartup_RuntimeReady() ||
       !XaibotConfig_GetBool("teamplay_support_enabled", 1) ||
       !XaibotConfig_GetBool("team_assist_enabled", 1) || !action)
      return 0;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      float distance;
      int known = 0;
      if (!active_bot(i) || bots[i].pBotEnemy) continue;
      if (requester && is_team_play &&
          !relation_same_team(bots[i].pEdict, requester, &known))
         continue;
      distance = requester ?
         (bots[i].pEdict->v.origin - requester->v.origin).Length() :
         (float)i;
      if (distance < best_distance &&
          distance <= XaibotConfig_GetInt("team_assist_radius", 1800))
      {
         best_distance = distance;
         chosen = i;
      }
   }
   if (chosen < 0) return 0;
   if (requester && num_waypoints > 0)
   {
      int goal = WaypointFindNearest(requester, 1024);
      if (goal >= 0)
      {
         bots[chosen].waypoint_goal = goal;
         bots[chosen].wpt_goal_type = WPT_GOAL_LOCATION;
         bots[chosen].f_waypoint_goal_time = gpGlobals->time;
      }
   }
   bots[chosen].f_pause_time = 0.0f;
   XaibotFallback_TryStrategy(
      &bots[chosen], XAIBOT_STRATEGY_TEAM_ASSIST, 1);
   safe_strcopy(g_admin_last_event, sizeof(g_admin_last_event),
                "takim-yardimi-yonlendirildi");
   return 1;
}

int XaibotRuntime_AssignTeam(const char *target, const char *team)
{
   int changed = 0;
   int i;
   if (!XaibotStartup_RuntimeReady() ||
       !target || !target[0] || !team || !team[0] ||
       strlen(team) >= MAX_TEAMNAME_LENGTH)
      return 0;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      char *info;
      if (!active_bot(i) ||
          (stricmp(target, "all") && i != find_bot(target)))
         continue;
      info = GET_INFOKEYBUFFER(bots[i].pEdict);
      SET_CLIENT_KEYVALUE(ENTINDEX(bots[i].pEdict), info, "model",
                          const_cast<char *>(team));
      safe_strcopy(bots[i].skin, sizeof(bots[i].skin), team);
      ++changed;
      if (stricmp(target, "all")) break;
   }
   update_team_detection_status();
   return changed;
}

int XaibotRuntime_BalanceTeams(void)
{
   char teams[8][MAX_TEAMNAME_LENGTH];
   int counts[8] = {0};
   const char *list = CVAR_GET_STRING("mp_teamlist");
   const char *p = list;
   int team_count = 0;
   int i;
   if (!gpGlobals || !list || !list[0]) return 0;
   while (*p && team_count < 8)
   {
      int length = 0;
      while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';') ++p;
      while (*p && *p != ' ' && *p != '\t' &&
             *p != ',' && *p != ';')
      {
         if (length < MAX_TEAMNAME_LENGTH - 1)
            teams[team_count][length++] = *p;
         ++p;
      }
      teams[team_count][length] = '\0';
      if (length) ++team_count;
   }
   if (team_count < 2) return 0;
   for (i = 1; i <= gpGlobals->maxClients; ++i)
   {
      edict_t *player = INDEXENT(i);
      const char *model;
      int team;
      if (!player || player->free ||
          (player->v.flags & FL_FAKECLIENT))
         continue;
      model = INFOKEY_VALUE(GET_INFOKEYBUFFER(player), "model");
      for (team = 0; team < team_count; ++team)
         if (model && !stricmp(model, teams[team]))
         {
            ++counts[team];
            break;
         }
   }
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      int team;
      int chosen = 0;
      char *info;
      if (!active_bot(i)) continue;
      for (team = 1; team < team_count; ++team)
         if (counts[team] < counts[chosen])
            chosen = team;
      info = GET_INFOKEYBUFFER(bots[i].pEdict);
      SET_CLIENT_KEYVALUE(ENTINDEX(bots[i].pEdict), info, "model",
                          teams[chosen]);
      safe_strcopy(bots[i].skin, sizeof(bots[i].skin),
                   teams[chosen]);
      ++counts[chosen];
   }
   update_team_detection_status();
   return team_count;
}

const char *XaibotRuntime_TeamDetectionReason(void)
{
   update_team_detection_status();
   return g_team_detection_reason;
}

int XaibotRuntime_UnknownTeamCount(void)
{
   update_team_detection_status();
   return g_unknown_team_count;
}

void XaibotRuntime_StartFrame(void)
{
   double now = UTIL_GetSecs();
   int first;
   int wants_entity_scan;
   if (!XaibotStartup_RuntimeReady() ||
       !XaibotConfig_IsEnabled())
      return;
   XaibotRuntime_EnterpriseTick();
   if (g_hazard_active && now >= g_hazard_ends_at)
      XaibotRuntime_HazardClear();
   if (now >= g_next_corpse_scan)
   {
      g_next_corpse_scan = now + 0.25;
      handle_corpse_cleanup(now, 0);
   }
   if (now >= g_next_environment_scan)
   {
      wants_entity_scan =
         XaibotConfig_GetBool("environment_use_enabled", 0) ||
         XaibotConfig_GetBool("hazard_awareness_enabled", 0) ||
         XaibotConfig_GetBool("crossfire_nuke_awareness", 0);
      if (wants_entity_scan)
      {
         int completed = scan_environment();
         g_next_environment_scan = now + (completed ? 2.0 : 0.05);
         XaibotStartup_RecordEntityScan(1);
      }
      else
      {
         g_next_environment_scan = now + 2.0;
         XaibotStartup_RecordEntityScan(0);
      }
   }
   if (now >= g_next_sector_scan)
   {
      g_next_sector_scan = now + 1.0;
      update_sector_density();
      update_team_detection_status();
   }
   poll_groq_response();
   if (now < g_next_admin_check) return;
   g_next_admin_check = now + 1.0;
   validate_admin();
   first = first_active_bot();
   if (first < 0)
   {
      g_admin_select_at = 0.0;
      return;
   }
   if (g_admin_select_at <= 0.0)
      g_admin_select_at = now +
         XaibotConfig_GetInt("bot_admin_select_delay_seconds", 60);
   XaibotRuntime_AdminSelect(0);
}

void XaibotRuntime_BotThink(bot_t *bot, float moved_distance)
{
   int slot;
   double now;
   if (!XaibotStartup_RuntimeReady() ||
       !XaibotConfig_IsEnabled() || !bot || !bot->pEdict ||
       bot->pEdict->free)
      return;
   slot = (int)(bot - bots);
   if (slot < 0 || slot >= XAI_BOT_SLOTS) return;
   now = UTIL_GetSecs();
   spawn_shield_tick(bot->pEdict);

   XaibotFallback_OnBotThink(bot);
   if ((bot->b_use_health_station || bot->b_use_HEV_station) &&
       XaibotConfig_GetBool("team_assist_enabled", 1) &&
       now >= g_next_heal_cover[slot])
   {
      g_next_heal_cover[slot] = now + 8.0;
      XaibotRuntime_TeamAction("cover", bot->pEdict);
      XaibotFallback_TryStrategy(
         bot, XAIBOT_STRATEGY_HEALING, 0);
   }
   if (bot->current_weapon.iId > 0 &&
       bot->current_weapon.iClip == 0 &&
       bot->current_weapon.iAmmo1 == 0)
   {
      bot->current_weapon_index = -1;
      bot->f_weaponchange_time = gpGlobals->time;
      XaibotFallback_TryStrategy(
         bot, XAIBOT_STRATEGY_WEAPON_SWITCH, 0);
   }
   update_threat(bot, slot);
   if (XaibotConfig_GetBool("environment_use_enabled", 0))
      handle_use_hold(bot, slot);

   if (g_hazard_active)
   {
      handle_hazard(bot, slot);
      handle_gauss_hazard_boost(bot, slot);
   }
   else
   {
      if (!XaibotConfig_GetBool("camper_enabled", 0) && !bot->pBotEnemy)
         bot->f_pause_time = 0.0f;
      handle_objective_button(bot, slot);
      if (bot->pBotEnemy &&
          XaibotConfig_GetBool("combat_cluster_avoidance", 1) &&
          g_sector_density[sector_for_origin(bot->pEdict->v.origin)] >
             XaibotConfig_GetInt("sector_overcrowd_limit", 4) &&
          (slot % 3) == 0 &&
          bot->f_last_time_attacked < gpGlobals->time - 1.0f)
      {
         bot->pBotEnemy = NULL;
         bot->waypoint_goal = -1;
         g_next_sector_assignment[slot] = 0.0;
         assign_spread_goal(bot, slot);
         XaibotFallback_TryStrategy(
            bot, XAIBOT_STRATEGY_FLANK, 0);
      }
      if (!bot->pBotEnemy)
         assign_spread_goal(bot, slot);

      if (moved_distance > 4.0f ||
          (bot->pEdict->v.origin - g_last_origins[slot]).Length() > 8.0f)
      {
         g_last_origins[slot] = bot->pEdict->v.origin;
         g_last_move_time[slot] = now;
      }
      else if (XaibotConfig_GetBool("bot_roam_enabled", 1) &&
               XaibotConfig_GetBool("bot_roam_when_no_enemy", 1) &&
               !bot->pBotEnemy && now >= g_next_recovery_time[slot] &&
               now - g_last_move_time[slot] >=
                  XaibotConfig_GetInt("bot_max_idle_seconds", 8))
      {
         recover_idle_bot(bot, slot);
         g_last_move_time[slot] = now;
      }
   }
   if (bot->b_on_ladder &&
       XaibotConfig_GetBool("ladder_alignment_enabled", 1))
      bot->f_strafe_direction =
         XaibotConfig_GetFloat("ladder_side_speed_scale", 0.0f);
   handle_strategic_bhop(bot, slot);
}

void XaibotRuntime_PlayerPreThink(edict_t *player)
{
   int slot;
   int grounded;
   double now;
   if (!player || player->free ||
       (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return;
   slot = ENTINDEX(player) - 1;
   if (slot < 0 || slot >= XAI_BOT_SLOTS) return;
   if (!XaibotConfig_GetBool("bhop_enabled", 1) ||
       !XaibotConfig_GetBool("player_bhop_enabled", 1) ||
       !XaibotConfig_GetBool("bhop_autojump", 1))
   {
      g_player_bhop_was_grounded[slot] =
         !!(player->v.flags & FL_ONGROUND);
      g_player_bhop_next[slot] = 0.0;
      return;
   }
   if (player->v.waterlevel >= 2 || player->v.movetype == MOVETYPE_FLY ||
       (player->v.button & IN_USE) ||
       XaiGoldsrcMenu_IsActive(player) ||
       (!FNullEnt(player->v.groundentity) &&
        !player->v.groundentity->v.velocity.is_zero_vector()))
   {
      g_player_bhop_was_grounded[slot] =
         !!(player->v.flags & FL_ONGROUND);
      g_player_bhop_next[slot] = 0.0;
      return;
   }
   grounded = !!(player->v.flags & FL_ONGROUND);
   now = UTIL_GetSecs();
   if (grounded && !g_player_bhop_was_grounded[slot])
      g_player_bhop_last_landing[slot] = now;
   if (grounded && (player->v.button & IN_JUMP))
   {
      float horizontal;
      float max_speed;
      float cap_scale;
      float boost;
      float cap;
      /*
       * The game DLL checks oldbuttons during PlayerPreThink.  Clearing jump
       * here (before that check) is what turns held jump into a landing
       * re-jump; doing it from PlayerPostThink is one frame too late.
       */
      player->v.oldbuttons &= ~IN_JUMP;
      g_player_bhop_last_jump[slot] = now;
      if (!XaibotConfig_GetBool("bhop_micro_boost_enabled", 1) ||
          now < g_player_bhop_next[slot])
      {
         g_player_bhop_was_grounded[slot] = grounded;
         return;
      }
      horizontal = Vector(player->v.velocity.x,
                          player->v.velocity.y, 0).Length();
      max_speed = player->v.maxspeed > 1.0f ?
                  player->v.maxspeed : 270.0f;
      cap_scale = XaibotConfig_GetFloat(
         "bhop_micro_boost_max_velocity", 1.25f);
      boost = XaibotConfig_GetFloat(
         "bhop_micro_boost_scale", 1.035f);
      if (cap_scale < 1.0f) cap_scale = 1.0f;
      if (cap_scale > 1.35f) cap_scale = 1.35f;
      if (boost < 1.0f) boost = 1.0f;
      if (boost > 1.05f) boost = 1.05f;
      cap = max_speed * cap_scale;
      if (horizontal > 1.0f && horizontal < cap)
      {
         float applied = boost;
         if (horizontal * applied > cap)
            applied = cap / horizontal;
         player->v.velocity.x *= applied;
         player->v.velocity.y *= applied;
      }
      g_player_bhop_next[slot] = now + 0.08;
   }
   g_player_bhop_was_grounded[slot] = grounded;
}

void XaibotRuntime_PlayerPostThink(edict_t *player)
{
   XaibotRuntime_EnterprisePlayerThink(player);
}

void XaibotRuntime_ClientDisconnect(edict_t *player)
{
   int slot = player ? ENTINDEX(player) - 1 : -1;
   if (slot >= 0 && slot < XAI_BOT_SLOTS)
   {
      g_dead_since[slot] = 0.0;
      g_corpse_hidden[slot] = 0;
   }
   XaibotRuntime_EnterpriseDisconnect(player);
   if (g_admin_slot >= 0 && g_admin_entity == player)
      invalidate_admin("admin-baglantisi-kesildi",
         XaibotConfig_GetBool("bot_admin_reselect_on_kick", 1));
}

void XaibotRuntime_CorpseCleanupNow(void)
{
   handle_corpse_cleanup(UTIL_GetSecs(), 1);
}

int XaibotRuntime_CorpseCleanupCount(void)
{
   return g_corpse_cleanup_count;
}

const char *XaibotRuntime_LastCorpseEvent(void)
{
   return g_last_corpse_event;
}

void XaibotRuntime_OnDamage(int bot_index, const Vector &damage_origin)
{
   edict_t *best = NULL;
   float best_distance = 160.0f;
   int i;
   if (!XaibotStartup_RuntimeReady() ||
       !active_bot(bot_index) ||
       !XaibotConfig_GetBool("damage_attacker_priority", 1))
      return;
   for (i = 1; gpGlobals && i <= gpGlobals->maxClients; ++i)
   {
      edict_t *candidate = INDEXENT(i);
      float distance;
      int known = 0;
      if (!candidate || candidate->free ||
          candidate == bots[bot_index].pEdict || !IsAlive(candidate))
         continue;
      if (is_team_play)
      {
         int same = relation_same_team(
            bots[bot_index].pEdict, candidate, &known);
         if (same || !known) continue;
      }
      distance = (candidate->v.origin - damage_origin).Length();
      if (distance < best_distance)
      {
         best_distance = distance;
         best = candidate;
      }
   }
   if (!best)
   {
      float best_score = -FLT_MAX;
      for (i = 1; gpGlobals && i <= gpGlobals->maxClients; ++i)
      {
         edict_t *candidate = INDEXENT(i);
         Vector target;
         float score;
         int known = 0;
         if (!candidate || candidate->free ||
             candidate == bots[bot_index].pEdict || !IsAlive(candidate) ||
             !(candidate->v.button & (IN_ATTACK | IN_ATTACK2)))
            continue;
         if (is_team_play)
         {
            int same = relation_same_team(
               bots[bot_index].pEdict, candidate, &known);
            if (same || !known) continue;
         }
         target = candidate->v.origin + candidate->v.view_ofs * 0.5f;
         if (!FVisibleEnemy(target, bots[bot_index].pEdict, candidate))
            continue;
         score = 4000.0f -
            (candidate->v.origin -
             bots[bot_index].pEdict->v.origin).Length();
         if (score > best_score)
         {
            best_score = score;
            best = candidate;
         }
      }
   }
   if (best)
   {
      g_last_damage_attacker[bot_index] = best;
      g_last_damage_time[bot_index] = UTIL_GetSecs();
      set_priority_enemy(&bots[bot_index], best, 1);
   }
}

void XaibotRuntime_OnEntityUse(edict_t *used, edict_t *activator)
{
   const char *classname;
   const char *targetname;
   const char *target;
   if (!XaibotConfig_GetBool("hazard_awareness_enabled", 0) ||
       !used || used->free)
      return;
   classname = used->v.classname ? STRING(used->v.classname) : "";
   targetname = used->v.targetname ? STRING(used->v.targetname) : "";
   target = used->v.target ? STRING(used->v.target) : "";
   safevoid_snprintf(g_last_use_event, sizeof(g_last_use_event),
                     "%s kullanildi", classname && classname[0] ?
                     classname : "varlik");
   if (has_hazard_word(targetname) || has_hazard_word(target) ||
       ((!stricmp(classname, "func_button") ||
         !stricmp(classname, "func_rot_button") ||
         !stricmp(classname, "button_target") ||
         !stricmp(classname, "multi_manager")) &&
        target_chain_is_hazard(used, 0)))
   {
      if (activator && !activator->free &&
          (activator->v.flags & (FL_CLIENT | FL_FAKECLIENT)))
      {
         g_hazard_activator = activator;
         g_hazard_activator_userid = GETPLAYERUSERID(activator);
         g_hazard_activator_time = UTIL_GetSecs();
      }
      activate_hazard(g_crossfire_map ? "crossfire-nuke-use" :
                                         "harita-tehlike-use");
   }
}

int XaibotRuntime_EnvironmentButtonCount(void) { return g_button_count; }
int XaibotRuntime_EnvironmentLiftCount(void) { return g_lift_count; }
int XaibotRuntime_EnvironmentDoorCount(void) { return g_door_count; }
int XaibotRuntime_EnvironmentTankCount(void) { return g_tank_count; }

int XaibotRuntime_EnvironmentTest(const char *kind)
{
   int bot_slot = first_active_bot();
   int i;
   int scanned = 0;
   edict_t *nearest = NULL;
   float nearest_distance = FLT_MAX;
   if (bot_slot < 0 || !kind || !kind[0] || !gpGlobals ||
       !XaibotStartup_RuntimeReady())
      return 0;
   for (i = gpGlobals->maxClients + 1;
        i < gpGlobals->maxEntities && scanned < 2048;
        ++i, ++scanned)
   {
      edict_t *entity = INDEXENT(i);
      const char *classname;
      int match = 0;
      float distance;
      if (!entity || entity->free) continue;
      classname = entity->v.classname ? STRING(entity->v.classname) : "";
      if (!stricmp(kind, "dugme") || !stricmp(kind, "button"))
         match = !stricmp(classname, "func_button") ||
                 !stricmp(classname, "func_rot_button") ||
                 !stricmp(classname, "button_target");
      else if (!stricmp(kind, "asansor") ||
               !stricmp(kind, "elevator"))
         match = !stricmp(classname, "func_plat") ||
                 !stricmp(classname, "func_train") ||
                 !stricmp(classname, "func_tracktrain");
      else if (!stricmp(kind, "merdiven") ||
               !stricmp(kind, "ladder"))
         match = !stricmp(classname, "func_ladder");
      if (!match) continue;
      distance = (VecBModelOrigin(entity) -
                  bots[bot_slot].pEdict->v.origin).Length();
      if (distance < nearest_distance)
      {
         nearest = entity;
         nearest_distance = distance;
      }
   }
   if (!nearest) return 0;
   i = WaypointFindNearest(
      VecBModelOrigin(nearest), nearest, 1200);
   if (i < 0) return 0;
   bots[bot_slot].waypoint_goal = i;
   bots[bot_slot].wpt_goal_type = WPT_GOAL_LOCATION;
   bots[bot_slot].f_waypoint_goal_time = gpGlobals->time;
   bots[bot_slot].f_pause_time = 0.0f;
   safevoid_snprintf(g_last_use_event, sizeof(g_last_use_event),
      "%s testi: %s waypoint %d hedefine yoneldi",
      kind, live_name(bot_slot), i);
   return 1;
}
int XaibotRuntime_HazardCount(void) { return g_hazard_count; }
int XaibotRuntime_HazardActive(void) { return g_hazard_active; }
int XaibotRuntime_SafeWaypointCount(void) { return g_safe_waypoint_count; }

int XaibotRuntime_HazardSecondsRemaining(void)
{
   double remaining;
   if (!g_hazard_active) return 0;
   remaining = g_hazard_ends_at - UTIL_GetSecs();
   return remaining > 0.0 ? (int)(remaining + 0.999) : 0;
}

const char *XaibotRuntime_HazardPhase(void)
{
   int remaining;
   if (!g_hazard_active) return "inactive";
   remaining = XaibotRuntime_HazardSecondsRemaining();
   if (remaining <=
       XaibotConfig_GetInt("hazard_last_resort_seconds", 5))
      return "final";
   if (remaining <=
       XaibotConfig_GetInt("hazard_emergency_seconds", 10))
      return "emergency";
   return "immediate-survival";
}

const char *XaibotRuntime_HazardMode(void)
{
   static char mode[128];
   if (g_hazard_active)
   {
      safevoid_snprintf(mode, sizeof(mode), "%s:%s:%ds",
                        g_hazard_source, XaibotRuntime_HazardPhase(),
                        XaibotRuntime_HazardSecondsRemaining());
      return mode;
   }
   if (g_crossfire_map &&
       XaibotConfig_GetBool("crossfire_nuke_awareness", 1))
      return "crossfire-izleniyor";
   return g_hazard_count > 0 ? "genel-izleme" : "gozlenmedi";
}

void XaibotRuntime_HazardTest(void)
{
   if (!XaibotStartup_RuntimeReady())
      return;
   activate_hazard("komut-testi");
}

void XaibotRuntime_HazardClear(void)
{
   g_hazard_active = 0;
   g_hazard_started_at = g_hazard_ends_at = 0.0;
   g_hazard_activator = NULL;
   g_hazard_activator_userid = 0;
   g_hazard_activator_time = 0.0;
   safe_strcopy(g_hazard_source, sizeof(g_hazard_source), "yok");
}

void XaibotRuntime_OnDeath(int killer_index, int victim_index)
{
   static int last_victim = -1;
   static double last_credit_time = -10000.0;
   edict_t *victim;
   double now = UTIL_GetSecs();
   int known = 0;
   if (!XaibotConfig_GetBool("hazard_kill_credit_enabled", 1) ||
       killer_index != 0 || victim_index <= 0 ||
       !g_hazard_active || !g_hazard_activator ||
       g_hazard_activator->free ||
       now - g_hazard_activator_time >
          XaibotConfig_GetInt("hazard_credit_window_seconds", 75) ||
       (g_hazard_activator_userid > 0 &&
        GETPLAYERUSERID(g_hazard_activator) != g_hazard_activator_userid))
      return;
   if (last_victim == victim_index &&
       now - last_credit_time < 0.25)
      return;
   victim = INDEXENT(victim_index);
   if (!victim || victim->free || victim == g_hazard_activator)
      return;
   if (is_team_play &&
       XaibotConfig_GetBool("hazard_credit_ignore_same_team", 1) &&
       relation_same_team(g_hazard_activator, victim, &known))
      return;

   /*
    * GoldSrc exposes no portable game-DLL API for manufacturing a native
    * team-score event.  A frag on the real activator is authoritative and
    * appears on the native scoreboard; XAI also counts it for team/event
    * reporting.  World kills are the only accepted hazard deaths.
    */
   g_hazard_activator->v.frags += 1.0f;
   ++g_hazard_credit_count;
   XaibotRuntime_EnterpriseHazardReward(g_hazard_activator);
   last_victim = victim_index;
   last_credit_time = now;
}

int XaibotRuntime_HazardCreditCount(void)
{
   return g_hazard_credit_count;
}

const char *XaibotRuntime_HazardActivatorName(void)
{
   if (!g_hazard_activator || g_hazard_activator->free)
      return "yok";
   return g_hazard_activator->v.netname ?
          STRING(g_hazard_activator->v.netname) : "yok";
}

const char *XaibotRuntime_TargetReason(int slot)
{
   if (slot < 0 || slot >= XAI_BOT_SLOTS)
      return "gecersiz-bot";
   return g_target_reason[slot];
}

int XaibotRuntime_TargetVisible(int slot)
{
   return slot >= 0 && slot < XAI_BOT_SLOTS ?
          g_target_visible[slot] : 0;
}

typedef struct
{
   const char *alias;
   const char *classname;
   int weapon_id;
   int strength;
} xai_weapon_alias_t;

static const xai_weapon_alias_t g_weapon_aliases[] = {
   {"crowbar", "weapon_crowbar", VALVE_WEAPON_CROWBAR, 1},
   {"weapon_crowbar", "weapon_crowbar", VALVE_WEAPON_CROWBAR, 1},
   {"pistol", "weapon_9mmhandgun", VALVE_WEAPON_GLOCK, 2},
   {"glock", "weapon_9mmhandgun", VALVE_WEAPON_GLOCK, 2},
   {"weapon_9mmhandgun", "weapon_9mmhandgun", VALVE_WEAPON_GLOCK, 2},
   {"357", "weapon_357", VALVE_WEAPON_PYTHON, 5},
   {"weapon_357", "weapon_357", VALVE_WEAPON_PYTHON, 5},
   {"mp5", "weapon_9mmAR", VALVE_WEAPON_MP5, 6},
   {"ar", "weapon_9mmAR", VALVE_WEAPON_MP5, 6},
   {"weapon_9mmAR", "weapon_9mmAR", VALVE_WEAPON_MP5, 6},
   {"shotgun", "weapon_shotgun", VALVE_WEAPON_SHOTGUN, 7},
   {"weapon_shotgun", "weapon_shotgun", VALVE_WEAPON_SHOTGUN, 7},
   {"crossbow", "weapon_crossbow", VALVE_WEAPON_CROSSBOW, 7},
   {"weapon_crossbow", "weapon_crossbow", VALVE_WEAPON_CROSSBOW, 7},
   {"rpg", "weapon_rpg", VALVE_WEAPON_RPG, 8},
   {"weapon_rpg", "weapon_rpg", VALVE_WEAPON_RPG, 8},
   {"gauss", "weapon_gauss", VALVE_WEAPON_GAUSS, 9},
   {"tau", "weapon_gauss", VALVE_WEAPON_GAUSS, 9},
   {"weapon_tau", "weapon_gauss", VALVE_WEAPON_GAUSS, 9},
   {"weapon_gauss_gun", "weapon_gauss", VALVE_WEAPON_GAUSS, 9},
   {"weapon_gauss", "weapon_gauss", VALVE_WEAPON_GAUSS, 9},
   {"gluon", "weapon_egon", VALVE_WEAPON_EGON, 10},
   {"egon", "weapon_egon", VALVE_WEAPON_EGON, 10},
   {"weapon_egon", "weapon_egon", VALVE_WEAPON_EGON, 10},
   {"hornet", "weapon_hornetgun", VALVE_WEAPON_HORNETGUN, 4},
   {"weapon_hornetgun", "weapon_hornetgun", VALVE_WEAPON_HORNETGUN, 4},
   {"snark", "weapon_snark", VALVE_WEAPON_SNARK, 3},
   {"weapon_snark", "weapon_snark", VALVE_WEAPON_SNARK, 3},
   {"weapon_handgrenade", "weapon_handgrenade",
      VALVE_WEAPON_HANDGRENADE, 3},
   {"weapon_tripmine", "weapon_tripmine", VALVE_WEAPON_TRIPMINE, 3},
   {"weapon_satchel", "weapon_satchel", VALVE_WEAPON_SATCHEL, 3},
   {NULL, NULL, 0, 0}
};

static const xai_weapon_alias_t *weapon_alias(const char *weapon)
{
   int i;
   if (!weapon || !weapon[0]) return NULL;
   for (i = 0; g_weapon_aliases[i].alias; ++i)
      if (!stricmp(weapon, g_weapon_aliases[i].alias))
         return &g_weapon_aliases[i];
   return NULL;
}

const char *XaibotRuntime_NormalizeWeapon(const char *weapon)
{
   const xai_weapon_alias_t *entry = weapon_alias(weapon);
   return entry ? entry->classname : NULL;
}

static int weapon_strength_from_id(int weapon_id)
{
   int i;
   for (i = 0; g_weapon_aliases[i].alias; ++i)
      if (g_weapon_aliases[i].weapon_id == weapon_id)
         return g_weapon_aliases[i].strength;
   return 0;
}

static void give_weapon_to_slot(int slot,
                                const xai_weapon_alias_t *entry)
{
   int current_strength;
   int should_switch;
   ++g_last_grant_requested;
   FakeClientCommand(bots[slot].pEdict, "give", entry->classname, NULL);
   ++g_last_grant_succeeded;
   bots[slot].current_weapon_index = -1;
   bots[slot].f_weaponchange_time = gpGlobals->time;
   current_strength =
      weapon_strength_from_id(bots[slot].current_weapon.iId);
   should_switch = entry->strength > current_strength ||
                   (bots[slot].current_weapon.iClip <= 0 &&
                    bots[slot].current_weapon.iAmmo1 <= 0);
   if (should_switch && entry->weapon_id <= VALVE_WEAPON_HORNETGUN)
   {
      UTIL_SelectItem(bots[slot].pEdict, entry->classname);
      ++g_last_grant_switched;
      XaibotFallback_TryStrategy(
         &bots[slot], XAIBOT_STRATEGY_WEAPON_SWITCH, 0);
   }
}

int XaibotRuntime_GiveWeapon(const char *target, const char *weapon)
{
   const xai_weapon_alias_t *entry;
   int i;
   g_last_grant_requested = g_last_grant_succeeded =
      g_last_grant_switched = g_last_grant_errors = 0;
   if (!XaibotStartup_RuntimeReady())
      return 0;
   if (!XaibotConfig_GetBool("bot_cheat_weapons_enabled", 0))
      return -1;
   entry = weapon_alias(weapon);
   if (!entry) return -2;
   if (target && !stricmp(target, "all"))
   {
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
         if (active_bot(i))
            give_weapon_to_slot(i, entry);
      return g_last_grant_succeeded;
   }
   i = find_bot(target);
   if (i < 0) return 0;
   give_weapon_to_slot(i, entry);
   return g_last_grant_succeeded;
}

int XaibotRuntime_LastGrantRequested(void)
{
   return g_last_grant_requested;
}
int XaibotRuntime_LastGrantSucceeded(void)
{
   return g_last_grant_succeeded;
}
int XaibotRuntime_LastGrantSwitched(void)
{
   return g_last_grant_switched;
}
int XaibotRuntime_LastGrantErrors(void)
{
   return g_last_grant_errors;
}

static void print_inventory_slot(int slot)
{
   char owned[384];
   int i;
   owned[0] = '\0';
   for (i = 0; g_weapon_aliases[i].alias; ++i)
   {
      const xai_weapon_alias_t *entry = &g_weapon_aliases[i];
      char piece[48];
      int duplicate = 0;
      int j;
      if (stricmp(entry->alias, entry->classname)) continue;
      for (j = 0; j < i; ++j)
         if (g_weapon_aliases[j].weapon_id == entry->weapon_id &&
             !stricmp(g_weapon_aliases[j].alias,
                      g_weapon_aliases[j].classname))
            duplicate = 1;
      if (duplicate ||
          !(bots[slot].pEdict->v.weapons & (1 << entry->weapon_id)))
         continue;
      safevoid_snprintf(piece, sizeof(piece), "%s%s",
                        owned[0] ? "," : "", entry->classname + 7);
      if (strlen(owned) + strlen(piece) < sizeof(owned))
         strcat(owned, piece);
   }
   UTIL_ConsolePrintf(
      "XAI: Envanter %s: aktif=%d sarjor=%d yedek=%d silahlar=%s\n",
      live_name(slot), bots[slot].current_weapon.iId,
      bots[slot].current_weapon.iClip,
      bots[slot].current_weapon.iAmmo1,
      owned[0] ? owned : "bilinmiyor");
}

void XaibotRuntime_PrintInventory(const char *target)
{
   int i;
   if (!XaibotStartup_RuntimeReady())
   {
      UTIL_ConsolePrintf("XAI: Envanter map etkin degil.\n");
      return;
   }
   if (!target || !target[0] || !stricmp(target, "all"))
   {
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
         if (active_bot(i))
            print_inventory_slot(i);
      return;
   }
   i = find_bot(target);
   if (i >= 0) print_inventory_slot(i);
   else UTIL_ConsolePrintf("XAI: Envanter hedefi bulunamadi.\n");
}

void XaibotRuntime_RecordGaussTactic(const char *tactic)
{
   safe_strcopy(g_last_gauss_tactic, sizeof(g_last_gauss_tactic),
                tactic && tactic[0] ? tactic : "bilinmiyor");
}

const char *XaibotRuntime_LastGaussTactic(void)
{
   return g_last_gauss_tactic;
}

int XaibotRuntime_RefreshSkins(void)
{
   int count = 0;
   int i;
   if (!XaibotStartup_RuntimeReady() ||
       !XaibotConfig_GetBool("bot_skin_random_enabled", 1) ||
       number_skins <= 0)
      return 0;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      char *info;
      int model;
      if (!active_bot(i)) continue;
      model = RANDOM_LONG2(0, number_skins - 1);
      info = GET_INFOKEYBUFFER(bots[i].pEdict);
      SET_CLIENT_KEYVALUE(ENTINDEX(bots[i].pEdict), info, "model",
                          bot_skins[model].model_name);
      ++count;
   }
   return count;
}

int XaibotRuntime_RefreshNameTags(void)
{
   const char *tag =
      XaibotConfig_GetString("bot_name_tag", "XAI");
   const char *separator =
      XaibotConfig_GetString("bot_name_tag_separator", "-");
   char safe_tag[13];
   char prefix[20];
   int count = 0;
   int i;
   int out = 0;
   if (!XaibotStartup_RuntimeReady() ||
       !XaibotConfig_GetBool("bot_name_tag_enabled", 1))
      return 0;
   for (i = 0; tag && tag[i] && out < 12; ++i)
   {
      unsigned char ch = (unsigned char)tag[i];
      if (isalnum(ch) || ch == '_')
         safe_tag[out++] = (char)ch;
   }
   safe_tag[out] = '\0';
   if (!safe_tag[0]) safe_strcopy(safe_tag, sizeof(safe_tag), "XAI");
   safevoid_snprintf(prefix, sizeof(prefix), "%s%c", safe_tag,
                     separator && (separator[0] == '-' ||
                                   separator[0] == '_') ?
                     separator[0] : '-');
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
   {
      const char *name;
      const char *base;
      char tagged[BOT_NAME_LEN + 1];
      char role[12] = "";
      if (!active_bot(i)) continue;
      name = live_name(i);
      base = name;
      if (starts_with(base, "Admin-"))
      {
         safe_strcopy(role, sizeof(role), "Admin-");
         base += 6;
      }
      else if (starts_with(base, "Mod-"))
      {
         safe_strcopy(role, sizeof(role), "Mod-");
         base += 4;
      }
      while (starts_with(base, prefix))
         base += strlen(prefix);
      if (!base[0]) base = "Bot";
      safevoid_snprintf(tagged, sizeof(tagged), "%s%s%s",
                        role, prefix, base);
      if (stricmp(name, tagged))
      {
         rename_bot(i, tagged);
         ++count;
      }
   }
   return count;
}

int XaibotRuntime_SkinCount(void) { return number_skins; }
int XaibotRuntime_SectorAssignmentCount(void)
{
   return g_sector_assignment_count;
}
int XaibotRuntime_OvercrowdedSectorCount(void)
{
   return g_overcrowded_sector_count;
}
const char *XaibotRuntime_LastUseEvent(void) { return g_last_use_event; }

int XaibotRuntime_InstallAudit(void)
{
   const char *config_path = XaibotConfig_GetConfigPath();
   char resolved[512];
   char normalized[512];
   struct stat file_info;
   int config_ok;
   int waypoint_ok;
   int dll_ok = 0;
   int i;

   g_install_dll_path[0] = '\0';
   g_legacy_directory_present = 0;
   g_legacy_cfg_present = 0;
   g_legacy_logo_present = 0;
   g_legacy_plugin_reference = 0;
#ifdef _WIN32
   {
      MEMORY_BASIC_INFORMATION memory_info;
      HMODULE module = NULL;
      if (VirtualQuery(
             reinterpret_cast<const void *>(
                reinterpret_cast<size_t>(&XaibotRuntime_InstallAudit)),
             &memory_info, sizeof(memory_info)) == sizeof(memory_info))
         module = reinterpret_cast<HMODULE>(memory_info.AllocationBase);
      if (module)
         GetModuleFileNameA(module, g_install_dll_path,
                            sizeof(g_install_dll_path));
   }
#endif
   safe_strcopy(normalized, sizeof(normalized), g_install_dll_path);
   for (i = 0; normalized[i]; ++i)
   {
      if (normalized[i] == '\\') normalized[i] = '/';
      normalized[i] = (char)tolower((unsigned char)normalized[i]);
   }
   {
      const char expected[] = "/addons/xai-system/dlls/xai_system_metahook.dll";
      size_t actual_length = strlen(normalized);
      size_t expected_length = strlen(expected);
      dll_ok = actual_length >= expected_length &&
               !strcmp(normalized + actual_length - expected_length,
                       expected);
   }

   UTIL_BuildFileName_N(resolved, sizeof(resolved),
                        "addons/xai-system/configs/bot-engine.cfg", NULL);
   config_ok = config_path &&
               !stricmp(config_path, "addons/xai-system/configs/bot-engine.cfg") &&
               stat(resolved, &file_info) == 0;
   UTIL_BuildFileName_N(resolved, sizeof(resolved),
                        "addons/xai-system/data/bots/waypoints", NULL);
   waypoint_ok = stat(resolved, &file_info) == 0 &&
                 (file_info.st_mode & S_IFDIR);

   if (!dll_ok)
      safe_strcopy(g_install_audit_detail,
                   sizeof(g_install_audit_detail), "dll-path-mismatch");
   else if (!config_ok)
      safe_strcopy(g_install_audit_detail,
                   sizeof(g_install_audit_detail), "config-path-missing");
   else if (!waypoint_ok)
      safe_strcopy(g_install_audit_detail,
                   sizeof(g_install_audit_detail), "waypoint-path-missing");
   else if (!XaibotConfig_GetBool("strict_xai_single_folder", 1) ||
            XaibotConfig_GetBool("legacy_import_enabled", 0) ||
            !XaibotConfig_GetBool("legacy_path_write_blocked", 1))
      safe_strcopy(g_install_audit_detail,
                   sizeof(g_install_audit_detail),
                   "strict-mode-config-mismatch");
   else
      safe_strcopy(g_install_audit_detail,
                   sizeof(g_install_audit_detail), "ok");

   return dll_ok && config_ok && waypoint_ok &&
          XaibotConfig_GetBool("strict_xai_single_folder", 1) &&
          !XaibotConfig_GetBool("legacy_import_enabled", 0) &&
          XaibotConfig_GetBool("legacy_path_write_blocked", 1);
}

const char *XaibotRuntime_InstallDllPath(void)
{
   return g_install_dll_path;
}

const char *XaibotRuntime_InstallAuditDetail(void)
{
   return g_install_audit_detail;
}

int XaibotRuntime_LegacyDirectoryPresent(void)
{
   return g_legacy_directory_present;
}

int XaibotRuntime_LegacyConfigPresent(void)
{
   return g_legacy_cfg_present;
}

int XaibotRuntime_LegacyLogoPresent(void)
{
   return g_legacy_logo_present;
}

int XaibotRuntime_LegacyPluginReference(void)
{
   return g_legacy_plugin_reference;
}

/* -------------------------------------------------------------------------
 * Enterprise account/state core
 * -------------------------------------------------------------------------
 * The account layer is deliberately fixed-size and command-driven.  It never
 * performs file or network I/O from the StartFrame loop, never derives a path
 * from a nickname, and writes each account through a same-directory temporary
 * file followed by an atomic replace.
 */

#define XAI_ACCOUNT_FRIENDS 16
#define XAI_ACCOUNT_MESSAGES 16
#define XAI_ACCOUNT_TEXT 160

typedef struct
{
   unsigned int id;
   unsigned int sender_id;
   long long sent_at;
   int unread;
   int outgoing;
   char sender[64];
   char text[XAI_ACCOUNT_TEXT];
} xai_message_t;

typedef struct
{
   unsigned int account_id;
   char identity_type[24];
   char steam_id[64];
   char display_name[96];
   char display_name_safe[96];
   char canonical_name[96];
   char password_hash[65];
   char password_salt[33];
   char recovery_method[24];
   char language[4];
   char role[16];
   unsigned long long coins;
   long long last_coin_delta;
   long long last_coin_at;
   char last_coin_reason[48];
   unsigned int kills;
   unsigned int deaths;
   unsigned int bg_team;
   unsigned int bg_kills;
   unsigned int hazard_survivals;
   unsigned int warns;
   long long muted_until;
   long long banned_until;
   long long created_at;
   long long updated_at;
   long long session_expires_at;
   char session_fingerprint[65];
   char friends[XAI_ACCOUNT_FRIENDS][96];
   int friend_count;
   char friend_requests[XAI_ACCOUNT_FRIENDS][96];
   int friend_request_count;
   char blocked[XAI_ACCOUNT_FRIENDS][96];
   int blocked_count;
   xai_message_t messages[XAI_ACCOUNT_MESSAGES];
   int message_count;
   unsigned int next_message_id;
   char task_type[32];
   unsigned int task_progress;
   unsigned int task_target;
} xai_account_t;

typedef struct
{
   int active;
   int remember;
   edict_t *player;
   int userid;
   unsigned long long session_id;
   xai_account_t account;
   double boost_until;
   double hazard_shield_until;
   double glow_until;
   int glow_saved_renderfx;
   float glow_saved_renderamt;
   Vector glow_saved_rendercolor;
   int bg_glow_applied;
   int bg_glow_saved_renderfx;
   float bg_glow_saved_renderamt;
   Vector bg_glow_saved_rendercolor;
} xai_session_t;

static xai_session_t g_xai_sessions[XAI_BOT_SLOTS];
static unsigned long long g_xai_next_session_id = 1;
#define XAI_TEMP_MESSAGES 8
static xai_message_t
   g_xai_temp_messages[XAI_BOT_SLOTS][XAI_TEMP_MESSAGES];
static int g_xai_temp_message_count[XAI_BOT_SLOTS];
static char g_xai_temp_alias[XAI_BOT_SLOTS][24];
static char g_xai_state_last_error[128] = "yok";
static unsigned int g_xai_state_write_count = 0;
static unsigned int g_xai_state_write_errors = 0;
static char g_xai_event_type[32] = "";
static long long g_xai_event_ends_at = 0;
static unsigned int g_xai_event_completions = 0;
static int g_xai_bg_active = 0;
static int g_xai_bg_team[XAI_BOT_SLOTS];
static int g_xai_bg_score[XAI_BOT_SLOTS];
static int g_xai_bg_hud[XAI_BOT_SLOTS];
static double g_xai_bg_hud_next[XAI_BOT_SLOTS];
static int g_xai_hud_enabled[XAI_BOT_SLOTS];
static double g_xai_hud_next[XAI_BOT_SLOTS];
static double g_security_window_start[XAI_BOT_SLOTS];
static int g_security_command_count[XAI_BOT_SLOTS];
static int g_security_chat_count[XAI_BOT_SLOTS];
static int g_security_alert_count[XAI_BOT_SLOTS];
static int g_security_login_fail_count[XAI_BOT_SLOTS];
static char g_security_last_reason[XAI_BOT_SLOTS][64];
static double g_security_last_attack[XAI_BOT_SLOTS];
static int g_security_last_buttons[XAI_BOT_SLOTS];

#define XAI_EXTRA_MAX_ITEMS 64
typedef struct
{
   char id[48];
   char display_name[80];
   char category[32];
   char required_role[24];
   char apply_type[32];
   char asset_path[160];
   int price;
   int discount;
   int final_price;
   int enabled;
   int supported;
} xai_extra_item_t;

static xai_extra_item_t g_xai_extra_items[XAI_EXTRA_MAX_ITEMS];
static int g_xai_extra_count = 0;
static int g_xai_extra_invalid = 0;
static int g_xai_extra_loaded = 0;
static char g_xai_extra_last_error[96] = "not-loaded";

typedef struct
{
   uint32_t state[8];
   uint64_t bit_length;
   unsigned char data[64];
   unsigned int data_length;
} xai_sha256_t;

static const uint32_t g_sha256_k[64] = {
   0x428a2f98U,0x71374491U,0xb5c0fbcfU,0xe9b5dba5U,
   0x3956c25bU,0x59f111f1U,0x923f82a4U,0xab1c5ed5U,
   0xd807aa98U,0x12835b01U,0x243185beU,0x550c7dc3U,
   0x72be5d74U,0x80deb1feU,0x9bdc06a7U,0xc19bf174U,
   0xe49b69c1U,0xefbe4786U,0x0fc19dc6U,0x240ca1ccU,
   0x2de92c6fU,0x4a7484aaU,0x5cb0a9dcU,0x76f988daU,
   0x983e5152U,0xa831c66dU,0xb00327c8U,0xbf597fc7U,
   0xc6e00bf3U,0xd5a79147U,0x06ca6351U,0x14292967U,
   0x27b70a85U,0x2e1b2138U,0x4d2c6dfcU,0x53380d13U,
   0x650a7354U,0x766a0abbU,0x81c2c92eU,0x92722c85U,
   0xa2bfe8a1U,0xa81a664bU,0xc24b8b70U,0xc76c51a3U,
   0xd192e819U,0xd6990624U,0xf40e3585U,0x106aa070U,
   0x19a4c116U,0x1e376c08U,0x2748774cU,0x34b0bcb5U,
   0x391c0cb3U,0x4ed8aa4aU,0x5b9cca4fU,0x682e6ff3U,
   0x748f82eeU,0x78a5636fU,0x84c87814U,0x8cc70208U,
   0x90befffaU,0xa4506cebU,0xbef9a3f7U,0xc67178f2U
};

static uint32_t xai_rotr(uint32_t value, unsigned int bits)
{
   return (value >> bits) | (value << (32U - bits));
}

static void xai_sha256_transform(xai_sha256_t *ctx,
                                 const unsigned char data[64])
{
   uint32_t w[64];
   uint32_t a,b,c,d,e,f,g,h;
   unsigned int i;
   for (i = 0; i < 16; ++i)
      w[i] = ((uint32_t)data[i * 4] << 24) |
             ((uint32_t)data[i * 4 + 1] << 16) |
             ((uint32_t)data[i * 4 + 2] << 8) |
             (uint32_t)data[i * 4 + 3];
   for (i = 16; i < 64; ++i)
   {
      uint32_t s0 = xai_rotr(w[i-15],7) ^ xai_rotr(w[i-15],18) ^
                    (w[i-15] >> 3);
      uint32_t s1 = xai_rotr(w[i-2],17) ^ xai_rotr(w[i-2],19) ^
                    (w[i-2] >> 10);
      w[i] = w[i-16] + s0 + w[i-7] + s1;
   }
   a=ctx->state[0]; b=ctx->state[1]; c=ctx->state[2];
   d=ctx->state[3]; e=ctx->state[4]; f=ctx->state[5];
   g=ctx->state[6]; h=ctx->state[7];
   for (i = 0; i < 64; ++i)
   {
      uint32_t s1 = xai_rotr(e,6)^xai_rotr(e,11)^xai_rotr(e,25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t t1 = h + s1 + ch + g_sha256_k[i] + w[i];
      uint32_t s0 = xai_rotr(a,2)^xai_rotr(a,13)^xai_rotr(a,22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = s0 + maj;
      h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
   }
   ctx->state[0]+=a; ctx->state[1]+=b; ctx->state[2]+=c;
   ctx->state[3]+=d; ctx->state[4]+=e; ctx->state[5]+=f;
   ctx->state[6]+=g; ctx->state[7]+=h;
}

static void xai_sha256_init(xai_sha256_t *ctx)
{
   memset(ctx, 0, sizeof(*ctx));
   ctx->state[0]=0x6a09e667U; ctx->state[1]=0xbb67ae85U;
   ctx->state[2]=0x3c6ef372U; ctx->state[3]=0xa54ff53aU;
   ctx->state[4]=0x510e527fU; ctx->state[5]=0x9b05688cU;
   ctx->state[6]=0x1f83d9abU; ctx->state[7]=0x5be0cd19U;
}

static void xai_sha256_update(xai_sha256_t *ctx,
                              const unsigned char *data, size_t length)
{
   size_t i;
   for (i = 0; i < length; ++i)
   {
      ctx->data[ctx->data_length++] = data[i];
      if (ctx->data_length == 64)
      {
         xai_sha256_transform(ctx, ctx->data);
         ctx->bit_length += 512;
         ctx->data_length = 0;
      }
   }
}

static void xai_sha256_final(xai_sha256_t *ctx, unsigned char hash[32])
{
   unsigned int i = ctx->data_length;
   ctx->data[i++] = 0x80;
   if (i > 56)
   {
      while (i < 64) ctx->data[i++] = 0;
      xai_sha256_transform(ctx, ctx->data);
      i = 0;
   }
   while (i < 56) ctx->data[i++] = 0;
   ctx->bit_length += (uint64_t)ctx->data_length * 8U;
   for (i = 0; i < 8; ++i)
      ctx->data[63 - i] =
         (unsigned char)(ctx->bit_length >> (i * 8));
   xai_sha256_transform(ctx, ctx->data);
   for (i = 0; i < 32; ++i)
      hash[i] = (unsigned char)(
         ctx->state[i / 4] >> (24 - (i % 4) * 8));
}

static void xai_hex(const unsigned char *data, int length,
                    char *output, int output_size)
{
   static const char digits[] = "0123456789abcdef";
   int i;
   if (!output || output_size <= 0) return;
   for (i = 0; i < length && i * 2 + 2 <= output_size; ++i)
   {
      output[i * 2] = digits[data[i] >> 4];
      output[i * 2 + 1] = digits[data[i] & 15];
   }
   output[i * 2] = '\0';
}

static void xai_hash_bytes(const void *data, size_t length, char output[65])
{
   xai_sha256_t ctx;
   unsigned char hash[32];
   xai_sha256_init(&ctx);
   xai_sha256_update(&ctx, (const unsigned char *)data, length);
   xai_sha256_final(&ctx, hash);
   xai_hex(hash, 32, output, 65);
}

static int xai_secure_random(unsigned char *output, int length)
{
#ifdef _WIN32
   typedef BOOLEAN (APIENTRY *xai_rtl_random_t)(PVOID, ULONG);
   HMODULE module = GetModuleHandleA("advapi32.dll");
   int loaded_here = 0;
   if (!module)
   {
      module = LoadLibraryA("advapi32.dll");
      loaded_here = module ? 1 : 0;
   }
   xai_rtl_random_t random_fn = module ?
      (xai_rtl_random_t)GetProcAddress(module, "SystemFunction036") : NULL;
   if (random_fn && random_fn(output, (ULONG)length))
   {
      if (loaded_here) FreeLibrary(module);
      return 1;
   }
   if (loaded_here) FreeLibrary(module);
#else
   FILE *random_file = fopen("/dev/urandom", "rb");
   if (random_file)
   {
      int ok = fread(output, 1, (size_t)length, random_file) ==
               (size_t)length;
      fclose(random_file);
      if (ok) return 1;
   }
#endif
   {
      uint64_t seed = (uint64_t)time(NULL) ^
                      (uint64_t)(size_t)output ^
                      (uint64_t)clock();
      int i;
      for (i = 0; i < length; ++i)
      {
         seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
         output[i] = (unsigned char)(seed & 0xff);
      }
   }
   return 0;
}

static void xai_password_hash(const char *password, const char *salt,
                              char output[65])
{
   unsigned char digest[32];
   xai_sha256_t ctx;
   int round;
   xai_sha256_init(&ctx);
   xai_sha256_update(&ctx, (const unsigned char *)salt, strlen(salt));
   xai_sha256_update(&ctx, (const unsigned char *)":", 1);
   xai_sha256_update(&ctx, (const unsigned char *)password, strlen(password));
   xai_sha256_final(&ctx, digest);
   for (round = 0; round < 4096; ++round)
   {
      xai_sha256_init(&ctx);
      xai_sha256_update(&ctx, digest, sizeof(digest));
      xai_sha256_update(&ctx, (const unsigned char *)salt, strlen(salt));
      xai_sha256_final(&ctx, digest);
   }
   xai_hex(digest, 32, output, 65);
   memset(digest, 0, sizeof(digest));
}

static int xai_secure_equal(const char *left, const char *right,
                            size_t length)
{
   size_t i;
   unsigned char different = 0;
   if (!left || !right) return 0;
   for (i = 0; i < length; ++i)
      different |= (unsigned char)left[i] ^
                   (unsigned char)right[i];
   return different == 0;
}

int XaibotRuntime_CanonicalizeName(const char *input,
                                   char *output, int output_size)
{
   return XaiCore_CanonicalizeName(input, output, output_size);
}

int XaibotRuntime_AccountFilenameValid(const char *filename)
{
   return XaiCore_AccountFilenameValid(filename);
}

int XaibotRuntime_CoinApply(unsigned long long current,
                            long long delta,
                            unsigned long long *result)
{
   return XaiCore_CoinApply(current, delta, result);
}

static unsigned int xai_account_base_id(const char *canonical)
{
   uint32_t hash = 2166136261U;
   const unsigned char *p = (const unsigned char *)canonical;
   while (*p) { hash ^= *p++; hash *= 16777619U; }
   return 100000000U + (hash % 900000000U);
}

static void xai_account_dir(char *path, int path_size)
{
   UTIL_BuildFileName_N(path, path_size,
                        "addons/xai-system/data/accounts", NULL);
}

static void xai_account_path(unsigned int id, char *path, int path_size)
{
   char relative[96];
   safevoid_snprintf(relative, sizeof(relative),
                     "addons/xai-system/data/accounts/%u.json", id);
   UTIL_BuildFileName_N(path, path_size, relative, NULL);
}

static void xai_ensure_account_dir(void)
{
   char path[512];
   xai_account_dir(path, sizeof(path));
#ifdef _WIN32
   if (_mkdir(path) != 0 && errno != EEXIST)
#else
   if (mkdir(path, 0700) != 0 && errno != EEXIST)
#endif
   {
      safe_strcopy(g_xai_state_last_error,
                   sizeof(g_xai_state_last_error),
                   "account-directory-create-failed");
   }
}

static void xai_json_escape(const char *input, char *output, int output_size)
{
   int out = 0;
   int i;
   if (!output || output_size <= 0) return;
   for (i = 0; input && input[i] && out < output_size - 1; ++i)
   {
      unsigned char c = (unsigned char)input[i];
      if ((c == '"' || c == '\\') && out + 2 < output_size)
      {
         output[out++] = '\\';
         output[out++] = (char)c;
      }
      else if (c >= 32 && c != 127)
         output[out++] = (char)c;
   }
   output[out] = '\0';
}

static int xai_json_string(const char *json, const char *key,
                           char *output, int output_size)
{
   char pattern[96];
   const char *p;
   int out = 0;
   safevoid_snprintf(pattern, sizeof(pattern), "\"%s\"", key);
   p = strstr(json, pattern);
   if (!p) return 0;
   p = strchr(p + strlen(pattern), ':');
   if (!p) return 0;
   while (*++p && isspace((unsigned char)*p)) {}
   if (*p != '"') return 0;
   ++p;
   while (*p && *p != '"' && out < output_size - 1)
   {
      if (*p == '\\' && (p[1] == '\\' || p[1] == '"')) ++p;
      if ((unsigned char)*p >= 32) output[out++] = *p;
      ++p;
   }
   output[out] = '\0';
   return *p == '"';
}

static unsigned long long xai_json_u64(const char *json,
                                       const char *key,
                                       unsigned long long fallback)
{
   char pattern[96];
   const char *p;
   char *end = NULL;
   unsigned long long value;
   safevoid_snprintf(pattern, sizeof(pattern), "\"%s\"", key);
   p = strstr(json, pattern);
   if (!p || !(p = strchr(p + strlen(pattern), ':'))) return fallback;
   errno = 0;
   value = strtoull(p + 1, &end, 10);
   return errno || end == p + 1 ? fallback : value;
}

static long long xai_json_i64(const char *json, const char *key,
                              long long fallback)
{
   char pattern[96];
   const char *p;
   char *end = NULL;
   long long value;
   safevoid_snprintf(pattern, sizeof(pattern), "\"%s\"", key);
   p = strstr(json, pattern);
   if (!p || !(p = strchr(p + strlen(pattern), ':'))) return fallback;
   errno = 0;
   value = strtoll(p + 1, &end, 10);
   return errno || end == p + 1 ? fallback : value;
}

static int xai_read_file(const char *path, char *output, int output_size)
{
   FILE *file;
   long length;
   if (!path || !output || output_size < 2) return 0;
   file = fopen(path, "rb");
   if (!file) return 0;
   if (fseek(file, 0, SEEK_END) != 0 ||
       (length = ftell(file)) < 2 ||
       length >= output_size ||
       fseek(file, 0, SEEK_SET) != 0)
   {
      fclose(file);
      return 0;
   }
   if (fread(output, 1, (size_t)length, file) != (size_t)length)
   {
      fclose(file);
      return 0;
   }
   output[length] = '\0';
   fclose(file);
   return 1;
}

static int xai_extra_id_valid(const char *id)
{
   int i;
   if (!id || !id[0] || strlen(id) > 47) return 0;
   for (i = 0; id[i]; ++i)
      if (!(isalnum((unsigned char)id[i]) ||
            id[i] == '-' || id[i] == '_'))
         return 0;
   return 1;
}

static int xai_extra_apply_supported(const char *apply_type)
{
   return apply_type &&
      (!stricmp(apply_type, "hazard-shield") ||
       !stricmp(apply_type, "personal-glow") ||
       !stricmp(apply_type, "bhop-boost") ||
       !stricmp(apply_type, "spawn-shield-extension") ||
       !stricmp(apply_type, "health") ||
       !stricmp(apply_type, "armor"));
}

static int xai_extra_catalog_load(void)
{
   char path[512];
   char json[65536];
   const char *cursor;
   memset(g_xai_extra_items, 0, sizeof(g_xai_extra_items));
   g_xai_extra_count = 0;
   g_xai_extra_invalid = 0;
   g_xai_extra_loaded = 1;
   UTIL_BuildFileName_N(
      path, sizeof(path),
      "addons/xai-system/configs/extra-shop/ek-itemler.json", NULL);
   if (!xai_read_file(path, json, sizeof(json)))
   {
      safe_strcopy(g_xai_extra_last_error,
                   sizeof(g_xai_extra_last_error),
                   "catalog-missing-or-too-large");
      return 0;
   }
   if (xai_json_u64(json, "schema_version", 0) != 1)
   {
      safe_strcopy(g_xai_extra_last_error,
                   sizeof(g_xai_extra_last_error),
                   "unsupported-schema");
      return 0;
   }
   cursor = json;
   while ((cursor = strstr(cursor, "\"id\"")) != NULL)
   {
      const char *end = strchr(cursor, '}');
      char object[2048];
      size_t length;
      xai_extra_item_t candidate;
      long long price;
      long long discount;
      if (!end) { ++g_xai_extra_invalid; break; }
      length = (size_t)(end - cursor + 1);
      if (length >= sizeof(object))
      {
         ++g_xai_extra_invalid;
         cursor = end + 1;
         continue;
      }
      memcpy(object, cursor, length);
      object[length] = '\0';
      memset(&candidate, 0, sizeof(candidate));
      xai_json_string(object, "id", candidate.id,
                      sizeof(candidate.id));
      xai_json_string(object, "display_name",
                      candidate.display_name,
                      sizeof(candidate.display_name));
      xai_json_string(object, "category", candidate.category,
                      sizeof(candidate.category));
      xai_json_string(object, "required_role",
                      candidate.required_role,
                      sizeof(candidate.required_role));
      xai_json_string(object, "apply_type",
                      candidate.apply_type,
                      sizeof(candidate.apply_type));
      xai_json_string(object, "asset_path",
                      candidate.asset_path,
                      sizeof(candidate.asset_path));
      price = xai_json_i64(object, "price", -1);
      discount = xai_json_i64(object, "discount", 0);
      candidate.enabled =
         (int)xai_json_u64(object, "enabled", 0) ? 1 : 0;
      if (!xai_extra_id_valid(candidate.id) ||
          price < 0 || price > 1000000000LL ||
          discount < 0 || discount > 100 ||
          (candidate.asset_path[0] &&
           !XaiCore_SafeRelativeAssetPath(
              candidate.asset_path)) ||
          !XaiCore_DiscountPrice(
             (int)price, (int)discount,
             &candidate.final_price))
      {
         ++g_xai_extra_invalid;
         cursor = end + 1;
         continue;
      }
      candidate.price = (int)price;
      candidate.discount = (int)discount;
      candidate.supported =
         xai_extra_apply_supported(candidate.apply_type);
      if (candidate.supported && candidate.asset_path[0])
      {
         char asset_relative[256];
         char asset_full[512];
         struct stat asset_info;
         safevoid_snprintf(asset_relative,
                           sizeof(asset_relative),
                           "addons/xai-system/assets/extra-shop/%s",
                           candidate.asset_path);
         UTIL_BuildFileName_N(asset_full, sizeof(asset_full),
                              asset_relative, NULL);
         if (stat(asset_full, &asset_info) != 0)
            candidate.supported = 0;
      }
      if (g_xai_extra_count < XAI_EXTRA_MAX_ITEMS)
         g_xai_extra_items[g_xai_extra_count++] = candidate;
      else
         ++g_xai_extra_invalid;
      cursor = end + 1;
   }
   safe_strcopy(g_xai_extra_last_error,
                sizeof(g_xai_extra_last_error),
                g_xai_extra_count ? "ok" : "empty-catalog");
   return g_xai_extra_count > 0;
}

static void xai_remember_path(const char *fingerprint,
                              char *path, int path_size)
{
   char relative[160];
   safevoid_snprintf(relative, sizeof(relative),
      "addons/xai-system/data/accounts/remember-%s.json",
      fingerprint ? fingerprint : "invalid");
   UTIL_BuildFileName_N(path, path_size, relative, NULL);
}

static int xai_remember_write(const xai_account_t *account)
{
   char path[512];
   char temporary[544];
   FILE *file;
   int ok;
   if (!account || !account->account_id ||
       strlen(account->session_fingerprint) != 64 ||
       account->session_expires_at <= (long long)time(NULL))
      return 0;
   xai_ensure_account_dir();
   xai_remember_path(account->session_fingerprint,
                     path, sizeof(path));
   safevoid_snprintf(temporary, sizeof(temporary), "%s.tmp", path);
   file = fopen(temporary, "wb");
   if (!file) return 0;
   fprintf(file,
      "{\"schema\":1,\"account_id\":%u,\"expires_at\":%lld,"
      "\"fingerprint\":\"%s\"}\n",
      account->account_id, account->session_expires_at,
      account->session_fingerprint);
   ok = fflush(file) == 0 && fclose(file) == 0;
   if (!ok)
   {
      remove(temporary);
      return 0;
   }
#ifdef _WIN32
   ok = MoveFileExA(temporary, path,
                    MOVEFILE_REPLACE_EXISTING |
                    MOVEFILE_WRITE_THROUGH) != 0;
#else
   ok = rename(temporary, path) == 0;
#endif
   if (!ok) remove(temporary);
   return ok;
}

static void xai_remember_delete(const char *fingerprint)
{
   char path[512];
   if (!fingerprint || strlen(fingerprint) != 64) return;
   xai_remember_path(fingerprint, path, sizeof(path));
   remove(path);
}

static int xai_account_load_id(unsigned int id, xai_account_t *account)
{
   char path[512];
   char json[65536];
   int i;
   if (!account || id < 1) return 0;
   xai_account_path(id, path, sizeof(path));
   if (!xai_read_file(path, json, sizeof(json))) return 0;
   if (xai_json_u64(json, "schema", 0) != 1) return 0;
   memset(account, 0, sizeof(*account));
   account->account_id =
      (unsigned int)xai_json_u64(json, "account_id", 0);
   if (account->account_id != id) return 0;
   xai_json_string(json, "identity_type", account->identity_type,
                   sizeof(account->identity_type));
   xai_json_string(json, "steam_id", account->steam_id,
                   sizeof(account->steam_id));
   xai_json_string(json, "display_name_original", account->display_name,
                   sizeof(account->display_name));
   xai_json_string(json, "display_name_safe", account->display_name_safe,
                   sizeof(account->display_name_safe));
   xai_json_string(json, "canonical_name", account->canonical_name,
                   sizeof(account->canonical_name));
   xai_json_string(json, "password_hash", account->password_hash,
                   sizeof(account->password_hash));
   xai_json_string(json, "password_salt", account->password_salt,
                   sizeof(account->password_salt));
   xai_json_string(json, "recovery_method", account->recovery_method,
                   sizeof(account->recovery_method));
   xai_json_string(json, "language", account->language,
                   sizeof(account->language));
   xai_json_string(json, "role", account->role, sizeof(account->role));
   xai_json_string(json, "last_coin_reason",
                   account->last_coin_reason,
                   sizeof(account->last_coin_reason));
   xai_json_string(json, "session_fingerprint",
                   account->session_fingerprint,
                   sizeof(account->session_fingerprint));
   xai_json_string(json, "task_type", account->task_type,
                   sizeof(account->task_type));
   account->coins = xai_json_u64(json, "coins", 0);
   if (account->coins > 9000000000000000ULL) return 0;
   account->last_coin_delta =
      xai_json_i64(json, "last_coin_delta", 0);
   account->last_coin_at =
      xai_json_i64(json, "last_coin_at", 0);
   account->kills = (unsigned int)xai_json_u64(json, "kills", 0);
   account->deaths = (unsigned int)xai_json_u64(json, "deaths", 0);
   account->bg_team =
      (unsigned int)xai_json_u64(json, "bg_team", 0);
   account->bg_kills =
      (unsigned int)xai_json_u64(json, "bg_kills", 0);
   account->hazard_survivals =
      (unsigned int)xai_json_u64(json, "hazard_survivals", 0);
   account->warns = (unsigned int)xai_json_u64(json, "warns", 0);
   account->muted_until =
      (long long)xai_json_u64(json, "muted_until", 0);
   account->banned_until =
      (long long)xai_json_u64(json, "banned_until", 0);
   account->created_at =
      (long long)xai_json_u64(json, "created_at", 0);
   account->updated_at =
      (long long)xai_json_u64(json, "updated_at", 0);
   account->session_expires_at =
      (long long)xai_json_u64(json, "session_expires_at", 0);
   account->task_progress =
      (unsigned int)xai_json_u64(json, "task_progress", 0);
   account->task_target =
      (unsigned int)xai_json_u64(json, "task_target", 0);
   account->next_message_id =
      (unsigned int)xai_json_u64(json, "next_message_id", 1);
   if (!account->next_message_id) account->next_message_id = 1;
   for (i = 0; i < XAI_ACCOUNT_FRIENDS; ++i)
   {
      char key[32];
      safevoid_snprintf(key, sizeof(key), "friend_%d", i);
      if (xai_json_string(json, key, account->friends[i],
                          sizeof(account->friends[i])) &&
          account->friends[i][0])
         account->friend_count = i + 1;
   }
   for (i = 0; i < XAI_ACCOUNT_FRIENDS; ++i)
   {
      char key[40];
      safevoid_snprintf(key, sizeof(key), "friend_request_%d", i);
      if (xai_json_string(json, key, account->friend_requests[i],
                          sizeof(account->friend_requests[i])) &&
          account->friend_requests[i][0])
         account->friend_request_count = i + 1;
      safevoid_snprintf(key, sizeof(key), "blocked_%d", i);
      if (xai_json_string(json, key, account->blocked[i],
                          sizeof(account->blocked[i])) &&
          account->blocked[i][0])
         account->blocked_count = i + 1;
   }
   for (i = 0; i < XAI_ACCOUNT_MESSAGES; ++i)
   {
      char key[48];
      xai_message_t *message = &account->messages[i];
      safevoid_snprintf(key, sizeof(key), "message_%d_text", i);
      if (!xai_json_string(json, key, message->text,
                           sizeof(message->text)) ||
          !message->text[0])
         continue;
      safevoid_snprintf(key, sizeof(key), "message_%d_sender", i);
      xai_json_string(json, key, message->sender,
                      sizeof(message->sender));
      safevoid_snprintf(key, sizeof(key), "message_%d_id", i);
      message->id = (unsigned int)xai_json_u64(json, key, 0);
      safevoid_snprintf(key, sizeof(key), "message_%d_sender_id", i);
      message->sender_id =
         (unsigned int)xai_json_u64(json, key, 0);
      safevoid_snprintf(key, sizeof(key), "message_%d_at", i);
      message->sent_at = (long long)xai_json_u64(json, key, 0);
      safevoid_snprintf(key, sizeof(key), "message_%d_unread", i);
      message->unread = (int)xai_json_u64(json, key, 0);
      safevoid_snprintf(key, sizeof(key), "message_%d_outgoing", i);
      message->outgoing = (int)xai_json_u64(json, key, 0);
      account->message_count = i + 1;
   }
   return account->canonical_name[0] &&
          account->password_hash[0] &&
          account->password_salt[0];
}

static int xai_account_write(const xai_account_t *account)
{
   char path[512];
   char temporary[544];
   FILE *file;
   int i;
   int ok;
   char display[256], safe_name[256], canonical[256];
   char steam[160], fingerprint[160], task[96], coin_reason[128];
   if (!account || !account->account_id) return 0;
   xai_ensure_account_dir();
   xai_account_path(account->account_id, path, sizeof(path));
   safevoid_snprintf(temporary, sizeof(temporary), "%s.tmp", path);
   file = fopen(temporary, "wb");
   if (!file)
   {
      ++g_xai_state_write_errors;
      safe_strcopy(g_xai_state_last_error,
                   sizeof(g_xai_state_last_error),
                   "account-temp-open-failed");
      return 0;
   }
   xai_json_escape(account->display_name, display, sizeof(display));
   xai_json_escape(account->display_name_safe, safe_name, sizeof(safe_name));
   xai_json_escape(account->canonical_name, canonical, sizeof(canonical));
   xai_json_escape(account->steam_id, steam, sizeof(steam));
   xai_json_escape(account->session_fingerprint,
                   fingerprint, sizeof(fingerprint));
   xai_json_escape(account->task_type, task, sizeof(task));
   xai_json_escape(account->last_coin_reason, coin_reason,
                   sizeof(coin_reason));
   fprintf(file,
      "{\n\"schema\":1,\n\"account_id\":%u,\n"
      "\"identity_type\":\"%s\",\n\"steam_id\":\"%s\",\n"
      "\"display_name_original\":\"%s\",\n"
      "\"display_name_safe\":\"%s\",\n"
      "\"canonical_name\":\"%s\",\n"
      "\"password_hash\":\"%s\",\n\"password_salt\":\"%s\",\n"
      "\"recovery_method\":\"%s\",\n\"language\":\"%s\",\n"
      "\"role\":\"%s\",\n\"coins\":%llu,\n"
      "\"last_coin_delta\":%lld,\n\"last_coin_at\":%lld,\n"
      "\"last_coin_reason\":\"%s\",\n"
      "\"stats\":{\"kills\":%u,\"deaths\":%u,\"warns\":%u},\n"
      "\"kills\":%u,\n\"deaths\":%u,\n\"warns\":%u,\n"
      "\"bg_team\":%u,\n\"bg_kills\":%u,\n"
      "\"hazard_survivals\":%u,\n"
      "\"muted_until\":%lld,\n\"banned_until\":%lld,\n"
      "\"sessions\":{\"fingerprint\":\"%s\",\"expires_at\":%lld},\n"
      "\"session_fingerprint\":\"%s\",\n"
      "\"session_expires_at\":%lld,\n"
      "\"created_at\":%lld,\n\"updated_at\":%lld,\n"
      "\"task_type\":\"%s\",\n\"task_progress\":%u,\n"
      "\"task_target\":%u,\n\"next_message_id\":%u,\n",
      account->account_id, account->identity_type, steam, display,
      safe_name, canonical, account->password_hash,
      account->password_salt, account->recovery_method,
      account->language, account->role, account->coins,
      account->last_coin_delta, account->last_coin_at,
      coin_reason,
      account->kills, account->deaths, account->warns,
      account->kills, account->deaths, account->warns,
      account->bg_team, account->bg_kills,
      account->hazard_survivals,
      account->muted_until, account->banned_until, fingerprint,
      account->session_expires_at, fingerprint,
      account->session_expires_at, account->created_at,
      account->updated_at, task, account->task_progress,
      account->task_target, account->next_message_id);
   fprintf(file, "\"friends\":[");
   for (i = 0; i < account->friend_count; ++i)
   {
      char escaped[256];
      xai_json_escape(account->friends[i], escaped, sizeof(escaped));
      fprintf(file, "%s\"%s\"", i ? "," : "", escaped);
   }
   fprintf(file, "],\n");
   for (i = 0; i < account->friend_count; ++i)
   {
      char escaped[256];
      xai_json_escape(account->friends[i], escaped, sizeof(escaped));
      fprintf(file, "\"friend_%d\":\"%s\",\n", i, escaped);
   }
   fprintf(file, "\"friend_requests\":[");
   for (i = 0; i < account->friend_request_count; ++i)
   {
      char escaped[256];
      xai_json_escape(account->friend_requests[i], escaped,
                      sizeof(escaped));
      fprintf(file, "%s\"%s\"", i ? "," : "", escaped);
   }
   fprintf(file, "],\n");
   for (i = 0; i < account->friend_request_count; ++i)
   {
      char escaped[256];
      xai_json_escape(account->friend_requests[i], escaped,
                      sizeof(escaped));
      fprintf(file, "\"friend_request_%d\":\"%s\",\n", i, escaped);
   }
   fprintf(file, "\"blocked\":[");
   for (i = 0; i < account->blocked_count; ++i)
   {
      char escaped[256];
      xai_json_escape(account->blocked[i], escaped, sizeof(escaped));
      fprintf(file, "%s\"%s\"", i ? "," : "", escaped);
   }
   fprintf(file, "],\n");
   for (i = 0; i < account->blocked_count; ++i)
   {
      char escaped[256];
      xai_json_escape(account->blocked[i], escaped, sizeof(escaped));
      fprintf(file, "\"blocked_%d\":\"%s\",\n", i, escaped);
   }
   fprintf(file, "\"messages\":[");
   for (i = 0; i < account->message_count; ++i)
   {
      char sender[192], text[512];
      const xai_message_t *message = &account->messages[i];
      xai_json_escape(message->sender, sender, sizeof(sender));
      xai_json_escape(message->text, text, sizeof(text));
      fprintf(file,
         "%s{\"id\":%u,\"sender_id\":%u,\"sender\":\"%s\","
         "\"text\":\"%s\",\"at\":%lld,\"unread\":%d,\"outgoing\":%d}",
         i ? "," : "", message->id, message->sender_id,
         sender, text, message->sent_at, message->unread,
         message->outgoing);
   }
   fprintf(file, "],\n");
   for (i = 0; i < account->message_count; ++i)
   {
      char sender[192], text[512];
      const xai_message_t *message = &account->messages[i];
      xai_json_escape(message->sender, sender, sizeof(sender));
      xai_json_escape(message->text, text, sizeof(text));
      fprintf(file,
         "\"message_%d_id\":%u,\n\"message_%d_sender_id\":%u,\n"
         "\"message_%d_sender\":\"%s\",\n"
         "\"message_%d_text\":\"%s\",\n"
         "\"message_%d_at\":%lld,\n\"message_%d_unread\":%d,\n"
         "\"message_%d_outgoing\":%d%s\n",
         i, message->id, i, message->sender_id, i, sender,
         i, text, i, message->sent_at, i, message->unread,
         i, message->outgoing,
         i + 1 < account->message_count ? "," : "");
   }
   if (!account->message_count)
      fprintf(file, "\"message_count\":0\n");
   else
      fprintf(file, ",\"message_count\":%d\n", account->message_count);
   fprintf(file, "}\n");
   ok = fflush(file) == 0 && fclose(file) == 0;
   if (!ok)
   {
      remove(temporary);
      ++g_xai_state_write_errors;
      safe_strcopy(g_xai_state_last_error,
                   sizeof(g_xai_state_last_error),
                   "account-temp-write-failed");
      return 0;
   }
#ifdef _WIN32
   ok = MoveFileExA(temporary, path,
                    MOVEFILE_REPLACE_EXISTING |
                    MOVEFILE_WRITE_THROUGH) != 0;
#else
   ok = rename(temporary, path) == 0;
#endif
   if (!ok)
   {
      remove(temporary);
      ++g_xai_state_write_errors;
      safe_strcopy(g_xai_state_last_error,
                   sizeof(g_xai_state_last_error),
                   "account-atomic-replace-failed");
      return 0;
   }
   ++g_xai_state_write_count;
   safe_strcopy(g_xai_state_last_error,
                sizeof(g_xai_state_last_error), "yok");
   return 1;
}

static int xai_find_account(const char *canonical,
                            xai_account_t *account,
                            unsigned int *available_id)
{
   unsigned int base = xai_account_base_id(canonical);
   unsigned int probe;
   if (available_id) *available_id = 0;
   for (probe = 0; probe < 64; ++probe)
   {
      unsigned int id = 100000000U +
         ((base - 100000000U + probe) % 900000000U);
      xai_account_t loaded;
      char path[512];
      struct stat info;
      xai_account_path(id, path, sizeof(path));
      if (stat(path, &info) != 0)
      {
         if (available_id && !*available_id) *available_id = id;
         continue;
      }
      if (xai_account_load_id(id, &loaded) &&
          !strcmp(loaded.canonical_name, canonical))
      {
         if (account) *account = loaded;
         return 1;
      }
   }
   return 0;
}

static int xai_session_slot(edict_t *player)
{
   int slot = player ? ENTINDEX(player) - 1 : -1;
   return slot >= 0 && slot < XAI_BOT_SLOTS ? slot : -1;
}

static xai_session_t *xai_session(edict_t *player)
{
   int slot = xai_session_slot(player);
   if (slot < 0 || !g_xai_sessions[slot].active ||
       g_xai_sessions[slot].player != player)
      return NULL;
   return &g_xai_sessions[slot];
}

static unsigned long long xai_new_session_id(unsigned int account_id,
                                             int slot)
{
   unsigned long long counter = g_xai_next_session_id++;
   unsigned long long now = (unsigned long long)time(NULL);
   unsigned long long value =
      (now << 24) ^ ((unsigned long long)account_id << 5) ^
      ((unsigned long long)(slot + 1) << 1) ^ counter;
   if (!value) value = counter ? counter : 1;
   return value;
}

static void xai_set_live_name(edict_t *player, const char *safe_name)
{
   char name[32];
   char *info;
   if (!player || player->free || !safe_name || !safe_name[0] ||
       !g_engfuncs.pfnGetInfoKeyBuffer ||
       !g_engfuncs.pfnSetClientKeyValue)
      return;
   safe_strcopy(name, sizeof(name), safe_name);
   for (int i = 0; name[i]; ++i)
      if ((unsigned char)name[i] < 32 || name[i] == '"' ||
          name[i] == ';' || name[i] == '\\')
         name[i] = '-';
   info = GET_INFOKEYBUFFER(player);
   SET_CLIENT_KEYVALUE(ENTINDEX(player), info, "name", name);
   if (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT))
   {
      int bot_index = UTIL_GetBotIndex(player);
      if (bot_index >= 0 && bot_index < XAI_BOT_SLOTS)
         safe_strcopy(bots[bot_index].name,
                      sizeof(bots[bot_index].name), name);
   }
}

static void xai_personal_glow_restore(xai_session_t *session)
{
   if (!session || !session->player || session->player->free ||
       session->glow_until <= 0.0)
      return;
   if (session->player->v.renderfx == kRenderFxGlowShell &&
       session->player->v.rendercolor.x == 80.0f &&
       session->player->v.rendercolor.y == 255.0f &&
       session->player->v.rendercolor.z == 80.0f)
   {
      session->player->v.renderfx = session->glow_saved_renderfx;
      session->player->v.renderamt = session->glow_saved_renderamt;
      session->player->v.rendercolor = session->glow_saved_rendercolor;
   }
   session->glow_until = 0.0;
}

static void xai_personal_glow_apply(xai_session_t *session,
                                    double seconds)
{
   if (!session || !session->player || session->player->free) return;
   if (session->glow_until > 0.0)
      xai_personal_glow_restore(session);
   session->glow_saved_renderfx = session->player->v.renderfx;
   session->glow_saved_renderamt = session->player->v.renderamt;
   session->glow_saved_rendercolor = session->player->v.rendercolor;
   session->player->v.renderfx = kRenderFxGlowShell;
   session->player->v.renderamt = 16.0f;
   session->player->v.rendercolor = Vector(80.0f, 255.0f, 80.0f);
   session->glow_until = UTIL_GetSecs() + seconds;
}

static void xai_player_fingerprint(edict_t *player, char output[65])
{
   char source[256];
   int slot = xai_session_slot(player);
   const char *auth =
      player && g_engfuncs.pfnGetPlayerAuthId ?
      (*g_engfuncs.pfnGetPlayerAuthId)(player) : "";
   const char *address =
      slot >= 0 ? g_connection_address[slot] : "";
   safevoid_snprintf(source, sizeof(source), "xai-session-v1|%s|%s",
                     auth ? auth : "", address ? address : "");
   xai_hash_bytes(source, strlen(source), output);
   memset(source, 0, sizeof(source));
}

static int xai_restore_remembered_session(edict_t *player)
{
   char fingerprint[65];
   char path[512];
   char json[512];
   char stored_fingerprint[65];
   xai_account_t account;
   unsigned int active_ids[XAI_BOT_SLOTS];
   unsigned int account_id;
   long long expires_at;
   long long now = (long long)time(NULL);
   int slot = xai_session_slot(player);
   int i;
   if (!player || slot < 0 ||
       (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return 0;
   xai_player_fingerprint(player, fingerprint);
   xai_remember_path(fingerprint, path, sizeof(path));
   if (!xai_read_file(path, json, sizeof(json))) return 0;
   account_id = (unsigned int)xai_json_u64(json, "account_id", 0);
   expires_at = xai_json_i64(json, "expires_at", 0);
   stored_fingerprint[0] = '\0';
   xai_json_string(json, "fingerprint", stored_fingerprint,
                   sizeof(stored_fingerprint));
   if (!account_id ||
       !xai_account_load_id(account_id, &account) ||
       !XaiCore_RememberSessionValid(
          account_id, expires_at, stored_fingerprint,
          account.account_id, account.session_expires_at,
          account.session_fingerprint, fingerprint, now))
   {
      xai_remember_delete(fingerprint);
      return 0;
   }
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      active_ids[i] = g_xai_sessions[i].active ?
         g_xai_sessions[i].account.account_id : 0;
   if (XaiCore_SessionConflict(account_id, active_ids,
                               XAI_BOT_SLOTS, slot))
      return 0;
   memset(&g_xai_sessions[slot], 0, sizeof(g_xai_sessions[slot]));
   g_xai_sessions[slot].active = 1;
   g_xai_sessions[slot].remember = 1;
   g_xai_sessions[slot].player = player;
   g_xai_sessions[slot].userid = GETPLAYERUSERID(player);
   g_xai_sessions[slot].session_id =
      xai_new_session_id(account.account_id, slot);
   g_xai_sessions[slot].account = account;
   xai_set_live_name(player, account.display_name_safe);
   return 1;
}

int XaibotRuntime_BlockHazardTouch(edict_t *hazard, edict_t *player)
{
   const char *classname;
   xai_session_t *session;
   if (!hazard || !player || hazard->free || player->free)
      return 0;
   classname = hazard->v.classname ?
      STRING(hazard->v.classname) : "";
   if (stricmp(classname, "trigger_hurt")) return 0;
   if (XaibotRuntime_SpawnShieldActive(player)) return 1;
   session = xai_session(player);
   return session &&
      session->hazard_shield_until > UTIL_GetSecs();
}

static int xai_is_steam_identity(edict_t *player, const char **auth_out)
{
   const char *auth =
      player && g_engfuncs.pfnGetPlayerAuthId ?
      (*g_engfuncs.pfnGetPlayerAuthId)(player) : "";
   if (auth_out) *auth_out = auth ? auth : "";
   return auth && auth[0] &&
          stricmp(auth, "STEAM_ID_LAN") &&
          stricmp(auth, "VALVE_ID_LAN") &&
          stricmp(auth, "STEAM_ID_PENDING") &&
          (starts_with(auth, "STEAM_") ||
           starts_with(auth, "VALVE_"));
}

static void xai_print(edict_t *player, const char *format, ...)
{
   char message[1024];
   va_list ap;
   va_start(ap, format);
   vsnprintf(message, sizeof(message), format, ap);
   va_end(ap);
   message[sizeof(message) - 1] = '\0';
   if (player && !player->free && g_engfuncs.pfnClientPrintf)
      (*g_engfuncs.pfnClientPrintf)(player, print_console, message);
   else
      UTIL_ConsolePrintf("%s", message);
}

static const char *xai_local_text(edict_t *player,
                                  const char *turkish,
                                  const char *english)
{
   xai_session_t *session = xai_session(player);
   const char *language = session && session->account.language[0] ?
      session->account.language : XaibotConfig_GetLanguage();
   return language && !stricmp(language, "en") ? english : turkish;
}

static edict_t *xai_find_player_exact(const char *name)
{
   int i;
   if (!name || !name[0] || !gpGlobals) return NULL;
   for (i = 1; i <= gpGlobals->maxClients; ++i)
   {
      edict_t *player = INDEXENT(i);
      const char *live;
      if (!player || player->free) continue;
      live = player->v.netname ? STRING(player->v.netname) : "";
      if (!strcmp(live, name)) return player;
   }
   return NULL;
}

static int xai_list_contains_token(const char *list, const char *token)
{
   const char *p = list;
   size_t token_length;
   if (!list || !token || !token[0]) return 0;
   token_length = strlen(token);
   while (*p)
   {
      const char *start;
      size_t length;
      while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';') ++p;
      start = p;
      while (*p && *p != ' ' && *p != '\t' &&
             *p != ',' && *p != ';')
         ++p;
      length = (size_t)(p - start);
      if (length == token_length &&
          !strnicmp(start, token, token_length))
         return 1;
   }
   return 0;
}

static int xai_list_contains_account_id(const char *list,
                                        unsigned int account_id)
{
   char value[24];
   if (!account_id) return 0;
   safevoid_snprintf(value, sizeof(value), "%u", account_id);
   return xai_list_contains_token(list, value);
}

static int xai_valid_steam_token(const char *auth)
{
   int i;
   int colons = 0;
   if (!auth ||
       (strnicmp(auth, "STEAM_", 6) &&
        strnicmp(auth, "VALVE_", 6)))
      return 0;
   for (i = 6; auth[i]; ++i)
   {
      if (auth[i] == ':') ++colons;
      else if (!isdigit((unsigned char)auth[i])) return 0;
   }
   return colons == 2;
}

static int xai_role_level(const char *role)
{
   if (role && !stricmp(role, "admin")) return XAI_ACCESS_ADMIN;
   if (role && !stricmp(role, "moderator")) return XAI_ACCESS_MODERATOR;
   if (role && !stricmp(role, "registered"))
      return XAI_ACCESS_REGISTERED;
   return XAI_ACCESS_PUBLIC;
}

static int xai_account_admin(edict_t *player)
{
   xai_session_t *session;
   const char *auth;
   const char *list;
   int online_identity;
   int dedicated;
   if (!player) return 0;
   if (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)) return 0;
   if (!XaibotConfig_GetBool(
          "xai_admin_enabled",
          XaibotConfig_GetBool("human_admin_enabled", 1)))
      return 0;
   dedicated = g_engfuncs.pfnIsDedicatedServer ?
      IS_DEDICATED_SERVER() : 1;
   if (!dedicated && ENTINDEX(player) == 1 &&
       XaibotConfig_GetBool(
          "xai_admin_allow_listen_server_host", 1))
      return 1;
   auth = g_engfuncs.pfnGetPlayerAuthId ?
          (*g_engfuncs.pfnGetPlayerAuthId)(player) : "";
   list = XaibotConfig_GetString(
      "xai_admin_steamids",
      XaibotConfig_GetString("human_admin_steamids", ""));
   if (xai_valid_steam_token(auth) &&
       xai_list_contains_token(list, auth))
      return 1;
   session = xai_session(player);
   if (session &&
       xai_list_contains_account_id(
          XaibotConfig_GetString("xai_admin_account_ids", ""),
          session->account.account_id))
      return 1;
   online_identity = xai_is_steam_identity(player, NULL);
   if ((!online_identity &&
        XaibotConfig_GetBool(
           "xai_admin_allow_nick_only_offline", 1)) ||
       (online_identity &&
        XaibotConfig_GetBool(
           "xai_admin_allow_nick_only_online", 0)))
   {
      const char *name =
         player->v.netname ? STRING(player->v.netname) : "";
      if (xai_list_contains_token(
             XaibotConfig_GetString(
                "xai_admin_names_offline",
                XaibotConfig_GetString("human_admin_names", "")),
             name))
         return 1;
   }
   return 0;
}

static int xai_account_moderator(edict_t *player)
{
   xai_session_t *session;
   const char *auth;
   if (xai_account_admin(player)) return 1;
   if (!player || !XaibotConfig_GetBool("moderator_enabled", 1))
      return 0;
   auth = g_engfuncs.pfnGetPlayerAuthId ?
      (*g_engfuncs.pfnGetPlayerAuthId)(player) : "";
   if (xai_valid_steam_token(auth) &&
       xai_list_contains_token(
          XaibotConfig_GetString(
             "xai_moderator_steamids",
             XaibotConfig_GetString("moderator_steamids", "")), auth))
      return 1;
   session = xai_session(player);
   if (session &&
       xai_list_contains_account_id(
          XaibotConfig_GetString("xai_moderator_account_ids", ""),
          session->account.account_id))
      return 1;
   if (player &&
       !xai_is_steam_identity(player, NULL) &&
       XaibotConfig_GetBool(
          "xai_admin_allow_nick_only_offline", 1) &&
       xai_list_contains_token(
          XaibotConfig_GetString(
             "xai_moderator_names_offline",
             XaibotConfig_GetString("moderator_names", "")),
          player->v.netname ? STRING(player->v.netname) : ""))
      return 1;
   return session && XaiCore_AccessAllowed(
      XAI_ACCESS_MODERATOR, xai_role_level(session->account.role), 0,
      XaibotConfig_Debug());
}

int XaibotRuntime_ResolveCommandContext(
   edict_t *player, int source, xai_command_context_t *context)
{
   xai_session_t *session;
   if (!context) return 0;
   memset(context, 0, sizeof(*context));
   context->player = player;
   context->source = source;
   context->is_bot = player &&
      !!(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT));
   context->is_human = player && !context->is_bot;
   context->trusted_console = !player &&
      source == XAI_COMMAND_SERVER_CONSOLE;
   context->human_admin = xai_account_admin(player);
   context->role_id = context->trusted_console ?
      XAI_ROLE_SERVER_CONSOLE : XAI_ROLE_GUEST;
   safe_strcopy(context->language, sizeof(context->language),
                XaibotConfig_GetLanguage());
   context->role_level = XAI_ACCESS_PUBLIC;
   if (!player)
   {
      safe_strcopy(context->role, sizeof(context->role),
                   XaiCore_RoleName(context->role_id));
      return 1;
   }
   session = xai_session(player);
   if (session)
   {
      context->account_id = session->account.account_id;
      context->session_id = session->session_id;
      safe_strcopy(context->role, sizeof(context->role),
                   session->account.role);
      safe_strcopy(context->language, sizeof(context->language),
                   session->account.language);
      context->role_level = xai_role_level(session->account.role);
      context->role_id = !stricmp(session->account.role, "moderator") ?
         XAI_ROLE_MODERATOR : XAI_ROLE_REGISTERED;
   }
   if (context->is_bot)
   {
      context->role_id =
         runtime_player_slot(player) == g_admin_slot ?
            XAI_ROLE_BOT_ADMIN : XAI_ROLE_BOT;
      context->role_level =
         context->role_id == XAI_ROLE_BOT_ADMIN ?
            XAI_ACCESS_ADMIN : XAI_ACCESS_REGISTERED;
   }
   else if (context->human_admin)
   {
      context->role_id =
         XaibotConfig_GetBool("xai_developer_debug_enabled", 0) &&
         XaibotConfig_Debug() ?
            XAI_ROLE_DEVELOPER_DEBUG : XAI_ROLE_HUMAN_ADMIN;
      context->role_level = XAI_ACCESS_HUMAN_ADMIN;
   }
   else if (xai_account_moderator(player))
   {
      context->role_id = XAI_ROLE_MODERATOR;
      context->role_level = XAI_ACCESS_MODERATOR;
   }
   safe_strcopy(context->role, sizeof(context->role),
                XaiCore_RoleName(context->role_id));
   if (g_engfuncs.pfnGetInfoKeyBuffer && g_engfuncs.pfnInfoKeyValue)
   {
      char *info = GET_INFOKEYBUFFER(player);
      const char *team = INFOKEY_VALUE(info, "team");
      if (!team || !team[0]) team = INFOKEY_VALUE(info, "model");
      safe_strcopy(context->team, sizeof(context->team),
                   team && team[0] ? team : "unknown");
   }
   else
      safe_strcopy(context->team, sizeof(context->team), "unknown");
   return 1;
}

static int xai_join_arguments(int argc, const char **argv, int start,
                              char *output, int output_size)
{
   int i;
   int used = 0;
   if (!output || output_size < 1) return 0;
   output[0] = '\0';
   for (i = start; i < argc; ++i)
   {
      int needed;
      if (!argv[i] || !argv[i][0]) continue;
      needed = (used ? 1 : 0) + (int)strlen(argv[i]);
      if (needed >= output_size - used)
      {
         output[output_size - 1] = '\0';
         return 0;
      }
      if (used) output[used++] = ' ';
      memcpy(output + used, argv[i], strlen(argv[i]));
      used += (int)strlen(argv[i]);
      output[used] = '\0';
   }
   return used > 0;
}

static int xai_register_command(edict_t *player, int argc,
                                const char **argv)
{
   char canonical[96];
   xai_account_t account;
   unsigned int id = 0;
   unsigned char salt_bytes[16];
   const char *auth = "";
   int slot = xai_session_slot(player);
   long long now = (long long)time(NULL);
   if (!player || slot < 0)
   {
      xai_print(player, "XAI: Kayit yalnizca gercek oyuncu istemcisinden yapilir.\n");
      return 1;
   }
   if (argc < 3 || !argv[1] || !argv[2])
   {
      xai_print(player, "Kullanim: xai kayit <nick> <password>\n");
      return 1;
   }
   if (strlen(argv[2]) < 6 || strlen(argv[2]) > 64)
   {
      xai_print(player, "XAI: Parola 6-64 karakter olmali; parola yazdirilmadi.\n");
      return 1;
   }
   if (!XaibotRuntime_CanonicalizeName(
          argv[1], canonical, sizeof(canonical)))
   {
      xai_print(player, "XAI: Nick guvenli bir kimlige donusturulemedi.\n");
      return 1;
   }
   if (xai_find_account(canonical, &account, &id))
   {
      xai_print(player, "XAI: Bu hesap zaten kayitli.\n");
      return 1;
   }
   if (!id)
   {
      xai_print(player, "XAI: Hesap ID alani dolu; yoneticiye bildirin.\n");
      return 1;
   }
   memset(&account, 0, sizeof(account));
   account.account_id = id;
   safe_strcopy(account.canonical_name,
                sizeof(account.canonical_name), canonical);
   safe_strcopy(account.display_name,
                sizeof(account.display_name), argv[1]);
   safe_strcopy(account.display_name_safe,
                sizeof(account.display_name_safe), canonical);
   safe_strcopy(account.identity_type,
                sizeof(account.identity_type),
                xai_is_steam_identity(player, &auth) ?
                   "steam" : "nonsteam_password");
   if (auth) safe_strcopy(account.steam_id,
                          sizeof(account.steam_id), auth);
   safe_strcopy(account.recovery_method,
                sizeof(account.recovery_method), "password");
   safe_strcopy(account.language, sizeof(account.language),
                XaibotConfig_GetLanguage());
   safe_strcopy(account.role, sizeof(account.role), "registered");
   account.coins = (unsigned long long)XaibotConfig_GetInt(
      "xai_coin_start_amount", 100);
   account.created_at = account.updated_at = now;
   account.next_message_id = 1;
   if (!xai_secure_random(salt_bytes, sizeof(salt_bytes)))
   {
      memset(salt_bytes, 0, sizeof(salt_bytes));
      xai_print(player,
         "XAI: Isletim sistemi guvenli rastgele kaynagi kullanilamadi; kayit reddedildi.\n");
      return 1;
   }
   xai_hex(salt_bytes, sizeof(salt_bytes),
           account.password_salt, sizeof(account.password_salt));
   xai_password_hash(argv[2], account.password_salt,
                     account.password_hash);
   memset(salt_bytes, 0, sizeof(salt_bytes));
   if (!xai_account_write(&account))
   {
      xai_print(player, "XAI: Hesap atomik olarak yazilamadi: %s\n",
                g_xai_state_last_error);
      return 1;
   }
   memset(&g_xai_sessions[slot], 0, sizeof(g_xai_sessions[slot]));
   g_xai_sessions[slot].active = 1;
   g_xai_sessions[slot].player = player;
   g_xai_sessions[slot].userid = GETPLAYERUSERID(player);
   g_xai_sessions[slot].session_id = xai_new_session_id(id, slot);
   g_xai_sessions[slot].account = account;
   xai_set_live_name(player, account.display_name_safe);
   xai_print(player, "XAI: Kayit tamam. Hesap ID: %u; XAI-COIN: %llu\n",
             id, account.coins);
   return 1;
}

static void xai_record_login_failure(edict_t *player)
{
   int slot = xai_session_slot(player);
   if (slot < 0) return;
   ++g_security_login_fail_count[slot];
   if (g_security_login_fail_count[slot] >= 5)
   {
      ++g_security_alert_count[slot];
      safe_strcopy(g_security_last_reason[slot],
                   sizeof(g_security_last_reason[slot]),
                   "login-brute-force-observed");
   }
}

static int xai_login_command(edict_t *player, int argc,
                             const char **argv)
{
   char canonical[96];
   char password_hash[65];
   char fingerprint[65];
   xai_account_t account;
   xai_account_t previous;
   int slot = xai_session_slot(player);
   int remember;
   int i;
   unsigned int active_ids[XAI_BOT_SLOTS];
   long long now = (long long)time(NULL);
   if (!player || slot < 0)
   {
      xai_print(player, "XAI: Giris yalnizca gercek oyuncu istemcisinden yapilir.\n");
      return 1;
   }
   if (argc < 3)
   {
      xai_print(player, "Kullanim: xai giris <nick> <password> [beni-hatirla]\n");
      return 1;
   }
   if (!XaibotRuntime_CanonicalizeName(
          argv[1], canonical, sizeof(canonical)) ||
       !xai_find_account(canonical, &account, NULL))
   {
      xai_record_login_failure(player);
      xai_print(player, "XAI: Hesap veya parola gecersiz.\n");
      return 1;
   }
   xai_password_hash(argv[2], account.password_salt, password_hash);
   if (!xai_secure_equal(
          password_hash, account.password_hash, 64))
   {
      memset(password_hash, 0, sizeof(password_hash));
      xai_record_login_failure(player);
      xai_print(player, "XAI: Hesap veya parola gecersiz.\n");
      return 1;
   }
   memset(password_hash, 0, sizeof(password_hash));
   if (account.banned_until > now)
   {
      xai_print(player, "XAI: Hesap yasakli; kalan sure %lld saniye.\n",
                account.banned_until - now);
      return 1;
   }
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      active_ids[i] = g_xai_sessions[i].active ?
         g_xai_sessions[i].account.account_id : 0;
   if (XaiCore_SessionConflict(
          account.account_id, active_ids, XAI_BOT_SLOTS, slot))
   {
      xai_print(player, "XAI: Hesap baska bir oturumda aktif.\n");
      return 1;
   }
   xai_player_fingerprint(player, fingerprint);
   if (account.session_expires_at > now &&
       account.session_fingerprint[0] &&
       strcmp(account.session_fingerprint, fingerprint))
   {
      xai_print(player,
         "XAI: Etkin oturum farkli konum/parmak izinde; once eski oturumdan cikis yapin.\n");
      return 1;
   }
   remember = argc > 3 && argv[3] &&
              (!stricmp(argv[3], "beni-hatirla") ||
               !stricmp(argv[3], "remember"));
   previous = account;
   account.updated_at = now;
   account.session_expires_at = now +
      (remember ? XaibotConfig_GetInt("remember_me_days", 30) * 86400LL :
                  4LL * 3600LL);
   safe_strcopy(account.session_fingerprint,
                sizeof(account.session_fingerprint), fingerprint);
   if (!xai_account_write(&account))
   {
      xai_print(player, "XAI: Oturum durumu yazilamadi.\n");
      return 1;
   }
   if (remember && !xai_remember_write(&account))
   {
      xai_account_write(&previous);
      xai_print(player,
         "XAI: Beni-hatirla indeksi atomik yazilamadi; giris reddedildi.\n");
      return 1;
   }
   memset(&g_xai_sessions[slot], 0, sizeof(g_xai_sessions[slot]));
   g_xai_sessions[slot].active = 1;
   g_xai_sessions[slot].remember = remember;
   g_xai_sessions[slot].player = player;
   g_xai_sessions[slot].userid = GETPLAYERUSERID(player);
   g_xai_sessions[slot].session_id =
      xai_new_session_id(account.account_id, slot);
   g_xai_sessions[slot].account = account;
   xai_set_live_name(player, account.display_name_safe);
   g_security_login_fail_count[slot] = 0;
   g_security_last_buttons[slot] = 0;
   xai_print(player,
      "XAI: Giris basarili. Hesap=%u rol=%s dil=%s coin=%llu oturum=%s\n",
      account.account_id, account.role, account.language,
      account.coins, remember ? "30-gun" : "gecici");
   return 1;
}

static void xai_logout(edict_t *player, int explicit_logout)
{
   xai_session_t *session = xai_session(player);
   int slot = xai_session_slot(player);
   if (!session) return;
   if (explicit_logout || !session->remember)
   {
      xai_remember_delete(session->account.session_fingerprint);
      session->account.session_expires_at = 0;
      session->account.session_fingerprint[0] = '\0';
      session->account.updated_at = (long long)time(NULL);
      xai_account_write(&session->account);
   }
   if (slot >= 0)
   {
      xai_personal_glow_restore(session);
      memset(&g_xai_sessions[slot], 0, sizeof(g_xai_sessions[slot]));
      if (explicit_logout && g_xai_temp_alias[slot][0])
         xai_set_live_name(player, g_xai_temp_alias[slot]);
   }
}

static int xai_password_reset(edict_t *player, int argc,
                              const char **argv)
{
   xai_session_t *session = xai_session(player);
   xai_account_t previous;
   char old_hash[65];
   unsigned char salt_bytes[16];
   if (!session)
   {
      xai_print(player,
         "XAI: Parola degisikligi icin once giris yapin.\n");
      return 1;
   }
   previous = session->account;
   if (argc < 3 || strlen(argv[1]) > 64 ||
       strlen(argv[2]) < 6 || strlen(argv[2]) > 64)
   {
      xai_print(player,
         "Kullanim: xai sifre-sifirla <eski> <yeni-6-64>; parola yazdirilmaz.\n");
      return 1;
   }
   xai_password_hash(argv[1], session->account.password_salt,
                     old_hash);
   if (!xai_secure_equal(
          old_hash, session->account.password_hash, 64))
   {
      memset(old_hash, 0, sizeof(old_hash));
      xai_record_login_failure(player);
      xai_print(player, "XAI: Eski parola gecersiz.\n");
      return 1;
   }
   memset(old_hash, 0, sizeof(old_hash));
   if (!xai_secure_random(salt_bytes, sizeof(salt_bytes)))
   {
      memset(salt_bytes, 0, sizeof(salt_bytes));
      xai_print(player,
         "XAI: Guvenli rastgele kaynagi kullanilamadi; parola degismedi.\n");
      return 1;
   }
   xai_hex(salt_bytes, sizeof(salt_bytes),
           session->account.password_salt,
           sizeof(session->account.password_salt));
   memset(salt_bytes, 0, sizeof(salt_bytes));
   xai_password_hash(argv[2], session->account.password_salt,
                     session->account.password_hash);
   xai_remember_delete(session->account.session_fingerprint);
   session->account.session_expires_at = 0;
   session->account.session_fingerprint[0] = '\0';
   session->account.updated_at = (long long)time(NULL);
   if (!xai_account_write(&session->account))
   {
      session->account = previous;
      xai_print(player,
         "XAI: Yeni parola atomik duruma yazilamadi.\n");
   }
   else
      xai_print(player,
         "XAI: Parola yenilendi; kalici hatirlama oturumu iptal edildi.\n");
   return 1;
}

static int xai_coin_apply(xai_account_t *account, long long delta,
                          const char *reason)
{
   unsigned long long updated;
   if (!account ||
       !XaibotRuntime_CoinApply(account->coins, delta, &updated))
      return 0;
   account->coins = updated;
   account->last_coin_delta = delta;
   account->last_coin_at = (long long)time(NULL);
   safe_strcopy(account->last_coin_reason,
                sizeof(account->last_coin_reason),
                reason && reason[0] ? reason : "unspecified");
   account->updated_at = account->last_coin_at;
   return 1;
}

static int xai_coin_transaction(xai_session_t *session, long long delta,
                                const char *reason)
{
   xai_account_t previous;
   if (!session) return 0;
   previous = session->account;
   if (!xai_coin_apply(&session->account, delta, reason))
      return 0;
   if (!xai_account_write(&session->account))
   {
      session->account = previous;
      return 0;
   }
   return 1;
}

static void xai_sync_account_sessions(const xai_account_t *account)
{
   int i;
   if (!account || !account->account_id) return;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (g_xai_sessions[i].active &&
          g_xai_sessions[i].account.account_id == account->account_id)
         g_xai_sessions[i].account = *account;
}

static int xai_coin_transaction_account(unsigned int account_id,
                                        long long delta,
                                        const char *reason,
                                        xai_account_t *updated)
{
   xai_account_t account;
   if (!account_id || !xai_account_load_id(account_id, &account) ||
       !xai_coin_apply(&account, delta, reason) ||
       !xai_account_write(&account))
      return 0;
   xai_sync_account_sessions(&account);
   if (updated) *updated = account;
   return 1;
}

static int xai_resolve_account_selector(const char *selector,
                                        unsigned int *account_id)
{
   const char *digits = selector;
   char *end = NULL;
   unsigned long value;
   edict_t *player;
   xai_session_t *session;
   if (account_id) *account_id = 0;
   if (!selector || !selector[0] || !account_id) return 0;
   if (*digits == '#') ++digits;
   if (*digits)
   {
      errno = 0;
      value = strtoul(digits, &end, 10);
      if (!errno && end && !*end && value > 0 &&
          value <= 0xffffffffUL)
      {
         xai_account_t account;
         if (xai_account_load_id((unsigned int)value, &account))
         {
            *account_id = account.account_id;
            return 1;
         }
         return 0;
      }
   }
   player = xai_find_player_exact(selector);
   session = xai_session(player);
   if (!session) return 0;
   *account_id = session->account.account_id;
   return 1;
}

static int xai_parse_positive_amount(const char *text, long long *amount)
{
   char *end = NULL;
   long long parsed;
   if (amount) *amount = 0;
   if (!text || !text[0] || !amount) return 0;
   errno = 0;
   parsed = strtoll(text, &end, 10);
   if (errno || end == text || !end || *end || parsed <= 0)
      return 0;
   *amount = parsed;
   return 1;
}

static int xai_coin_ranking(edict_t *player)
{
   int order[XAI_BOT_SLOTS];
   int count = 0;
   int i;
   int j;
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (g_xai_sessions[i].active)
         order[count++] = i;
   for (i = 0; i < count; ++i)
      for (j = i + 1; j < count; ++j)
         if (g_xai_sessions[order[j]].account.coins >
             g_xai_sessions[order[i]].account.coins)
         {
            int swap = order[i];
            order[i] = order[j];
            order[j] = swap;
         }
   xai_print(player,
      "XAI-COIN cevrimici siralama (%d hesap, sabit ve I/O'suz):\n",
      count);
   for (i = 0; i < count; ++i)
   {
      xai_session_t *ranked = &g_xai_sessions[order[i]];
      xai_print(player, "%d. %s - %llu\n", i + 1,
                ranked->account.display_name,
                ranked->account.coins);
   }
   return 1;
}

static int xai_shop_purchase(edict_t *player, const char *item)
{
   xai_session_t *session = xai_session(player);
   int price = 0;
   int effect = 0;
   int health_cap = XaibotConfig_GetInt("xai_shop_max_health", 250);
   int armor_cap = XaibotConfig_GetInt("xai_shop_max_armor", 250);
   if (!session)
   {
      xai_print(player, "XAI: Satin alma icin hesap girisi gerekli.\n");
      return 1;
   }
   if (!item || !item[0] || !stricmp(item, "durum") ||
       !stricmp(item, "status") || !stricmp(item, "list") ||
       !stricmp(item, "liste") || !stricmp(item, "normal") ||
       !stricmp(item, "mod") || !stricmp(item, "admin") ||
       !stricmp(item, "event") || !stricmp(item, "team") ||
       !stricmp(item, "debug"))
   {
      xai_print(player, "%s",
         xai_local_text(player,
            "XAI Shop (gercek): medkit=25, armor=30, health-upgrade=45, armor-upgrade=45, hazard-shield=60.\n",
            "XAI Shop (live): medkit=25, armor=30, health-upgrade=45, armor-upgrade=45, hazard-shield=60.\n"));
      xai_print(player,
         "Boost: bhop-boost=50, spawn-shield-extension=40, personal-glow=35. HP/AP cap=%d/%d. Unsupported item coin cekmez.\n",
         health_cap, armor_cap);
      xai_print(player,
         "Kategori=%s rol=%s. Satin-al: xai satin-al <item>\n",
         item && item[0] ? item : "normal",
         session->account.role);
      return 1;
   }
   if (health_cap < 100) health_cap = 100;
   if (health_cap > 500) health_cap = 500;
   if (armor_cap < 100) armor_cap = 100;
   if (armor_cap > 500) armor_cap = 500;
   if (!stricmp(item, "medkit"))
   {
      price = 25;
      effect = 1;
   }
   else if (!stricmp(item, "armor"))
   {
      price = 30;
      effect = 2;
   }
   else if (!stricmp(item, "health-upgrade"))
   {
      price = 45;
      effect = 3;
   }
   else if (!stricmp(item, "armor-upgrade"))
   {
      price = 45;
      effect = 4;
   }
   else if (!stricmp(item, "hazard-shield"))
   {
      price = 60;
      effect = 5;
   }
   else if (!stricmp(item, "bhop-boost") ||
            !stricmp(item, "speed-micro-boost"))
   {
      price = 50;
      effect = 6;
   }
   else if (!stricmp(item, "spawn-shield-extension") ||
            !stricmp(item, "respawn-protection"))
   {
      price = 40;
      effect = 7;
   }
   else if (!stricmp(item, "personal-glow"))
   {
      price = 35;
      effect = 8;
   }
   else
   {
      xai_print(player, "XAI: Item desteklenmiyor veya devre disi; coin alinmadi.\n");
      return 1;
   }
   if (!player || player->free || player->v.health <= 0 ||
       player->v.deadflag != DEAD_NO)
   {
      xai_print(player, "XAI: Item canliyken uygulanabilir; coin alinmadi.\n");
      return 1;
   }
   if ((effect == 1 || effect == 3) &&
       player->v.health >= health_cap)
   {
      xai_print(player, "XAI: Saglik zaten yapilandirilmis tavanda; coin alinmadi.\n");
      return 1;
   }
   if ((effect == 2 || effect == 4) &&
       player->v.armorvalue >= armor_cap)
   {
      xai_print(player, "XAI: Zirh zaten yapilandirilmis tavanda; coin alinmadi.\n");
      return 1;
   }
   if (effect == 7 && !spawn_shield_allowed(player))
   {
      xai_print(player, "XAI: Dogus kalkani bu oyuncu icin kapali; coin alinmadi.\n");
      return 1;
   }
   if (effect == 5 &&
       !XaibotConfig_GetBool("xai_hazard_shield_enabled", 1))
   {
      xai_print(player,
         "XAI: Hazard shield runtime kapali; coin alinmadi.\n");
      return 1;
   }
   if (effect == 8 && XaibotRuntime_SpawnShieldActive(player))
   {
      xai_print(player,
         "XAI: Dogus kalkani glow'u bitince tekrar deneyin; coin alinmadi.\n");
      return 1;
   }
   if (effect == 8 &&
       !XaibotConfig_GetBool("xai_glow_enabled", 1))
   {
      xai_print(player,
         "XAI: Glow runtime kapali; coin alinmadi.\n");
      return 1;
   }
   if (g_xai_event_ends_at > (long long)time(NULL) &&
       !stricmp(g_xai_event_type, "shop-discount"))
   {
      price = (price * 80 + 99) / 100;
      xai_print(player,
         "XAI: Aktif shop-discount etkinligi fiyata %%20 indirim uyguladi.\n");
   }
   if (session->account.coins < (unsigned int)price)
   {
      xai_print(player, "XAI: Yetersiz coin; bakiye=%llu fiyat=%d.\n",
                session->account.coins, price);
      return 1;
   }
   if (!xai_coin_transaction(session, -price, "shop-purchase"))
   {
      xai_print(player, "XAI: Islem atomik olarak tamamlanamadi; item uygulanmadi.\n");
      return 1;
   }
   if (effect == 1)
   {
      player->v.health += 25.0f;
      if (player->v.health > health_cap) player->v.health = health_cap;
      if (player->v.max_health < player->v.health)
         player->v.max_health = player->v.health;
   }
   else if (effect == 2)
   {
      player->v.armorvalue += 25.0f;
      if (player->v.armorvalue > armor_cap)
         player->v.armorvalue = armor_cap;
   }
   else if (effect == 3)
   {
      if (player->v.max_health < player->v.health)
         player->v.max_health = player->v.health;
      if (player->v.max_health < 100.0f)
         player->v.max_health = 100.0f;
      player->v.max_health += 25.0f;
      if (player->v.max_health > health_cap)
         player->v.max_health = health_cap;
      player->v.health += 25.0f;
      if (player->v.health > player->v.max_health)
         player->v.health = player->v.max_health;
   }
   else if (effect == 4)
   {
      player->v.armorvalue += 50.0f;
      if (player->v.armorvalue > armor_cap)
         player->v.armorvalue = armor_cap;
   }
   else if (effect == 5)
   {
      double duration = XaibotConfig_GetInt(
         "xai_hazard_shield_duration_seconds", 45);
      if (duration < 5.0) duration = 5.0;
      if (duration > 300.0) duration = 300.0;
      session->hazard_shield_until = UTIL_GetSecs() + duration;
   }
   else if (effect == 6)
      session->boost_until = UTIL_GetSecs() + 60.0;
   else if (effect == 7)
      spawn_shield_activate(player, 3.0);
   else if (effect == 8)
      xai_personal_glow_apply(session, 60.0);
   xai_print(player, "XAI: %s uygulandi; bakiye=%llu.\n",
             item, session->account.coins);
   return 1;
}

static void xai_bot_shop_tick(edict_t *player, int slot,
                              xai_session_t *session, double now)
{
   const char *item = NULL;
   int maximum;
   float interval;
   if (!player || !session || slot < 0 ||
       !(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)) ||
       !XaibotConfig_GetBool("xai_shop_bots_enabled", 1) ||
       !XaibotConfig_GetBool("bot_shop_enabled", 1) ||
       now < g_bot_shop_next[slot])
      return;
   interval = XaibotConfig_GetFloat(
      "bot_shop_min_interval_seconds", 20.0f);
   if (interval < 5.0f) interval = 5.0f;
   if (interval > 120.0f) interval = 120.0f;
   g_bot_shop_next[slot] = now + interval + (slot % 5);
   maximum = XaibotConfig_GetInt(
      "bot_shop_max_purchase_per_life", 2);
   if (maximum < 0) maximum = 0;
   if (maximum > 8) maximum = 8;
   if (g_bot_shop_purchases[slot] >= maximum) return;
   if (g_hazard_active &&
       session->hazard_shield_until <= now)
      item = "hazard-shield";
   else if (player->v.health > 0.0f &&
            player->v.health < 45.0f)
      item = "medkit";
   else if (player->v.armorvalue < 35.0f)
      item = "armor";
   else if (slot >= 0 && slot < XAI_BOT_SLOTS &&
            bots[slot].waypoint_goal >= 0 &&
            bots[slot].waypoint_goal < num_waypoints &&
            (waypoints[bots[slot].waypoint_goal].origin -
             player->v.origin).Length() > 900.0f &&
            session->boost_until <= now)
      item = "bhop-boost";
   if (!item) return;
   {
      unsigned long long before = session->account.coins;
      xai_shop_purchase(player, item);
      if (session->account.coins < before)
      {
         ++g_bot_shop_purchases[slot];
         safe_strcopy(g_bot_shop_last_item[slot],
                      sizeof(g_bot_shop_last_item[slot]), item);
      }
   }
}

static unsigned int xai_account_add_message(xai_account_t *account,
                                            unsigned int peer_id,
                                            const char *peer_name,
                                            const char *text,
                                            int outgoing)
{
   xai_message_t *entry;
   unsigned int id;
   if (!account || !text || !text[0]) return 0;
   if (account->message_count >= XAI_ACCOUNT_MESSAGES)
   {
      memmove(&account->messages[0], &account->messages[1],
              sizeof(account->messages[0]) *
                 (XAI_ACCOUNT_MESSAGES - 1));
      account->message_count = XAI_ACCOUNT_MESSAGES - 1;
   }
   id = account->next_message_id++;
   if (!account->next_message_id) account->next_message_id = 1;
   entry = &account->messages[account->message_count++];
   memset(entry, 0, sizeof(*entry));
   entry->id = id;
   entry->sender_id = peer_id;
   entry->sent_at = (long long)time(NULL);
   entry->unread = outgoing ? 0 : 1;
   entry->outgoing = outgoing ? 1 : 0;
   safe_strcopy(entry->sender, sizeof(entry->sender),
                peer_name ? peer_name : "unknown");
   safe_strcopy(entry->text, sizeof(entry->text), text);
   account->updated_at = (long long)time(NULL);
   return id;
}

static unsigned int xai_temp_add_message(int slot,
                                         const char *peer_name,
                                         const char *text,
                                         int outgoing)
{
   xai_message_t *entry;
   int count;
   if (slot < 0 || slot >= XAI_BOT_SLOTS || !text || !text[0])
      return 0;
   count = g_xai_temp_message_count[slot];
   if (count >= XAI_TEMP_MESSAGES)
   {
      memmove(&g_xai_temp_messages[slot][0],
              &g_xai_temp_messages[slot][1],
              sizeof(g_xai_temp_messages[slot][0]) *
                 (XAI_TEMP_MESSAGES - 1));
      count = XAI_TEMP_MESSAGES - 1;
   }
   entry = &g_xai_temp_messages[slot][count];
   memset(entry, 0, sizeof(*entry));
   entry->id = (unsigned int)(count + 1);
   entry->sent_at = (long long)time(NULL);
   entry->unread = outgoing ? 0 : 1;
   entry->outgoing = outgoing ? 1 : 0;
   safe_strcopy(entry->sender, sizeof(entry->sender),
                peer_name ? peer_name : "unknown");
   safe_strcopy(entry->text, sizeof(entry->text), text);
   g_xai_temp_message_count[slot] = count + 1;
   return entry->id;
}

static int xai_dm_command(edict_t *player, int argc, const char **argv)
{
   xai_session_t *sender = xai_session(player);
   xai_account_t target;
   xai_session_t *online = NULL;
   edict_t *target_player;
   char canonical[96];
   char message[XAI_ACCOUNT_TEXT];
   const char *sender_name;
   unsigned int id;
   int sender_slot = xai_session_slot(player);
   int target_slot;
   int i;
   if (argc < 3 || !xai_join_arguments(
          argc, argv, 2, message, sizeof(message)))
   {
      xai_print(player, "Kullanim: xai dm \"tam nick\" <mesaj>\n");
      return 1;
   }
   target_player = xai_find_player_exact(argv[1]);
   target_slot = xai_session_slot(target_player);
   sender_name = sender ? sender->account.display_name :
      (player && player->v.netname ? STRING(player->v.netname) :
       "temporary-user");
   if (target_player)
   {
      online = xai_session(target_player);
      if (!online)
      {
         id = xai_temp_add_message(target_slot, sender_name,
                                   message, 0);
         if (sender)
         {
            xai_account_add_message(&sender->account, 0, argv[1],
                                    message, 1);
            xai_account_write(&sender->account);
         }
         else
            xai_temp_add_message(sender_slot, argv[1], message, 1);
         xai_print(target_player,
            "XAI: %s size gecici mesaj gonderdi. Okumak icin: xai dm kutu\n",
            sender_name);
         xai_print(player,
            "XAI: Gecici DM #%u teslim edildi; alici ayrilinca silinir.\n",
            id);
         return 1;
      }
      target = online->account;
   }
   else
   {
      if (!sender)
      {
         xai_print(player,
            "XAI: Kayitsiz kullanici yalnizca cevrimici nicke gecici DM atabilir.\n");
         return 1;
      }
      if (!XaibotRuntime_CanonicalizeName(
             argv[1], canonical, sizeof(canonical)) ||
          !xai_find_account(canonical, &target, NULL))
      {
         xai_print(player, "XAI: Alici hesabi bulunamadi.\n");
         return 1;
      }
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
         if (g_xai_sessions[i].active &&
             g_xai_sessions[i].account.account_id == target.account_id)
         {
            online = &g_xai_sessions[i];
            target = online->account;
            break;
         }
   }
   id = xai_account_add_message(
      &target, sender ? sender->account.account_id : 0,
      sender_name, message, 0);
   if (!xai_account_write(&target))
   {
      xai_print(player, "XAI: DM yazilamadi; kuyruk degistirilmedi.\n");
      return 1;
   }
   if (online)
   {
      online->account = target;
      xai_print(online->player,
         xai_local_text(online->player,
            "XAI: %s size mesaj gonderdi. Okumak icin: xai dm kutu\n",
            "XAI: %s sent you a message. Read it with: xai dm kutu\n"),
         sender_name);
   }
   if (sender)
   {
      xai_account_add_message(&sender->account, target.account_id,
                              target.display_name, message, 1);
      if (!xai_account_write(&sender->account))
         xai_print(player,
            "XAI: Mesaj teslim edildi; giden kutusu kopyasi yazilamadi.\n");
   }
   else
      xai_temp_add_message(sender_slot, target.display_name,
                           message, 1);
   xai_print(player, "XAI: DM #%u kalici kutuya yazildi.\n", id);
   return 1;
}

static int xai_dm_inbox(edict_t *player)
{
   xai_session_t *session = xai_session(player);
   int slot = xai_session_slot(player);
   int i;
   if (!session)
   {
      int count = slot >= 0 ? g_xai_temp_message_count[slot] : 0;
      xai_print(player, "XAI gecici DM kutusu (%d/%d):\n",
                count, XAI_TEMP_MESSAGES);
      for (i = 0; i < count; ++i)
      {
         xai_message_t *message = &g_xai_temp_messages[slot][i];
         xai_print(player, "#%u [%s] %s %s: %s\n", message->id,
                   message->unread ? "yeni" : "okundu",
                   message->outgoing ? "->" : "<-",
                   message->sender, message->text);
         message->unread = 0;
      }
      return 1;
   }
   xai_print(player, "XAI DM kutusu (%d/%d):\n",
             session->account.message_count, XAI_ACCOUNT_MESSAGES);
   for (i = 0; i < session->account.message_count; ++i)
   {
      xai_message_t *message = &session->account.messages[i];
      if (message->outgoing) continue;
      xai_print(player, "#%u [%s] %s: %s\n", message->id,
                message->unread ? "yeni" : "okundu",
                message->sender, message->text);
      message->unread = 0;
   }
   session->account.updated_at = (long long)time(NULL);
   xai_account_write(&session->account);
   return 1;
}

static int xai_dm_history(edict_t *player, const char *name_filter)
{
   xai_session_t *session = xai_session(player);
   char filter[96] = "";
   int i;
   if (!session)
   {
      xai_print(player,
         "XAI: Kalici DM gecmisi icin hesap girisi gerekli.\n");
      return 1;
   }
   if (name_filter && name_filter[0] &&
       !XaibotRuntime_CanonicalizeName(
          name_filter, filter, sizeof(filter)))
   {
      xai_print(player, "XAI: Gecmis nick filtresi gecersiz.\n");
      return 1;
   }
   xai_print(player, "XAI DM gecmisi (yalniz konsol):\n");
   for (i = 0; i < session->account.message_count; ++i)
   {
      char peer[96];
      xai_message_t *message = &session->account.messages[i];
      if (filter[0] &&
          (!XaibotRuntime_CanonicalizeName(
              message->sender, peer, sizeof(peer)) ||
           strcmp(peer, filter)))
         continue;
      xai_print(player, "#%u %s %s: %s\n", message->id,
                message->outgoing ? "->" : "<-",
                message->sender, message->text);
   }
   return 1;
}

static int xai_dm_delete(edict_t *player, unsigned int id)
{
   xai_session_t *session = xai_session(player);
   int i;
   if (!session || !id)
   {
      xai_print(player,
         "XAI: Kalici mesaj silmek icin hesap girisi ve gecerli ID gerekir.\n");
      return 1;
   }
   for (i = 0; i < session->account.message_count; ++i)
      if (session->account.messages[i].id == id) break;
   if (i >= session->account.message_count)
   {
      xai_print(player, "XAI: Mesaj ID bulunamadi.\n");
      return 1;
   }
   memmove(&session->account.messages[i],
           &session->account.messages[i + 1],
           sizeof(session->account.messages[0]) *
              (session->account.message_count - i - 1));
   --session->account.message_count;
   session->account.updated_at = (long long)time(NULL);
   if (!xai_account_write(&session->account))
      xai_print(player, "XAI: Mesaj silme duruma yazilamadi.\n");
   else
      xai_print(player, "XAI: Mesaj #%u silindi.\n", id);
   return 1;
}

static int xai_messagebox_export(edict_t *player)
{
   xai_session_t *session = xai_session(player);
   char exports[512];
   char directory[512];
   char relative[192];
   char path[512];
   char timestamp[40];
   FILE *file;
   time_t now = time(NULL);
   struct tm *local = localtime(&now);
   int maximum_messages = XaibotConfig_GetInt(
      "xai_messagebox_export_max_messages", 1000);
   int maximum_bytes = XaibotConfig_GetInt(
      "xai_messagebox_export_max_bytes", 1048576);
   int i;
   int written = 0;
   if (!session)
   {
      xai_print(player, "XAI: Mesajkutusu export icin giris gerekli.\n");
      return 1;
   }
   if (!XaibotConfig_GetBool("xai_messagebox_export_enabled", 1))
   {
      xai_print(player, "XAI: Yerel mesajkutusu export kapali.\n");
      return 1;
   }
   if (!local || maximum_messages < 1 || maximum_bytes < 1024)
   {
      xai_print(player, "XAI: Export sinirlari/tarih gecersiz.\n");
      return 1;
   }
   if (maximum_messages > XAI_ACCOUNT_MESSAGES)
      maximum_messages = XAI_ACCOUNT_MESSAGES;
   if (maximum_bytes > 1048576) maximum_bytes = 1048576;
   UTIL_BuildFileName_N(exports, sizeof(exports), "addons/xai-system/exports", NULL);
   UTIL_BuildFileName_N(directory, sizeof(directory),
                        "addons/xai-system/exports/messagebox", NULL);
#ifdef _WIN32
   _mkdir(exports);
   _mkdir(directory);
#else
   mkdir(exports, 0700);
   mkdir(directory, 0700);
#endif
   strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", local);
   safevoid_snprintf(relative, sizeof(relative),
      "addons/xai-system/exports/messagebox/%s-mesajkutusu.txt", timestamp);
   UTIL_BuildFileName_N(path, sizeof(path), relative, NULL);
   file = fopen(path, "wb");
   if (!file)
   {
      xai_print(player, "XAI: Yerel mesajkutusu export acilamadi.\n");
      return 1;
   }
   fprintf(file,
      "XAI messagebox local export\naccount_id=%u\ngenerated_at=%lld\n"
      "categories=inbox,outbox,unread,by-sender,friend,system\n\n",
      session->account.account_id, (long long)now);
   for (i = 0; i < session->account.message_count &&
               written < maximum_messages; ++i)
   {
      const xai_message_t *message = &session->account.messages[i];
      long position = ftell(file);
      if (position < 0 || position >= maximum_bytes - 256) break;
      fprintf(file,
         "[%s%s] id=%u peer_account=%u sender=%s at=%lld\n%s\n\n",
         message->outgoing ? "outbox" : "inbox",
         message->unread ? ",unread" : "",
         message->id, message->sender_id, message->sender,
         message->sent_at, message->text);
      ++written;
   }
   if (fflush(file) != 0 || fclose(file) != 0)
   {
      remove(path);
      xai_print(player, "XAI: Yerel mesajkutusu export yazilamadi.\n");
      return 1;
   }
   xai_print(player,
      "XAI: Mesajkutusu yerel export tamam (%d mesaj): %s\n",
      written, relative);
   if (XaibotConfig_GetBool(
          "xai_messagebox_tmpfiles_upload_enabled", 0))
      xai_print(player,
         "XAI: tmpfiles upload guvenli async istemci bulunmadigi icin devre disi; yerel export korundu.\n");
   return 1;
}

static int xai_name_list_find(char values[][96], int count,
                              const char *canonical)
{
   int i;
   for (i = 0; i < count; ++i)
      if (!strcmp(values[i], canonical)) return i;
   return -1;
}

static int xai_name_list_add(char values[][96], int *count,
                             const char *canonical)
{
   if (!values || !count || !canonical || !canonical[0] ||
       *count < 0 || *count >= XAI_ACCOUNT_FRIENDS ||
       xai_name_list_find(values, *count, canonical) >= 0)
      return 0;
   safe_strcopy(values[*count], sizeof(values[0]), canonical);
   ++*count;
   return 1;
}

static int xai_name_list_remove(char values[][96], int *count,
                                const char *canonical)
{
   int index;
   if (!values || !count || *count < 1 || !canonical) return 0;
   index = xai_name_list_find(values, *count, canonical);
   if (index < 0) return 0;
   memmove(&values[index], &values[index + 1],
           sizeof(values[0]) * (*count - index - 1));
   --*count;
   memset(&values[*count], 0, sizeof(values[0]));
   return 1;
}

static int xai_friend_command(edict_t *player, int argc,
                              const char **argv)
{
   xai_session_t *session = xai_session(player);
   char canonical[96];
   int i;
   if (!session)
   {
      xai_print(player, "XAI: Arkadas sistemi icin giris gerekli.\n");
      return 1;
   }
   if (argc < 2 || !stricmp(argv[1], "liste") ||
       !stricmp(argv[1], "durum") || !stricmp(argv[1], "status"))
   {
      xai_print(player, xai_local_text(player,
                   "XAI Arkadaslar (%d):\n",
                   "XAI Friends (%d):\n"),
                session->account.friend_count);
      for (i = 0; i < session->account.friend_count; ++i)
      {
         xai_account_t friend_account;
         int slot;
         int online = 0;
         if (!xai_find_account(session->account.friends[i],
                               &friend_account, NULL))
         {
            xai_print(player, "- %s [hesap-bulunamadi]\n",
                      session->account.friends[i]);
            continue;
         }
         for (slot = 0; slot < XAI_BOT_SLOTS; ++slot)
            if (g_xai_sessions[slot].active &&
                g_xai_sessions[slot].account.account_id ==
                   friend_account.account_id)
            {
               online = 1;
               break;
            }
         xai_print(player, "- %s [%s] son=%lld\n",
                   friend_account.display_name,
                   online ? "cevrimici" : "cevrimdisi",
                   friend_account.updated_at);
      }
      return 1;
   }
   if (!stricmp(argv[1], "istekler") ||
       !stricmp(argv[1], "requests"))
   {
      xai_print(player, "XAI Arkadas Istekleri (%d):\n",
                session->account.friend_request_count);
      for (i = 0; i < session->account.friend_request_count; ++i)
      {
         xai_account_t requester;
         if (xai_find_account(
                session->account.friend_requests[i], &requester, NULL))
            xai_print(player, "- %s (hesap=%u)\n",
                      requester.display_name, requester.account_id);
         else
            xai_print(player, "- %s [hesap-bulunamadi]\n",
                      session->account.friend_requests[i]);
      }
      return 1;
   }
   if (!stricmp(argv[1], "engelliler") ||
       !stricmp(argv[1], "blocked"))
   {
      xai_print(player, "XAI Engellenenler (%d):\n",
                session->account.blocked_count);
      for (i = 0; i < session->account.blocked_count; ++i)
         xai_print(player, "- %s\n", session->account.blocked[i]);
      return 1;
   }
   if (argc < 3 || !XaibotRuntime_CanonicalizeName(
          argv[2], canonical, sizeof(canonical)))
   {
      xai_print(player,
         "Kullanim: xai arkadas ekle|kabul|reddet|sil|engelle <nick> | istekler|liste\n");
      return 1;
   }
   if (!strcmp(canonical, session->account.canonical_name))
   {
      xai_print(player, "XAI: Kendi hesabinizi hedefleyemezsiniz.\n");
      return 1;
   }
   if (!stricmp(argv[1], "ekle") || !stricmp(argv[1], "add"))
   {
      xai_account_t target;
      if (!xai_find_account(canonical, &target, NULL))
      {
         xai_print(player, "XAI: Kayitli hesap bulunamadi.\n");
         return 1;
      }
      if (xai_name_list_find(
             session->account.friends,
             session->account.friend_count, canonical) >= 0)
      {
         xai_print(player, "XAI: Zaten arkadas listenizde.\n");
         return 1;
      }
      if (xai_name_list_find(
             session->account.blocked,
             session->account.blocked_count, canonical) >= 0 ||
          xai_name_list_find(target.blocked, target.blocked_count,
                             session->account.canonical_name) >= 0)
      {
         xai_print(player, "XAI: Arkadas istegi engelleme nedeniyle reddedildi.\n");
         return 1;
      }
      if (!xai_name_list_add(
             target.friend_requests, &target.friend_request_count,
             session->account.canonical_name))
      {
         xai_print(player,
            "XAI: Istek zaten bekliyor veya alicinin istek listesi dolu.\n");
         return 1;
      }
      xai_account_add_message(
         &target, session->account.account_id,
         session->account.display_name,
         "XAI sistem: yeni arkadas istegi.", 0);
      target.updated_at = (long long)time(NULL);
      if (!xai_account_write(&target))
      {
         xai_print(player, "XAI: Arkadas istegi yazilamadi.\n");
         return 1;
      }
      xai_sync_account_sessions(&target);
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
         if (g_xai_sessions[i].active &&
             g_xai_sessions[i].account.account_id == target.account_id)
            xai_print(g_xai_sessions[i].player,
               "XAI: %s size arkadas istegi gonderdi.\n",
               session->account.display_name);
      xai_print(player, "XAI: Arkadas istegi gonderildi; kabul bekleniyor.\n");
      return 1;
   }
   else if (!stricmp(argv[1], "kabul") ||
            !stricmp(argv[1], "accept"))
   {
      xai_account_t requester;
      xai_account_t previous_requester;
      xai_account_t previous_session;
      if (xai_name_list_find(
             session->account.friend_requests,
             session->account.friend_request_count, canonical) < 0 ||
          !xai_find_account(canonical, &requester, NULL))
      {
         xai_print(player, "XAI: Bekleyen arkadas istegi bulunamadi.\n");
         return 1;
      }
      if (session->account.friend_count >= XAI_ACCOUNT_FRIENDS ||
          requester.friend_count >= XAI_ACCOUNT_FRIENDS)
      {
         xai_print(player, "XAI: Arkadas listelerinden biri dolu.\n");
         return 1;
      }
      previous_requester = requester;
      previous_session = session->account;
      xai_name_list_remove(
         session->account.friend_requests,
         &session->account.friend_request_count, canonical);
      xai_name_list_add(session->account.friends,
                        &session->account.friend_count, canonical);
      xai_name_list_add(requester.friends, &requester.friend_count,
                        session->account.canonical_name);
      requester.updated_at = session->account.updated_at =
         (long long)time(NULL);
      if (!xai_account_write(&requester) ||
          !xai_account_write(&session->account))
      {
         xai_account_write(&previous_requester);
         session->account = previous_session;
         xai_print(player, "XAI: Arkadas kabul islemi yazilamadi.\n");
         return 1;
      }
      xai_sync_account_sessions(&requester);
      xai_sync_account_sessions(&session->account);
      xai_print(player, "XAI: Arkadas istegi kabul edildi.\n");
      return 1;
   }
   else if (!stricmp(argv[1], "reddet") ||
            !stricmp(argv[1], "reject"))
   {
      if (!xai_name_list_remove(
             session->account.friend_requests,
             &session->account.friend_request_count, canonical))
      {
         xai_print(player, "XAI: Bekleyen istek bulunamadi.\n");
         return 1;
      }
      session->account.updated_at = (long long)time(NULL);
      xai_account_write(&session->account);
      xai_print(player, "XAI: Arkadas istegi reddedildi.\n");
      return 1;
   }
   else if (!stricmp(argv[1], "sil") ||
            !stricmp(argv[1], "remove"))
   {
      xai_account_t target;
      if (!xai_name_list_remove(
             session->account.friends,
             &session->account.friend_count, canonical))
      {
         xai_print(player, "XAI: Arkadas bulunamadi.\n");
         return 1;
      }
      if (xai_find_account(canonical, &target, NULL))
      {
         xai_name_list_remove(target.friends, &target.friend_count,
                              session->account.canonical_name);
         target.updated_at = (long long)time(NULL);
         xai_account_write(&target);
         xai_sync_account_sessions(&target);
      }
   }
   else if (!stricmp(argv[1], "engelle") ||
            !stricmp(argv[1], "block"))
   {
      xai_account_t target;
      if (!xai_name_list_add(
             session->account.blocked,
             &session->account.blocked_count, canonical) &&
          xai_name_list_find(
             session->account.blocked,
             session->account.blocked_count, canonical) < 0)
      {
         xai_print(player, "XAI: Engelleme listesi dolu.\n");
         return 1;
      }
      xai_name_list_remove(
         session->account.friend_requests,
         &session->account.friend_request_count, canonical);
      xai_name_list_remove(session->account.friends,
                           &session->account.friend_count, canonical);
      if (xai_find_account(canonical, &target, NULL))
      {
         xai_name_list_remove(target.friends, &target.friend_count,
                              session->account.canonical_name);
         target.updated_at = (long long)time(NULL);
         xai_account_write(&target);
         xai_sync_account_sessions(&target);
      }
   }
   else
   {
      xai_print(player,
         "Kullanim: xai arkadas ekle|kabul|reddet|sil|engelle <nick> | istekler|liste\n");
      return 1;
   }
   session->account.updated_at = (long long)time(NULL);
   if (!xai_account_write(&session->account))
      xai_print(player, "XAI: Arkadas durumu yazilamadi.\n");
   else
      xai_print(player, "XAI: Arkadas durumu guncellendi.\n");
   return 1;
}

/* 1=kill/weapon objective, 2=hazard objective, 3=timed participation. */
static int xai_event_objective_kind(const char *type)
{
   if (!type || !type[0]) return 0;
   if (!stricmp(type, "bounty") ||
       !stricmp(type, "coin-race") ||
       !stricmp(type, "streak-challenge") ||
       !stricmp(type, "daily-mission") ||
       !stricmp(type, "weekly-mission") ||
       !stricmp(type, "kill"))
      return 1;
   if (!stricmp(type, "hazard-survival") ||
       !stricmp(type, "bunker-rush"))
      return 2;
   if (!stricmp(type, "shop-discount"))
      return 3;
   return 0;
}

static void xai_task_progress(xai_session_t *session, int objective_kind)
{
   int reward;
   if (!session || !session->account.task_type[0] ||
       xai_event_objective_kind(session->account.task_type) !=
          objective_kind ||
       session->account.task_progress >= session->account.task_target)
      return;
   ++session->account.task_progress;
   if (session->account.task_progress <
       session->account.task_target)
      return;
   reward = XaibotConfig_GetInt("xai_coin_event_reward", 50);
   if (reward > 0)
      xai_coin_apply(&session->account, reward,
                     "task-completion");
   ++g_xai_event_completions;
}

static int xai_event_command(edict_t *player, int argc,
                             const char **argv)
{
   long long now = (long long)time(NULL);
   if (argc < 2 || !stricmp(argv[1], "durum") ||
       !stricmp(argv[1], "status"))
   {
      xai_print(player,
         "XAI Etkinlik: %s, kalan=%lld saniye, tamamlanan=%u.\n",
         g_xai_event_ends_at > now ? g_xai_event_type : "yok",
         g_xai_event_ends_at > now ? g_xai_event_ends_at - now : 0,
         g_xai_event_completions);
      return 1;
   }
   if (!xai_account_admin(player))
   {
      xai_print(player, "XAI: Etkinlik yonetimi insan admin gerektirir.\n");
      return 1;
   }
   if (!stricmp(argv[1], "durdur") || !stricmp(argv[1], "stop"))
   {
      g_xai_event_type[0] = '\0';
      g_xai_event_ends_at = 0;
      xai_print(player, "XAI: Etkinlik durduruldu.\n");
      return 1;
   }
   if ((!stricmp(argv[1], "baslat") || !stricmp(argv[1], "start")) &&
       argc >= 3)
   {
      int minutes = argc >= 4 ? atoi(argv[3]) : 10;
      int minimum = XaibotConfig_GetInt(
         "event_min_duration_minutes", 1);
      int maximum = XaibotConfig_GetInt(
         "event_max_duration_minutes", 10080);
      if (!XaiCore_EventDurationValid(minutes, minimum, maximum))
      {
         xai_print(player, "XAI: Sure %d-%d dakika arasinda olmali.\n",
                   minimum, maximum);
         return 1;
      }
      if (!xai_event_objective_kind(argv[2]))
      {
         xai_print(player,
            "XAI: Desteklenen gercek eventler: bounty, coin-race, streak-challenge, hazard-survival, bunker-rush, daily-mission, weekly-mission, shop-discount.\n");
         return 1;
      }
      safe_strcopy(g_xai_event_type, sizeof(g_xai_event_type), argv[2]);
      g_xai_event_ends_at = now + (long long)minutes * 60LL;
      g_xai_event_completions = 0;
      xai_print(player, "XAI: %s etkinligi %d dakika baslatildi.\n",
                g_xai_event_type, minutes);
      return 1;
   }
   xai_print(player,
      "Kullanim: xai etkinlik durum|baslat <type> [dakika]|durdur\n");
   return 1;
}

static int xai_task_command(edict_t *player, int argc,
                            const char **argv)
{
   xai_session_t *session = xai_session(player);
   if (!session)
   {
      xai_print(player, "XAI: Gorevler icin hesap girisi gerekli.\n");
      return 1;
   }
   if (argc < 2 || !stricmp(argv[1], "durum") ||
       !stricmp(argv[1], "status"))
   {
      xai_print(player, "XAI Gorev: %s %u/%u.\n",
                session->account.task_type[0] ?
                   session->account.task_type : "yok",
                session->account.task_progress,
                session->account.task_target);
      return 1;
   }
   if ((!stricmp(argv[1], "ver") || !stricmp(argv[1], "assign")) &&
       argc >= 4 && xai_account_admin(player))
   {
      edict_t *target = xai_find_player_exact(argv[2]);
      xai_session_t *target_session = xai_session(target);
      if (!target_session)
      {
         xai_print(player, "XAI: Hedef cevrimici ve giris yapmis olmali.\n");
         return 1;
      }
      if (!xai_event_objective_kind(argv[3]))
      {
         xai_print(player,
            "XAI: Gorev tipi desteklenen event katalogunda degil.\n");
         return 1;
      }
      safe_strcopy(target_session->account.task_type,
                   sizeof(target_session->account.task_type), argv[3]);
      target_session->account.task_progress = 0;
      target_session->account.task_target = 5;
      target_session->account.updated_at = (long long)time(NULL);
      xai_account_write(&target_session->account);
      xai_print(player, "XAI: Gorev atandi.\n");
      return 1;
   }
   xai_print(player, "Kullanim: xai gorev durum | gorev ver <player> <type>\n");
   return 1;
}

static void xai_bg_assign_teams(void)
{
   int i;
   int member = 0;
   int team_size = XaibotConfig_GetInt(
      "xai_battleground_team_size", 5);
   if (team_size < 1) team_size = 1;
   if (team_size > 16) team_size = 16;
   memset(g_xai_bg_team, -1, sizeof(g_xai_bg_team));
   memset(g_xai_bg_score, 0, sizeof(g_xai_bg_score));
   if (!gpGlobals) return;
   for (i = 1; i <= gpGlobals->maxClients && i <= XAI_BOT_SLOTS; ++i)
   {
      edict_t *player = INDEXENT(i);
      if (!player || player->free) continue;
      g_xai_bg_team[i - 1] = member++ / team_size;
      if (g_xai_bg_team[i - 1] >= XAI_BOT_SLOTS)
         g_xai_bg_team[i - 1] = XAI_BOT_SLOTS - 1;
      if (g_xai_sessions[i - 1].active)
      {
         g_xai_sessions[i - 1].account.bg_team =
            (unsigned int)(g_xai_bg_team[i - 1] + 1);
         g_xai_sessions[i - 1].account.updated_at =
            (long long)time(NULL);
         xai_account_write(&g_xai_sessions[i - 1].account);
      }
   }
}

static void xai_bg_glow_restore(xai_session_t *session)
{
   if (!session || !session->bg_glow_applied ||
       !session->player || session->player->free)
      return;
   session->player->v.renderfx =
      session->bg_glow_saved_renderfx;
   session->player->v.renderamt =
      session->bg_glow_saved_renderamt;
   session->player->v.rendercolor =
      session->bg_glow_saved_rendercolor;
   session->bg_glow_applied = 0;
}

static void xai_bg_glow_apply(int slot)
{
   static const Vector colors[] = {
      Vector(40, 120, 255), Vector(255, 70, 70),
      Vector(70, 255, 100), Vector(255, 200, 40),
      Vector(180, 80, 255), Vector(40, 230, 230)
   };
   xai_session_t *session;
   edict_t *player;
   int team;
   if (slot < 0 || slot >= XAI_BOT_SLOTS ||
       !g_xai_sessions[slot].active ||
       !XaibotConfig_GetBool("xai_glow_enabled", 1) ||
       !XaibotConfig_GetBool("xai_battleground_team_glow", 1))
      return;
   session = &g_xai_sessions[slot];
   player = session->player;
   team = g_xai_bg_team[slot];
   if (!g_xai_bg_active || team < 0 || !player || player->free)
   {
      xai_bg_glow_restore(session);
      return;
   }
   if (XaibotRuntime_SpawnShieldActive(player) ||
       session->glow_until > UTIL_GetSecs())
      return;
   if (!session->bg_glow_applied)
   {
      session->bg_glow_saved_renderfx = player->v.renderfx;
      session->bg_glow_saved_renderamt = player->v.renderamt;
      session->bg_glow_saved_rendercolor = player->v.rendercolor;
      session->bg_glow_applied = 1;
   }
   player->v.renderfx = kRenderFxGlowShell;
   player->v.renderamt = 12.0f;
   player->v.rendercolor =
      colors[team % (int)(sizeof(colors) / sizeof(colors[0]))];
}

int XaibotRuntime_AreFriendly(edict_t *left, edict_t *right,
                              int *authoritative)
{
   int left_slot = xai_session_slot(left);
   int right_slot = xai_session_slot(right);
   return XaiCore_VirtualTeamFriendly(
      g_xai_bg_active,
      left_slot >= 0 ? g_xai_bg_team[left_slot] : -1,
      right_slot >= 0 ? g_xai_bg_team[right_slot] : -1,
      authoritative);
}

static void xai_team_label(int index, char *output, int output_size)
{
   char reverse[16];
   int used = 0;
   int value = index;
   do
   {
      reverse[used++] = (char)('A' + (value % 26));
      value = value / 26 - 1;
   } while (value >= 0 && used < (int)sizeof(reverse));
   {
      int i;
      int out = 0;
      for (i = used - 1; i >= 0 && out < output_size - 1; --i)
         output[out++] = reverse[i];
      output[out] = '\0';
   }
}

static int xai_bg_command(edict_t *player, int argc,
                          const char **argv)
{
   int i;
   if (argc < 2 || !stricmp(argv[1], "durum") ||
       !stricmp(argv[1], "status"))
   {
      xai_print(player,
         "XAI BG: enabled=%d active=%d team_size=%d auto_start=%d.\n",
         XaibotConfig_GetBool("xai_battleground_enabled", 0),
         g_xai_bg_active,
         XaibotConfig_GetInt("xai_battleground_team_size", 5),
         XaibotConfig_GetBool("xai_battleground_auto_start", 0));
      return 1;
   }
   if (!stricmp(argv[1], "debug"))
   {
      int members = 0;
      int virtual_teams = 0;
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
         if (g_xai_bg_team[i] >= virtual_teams)
            virtual_teams = g_xai_bg_team[i] + 1;
      xai_print(player,
         "XAI BG debug: active=%d virtual_teams=%d native_teamplay=%d target_rules=%s bot_target_mode=%s.\n",
         g_xai_bg_active, virtual_teams, is_team_play ? 1 : 0,
         g_xai_bg_active ?
            "same-virtual-friendly,different-virtual-enemy" :
            "native-teamplay-or-ffa",
         g_xai_bg_active ? "virtual-team-authoritative" :
                           "native-teamplay");
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
      {
         edict_t *member;
         char label[16];
         if (g_xai_bg_team[i] < 0) continue;
         member = gpGlobals ? INDEXENT(i + 1) : NULL;
         if (!member || member->free) continue;
         xai_team_label(g_xai_bg_team[i], label, sizeof(label));
         xai_print(player,
            "  member=%s slot=%d virtual_team=%s score=%d.\n",
            member->v.netname ? STRING(member->v.netname) : "unknown",
            i + 1, label, g_xai_bg_score[g_xai_bg_team[i]]);
         ++members;
      }
      if (!members)
         xai_print(player, "  no assigned members.\n");
      return 1;
   }
   if (!stricmp(argv[1], "hud"))
   {
      int slot = xai_session_slot(player);
      if (slot < 0)
      {
         xai_print(player, "XAI: BG HUD oyuncu istemcisi gerektirir.\n");
         return 1;
      }
      if (argc >= 3 &&
          (!stricmp(argv[2], "ac") || !stricmp(argv[2], "on")))
         g_xai_bg_hud[slot] = 1;
      else if (argc >= 3 &&
               (!stricmp(argv[2], "kapat") ||
                !stricmp(argv[2], "off")))
         g_xai_bg_hud[slot] = 0;
      xai_print(player, "XAI BG HUD: %s.\n",
                g_xai_bg_hud[slot] ? "acik" : "kapali");
      return 1;
   }
   if (!stricmp(argv[1], "menu"))
   {
      xai_print(player,
         "XAI BG Menu: durum | takimlar | skor | hud ac/kapat. Baslat/durdur yalniz insan admin.\n");
      return 1;
   }
   if (!stricmp(argv[1], "skor") || !stricmp(argv[1], "score") ||
       !stricmp(argv[1], "takimlar") || !stricmp(argv[1], "teams"))
   {
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
      {
         char label[16];
         int members = 0;
         int slot;
         for (slot = 0; slot < XAI_BOT_SLOTS; ++slot)
            if (g_xai_bg_team[slot] == i) ++members;
         if (!members && !g_xai_bg_score[i]) continue;
         xai_team_label(i, label, sizeof(label));
         xai_print(player, "BG %s: uye=%d skor=%d\n",
                   label, members, g_xai_bg_score[i]);
      }
      return 1;
   }
   if (!xai_account_admin(player))
   {
      xai_print(player,
         "XAI: Battleground baslat/durdur yalnizca gercek insan admin icindir.\n");
      return 1;
   }
   if (!stricmp(argv[1], "otomatik") && argc >= 3)
   {
      int enabled = !stricmp(argv[2], "ac") ||
                    !stricmp(argv[2], "on");
      if (!enabled && stricmp(argv[2], "kapat") &&
          stricmp(argv[2], "off"))
      {
         xai_print(player,
            "Kullanim: xai bg otomatik ac|kapat\n");
         return 1;
      }
      XaibotConfig_SetBool("xai_battleground_auto_start", enabled);
      xai_print(player,
         "XAI: BG otomatik baslatma=%d (kalicilik: xai config kaydet).\n",
         enabled);
      return 1;
   }
   if (!stricmp(argv[1], "baslat") || !stricmp(argv[1], "start"))
   {
      int needed;
      XaibotConfig_SetBool("xai_battleground_enabled", 1);
      g_xai_bg_active = 1;
      needed = XaibotConfig_GetInt("xai_battleground_team_size", 5) *
               2 - UTIL_GetClientCount();
      if (needed > 0 &&
          XaibotConfig_GetBool(
             "xai_battleground_auto_fill_bots", 1))
         BotAdd(needed);
      xai_bg_assign_teams();
      xai_print(player,
         "XAI: Battleground basladi; takimlar gercek oyuncu/bot sirasi ve slot rezerviyle atandi.\n");
      return 1;
   }
   if (!stricmp(argv[1], "durdur") || !stricmp(argv[1], "stop"))
   {
      int i;
      g_xai_bg_active = 0;
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
      {
         if (g_xai_sessions[i].active)
         {
            xai_bg_glow_restore(&g_xai_sessions[i]);
            g_xai_sessions[i].account.bg_team = 0;
            g_xai_sessions[i].account.updated_at =
               (long long)time(NULL);
            xai_account_write(&g_xai_sessions[i].account);
         }
      }
      memset(g_xai_bg_team, -1, sizeof(g_xai_bg_team));
      xai_print(player, "XAI: Battleground durduruldu.\n");
      return 1;
   }
   xai_print(player,
      "Kullanim: xai bg durum|baslat|durdur|takimlar|skor|otomatik ac|kapat\n");
   return 1;
}

static int xai_moderation_command(edict_t *player, int argc,
                                  const char **argv)
{
   edict_t *target;
   xai_session_t *session;
   xai_account_t previous;
   long long now = (long long)time(NULL);
   int minutes;
   int maximum;
   int is_ban;
   if (argc < 2)
   {
      xai_print(player, "XAI: Hedef tam nick gerekli.\n");
      return 1;
   }
   is_ban = !stricmp(argv[0], "ban") ||
            !stricmp(argv[0], "unban");
   if ((is_ban && !xai_account_admin(player)) ||
       (!is_ban && !xai_account_moderator(player)))
   {
      xai_print(player,
         "XAI: Ban insan admin; mute/warn moderator veya admin gerektirir.\n");
      return 1;
   }
   target = xai_find_player_exact(argv[1]);
   session = xai_session(target);
   if (!session)
   {
      xai_print(player, "XAI: Hedef cevrimici ve hesap girisli olmali.\n");
      return 1;
   }
   previous = session->account;
   if (!stricmp(argv[0], "warn"))
   {
      ++session->account.warns;
      session->account.updated_at = now;
      xai_account_write(&session->account);
      xai_print(player, "XAI: Uyari kaydedildi; toplam=%u.\n",
                session->account.warns);
      return 1;
   }
   if (!stricmp(argv[0], "unban"))
      session->account.banned_until = 0;
   else if (!stricmp(argv[0], "unmute"))
      session->account.muted_until = 0;
   else
   {
      if (argc < 3 || (minutes = atoi(argv[2])) < 1)
      {
         xai_print(player, "XAI: Sure dakika olarak pozitif olmali.\n");
         return 1;
      }
      maximum = XaibotConfig_GetInt(
         is_ban ? "admin_max_ban_minutes" :
                  "admin_max_chat_penalty_minutes", 1440);
      if (minutes > maximum) minutes = maximum;
      if (is_ban) session->account.banned_until = now + minutes * 60LL;
      else session->account.muted_until = now + minutes * 60LL;
   }
   session->account.updated_at = now;
   if (!xai_account_write(&session->account))
   {
      session->account = previous;
      xai_print(player, "XAI: Hesap cezasi atomik duruma yazilamadi.\n");
      return 1;
   }
   xai_print(player, "XAI: Hesap cezasi kalici hesaba yazildi.\n");
   if (is_ban && !stricmp(argv[0], "ban"))
   {
      char command[64];
      safevoid_snprintf(command, sizeof(command),
                        "kick #%d \"XAI account ban\"\n",
                        GETPLAYERUSERID(target));
      SERVER_COMMAND(command);
      SERVER_EXECUTE();
   }
   return 1;
}

static int xai_role_command(edict_t *player, int argc,
                            const char **argv)
{
   xai_command_context_t context;
   edict_t *target;
   xai_session_t *session;
   XaibotRuntime_ResolveCommandContext(
      player, player ? XAI_COMMAND_CLIENT_CONSOLE :
                       XAI_COMMAND_SERVER_CONSOLE, &context);
   if (argc < 2 || !stricmp(argv[1], "durum") ||
       !stricmp(argv[1], "status"))
   {
      session = xai_session(player);
      xai_print(player,
         "XAI Rol: %s; account=%u moderator=%d human-admin=%d console=%d.\n",
         context.role, session ? session->account.account_id : 0,
         xai_account_moderator(player),
         xai_account_admin(player), context.trusted_console);
      return 1;
   }
   if (!stricmp(argv[1], "liste") || !stricmp(argv[1], "list") ||
       !stricmp(argv[1], "debug"))
   {
      if (!xai_account_admin(player))
      {
         xai_print(player,
            "XAI: Yetki yapilandirmasi human_admin gerektirir.\n");
         return 1;
      }
      if (!stricmp(argv[0], "admin"))
         xai_print(player,
            "XAI Admin Config: enabled=%d host=%d nick-offline=%d nick-online=%d steamids=[%s] account_ids=[%s] names_offline=[%s].\n",
            XaibotConfig_GetBool("xai_admin_enabled", 1),
            XaibotConfig_GetBool(
               "xai_admin_allow_listen_server_host", 1),
            XaibotConfig_GetBool(
               "xai_admin_allow_nick_only_offline", 1),
            XaibotConfig_GetBool(
               "xai_admin_allow_nick_only_online", 0),
            XaibotConfig_GetString("xai_admin_steamids", ""),
            XaibotConfig_GetString("xai_admin_account_ids", ""),
            XaibotConfig_GetString(
               "xai_admin_names_offline", ""));
      else
         xai_print(player,
            "XAI Moderator Config: steamids=[%s] account_ids=[%s] names_offline=[%s].\n",
            XaibotConfig_GetString(
               "xai_moderator_steamids", ""),
            XaibotConfig_GetString(
               "xai_moderator_account_ids", ""),
            XaibotConfig_GetString(
               "xai_moderator_names_offline", ""));
      return 1;
   }
   if (!xai_account_admin(player))
   {
      xai_print(player,
         "XAI: Moderator atama yalnizca insan admin icindir.\n");
      return 1;
   }
   if (argc < 3 ||
       (stricmp(argv[1], "ata") && stricmp(argv[1], "assign") &&
        stricmp(argv[1], "kaldir") && stricmp(argv[1], "remove")))
   {
      xai_print(player,
         "Kullanim: xai mod durum|ata <tam nick>|kaldir <tam nick>\n");
      return 1;
   }
   target = xai_find_player_exact(argv[2]);
   session = xai_session(target);
   if (!session)
   {
      xai_print(player,
         "XAI: Hedef cevrimici ve hesap girisli olmali.\n");
      return 1;
   }
   safe_strcopy(session->account.role, sizeof(session->account.role),
      (!stricmp(argv[1], "ata") || !stricmp(argv[1], "assign")) ?
         "moderator" : "registered");
   session->account.updated_at = (long long)time(NULL);
   if (!xai_account_write(&session->account))
      xai_print(player, "XAI: Rol yazilamadi.\n");
   else
      xai_print(player, "XAI: Rol=%s olarak guncellendi.\n",
                session->account.role);
   return 1;
}

int XaibotRuntime_AllowClientTraffic(edict_t *player, int chat)
{
   int slot = xai_session_slot(player);
   double now = UTIL_GetSecs();
   int limit;
   xai_session_t *session;
   if (slot < 0) return 0;
   if (now - g_security_window_start[slot] >= 10.0 ||
       now < g_security_window_start[slot])
   {
      g_security_window_start[slot] = now;
      g_security_command_count[slot] = 0;
      g_security_chat_count[slot] = 0;
   }
   session = xai_session(player);
   if (chat && session &&
       session->account.muted_until > (long long)time(NULL))
   {
      safe_strcopy(g_security_last_reason[slot],
                   sizeof(g_security_last_reason[slot]),
                   "account-muted");
      return 0;
   }
   limit = XaibotConfig_GetInt(
      chat ? "xai_chat_rate_limit_per_10s" :
             "xai_command_rate_limit_per_10s",
      chat ? 8 : 12);
   if (limit < 1) limit = 1;
   if (chat)
      ++g_security_chat_count[slot];
   else
      ++g_security_command_count[slot];
   if ((chat ? g_security_chat_count[slot] :
               g_security_command_count[slot]) > limit)
   {
      ++g_security_alert_count[slot];
      safe_strcopy(g_security_last_reason[slot],
                   sizeof(g_security_last_reason[slot]),
                   chat ? "chat-spam" : "command-spam");
      return 0;
   }
   return 1;
}

static int xai_security_command(edict_t *player, int argc,
                                const char **argv)
{
   int i;
   if (argc >= 2 &&
       (!stricmp(argv[1], "ac") ||
        !stricmp(argv[1], "on")))
      XaibotConfig_SetBool("xai_security_enabled", 1);
   else if (argc >= 2 &&
            (!stricmp(argv[1], "kapat") ||
             !stricmp(argv[1], "off")))
      XaibotConfig_SetBool("xai_security_enabled", 0);
   xai_print(player,
      "XAI Guvenlik: enabled=%d enforcement=%s (varsayilan log/alert; otomatik ban yok).\n",
      XaibotConfig_GetBool("xai_security_enabled", 1),
      XaibotConfig_GetString("xai_security_enforcement", "log"));
   if (argc >= 3 && (!stricmp(argv[1], "rapor") ||
                     !stricmp(argv[1], "report")))
   {
      if (!xai_account_moderator(player))
      {
         xai_print(player,
            "XAI: Oyuncu guvenlik raporu moderator/admin gerektirir.\n");
         return 1;
      }
      edict_t *target = xai_find_player_exact(argv[2]);
      int slot = xai_session_slot(target);
      if (slot < 0)
         xai_print(player, "XAI: Oyuncu bulunamadi.\n");
      else
         xai_print(player, "Rapor: alert=%d son=%s cmd=%d chat=%d.\n",
                   g_security_alert_count[slot],
                   g_security_last_reason[slot],
                   g_security_command_count[slot],
                   g_security_chat_count[slot]);
      return 1;
   }
   for (i = 0; i < XAI_BOT_SLOTS; ++i)
      if (g_security_alert_count[i])
         xai_print(player, "slot %d alert=%d son=%s\n", i + 1,
                   g_security_alert_count[i],
                   g_security_last_reason[i]);
   return 1;
}

int XaibotRuntime_EnterpriseCommand(edict_t *player, int argc,
                                    const char **argv)
{
   xai_session_t *session;
   if (XaibotConfig_GetBool("xai_system_platform_services", 0))
      return 0;
   if (argc <= 0 || !argv || !argv[0]) return 0;
   if (!stricmp(argv[0], "bunny") && argc >= 2 &&
       (!stricmp(argv[1], "bot-debug") ||
        !stricmp(argv[1], "debug")))
   {
      const char *selector = argc >= 3 ? argv[2] : "all";
      int i;
      int found = 0;
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
      {
         float speed;
         if (!active_bot(i) ||
             (stricmp(selector, "all") &&
              strcmp(selector, live_name(i))))
            continue;
         ++found;
         speed = Vector(bots[i].pEdict->v.velocity.x,
                        bots[i].pEdict->v.velocity.y, 0).Length();
         xai_print(player,
            "Bunny %s: speed=%.1f ground=%d last_landing=%.3f last_jump=%.3f skip=%s boost=%d goal=%.1f hazard=%d combat=%d.\n",
            live_name(i), speed, bots[i].b_on_ground,
            g_bunny_last_landing[i], g_bunny_last_jump[i],
            g_bunny_skip_reason[i], g_bunny_boost_applied[i],
            g_bunny_goal_distance[i], g_hazard_active,
            bots[i].pBotEnemy ? 1 : 0);
      }
      if (!found)
         xai_print(player,
            "XAI: Bunny debug bot bulunamadi; kullanim: xai bunny bot-debug <bot|all>.\n");
      return 1;
   }
   if (!stricmp(argv[0], "kayit") || !stricmp(argv[0], "register"))
   {
      if (!XaibotConfig_GetBool("xai_login_enabled", 1))
      {
         xai_print(player, "XAI: Hesap sistemi yapilandirmada kapali.\n");
         return 1;
      }
      return xai_register_command(player, argc, argv);
   }
   if (!stricmp(argv[0], "giris") || !stricmp(argv[0], "login"))
   {
      if (!XaibotConfig_GetBool("xai_login_enabled", 1))
      {
         xai_print(player, "XAI: Hesap sistemi yapilandirmada kapali.\n");
         return 1;
      }
      return xai_login_command(player, argc, argv);
   }
   if (!stricmp(argv[0], "cikis") || !stricmp(argv[0], "logout"))
   {
      if (!xai_session(player))
         xai_print(player, "XAI: Etkin hesap oturumu yok.\n");
      else
      {
         xai_logout(player, 1);
         xai_print(player, "XAI: Oturum kapatildi.\n");
      }
      return 1;
   }
   if (!stricmp(argv[0], "sifre-sifirla") ||
       !stricmp(argv[0], "password-reset"))
      return xai_password_reset(player, argc, argv);
   if (!stricmp(argv[0], "hesap") || !stricmp(argv[0], "account"))
   {
      session = xai_session(player);
      if (!session)
         xai_print(player,
            "XAI: Kayitsiz/gecici kullanici=%s. xai kayit <nick> <password>\n",
            xai_session_slot(player) >= 0 &&
               g_xai_temp_alias[xai_session_slot(player)][0] ?
               g_xai_temp_alias[xai_session_slot(player)] :
               "user-console");
      else
         xai_print(player,
            xai_local_text(player,
              "XAI Hesap: id=%u tip=%s ad=%s rol=%s dil=%s coin=%llu K/D=%u/%u oturum=%lld\n",
              "XAI Account: id=%u type=%s name=%s role=%s language=%s coin=%llu K/D=%u/%u session=%lld\n"),
            session->account.account_id, session->account.identity_type,
            session->account.display_name, session->account.role,
            session->account.language, session->account.coins,
            session->account.kills, session->account.deaths,
            session->account.session_expires_at);
      return 1;
   }
   if (!stricmp(argv[0], "oturum") ||
       !stricmp(argv[0], "session"))
   {
      session = xai_session(player);
      if (!session)
         xai_print(player,
            "XAI Oturum: aktif=0; giris gerekli.\n");
      else
         xai_print(player,
            "XAI Oturum: aktif=1 id=%llu account=%u tur=%s expires=%lld fingerprint=%s.\n",
            session->session_id, session->account.account_id,
            session->remember ? "beni-hatirla" : "gecici",
            session->account.session_expires_at,
            session->account.session_fingerprint[0] ?
               "eslesti" : "yok");
      return 1;
   }
   if (!stricmp(argv[0], "hud"))
   {
      int slot = xai_session_slot(player);
      if (slot < 0 || !player ||
          (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      {
         xai_print(player,
            "XAI HUD: oyuncu istemcisi gerektirir.\n");
         return 1;
      }
      if (argc >= 2 &&
          (!stricmp(argv[1], "ac") ||
           !stricmp(argv[1], "on")))
         g_xai_hud_enabled[slot] = 1;
      else if (argc >= 2 &&
               (!stricmp(argv[1], "kapat") ||
                !stricmp(argv[1], "off")))
         g_xai_hud_enabled[slot] = 0;
      xai_print(player,
         "XAI HUD: enabled=%d interval=%.2f layout=%s next=%.3f.\n",
         g_xai_hud_enabled[slot],
         XaibotConfig_GetFloat(
            "xai_hud_update_interval", 1.0f),
         xai_account_admin(player) ? "admin" :
            (xai_session(player) ? "registered" : "guest"),
         g_xai_hud_next[slot]);
      return 1;
   }
   if (!stricmp(argv[0], "buff") ||
       !stricmp(argv[0], "hazard-shield"))
   {
      double now = UTIL_GetSecs();
      session = xai_session(player);
      xai_print(player,
         "XAI Buff: hazard-shield=%ds bhop=%ds glow=%ds spawn-shield=%ds trigger_hurt_block=%d.\n",
         session && session->hazard_shield_until > now ?
            (int)(session->hazard_shield_until - now + 0.99) : 0,
         session && session->boost_until > now ?
            (int)(session->boost_until - now + 0.99) : 0,
         session && session->glow_until > now ?
            (int)(session->glow_until - now + 0.99) : 0,
         XaibotRuntime_SpawnShieldRemaining(player),
         session && session->hazard_shield_until > now);
      return 1;
   }
   if (!stricmp(argv[0], "bot") && argc >= 2 &&
       !stricmp(argv[1], "shop"))
   {
      int i;
      if (argc >= 3 &&
          (!stricmp(argv[2], "ac") ||
           !stricmp(argv[2], "on")))
      {
         XaibotConfig_SetBool("bot_shop_enabled", 1);
         XaibotConfig_SetBool("xai_shop_bots_enabled", 1);
      }
      else if (argc >= 3 &&
               (!stricmp(argv[2], "kapat") ||
                !stricmp(argv[2], "off")))
      {
         XaibotConfig_SetBool("bot_shop_enabled", 0);
         XaibotConfig_SetBool("xai_shop_bots_enabled", 0);
      }
      xai_print(player,
         "XAI Bot Shop: enabled=%d interval=%.1f max-per-life=%d admin-items=%d.\n",
         XaibotConfig_GetBool("bot_shop_enabled", 1),
         XaibotConfig_GetFloat(
            "bot_shop_min_interval_seconds", 20.0f),
         XaibotConfig_GetInt(
            "bot_shop_max_purchase_per_life", 2),
         XaibotConfig_GetBool(
            "bot_shop_allow_admin_items", 0));
      if (argc >= 3 && !stricmp(argv[2], "debug"))
         for (i = 0; i < XAI_BOT_SLOTS; ++i)
            if (active_bot(i))
               xai_print(player,
                  "bot-shop %s purchases=%d next=%.3f last=%s coin=%llu.\n",
                  live_name(i), g_bot_shop_purchases[i],
                  g_bot_shop_next[i], g_bot_shop_last_item[i],
                  g_xai_sessions[i].active ?
                     g_xai_sessions[i].account.coins : 0ULL);
      return 1;
   }
   if (!stricmp(argv[0], "bot") && argc >= 2 &&
       (!stricmp(argv[1], "hesap") ||
        !stricmp(argv[1], "account") ||
        !stricmp(argv[1], "profil") ||
        !stricmp(argv[1], "profile")))
   {
      int i;
      int found = 0;
      int refresh = argc >= 3 &&
         (!stricmp(argv[2], "yenile") ||
          !stricmp(argv[2], "refresh"));
      for (i = 0; i < XAI_BOT_SLOTS; ++i)
      {
         xai_session_t *bot_session;
         if (!active_bot(i)) continue;
         if (argc >= 3 && !refresh &&
             stricmp(argv[2], "durum") &&
             stricmp(argv[2], "status") &&
             stricmp(argv[2], "debug") &&
             stricmp(argv[2], "all") &&
             strcmp(argv[2], live_name(i)))
            continue;
         ++found;
         if (refresh)
         {
            bot_session = xai_session(bots[i].pEdict);
            if (bot_session) xai_account_write(&bot_session->account);
            memset(&g_xai_sessions[i], 0, sizeof(g_xai_sessions[i]));
            XaibotRuntime_EnterpriseConnect(bots[i].pEdict);
         }
         bot_session = xai_session(bots[i].pEdict);
         xai_print(player,
            "Bot %s: account=%u session=%llu role=%s coin=%llu K/D=%u/%u profile-persistent=%d.\n",
            live_name(i),
            bot_session ? bot_session->account.account_id : 0,
            bot_session ? bot_session->session_id : 0,
            bot_session ? bot_session->account.role : "guest",
            bot_session ? bot_session->account.coins : 0ULL,
            bot_session ? bot_session->account.kills : 0,
            bot_session ? bot_session->account.deaths : 0,
            bot_session ? 1 : 0);
      }
      if (!found) xai_print(player, "XAI: Bot bulunamadi.\n");
      return 1;
   }
   if (!stricmp(argv[0], "dil") || !stricmp(argv[0], "language"))
   {
      session = xai_session(player);
      if (!session)
      {
         xai_print(player, "XAI: Dil tercihi icin hesap girisi gerekli.\n");
         return 1;
      }
      if (argc >= 2 &&
          (!stricmp(argv[1], "tr") || !stricmp(argv[1], "en")))
      {
         safe_strcopy(session->account.language,
                      sizeof(session->account.language), argv[1]);
         session->account.updated_at = (long long)time(NULL);
         xai_account_write(&session->account);
      }
      xai_print(player, xai_local_text(player,
                   "XAI: Hesap dili=%s.\n",
                   "XAI: Account language=%s.\n"),
                session->account.language);
      return 1;
   }
   if (!stricmp(argv[0], "coin"))
   {
      if (!XaibotConfig_GetBool("xai_economy_enabled", 1) ||
          !XaibotConfig_GetBool("xai_coin_enabled", 1))
      {
         xai_print(player, "XAI: Ekonomi/coin yapilandirmada kapali.\n");
         return 1;
      }
      session = xai_session(player);
      if (argc < 2 || !stricmp(argv[1], "durum") ||
          !stricmp(argv[1], "status"))
      {
         if (!session)
         {
            xai_print(player,
               "XAI-COIN: hesap girisi gerekli; xai giris <nick> <password> [beni-hatirla].\n");
            return 1;
         }
         xai_print(player,
            xai_local_text(player,
              "XAI-COIN: %llu son=%+lld neden=%s zaman=%lld\n",
              "XAI-COIN: %llu last=%+lld reason=%s time=%lld\n"),
            session->account.coins,
            session->account.last_coin_delta,
            session->account.last_coin_reason[0] ?
               session->account.last_coin_reason : "yok",
            session->account.last_coin_at);
         return 1;
      }
      if (!stricmp(argv[1], "siralama") ||
          !stricmp(argv[1], "ranking"))
         return xai_coin_ranking(player);
      if (!stricmp(argv[1], "ver") || !stricmp(argv[1], "al"))
      {
         unsigned int target_id = 0;
         long long amount = 0;
         xai_account_t updated;
         if (player && !xai_account_admin(player))
         {
            xai_print(player, "XAI: Insan yonetici yetkisi gerekli.\n");
            return 1;
         }
         if (argc < 4 ||
             !xai_resolve_account_selector(argv[2], &target_id) ||
             !xai_parse_positive_amount(argv[3], &amount))
         {
            xai_print(player,
               "XAI: Gecersiz hesap ID/tam oyuncu/pozitif miktar.\n");
            return 1;
         }
         if (xai_coin_transaction_account(
                target_id,
                !stricmp(argv[1], "ver") ? amount : -amount,
                "human-admin-transaction", &updated))
            xai_print(player,
               "XAI: Hesap=%u coin islemi tamam; yeni=%llu.\n",
               updated.account_id, updated.coins);
         else
            xai_print(player,
               "XAI: Coin islemi reddedildi (negatif/overflow/yazma).\n");
         return 1;
      }
      xai_print(player,
         "Kullanim: xai coin durum|siralama|ver <account-id|tam-oyuncu> <miktar>|al ...\n");
      return 1;
   }
   if (!stricmp(argv[0], "kalkan") ||
       !stricmp(argv[0], "shield"))
   {
      if (argc < 2 || !stricmp(argv[1], "durum") ||
          !stricmp(argv[1], "status") ||
          !stricmp(argv[1], "debug"))
      {
         xai_print(player,
            "XAI Kalkan: enabled=%d sure=%.1f max=%.1f aktif=%d kalan=%d attack-cancel=%d use-cancel=%d.\n",
            XaibotConfig_GetBool("xai_spawn_shield_enabled", 1),
            XaibotConfig_GetFloat("xai_spawn_shield_seconds", 5.0f),
            XaibotConfig_GetFloat("xai_spawn_shield_max_seconds", 15.0f),
            XaibotRuntime_SpawnShieldActive(player),
            XaibotRuntime_SpawnShieldRemaining(player),
            XaibotConfig_GetBool(
               "xai_spawn_shield_disable_on_attack", 1),
            XaibotConfig_GetBool(
               "xai_spawn_shield_disable_on_use", 0));
         return 1;
      }
      if (!xai_account_admin(player))
      {
         xai_print(player, "XAI: Insan yonetici yetkisi gerekli.\n");
         return 1;
      }
      if (!stricmp(argv[1], "ac") || !stricmp(argv[1], "on"))
         XaibotConfig_SetBool("xai_spawn_shield_enabled", 1);
      else if (!stricmp(argv[1], "kapat") ||
               !stricmp(argv[1], "off"))
         XaibotConfig_SetBool("xai_spawn_shield_enabled", 0);
      else if ((!stricmp(argv[1], "sure") ||
                !stricmp(argv[1], "seconds")) && argc >= 3)
      {
         char *end = NULL;
         double seconds = strtod(argv[2], &end);
         double maximum = XaibotConfig_GetFloat(
            "xai_spawn_shield_max_seconds", 15.0f);
         if (end == argv[2] || !end || *end ||
             seconds < 0.1 || seconds > maximum)
         {
            xai_print(player,
               "XAI: Kalkan suresi 0.1-%.1f saniye olmali.\n",
               maximum);
            return 1;
         }
         XaibotConfig_SetFloat(
            "xai_spawn_shield_seconds", (float)seconds);
      }
      else
      {
         xai_print(player,
            "Kullanim: xai kalkan durum|ac|kapat|sure <saniye>|debug\n");
         return 1;
      }
      xai_print(player,
         "XAI: Kalkan ayari guncellendi; kalicilik icin config kaydet.\n");
      return 1;
   }
   if (!stricmp(argv[0], "glow"))
   {
      int i;
      if (argc >= 2 &&
          (!stricmp(argv[1], "ac") ||
           !stricmp(argv[1], "on")))
         XaibotConfig_SetBool("xai_glow_enabled", 1);
      else if (argc >= 2 &&
               (!stricmp(argv[1], "kapat") ||
                !stricmp(argv[1], "off")))
      {
         XaibotConfig_SetBool("xai_glow_enabled", 0);
         for (i = 0; i < XAI_BOT_SLOTS; ++i)
            if (g_xai_sessions[i].active)
            {
               xai_personal_glow_restore(&g_xai_sessions[i]);
               xai_bg_glow_restore(&g_xai_sessions[i]);
            }
      }
      session = xai_session(player);
      xai_print(player,
         "XAI Glow: enabled=%d kisisel=%s dogus-kalkani=%d bg=%d global-render-shell=destekli per-client-view=desteklenmiyor.\n",
         XaibotConfig_GetBool("xai_glow_enabled", 1),
         session && session->glow_until > UTIL_GetSecs() ?
            "aktif" : "kapali",
         XaibotRuntime_SpawnShieldActive(player),
         g_xai_bg_active);
      return 1;
   }
   if (!stricmp(argv[0], "groq") && argc >= 3 &&
       !stricmp(argv[1], "trigger"))
   {
      if (!stricmp(argv[2], "liste") ||
          !stricmp(argv[2], "list"))
      {
         xai_print(player, "XAI Groq triggers: %s\n",
            XaibotConfig_GetString(
               "groq_trigger_phrases",
               "hey asistan;asistan;hey xai;xai asistan;@xai;@asistan;groq"));
         return 1;
      }
      if ((!stricmp(argv[2], "ekle") ||
           !stricmp(argv[2], "add")) && argc >= 4)
      {
         char updated[512];
         const char *current = XaibotConfig_GetString(
            "groq_trigger_phrases", "");
         if (strlen(argv[3]) > 48 || strchr(argv[3], ';') ||
             strchr(argv[3], ',') || strchr(argv[3], '\n'))
         {
            xai_print(player,
               "XAI: Trigger 1-48 karakter ve ayiricisiz olmali.\n");
            return 1;
         }
         safevoid_snprintf(updated, sizeof(updated), "%s%s%s",
            current, current[0] ? ";" : "", argv[3]);
         XaibotConfig_SetString("groq_trigger_phrases", updated);
         xai_print(player,
            "XAI: Groq trigger eklendi; kalicilik icin xai config kaydet.\n");
         return 1;
      }
      xai_print(player,
         "Kullanim: xai groq trigger liste|ekle <text>\n");
      return 1;
   }
   if (!stricmp(argv[0], "groq") && argc >= 2 &&
       (!stricmp(argv[1], "son") || !stricmp(argv[1], "last")))
   {
      xai_print(player, "XAI Groq son: %s\n",
                XaibotRuntime_GroqLastResult());
      return 1;
   }
   if ((!stricmp(argv[0], "tehlike") ||
        !stricmp(argv[0], "hazard")) && argc >= 2 &&
       (!stricmp(argv[1], "durum") ||
        !stricmp(argv[1], "status") ||
        !stricmp(argv[1], "debug") ||
        !stricmp(argv[1], "savas-debug") ||
        !stricmp(argv[1], "combat-debug") ||
        !stricmp(argv[1], "harita-analiz") ||
        !stricmp(argv[1], "map-analysis") ||
        !stricmp(argv[1], "safezone")))
   {
      int i;
      xai_print(player,
         "XAI Tehlike: active=%d source=%s phase=%s remaining=%d hazards=%d safezones=%d objective=safe-zone-combat.\n",
         g_hazard_active, g_hazard_source,
         XaibotRuntime_HazardPhase(),
         XaibotRuntime_HazardSecondsRemaining(),
         g_hazard_count, g_safe_waypoint_count);
      if (!stricmp(argv[1], "safezone") ||
          !stricmp(argv[1], "debug") ||
          !stricmp(argv[1], "harita-analiz") ||
          !stricmp(argv[1], "map-analysis"))
         for (i = 0; i < g_safe_waypoint_count; ++i)
            xai_print(player, "safezone[%d]=waypoint:%d\n",
                      i, g_safe_waypoints[i]);
      if (!stricmp(argv[1], "savas-debug") ||
          !stricmp(argv[1], "combat-debug"))
         for (i = 0; i < XAI_BOT_SLOTS; ++i)
            if (active_bot(i))
               xai_print(player,
                  "hazard-bot %s goal=%d enemy=%s reason=%s.\n",
                  live_name(i), bots[i].waypoint_goal,
                  bots[i].pBotEnemy ?
                     STRING(bots[i].pBotEnemy->v.netname) : "none",
                  g_target_reason[i]);
      return 1;
   }
   if (!stricmp(argv[0], "ek-magaza") ||
       !stricmp(argv[0], "extra-shop"))
   {
      int i;
      int supported = 0;
      if (!g_xai_extra_loaded ||
          (argc >= 2 &&
           (!stricmp(argv[1], "yeniden-yukle") ||
            !stricmp(argv[1], "reload"))))
         xai_extra_catalog_load();
      for (i = 0; i < g_xai_extra_count; ++i)
         if (g_xai_extra_items[i].enabled &&
             g_xai_extra_items[i].supported)
            ++supported;
      xai_print(player,
         "XAI Ek Magaza: loaded=%d entries=%d valid-supported=%d invalid=%d state=%s purchase=main-shop-only.\n",
         g_xai_extra_loaded, g_xai_extra_count, supported,
         g_xai_extra_invalid, g_xai_extra_last_error);
      if (argc >= 2 &&
          (!stricmp(argv[1], "menu") ||
           !stricmp(argv[1], "debug") ||
           !stricmp(argv[1], "liste") ||
           !stricmp(argv[1], "list")))
         for (i = 0; i < g_xai_extra_count; ++i)
            xai_print(player,
               "%s | %s | price=%d | enabled=%d supported=%d apply=%s asset=%s\n",
               g_xai_extra_items[i].id,
               g_xai_extra_items[i].display_name,
               g_xai_extra_items[i].final_price,
               g_xai_extra_items[i].enabled,
               g_xai_extra_items[i].supported,
               g_xai_extra_items[i].apply_type,
               g_xai_extra_items[i].asset_path[0] ?
                  g_xai_extra_items[i].asset_path : "none");
      return 1;
   }
   if (!stricmp(argv[0], "shop"))
   {
      if (!XaibotConfig_GetBool("xai_shop_enabled", 1))
      {
         xai_print(player, "XAI: Shop yapilandirmada kapali.\n");
         return 1;
      }
      if (argc >= 2 &&
          (!stricmp(argv[1], "buy") ||
           !stricmp(argv[1], "satin-al")))
         return xai_shop_purchase(player, argc >= 3 ? argv[2] : NULL);
      return xai_shop_purchase(player, argc >= 2 ? argv[1] : NULL);
   }
   if (!stricmp(argv[0], "satin-al") || !stricmp(argv[0], "buy"))
   {
      if (!XaibotConfig_GetBool("xai_shop_enabled", 1))
      {
         xai_print(player, "XAI: Shop yapilandirmada kapali.\n");
         return 1;
      }
      return xai_shop_purchase(player, argc >= 2 ? argv[1] : NULL);
   }
   if (!stricmp(argv[0], "dm"))
   {
      if (argc >= 2 && !stricmp(argv[1], "export"))
         return xai_messagebox_export(player);
      if (argc >= 2 && (!stricmp(argv[1], "kutu") ||
                        !stricmp(argv[1], "inbox")))
         return xai_dm_inbox(player);
      if (argc >= 2 && (!stricmp(argv[1], "gecmis") ||
                        !stricmp(argv[1], "history")))
         return xai_dm_history(player, argc >= 3 ? argv[2] : NULL);
      if (argc >= 3 && (!stricmp(argv[1], "sil") ||
                        !stricmp(argv[1], "delete")))
         return xai_dm_delete(player,
                              (unsigned int)strtoul(argv[2], NULL, 10));
      return xai_dm_command(player, argc, argv);
   }
   if (!stricmp(argv[0], "mesajkutusu") ||
       !stricmp(argv[0], "messagebox"))
   {
      if (argc >= 2 && !stricmp(argv[1], "export"))
         return xai_messagebox_export(player);
      return xai_dm_inbox(player);
   }
   if (!stricmp(argv[0], "arkadas") || !stricmp(argv[0], "friend"))
      return xai_friend_command(player, argc, argv);
   if (!stricmp(argv[0], "etkinlik") || !stricmp(argv[0], "event"))
   {
      if (!XaibotConfig_GetBool("xai_events_enabled", 1))
      {
         xai_print(player, "XAI: Etkinlik sistemi yapilandirmada kapali.\n");
         return 1;
      }
      return xai_event_command(player, argc, argv);
   }
   if (!stricmp(argv[0], "gorev") || !stricmp(argv[0], "task"))
   {
      if (!XaibotConfig_GetBool("xai_events_enabled", 1))
      {
         xai_print(player, "XAI: Gorev sistemi yapilandirmada kapali.\n");
         return 1;
      }
      return xai_task_command(player, argc, argv);
   }
   if (!stricmp(argv[0], "bg") ||
       !stricmp(argv[0], "battleground"))
      return xai_bg_command(player, argc, argv);
   if (!stricmp(argv[0], "skor") ||
       (!stricmp(argv[0], "takim") && argc >= 2 &&
        (!stricmp(argv[1], "skor") ||
         !stricmp(argv[1], "score"))))
   {
      const char *score_argv[2] = {"bg", "skor"};
      return xai_bg_command(player, 2, score_argv);
   }
   if (!stricmp(argv[0], "ban") || !stricmp(argv[0], "unban") ||
       !stricmp(argv[0], "mute") || !stricmp(argv[0], "unmute") ||
       !stricmp(argv[0], "warn"))
      return xai_moderation_command(player, argc, argv);
   if (!stricmp(argv[0], "ceza") || !stricmp(argv[0], "penalty"))
   {
      session = xai_session(player);
      xai_print(player, "XAI Ceza: mute-kalan=%lld ban-kalan=%lld uyari=%u.\n",
         session && session->account.muted_until > (long long)time(NULL) ?
            session->account.muted_until - (long long)time(NULL) : 0,
         session && session->account.banned_until > (long long)time(NULL) ?
            session->account.banned_until - (long long)time(NULL) : 0,
         session ? session->account.warns : 0);
      return 1;
   }
   if (!stricmp(argv[0], "guvenlik") ||
       !stricmp(argv[0], "security"))
      return xai_security_command(player, argc, argv);
   if (!stricmp(argv[0], "mod"))
      return xai_role_command(player, argc, argv);
   if (!stricmp(argv[0], "moderator"))
      return xai_role_command(player, argc, argv);
   if (!stricmp(argv[0], "admin"))
   {
      if (argc < 2 || !stricmp(argv[1], "durum") ||
          !stricmp(argv[1], "status") ||
          !stricmp(argv[1], "rol") ||
          !stricmp(argv[1], "role") ||
          !stricmp(argv[1], "liste") ||
          !stricmp(argv[1], "list") ||
          !stricmp(argv[1], "debug"))
         return xai_role_command(player, argc, argv);
      /* Preserve the real bot-admin select/reset/penalty command family. */
      return 0;
   }
   if (!stricmp(argv[0], "state") ||
       (!stricmp(argv[0], "durum") && argc >= 2 &&
        !stricmp(argv[1], "state")))
   {
      if (!xai_account_admin(player))
      {
         xai_print(player, "XAI: State debug insan admin gerektirir.\n");
         return 1;
      }
      xai_print(player,
         "XAI State: writes=%u errors=%u last=%s active_event=%s.\n",
         g_xai_state_write_count, g_xai_state_write_errors,
         g_xai_state_last_error,
         g_xai_event_type[0] ? g_xai_event_type : "yok");
      return 1;
   }
   return 0;
}

void XaibotRuntime_EnterpriseTick(void)
{
   long long now = (long long)time(NULL);
   if (XaibotConfig_GetBool("xai_system_platform_services", 0))
      return;
   if (g_xai_event_ends_at > 0 && now >= g_xai_event_ends_at)
   {
      g_xai_event_ends_at = 0;
      g_xai_event_type[0] = '\0';
   }
   if (!g_xai_bg_active &&
       XaibotConfig_GetBool("xai_battleground_enabled", 0) &&
       XaibotConfig_GetBool("xai_battleground_auto_start", 0) &&
       UTIL_GetClientCount() >= 2)
   {
      int needed =
         XaibotConfig_GetInt("xai_battleground_team_size", 5) * 2 -
         UTIL_GetClientCount();
      g_xai_bg_active = 1;
      if (needed > 0 &&
          XaibotConfig_GetBool(
             "xai_battleground_auto_fill_bots", 1))
         BotAdd(needed);
      xai_bg_assign_teams();
   }
}

void XaibotRuntime_EnterpriseConnect(edict_t *player)
{
   int slot = xai_session_slot(player);
   const char *live_name;
   if (slot < 0) return;
   if (XaibotConfig_GetBool("xai_system_platform_services", 0) &&
       !(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return;
   live_name = player->v.netname ? STRING(player->v.netname) : "";
   if ((player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)) &&
       !g_bot_profile_name[slot][0] && live_name && live_name[0])
      safe_strcopy(g_bot_profile_name[slot],
                   sizeof(g_bot_profile_name[slot]), live_name);
   memset(&g_xai_sessions[slot], 0, sizeof(g_xai_sessions[slot]));
   memset(g_xai_temp_messages[slot], 0,
          sizeof(g_xai_temp_messages[slot]));
   g_xai_temp_message_count[slot] = 0;
   g_security_window_start[slot] = UTIL_GetSecs();
   g_security_command_count[slot] = 0;
   g_security_chat_count[slot] = 0;
   g_security_alert_count[slot] = 0;
   g_security_login_fail_count[slot] = 0;
   g_security_last_reason[slot][0] = '\0';
   g_security_last_attack[slot] = -1000.0;
   g_security_last_buttons[slot] = 0;
   g_xai_bg_hud[slot] =
      XaibotConfig_GetBool("xai_battleground_hud_enabled", 1);
   g_xai_bg_hud_next[slot] = 0.0;
   g_xai_hud_enabled[slot] =
      XaibotConfig_GetBool("xai_hud_enabled", 1);
   g_xai_hud_next[slot] = 0.0;
   if ((player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)) &&
       g_bot_profile_name[slot][0])
      safe_strcopy(g_xai_temp_alias[slot],
                   sizeof(g_xai_temp_alias[slot]),
                   g_bot_profile_name[slot]);
   else if (live_name && live_name[0])
      safe_strcopy(g_xai_temp_alias[slot],
                   sizeof(g_xai_temp_alias[slot]), live_name);
   else
      safevoid_snprintf(g_xai_temp_alias[slot],
                        sizeof(g_xai_temp_alias[slot]),
                        (player->v.flags & FL_FAKECLIENT) ?
                           "user-bot%02d" : "user-%d",
                        slot + 1);
   if ((player->v.flags & FL_FAKECLIENT) &&
       XaibotConfig_GetBool("xai_login_enabled", 1) &&
       XaibotConfig_GetBool("xai_bot_accounts_enabled", 1))
   {
      xai_account_t account;
      char profile_canonical[96];
      char account_identity[96];
      unsigned int id = 0;
      int found = 0;
      memset(&account, 0, sizeof(account));
      if (XaibotRuntime_CanonicalizeName(
             g_xai_temp_alias[slot], profile_canonical,
             sizeof(profile_canonical)))
      {
         safevoid_snprintf(account_identity, sizeof(account_identity),
                           "bot-profile-%s", profile_canonical);
         found = xai_find_account(account_identity, &account, &id);
      }
      if (!found && id &&
          XaibotConfig_GetBool("xai_bot_auto_register", 1))
      {
         unsigned char random_bytes[16];
         char managed_password[33];
         account.account_id = id;
         safe_strcopy(account.identity_type,
                      sizeof(account.identity_type), "bot");
         safe_strcopy(account.display_name,
                      sizeof(account.display_name),
                      g_xai_temp_alias[slot]);
         safe_strcopy(account.display_name_safe,
                      sizeof(account.display_name_safe),
                      g_xai_temp_alias[slot]);
         safe_strcopy(account.canonical_name,
                      sizeof(account.canonical_name),
                      account_identity);
         safe_strcopy(account.recovery_method,
                      sizeof(account.recovery_method), "server-managed");
         safe_strcopy(account.language, sizeof(account.language),
                      XaibotConfig_GetLanguage());
         safe_strcopy(account.role, sizeof(account.role), "bot");
         account.coins = (unsigned long long)XaibotConfig_GetInt(
            "xai_coin_start_amount", 100);
         account.created_at = account.updated_at =
            (long long)time(NULL);
         account.next_message_id = 1;
         if (xai_secure_random(
                random_bytes, sizeof(random_bytes)))
         {
            xai_hex(random_bytes, sizeof(random_bytes),
                    account.password_salt,
                    sizeof(account.password_salt));
            xai_hex(random_bytes, sizeof(random_bytes),
                    managed_password, sizeof(managed_password));
            xai_password_hash(managed_password,
                              account.password_salt,
                              account.password_hash);
            memset(managed_password, 0,
                   sizeof(managed_password));
            memset(random_bytes, 0, sizeof(random_bytes));
            if (!xai_account_write(&account))
               account.account_id = 0;
         }
         else
            account.account_id = 0;
      }
      if (found && account.account_id &&
          XaibotConfig_GetBool(
             "xai_bot_display_names_from_profile", 1) &&
          strcmp(account.display_name, g_xai_temp_alias[slot]))
      {
         safe_strcopy(account.display_name,
                      sizeof(account.display_name),
                      g_xai_temp_alias[slot]);
         safe_strcopy(account.display_name_safe,
                      sizeof(account.display_name_safe),
                      g_xai_temp_alias[slot]);
         account.updated_at = (long long)time(NULL);
         xai_account_write(&account);
      }
      if (account.account_id &&
          XaibotConfig_GetBool("xai_bot_auto_login", 1))
      {
         g_xai_sessions[slot].active = 1;
         g_xai_sessions[slot].player = player;
         g_xai_sessions[slot].userid =
            GETPLAYERUSERID(player);
         g_xai_sessions[slot].session_id =
            xai_new_session_id(account.account_id, slot);
         g_xai_sessions[slot].account = account;
      }
      return;
   }
   if (!(player->v.flags & FL_FAKECLIENT) &&
       XaibotConfig_GetBool("xai_login_enabled", 1))
   {
      if (xai_restore_remembered_session(player))
      {
         xai_session_t *restored = xai_session(player);
         xai_print(player,
            "XAI: Beni-hatirla oturumu geri yuklendi; hesap=%u rol=%s coin=%llu.\n",
            restored->account.account_id, restored->account.role,
            restored->account.coins);
         return;
      }
      xai_print(player,
         "XAI: Gecici kimlik=%s. Kalici ozellikler: xai kayit <nick> <password> veya xai giris ... beni-hatirla\n",
         g_xai_temp_alias[slot]);
   }
}

static short xai_hud_fixed(float value, float scale)
{
   float converted = value * scale;
   if (converted > 32767.0f) converted = 32767.0f;
   if (converted < -32768.0f) converted = -32768.0f;
   return (short)converted;
}

static void xai_send_hud(edict_t *player, const char *text)
{
   if (!player || player->free || !text || !text[0]) return;
   if (g_engfuncs.pfnMessageBegin && g_engfuncs.pfnWriteByte &&
       g_engfuncs.pfnWriteShort && g_engfuncs.pfnWriteString &&
       g_engfuncs.pfnMessageEnd)
   {
      MESSAGE_BEGIN(MSG_ONE, SVC_TEMPENTITY, NULL, player);
      WRITE_BYTE(TE_TEXTMESSAGE);
      WRITE_BYTE(4);
      WRITE_SHORT(xai_hud_fixed(0.70f, 8192.0f));
      WRITE_SHORT(xai_hud_fixed(0.06f, 8192.0f));
      WRITE_BYTE(0);
      WRITE_BYTE(80);
      WRITE_BYTE(220);
      WRITE_BYTE(255);
      WRITE_BYTE(220);
      WRITE_BYTE(20);
      WRITE_BYTE(80);
      WRITE_BYTE(120);
      WRITE_BYTE(0);
      WRITE_SHORT(xai_hud_fixed(0.05f, 256.0f));
      WRITE_SHORT(xai_hud_fixed(0.10f, 256.0f));
      WRITE_SHORT(xai_hud_fixed(1.15f, 256.0f));
      WRITE_SHORT(0);
      WRITE_STRING(text);
      MESSAGE_END();
   }
   else if (g_engfuncs.pfnClientPrintf)
      (*g_engfuncs.pfnClientPrintf)(player, print_center, text);
}

static void xai_update_player_hud(edict_t *player, int slot,
                                  xai_session_t *session, double now)
{
   xai_command_context_t context;
   char hud[512];
   char bg_label[16] = "-";
   const char *event = g_xai_event_type[0] ?
      g_xai_event_type : "none";
   float interval = XaibotConfig_GetFloat(
      "xai_hud_update_interval", 1.0f);
   if (!g_xai_hud_enabled[slot] ||
       !XaibotConfig_GetBool("xai_hud_enabled", 1) ||
       now < g_xai_hud_next[slot] ||
       XaiGoldsrcMenu_IsActive(player))
      return;
   if (interval < 0.5f) interval = 0.5f;
   if (interval > 5.0f) interval = 5.0f;
   g_xai_hud_next[slot] = now + interval;
   XaibotRuntime_ResolveCommandContext(
      player, XAI_COMMAND_CLIENT_CONSOLE, &context);
   if (g_xai_bg_active && g_xai_bg_team[slot] >= 0)
      xai_team_label(g_xai_bg_team[slot],
                     bg_label, sizeof(bg_label));
   safevoid_snprintf(hud, sizeof(hud),
      "XAI | %s [%s]\n"
      "Hesap: %u | Coin: %llu | K/D: %u/%u\n"
      "Takim: %s | BG: %s%s\n"
      "Etkinlik: %s | Tehlike: %s\n"
      "Dogus kalkani: %ds | Hazard shield: %ds | Buff: %s",
      session ? session->account.display_name :
                g_xai_temp_alias[slot],
      context.role,
      session ? session->account.account_id : 0,
      session ? session->account.coins : 0ULL,
      session ? session->account.kills : 0,
      session ? session->account.deaths : 0,
      context.team, bg_label,
      g_xai_bg_active && g_xai_bg_team[slot] >= 0 ?
         " active" : "",
      event, g_hazard_active ? g_hazard_source : "safe",
      XaibotRuntime_SpawnShieldRemaining(player),
      session && session->hazard_shield_until > now ?
         (int)(session->hazard_shield_until - now + 0.99) : 0,
      session && session->boost_until > now ? "bhop" :
         (session && session->glow_until > now ? "glow" : "none"));
   xai_send_hud(player, hud);
}

void XaibotRuntime_EnterprisePlayerThink(edict_t *player)
{
   int slot = xai_session_slot(player);
   xai_session_t *session;
   float horizontal;
   float max_speed;
   double now;
   if (slot < 0 || !player || player->free) return;
   if (XaibotConfig_GetBool("xai_system_platform_services", 0) &&
       !(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return;
   spawn_shield_tick(player);
   session = xai_session(player);
   if (session &&
       session->userid > 0 &&
       GETPLAYERUSERID(player) != session->userid)
   {
      memset(session, 0, sizeof(*session));
      session = NULL;
   }
   now = UTIL_GetSecs();
   if (session)
      xai_bot_shop_tick(player, slot, session, now);
   if (session && g_xai_bg_active)
      xai_bg_glow_apply(slot);
   else if (session && session->bg_glow_applied)
      xai_bg_glow_restore(session);
   if (!session &&
       (player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)) &&
       XaibotConfig_GetBool("xai_bot_guest_alias_fallback", 1) &&
       g_xai_temp_alias[slot][0] &&
       now >= g_guest_rename_next[slot])
   {
      const char *live =
         player->v.netname ? STRING(player->v.netname) : "";
      if (strcmp(live, g_xai_temp_alias[slot]))
      {
         xai_set_live_name(player, g_xai_temp_alias[slot]);
         g_guest_rename_next[slot] = now + 1.0;
      }
   }
   if (session && session->glow_until > 0.0 &&
       now >= session->glow_until &&
       !XaibotRuntime_SpawnShieldActive(player))
      xai_personal_glow_restore(session);
   xai_update_player_hud(player, slot, session, now);
   if (session && session->boost_until > now &&
       player->v.waterlevel < 2 &&
       player->v.movetype != MOVETYPE_FLY &&
       !(player->v.button & IN_USE))
   {
      horizontal = Vector(player->v.velocity.x,
                          player->v.velocity.y, 0).Length();
      max_speed = player->v.maxspeed > 1.0f ?
                  player->v.maxspeed : 270.0f;
      if (horizontal > 1.0f && horizontal < max_speed * 1.20f)
      {
         player->v.velocity.x *= 1.003f;
         player->v.velocity.y *= 1.003f;
      }
   }
   if (!XaibotConfig_GetBool("xai_security_enabled", 1) ||
       player->v.waterlevel >= 2 ||
       player->v.movetype == MOVETYPE_FLY ||
       !(player->v.flags & FL_ONGROUND))
      return;
   horizontal = Vector(player->v.velocity.x,
                       player->v.velocity.y, 0).Length();
   max_speed = player->v.maxspeed > 1.0f ?
               player->v.maxspeed : 270.0f;
   /*
    * Alert only.  The deliberately high threshold avoids Gauss jumps,
    * knockback, trigger_push and XAI bhop.  Skilled aim is never classified.
    */
   if (horizontal > max_speed * 4.0f)
   {
      ++g_security_alert_count[slot];
      safe_strcopy(g_security_last_reason[slot],
                   sizeof(g_security_last_reason[slot]),
                   "impossible-speed-observed");
   }
   if ((player->v.button & (IN_ATTACK | IN_ATTACK2)) &&
       !(g_security_last_buttons[slot] &
         (IN_ATTACK | IN_ATTACK2)) &&
       now - g_security_last_attack[slot] < 0.015)
   {
      ++g_security_alert_count[slot];
      safe_strcopy(g_security_last_reason[slot],
                   sizeof(g_security_last_reason[slot]),
                   "sub-15ms-fire-input");
   }
   if ((player->v.button & (IN_ATTACK | IN_ATTACK2)) &&
       !(g_security_last_buttons[slot] &
         (IN_ATTACK | IN_ATTACK2)))
      g_security_last_attack[slot] = now;
   g_security_last_buttons[slot] = player->v.button;
}

void XaibotRuntime_EnterpriseDisconnect(edict_t *player)
{
   int slot = xai_session_slot(player);
   if (slot >= 0) spawn_shield_restore(player, slot);
   if (slot >= 0 && g_xai_sessions[slot].active)
      xai_bg_glow_restore(&g_xai_sessions[slot]);
   xai_logout(player, 0);
   if (slot >= 0)
   {
      memset(g_xai_temp_messages[slot], 0,
             sizeof(g_xai_temp_messages[slot]));
      g_xai_temp_message_count[slot] = 0;
      g_xai_temp_alias[slot][0] = '\0';
      g_security_login_fail_count[slot] = 0;
      g_security_last_buttons[slot] = 0;
      g_spawn_shield_last_alive[slot] = 0;
      g_guest_rename_next[slot] = 0.0;
      g_xai_bg_hud[slot] = 0;
      g_xai_bg_hud_next[slot] = 0.0;
      g_xai_hud_enabled[slot] = 0;
      g_xai_hud_next[slot] = 0.0;
      g_connection_address[slot][0] = '\0';
      g_bot_profile_name[slot][0] = '\0';
   }
}

void XaibotRuntime_EnterpriseOnDeath(int killer_index, int victim_index)
{
   static unsigned int last_killer_account = 0;
   static unsigned int last_victim_account = 0;
   static long long last_reward_at = 0;
   edict_t *killer = killer_index > 0 ? INDEXENT(killer_index) : NULL;
   edict_t *victim = victim_index > 0 ? INDEXENT(victim_index) : NULL;
   xai_session_t *killer_session = xai_session(killer);
   xai_session_t *victim_session = xai_session(victim);
   long long now = (long long)time(NULL);
   int known = 0;
   if (XaibotConfig_GetBool("xai_system_platform_services", 0) &&
       !(killer && (killer->v.flags &
                    (FL_FAKECLIENT | FL_THIRDPARTYBOT))) &&
       !(victim && (victim->v.flags &
                    (FL_FAKECLIENT | FL_THIRDPARTYBOT))))
      return;
   if (victim_session)
   {
      ++victim_session->account.deaths;
      victim_session->account.updated_at = now;
      xai_account_write(&victim_session->account);
   }
   if (!killer_session || killer == victim ||
       ((g_xai_bg_active || is_team_play) &&
        relation_same_team(killer, victim, &known)))
      return;
   if (last_killer_account == killer_session->account.account_id &&
       victim_session &&
       last_victim_account == victim_session->account.account_id &&
       now - last_reward_at < 20)
      return;
   ++killer_session->account.kills;
   if (g_xai_bg_active)
      ++killer_session->account.bg_kills;
   if (XaibotConfig_GetBool("xai_coin_enabled", 1))
   {
      int reward = XaibotConfig_GetInt("xai_coin_kill_reward", 10);
      if (reward > 0)
         xai_coin_apply(&killer_session->account,
                        reward, "kill-reward");
   }
   xai_task_progress(killer_session, 1);
   if (g_xai_event_ends_at > now &&
       xai_event_objective_kind(g_xai_event_type) == 1)
   {
      int reward = XaibotConfig_GetInt("xai_coin_event_reward", 50);
      if (reward > 0)
         xai_coin_apply(&killer_session->account,
                        reward, "active-event");
      ++g_xai_event_completions;
   }
   killer_session->account.updated_at = now;
   xai_account_write(&killer_session->account);
   last_killer_account = killer_session->account.account_id;
   last_victim_account = victim_session ?
      victim_session->account.account_id : (unsigned int)victim_index;
   last_reward_at = now;
   if (g_xai_bg_active)
   {
      int slot = xai_session_slot(killer);
      if (slot >= 0 && g_xai_bg_team[slot] >= 0 &&
          g_xai_bg_team[slot] < XAI_BOT_SLOTS)
         ++g_xai_bg_score[g_xai_bg_team[slot]];
   }
}

void XaibotRuntime_EnterpriseHazardReward(edict_t *activator)
{
   xai_session_t *session = xai_session(activator);
   xai_account_t previous;
   int reward;
   if (!session || !XaibotConfig_GetBool("xai_coin_enabled", 1))
      return;
   previous = session->account;
   reward = XaibotConfig_GetInt("xai_coin_objective_reward", 25);
   xai_task_progress(session, 2);
   if (g_xai_event_ends_at > (long long)time(NULL) &&
       xai_event_objective_kind(g_xai_event_type) == 2)
   {
      reward += XaibotConfig_GetInt("xai_coin_event_reward", 50);
      ++g_xai_event_completions;
   }
   if (reward > 0)
      xai_coin_apply(&session->account, reward,
                     "hazard-objective-event");
   if (!xai_account_write(&session->account))
      session->account = previous;
}

unsigned int XaibotRuntime_StateWriteCount(void)
{
   return g_xai_state_write_count;
}

int XaibotRuntime_ActiveEventCount(void)
{
   return g_xai_event_ends_at > (long long)time(NULL) ? 1 : 0;
}

unsigned int XaibotRuntime_GetAccountId(edict_t *player)
{
   xai_session_t *session = xai_session(player);
   return session ? session->account.account_id : 0;
}

int XaibotRuntime_SetBgTeam(edict_t *player, int team)
{
   int slot = xai_session_slot(player);
   xai_session_t *session;
   if (slot < 0 || team < 0 || team >= XAI_BOT_SLOTS)
      return 0;
   g_xai_bg_team[slot] = team;
   session = xai_session(player);
   if (session)
   {
      xai_account_t previous = session->account;
      session->account.bg_team = (unsigned int)(team + 1);
      session->account.updated_at = (long long)time(NULL);
      if (!xai_account_write(&session->account))
      {
         session->account = previous;
         return 0;
      }
   }
   return 1;
}

int XaibotRuntime_BgActive(void)
{
   return g_xai_bg_active;
}

int XaibotRuntime_ForceBotLogin(edict_t *player)
{
   if (!player || !(player->v.flags & FL_FAKECLIENT))
      return 0;
   if (XaibotRuntime_GetAccountId(player))
      return 1;
   XaibotRuntime_EnterpriseConnect(player);
   return XaibotRuntime_GetAccountId(player) ? 1 : 0;
}

int XaibotRuntime_BotShopTickNow(edict_t *player)
{
   int slot = xai_session_slot(player);
   int before;
   xai_session_t *session;
   if (slot < 0 || !(player->v.flags & FL_FAKECLIENT))
      return 0;
   session = xai_session(player);
   if (!session)
      return 0;
   before = g_bot_shop_purchases[slot];
   g_bot_shop_next[slot] = 0.0;
   xai_bot_shop_tick(player, slot, session, UTIL_GetSecs());
   return g_bot_shop_purchases[slot] > before ? 1 : 0;
}

int XaibotRuntime_GetCoin(edict_t *player)
{
   xai_session_t *session = xai_session(player);
   if (!session || !(player->v.flags &
                     (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return 0;
   return session->account.coins > 2147483647ULL
      ? 2147483647 : (int)session->account.coins;
}

int XaibotRuntime_CreditCoin(edict_t *player, int amount)
{
   xai_session_t *session = xai_session(player);
   if (!session || amount <= 0 || amount > 1000000 ||
       !(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return 0;
   return xai_coin_transaction(
      session, (long long)amount, "xai-system-credit");
}

int XaibotRuntime_SpendCoin(edict_t *player, int amount)
{
   xai_session_t *session = xai_session(player);
   if (!session || amount <= 0 || amount > 1000000 ||
       !(player->v.flags & (FL_FAKECLIENT | FL_THIRDPARTYBOT)))
      return 0;
   return xai_coin_transaction(
      session, -(long long)amount, "xai-system-spend");
}
