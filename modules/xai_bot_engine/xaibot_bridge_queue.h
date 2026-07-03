#ifndef XAIBOT_BRIDGE_QUEUE_H
#define XAIBOT_BRIDGE_QUEUE_H

#ifdef __cplusplus
extern "C" {
#endif

void XaibotBridge_Init(void);
void XaibotBridge_Push(const char *payload);
void XaibotBridge_Clear(void);
int XaibotBridge_GetQueueCount(void);
const char *XaibotBridge_Peek(void);

#ifdef __cplusplus
}
#endif

#endif
