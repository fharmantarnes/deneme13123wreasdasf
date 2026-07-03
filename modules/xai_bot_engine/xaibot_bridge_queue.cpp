#include <stdio.h>
#include <string.h>

#include "safe_snprintf.h"
#include "xaibot_bridge_queue.h"

#define XAIBOT_BRIDGE_QUEUE_SIZE 16
#define XAIBOT_BRIDGE_PAYLOAD_SIZE 1280

static char g_queue[XAIBOT_BRIDGE_QUEUE_SIZE][XAIBOT_BRIDGE_PAYLOAD_SIZE];
static int g_count = 0;

void XaibotBridge_Init(void)
{
   int i;
   for (i = 0; i < XAIBOT_BRIDGE_QUEUE_SIZE; ++i) g_queue[i][0] = '\0';
   g_count = 0;
}

void XaibotBridge_Push(const char *payload)
{
   if (!payload || !payload[0]) return;
   if (g_count < XAIBOT_BRIDGE_QUEUE_SIZE)
   {
      safe_strcopy(g_queue[g_count], sizeof(g_queue[g_count]), payload);
      ++g_count;
   }
}

void XaibotBridge_Clear(void)
{
   g_count = 0;
}

int XaibotBridge_GetQueueCount(void)
{
   return g_count;
}

const char *XaibotBridge_Peek(void)
{
   return g_count > 0 ? g_queue[0] : "";
}
