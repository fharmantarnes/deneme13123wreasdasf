#ifndef XAIBOT_LANGUAGE_H
#define XAIBOT_LANGUAGE_H

#ifdef __cplusplus
extern "C" {
#endif

void XaibotLanguage_Init(const char *language_code);
const char *XaibotLanguage_Get(const char *key);
const char *XaibotLanguage_GetCurrentCode(void);

#ifdef __cplusplus
}
#endif

#endif
