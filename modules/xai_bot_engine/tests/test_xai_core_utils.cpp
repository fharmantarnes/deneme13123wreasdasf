#include <string.h>

#include "test_common.h"
#include "xai_core_utils.h"

static int test_strict_chat_prefix(void)
{
   int length = 0;
   TEST("strict chat parser accepts only an anchored complete XAI prefix");
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai", &length) && length == 3);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai durum", &length));
   ASSERT_TRUE(XaiCore_StrictChatPrefix("/xai durum", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("!xai durum", &length));
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai-menu", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("/xai-menu", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("!xai-menu", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai shop", &length) && length == 3);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("/xai shop", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("!xai shop", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai-shop", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("/xai-shop", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("!xai-shop", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai magaza", &length) && length == 3);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("/xai magaza", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("!xai magaza", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("xai-magaza", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("/xai-magaza", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix("!xai-magaza", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix(
      "xai-cekirdek-yeniden-yukle", &length) && length == 4);
   ASSERT_TRUE(XaiCore_StrictChatPrefix(
      "/xai-cekirdek-yeniden-yukle", &length) && length == 5);
   ASSERT_TRUE(XaiCore_StrictChatPrefix(
      "!xai-cekirdek-yeniden-yukle", &length) && length == 5);
   ASSERT_FALSE(XaiCore_StrictChatPrefix(" xai durum", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("ben xai sistemini seviyorum", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("xaiyi seviyorum", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("abxai durum", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("/xaiyi seviyorum", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("/menu", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("!menu", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("/shop", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("!shop", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("/magaza", &length));
   ASSERT_FALSE(XaiCore_StrictChatPrefix("!magaza", &length));
   PASS();
   return 0;
}

static int test_account_name_and_filename(void)
{
   char canonical[128];
   char equivalent[128];
   char long_name[256];
   TEST("account canonicalization contains UTF-8 and traversal safely");
   ASSERT_TRUE(XaiCore_CanonicalizeName(
      "../CON \xE4\xB8\xAD\xE6\x96\x87\n", canonical,
      sizeof(canonical)));
   ASSERT_TRUE(strstr(canonical, "/") == NULL);
   ASSERT_TRUE(strstr(canonical, "\\") == NULL);
   ASSERT_TRUE(strstr(canonical, "..") == NULL);
   ASSERT_TRUE(XaiCore_CanonicalizeName(
      "x a n s u z", canonical, sizeof(canonical)));
   ASSERT_STR(canonical, "x-a-n-s-u-z");
   ASSERT_TRUE(XaiCore_CanonicalizeName(
      "../../admin", canonical, sizeof(canonical)));
   ASSERT_TRUE(strstr(canonical, "/") == NULL);
   ASSERT_TRUE(strstr(canonical, "..") == NULL);
   ASSERT_TRUE(XaiCore_CanonicalizeName(
      "Player", canonical, sizeof(canonical)));
   ASSERT_TRUE(XaiCore_CanonicalizeName(
      "player", equivalent, sizeof(equivalent)));
   ASSERT_STR(canonical, equivalent);
   ASSERT_FALSE(XaiCore_CanonicalizeName(
      "\x01\x02\x7f", canonical, sizeof(canonical)));
   memset(long_name, 'A', sizeof(long_name) - 1);
   long_name[sizeof(long_name) - 1] = '\0';
   ASSERT_TRUE(XaiCore_CanonicalizeName(
      long_name, canonical, sizeof(canonical)));
   ASSERT_TRUE(strlen(canonical) < sizeof(canonical));
   ASSERT_TRUE(XaiCore_AccountFilenameValid("1234567890.json"));
   ASSERT_FALSE(XaiCore_AccountFilenameValid("../1.json"));
   ASSERT_FALSE(XaiCore_AccountFilenameValid("nickname.json"));
   ASSERT_FALSE(XaiCore_AccountFilenameValid("CON.json"));
   ASSERT_FALSE(XaiCore_AccountFilenameValid("12345678901.json"));
   PASS();
   return 0;
}

static int test_coin_and_duration(void)
{
   unsigned long long value = 0;
   TEST("coin transactions and event duration reject unsafe bounds");
   ASSERT_TRUE(XaiCore_CoinApply(10, -10, &value) && value == 0);
   ASSERT_FALSE(XaiCore_CoinApply(9, -10, &value));
   ASSERT_FALSE(XaiCore_CoinApply(9000000000000000ULL, 1, &value));
   ASSERT_TRUE(XaiCore_EventDurationValid(1, 1, 10080));
   ASSERT_FALSE(XaiCore_EventDurationValid(0, 1, 10080));
   ASSERT_FALSE(XaiCore_EventDurationValid(10081, 1, 10080));
   PASS();
   return 0;
}

static int test_slots_and_visible_retarget(void)
{
   TEST("slot reserve and close visible retarget enforce runtime policy");
   ASSERT_INT(XaiCore_BotAvailableSlots(32, 28, -1, 2, 1), 2);
   ASSERT_INT(XaiCore_BotAvailableSlots(32, 30, -1, 2, 1), 0);
   ASSERT_INT(XaiCore_BotAvailableSlots(16, 16, -1, 2, 1), 0);
   ASSERT_TRUE(XaiCore_ShouldRetarget(
      1, 0, 1500.0f, 80.0f, 0, 0, 1, 1, 640.0f));
   ASSERT_TRUE(XaiCore_ShouldRetarget(
      1, 1, 1000.0f, 200.0f, 0, 0, 0, 1, 640.0f));
   ASSERT_FALSE(XaiCore_ShouldRetarget(
      1, 1, 200.0f, 400.0f, 0, 0, 0, 1, 640.0f));
   PASS();
   return 0;
}

static int test_safe_waypoint_session_and_roles(void)
{
   int values[3] = {-1, -1, -1};
   int count = 0;
   unsigned int sessions[4] = {100, 200, 0, 100};
   TEST("safe waypoint, single session and role registry enforce bounds");
   ASSERT_TRUE(XaiCore_AddUniqueIndex(4, 10, values, &count, 3));
   ASSERT_FALSE(XaiCore_AddUniqueIndex(4, 10, values, &count, 3));
   ASSERT_FALSE(XaiCore_AddUniqueIndex(10, 10, values, &count, 3));
   ASSERT_TRUE(XaiCore_SessionConflict(100, sessions, 4, 0));
   ASSERT_FALSE(XaiCore_SessionConflict(200, sessions, 4, 1));
   ASSERT_TRUE(XaiCore_AccessAllowed(
      XAI_ACCESS_REGISTERED, XAI_ACCESS_REGISTERED, 0, 0));
   ASSERT_FALSE(XaiCore_AccessAllowed(
      XAI_ACCESS_ADMIN, XAI_ACCESS_MODERATOR, 0, 0));
   ASSERT_TRUE(XaiCore_AccessAllowed(
      XAI_ACCESS_HUMAN_ADMIN, XAI_ACCESS_PUBLIC, 1, 0));
   ASSERT_FALSE(XaiCore_CommandVisible(
      XAI_ACCESS_HIDDEN, XAI_ACCESS_ADMIN, 1, 1));
   ASSERT_FALSE(XaiCore_CommandVisible(
      XAI_ACCESS_DEVELOPER, XAI_ACCESS_ADMIN, 1, 0));
   PASS();
   return 0;
}

static int test_default_deny_authority_registry(void)
{
   int permission = -1;
   int visible = -1;
   TEST("authority registry is default-deny and separates human, bot and console roles");
   ASSERT_TRUE(XaiCore_CommandPolicy(
      "coin", "ver", &permission, &visible));
   ASSERT_INT(permission, XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE);
   ASSERT_FALSE(XaiCore_RoleAllows(
      XAI_ROLE_REGISTERED, permission));
   ASSERT_FALSE(XaiCore_RoleAllows(
      XAI_ROLE_MODERATOR, permission));
   ASSERT_FALSE(XaiCore_RoleAllows(
      XAI_ROLE_BOT_ADMIN, permission));
   ASSERT_TRUE(XaiCore_RoleAllows(
      XAI_ROLE_HUMAN_ADMIN, permission));
   ASSERT_TRUE(XaiCore_RoleAllows(
      XAI_ROLE_SERVER_CONSOLE, permission));
   ASSERT_TRUE(XaiCore_CommandPolicy(
      "bg", "baslat", &permission, &visible));
   ASSERT_INT(permission, XAI_PERMISSION_HUMAN_ADMIN);
   ASSERT_FALSE(XaiCore_RoleAllows(
      XAI_ROLE_SERVER_CONSOLE, permission));
   ASSERT_TRUE(XaiCore_RoleAllows(
      XAI_ROLE_HUMAN_ADMIN, permission));
   ASSERT_FALSE(XaiCore_CommandPolicy(
      "internal-secret", "run", &permission, &visible));
   ASSERT_INT(permission, XAI_PERMISSION_HIDDEN);
   ASSERT_FALSE(visible);
   ASSERT_TRUE(XaiCore_CommandPolicy(
      "shop", "hazard-shield", &permission, &visible));
   ASSERT_INT(permission, XAI_PERMISSION_REGISTERED);
   ASSERT_FALSE(XaiCore_RoleAllows(XAI_ROLE_GUEST, permission));
   ASSERT_TRUE(XaiCore_RoleAllows(
      XAI_ROLE_REGISTERED, permission));
   PASS();
   return 0;
}

static int test_extra_shop_path_and_discount_guards(void)
{
   int price = -1;
   TEST("extra-shop paths and discounts reject traversal and arithmetic abuse");
   ASSERT_TRUE(XaiCore_SafeRelativeAssetPath(
      "models/items/example.mdl"));
   ASSERT_FALSE(XaiCore_SafeRelativeAssetPath(
      "../models/admin.mdl"));
   ASSERT_FALSE(XaiCore_SafeRelativeAssetPath(
      "C:/secret/key.txt"));
   ASSERT_FALSE(XaiCore_SafeRelativeAssetPath(
      "models//item.mdl"));
   ASSERT_TRUE(XaiCore_DiscountPrice(100, 0, &price));
   ASSERT_INT(price, 100);
   ASSERT_TRUE(XaiCore_DiscountPrice(99, 20, &price));
   ASSERT_INT(price, 80);
   ASSERT_TRUE(XaiCore_DiscountPrice(10, 100, &price));
   ASSERT_INT(price, 0);
   ASSERT_FALSE(XaiCore_DiscountPrice(10, 101, &price));
   ASSERT_FALSE(XaiCore_DiscountPrice(-1, 0, &price));
   PASS();
   return 0;
}

static int test_remember_restore_and_virtual_teams(void)
{
   const char *fingerprint =
      "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
   const char *other =
      "1123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
   int authoritative = 0;
   TEST("remember-me expiry/fingerprint and BG virtual friendship are authoritative");
   ASSERT_TRUE(XaiCore_RememberSessionValid(
      42, 2000, fingerprint, 42, 2000, fingerprint,
      fingerprint, 1000));
   ASSERT_FALSE(XaiCore_RememberSessionValid(
      42, 999, fingerprint, 42, 999, fingerprint,
      fingerprint, 1000));
   ASSERT_FALSE(XaiCore_RememberSessionValid(
      42, 2000, fingerprint, 42, 2000, fingerprint,
      other, 1000));
   ASSERT_TRUE(XaiCore_VirtualTeamFriendly(
      1, 2, 2, &authoritative));
   ASSERT_TRUE(authoritative);
   ASSERT_FALSE(XaiCore_VirtualTeamFriendly(
      1, 2, 3, &authoritative));
   ASSERT_TRUE(authoritative);
   ASSERT_FALSE(XaiCore_VirtualTeamFriendly(
      0, 2, 2, &authoritative));
   ASSERT_FALSE(authoritative);
   PASS();
   return 0;
}

static int test_menu_navigation_state_machine(void)
{
   int page = 0;
   TEST("ShowMenu next, previous, back and close transitions are bounded");
   ASSERT_INT(XaiCore_MenuNavigationAction(
      7, &page, 3, 0), XAI_MENU_ACTION_NEXT);
   ASSERT_INT(page, 1);
   ASSERT_INT(XaiCore_MenuNavigationAction(
      7, &page, 3, 0), XAI_MENU_ACTION_NEXT);
   ASSERT_INT(page, 2);
   ASSERT_INT(XaiCore_MenuNavigationAction(
      7, &page, 3, 0), XAI_MENU_ACTION_REFRESH);
   ASSERT_INT(page, 2);
   ASSERT_INT(XaiCore_MenuNavigationAction(
      6, &page, 3, 0), XAI_MENU_ACTION_PREVIOUS);
   ASSERT_INT(page, 1);
   ASSERT_INT(XaiCore_MenuNavigationAction(
      8, &page, 3, 1), XAI_MENU_ACTION_BACK);
   ASSERT_INT(XaiCore_MenuNavigationAction(
      10, &page, 3, 1), XAI_MENU_ACTION_CLOSE);
   ASSERT_INT(XaiCore_MenuNavigationAction(
      9, &page, 3, 1), XAI_MENU_ACTION_REFRESH);
   page = -1;
   ASSERT_INT(XaiCore_MenuNavigationAction(
      1, &page, 3, 1), XAI_MENU_ACTION_REFRESH);
   PASS();
   return 0;
}

static int test_groq_direct_address_only(void)
{
   const char *triggers =
      "hey asistan;asistan;hey xai;xai asistan;@xai;@asistan;groq";
   TEST("Groq assistant trigger accepts direct address and ignores normal chat");
   ASSERT_TRUE(XaiCore_DirectTriggerMatch(
      "hey xai nasil gidiyor", triggers));
   ASSERT_TRUE(XaiCore_DirectTriggerMatch(
      "@asistan yardim eder misin", triggers));
   ASSERT_TRUE(XaiCore_DirectTriggerMatch(
      "groq cevap ver", triggers));
   ASSERT_TRUE(XaiCore_DirectTriggerMatch(
      "   @xai cevap ver", triggers));
   ASSERT_FALSE(XaiCore_DirectTriggerMatch("sa", triggers));
   ASSERT_FALSE(XaiCore_DirectTriggerMatch(
      "normal oyun sohbeti", triggers));
   ASSERT_FALSE(XaiCore_DirectTriggerMatch(
      "notgroqish bir kelime", triggers));
   ASSERT_FALSE(XaiCore_DirectTriggerMatch(
      "merhaba @xai cevap ver", triggers));
   PASS();
   return 0;
}

int main(void)
{
   int fail = 0;
   fail |= test_strict_chat_prefix();
   fail |= test_account_name_and_filename();
   fail |= test_coin_and_duration();
   fail |= test_slots_and_visible_retarget();
   fail |= test_safe_waypoint_session_and_roles();
   fail |= test_default_deny_authority_registry();
   fail |= test_extra_shop_path_and_discount_guards();
   fail |= test_remember_restore_and_virtual_teams();
   fail |= test_menu_navigation_state_machine();
   fail |= test_groq_direct_address_only();
   return fail;
}
