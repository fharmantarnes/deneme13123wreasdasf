#include <string.h>

#include "xaibot_gameplay_profile.h"
#include "xaibot_language.h"
#include "xaibot_config.h"

void XaibotGameplay_Init(void)
{
   /* no-op init for now; keep the subsystem safe and idempotent */
}

const char *XaibotGameplayProfile_GetName(const char *profile)
{
   if (!profile || !profile[0]) profile = XaibotConfig_GameplayProfile();
   if (!stricmp(profile, "casual")) return XaibotLanguage_Get("profile.casual");
   if (!stricmp(profile, "skilled")) return XaibotLanguage_Get("profile.skilled");
   if (!stricmp(profile, "pro")) return XaibotLanguage_Get("profile.pro");
   if (!stricmp(profile, "chaotic")) return XaibotLanguage_Get("profile.chaotic");
   if (!stricmp(profile, "humanlike")) return XaibotLanguage_Get("profile.humanlike");
   if (!stricmp(profile, "classic_legacy")) return XaibotLanguage_Get("profile.classic_legacy");
   if (!stricmp(profile, "classic_akimbot")) return XaibotLanguage_Get("profile.classic_akimbot");
   return XaibotLanguage_Get("profile.normal");
}

const char *XaibotGameplayProfile_GetLocalizedName(const char *profile)
{
   return XaibotGameplayProfile_GetName(profile);
}

int XaibotGameplayProfile_IsEnabled(const char *profile, const char *feature)
{
   if (!profile || !profile[0]) profile = XaibotConfig_GameplayProfile();
   if (!feature || !feature[0]) return 1;
   if (!stricmp(profile, "casual")) return !stricmp(feature, "banter") || !stricmp(feature, "fallback") || !stricmp(feature, "emotes");
   if (!stricmp(profile, "skilled")) return !stricmp(feature, "tactical") || !stricmp(feature, "fallback");
   if (!stricmp(profile, "pro")) return !stricmp(feature, "tactical") || !stricmp(feature, "groq") || !stricmp(feature, "weapon") || !stricmp(feature, "recovery");
   if (!stricmp(profile, "chaotic")) return !stricmp(feature, "banter") || !stricmp(feature, "atmosphere") || !stricmp(feature, "fallback");
   if (!stricmp(profile, "humanlike")) return !stricmp(feature, "mistakes") || !stricmp(feature, "fallback");
   if (!stricmp(profile, "classic_legacy")) return !stricmp(feature, "classic") || !stricmp(feature, "fallback");
   if (!stricmp(profile, "classic_akimbot")) return !stricmp(feature, "classic") || !stricmp(feature, "fallback");
   return 1;
}
