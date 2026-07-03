//
// XAI Bot Engine - be more human!
//
// bot.cpp
//

#include <string.h>

#include <malloc.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "bot_func.h"
#include "waypoint.h"
#include "bot_weapons.h"
#include "bot_skill.h"

#include "bot_config_init.h"
#include "bot_name_sanitize.h"

// XAIBot init headers
#include "xaibot_personality.h"
#include "xaibot_emotion.h"
#include "xaibot_atmosphere.h"
#include "xaibot_banter.h"
#include "xaibot_gameplay_profile.h"
#include "xaibot_bridge_queue.h"
#include "xaibot_config.h"
#include "xaibot_language.h"
#include "xaibot_groq_key.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_menu.h"
#include "xaibot_runtime.h"

int number_names = 0;
char bot_names[MAX_BOT_NAMES][BOT_NAME_LEN+1];

int num_logos = 0;
char bot_logos[MAX_BOT_LOGOS][16];

void BotLogoInit(void)
{
   FILE *bot_logo_fp;
   char bot_logo_filename[256];
   char logo_buffer[80];
   int length;

   UTIL_BuildFileName_N(bot_logo_filename, sizeof(bot_logo_filename), "addons/xai-system/configs/bot-engine/logo.cfg", NULL);
   bot_logo_fp = fopen(bot_logo_filename, "r");

   if (bot_logo_fp != NULL)
   {
      UTIL_ConsolePrintf("Loading %s...\n", bot_logo_filename);

      while ((num_logos < MAX_BOT_LOGOS) &&
             (fgets(logo_buffer, 80, bot_logo_fp) != NULL))
      {
         length = strlen(logo_buffer);

         if (logo_buffer[length-1] == '\n')
         {
            logo_buffer[length-1] = 0;  // remove '\n'
            length--;
         }

         if (logo_buffer[0] != 0)
         {
            safe_strcopy(bot_logos[num_logos], sizeof(bot_logos[num_logos]), logo_buffer);

            num_logos++;
         }
      }

      fclose(bot_logo_fp);
   }
}


void BotNameInit( void )
{
   FILE *bot_name_fp;
   char bot_name_filename[256];
   char name_buffer[80];
   int length;

   UTIL_BuildFileName_N(bot_name_filename, sizeof(bot_name_filename), "addons/xai-system/configs/bot-engine/names.txt", NULL);
   bot_name_fp = fopen(bot_name_filename, "r");

   if (bot_name_fp != NULL)
   {
      UTIL_ConsolePrintf("Loading %s...\n", bot_name_filename);

      while ((number_names < MAX_BOT_NAMES) &&
             (fgets(name_buffer, 80, bot_name_fp) != NULL))
      {
         length = strlen(name_buffer);

         if (name_buffer[length-1] == '\n')
         {
            name_buffer[length-1] = 0;  // remove '\n'
            length--;
         }

         bot_name_sanitize(name_buffer);

         if (name_buffer[0] != 0)
         {
            safe_strcopy(bot_names[number_names], sizeof(bot_names[number_names]), name_buffer);

            number_names++;
         }
      }

      fclose(bot_name_fp);
   }

   // Initialize XAIBot subsystems (safe, idempotent)
   XaibotConfig_Init();
   XaibotLanguage_Init(XaibotConfig_GetLanguage());
   XaibotGroq_Init();
   XaibotPersonality_Init();
   XaibotEmotion_Init();
   XaibotAtmos_Init();
   XaibotBanter_Init();
   XaibotGameplay_Init();
   XaibotBridge_Init();
   XaibotFallback_Init();
   if (!XaibotConfig_GetBool("xai_system_platform_services", 1) &&
       XaibotConfig_MenuEnabled())
      XaibotMenu_RegisterCommands();
}
