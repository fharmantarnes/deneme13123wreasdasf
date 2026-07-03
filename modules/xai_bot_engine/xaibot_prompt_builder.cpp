#include <stdio.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "safe_snprintf.h"
#include "xaibot_prompt_builder.h"
#include "xaibot_config.h"
#include "xaibot_language.h"
#include "xaibot_personality.h"
#include "xaibot_emotion.h"
#include "xaibot_atmosphere.h"

static char g_buffer[2048];
extern qboolean is_team_play;

void XaibotPromptBuilder_Init(void)
{
   g_buffer[0] = '\0';
}

const char *XaibotPromptBuilder_Build(bot_t *pBot, const char *context, int max_len)
{
   const char *profile = XaibotConfig_GameplayProfile();
   const char *language = XaibotConfig_GetLanguage();
   xaibot_personality_t personality = XaibotPersonality_GetForBot(pBot);
   xaibot_emotion_t emotion = XaibotEmotion_GetCurrent(pBot);
   xaibot_atmosphere_t atmosphere = XaibotAtmos_GetMood();

   g_buffer[0] = '\0';
   safevoid_snprintf(
      g_buffer, sizeof(g_buffer),
      "XAI game chat; language=%s; profile=%s; personality=%s; "
      "emotion=%s; atmosphere=%s; team_mode=%s; strategy_context=%s",
      XaibotConfig_GetBool("groq_language_context_enabled", 1) ?
         (language ? language : "tr") : "disabled",
      profile ? profile : "normal",
      XaibotConfig_GetBool("groq_personality_enabled", 1) ?
         XaibotPersonality_GetLocalizedName(personality) : "disabled",
      XaibotConfig_GetBool("groq_personality_enabled", 1) ?
         XaibotEmotion_GetLocalizedName(emotion) : "disabled",
      XaibotConfig_GetBool("groq_personality_enabled", 1) ?
         XaibotAtmos_GetLocalizedName(atmosphere) : "disabled",
      XaibotConfig_GetBool("groq_team_context_enabled", 1) ?
         (is_team_play ? "team" : "free-for-all") : "disabled",
      XaibotConfig_GetBool("groq_strategy_context_enabled", 1) ?
         (context ? context : "none") : "disabled");

   if (max_len > 0 && (int)strlen(g_buffer) > max_len)
      g_buffer[max_len] = '\0';

   return g_buffer;
}
