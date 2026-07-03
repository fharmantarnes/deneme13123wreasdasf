#include "xaibot_config.h"
#include "xaibot_groq_key.h"
#include "../xai_groq_bridge/xai_groq_bridge.h"

#include <string.h>

#if defined(_WIN32)
# define XAI_GROQ_EXPORT extern "C" __declspec(dllexport)
#else
# define XAI_GROQ_EXPORT extern "C" __attribute__((visibility("default")))
#endif

static int g_bridge_player_id;

static int bridge_submit(int player_id, const char *prompt)
{
   if (player_id < 1 || player_id > 32 || !prompt || !prompt[0] ||
       strlen(prompt) > 1200 ||
       !XaibotConfig_GetBool("groq_real_http_enabled", 0) ||
       XaibotGroq_HttpBusy())
      return 0;
   if (!XaibotGroq_QueuePrompt(prompt))
      return 0;
   g_bridge_player_id = player_id;
   return 1;
}

static int bridge_poll(char *buffer, int length, int *player_id)
{
   int result;
   if (!buffer || length <= 0 || !player_id)
      return -1;
   buffer[0] = '\0';
   *player_id = 0;
   result = XaibotGroq_PollResponse(buffer, length);
   if (result != 0)
   {
      *player_id = g_bridge_player_id;
      g_bridge_player_id = 0;
   }
   return result;
}

static int bridge_busy(void)
{
   return XaibotGroq_HttpBusy();
}

static const xai_groq_bridge_v1 g_bridge = {
   XAI_GROQ_BRIDGE_ABI_V1,
   (uint32_t)sizeof(xai_groq_bridge_v1),
   bridge_submit,
   bridge_poll,
   bridge_busy
};

XAI_GROQ_EXPORT const xai_groq_bridge_v1 *
XAI_GroqBridge_Query(uint32_t requested_abi)
{
   return requested_abi == XAI_GROQ_BRIDGE_ABI_V1 ? &g_bridge : 0;
}
