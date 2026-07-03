#include <stdio.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "xaibot_banter.h"
#include "xaibot_config.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_language.h"

void XaibotBanter_Init(void)
{
}

void XaibotBanter_Trigger(bot_t *pBot, xaibot_banter_t type)
{
   if (!XaibotConfig_BotBanterEnabled()) return;
   if (!XaibotConfig_AiChatEnabled()) return;
   if (type == XAIBOT_BANTER_RIVAL || type == XAIBOT_BANTER_TAUNT || type == XAIBOT_BANTER_MOCK)
      XaibotFallback_Trigger(pBot, XAIBOT_FALLBACK_EVENT_BANTER);
}

int XaibotBanter_IsEnabled(void)
{
   return XaibotConfig_BotBanterEnabled() && XaibotConfig_AiChatEnabled();
}
