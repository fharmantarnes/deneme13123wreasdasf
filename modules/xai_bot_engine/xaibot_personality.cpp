#include <stdlib.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "xaibot_personality.h"
#include "xaibot_language.h"
#include "util.h"

static xaibot_personality_t g_bot_personality[32];

static const char *g_personality_names[XAIBOT_PERSONALITY_COUNT] = {
   "Toxic Rager",
   "Chill Veteran",
   "Silent Pro",
   "Confused Noob",
   "Funny Troll",
   "Coward Survivor",
   "Tryhard Competitive",
   "Friendly Helper",
   "Sarcastic Bot",
   "Roleplay Soldier",
   "Chaotic Wildcard",
   "Dramatic Cinematic Bot"
};

void XaibotPersonality_Init(void)
{
   int i;
   for (i = 0; i < 32; ++i)
      g_bot_personality[i] = (xaibot_personality_t)(i % XAIBOT_PERSONALITY_COUNT);
}

static int get_bot_index(bot_t *pBot)
{
   int idx;
   if (!pBot || !pBot->pEdict) return -1;
   idx = UTIL_GetBotIndex(pBot->pEdict);
   if (idx < 0 || idx >= 32) return -1;
   return idx;
}

void XaibotPersonality_RerollAll(void)
{
   int i;
   for (i = 0; i < 32; ++i)
      g_bot_personality[i] = (xaibot_personality_t)RANDOM_LONG2(0, XAIBOT_PERSONALITY_COUNT - 1);
}

xaibot_personality_t XaibotPersonality_GetForBot(bot_t *pBot)
{
   int idx = get_bot_index(pBot);
   if (idx < 0) return XAIBOT_PERSONALITY_CHILL_VETERAN;
   return g_bot_personality[idx];
}

const char *XaibotPersonality_GetName(xaibot_personality_t p)
{
   if (p < 0 || p >= XAIBOT_PERSONALITY_COUNT) return "Unknown";
   return g_personality_names[p];
}

const char *XaibotPersonality_GetLocalizedName(xaibot_personality_t p)
{
   if (p < 0 || p >= XAIBOT_PERSONALITY_COUNT) return XaibotLanguage_Get("personality.confused_noob");
   switch (p)
   {
      case XAIBOT_PERSONALITY_TOXIC_RAGER: return XaibotLanguage_Get("personality.toxic_rager");
      case XAIBOT_PERSONALITY_CHILL_VETERAN: return XaibotLanguage_Get("personality.chill_veteran");
      case XAIBOT_PERSONALITY_SILENT_PRO: return XaibotLanguage_Get("personality.silent_pro");
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return XaibotLanguage_Get("personality.confused_noob");
      case XAIBOT_PERSONALITY_FUNNY_TROLL: return XaibotLanguage_Get("personality.funny_troll");
      case XAIBOT_PERSONALITY_COWARD_SURVIVOR: return XaibotLanguage_Get("personality.coward_survivor");
      case XAIBOT_PERSONALITY_TRYHARD: return XaibotLanguage_Get("personality.tryhard");
      case XAIBOT_PERSONALITY_FRIENDLY_HELPER: return XaibotLanguage_Get("personality.friendly_helper");
      case XAIBOT_PERSONALITY_SARCASTIC: return XaibotLanguage_Get("personality.sarcastic");
      case XAIBOT_PERSONALITY_ROLEPLAY_SOLDIER: return XaibotLanguage_Get("personality.roleplay_soldier");
      case XAIBOT_PERSONALITY_CHAOTIC_WILDCARD: return XaibotLanguage_Get("personality.chaotic_wildcard");
      case XAIBOT_PERSONALITY_DRAMATIC_CINEMATIC: return XaibotLanguage_Get("personality.dramatic_cinematic");
      default: return XaibotLanguage_Get("personality.chill_veteran");
   }
}

float XaibotPersonality_GetChatFrequencyModifier(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_TOXIC_RAGER: return 1.4f;
      case XAIBOT_PERSONALITY_CHILL_VETERAN: return 0.6f;
      case XAIBOT_PERSONALITY_SILENT_PRO: return 0.3f;
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return 1.6f;
      case XAIBOT_PERSONALITY_FUNNY_TROLL: return 1.3f;
      case XAIBOT_PERSONALITY_COWARD_SURVIVOR: return 0.8f;
      case XAIBOT_PERSONALITY_TRYHARD: return 1.0f;
      default: return 1.0f;
   }
}

float XaibotPersonality_GetTauntModifier(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_TOXIC_RAGER: return 1.5f;
      case XAIBOT_PERSONALITY_SILENT_PRO: return 0.3f;
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return 1.2f;
      case XAIBOT_PERSONALITY_FUNNY_TROLL: return 1.4f;
      default: return 1.0f;
   }
}

float XaibotPersonality_GetPanicModifier(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_COWARD_SURVIVOR: return 1.4f;
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return 1.2f;
      case XAIBOT_PERSONALITY_DRAMATIC_CINEMATIC: return 0.8f;
      default: return 1.0f;
   }
}

float XaibotPersonality_GetConfidenceModifier(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_SILENT_PRO: return 1.2f;
      case XAIBOT_PERSONALITY_TRYHARD: return 1.1f;
      case XAIBOT_PERSONALITY_COWARD_SURVIVOR: return 0.7f;
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return 0.6f;
      default: return 1.0f;
   }
}

float XaibotPersonality_GetAggressionPreference(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_TOXIC_RAGER: return 1.3f;
      case XAIBOT_PERSONALITY_TRYHARD: return 1.2f;
      case XAIBOT_PERSONALITY_CHAOTIC_WILDCARD: return 1.4f;
      default: return 1.0f;
   }
}

float XaibotPersonality_GetMistakeChance(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return 0.35f;
      case XAIBOT_PERSONALITY_FUNNY_TROLL: return 0.2f;
      case XAIBOT_PERSONALITY_COWARD_SURVIVOR: return 0.15f;
      default: return 0.08f;
   }
}

const char *XaibotPersonality_GetFallbackCategory(xaibot_personality_t p)
{
   switch (p)
   {
      case XAIBOT_PERSONALITY_TOXIC_RAGER: return "toxic";
      case XAIBOT_PERSONALITY_FUNNY_TROLL: return "funny";
      case XAIBOT_PERSONALITY_CONFUSED_NOOB: return "confused";
      case XAIBOT_PERSONALITY_COWARD_SURVIVOR: return "coward";
      case XAIBOT_PERSONALITY_DRAMATIC_CINEMATIC: return "cinematic";
      default: return "normal";
   }
}
