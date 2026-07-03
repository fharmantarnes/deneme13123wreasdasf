#ifndef XAI_SYSTEM_GROQ_BRIDGE_H
#define XAI_SYSTEM_GROQ_BRIDGE_H

#include <stdint.h>

#define XAI_GROQ_BRIDGE_ABI_V1 1U

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xai_groq_bridge_v1
{
   uint32_t abi_version;
   uint32_t struct_size;
   int (*submit)(int player_id, const char *prompt);
   int (*poll)(char *buffer, int length, int *player_id);
   int (*busy)(void);
} xai_groq_bridge_v1;

typedef const xai_groq_bridge_v1 *(*xai_groq_bridge_query_fn)(
   uint32_t requested_abi);

const xai_groq_bridge_v1 *XAI_GroqBridge_Query(uint32_t requested_abi);

#ifdef __cplusplus
}
#endif

#endif

