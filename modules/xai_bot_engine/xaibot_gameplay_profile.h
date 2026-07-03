#ifndef XAIBOT_GAMEPLAY_PROFILE_H
#define XAIBOT_GAMEPLAY_PROFILE_H

#ifdef __cplusplus
extern "C" {
#endif

void XaibotGameplay_Init(void);
const char *XaibotGameplayProfile_GetName(const char *profile);
const char *XaibotGameplayProfile_GetLocalizedName(const char *profile);
int XaibotGameplayProfile_IsEnabled(const char *profile, const char *feature);

#ifdef __cplusplus
}
#endif

#endif
