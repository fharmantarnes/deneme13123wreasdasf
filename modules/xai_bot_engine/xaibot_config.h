#ifndef XAIBOT_CONFIG_H
#define XAIBOT_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

void XaibotConfig_Init(void);
void XaibotConfig_Reload(void);
int XaibotConfig_LastReloadSucceeded(void);
int XaibotConfig_LastErrorLine(void);
const char *XaibotConfig_LastErrorKey(void);
const char *XaibotConfig_LastErrorReason(void);
void XaibotConfig_Save(void);
int XaibotConfig_LastSaveSucceeded(void);

int XaibotConfig_IsEnabled(void);
const char *XaibotConfig_GetLanguage(void);

int XaibotConfig_GetBool(const char *key, int def_value);
int XaibotConfig_GetInt(const char *key, int def_value);
float XaibotConfig_GetFloat(const char *key, float def_value);
const char *XaibotConfig_GetString(const char *key, const char *def_value);

void XaibotConfig_SetBool(const char *key, int value);
void XaibotConfig_SetInt(const char *key, int value);
void XaibotConfig_SetFloat(const char *key, float value);
void XaibotConfig_SetString(const char *key, const char *value);

int XaibotConfig_GroqEnabled(void);
int XaibotConfig_BotBanterEnabled(void);
int XaibotConfig_PersonalityEnabled(void);
int XaibotConfig_EmotionEnabled(void);
int XaibotConfig_AtmosphereEnabled(void);
int XaibotConfig_DynamicDifficultyEnabled(void);
int XaibotConfig_AutoSpawnEnabled(void);
int XaibotConfig_LegacyCfgBotSpawnAllowed(void);
int XaibotConfig_GetStartupSpawnBlockedCount(void);
void XaibotConfig_SetStartupSpawnBlockedCount(int count);
void XaibotConfig_SetStartupSpawnDecision(const char *decision);
const char *XaibotConfig_GetStartupSpawnDecision(void);
const char *XaibotConfig_GetConfigPath(void);
int XaibotConfig_GlobalChatCooldown(void);
int XaibotConfig_PerBotChatCooldown(void);
int XaibotConfig_MaxMessagesPerMinute(void);
int XaibotConfig_GlobalChatCooldownSeconds(void);
int XaibotConfig_PerBotChatCooldownSeconds(void);
int XaibotConfig_CategoryChatCooldownSeconds(void);
int XaibotConfig_MaxRecentChatLines(void);
const char *XaibotConfig_GameplayProfile(void);
const char *XaibotConfig_GroqKeyPath(void);
int XaibotConfig_MenuEnabled(void);
int XaibotConfig_Debug(void);
int XaibotConfig_LocalFallbackEnabled(void);
int XaibotConfig_AiChatEnabled(void);
int XaibotConfig_EmergencyMute(void);
int XaibotConfig_PlayerChatResponseEnabled(void);
int XaibotConfig_MapLocationCommentsEnabled(void);
int XaibotConfig_MenuHintEnabled(void);
int XaibotConfig_GroqBridgeEnabled(void);
int XaibotConfig_RespondToKills(void);
int XaibotConfig_RespondToDeaths(void);
int XaibotConfig_RespondToLowHealth(void);
int XaibotConfig_IdleChatterEnabled(void);
int XaibotConfig_PersonalityIntensityEnabled(void);
float XaibotConfig_PersonalityIntensity(void);
float XaibotConfig_AtmosphereIntensity(void);
float XaibotConfig_EmotionMemoryDuration(void);
float XaibotConfig_AggressionModifier(void);
float XaibotConfig_ReactionModifier(void);
float XaibotConfig_DodgeFrequency(void);
int XaibotConfig_RetreatHealthThreshold(void);
int XaibotConfig_WeaponIntelligenceEnabled(void);
int XaibotConfig_StuckRecoveryEnabled(void);
int XaibotConfig_DuplicateSuppressionEnabled(void);
void XaibotConfig_SetLegacyCfgBotSpawnAllowed(int allowed);

#ifdef __cplusplus
}
#endif

#endif
