#include <stdio.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "bot_skill.h"
#include "waypoint.h"
#include "engine_mock.h"
#include "safe_snprintf.h"
#include "xaibot_runtime.h"
#include "xaibot_startup.h"
#include "xai_core_utils.h"
#include "test_common.h"

int default_bot_skill = 3;
skin_t bot_skins[MAX_SKINS];
int number_skins = 0;
extern WAYPOINT waypoints[MAX_WAYPOINTS];
extern int num_waypoints;

static void runtime_set_client_keyvalue(int, char *, char *, char *) {}

static void add_bot(int slot, const char *name)
{
   edict_t *entity = mock_alloc_edict();
   bots[slot].is_used = TRUE;
   bots[slot].pEdict = entity;
   bots[slot].userid = 100 + slot;
   entity->v.flags = FL_FAKECLIENT | FL_CLIENT;
   entity->v.health = 100;
   safe_strcopy(bots[slot].name, sizeof(bots[slot].name), name);
}

static void activate_runtime(void)
{
   g_engfuncs.pfnSetClientKeyValue = runtime_set_client_keyvalue;
   XaibotStartup_AttachBegin();
   XaibotStartup_AttachEnd();
   XaibotStartup_ConfigLoadBegin();
   XaibotStartup_ConfigLoadEnd(1, 1, 1);
   XaibotStartup_MapActivateBegin();
   XaibotStartup_SetWaypointsLoaded(1);
   XaibotStartup_MapActivateEnd();
   XaibotStartup_FirstFrame();
   XaibotRuntime_Init();
   XaibotStartup_RuntimeInitEnd();
}

static int admin_prefix_count(void)
{
   int count = 0;
   int i;
   for (i = 0; i < 32; ++i)
      if (bots[i].is_used && !strncmp(bots[i].name, "Admin-", 6))
         ++count;
   return count;
}

static int test_admin_singleton_and_lifecycle(void)
{
   int selected;
   TEST("admin selection is singleton and death does not reselect");
   mock_reset();
   add_bot(0, "Alpha");
   add_bot(1, "Bravo");
   add_bot(2, "Charlie");
   activate_runtime();
   selected = XaibotRuntime_AdminSelect(1);
   ASSERT_TRUE(selected >= 0);
   ASSERT_INT(XaibotRuntime_AdminSelect(1), selected);
   ASSERT_INT(admin_prefix_count(), 1);
   ASSERT_INT(XaibotRuntime_AdminSelectionSuspended(), 1);
   bots[selected].pEdict->v.health = 0;
   ASSERT_INT(XaibotRuntime_AdminSlot(), selected);
   ASSERT_INT(admin_prefix_count(), 1);
   PASS();
   return 0;
}

static int test_hazard_phases_and_weapon_aliases(void)
{
   TEST("hazard starts immediately and aliases normalize");
   mock_reset();
   activate_runtime();
   XaibotRuntime_HazardTest();
   ASSERT_INT(XaibotRuntime_HazardActive(), 1);
   ASSERT_STR(XaibotRuntime_HazardPhase(), "immediate-survival");
   ASSERT_TRUE(XaibotRuntime_HazardSecondsRemaining() > 10);
   ASSERT_STR(XaibotRuntime_NormalizeWeapon("weapon_gauss_gun"),
              "weapon_gauss");
   ASSERT_STR(XaibotRuntime_NormalizeWeapon("tau"), "weapon_gauss");
   ASSERT_STR(XaibotRuntime_NormalizeWeapon("mp5"), "weapon_9mmAR");
   XaibotRuntime_HazardClear();
   ASSERT_INT(XaibotRuntime_HazardActive(), 0);
   PASS();
   return 0;
}

static int test_spawn_shield_attack_cancel(void)
{
   edict_t *player;
   TEST("spawn shield activates and primary attack cancels it");
   mock_reset();
   activate_runtime();
   player = mock_alloc_edict();
   player->v.flags = FL_CLIENT;
   player->v.health = 100.0f;
   player->v.deadflag = DEAD_NO;
   XaibotRuntime_OnPlayerSpawn(player);
   ASSERT_INT(XaibotRuntime_SpawnShieldActive(player), 1);
   ASSERT_TRUE(XaibotRuntime_SpawnShieldRemaining(player) > 0);
   ASSERT_TRUE((player->v.flags & FL_GODMODE) != 0);
   XaibotRuntime_OnClientCommandStart(player, IN_ATTACK);
   ASSERT_INT(XaibotRuntime_SpawnShieldActive(player), 0);
   ASSERT_TRUE((player->v.flags & FL_GODMODE) == 0);
   PASS();
   return 0;
}

static int test_third_party_bot_never_human_admin(void)
{
   edict_t *player;
   xai_command_context_t context;
   TEST("third-party bots never resolve as human admins");
   mock_reset();
   activate_runtime();
   player = mock_alloc_edict();
   player->v.flags = FL_CLIENT | FL_THIRDPARTYBOT;
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      player, XAI_COMMAND_CLIENT_CONSOLE, &context));
   ASSERT_INT(context.is_bot, 1);
   ASSERT_INT(context.is_human, 0);
   ASSERT_INT(context.human_admin, 0);
   ASSERT_INT(context.role_id, XAI_ROLE_BOT);
   PASS();
   return 0;
}

static int test_player_autojump_prethink(void)
{
   edict_t *player;
   TEST("player autojump clears the jump latch before game-DLL movement");
   mock_reset();
   activate_runtime();
   player = mock_alloc_edict();
   player->v.flags = FL_CLIENT | FL_ONGROUND;
   player->v.health = 100.0f;
   player->v.deadflag = DEAD_NO;
   player->v.button = IN_JUMP;
   player->v.oldbuttons = IN_JUMP;
   player->v.velocity = Vector(200.0f, 0.0f, 0.0f);
   player->v.maxspeed = 270.0f;
   XaibotRuntime_PlayerPreThink(player);
   ASSERT_TRUE((player->v.oldbuttons & IN_JUMP) == 0);
   ASSERT_TRUE(player->v.velocity.x >= 200.0f);
   PASS();
   return 0;
}

static int test_spawn_shield_blocks_hazard_touch(void)
{
   edict_t *player;
   edict_t *hazard;
   TEST("spawn shield blocks trigger_hurt touch for humans");
   mock_reset();
   activate_runtime();
   player = mock_alloc_edict();
   hazard = mock_alloc_edict();
   player->v.flags = FL_CLIENT;
   player->v.health = 100.0f;
   player->v.deadflag = DEAD_NO;
   mock_set_classname(hazard, "trigger_hurt");
   XaibotRuntime_OnPlayerSpawn(player);
   ASSERT_TRUE(XaibotRuntime_BlockHazardTouch(hazard, player));
   XaibotRuntime_OnClientCommandStart(player, IN_ATTACK);
   ASSERT_FALSE(XaibotRuntime_BlockHazardTouch(hazard, player));
   PASS();
   return 0;
}

static int test_router_sources_share_identity(void)
{
   edict_t *player;
   xai_command_context_t console_context;
   xai_command_context_t chat_context;
   xai_command_context_t team_context;
   xai_command_context_t menu_context;
   xai_command_context_t dedicated_context;
   xai_command_context_t null_client_context;
   TEST("client console, public chat, team chat and menu share one identity slot");
   mock_reset();
   activate_runtime();
   player = mock_alloc_edict();
   player->v.flags = FL_CLIENT;
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      player, XAI_COMMAND_CLIENT_CONSOLE, &console_context));
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      player, XAI_COMMAND_CHAT, &chat_context));
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      player, XAI_COMMAND_TEAM_CHAT, &team_context));
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      player, XAI_COMMAND_MENU, &menu_context));
   ASSERT_INT(console_context.account_id, chat_context.account_id);
   ASSERT_INT(console_context.account_id, team_context.account_id);
   ASSERT_INT(console_context.account_id, menu_context.account_id);
   ASSERT_INT(console_context.role_id, chat_context.role_id);
   ASSERT_INT(console_context.role_id, team_context.role_id);
   ASSERT_INT(console_context.role_id, menu_context.role_id);
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      NULL, XAI_COMMAND_SERVER_CONSOLE, &dedicated_context));
   ASSERT_INT(dedicated_context.role_id, XAI_ROLE_SERVER_CONSOLE);
   ASSERT_INT(dedicated_context.trusted_console, 1);
   ASSERT_TRUE(XaibotRuntime_ResolveCommandContext(
      NULL, XAI_COMMAND_CLIENT_CONSOLE, &null_client_context));
   ASSERT_INT(null_client_context.role_id, XAI_ROLE_GUEST);
   ASSERT_INT(null_client_context.trusted_console, 0);
   PASS();
   return 0;
}

static int test_bot_bunny_clears_landing_latch(void)
{
   TEST("bot bunny performs a grounded re-jump with velocity carry");
   mock_reset();
   add_bot(0, "Bunny");
   activate_runtime();
   num_waypoints = 1;
   waypoints[0].origin = Vector(1200.0f, 0.0f, 0.0f);
   bots[0].waypoint_goal = 0;
   bots[0].b_on_ground = TRUE;
   bots[0].b_on_ladder = FALSE;
   bots[0].b_in_water = FALSE;
   bots[0].f_max_speed = 270.0f;
   bots[0].pEdict->v.velocity = Vector(200.0f, 0.0f, 0.0f);
   bots[0].pEdict->v.oldbuttons = IN_JUMP;
   XaibotRuntime_BotThink(&bots[0], 10.0f);
   ASSERT_TRUE((bots[0].pEdict->v.button & IN_JUMP) != 0);
   ASSERT_TRUE((bots[0].pEdict->v.oldbuttons & IN_JUMP) == 0);
   ASSERT_TRUE(bots[0].pEdict->v.velocity.x >= 200.0f);
   PASS();
   return 0;
}

int main(void)
{
   int fail = 0;
   fail |= test_admin_singleton_and_lifecycle();
   fail |= test_hazard_phases_and_weapon_aliases();
   fail |= test_spawn_shield_attack_cancel();
   fail |= test_third_party_bot_never_human_admin();
   fail |= test_player_autojump_prethink();
   fail |= test_spawn_shield_blocks_hazard_touch();
   fail |= test_router_sources_share_identity();
   fail |= test_bot_bunny_clears_landing_latch();
   return fail;
}
