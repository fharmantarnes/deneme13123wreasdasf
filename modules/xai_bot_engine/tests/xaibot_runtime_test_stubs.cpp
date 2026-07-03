#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <meta_api.h>

#include "bot.h"
#include "player.h"
#include "bot_skill.h"
#include "bot_weapons.h"
#include "waypoint.h"
#include "xaibot_config.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_groq_key.h"

bot_t bots[32];
player_t players[32];
WAYPOINT waypoints[MAX_WAYPOINTS];
int num_waypoints = 0;
bot_skill_settings_t skill_settings[5];
bot_weapon_t weapon_defs[MAX_WEAPONS];
qboolean is_team_play = FALSE;
qboolean checked_teamplay = FALSE;
qboolean b_observer_mode = FALSE;
qboolean b_botdontshoot = FALSE;
int bot_shoot_breakables = 0;
int submod_id = SUBMOD_HLDM;
int submod_weaponflag = WEAPON_SUBMOD_HLDM;
int m_spriteTexture = 0;

int XaibotConfig_IsEnabled(void) { return 1; }
int XaibotConfig_Debug(void) { return 0; }
int XaibotConfig_GroqEnabled(void) { return 0; }
const char *XaibotConfig_GetLanguage(void) { return "tr"; }
const char *XaibotConfig_GetConfigPath(void)
{
   return "addons/xai-system/configs/bot-engine.cfg";
}
int XaibotConfig_GetBool(const char *, int value) { return value; }
int XaibotConfig_GetInt(const char *, int value) { return value; }
float XaibotConfig_GetFloat(const char *, float value) { return value; }
const char *XaibotConfig_GetString(const char *, const char *value)
{
   return value;
}
void XaibotConfig_SetBool(const char *, int) {}
void XaibotConfig_SetInt(const char *, int) {}
void XaibotConfig_SetFloat(const char *, float) {}
void XaibotConfig_SetString(const char *, const char *) {}

static meta_globals_t runtime_meta_globals;
static mutil_funcs_t runtime_meta_utils;
static DLL_FUNCTIONS runtime_dll_functions;
static gamedll_funcs_t runtime_gamedll_functions = {
   &runtime_dll_functions, NULL
};

meta_globals_t *gpMetaGlobals = &runtime_meta_globals;
mutil_funcs_t *gpMetaUtilFuncs = &runtime_meta_utils;
gamedll_funcs_t *gpGamedllFuncs = &runtime_gamedll_functions;
plugin_info_t Plugin_info;

int BotAdd(int count) { return count > 0 ? count : 0; }
void FakeClientCommand(edict_t *, const char *, const char *, const char *) {}

int WaypointFindNearest(const Vector &, const Vector &, edict_t *,
                        float, qboolean)
{
   return num_waypoints > 0 ? 0 : -1;
}

int WaypointFindRandomGoal(int *out_indexes, int max_indexes, edict_t *,
                           int, int, int *)
{
   if (!out_indexes || max_indexes < 1 || num_waypoints < 1) return 0;
   out_indexes[0] = 0;
   return 1;
}

int XaibotFallback_TryStrategy(bot_t *, xaibot_strategy_category_t, int)
{
   return 0;
}

int XaibotFallback_TryTrigger(bot_t *, xaibot_fallback_event_t, int)
{
   return 0;
}

void XaibotFallback_OnBotThink(bot_t *) {}
void XaibotFallback_SetPenalty(bot_t *, int) {}
void XaibotFallback_ClearPenalty(bot_t *) {}
int XaibotFallback_GetPenaltySeconds(bot_t *) { return 0; }

int XaibotGroq_PollResponse(char *response, int response_size)
{
   if (response && response_size > 0) response[0] = '\0';
   return 0;
}

int XaiGoldsrcMenu_IsActive(edict_t *) { return 0; }
