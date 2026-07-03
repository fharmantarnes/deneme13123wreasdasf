#include <stdlib.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "xaibot_emotion.h"
#include "xaibot_config.h"
#include "xaibot_language.h"
#include "util.h"

static xaibot_emotion_t g_emotion[32];

void XaibotEmotion_Init(void)
{
   int i;
   for (i = 0; i < 32; ++i) g_emotion[i] = XAIBOT_EMOTION_CALM;
}

void XaibotEmotion_Update(bot_t *pBot, float health_ratio, int enemy_visible)
{
   int idx;
   if (!XaibotConfig_EmotionEnabled()) return;
   idx = pBot && pBot->pEdict ? UTIL_GetBotIndex(pBot->pEdict) : -1;
   if (idx < 0 || idx >= 32) return;

   if (health_ratio < 0.25f) g_emotion[idx] = XAIBOT_EMOTION_COWARDLY;
   else if (enemy_visible && health_ratio < 0.55f) g_emotion[idx] = XAIBOT_EMOTION_TENSE;
   else if (enemy_visible && health_ratio >= 0.8f) g_emotion[idx] = XAIBOT_EMOTION_ANGRY;
   else if (enemy_visible) g_emotion[idx] = XAIBOT_EMOTION_SURPRISED;
   else g_emotion[idx] = XAIBOT_EMOTION_CALM;
}

xaibot_emotion_t XaibotEmotion_GetCurrent(bot_t *pBot)
{
   int idx = pBot && pBot->pEdict ? UTIL_GetBotIndex(pBot->pEdict) : -1;
   if (idx < 0 || idx >= 32) return XAIBOT_EMOTION_CALM;
   return g_emotion[idx];
}

const char *XaibotEmotion_GetName(xaibot_emotion_t emotion)
{
   switch (emotion)
   {
      case XAIBOT_EMOTION_SURPRISED: return "Surprised";
      case XAIBOT_EMOTION_ANGRY: return "Angry";
      case XAIBOT_EMOTION_TENSE: return "Tense";
      case XAIBOT_EMOTION_PLAYFUL: return "Playful";
      case XAIBOT_EMOTION_DRAMATIC: return "Dramatic";
      case XAIBOT_EMOTION_COWARDLY: return "Cowardly";
      default: return "Calm";
   }
}

const char *XaibotEmotion_GetLocalizedName(xaibot_emotion_t emotion)
{
   switch (emotion)
   {
      case XAIBOT_EMOTION_SURPRISED: return XaibotLanguage_Get("atmosphere.chaotic");
      case XAIBOT_EMOTION_ANGRY: return XaibotLanguage_Get("atmosphere.toxic");
      case XAIBOT_EMOTION_TENSE: return XaibotLanguage_Get("atmosphere.tactical_radio");
      case XAIBOT_EMOTION_PLAYFUL: return XaibotLanguage_Get("atmosphere.funny");
      case XAIBOT_EMOTION_DRAMATIC: return XaibotLanguage_Get("atmosphere.cinematic");
      case XAIBOT_EMOTION_COWARDLY: return XaibotLanguage_Get("atmosphere.comeback");
      default: return XaibotLanguage_Get("atmosphere.normal");
   }
}
