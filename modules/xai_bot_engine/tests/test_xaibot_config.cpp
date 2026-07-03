#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define XAI_MKDIR(path) _mkdir(path)
#define XAI_RMDIR(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define XAI_MKDIR(path) mkdir(path, 0755)
#define XAI_RMDIR(path) rmdir(path)
#endif

#include "xaibot_config.h"
#include "test_common.h"

static void prepare_config(const char *body)
{
   FILE *file;
   XAI_MKDIR("addons");
   XAI_MKDIR("addons/xai-system");
   XAI_MKDIR("addons/xai-system/configs");
   file = fopen("addons/xai-system/configs/bot-engine.cfg", "wb");
   if (!file) return;
   fwrite(body, 1, strlen(body), file);
   fclose(file);
}

static void cleanup_config(void)
{
   remove("addons/xai-system/configs/bot-engine.cfg");
   XAI_RMDIR("addons/xai-system/configs");
   XAI_RMDIR("addons/xai-system");
   XAI_RMDIR("addons");
}

static int test_master_parse_unknown_and_roundtrip(void)
{
   FILE *file;
   char output[32768];
   size_t read_count;
   TEST("master config ignores unknown keys and save/reload round-trips");
   cleanup_config();
   prepare_config(
      "# 1. Core\n"
      "xai_enabled = 1\n"
      "strict_xai_single_folder = 1\n"
      "legacy_import_enabled = 0\n"
      "bot_difficulty = hard\n"
      "state_max_file_size = 999999999999999999999\n"
      "bhop_micro_boost_scale = nan\n"
      "xai_admin_steamids = \"STEAM_0:1:12345;BROKEN\"\n"
      "xai_admin_account_ids = \"494638302;not-a-number\"\n"
      "unknown_future_key = harmless\n");
   XaibotConfig_Init();
   ASSERT_INT(XaibotConfig_GetBool("strict_xai_single_folder", 0), 1);
   ASSERT_INT(XaibotConfig_GetBool("legacy_import_enabled", 1), 0);
   ASSERT_STR(XaibotConfig_GetString("bot_difficulty", "normal"), "hard");
   ASSERT_INT(XaibotConfig_GetInt("state_max_file_size", 0), 1000000);
   ASSERT_TRUE(XaibotConfig_GetFloat(
      "bhop_micro_boost_scale", 0.0f) > 1.0f);
   ASSERT_STR(XaibotConfig_GetString(
      "xai_admin_steamids", ""),
      "STEAM_0:1:12345;BROKEN");
   ASSERT_STR(XaibotConfig_GetString(
      "xai_admin_account_ids", ""),
      "494638302;not-a-number");
   XaibotConfig_SetString("bot_difficulty", "impossible");
   XaibotConfig_Save();
   ASSERT_INT(XaibotConfig_LastSaveSucceeded(), 1);
   ASSERT_TRUE(fopen("addons/xai-system/configs/bot-engine.cfg.tmp", "rb") == NULL);
   XaibotConfig_Reload();
   ASSERT_STR(XaibotConfig_GetString("bot_difficulty", "normal"),
              "impossible");
   file = fopen("addons/xai-system/configs/bot-engine.cfg", "rb");
   ASSERT_PTR_NOT_NULL(file);
   read_count = fread(output, 1, sizeof(output) - 1, file);
   fclose(file);
   output[read_count] = '\0';
   ASSERT_TRUE(strstr(output, "# 1. Core") != NULL);
   ASSERT_TRUE(strstr(output, "# 19. Debug / Test") != NULL);
   ASSERT_TRUE(strstr(output,
      "xai_version = 1.1.0-fable5-production-runtime") != NULL);
   ASSERT_TRUE(strstr(output, "xai_safe_mode = 1") != NULL);
   ASSERT_TRUE(strstr(output,
      "xai_admin_allow_nick_only_online = 0") != NULL);
   prepare_config(
      "bot_difficulty = easy\n"
      "this line is malformed\n");
   XaibotConfig_Reload();
   ASSERT_INT(XaibotConfig_LastReloadSucceeded(), 0);
   ASSERT_INT(XaibotConfig_LastErrorLine(), 2);
   ASSERT_STR(XaibotConfig_LastErrorReason(), "missing-equals");
   ASSERT_STR(XaibotConfig_GetString("bot_difficulty", "normal"),
              "impossible");
   prepare_config(
      "bot_difficulty = easy\n"
      "bot_difficulty = hard\n");
   XaibotConfig_Reload();
   ASSERT_INT(XaibotConfig_LastReloadSucceeded(), 0);
   ASSERT_INT(XaibotConfig_LastErrorLine(), 2);
   ASSERT_STR(XaibotConfig_LastErrorKey(), "bot_difficulty");
   ASSERT_STR(XaibotConfig_LastErrorReason(), "duplicate-key");
   ASSERT_STR(XaibotConfig_GetString("bot_difficulty", "normal"),
              "impossible");
   cleanup_config();
   PASS();
   return 0;
}

int main(void)
{
   return test_master_parse_unknown_and_roundtrip();
}
