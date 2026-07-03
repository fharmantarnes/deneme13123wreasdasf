#ifndef XAIBOT_PROMPT_BUILDER_H
#define XAIBOT_PROMPT_BUILDER_H

#ifdef __cplusplus
extern "C" {
#endif


void XaibotPromptBuilder_Init(void);
const char *XaibotPromptBuilder_Build(bot_t *pBot, const char *context, int max_len);

#ifdef __cplusplus
}
#endif

#endif
