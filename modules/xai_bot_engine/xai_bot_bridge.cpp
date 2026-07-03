#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>
#include <entity_state.h>
#include <pm_defs.h>

#include "bot.h"
#include "bot_func.h"
#include "waypoint.h"
#include "xaibot_config.h"
#include "xaibot_runtime.h"
#include "xai_bot_bridge.h"

#include <stdio.h>
#include <string.h>

extern int num_waypoints;
extern globalvars_t *gpGlobals;

#if defined(_WIN32)
# define XAI_BRIDGE_EXPORT extern "C" __declspec(dllexport)
#else
# define XAI_BRIDGE_EXPORT extern "C" __attribute__((visibility("default")))
#endif

static bot_t *xai_bridge_find_bot(int player_id)
{
   int i;
   if (player_id <= 0 || !gpGlobals ||
       player_id > gpGlobals->maxClients)
      return NULL;
   for (i = 0; i < 32; ++i)
   {
      if (bots[i].is_used && bots[i].pEdict &&
          !bots[i].pEdict->free &&
          ENTINDEX(bots[i].pEdict) == player_id)
         return &bots[i];
   }
   return NULL;
}

static int xai_bridge_add(int count)
{
   if (count < 1 || count > 32)
      return 0;
   return BotAdd(count);
}

static int xai_bridge_remove(int player_id)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   if (!bot)
      return 0;
   BotKick(*bot);
   return 1;
}

static int xai_bridge_count(void)
{
   int i;
   int count = 0;
   for (i = 0; i < 32; ++i)
      if (bots[i].is_used && bots[i].pEdict &&
          !bots[i].pEdict->free)
         ++count;
   return count;
}

static uint32_t xai_bridge_get_account(int player_id)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_GetAccountId(bot->pEdict) : 0;
}

static int xai_bridge_set_goal(int player_id, int goal)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   if (!bot || goal < -1 || goal >= num_waypoints)
      return 0;
   bot->waypoint_goal = goal;
   bot->f_waypoint_goal_time = gpGlobals ? gpGlobals->time : 0.0f;
   return 1;
}

static int xai_bridge_set_bg_team(int player_id, int team)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_SetBgTeam(bot->pEdict, team) : 0;
}

static int xai_bridge_get_stats(int player_id, char *buffer, int length)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   int written;
   if (!buffer || length <= 0)
      return 0;
   buffer[0] = '\0';
   if (!bot)
      return 0;
   written = snprintf(
      buffer, (size_t)length,
      "id=%d;name=%s;skill=%d;goal=%d;account=%u",
      player_id, bot->name, bot->bot_skill + 1,
      bot->waypoint_goal,
      XaibotRuntime_GetAccountId(bot->pEdict));
   if (written < 0)
   {
      buffer[0] = '\0';
      return 0;
   }
   buffer[length - 1] = '\0';
   return (int)strlen(buffer);
}

static int xai_bridge_force_login(int player_id)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_ForceBotLogin(bot->pEdict) : 0;
}

static int xai_bridge_shop_tick(int player_id)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_BotShopTickNow(bot->pEdict) : 0;
}

static int xai_bridge_get_coin(int player_id)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_GetCoin(bot->pEdict) : 0;
}

static int xai_bridge_credit_coin(int player_id, int amount)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_CreditCoin(bot->pEdict, amount) : 0;
}

static int xai_bridge_spend_coin(int player_id, int amount)
{
   bot_t *bot = xai_bridge_find_bot(player_id);
   return bot ? XaibotRuntime_SpendCoin(bot->pEdict, amount) : 0;
}

static int xai_bridge_config_reload(void)
{
   XaibotConfig_Reload();
   return XaibotConfig_LastReloadSucceeded();
}

static const xai_bot_bridge_v1 g_xai_bot_bridge_v1 = {
   XAI_BOT_BRIDGE_ABI_V1,
   (uint32_t)sizeof(xai_bot_bridge_v1),
   xai_bridge_add,
   xai_bridge_remove,
   xai_bridge_count,
   xai_bridge_get_account,
   xai_bridge_set_goal,
   xai_bridge_set_bg_team,
   xai_bridge_get_stats,
   xai_bridge_force_login,
   xai_bridge_shop_tick,
   xai_bridge_get_coin,
   xai_bridge_credit_coin,
   xai_bridge_spend_coin,
   xai_bridge_config_reload
};

XAI_BRIDGE_EXPORT const xai_bot_bridge_v1 *
XAI_BotBridge_Query(uint32_t requested_abi)
{
   if (requested_abi != XAI_BOT_BRIDGE_ABI_V1)
      return NULL;
   return &g_xai_bot_bridge_v1;
}
