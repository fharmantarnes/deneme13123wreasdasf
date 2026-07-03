#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_common.h"

static char *read_file(const char *path)
{
   FILE *file = fopen(path, "rb");
   char *data;
   long size;
   if (!file) return NULL;
   fseek(file, 0, SEEK_END);
   size = ftell(file);
   fseek(file, 0, SEEK_SET);
   data = (char *)malloc((size_t)size + 1);
   if (!data) { fclose(file); return NULL; }
   fread(data, 1, (size_t)size, file);
   data[size] = '\0';
   fclose(file);
   return data;
}

static int test_release_and_single_folder(void)
{
   char *config = read_file("../../../configs/bot-engine.cfg");
   char *version = read_file("../xai_version.h");
   char *crossfire = read_file("../../../configs/maps/crossfire.cfg");
   char *extra_shop =
      read_file("../../../configs/extra-shop/ek-itemler.json");
   TEST("v1.1.0 production runtime package has required systems enabled");
   ASSERT_PTR_NOT_NULL(config);
   ASSERT_PTR_NOT_NULL(version);
   ASSERT_PTR_NOT_NULL(crossfire);
   ASSERT_PTR_NOT_NULL(extra_shop);
   ASSERT_TRUE(strstr(version, "1.1.0-fable5-production-runtime") != NULL);
   ASSERT_TRUE(strstr(config,
      "xai_version = 1.1.0-fable5-production-runtime") != NULL);
   ASSERT_TRUE(strstr(config, "environment_use_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "hazard_awareness_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_login_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_coin_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_shop_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_spawn_shield_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_spawn_shield_seconds = 5") != NULL);
   ASSERT_TRUE(strstr(config, "bot_air_strafe_enabled = 0") != NULL);
   ASSERT_TRUE(strstr(config, "player_bhop_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_admin_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config,
      "xai_admin_allow_nick_only_online = 0") != NULL);
   ASSERT_TRUE(strstr(config,
      "xai_bot_accounts_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_hud_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "bot_shop_enabled = 1") != NULL);
   ASSERT_TRUE(strstr(config, "xai_shop_max_health = 250") != NULL);
   ASSERT_TRUE(strstr(crossfire, "safe_waypoint = 157") != NULL);
   ASSERT_TRUE(strstr(extra_shop, "\"schema_version\": 1") != NULL);
   ASSERT_TRUE(strstr(extra_shop,
      "\"fallback_behavior\": \"disabled-unsupported\"") != NULL);
   ASSERT_TRUE(fopen("../addons/xai_bot_engine/xai_bot_engine.cfg", "rb") == NULL);
   ASSERT_TRUE(fopen("../addons/xai_bot_engine/xai_bot_engine_logo.cfg", "rb") == NULL);
   free(config);
   free(version);
   free(crossfire);
   free(extra_shop);
   PASS();
   return 0;
}

static int test_real_implementation_markers(void)
{
   char *runtime = read_file("../xaibot_runtime.cpp");
   char *commands = read_file("../commands.cpp");
   char *menu = read_file("../xaibot_menu.cpp");
   char *goldsrc_menu = read_file("../xai_goldsrc_menu.cpp");
   char *navigate = read_file("../bot_navigate.cpp");
   char *dll = read_file("../dll.cpp");
   char *groq = read_file("../xaibot_groq_http.cpp");
   char *fallback = read_file("../xaibot_fallback_chat.cpp");
   char *core = read_file("../xai_core_utils.cpp");
   TEST("polish release contains bounded real implementations");
   ASSERT_PTR_NOT_NULL(runtime);
   ASSERT_PTR_NOT_NULL(commands);
   ASSERT_PTR_NOT_NULL(menu);
   ASSERT_PTR_NOT_NULL(goldsrc_menu);
   ASSERT_PTR_NOT_NULL(navigate);
   ASSERT_PTR_NOT_NULL(dll);
   ASSERT_PTR_NOT_NULL(groq);
   ASSERT_PTR_NOT_NULL(fallback);
   ASSERT_PTR_NOT_NULL(core);
   ASSERT_TRUE(strstr(runtime, "xai_account_write") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_password_hash") != NULL);
   ASSERT_TRUE(strstr(runtime, "MoveFileExA") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_dm_history") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_dm_delete") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_coin_transaction") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_coin_transaction_account") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_coin_apply") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_shop_purchase") != NULL);
   ASSERT_TRUE(strstr(runtime, "spawn_shield_activate") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_restore_remembered_session") != NULL);
   ASSERT_TRUE(strstr(runtime, "bot-profile-") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaibotRuntime_PlayerPreThink") != NULL);
   ASSERT_TRUE(strstr(runtime, "g_bunny_last_landing") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaibotRuntime_BlockHazardTouch") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaibotRuntime_AreFriendly") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_extra_catalog_load") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_bot_shop_tick") != NULL);
   ASSERT_TRUE(strstr(runtime, "friend_requests") != NULL);
   ASSERT_TRUE(strstr(runtime, "xai_messagebox_export") != NULL);
   ASSERT_TRUE(strstr(runtime, "Item desteklenmiyor") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaiCore_SessionConflict") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaibotRuntime_EnvironmentTest") != NULL);
   ASSERT_TRUE(strstr(runtime, "EF_NODRAW") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaibotRuntime_EnterpriseOnDeath") != NULL);
   ASSERT_TRUE(strstr(runtime, "XaibotRuntime_HazardReward") == NULL);
   ASSERT_TRUE(strstr(runtime, "XaiCore_CoinApply") != NULL);
   ASSERT_TRUE(strstr(commands, "XaiParseStrictChatPrefix") != NULL);
   ASSERT_TRUE(strstr(commands, "XaiCore_CommandPolicy") != NULL);
   ASSERT_TRUE(strstr(commands, "bind p \\\"xai menu\\\"") != NULL);
   ASSERT_TRUE(strstr(commands, "bind m \\\"xai shop\\\"") != NULL);
   ASSERT_TRUE(strstr(commands, "messagemode") == NULL);
   ASSERT_TRUE(strstr(commands, "XAI_COMMAND_MENU") != NULL);
   ASSERT_TRUE(strstr(commands, "XaiBuildDirectRoot") != NULL);
   ASSERT_TRUE(strstr(commands, "XaibotMenu_SetOutputPrivilege") != NULL);
   ASSERT_TRUE(strstr(commands, "xai_environment_test") != NULL);
   ASSERT_TRUE(strstr(commands, "REG_SVR_COMMAND") == NULL);
   ASSERT_TRUE(strstr(menu, "g_xai_output_privileged") != NULL);
   ASSERT_TRUE(strstr(goldsrc_menu, "XAI_MENU_PAGE_SIZE 5") != NULL);
   ASSERT_TRUE(strstr(goldsrc_menu, "\"ShowMenu\"") != NULL);
   ASSERT_TRUE(strstr(navigate,
                      "IN_MOVELEFT | IN_MOVERIGHT") != NULL);
   ASSERT_TRUE(strstr(navigate, "f_max_speed * 0.72f") != NULL);
   ASSERT_TRUE(strstr(dll,
                      "REG_SVR_COMMAND (\"xai\", xai_ServerCommand)") != NULL);
   ASSERT_TRUE(strstr(dll,
                      "REG_SVR_COMMAND (\"xai-menu\", xai_ServerCommand)") != NULL);
   ASSERT_TRUE(strstr(dll, "REG_SVR_COMMAND (\"xai_") == NULL);
   ASSERT_TRUE(strstr(groq, "WinHttpSendRequest") != NULL);
   ASSERT_TRUE(strstr(groq, "XAI-System/1.1.0") != NULL);
   ASSERT_TRUE(strstr(fallback, "direct_groq_address") != NULL);
   ASSERT_TRUE(strstr(fallback,
      "XaibotRuntime_SetGroqRequester") != NULL);
   ASSERT_TRUE(strstr(core,
      "XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE") != NULL);
   ASSERT_TRUE(strstr(core,
      "XaiCore_SafeRelativeAssetPath") != NULL);
   free(runtime);
   free(commands);
   free(menu);
   free(goldsrc_menu);
   free(navigate);
   free(dll);
   free(groq);
   free(fallback);
   free(core);
   PASS();
   return 0;
}

int main(void)
{
   int fail = 0;
   fail |= test_release_and_single_folder();
   fail |= test_real_implementation_markers();
   return fail;
}
