#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "xaibot_atmosphere.h"
#include "xaibot_language.h"
#include "xaibot_config.h"

static xaibot_atmosphere_t g_mood = XAIBOT_ATMOS_NORMAL;

void XaibotAtmos_Init(void)
{
   g_mood = XAIBOT_ATMOS_NORMAL;
}

void XaibotAtmos_SetMood(xaibot_atmosphere_t mood)
{
   if (mood < XAIBOT_ATMOS_NORMAL || mood >= XAIBOT_ATMOS_COUNT) return;
   g_mood = mood;
}

xaibot_atmosphere_t XaibotAtmos_GetMood(void)
{
   return g_mood;
}

const char *XaibotAtmos_GetName(xaibot_atmosphere_t mood)
{
   switch (mood)
   {
      case XAIBOT_ATMOS_CHAOTIC: return "Chaotic";
      case XAIBOT_ATMOS_COMPETITIVE: return "Competitive";
      case XAIBOT_ATMOS_TOXIC: return "Toxic";
      case XAIBOT_ATMOS_FUNNY: return "Funny";
      case XAIBOT_ATMOS_CINEMATIC: return "Cinematic";
      case XAIBOT_ATMOS_TACTICAL_RADIO: return "Tactical Radio";
      case XAIBOT_ATMOS_COMEBACK: return "Comeback";
      case XAIBOT_ATMOS_RIVALRY: return "Rivalry";
      default: return "Normal";
   }
}

const char *XaibotAtmos_GetLocalizedName(xaibot_atmosphere_t mood)
{
   switch (mood)
   {
      case XAIBOT_ATMOS_CHAOTIC: return XaibotLanguage_Get("atmosphere.chaotic");
      case XAIBOT_ATMOS_COMPETITIVE: return XaibotLanguage_Get("atmosphere.competitive");
      case XAIBOT_ATMOS_TOXIC: return XaibotLanguage_Get("atmosphere.toxic");
      case XAIBOT_ATMOS_FUNNY: return XaibotLanguage_Get("atmosphere.funny");
      case XAIBOT_ATMOS_CINEMATIC: return XaibotLanguage_Get("atmosphere.cinematic");
      case XAIBOT_ATMOS_TACTICAL_RADIO: return XaibotLanguage_Get("atmosphere.tactical_radio");
      case XAIBOT_ATMOS_COMEBACK: return XaibotLanguage_Get("atmosphere.comeback");
      case XAIBOT_ATMOS_RIVALRY: return XaibotLanguage_Get("atmosphere.rivalry");
      default: return XaibotLanguage_Get("atmosphere.normal");
   }
}
