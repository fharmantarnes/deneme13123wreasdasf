#ifndef XAI_SYSTEM_BOT_BRIDGE_H
#define XAI_SYSTEM_BOT_BRIDGE_H

#include <stdint.h>

#define XAI_BOT_BRIDGE_ABI_V1 1U

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xai_bot_bridge_v1
{
   uint32_t abi_version;
   uint32_t struct_size;
   int (*bot_add)(int count);
   int (*bot_remove)(int player_id);
   int (*bot_count)(void);
   uint32_t (*bot_get_account)(int player_id);
   int (*bot_set_goal)(int player_id, int goal);
   int (*bot_set_bg_team)(int player_id, int team);
   int (*bot_get_stats)(int player_id, char *buffer, int length);
   int (*bot_force_login)(int player_id);
   int (*bot_shop_tick)(int player_id);
   int (*bot_get_coin)(int player_id);
   int (*bot_credit_coin)(int player_id, int amount);
   int (*bot_spend_coin)(int player_id, int amount);
   int (*config_reload)(void);
} xai_bot_bridge_v1;

typedef const xai_bot_bridge_v1 *(*xai_bot_bridge_query_fn)(
   uint32_t requested_abi);

const xai_bot_bridge_v1 *XAI_BotBridge_Query(uint32_t requested_abi);

#ifdef __cplusplus
}
#endif

#endif
