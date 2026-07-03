#ifndef XAIBOT_RUNTIME_H
#define XAIBOT_RUNTIME_H

#ifdef __cplusplus
extern "C" {
#endif

enum
{
   XAI_COMMAND_SERVER_CONSOLE = 0,
   XAI_COMMAND_CLIENT_CONSOLE = 1,
   XAI_COMMAND_CHAT = 2,
   XAI_COMMAND_TEAM_CHAT = 3,
   XAI_COMMAND_MENU = 4,
   XAI_COMMAND_BIND = 5,
   XAI_COMMAND_LISTEN_SERVER_CONSOLE = 6
};

typedef struct
{
   edict_t *player;
   unsigned int account_id;
   unsigned long long session_id;
   int role_level;
   int role_id;
   int human_admin;
   int trusted_console;
   int is_human;
   int is_bot;
   int source;
   char role[16];
   char language[4];
   char team[32];
} xai_command_context_t;

void XaibotRuntime_Init(void);
void XaibotRuntime_LoadMapOverrides(void);
void XaibotRuntime_StartFrame(void);
void XaibotRuntime_BotThink(bot_t *bot, float moved_distance);
void XaibotRuntime_PlayerPreThink(edict_t *player);
void XaibotRuntime_PlayerPostThink(edict_t *player);
void XaibotRuntime_ClientDisconnect(edict_t *player);
void XaibotRuntime_EnterpriseTick(void);
void XaibotRuntime_EnterpriseConnect(edict_t *player);
void XaibotRuntime_SetConnectionAddress(edict_t *player,
                                        const char *address);
void XaibotRuntime_EnterprisePlayerThink(edict_t *player);
void XaibotRuntime_EnterpriseDisconnect(edict_t *player);
void XaibotRuntime_EnterpriseOnDeath(int killer_index, int victim_index);
void XaibotRuntime_EnterpriseHazardReward(edict_t *activator);
int XaibotRuntime_EnterpriseCommand(edict_t *player, int argc,
                                    const char **argv);
int XaibotRuntime_ResolveCommandContext(
   edict_t *player, int source, xai_command_context_t *context);
int XaibotRuntime_AllowClientTraffic(edict_t *player, int chat);
void XaibotRuntime_OnPlayerSpawn(edict_t *player);
void XaibotRuntime_OnClientCommandStart(edict_t *player,
                                        unsigned short buttons);
int XaibotRuntime_SpawnShieldActive(edict_t *player);
int XaibotRuntime_SpawnShieldRemaining(edict_t *player);
int XaibotRuntime_BlockHazardTouch(edict_t *hazard, edict_t *player);
int XaibotRuntime_AreFriendly(edict_t *left, edict_t *right,
                              int *authoritative);
void XaibotRuntime_SetGroqRequester(edict_t *player);
const char *XaibotRuntime_GroqLastResult(void);
int XaibotRuntime_CanonicalizeName(const char *input,
                                   char *output, int output_size);
int XaibotRuntime_AccountFilenameValid(const char *filename);
int XaibotRuntime_CoinApply(unsigned long long current,
                            long long delta,
                            unsigned long long *result);
unsigned int XaibotRuntime_StateWriteCount(void);
int XaibotRuntime_ActiveEventCount(void);
unsigned int XaibotRuntime_GetAccountId(edict_t *player);
int XaibotRuntime_SetBgTeam(edict_t *player, int team);
int XaibotRuntime_BgActive(void);
int XaibotRuntime_ForceBotLogin(edict_t *player);
int XaibotRuntime_BotShopTickNow(edict_t *player);
int XaibotRuntime_GetCoin(edict_t *player);
int XaibotRuntime_CreditCoin(edict_t *player, int amount);
int XaibotRuntime_SpendCoin(edict_t *player, int amount);
void XaibotRuntime_CorpseCleanupNow(void);
int XaibotRuntime_CorpseCleanupCount(void);
const char *XaibotRuntime_LastCorpseEvent(void);
void XaibotRuntime_OnDamage(int bot_index, const Vector &damage_origin);
void XaibotRuntime_OnEntityUse(edict_t *used, edict_t *activator);
void XaibotRuntime_OnDeath(int killer_index, int victim_index);

int XaibotRuntime_AdminSelect(int immediate);
void XaibotRuntime_AdminReset(void);
int XaibotRuntime_AdminSlot(void);
const char *XaibotRuntime_AdminName(void);
int XaibotRuntime_AdminEntityValid(void);
int XaibotRuntime_AdminSelectionSuspended(void);
int XaibotRuntime_AdminDuplicateCleanupCount(void);
int XaibotRuntime_AdminPenaltyCount(void);
const char *XaibotRuntime_AdminLastEvent(void);
int XaibotRuntime_SetPenalty(const char *bot_name, int minutes);
int XaibotRuntime_ClearPenalty(const char *bot_name);

int XaibotRuntime_SetDifficulty(const char *difficulty);
const char *XaibotRuntime_Difficulty(void);
int XaibotRuntime_TeamAction(const char *action, edict_t *requester);
int XaibotRuntime_AssignTeam(const char *target, const char *team);
int XaibotRuntime_BalanceTeams(void);
const char *XaibotRuntime_TeamDetectionReason(void);
int XaibotRuntime_UnknownTeamCount(void);

int XaibotRuntime_EnvironmentButtonCount(void);
int XaibotRuntime_EnvironmentLiftCount(void);
int XaibotRuntime_EnvironmentDoorCount(void);
int XaibotRuntime_EnvironmentTankCount(void);
int XaibotRuntime_EnvironmentTest(const char *kind);
int XaibotRuntime_HazardCount(void);
int XaibotRuntime_HazardActive(void);
const char *XaibotRuntime_HazardMode(void);
const char *XaibotRuntime_HazardPhase(void);
int XaibotRuntime_HazardSecondsRemaining(void);
void XaibotRuntime_HazardTest(void);
void XaibotRuntime_HazardClear(void);
int XaibotRuntime_SafeWaypointCount(void);
int XaibotRuntime_HazardCreditCount(void);
const char *XaibotRuntime_HazardActivatorName(void);
const char *XaibotRuntime_TargetReason(int slot);
int XaibotRuntime_TargetVisible(int slot);

int XaibotRuntime_GiveWeapon(const char *target, const char *weapon);
const char *XaibotRuntime_NormalizeWeapon(const char *weapon);
int XaibotRuntime_LastGrantRequested(void);
int XaibotRuntime_LastGrantSucceeded(void);
int XaibotRuntime_LastGrantSwitched(void);
int XaibotRuntime_LastGrantErrors(void);
void XaibotRuntime_PrintInventory(const char *target);
void XaibotRuntime_RecordGaussTactic(const char *tactic);
const char *XaibotRuntime_LastGaussTactic(void);
int XaibotRuntime_RefreshSkins(void);
int XaibotRuntime_RefreshNameTags(void);
int XaibotRuntime_SkinCount(void);
int XaibotRuntime_SectorAssignmentCount(void);
int XaibotRuntime_OvercrowdedSectorCount(void);
const char *XaibotRuntime_LastUseEvent(void);
int XaibotRuntime_InstallAudit(void);
const char *XaibotRuntime_InstallDllPath(void);
const char *XaibotRuntime_InstallAuditDetail(void);
int XaibotRuntime_LegacyDirectoryPresent(void);
int XaibotRuntime_LegacyConfigPresent(void);
int XaibotRuntime_LegacyLogoPresent(void);
int XaibotRuntime_LegacyPluginReference(void);

#ifdef __cplusplus
}
#endif

#endif
