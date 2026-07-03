#ifndef XAIBOT_BANTER_H
#define XAIBOT_BANTER_H

#ifdef __cplusplus
extern "C" {
#endif


typedef enum {
   XAIBOT_BANTER_NONE = 0,
   XAIBOT_BANTER_RIVAL,
   XAIBOT_BANTER_TEAMMATE,
   XAIBOT_BANTER_TAUNT,
   XAIBOT_BANTER_MOCK,
   XAIBOT_BANTER_CINEMATIC,
   XAIBOT_BANTER_TACTICAL,
   XAIBOT_BANTER_COUNT
} xaibot_banter_t;

void XaibotBanter_Init(void);
void XaibotBanter_Trigger(bot_t *pBot, xaibot_banter_t type);
int XaibotBanter_IsEnabled(void);

#ifdef __cplusplus
}
#endif

#endif
