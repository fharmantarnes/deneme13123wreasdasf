#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <meta_api.h>
#include <entity_state.h>
#include <pm_defs.h>

#include "bot.h"
#include "bot_func.h"
#include "xaibot_bridge_queue.h"
#include "xaibot_config.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_groq_key.h"
#include "xaibot_menu.h"
#include "xaibot_runtime.h"
#include "xaibot_startup.h"
#include "xai_core_utils.h"
#include "xai_goldsrc_menu.h"
#include "test_common.h"

bot_t bots[32];
globalvars_t mock_globals;
globalvars_t *gpGlobals = &mock_globals;
qboolean is_team_play = FALSE;
enginefuncs_t g_engfuncs;
int num_waypoints = 0;
BOOL wp_matrix_initialized = FALSE;
int number_names = 0;

static edict_t test_edicts[32];
static int mock_bot_add_count;
static int mock_bot_kick_count;
static char mock_output[8192];

void UTIL_ConsolePrintf(const char *fmt, ...)
{
   size_t used = strlen(mock_output);
   va_list ap;
   va_start(ap, fmt);
   vsnprintf(mock_output + used, sizeof(mock_output) - used, fmt, ap);
   va_end(ap);
}

int BotAdd(int count)
{
   mock_bot_add_count += count;
   return count;
}

int BotPendingSpawnCount(void) { return 0; }
void BotClearSpawnQueue(void) {}
int BotReservedHumanSlots(void) { return 2; }
int BotCapacityWithReserve(void) { return 30; }
int UTIL_GetBotCount(void) { return 0; }
int UTIL_GetClientCount(void) { return mock_bot_add_count; }
int XaibotBridge_GetQueueCount(void) { return 0; }
const char *BotLastAddError(void) { return "none"; }
int WaypointUsingFallback(void) { return 0; }
const char *WaypointLastError(void) { return "none"; }

void UTIL_BuildFileName_N(char *filename, int size, const char *arg1,
                          const char *arg2)
{
   if (!filename || size <= 0)
      return;
   if (arg2 && *arg2)
      snprintf(filename, (size_t)size, "%s/%s", arg1 ? arg1 : "", arg2);
   else
      snprintf(filename, (size_t)size, "%s", arg1 ? arg1 : "");
}

char *UTIL_GetTeam(edict_t *, char *team, size_t length)
{
   if (team && length)
      team[0] = '\0';
   return team;
}

qboolean IsAlive(const edict_t *entity)
{
   return entity && !entity->free && entity->v.deadflag == DEAD_NO;
}

void BotCheckTeamplay(void) {}

int XaiCore_CommandPolicy(const char *, const char *,
                          int *permission, int *visible)
{
   if (permission) *permission = XAI_PERMISSION_PUBLIC;
   if (visible) *visible = 1;
   return 1;
}

int XaiGoldsrcMenu_Open(edict_t *, const char *, int, int, int) { return 1; }
int XaiGoldsrcMenu_MaxItemsPerPage(void) { return 7; }

void BotKick(bot_t &bot)
{
   ++mock_bot_kick_count;
   bot.is_used = FALSE;
}

extern "C" {
const char *XaibotConfig_GetLanguage(void) { return "tr"; }
const char *XaibotConfig_GameplayProfile(void) { return "normal"; }
const char *XaibotConfig_GetConfigPath(void) { return "addons/xai-system/configs/bot-engine.cfg"; }
int XaibotConfig_IsEnabled(void) { return 1; }
int XaibotConfig_MenuEnabled(void) { return 1; }
int XaibotConfig_LastErrorLine(void) { return 0; }
const char *XaibotConfig_LastErrorKey(void) { return ""; }
const char *XaibotConfig_LastErrorReason(void) { return "none"; }
int XaibotConfig_GroqEnabled(void) { return 0; }
int XaibotConfig_GroqBridgeEnabled(void) { return 0; }
int XaibotConfig_LocalFallbackEnabled(void) { return 1; }
int XaibotConfig_AiChatEnabled(void) { return 1; }
int XaibotConfig_WeaponIntelligenceEnabled(void) { return 1; }
int XaibotConfig_DynamicDifficultyEnabled(void) { return 0; }
int XaibotConfig_AutoSpawnEnabled(void) { return 0; }
int XaibotConfig_StuckRecoveryEnabled(void) { return 1; }
int XaibotConfig_PersonalityEnabled(void) { return 1; }
int XaibotConfig_Debug(void) { return 0; }
int XaibotConfig_PlayerChatResponseEnabled(void) { return 1; }
int XaibotConfig_BotBanterEnabled(void) { return 1; }
int XaibotConfig_MaxMessagesPerMinute(void) { return 10; }
int XaibotConfig_GetBool(const char *key, int def_value)
{
   if (key && !strcmp(key, "classic_chat_enabled"))
      return 0;
   return def_value;
}
int XaibotConfig_GetInt(const char *, int def_value) { return def_value; }
float XaibotConfig_GetFloat(const char *, float def_value) { return def_value; }
const char *XaibotConfig_GetString(const char *, const char *def_value) { return def_value; }
void XaibotConfig_Save(void) {}
int XaibotConfig_LastSaveSucceeded(void) { return 1; }
void XaibotConfig_Reload(void) {}
int XaibotConfig_LastReloadSucceeded(void) { return 1; }
void XaibotConfig_SetString(const char *, const char *) {}
void XaibotConfig_SetBool(const char *, int) {}
}

int XaibotFallback_IsEnabled(void) { return 1; }
int XaibotFallback_TryTrigger(bot_t *bot, xaibot_fallback_event_t, int)
{
   return bot && bot->pEdict;
}
int XaibotFallback_TryStrategy(bot_t *bot, xaibot_strategy_category_t, int)
{
   return bot && bot->pEdict;
}
int XaibotFallback_StrategyFromName(const char *name)
{
   return name && *name ? 0 : -1;
}
const char *XaibotFallback_StrategyName(int) { return "help-request"; }
int XaibotFallback_StrategyCategoryCount(void) { return 25; }
int XaibotFallback_StrategyVariantCount(int) { return 10; }

xaibot_groq_status_t XaibotGroq_GetStatus(void) { return XAIBOT_GROQ_MISSING; }
const char *XaibotGroq_KeyFormat(void) { return "bilinmiyor"; }
const char *XaibotGroq_Model(void) { return "llama-3.1-8b-instant"; }
const char *XaibotGroq_LastState(void) { return "kapali"; }
void XaibotGroq_Reload(void) {}
int XaibotGroq_Test(void) { return 0; }
int XaibotGroq_HttpBusy(void) { return 0; }
const char *XaibotGroq_Transport(void) { return "test"; }

int XaibotRuntime_AdminSelect(int) { return -1; }
void XaibotRuntime_AdminReset(void) {}
int XaibotRuntime_AdminSlot(void) { return -1; }
const char *XaibotRuntime_AdminName(void) { return ""; }
int XaibotRuntime_AdminEntityValid(void) { return 0; }
int XaibotRuntime_AdminSelectionSuspended(void) { return 0; }
int XaibotRuntime_AdminDuplicateCleanupCount(void) { return 0; }
int XaibotRuntime_AdminPenaltyCount(void) { return 0; }
const char *XaibotRuntime_AdminLastEvent(void) { return "test"; }
int XaibotRuntime_SetPenalty(const char *, int) { return 0; }
int XaibotRuntime_ClearPenalty(const char *) { return 0; }
int XaibotRuntime_SetDifficulty(const char *value)
{
   return value && (!strcmp(value, "easy") || !strcmp(value, "normal") ||
                    !strcmp(value, "hard") || !strcmp(value, "impossible"));
}
const char *XaibotRuntime_Difficulty(void) { return "normal"; }
int XaibotRuntime_TeamAction(const char *, edict_t *) { return 0; }
int XaibotRuntime_AssignTeam(const char *, const char *) { return 0; }
int XaibotRuntime_BalanceTeams(void) { return 0; }
const char *XaibotRuntime_TeamDetectionReason(void) { return "test"; }
int XaibotRuntime_UnknownTeamCount(void) { return 0; }
int XaibotRuntime_EnvironmentButtonCount(void) { return 0; }
int XaibotRuntime_EnvironmentLiftCount(void) { return 0; }
int XaibotRuntime_EnvironmentDoorCount(void) { return 0; }
int XaibotRuntime_EnvironmentTankCount(void) { return 0; }
int XaibotRuntime_EnvironmentTest(const char *) { return 0; }
int XaibotRuntime_HazardCount(void) { return 0; }
int XaibotRuntime_HazardActive(void) { return 0; }
const char *XaibotRuntime_HazardMode(void) { return "gozlenmedi"; }
const char *XaibotRuntime_HazardPhase(void) { return "inactive"; }
int XaibotRuntime_HazardSecondsRemaining(void) { return 0; }
void XaibotRuntime_HazardTest(void) {}
void XaibotRuntime_HazardClear(void) {}
int XaibotRuntime_SafeWaypointCount(void) { return 0; }
int XaibotRuntime_HazardCreditCount(void) { return 0; }
const char *XaibotRuntime_HazardActivatorName(void) { return "yok"; }
const char *XaibotRuntime_TargetReason(int) { return "test"; }
int XaibotRuntime_TargetVisible(int) { return 0; }
void XaibotRuntime_CorpseCleanupNow(void) {}
int XaibotRuntime_CorpseCleanupCount(void) { return 0; }
const char *XaibotRuntime_LastCorpseEvent(void) { return "yok"; }
int XaibotRuntime_GiveWeapon(const char *, const char *) { return -1; }
int XaibotRuntime_LastGrantRequested(void) { return 0; }
int XaibotRuntime_LastGrantSucceeded(void) { return 0; }
int XaibotRuntime_LastGrantSwitched(void) { return 0; }
int XaibotRuntime_LastGrantErrors(void) { return 0; }
void XaibotRuntime_PrintInventory(const char *) {}
const char *XaibotRuntime_LastGaussTactic(void) { return "test"; }
int XaibotRuntime_RefreshSkins(void) { return 0; }
int XaibotRuntime_RefreshNameTags(void) { return 0; }
int XaibotRuntime_SkinCount(void) { return 10; }
int XaibotRuntime_SectorAssignmentCount(void) { return 0; }
int XaibotRuntime_OvercrowdedSectorCount(void) { return 0; }
const char *XaibotRuntime_LastUseEvent(void) { return "test"; }
int XaibotRuntime_InstallAudit(void) { return 1; }
const char *XaibotRuntime_InstallDllPath(void)
{
   return "C:/Half-Life/valve/addons/xai-system/dlls/xai_system_metahook.dll";
}
const char *XaibotRuntime_InstallAuditDetail(void) { return "ok"; }
int XaibotRuntime_LegacyDirectoryPresent(void) { return 0; }
int XaibotRuntime_LegacyConfigPresent(void) { return 0; }
int XaibotRuntime_LegacyLogoPresent(void) { return 0; }
int XaibotRuntime_LegacyPluginReference(void) { return 0; }
unsigned int XaibotRuntime_StateWriteCount(void) { return 0; }
int XaibotRuntime_ActiveEventCount(void) { return 0; }
int XaibotRuntime_BgActive(void) { return 0; }
unsigned int XaibotRuntime_GetAccountId(edict_t *) { return 0; }

static xaibot_startup_state_t mock_startup_state;
const xaibot_startup_state_t *XaibotStartup_State(void)
{
   return &mock_startup_state;
}
const char *XaibotStartup_LogPath(void)
{
   return "addons/xai-system/xai_startup.log";
}
int XaibotStartup_RuntimeReady(void) { return 1; }
int XaibotStartup_RiskyFeaturesAllowed(void) { return 0; }
void XaibotStartup_ConfigLoadBegin(void) {}
void XaibotStartup_ConfigLoadEnd(int, int, int) {}

Vector VecBModelOrigin(edict_t *entity)
{
   return entity ? entity->v.origin : Vector(0, 0, 0);
}

static void reset_state(void)
{
   memset(bots, 0, sizeof(bots));
   memset(test_edicts, 0, sizeof(test_edicts));
   memset(mock_output, 0, sizeof(mock_output));
   mock_bot_add_count = 0;
   mock_bot_kick_count = 0;
   memset(&mock_globals, 0, sizeof(mock_globals));
   memset(&mock_startup_state, 0, sizeof(mock_startup_state));
   mock_startup_state.plugin_attached = 1;
   mock_startup_state.config_loaded = 1;
   mock_startup_state.map_active = 1;
   mock_startup_state.first_frame_seen = 1;
   mock_startup_state.runtime_initialized = 1;
   mock_startup_state.safe_mode = 1;
   mock_globals.maxClients = 32;
}

static void add_fake_bot(int index)
{
   bots[index].is_used = TRUE;
   bots[index].pEdict = &test_edicts[index];
   test_edicts[index].free = FALSE;
   test_edicts[index].v.flags = FL_FAKECLIENT;
}

static int test_add_validation(void)
{
   TEST("XAI bot add validates a positive numeric count");
   reset_state();
   XaibotMenu_Execute("xai_bot_add", "5", NULL);
   ASSERT_INT(mock_bot_add_count, 5);
   ASSERT_TRUE(strstr(mock_output, "Istenen: 5, eklenen: 5") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_bot_add", "5x", NULL);
   ASSERT_INT(mock_bot_add_count, 0);
   ASSERT_TRUE(strstr(mock_output, "Gecersiz bot sayisi") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_bot_add", NULL, NULL);
   ASSERT_INT(mock_bot_add_count, 0);
   ASSERT_TRUE(strstr(mock_output, "Gecersiz bot sayisi") != NULL);
   PASS();
   return 0;
}

static int test_kick_default_and_requested_count(void)
{
   TEST("XAI bot kick defaults to one and accepts a count");
   reset_state();
   add_fake_bot(0);
   add_fake_bot(1);
   add_fake_bot(2);
   XaibotMenu_Execute("xai_bot_kick", NULL, NULL);
   ASSERT_INT(mock_bot_kick_count, 1);
   ASSERT_TRUE(strstr(mock_output, "1 bot atildi.") != NULL);

   reset_state();
   add_fake_bot(0);
   add_fake_bot(1);
   add_fake_bot(2);
   XaibotMenu_Execute("xai_bot_kick", "3", NULL);
   ASSERT_INT(mock_bot_kick_count, 3);
   ASSERT_TRUE(strstr(mock_output, "3 bot atildi.") != NULL);
   PASS();
   return 0;
}

static int test_kick_overcount_and_human_safety(void)
{
   TEST("XAI bot kick clamps to live fake clients");
   reset_state();

   bots[0].is_used = TRUE;
   bots[0].pEdict = &test_edicts[0];
   test_edicts[0].free = FALSE;
   test_edicts[0].v.flags = 0;
   add_fake_bot(1);
   add_fake_bot(2);

   XaibotMenu_Execute("xai_bot_kick", "50", NULL);
   ASSERT_INT(mock_bot_kick_count, 2);
   ASSERT_INT(bots[0].is_used, TRUE);
   ASSERT_TRUE(strstr(mock_output, "2 bot atildi.") != NULL);
   PASS();
   return 0;
}

static int test_invalid_kick_and_extra_arguments(void)
{
   TEST("XAI bot commands reject malformed and extra arguments");
   reset_state();
   add_fake_bot(0);
   XaibotMenu_Execute("xai_bot_kick", "0", NULL);
   ASSERT_INT(mock_bot_kick_count, 0);
   ASSERT_TRUE(strstr(mock_output, "Gecersiz bot sayisi") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_bot_list", "status", NULL);
   ASSERT_TRUE(strstr(mock_output, "Fazla parametre kullanildi") != NULL);
   ASSERT_TRUE(strstr(mock_output, "xai bot liste") != NULL);
   PASS();
   return 0;
}

static int test_status_and_prefix_body(void)
{
   TEST("XAI status reports classic chat off without embedding a second prefix");
   reset_state();
   XaibotMenu_Execute("xai_status", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "Klasik sohbet: kapali") != NULL);
   ASSERT_TRUE(strstr(mock_output, "XAI: XAI:") == NULL);
   PASS();
   return 0;
}

static int test_chat_test_requires_bot(void)
{
   TEST("XAI local chat test reports no-bot guidance and emits with a bot");
   reset_state();
   XaibotMenu_Execute("xai_chat_test", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "Test icin once bot ekleyin") != NULL);

   reset_state();
   add_fake_bot(0);
   XaibotMenu_Execute("xai_chat_test", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "yerel mesaj gonderildi") != NULL);
   PASS();
   return 0;
}

static int test_advanced_status_regressions(void)
{
   TEST("XAI advanced status defaults remain safe and honest");
   reset_state();
   XaibotMenu_Execute("xai_camper_status", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "Camper: kapali") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_difficulty_status", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "Bot zorlugu: normal") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_groq_status", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "Anahtar: yok") != NULL);
   ASSERT_TRUE(strstr(mock_output, "gsk_") == NULL);

   reset_state();
   XaibotMenu_Execute("xai_weapon_mod_status", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "game-dll-gerekli") != NULL);
   ASSERT_TRUE(strstr(mock_output, "bot-only") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_install_audit", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output,
                      "XAI: Kurulum tek klasor XAI modunda.") != NULL);

   reset_state();
   XaibotMenu_Execute("xai_strategy_status", NULL, NULL);
   ASSERT_TRUE(strstr(mock_output, "kategori: 25") != NULL);
   ASSERT_TRUE(strstr(mock_output, "10 varyant") != NULL);
   PASS();
   return 0;
}

int main(void)
{
   int fail = 0;
   fail |= test_add_validation();
   fail |= test_kick_default_and_requested_count();
   fail |= test_kick_overcount_and_human_safety();
   fail |= test_invalid_kick_and_extra_arguments();
   fail |= test_status_and_prefix_body();
   fail |= test_chat_test_requires_bot();
   fail |= test_advanced_status_regressions();
   return fail;
}
