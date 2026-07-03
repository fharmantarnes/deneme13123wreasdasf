#ifndef XAIBOT_EMOTION_H
#define XAIBOT_EMOTION_H

#ifdef __cplusplus
extern "C" {
#endif


typedef enum {
   XAIBOT_EMOTION_CALM = 0,
   XAIBOT_EMOTION_SURPRISED,
   XAIBOT_EMOTION_ANGRY,
   XAIBOT_EMOTION_TENSE,
   XAIBOT_EMOTION_PLAYFUL,
   XAIBOT_EMOTION_DRAMATIC,
   XAIBOT_EMOTION_COWARDLY,
   XAIBOT_EMOTION_COUNT
} xaibot_emotion_t;

void XaibotEmotion_Init(void);
void XaibotEmotion_Update(bot_t *pBot, float health_ratio, int enemy_visible);
xaibot_emotion_t XaibotEmotion_GetCurrent(bot_t *pBot);
const char *XaibotEmotion_GetName(xaibot_emotion_t emotion);
const char *XaibotEmotion_GetLocalizedName(xaibot_emotion_t emotion);

#ifdef __cplusplus
}
#endif

#endif
