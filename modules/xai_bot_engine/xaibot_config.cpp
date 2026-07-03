#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "safe_snprintf.h"
#include "xaibot_config.h"
#include "xai_version.h"

static char g_language[8] = "tr";
static int g_xaibot_enabled = 1;
static int g_ai_chat_enabled = 1;
static int g_local_fallback_enabled = 1;
static int g_menu_enabled = 1;
static int g_xai_system_platform_services = 0;
static int g_menu_hint_enabled = 1;
static int g_debug = 0;
static int g_log_level = 1;
static int g_groq_enabled = 0;
static int g_groq_bridge_enabled = 1;
static int g_bot_banter_enabled = 1;
static int g_personality_enabled = 1;
static int g_emotion_enabled = 1;
static int g_atmosphere_enabled = 1;
static int g_dynamic_difficulty_enabled = 0;
static int g_respond_to_kills = 1;
static int g_respond_to_deaths = 1;
static int g_respond_to_low_health = 1;
static int g_idle_chatter_enabled = 1;
static int g_player_chat_response_enabled = 0;
static int g_map_location_comments_enabled = 1;
static int g_personality_intensity_enabled = 1;
static int g_global_chat_cooldown = 10;
static int g_per_bot_chat_cooldown = 5;
static int g_per_event_chat_cooldown = 8;
static int g_max_messages_per_minute = 10;
static int g_duplicate_suppression_enabled = 1;
static int g_emergency_mute_ai_chat = 0;
static int g_pro_behavior_enabled = 0;
static int g_classic_legacy_style_enabled = 0;
static int g_classic_akimbot_style_enabled = 0;
static int g_humanlike_mistakes_enabled = 1;
static int g_weapon_intelligence_enabled = 1;
static int g_stuck_recovery_enabled = 1;
static int g_random_personality_enabled = 1;
static int g_rivalry_enabled = 1;
static int g_fear_enabled = 1;
static int g_frustration_enabled = 1;
static int g_revenge_memory_enabled = 1;
static int g_help_requests_enabled = 1;
static int g_tactical_radio_enabled = 1;
static int g_bot_jokes_enabled = 1;
static int g_rivalry_conversations_enabled = 1;
static float g_personality_intensity = 1.0f;
static float g_atmosphere_intensity = 1.0f;
static float g_emotional_memory_duration = 20.0f;
static float g_aggression_modifier = 1.0f;
static float g_reaction_modifier = 1.0f;
static float g_dodge_frequency = 0.35f;
static int g_retreat_health_threshold = 25;
static char g_gameplay_profile[32] = "normal";
static char g_groq_key_path[256] = "";
static char g_config_path[512] = "addons/xai-system/configs/bot-engine.cfg";
static int g_last_error_line = 0;
static char g_last_error_key[96] = "";
static char g_last_error_reason[96] = "not-run";
static char g_startup_spawn_decision[128] = "pending";
static int g_startup_spawn_blocked_count = 0;
static int g_allow_legacy_cfg_bot_spawn = 0;
static int g_last_legacy_cfg_bot_spawn_attempt = 0;
static char g_groq_model[64] = "llama-3.1-8b-instant";
static int g_groq_timeout = 10;
static int g_groq_max_retries = 1;
static int g_groq_max_prompt_length = 1200;
static int g_groq_max_response_length = 160;
static float g_groq_temperature = 0.8f;
static int g_banter_frequency = 1;
static int g_banter_min_delay = 15;
static int g_auto_spawn_bots = 0;
static int g_auto_spawn_count = 0;
static int g_auto_fill_server = 0;
static int g_target_bot_count = 0;
static int g_manual_bot_control = 1;
static float g_bot_spawn_delay_seconds = 2.0f;
static float g_bot_spawn_after_map_start_seconds = 5.0f;
static int g_classic_chat_enabled = 0;
static int g_fallback_chat_enabled = 1;
static int g_xaibot_chat_enabled = 1;
static int g_chat_rate_limit_enabled = 1;
static int g_chat_global_cooldown_seconds = 4;
static int g_chat_per_bot_cooldown_seconds = 15;
static int g_chat_category_cooldown_seconds = 15;
static int g_chat_max_recent_lines = 16;
static int g_chat_anti_repeat_cache = 1;
static int g_chat_react_to_kills = 1;
static int g_chat_react_to_deaths = 1;
static int g_chat_react_to_player_join = 1;
static int g_chat_react_to_low_health = 1;
static int g_chat_react_to_teamplay = 1;
static int g_groq_debug = 0;
static char g_combat_profile[32] = "balanced";
static char g_movement_profile[32] = "natural";
static int g_teamplay_support_enabled = 1;
static int g_weapon_ai_enabled = 1;
static int g_weapon_pickup_scoring = 1;
static int g_weapon_switch_scoring = 1;
static int g_weapon_low_ammo_behavior = 1;
static int g_weapon_prefer_stronger_pickups = 1;
static int g_weapon_allow_drop_weak = 0;
static int g_weapon_debug = 0;
static int g_respawn_loadout_enabled = 1;
static int g_respawn_loadout_randomize = 1;
static int g_respawn_loadout_give_armor_chance = 25;
static int g_respawn_loadout_give_grenade_chance = 20;
static int g_respawn_loadout_strong_weapon_chance = 15;
static float g_respawn_loadout_ammo_multiplier = 1.0f;
static char g_respawn_loadout_profile[16] = "dengeli";
static int g_combat_ai_enabled = 1;
static char g_combat_profile_name[16] = "dengeli";
static float g_combat_skill = 0.65f;
static int g_combat_reaction_min_ms = 120;
static int g_combat_reaction_max_ms = 420;
static int g_combat_strafe = 1;
static int g_combat_retreat_low_health = 1;
static int g_combat_seek_weapon_when_weak = 1;
static int g_combat_seek_ammo_when_low = 1;
static int g_combat_seek_health_when_low = 1;
static int g_combat_memory_seconds = 6;
static int g_combat_flanking = 1;
static int g_combat_debug = 0;
static int g_teamplay_auto_detect = 1;
static int g_team_balance_bots = 1;
static int g_friendly_fire_avoidance = 1;
static int g_team_support_behavior = 1;
static int g_movement_stuck_recovery = 1;
static int g_movement_item_priority = 1;
static int g_movement_danger_memory = 1;
static int g_environment_use_enabled = 0;
static int g_environment_buttons_enabled = 0;
static int g_environment_lifts_enabled = 0;
static int g_environment_doors_enabled = 0;
static int g_environment_health_stations_enabled = 0;
static int g_environment_hev_stations_enabled = 0;
static int g_last_save_succeeded = 0;
static int g_last_reload_succeeded = 0;
static int g_config_initialized = 0;

static const char *DEFAULT_CFG_PATH = "addons/xai-system/configs/bot-engine.cfg";

typedef enum
{
   XAIBOT_EXTRA_BOOL = 0,
   XAIBOT_EXTRA_INT,
   XAIBOT_EXTRA_FLOAT,
   XAIBOT_EXTRA_STRING
} xaibot_extra_type_t;

typedef struct
{
   const char *key;
   xaibot_extra_type_t type;
   const char *default_value;
   char value[512];
} xaibot_extra_config_t;

/*
 * Newer XAI features use this small typed registry.  Keeping the registry
 * separate avoids another fragile chain of global variables while preserving
 * the original configuration API used by the bot core.
 */
static xaibot_extra_config_t g_extra_config[] = {
   {"xai_safe_mode", XAIBOT_EXTRA_BOOL, "1", ""},
   {"xai_crash_guard_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"xai_debug_startup", XAIBOT_EXTRA_BOOL, "1", ""},
   {"runtime_lazy_init", XAIBOT_EXTRA_BOOL, "1", ""},
   {"xai_online_safe_mode", XAIBOT_EXTRA_BOOL, "1", ""},
   {"xai_rate_limit_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"xai_anti_spam_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"strict_xai_single_folder", XAIBOT_EXTRA_BOOL, "1", ""},
   {"legacy_import_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"legacy_path_write_blocked", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_key_file", XAIBOT_EXTRA_STRING, "groq-api-key.json", ""},
   {"groq_real_http_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"groq_start_worker_on_demand", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_fallback_on_error", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_timeout_seconds", XAIBOT_EXTRA_INT, "8", ""},
   {"groq_rate_limit_seconds", XAIBOT_EXTRA_INT, "12", ""},
   {"groq_personality_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_strategy_context_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_team_context_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_language_context_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"groq_trigger_phrases", XAIBOT_EXTRA_STRING, "hey asistan;asistan;hey xai;xai asistan;@xai;@asistan;groq", ""},
   {"groq_player_cooldown_seconds", XAIBOT_EXTRA_INT, "20", ""},
   {"groq_global_cooldown_seconds", XAIBOT_EXTRA_INT, "8", ""},
   {"bot_admin_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_singleton_enforced", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_selection_suspended_after_pick", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_reselect_on_rename", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_reselect_on_kick", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_duplicate_cleanup", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_select_delay_seconds", XAIBOT_EXTRA_INT, "60", ""},
   {"bot_admin_prefix", XAIBOT_EXTRA_STRING, "Admin-", ""},
   {"bot_admin_moderation_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_admin_min_penalty_seconds", XAIBOT_EXTRA_INT, "60", ""},
   {"bot_admin_max_penalty_seconds", XAIBOT_EXTRA_INT, "600", ""},
   {"bot_admin_affects_humans", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_admin_allow_mild_slang", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_mild_slang_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_profanity_level", XAIBOT_EXTRA_STRING, "mild", ""},
   {"strategy_speech_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"strategy_speech_cooldown_seconds", XAIBOT_EXTRA_INT, "12", ""},
   {"bot_personality_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_chat_style_mixed", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_chat_personality_random", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_name_tag_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_name_tag", XAIBOT_EXTRA_STRING, "XAI", ""},
   {"bot_name_tag_separator", XAIBOT_EXTRA_STRING, "-", ""},
   {"admin_bot_name_tag", XAIBOT_EXTRA_STRING, "Admin-XAI", ""},
   {"moderator_bot_name_tag", XAIBOT_EXTRA_STRING, "Mod-XAI", ""},
   {"human_admin_name_tag_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"human_admin_name_tag", XAIBOT_EXTRA_STRING, "XAI", ""},
   {"human_admin_name_tag_separator", XAIBOT_EXTRA_STRING, "-", ""},
   {"bot_chat_colored_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"camper_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_roam_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_roam_when_no_enemy", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_idle_repath_seconds", XAIBOT_EXTRA_INT, "5", ""},
   {"bot_stuck_recovery_seconds", XAIBOT_EXTRA_INT, "3", ""},
   {"bot_max_idle_seconds", XAIBOT_EXTRA_INT, "8", ""},
   {"bot_difficulty", XAIBOT_EXTRA_STRING, "normal", ""},
   {"target_update_hz", XAIBOT_EXTRA_INT, "30", ""},
   {"emergency_retarget_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"damage_attacker_priority", XAIBOT_EXTRA_BOOL, "1", ""},
   {"visible_enemy_priority", XAIBOT_EXTRA_BOOL, "1", ""},
   {"aim_smoothing_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"aim_prediction_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"aim_error_easy", XAIBOT_EXTRA_STRING, "high", ""},
   {"aim_error_normal", XAIBOT_EXTRA_STRING, "medium", ""},
   {"aim_error_hard", XAIBOT_EXTRA_STRING, "low", ""},
   {"aim_error_impossible", XAIBOT_EXTRA_STRING, "ultra_low", ""},
   {"reaction_easy_ms", XAIBOT_EXTRA_INT, "450", ""},
   {"reaction_normal_ms", XAIBOT_EXTRA_INT, "220", ""},
   {"reaction_hard_ms", XAIBOT_EXTRA_INT, "80", ""},
   {"reaction_impossible_ms", XAIBOT_EXTRA_INT, "20", ""},
   {"visible_close_enemy_retarget", XAIBOT_EXTRA_BOOL, "1", ""},
   {"visible_close_enemy_distance", XAIBOT_EXTRA_INT, "640", ""},
   {"strategy_easy", XAIBOT_EXTRA_STRING, "low", ""},
   {"strategy_normal", XAIBOT_EXTRA_STRING, "medium", ""},
   {"strategy_hard", XAIBOT_EXTRA_STRING, "high", ""},
   {"strategy_impossible", XAIBOT_EXTRA_STRING, "extreme", ""},
   {"team_detect_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"team_friendly_target_block", XAIBOT_EXTRA_BOOL, "1", ""},
   {"team_friendly_fire_line_check", XAIBOT_EXTRA_BOOL, "1", ""},
   {"team_assist_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"team_assist_min_helpers", XAIBOT_EXTRA_INT, "1", ""},
   {"team_assist_radius", XAIBOT_EXTRA_INT, "1800", ""},
   {"team_objective_spread", XAIBOT_EXTRA_BOOL, "1", ""},
   {"team_friendly_fire_avoidance", XAIBOT_EXTRA_BOOL, "1", ""},
   {"team_follow_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"map_spread_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"sector_roam_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"sector_overcrowd_limit", XAIBOT_EXTRA_INT, "4", ""},
   {"combat_cluster_avoidance", XAIBOT_EXTRA_BOOL, "1", ""},
   {"objective_roam_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"objective_button_seek_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"flank_behavior_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"button_use_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"elevator_use_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"door_use_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"mounted_weapon_use_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"use_key_hold_seconds", XAIBOT_EXTRA_FLOAT, "0.35", ""},
   {"use_retry_count", XAIBOT_EXTRA_INT, "2", ""},
   {"use_cooldown_seconds", XAIBOT_EXTRA_FLOAT, "2.0", ""},
   {"ladder_alignment_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"ladder_side_speed_scale", XAIBOT_EXTRA_FLOAT, "0", ""},
   {"environment_mounted_weapons_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"environment_use_cooldown_seconds", XAIBOT_EXTRA_FLOAT, "2.0", ""},
   {"hazard_awareness_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_response_immediate", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_survival_overrides_combat", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_countdown_estimate_seconds", XAIBOT_EXTRA_INT, "60", ""},
   {"hazard_emergency_seconds", XAIBOT_EXTRA_INT, "10", ""},
   {"hazard_last_resort_seconds", XAIBOT_EXTRA_INT, "5", ""},
   {"hazard_escape_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_safe_zone_search", XAIBOT_EXTRA_BOOL, "1", ""},
   {"crossfire_nuke_awareness", XAIBOT_EXTRA_BOOL, "1", ""},
   {"crossfire_bunker_priority", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_escape_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_escape_last_resort_seconds", XAIBOT_EXTRA_INT, "5", ""},
   {"hazard_escape_deadline_seconds", XAIBOT_EXTRA_INT, "10", ""},
   {"hazard_kill_credit_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_credit_window_seconds", XAIBOT_EXTRA_INT, "75", ""},
   {"hazard_credit_team_mode", XAIBOT_EXTRA_STRING, "team", ""},
   {"hazard_credit_ignore_same_team", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_credit_allow_bot_activator", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_credit_allow_human_activator", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hazard_credit_debug", XAIBOT_EXTRA_BOOL, "0", ""},
   {"gauss_ai_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_charge_attack_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_wall_penetration_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_wall_penetration_min_difficulty", XAIBOT_EXTRA_STRING, "hard", ""},
   {"gauss_strategic_movement_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_jump_min_health", XAIBOT_EXTRA_INT, "60", ""},
   {"gauss_jump_cooldown_seconds", XAIBOT_EXTRA_INT, "8", ""},
   {"gauss_jump_only_for_objective", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_hazard_escape_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_overcharge_safety", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_movement_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_self_damage_safety", XAIBOT_EXTRA_BOOL, "1", ""},
   {"weapon_mods_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"weapon_mod_shotgun_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"shotgun_secondary_fire_delay_scale", XAIBOT_EXTRA_FLOAT, "0.40", ""},
   {"shotgun_reload_time_scale", XAIBOT_EXTRA_FLOAT, "0.40", ""},
   {"weapon_mod_hornet_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"hornet_fire_delay_scale", XAIBOT_EXTRA_FLOAT, "0.40", ""},
   {"weapon_mod_rpg_ammo_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"rpg_max_reserve_ammo", XAIBOT_EXTRA_INT, "20", ""},
   {"rpg_total_ammo_with_loaded", XAIBOT_EXTRA_INT, "21", ""},
   {"weapon_mod_gauss_ammo_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"gauss_max_ammo", XAIBOT_EXTRA_INT, "200", ""},
   {"weapon_mod_glock_damage_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"glock_damage_scale", XAIBOT_EXTRA_FLOAT, "1.05", ""},
   {"weapon_mod_crossbow_damage_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"crossbow_damage_scale", XAIBOT_EXTRA_FLOAT, "1.05", ""},
   {"crossbow_normal_bolt_mode", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_crossbow_normal_bolt_mode", XAIBOT_EXTRA_STRING, "auto", ""},
   {"weapon_mod_9mmar_grenade_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"9mmar_grenade_fire_delay_scale", XAIBOT_EXTRA_FLOAT, "0.70", ""},
   {"weapon_mod_satchel_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"satchel_deploy_delay_scale", XAIBOT_EXTRA_FLOAT, "0.55", ""},
   {"bhop_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"player_bhop_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bhop_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bhop_autojump", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bhop_air_control", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bhop_speed_gain_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bhop_micro_boost_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bhop_micro_boost_visible_amount", XAIBOT_EXTRA_STRING, "very_low", ""},
   {"bhop_micro_boost_scale", XAIBOT_EXTRA_FLOAT, "1.035", ""},
   {"bhop_micro_boost_max_velocity", XAIBOT_EXTRA_FLOAT, "1.25", ""},
   {"bhop_speed_cap_scale", XAIBOT_EXTRA_FLOAT, "1.35", ""},
   {"bot_strafe_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bunny_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_air_strafe_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_bunny_auto_rejump", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bunny_duck_timing", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bunny_speed_cap", XAIBOT_EXTRA_FLOAT, "1.35", ""},
   {"bot_bunny_min_goal_distance", XAIBOT_EXTRA_INT, "900", ""},
   {"bot_bunny_disable_near_use", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bunny_disable_on_ladder", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bunny_disable_on_elevator", XAIBOT_EXTRA_BOOL, "1", ""},
   {"player_strafe_assist_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_bhop_strategic_only", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bhop_min_goal_distance", XAIBOT_EXTRA_INT, "900", ""},
   {"bot_bhop_combat_dodge_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_bhop_hazard_escape_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bhop_max_speed_scale", XAIBOT_EXTRA_FLOAT, "1.35", ""},
   {"bhop_skill_required", XAIBOT_EXTRA_STRING, "normal", ""},
   {"bot_cheat_weapons_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_skin_random_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_cosmetics_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_hat_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_cape_enabled", XAIBOT_EXTRA_BOOL, "0", ""},
   {"bot_cosmetic_precache_safe", XAIBOT_EXTRA_BOOL, "1", ""},
   {"item_strategy_enabled", XAIBOT_EXTRA_BOOL, "1", ""},
   {"item_cover_before_pickup", XAIBOT_EXTRA_BOOL, "1", ""},
   {"item_hazard_avoidance", XAIBOT_EXTRA_BOOL, "1", ""},
   {"weapon_switch_cooldown_seconds", XAIBOT_EXTRA_FLOAT, "0.35", ""},
   {"bot_spawn_batch_limit", XAIBOT_EXTRA_INT, "8", ""},
   {"bot_mass_spawn_safe_mode", XAIBOT_EXTRA_BOOL, "1", ""},
   {"bot_name_unique_mode", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"human_admin_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"human_admin_steamids", XAIBOT_EXTRA_STRING, "", ""}
   ,{"human_admin_names", XAIBOT_EXTRA_STRING, "", ""}
   ,{"human_admin_name_fallback", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_admin_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_admin_allow_listen_server_host", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_admin_allow_nick_only_offline", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_admin_allow_nick_only_online", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_admin_steamids", XAIBOT_EXTRA_STRING, "", ""}
   ,{"xai_admin_account_ids", XAIBOT_EXTRA_STRING, "", ""}
   ,{"xai_admin_names_offline", XAIBOT_EXTRA_STRING, "", ""}
   ,{"xai_developer_debug_enabled", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"moderator_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"moderator_steamids", XAIBOT_EXTRA_STRING, "", ""}
   ,{"moderator_names", XAIBOT_EXTRA_STRING, "", ""}
   ,{"xai_moderator_steamids", XAIBOT_EXTRA_STRING, "", ""}
   ,{"xai_moderator_account_ids", XAIBOT_EXTRA_STRING, "", ""}
   ,{"xai_moderator_names_offline", XAIBOT_EXTRA_STRING, "", ""}
   ,{"moderator_bot_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"admin_max_ban_minutes", XAIBOT_EXTRA_INT, "1440", ""}
   ,{"admin_max_chat_penalty_minutes", XAIBOT_EXTRA_INT, "1440", ""}
   ,{"permanent_ban_enabled", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"admin_action_log_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_login_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_accounts_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_auto_register", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_auto_login", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_display_names_from_profile", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_guest_alias_fallback", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_account_state_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_economy_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_coin_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_coin_start_amount", XAIBOT_EXTRA_INT, "100", ""}
   ,{"xai_coin_kill_reward", XAIBOT_EXTRA_INT, "10", ""}
   ,{"xai_coin_assist_reward", XAIBOT_EXTRA_INT, "4", ""}
   ,{"xai_coin_objective_reward", XAIBOT_EXTRA_INT, "25", ""}
   ,{"xai_coin_event_reward", XAIBOT_EXTRA_INT, "50", ""}
   ,{"xai_coin_teamkill_reward", XAIBOT_EXTRA_INT, "0", ""}
   ,{"xai_coin_anti_farm_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_shop_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_shop_bots_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_shop_admin_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_shop_moderator_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_shop_trails_enabled", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_shop_lasers_enabled", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_shop_max_health", XAIBOT_EXTRA_INT, "250", ""}
   ,{"xai_shop_max_armor", XAIBOT_EXTRA_INT, "250", ""}
   ,{"bot_shop_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"bot_shop_min_interval_seconds", XAIBOT_EXTRA_INT, "20", ""}
   ,{"bot_shop_max_purchase_per_life", XAIBOT_EXTRA_INT, "2", ""}
   ,{"bot_shop_allow_admin_items", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_spawn_shield_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_spawn_shield_seconds", XAIBOT_EXTRA_FLOAT, "5", ""}
   ,{"xai_spawn_shield_humans", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_spawn_shield_bots", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_spawn_shield_disable_on_attack", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_spawn_shield_disable_on_use", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_spawn_shield_visual_glow", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_spawn_shield_max_seconds", XAIBOT_EXTRA_FLOAT, "15", ""}
   ,{"xai_hud_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hud_update_interval", XAIBOT_EXTRA_FLOAT, "1.0", ""}
   ,{"xai_hud_show_coin", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hud_show_account", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hud_show_team", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hud_show_hazard", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hud_show_shield", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hazard_shield_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_hazard_shield_duration_seconds", XAIBOT_EXTRA_INT, "45", ""}
   ,{"xai_glow_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_events_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_battleground_enabled", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_battleground_auto_start", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_battleground_team_size", XAIBOT_EXTRA_INT, "5", ""}
   ,{"xai_battleground_auto_expand_teams", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_battleground_auto_fill_bots", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_battleground_team_glow", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_battleground_scoreboard_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_battleground_hud_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"state_atomic_writes", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"state_max_file_size", XAIBOT_EXTRA_INT, "65536", ""}
   ,{"state_backup_corrupt_json", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"state_write_queue_limit", XAIBOT_EXTRA_INT, "32", ""}
   ,{"xai_bot_reserve_human_slots", XAIBOT_EXTRA_INT, "2", ""}
   ,{"xai_bot_auto_kick_for_humans", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_never_kick_humans", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_bot_reserve_applies_to_spawn_queue", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_corpse_cleanup_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_corpse_cleanup_delay_seconds", XAIBOT_EXTRA_INT, "3", ""}
   ,{"xai_corpse_cleanup_bots", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_corpse_cleanup_players", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_security_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_security_enforcement", XAIBOT_EXTRA_STRING, "log", ""}
   ,{"xai_command_rate_limit_per_10s", XAIBOT_EXTRA_INT, "12", ""}
   ,{"xai_chat_rate_limit_per_10s", XAIBOT_EXTRA_INT, "8", ""}
   ,{"remember_me_days", XAIBOT_EXTRA_INT, "30", ""}
   ,{"event_min_duration_minutes", XAIBOT_EXTRA_INT, "1", ""}
   ,{"event_max_duration_minutes", XAIBOT_EXTRA_INT, "10080", ""}
   ,{"xai_messagebox_export_enabled", XAIBOT_EXTRA_BOOL, "1", ""}
   ,{"xai_messagebox_tmpfiles_upload_enabled", XAIBOT_EXTRA_BOOL, "0", ""}
   ,{"xai_messagebox_export_max_messages", XAIBOT_EXTRA_INT, "1000", ""}
   ,{"xai_messagebox_export_max_bytes", XAIBOT_EXTRA_INT, "1048576", ""}
   ,{"xai_messagebox_export_admin_notify_on_fail", XAIBOT_EXTRA_BOOL, "1", ""}
};

#define XAIBOT_EXTRA_CONFIG_COUNT ((int)(sizeof(g_extra_config) / sizeof(g_extra_config[0])))

static int parse_bool(const char *value);

static int authority_token_valid(const char *key,
                                 const char *token)
{
   int i;
   int colons = 0;
   if (!token || !token[0]) return 0;
   if (strstr(key, "account_ids"))
   {
      for (i = 0; token[i]; ++i)
         if (!isdigit((unsigned char)token[i])) return 0;
      return i <= 10 && strtoul(token, NULL, 10) > 0;
   }
   if (strstr(key, "steamids"))
   {
      if (strnicmp(token, "STEAM_", 6) &&
          strnicmp(token, "VALVE_", 6))
         return 0;
      for (i = 6; token[i]; ++i)
      {
         if (token[i] == ':') ++colons;
         else if (!isdigit((unsigned char)token[i])) return 0;
      }
      return colons == 2;
   }
   return 1;
}

static void authority_list_warn_invalid(const char *key,
                                        const char *value)
{
   const char *p = value;
   if (!key || !value ||
       (!strstr(key, "steamids") &&
        !strstr(key, "account_ids")))
      return;
   while (*p)
   {
      char token[96];
      int used = 0;
      while (*p == ' ' || *p == '\t' ||
             *p == ';' || *p == ',') ++p;
      while (*p && *p != ';' && *p != ',' &&
             !isspace((unsigned char)*p) &&
             used < (int)sizeof(token) - 1)
         token[used++] = *p++;
      token[used] = '\0';
      if (token[0] && !authority_token_valid(key, token))
         fprintf(stderr,
            "XAI warning: invalid %s entry ignored: %s\n",
            key, token);
      while (*p && *p != ';' && *p != ',') ++p;
   }
}

static xaibot_extra_config_t *extra_find(const char *key)
{
   int i;
   if (!key) return NULL;
   for (i = 0; i < XAIBOT_EXTRA_CONFIG_COUNT; ++i)
      if (!stricmp(g_extra_config[i].key, key))
         return &g_extra_config[i];
   return NULL;
}

static void extra_reset(void)
{
   int i;
   for (i = 0; i < XAIBOT_EXTRA_CONFIG_COUNT; ++i)
      safe_strcopy(g_extra_config[i].value, sizeof(g_extra_config[i].value),
                   g_extra_config[i].default_value);
}

static int extra_set_text(const char *key, const char *value)
{
   xaibot_extra_config_t *entry = extra_find(key);
   char normalized[512];
   char *end = NULL;
   long integer_value;
   double float_value;
   int i;
   if (!entry || !value) return 0;
   normalized[0] = '\0';
   if (entry->type == XAIBOT_EXTRA_BOOL)
      safevoid_snprintf(normalized, sizeof(normalized), "%d",
                        parse_bool(value) ? 1 : 0);
   else if (entry->type == XAIBOT_EXTRA_INT)
   {
      integer_value = strtol(value, &end, 10);
      if (end == value)
         integer_value = strtol(entry->default_value, NULL, 10);
      if (integer_value < -1000000L) integer_value = -1000000L;
      if (integer_value > 1000000L) integer_value = 1000000L;
      safevoid_snprintf(normalized, sizeof(normalized), "%ld",
                        integer_value);
   }
   else if (entry->type == XAIBOT_EXTRA_FLOAT)
   {
      float_value = strtod(value, &end);
      if (end == value || float_value != float_value)
         float_value = strtod(entry->default_value, NULL);
      if (float_value < -10000.0) float_value = -10000.0;
      if (float_value > 10000.0) float_value = 10000.0;
      safevoid_snprintf(normalized, sizeof(normalized), "%.4g",
                        float_value);
   }
   else
   {
      safe_strcopy(normalized, sizeof(normalized), value);
      if (normalized[0] == '"' &&
          strlen(normalized) >= 2 &&
          normalized[strlen(normalized) - 1] == '"')
      {
         memmove(normalized, normalized + 1,
                 strlen(normalized));
         normalized[strlen(normalized) - 1] = '\0';
      }
      for (i = 0; normalized[i]; ++i)
         if ((unsigned char)normalized[i] < 32)
            normalized[i] = ' ';
      authority_list_warn_invalid(key, normalized);
   }
   safe_strcopy(entry->value, sizeof(entry->value), normalized);
   return 1;
}

static void debug_printf(const char *fmt, ...)
{
   va_list ap;
   if (!g_debug) return;
   va_start(ap, fmt);
   vfprintf(stdout, fmt, ap);
   va_end(ap);
}

static void trim_inplace(char *s)
{
   if (!s) return;
   char *p = s;
   while (*p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
   if (p != s) memmove(s, p, strlen(p) + 1);
   int len = (int)strlen(s);
   while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) s[--len] = '\0';
}

static void set_default_values(void)
{
   extra_reset();
   safe_strcopy(g_language, sizeof(g_language), "tr");
   g_xaibot_enabled = 1;
   g_ai_chat_enabled = 1;
   g_local_fallback_enabled = 1;
   g_menu_enabled = 1;
   g_xai_system_platform_services = 0;
   g_menu_hint_enabled = 1;
   g_debug = 0;
   g_groq_enabled = 0;
   g_groq_bridge_enabled = 1;
   g_bot_banter_enabled = 1;
   g_personality_enabled = 1;
   g_emotion_enabled = 1;
   g_atmosphere_enabled = 1;
   g_dynamic_difficulty_enabled = 0;
   g_respond_to_kills = 1;
   g_respond_to_deaths = 1;
   g_respond_to_low_health = 1;
   g_idle_chatter_enabled = 1;
   g_player_chat_response_enabled = 1;
   g_map_location_comments_enabled = 1;
   g_personality_intensity_enabled = 1;
   g_global_chat_cooldown = 10;
   g_per_bot_chat_cooldown = 5;
   g_per_event_chat_cooldown = 8;
   g_max_messages_per_minute = 10;
   g_duplicate_suppression_enabled = 1;
   g_emergency_mute_ai_chat = 0;
   g_pro_behavior_enabled = 0;
   g_classic_legacy_style_enabled = 0;
   g_classic_akimbot_style_enabled = 0;
   g_humanlike_mistakes_enabled = 1;
   g_weapon_intelligence_enabled = 1;
   g_stuck_recovery_enabled = 1;
   g_random_personality_enabled = 1;
   g_rivalry_enabled = 1;
   g_fear_enabled = 1;
   g_frustration_enabled = 1;
   g_revenge_memory_enabled = 1;
   g_help_requests_enabled = 1;
   g_tactical_radio_enabled = 1;
   g_bot_jokes_enabled = 1;
   g_rivalry_conversations_enabled = 1;
   g_personality_intensity = 1.0f;
   g_atmosphere_intensity = 1.0f;
   g_emotional_memory_duration = 20.0f;
   g_aggression_modifier = 1.0f;
   g_reaction_modifier = 1.0f;
   g_dodge_frequency = 0.35f;
   g_retreat_health_threshold = 25;
   safe_strcopy(g_gameplay_profile, sizeof(g_gameplay_profile), "normal");
   safe_strcopy(g_groq_key_path, sizeof(g_groq_key_path), "groq-api-key.json");
   safe_strcopy(g_groq_model, sizeof(g_groq_model), "llama-3.1-8b-instant");
   g_groq_timeout = 10;
   g_groq_max_retries = 1;
   g_groq_max_prompt_length = 1200;
   g_groq_max_response_length = 160;
   g_groq_temperature = 0.8f;
   g_banter_frequency = 1;
   g_banter_min_delay = 15;
   g_auto_spawn_bots = 0;
   g_auto_spawn_count = 0;
   g_auto_fill_server = 0;
   g_target_bot_count = 0;
   g_manual_bot_control = 1;
   g_bot_spawn_delay_seconds = 2.0f;
   g_bot_spawn_after_map_start_seconds = 5.0f;
   g_classic_chat_enabled = 0;
   g_fallback_chat_enabled = 1;
   g_xaibot_chat_enabled = 1;
   g_chat_rate_limit_enabled = 1;
   g_chat_global_cooldown_seconds = 8;
   g_chat_per_bot_cooldown_seconds = 25;
   g_chat_category_cooldown_seconds = 15;
   g_chat_max_recent_lines = 16;
   g_chat_anti_repeat_cache = 1;
   g_chat_react_to_kills = 1;
   g_chat_react_to_deaths = 1;
   g_chat_react_to_player_join = 1;
   g_chat_react_to_low_health = 1;
   g_chat_react_to_teamplay = 1;
   g_groq_debug = 0;
   g_log_level = 1;
   g_allow_legacy_cfg_bot_spawn = 0;
   g_last_legacy_cfg_bot_spawn_attempt = 0;
   safe_strcopy(g_startup_spawn_decision, sizeof(g_startup_spawn_decision), "pending");
   g_startup_spawn_blocked_count = 0;
   safe_strcopy(g_config_path, sizeof(g_config_path), "addons/xai-system/configs/bot-engine.cfg");
   safe_strcopy(g_combat_profile, sizeof(g_combat_profile), "balanced");
   safe_strcopy(g_movement_profile, sizeof(g_movement_profile), "natural");
   g_teamplay_support_enabled = 1;
   g_weapon_ai_enabled = 1;
   g_weapon_pickup_scoring = 1;
   g_weapon_switch_scoring = 1;
   g_weapon_low_ammo_behavior = 1;
   g_weapon_prefer_stronger_pickups = 1;
   g_weapon_allow_drop_weak = 0;
   g_weapon_debug = 0;
   g_respawn_loadout_enabled = 1;
   g_respawn_loadout_randomize = 1;
   g_respawn_loadout_give_armor_chance = 25;
   g_respawn_loadout_give_grenade_chance = 20;
   g_respawn_loadout_strong_weapon_chance = 15;
   g_respawn_loadout_ammo_multiplier = 1.0f;
   safe_strcopy(g_respawn_loadout_profile, sizeof(g_respawn_loadout_profile), "dengeli");
   g_combat_ai_enabled = 1;
   safe_strcopy(g_combat_profile_name, sizeof(g_combat_profile_name), "dengeli");
   g_combat_skill = 0.65f;
   g_combat_reaction_min_ms = 120;
   g_combat_reaction_max_ms = 420;
   g_combat_strafe = 1;
   g_combat_retreat_low_health = 1;
   g_combat_seek_weapon_when_weak = 1;
   g_combat_seek_ammo_when_low = 1;
   g_combat_seek_health_when_low = 1;
   g_combat_memory_seconds = 6;
   g_combat_flanking = 1;
   g_combat_debug = 0;
   g_teamplay_auto_detect = 1;
   g_team_balance_bots = 1;
   g_friendly_fire_avoidance = 1;
   g_team_support_behavior = 1;
   g_movement_stuck_recovery = 1;
   g_movement_item_priority = 1;
   g_movement_danger_memory = 1;
   g_environment_use_enabled = 0;
   g_environment_buttons_enabled = 0;
   g_environment_lifts_enabled = 0;
   g_environment_doors_enabled = 0;
   g_environment_health_stations_enabled = 0;
   g_environment_hev_stations_enabled = 0;
}

static int parse_bool(const char *value)
{
   if (!value || !value[0]) return 0;
   if (!stricmp(value, "on") || !stricmp(value, "true") || !stricmp(value, "1") || !stricmp(value, "yes")) return 1;
   return atoi(value) != 0;
}

static void apply_int_value(const char *key, const char *value)
{
   int parsed = atoi(value);
   if (!stricmp(key, "global_chat_cooldown")) g_global_chat_cooldown = parsed;
   else if (!stricmp(key, "chat_global_cooldown_seconds")) g_chat_global_cooldown_seconds = parsed;
   else if (!stricmp(key, "chat_per_bot_cooldown_seconds")) g_chat_per_bot_cooldown_seconds = parsed;
   else if (!stricmp(key, "chat_category_cooldown_seconds")) g_chat_category_cooldown_seconds = parsed;
   else if (!stricmp(key, "chat_max_recent_lines")) g_chat_max_recent_lines = parsed;
   else if (!stricmp(key, "per_bot_chat_cooldown")) g_per_bot_chat_cooldown = parsed;
   else if (!stricmp(key, "per_event_chat_cooldown")) g_per_event_chat_cooldown = parsed;
   else if (!stricmp(key, "max_messages_per_minute")) g_max_messages_per_minute = parsed;
   else if (!stricmp(key, "groq_timeout")) g_groq_timeout = parsed;
   else if (!stricmp(key, "groq_max_retries")) g_groq_max_retries = parsed;
   else if (!stricmp(key, "groq_max_prompt_length")) g_groq_max_prompt_length = parsed;
   else if (!stricmp(key, "groq_max_response_length")) g_groq_max_response_length = parsed;
   else if (!stricmp(key, "retreat_health_threshold")) g_retreat_health_threshold = parsed;
   else if (!stricmp(key, "banter_frequency")) g_banter_frequency = parsed;
   else if (!stricmp(key, "banter_min_delay")) g_banter_min_delay = parsed;
   else if (!stricmp(key, "auto_spawn_count")) g_auto_spawn_count = parsed;
   else if (!stricmp(key, "target_bot_count")) g_target_bot_count = parsed;
   else if (!stricmp(key, "log_level")) g_log_level = parsed;
}

static void apply_float_value(const char *key, const char *value)
{
   float parsed = (float)atof(value);
   if (!stricmp(key, "personality_intensity")) g_personality_intensity = parsed;
   else if (!stricmp(key, "atmosphere_intensity")) g_atmosphere_intensity = parsed;
   else if (!stricmp(key, "emotional_memory_duration")) g_emotional_memory_duration = parsed;
   else if (!stricmp(key, "aggression_modifier")) g_aggression_modifier = parsed;
   else if (!stricmp(key, "reaction_modifier")) g_reaction_modifier = parsed;
   else if (!stricmp(key, "dodge_frequency")) g_dodge_frequency = parsed;
   else if (!stricmp(key, "groq_temperature")) g_groq_temperature = parsed;
   else if (!stricmp(key, "bot_spawn_delay_seconds")) g_bot_spawn_delay_seconds = parsed;
   else if (!stricmp(key, "bot_spawn_after_map_start_seconds")) g_bot_spawn_after_map_start_seconds = parsed;
   else if (!stricmp(key, "respawn_loadout_ammo_multiplier")) g_respawn_loadout_ammo_multiplier = parsed;
   else if (!stricmp(key, "combat_skill")) g_combat_skill = parsed;
}

static void apply_bool_value(const char *key, const char *value)
{
   int parsed = parse_bool(value);
   if (!stricmp(key, "xai_enabled") || !stricmp(key, "xaibot_enabled")) g_xaibot_enabled = parsed;
   else if (!stricmp(key, "ai_chat_enabled")) g_ai_chat_enabled = parsed;
   else if (!stricmp(key, "local_fallback_enabled")) g_local_fallback_enabled = parsed;
    else if (!stricmp(key, "menu_enabled")) g_menu_enabled = parsed;
    else if (!stricmp(key, "xai_system_platform_services")) g_xai_system_platform_services = parsed;
   else if (!stricmp(key, "menu_hint_enabled")) g_menu_hint_enabled = parsed;
   else if (!stricmp(key, "debug")) g_debug = parsed;
   else if (!stricmp(key, "groq_enabled")) g_groq_enabled = parsed;
   else if (!stricmp(key, "groq_bridge_enabled")) g_groq_bridge_enabled = parsed;
   else if (!stricmp(key, "respond_to_kills")) g_respond_to_kills = parsed;
   else if (!stricmp(key, "respond_to_deaths")) g_respond_to_deaths = parsed;
   else if (!stricmp(key, "respond_to_low_health")) g_respond_to_low_health = parsed;
   else if (!stricmp(key, "idle_chatter_enabled")) g_idle_chatter_enabled = parsed;
   else if (!stricmp(key, "player_chat_response_enabled")) g_player_chat_response_enabled = parsed;
   else if (!stricmp(key, "map_location_comments_enabled")) g_map_location_comments_enabled = parsed;
   else if (!stricmp(key, "personality_enabled")) g_personality_enabled = parsed;
   else if (!stricmp(key, "emotion_enabled")) g_emotion_enabled = parsed;
   else if (!stricmp(key, "atmosphere_enabled")) g_atmosphere_enabled = parsed;
   else if (!stricmp(key, "dynamic_difficulty_enabled")) g_dynamic_difficulty_enabled = parsed;
   else if (!stricmp(key, "bot_banter_enabled")) g_bot_banter_enabled = parsed;
   else if (!stricmp(key, "help_requests_enabled")) g_help_requests_enabled = parsed;
   else if (!stricmp(key, "tactical_radio_enabled")) g_tactical_radio_enabled = parsed;
   else if (!stricmp(key, "bot_jokes_enabled")) g_bot_jokes_enabled = parsed;
   else if (!stricmp(key, "rivalry_conversations_enabled")) g_rivalry_conversations_enabled = parsed;
   else if (!stricmp(key, "duplicate_suppression_enabled")) g_duplicate_suppression_enabled = parsed;
   else if (!stricmp(key, "emergency_mute_ai_chat")) g_emergency_mute_ai_chat = parsed;
   else if (!stricmp(key, "pro_behavior_enabled")) g_pro_behavior_enabled = parsed;
   else if (!stricmp(key, "classic_legacy_style_enabled")) g_classic_legacy_style_enabled = parsed;
   else if (!stricmp(key, "classic_akimbot_style_enabled")) g_classic_akimbot_style_enabled = parsed;
   else if (!stricmp(key, "humanlike_mistakes_enabled")) g_humanlike_mistakes_enabled = parsed;
   else if (!stricmp(key, "weapon_intelligence_enabled")) g_weapon_intelligence_enabled = parsed;
   else if (!stricmp(key, "stuck_recovery_enabled")) g_stuck_recovery_enabled = parsed;
   else if (!stricmp(key, "random_personality_enabled")) g_random_personality_enabled = parsed;
   else if (!stricmp(key, "rivalry_enabled")) g_rivalry_enabled = parsed;
   else if (!stricmp(key, "fear_enabled")) g_fear_enabled = parsed;
   else if (!stricmp(key, "frustration_enabled")) g_frustration_enabled = parsed;
   else if (!stricmp(key, "revenge_memory_enabled")) g_revenge_memory_enabled = parsed;
   else if (!stricmp(key, "auto_spawn_bots")) g_auto_spawn_bots = parsed;
   else if (!stricmp(key, "auto_fill_server")) g_auto_fill_server = parsed;
   else if (!stricmp(key, "allow_legacy_cfg_bot_spawn")) g_allow_legacy_cfg_bot_spawn = parsed;
   else if (!stricmp(key, "manual_bot_control")) g_manual_bot_control = parsed;
   else if (!stricmp(key, "classic_chat_enabled")) g_classic_chat_enabled = parsed;
   else if (!stricmp(key, "fallback_chat_enabled")) g_fallback_chat_enabled = parsed;
   else if (!stricmp(key, "xai_chat_enabled") || !stricmp(key, "xaibot_chat_enabled")) g_xaibot_chat_enabled = parsed;
   else if (!stricmp(key, "chat_rate_limit_enabled")) g_chat_rate_limit_enabled = parsed;
   else if (!stricmp(key, "chat_anti_repeat_cache")) g_chat_anti_repeat_cache = parsed;
   else if (!stricmp(key, "chat_react_to_kills")) g_chat_react_to_kills = parsed;
   else if (!stricmp(key, "chat_react_to_deaths")) g_chat_react_to_deaths = parsed;
   else if (!stricmp(key, "chat_react_to_player_join")) g_chat_react_to_player_join = parsed;
   else if (!stricmp(key, "chat_react_to_low_health")) g_chat_react_to_low_health = parsed;
   else if (!stricmp(key, "chat_react_to_teamplay")) g_chat_react_to_teamplay = parsed;
   else if (!stricmp(key, "groq_debug")) g_groq_debug = parsed;
   else if (!stricmp(key, "teamplay_support_enabled")) g_teamplay_support_enabled = parsed;
   else if (!stricmp(key, "weapon_ai_enabled")) g_weapon_ai_enabled = parsed;
   else if (!stricmp(key, "weapon_pickup_scoring")) g_weapon_pickup_scoring = parsed;
   else if (!stricmp(key, "weapon_switch_scoring")) g_weapon_switch_scoring = parsed;
   else if (!stricmp(key, "weapon_low_ammo_behavior")) g_weapon_low_ammo_behavior = parsed;
   else if (!stricmp(key, "weapon_prefer_stronger_pickups")) g_weapon_prefer_stronger_pickups = parsed;
   else if (!stricmp(key, "weapon_allow_drop_weak")) g_weapon_allow_drop_weak = parsed;
   else if (!stricmp(key, "weapon_debug")) g_weapon_debug = parsed;
   else if (!stricmp(key, "respawn_loadout_enabled")) g_respawn_loadout_enabled = parsed;
   else if (!stricmp(key, "respawn_loadout_randomize")) g_respawn_loadout_randomize = parsed;
   else if (!stricmp(key, "combat_ai_enabled")) g_combat_ai_enabled = parsed;
   else if (!stricmp(key, "combat_strafe")) g_combat_strafe = parsed;
   else if (!stricmp(key, "combat_retreat_low_health")) g_combat_retreat_low_health = parsed;
   else if (!stricmp(key, "combat_seek_weapon_when_weak")) g_combat_seek_weapon_when_weak = parsed;
   else if (!stricmp(key, "combat_seek_ammo_when_low")) g_combat_seek_ammo_when_low = parsed;
   else if (!stricmp(key, "combat_seek_health_when_low")) g_combat_seek_health_when_low = parsed;
   else if (!stricmp(key, "combat_flanking")) g_combat_flanking = parsed;
   else if (!stricmp(key, "combat_debug")) g_combat_debug = parsed;
   else if (!stricmp(key, "teamplay_auto_detect")) g_teamplay_auto_detect = parsed;
   else if (!stricmp(key, "team_balance_bots")) g_team_balance_bots = parsed;
   else if (!stricmp(key, "friendly_fire_avoidance")) g_friendly_fire_avoidance = parsed;
   else if (!stricmp(key, "team_support_behavior")) g_team_support_behavior = parsed;
   else if (!stricmp(key, "movement_stuck_recovery")) g_movement_stuck_recovery = parsed;
   else if (!stricmp(key, "movement_item_priority")) g_movement_item_priority = parsed;
   else if (!stricmp(key, "movement_danger_memory")) g_movement_danger_memory = parsed;
   else if (!stricmp(key, "environment_use_enabled")) g_environment_use_enabled = parsed;
   else if (!stricmp(key, "environment_buttons_enabled")) g_environment_buttons_enabled = parsed;
   else if (!stricmp(key, "environment_lifts_enabled")) g_environment_lifts_enabled = parsed;
   else if (!stricmp(key, "environment_doors_enabled")) g_environment_doors_enabled = parsed;
   else if (!stricmp(key, "environment_health_stations_enabled")) g_environment_health_stations_enabled = parsed;
   else if (!stricmp(key, "environment_hev_stations_enabled")) g_environment_hev_stations_enabled = parsed;
}

static void apply_string_value(const char *key, const char *value)
{
   if (!value || !value[0]) return;
   if (!stricmp(key, "language"))
   {
      if (!stricmp(value, "tr") || !stricmp(value, "en"))
         safe_strcopy(g_language, sizeof(g_language), value);
      else
         safe_strcopy(g_language, sizeof(g_language), "tr");
   }
   else if (!stricmp(key, "gameplay_profile"))
      safe_strcopy(g_gameplay_profile, sizeof(g_gameplay_profile), value);
   else if (!stricmp(key, "groq_key_path"))
      safe_strcopy(g_groq_key_path, sizeof(g_groq_key_path), value);
   else if (!stricmp(key, "groq_model"))
      safe_strcopy(g_groq_model, sizeof(g_groq_model), value);
   else if (!stricmp(key, "combat_profile"))
      safe_strcopy(g_combat_profile, sizeof(g_combat_profile), value);
   else if (!stricmp(key, "movement_profile"))
      safe_strcopy(g_movement_profile, sizeof(g_movement_profile), value);
   else if (!stricmp(key, "respawn_loadout_profile"))
      safe_strcopy(g_respawn_loadout_profile, sizeof(g_respawn_loadout_profile), value);
   else if (!stricmp(key, "combat_profile_name"))
      safe_strcopy(g_combat_profile_name, sizeof(g_combat_profile_name), value);
}

void XaibotConfig_Init(void)
{
   set_default_values();
   XaibotConfig_Reload();
   g_config_initialized = 1;
}

int XaibotConfig_AutoSpawnEnabled(void)
{
   return g_auto_spawn_bots;
}

int XaibotConfig_LegacyCfgBotSpawnAllowed(void)
{
   return g_allow_legacy_cfg_bot_spawn;
}

int XaibotConfig_GetStartupSpawnBlockedCount(void)
{
   return g_startup_spawn_blocked_count;
}

void XaibotConfig_SetStartupSpawnBlockedCount(int count)
{
   g_startup_spawn_blocked_count = count;
}

void XaibotConfig_SetStartupSpawnDecision(const char *decision)
{
   if (!decision || !decision[0])
      safe_strcopy(g_startup_spawn_decision, sizeof(g_startup_spawn_decision), "pending");
   else
      safe_strcopy(g_startup_spawn_decision, sizeof(g_startup_spawn_decision), decision);
}

const char *XaibotConfig_GetStartupSpawnDecision(void)
{
   return g_startup_spawn_decision;
}

const char *XaibotConfig_GetConfigPath(void)
{
   return g_config_path;
}

void XaibotConfig_SetLegacyCfgBotSpawnAllowed(int allowed)
{
   g_allow_legacy_cfg_bot_spawn = allowed;
}

void XaibotConfig_Reload(void)
{
   char path[512];
   char seen_keys[512][96];
   int seen_count = 0;
   int validation_line = 0;
   int invalid = 0;
   g_last_error_line = 0;
   g_last_error_key[0] = '\0';
   safe_strcopy(g_last_error_reason, sizeof(g_last_error_reason), "none");
   safe_strcopy(path, sizeof(path), DEFAULT_CFG_PATH);

   FILE *fp = fopen(path, "r");

   if (!fp)
   {
      g_last_reload_succeeded = 0;
      safe_strcopy(g_last_error_reason, sizeof(g_last_error_reason),
                   "file-open-failed");
      if (!g_config_initialized)
      {
         debug_printf("XAI: config not found at %s, creating defaults\n", path);
         safe_strcopy(g_config_path, sizeof(g_config_path), DEFAULT_CFG_PATH);
         XaibotConfig_Save();
      }
      return;
   }

   /*
    * Validate the whole file before touching live state.  A malformed line,
    * overlong line, empty key/value or duplicate key rejects the candidate
    * and leaves the previous runtime configuration intact.
    */
   {
      char validation[512];
      while (fgets(validation, sizeof(validation), fp))
      {
         char *comment;
         char *eq;
         int i;
         ++validation_line;
         if (!strchr(validation, '\n') && !feof(fp))
         {
            invalid = 1;
            safe_strcopy(g_last_error_reason,
                         sizeof(g_last_error_reason), "line-too-long");
            break;
         }
         comment = strchr(validation, '#');
         if (comment) *comment = '\0';
         trim_inplace(validation);
         if (!validation[0]) continue;
         eq = strchr(validation, '=');
         if (!eq)
         {
            invalid = 1;
            safe_strcopy(g_last_error_reason,
                         sizeof(g_last_error_reason), "missing-equals");
            break;
         }
         *eq = '\0';
         trim_inplace(validation);
         trim_inplace(eq + 1);
         if (!validation[0] ||
             strlen(validation) >= sizeof(seen_keys[0]))
         {
            invalid = 1;
            safe_strcopy(g_last_error_reason,
                         sizeof(g_last_error_reason),
                         validation[0] ? "key-too-long" : "empty-key");
            break;
         }
         safe_strcopy(g_last_error_key, sizeof(g_last_error_key),
                      validation);
         for (i = 0; i < seen_count; ++i)
            if (!stricmp(seen_keys[i], validation))
            {
               invalid = 1;
               safe_strcopy(g_last_error_reason,
                            sizeof(g_last_error_reason), "duplicate-key");
               break;
            }
         if (invalid) break;
         if (seen_count >= 512)
         {
            invalid = 1;
            safe_strcopy(g_last_error_reason,
                         sizeof(g_last_error_reason), "too-many-keys");
            break;
         }
         safe_strcopy(seen_keys[seen_count++],
                      sizeof(seen_keys[0]), validation);
      }
   }
   if (invalid || ferror(fp))
   {
      int read_error = ferror(fp);
      fclose(fp);
      g_last_reload_succeeded = 0;
      g_last_error_line = validation_line;
      if (read_error)
         safe_strcopy(g_last_error_reason,
                      sizeof(g_last_error_reason), "read-error");
      debug_printf("XAI: config candidate rejected at line %d; old state kept\n",
                   validation_line);
      return;
   }
   rewind(fp);
   set_default_values();

   safe_strcopy(g_config_path, sizeof(g_config_path), path);
   debug_printf("XAI: loading config %s\n", path);

   char line[512];
   int lineno = 0;
   while (fgets(line, sizeof(line), fp))
   {
      lineno++;
      char *p = strchr(line, '#');
      if (p) *p = '\0';
      trim_inplace(line);
      if (line[0] == 0) continue;

      char *eq = strchr(line, '=');
      if (!eq) continue;
      *eq = 0;
      char *k = line;
      char *v = eq + 1;
      trim_inplace(k);
      trim_inplace(v);

       if (!stricmp(k, "xai_version"))
          continue;
       else if (extra_set_text(k, v))
          continue;
      else if (!stricmp(k, "language") || !stricmp(k, "gameplay_profile") || !stricmp(k, "groq_key_path") || !stricmp(k, "groq_model") || !stricmp(k, "combat_profile") || !stricmp(k, "movement_profile"))
         apply_string_value(k, v);
       else if (!stricmp(k, "xai_system_platform_services") || !stricmp(k, "xai_enabled") || !stricmp(k, "xaibot_enabled") || !stricmp(k, "ai_chat_enabled") || !stricmp(k, "local_fallback_enabled") || !stricmp(k, "menu_enabled") || !stricmp(k, "menu_hint_enabled") || !stricmp(k, "debug") || !stricmp(k, "groq_enabled") || !stricmp(k, "groq_bridge_enabled") || !stricmp(k, "respond_to_kills") || !stricmp(k, "respond_to_deaths") || !stricmp(k, "respond_to_low_health") || !stricmp(k, "idle_chatter_enabled") || !stricmp(k, "player_chat_response_enabled") || !stricmp(k, "map_location_comments_enabled") || !stricmp(k, "personality_enabled") || !stricmp(k, "emotion_enabled") || !stricmp(k, "atmosphere_enabled") || !stricmp(k, "dynamic_difficulty_enabled") || !stricmp(k, "bot_banter_enabled") || !stricmp(k, "help_requests_enabled") || !stricmp(k, "tactical_radio_enabled") || !stricmp(k, "bot_jokes_enabled") || !stricmp(k, "rivalry_conversations_enabled") || !stricmp(k, "duplicate_suppression_enabled") || !stricmp(k, "emergency_mute_ai_chat") || !stricmp(k, "pro_behavior_enabled") || !stricmp(k, "classic_legacy_style_enabled") || !stricmp(k, "classic_akimbot_style_enabled") || !stricmp(k, "humanlike_mistakes_enabled") || !stricmp(k, "weapon_intelligence_enabled") || !stricmp(k, "stuck_recovery_enabled") || !stricmp(k, "random_personality_enabled") || !stricmp(k, "rivalry_enabled") || !stricmp(k, "fear_enabled") || !stricmp(k, "frustration_enabled") || !stricmp(k, "revenge_memory_enabled") || !stricmp(k, "auto_spawn_bots") || !stricmp(k, "auto_fill_server") || !stricmp(k, "manual_bot_control") || !stricmp(k, "classic_chat_enabled") || !stricmp(k, "fallback_chat_enabled") || !stricmp(k, "xai_chat_enabled") || !stricmp(k, "xaibot_chat_enabled") || !stricmp(k, "chat_rate_limit_enabled") || !stricmp(k, "chat_anti_repeat_cache") || !stricmp(k, "chat_react_to_kills") || !stricmp(k, "chat_react_to_deaths") || !stricmp(k, "chat_react_to_player_join") || !stricmp(k, "chat_react_to_low_health") || !stricmp(k, "chat_react_to_teamplay") || !stricmp(k, "groq_debug") || !stricmp(k, "teamplay_support_enabled"))
         apply_bool_value(k, v);
      else if (!stricmp(k, "allow_legacy_cfg_bot_spawn") ||
               !stricmp(k, "combat_ai_enabled") ||
               !stricmp(k, "combat_retreat_low_health") ||
               !stricmp(k, "combat_seek_weapon_when_weak") ||
               !stricmp(k, "combat_seek_ammo_when_low") ||
               !stricmp(k, "combat_seek_health_when_low") ||
               !stricmp(k, "weapon_ai_enabled") ||
               !stricmp(k, "weapon_pickup_scoring") ||
               !stricmp(k, "weapon_switch_scoring") ||
               !stricmp(k, "weapon_low_ammo_behavior") ||
               !stricmp(k, "weapon_prefer_stronger_pickups") ||
                !stricmp(k, "weapon_debug") ||
                !stricmp(k, "movement_stuck_recovery") ||
                !stricmp(k, "movement_item_priority") ||
                !stricmp(k, "movement_danger_memory") ||
                !stricmp(k, "environment_use_enabled") ||
                !stricmp(k, "environment_buttons_enabled") ||
                !stricmp(k, "environment_lifts_enabled") ||
                !stricmp(k, "environment_doors_enabled") ||
                !stricmp(k, "environment_health_stations_enabled") ||
                !stricmp(k, "environment_hev_stations_enabled") ||
                !stricmp(k, "friendly_fire_avoidance") ||
                !stricmp(k, "team_support_behavior") ||
                !stricmp(k, "team_balance_bots") ||
                !stricmp(k, "teamplay_auto_detect"))
         apply_bool_value(k, v);
      else if (!stricmp(k, "global_chat_cooldown") || !stricmp(k, "per_bot_chat_cooldown") || !stricmp(k, "per_event_chat_cooldown") || !stricmp(k, "max_messages_per_minute") || !stricmp(k, "groq_timeout") || !stricmp(k, "groq_max_retries") || !stricmp(k, "groq_max_prompt_length") || !stricmp(k, "groq_max_response_length") || !stricmp(k, "retreat_health_threshold") || !stricmp(k, "banter_frequency") || !stricmp(k, "banter_min_delay") || !stricmp(k, "auto_spawn_count") || !stricmp(k, "target_bot_count") || !stricmp(k, "chat_global_cooldown_seconds") || !stricmp(k, "chat_per_bot_cooldown_seconds") || !stricmp(k, "chat_category_cooldown_seconds") || !stricmp(k, "chat_max_recent_lines") || !stricmp(k, "log_level"))
         apply_int_value(k, v);
      else if (!stricmp(k, "personality_intensity") || !stricmp(k, "atmosphere_intensity") || !stricmp(k, "emotional_memory_duration") || !stricmp(k, "aggression_modifier") || !stricmp(k, "reaction_modifier") || !stricmp(k, "dodge_frequency") || !stricmp(k, "groq_temperature") || !stricmp(k, "bot_spawn_delay_seconds") || !stricmp(k, "bot_spawn_after_map_start_seconds"))
         apply_float_value(k, v);
      else if (g_debug)
         debug_printf("XAI: unknown config key '%s' line %d\n", k, lineno);
   }

   fclose(fp);

   if (stricmp(g_config_path, path) != 0)
   {
      safe_strcopy(g_config_path, sizeof(g_config_path), DEFAULT_CFG_PATH);
      XaibotConfig_Save();
   }

   if (g_global_chat_cooldown < 0) g_global_chat_cooldown = 0;
   if (g_per_bot_chat_cooldown < 0) g_per_bot_chat_cooldown = 0;
   if (g_per_event_chat_cooldown < 0) g_per_event_chat_cooldown = 0;
   if (g_max_messages_per_minute < 1) g_max_messages_per_minute = 1;
   if (g_groq_timeout < 1) g_groq_timeout = 1;
   if (g_groq_max_retries < 0) g_groq_max_retries = 0;
   if (g_groq_max_prompt_length < 64) g_groq_max_prompt_length = 64;
   if (g_groq_max_response_length < 16) g_groq_max_response_length = 16;
   if (g_banter_frequency < 0) g_banter_frequency = 0;
   if (g_banter_min_delay < 0) g_banter_min_delay = 0;
   g_last_reload_succeeded = 1;
   g_last_error_line = 0;
   g_last_error_key[0] = '\0';
   safe_strcopy(g_last_error_reason, sizeof(g_last_error_reason), "none");
}

int XaibotConfig_LastReloadSucceeded(void)
{
   return g_last_reload_succeeded;
}

int XaibotConfig_LastErrorLine(void)
{
   return g_last_error_line;
}

const char *XaibotConfig_LastErrorKey(void)
{
   return g_last_error_key;
}

const char *XaibotConfig_LastErrorReason(void)
{
   return g_last_error_reason;
}

void XaibotConfig_Save(void)
{
   char path[512];
   char temporary_path[512];
   FILE *fp;
   int write_error;
   int close_error;
   g_last_save_succeeded = 0;
   safe_strcopy(path, sizeof(path), DEFAULT_CFG_PATH);
   safevoid_snprintf(temporary_path, sizeof(temporary_path),
                     "%s.tmp", DEFAULT_CFG_PATH);
   fp = fopen(temporary_path, "w");
   if (!fp) return;

#define XAI_SAVE_BOOL(key) \
   fprintf(fp, key " = %d\n", XaibotConfig_GetBool(key, 0))
#define XAI_SAVE_INT(key) \
   fprintf(fp, key " = %d\n", XaibotConfig_GetInt(key, 0))
#define XAI_SAVE_FLOAT(key) \
   fprintf(fp, key " = %.2f\n", XaibotConfig_GetFloat(key, 0.0f))
#define XAI_SAVE_STRING(key, fallback) \
   fprintf(fp, key " = %s\n", XaibotConfig_GetString(key, fallback))

   fprintf(fp, "# %s master config\n", XAI_VERSION_NAME);
   fprintf(fp, "# This is the only global XAI configuration file.\n");
   fprintf(fp, "xai_version = %s\n", XAI_VERSION_STRING);

   fprintf(fp, "\n# 1. Core\n");
    XAI_SAVE_BOOL("xai_enabled");
    XAI_SAVE_BOOL("xai_system_platform_services");
   XAI_SAVE_STRING("language", "tr");
   XAI_SAVE_BOOL("menu_enabled");
   XAI_SAVE_BOOL("menu_hint_enabled");
   XAI_SAVE_STRING("gameplay_profile", "normal");
   XAI_SAVE_BOOL("xai_safe_mode");
   XAI_SAVE_BOOL("xai_crash_guard_enabled");
   XAI_SAVE_BOOL("xai_debug_startup");
   XAI_SAVE_BOOL("runtime_lazy_init");
   XAI_SAVE_BOOL("xai_online_safe_mode");
   XAI_SAVE_BOOL("xai_rate_limit_enabled");
   XAI_SAVE_BOOL("xai_anti_spam_enabled");

   fprintf(fp, "\n# 2. Install / Legacy Block\n");
   XAI_SAVE_BOOL("strict_xai_single_folder");
   XAI_SAVE_BOOL("legacy_import_enabled");
   XAI_SAVE_BOOL("legacy_path_write_blocked");
   XAI_SAVE_BOOL("allow_legacy_cfg_bot_spawn");

   fprintf(fp, "\n# 3. Groq\n");
   XAI_SAVE_BOOL("groq_enabled");
   XAI_SAVE_BOOL("groq_bridge_enabled");
   XAI_SAVE_BOOL("groq_real_http_enabled");
   XAI_SAVE_BOOL("groq_start_worker_on_demand");
   XAI_SAVE_BOOL("groq_fallback_on_error");
   XAI_SAVE_STRING("groq_key_file", "groq-api-key.json");
   XAI_SAVE_STRING("groq_model", "llama-3.1-8b-instant");
   XAI_SAVE_INT("groq_timeout_seconds");
   XAI_SAVE_INT("groq_max_retries");
   XAI_SAVE_INT("groq_max_prompt_length");
   XAI_SAVE_INT("groq_max_response_length");
   XAI_SAVE_FLOAT("groq_temperature");
   XAI_SAVE_INT("groq_rate_limit_seconds");
   XAI_SAVE_BOOL("groq_personality_enabled");
   XAI_SAVE_BOOL("groq_strategy_context_enabled");
   XAI_SAVE_BOOL("groq_team_context_enabled");
   XAI_SAVE_BOOL("groq_language_context_enabled");
   XAI_SAVE_STRING("groq_trigger_phrases", "hey asistan;asistan;hey xai;xai asistan;@xai;@asistan;groq");
   XAI_SAVE_INT("groq_player_cooldown_seconds");
   XAI_SAVE_INT("groq_global_cooldown_seconds");
   XAI_SAVE_BOOL("groq_debug");

   fprintf(fp, "\n# 4. Chat / Fallback\n");
   XAI_SAVE_BOOL("ai_chat_enabled");
   XAI_SAVE_BOOL("xai_chat_enabled");
   XAI_SAVE_BOOL("local_fallback_enabled");
   XAI_SAVE_BOOL("fallback_chat_enabled");
   XAI_SAVE_BOOL("classic_chat_enabled");
   XAI_SAVE_BOOL("player_chat_response_enabled");
   XAI_SAVE_BOOL("respond_to_kills");
   XAI_SAVE_BOOL("respond_to_deaths");
   XAI_SAVE_BOOL("respond_to_low_health");
   XAI_SAVE_BOOL("idle_chatter_enabled");
   XAI_SAVE_BOOL("bot_banter_enabled");
   XAI_SAVE_BOOL("chat_rate_limit_enabled");
   XAI_SAVE_INT("chat_global_cooldown_seconds");
   XAI_SAVE_INT("chat_per_bot_cooldown_seconds");
   XAI_SAVE_INT("chat_category_cooldown_seconds");
   XAI_SAVE_INT("chat_max_recent_lines");
   XAI_SAVE_INT("max_messages_per_minute");
   XAI_SAVE_BOOL("chat_anti_repeat_cache");
   XAI_SAVE_BOOL("duplicate_suppression_enabled");
   XAI_SAVE_BOOL("bot_mild_slang_enabled");
   XAI_SAVE_STRING("bot_profanity_level", "mild");
   XAI_SAVE_BOOL("bot_personality_enabled");
   XAI_SAVE_BOOL("bot_chat_style_mixed");
   XAI_SAVE_BOOL("bot_chat_personality_random");
   XAI_SAVE_BOOL("bot_name_tag_enabled");
   XAI_SAVE_STRING("bot_name_tag", "XAI");
   XAI_SAVE_STRING("bot_name_tag_separator", "-");
   XAI_SAVE_STRING("admin_bot_name_tag", "Admin-XAI");
   XAI_SAVE_STRING("moderator_bot_name_tag", "Mod-XAI");
   XAI_SAVE_BOOL("human_admin_name_tag_enabled");
   XAI_SAVE_STRING("human_admin_name_tag", "XAI");
   XAI_SAVE_STRING("human_admin_name_tag_separator", "-");

   fprintf(fp, "\n# 5. Strategy Speech\n");
   XAI_SAVE_BOOL("strategy_speech_enabled");
   XAI_SAVE_INT("strategy_speech_cooldown_seconds");
   XAI_SAVE_BOOL("help_requests_enabled");
   XAI_SAVE_BOOL("tactical_radio_enabled");

   fprintf(fp, "\n# 6. Admin Bot\n");
   XAI_SAVE_BOOL("bot_admin_enabled");
   XAI_SAVE_BOOL("bot_admin_singleton_enforced");
   XAI_SAVE_BOOL("bot_admin_selection_suspended_after_pick");
   XAI_SAVE_BOOL("bot_admin_reselect_on_rename");
   XAI_SAVE_BOOL("bot_admin_reselect_on_kick");
   XAI_SAVE_INT("bot_admin_select_delay_seconds");
   XAI_SAVE_STRING("bot_admin_prefix", "Admin-");
   XAI_SAVE_BOOL("bot_admin_duplicate_cleanup");
   XAI_SAVE_BOOL("bot_admin_moderation_enabled");
   XAI_SAVE_INT("bot_admin_min_penalty_seconds");
   XAI_SAVE_INT("bot_admin_max_penalty_seconds");
   XAI_SAVE_BOOL("bot_admin_affects_humans");
   XAI_SAVE_BOOL("xai_admin_enabled");
   XAI_SAVE_BOOL("xai_admin_allow_listen_server_host");
   XAI_SAVE_BOOL("xai_admin_allow_nick_only_offline");
   XAI_SAVE_BOOL("xai_admin_allow_nick_only_online");
   XAI_SAVE_STRING("xai_admin_steamids", "");
   XAI_SAVE_STRING("xai_admin_account_ids", "");
   XAI_SAVE_STRING("xai_admin_names_offline", "");
   XAI_SAVE_BOOL("xai_developer_debug_enabled");
   XAI_SAVE_STRING("xai_moderator_steamids", "");
   XAI_SAVE_STRING("xai_moderator_account_ids", "");
   XAI_SAVE_STRING("xai_moderator_names_offline", "");
   XAI_SAVE_BOOL("human_admin_enabled");
   XAI_SAVE_STRING("human_admin_steamids", "");
   XAI_SAVE_STRING("human_admin_names", "");
   XAI_SAVE_BOOL("moderator_enabled");
   XAI_SAVE_STRING("moderator_steamids", "");
   XAI_SAVE_STRING("moderator_names", "");
   XAI_SAVE_BOOL("moderator_bot_enabled");
   XAI_SAVE_INT("admin_max_ban_minutes");
   XAI_SAVE_INT("admin_max_chat_penalty_minutes");
   XAI_SAVE_BOOL("permanent_ban_enabled");
   XAI_SAVE_BOOL("admin_action_log_enabled");

   fprintf(fp, "\n# 7. Bot Spawn\n");
   XAI_SAVE_BOOL("auto_spawn_bots");
   XAI_SAVE_INT("auto_spawn_count");
   XAI_SAVE_BOOL("auto_fill_server");
   XAI_SAVE_INT("target_bot_count");
   XAI_SAVE_BOOL("manual_bot_control");
   XAI_SAVE_FLOAT("bot_spawn_delay_seconds");
   XAI_SAVE_FLOAT("bot_spawn_after_map_start_seconds");
   XAI_SAVE_INT("bot_spawn_batch_limit");
   XAI_SAVE_BOOL("bot_mass_spawn_safe_mode");
   XAI_SAVE_BOOL("bot_name_unique_mode");

   fprintf(fp, "\n# 8. Difficulty / Aim\n");
   XAI_SAVE_STRING("bot_difficulty", "normal");
   XAI_SAVE_INT("target_update_hz");
   XAI_SAVE_BOOL("emergency_retarget_enabled");
   XAI_SAVE_BOOL("damage_attacker_priority");
   XAI_SAVE_BOOL("visible_enemy_priority");
   XAI_SAVE_BOOL("aim_prediction_enabled");
   XAI_SAVE_BOOL("aim_smoothing_enabled");
   XAI_SAVE_STRING("aim_error_easy", "high");
   XAI_SAVE_STRING("aim_error_normal", "medium");
   XAI_SAVE_STRING("aim_error_hard", "low");
   XAI_SAVE_STRING("aim_error_impossible", "ultra_low");
   XAI_SAVE_INT("reaction_easy_ms");
   XAI_SAVE_INT("reaction_normal_ms");
   XAI_SAVE_INT("reaction_hard_ms");
   XAI_SAVE_INT("reaction_impossible_ms");
   XAI_SAVE_BOOL("visible_close_enemy_retarget");
   XAI_SAVE_INT("visible_close_enemy_distance");
   XAI_SAVE_STRING("strategy_easy", "low");
   XAI_SAVE_STRING("strategy_normal", "medium");
   XAI_SAVE_STRING("strategy_hard", "high");
   XAI_SAVE_STRING("strategy_impossible", "extreme");

   fprintf(fp, "\n# 9. Combat / Weapons\n");
   XAI_SAVE_BOOL("combat_ai_enabled");
   XAI_SAVE_STRING("combat_profile", "balanced");
   XAI_SAVE_BOOL("combat_retreat_low_health");
   XAI_SAVE_BOOL("combat_seek_weapon_when_weak");
   XAI_SAVE_BOOL("combat_seek_ammo_when_low");
   XAI_SAVE_BOOL("combat_seek_health_when_low");
   XAI_SAVE_BOOL("weapon_intelligence_enabled");
   XAI_SAVE_BOOL("weapon_ai_enabled");
   XAI_SAVE_BOOL("weapon_pickup_scoring");
   XAI_SAVE_BOOL("weapon_switch_scoring");
   XAI_SAVE_BOOL("weapon_low_ammo_behavior");
   XAI_SAVE_BOOL("weapon_prefer_stronger_pickups");
   XAI_SAVE_FLOAT("weapon_switch_cooldown_seconds");
   XAI_SAVE_BOOL("bot_cheat_weapons_enabled");

   fprintf(fp, "\n# 10. Weapon Mods\n");
   XAI_SAVE_BOOL("weapon_mods_enabled");
   XAI_SAVE_BOOL("weapon_mod_shotgun_enabled");
   XAI_SAVE_FLOAT("shotgun_secondary_fire_delay_scale");
   XAI_SAVE_FLOAT("shotgun_reload_time_scale");
   XAI_SAVE_BOOL("weapon_mod_hornet_enabled");
   XAI_SAVE_FLOAT("hornet_fire_delay_scale");
   XAI_SAVE_BOOL("weapon_mod_rpg_ammo_enabled");
   XAI_SAVE_INT("rpg_max_reserve_ammo");
   XAI_SAVE_INT("rpg_total_ammo_with_loaded");
   XAI_SAVE_BOOL("weapon_mod_gauss_ammo_enabled");
   XAI_SAVE_INT("gauss_max_ammo");
   XAI_SAVE_BOOL("weapon_mod_glock_damage_enabled");
   XAI_SAVE_FLOAT("glock_damage_scale");
   XAI_SAVE_BOOL("weapon_mod_crossbow_damage_enabled");
   XAI_SAVE_FLOAT("crossbow_damage_scale");
   XAI_SAVE_BOOL("crossbow_normal_bolt_mode");
   XAI_SAVE_STRING("bot_crossbow_normal_bolt_mode", "auto");
   XAI_SAVE_BOOL("weapon_mod_9mmar_grenade_enabled");
   XAI_SAVE_FLOAT("9mmar_grenade_fire_delay_scale");
   XAI_SAVE_BOOL("weapon_mod_satchel_enabled");
   XAI_SAVE_FLOAT("satchel_deploy_delay_scale");

   fprintf(fp, "\n# 11. Gauss\n");
   XAI_SAVE_BOOL("gauss_ai_enabled");
   XAI_SAVE_BOOL("gauss_charge_attack_enabled");
   XAI_SAVE_BOOL("gauss_wall_penetration_enabled");
   XAI_SAVE_STRING("gauss_wall_penetration_min_difficulty", "hard");
   XAI_SAVE_BOOL("gauss_strategic_movement_enabled");
   XAI_SAVE_INT("gauss_jump_min_health");
   XAI_SAVE_INT("gauss_jump_cooldown_seconds");
   XAI_SAVE_BOOL("gauss_jump_only_for_objective");
   XAI_SAVE_BOOL("gauss_hazard_escape_enabled");
   XAI_SAVE_BOOL("gauss_overcharge_safety");

   fprintf(fp, "\n# 12. Teamplay\n");
   XAI_SAVE_BOOL("teamplay_support_enabled");
   XAI_SAVE_BOOL("team_detect_enabled");
   XAI_SAVE_BOOL("team_friendly_target_block");
   XAI_SAVE_BOOL("team_friendly_fire_line_check");
   XAI_SAVE_BOOL("team_assist_enabled");
   XAI_SAVE_INT("team_assist_min_helpers");
   XAI_SAVE_INT("team_assist_radius");
   XAI_SAVE_BOOL("team_objective_spread");
   XAI_SAVE_BOOL("team_follow_enabled");

   fprintf(fp, "\n# 13. Roam / Map Spread\n");
   XAI_SAVE_BOOL("bot_roam_enabled");
   XAI_SAVE_BOOL("bot_roam_when_no_enemy");
   XAI_SAVE_INT("bot_max_idle_seconds");
   XAI_SAVE_INT("bot_stuck_recovery_seconds");
   XAI_SAVE_BOOL("map_spread_enabled");
   XAI_SAVE_BOOL("sector_roam_enabled");
   XAI_SAVE_INT("sector_overcrowd_limit");
   XAI_SAVE_BOOL("combat_cluster_avoidance");
   XAI_SAVE_BOOL("objective_roam_enabled");
   XAI_SAVE_BOOL("objective_button_seek_enabled");
   XAI_SAVE_BOOL("flank_behavior_enabled");

   fprintf(fp, "\n# 14. Environment Use\n");
   XAI_SAVE_BOOL("environment_use_enabled");
   XAI_SAVE_BOOL("button_use_enabled");
   XAI_SAVE_BOOL("elevator_use_enabled");
   XAI_SAVE_BOOL("door_use_enabled");
   XAI_SAVE_BOOL("mounted_weapon_use_enabled");
   XAI_SAVE_FLOAT("use_key_hold_seconds");
   XAI_SAVE_INT("use_retry_count");
   XAI_SAVE_FLOAT("use_cooldown_seconds");
   XAI_SAVE_BOOL("ladder_alignment_enabled");
   XAI_SAVE_FLOAT("ladder_side_speed_scale");

   fprintf(fp, "\n# 15. Hazard / Nuke\n");
   XAI_SAVE_BOOL("hazard_awareness_enabled");
   XAI_SAVE_BOOL("hazard_response_immediate");
   XAI_SAVE_BOOL("hazard_survival_overrides_combat");
   XAI_SAVE_INT("hazard_countdown_estimate_seconds");
   XAI_SAVE_INT("hazard_emergency_seconds");
   XAI_SAVE_INT("hazard_last_resort_seconds");
   XAI_SAVE_BOOL("crossfire_nuke_awareness");
   XAI_SAVE_BOOL("crossfire_bunker_priority");
   XAI_SAVE_BOOL("hazard_kill_credit_enabled");
   XAI_SAVE_INT("hazard_credit_window_seconds");
   XAI_SAVE_STRING("hazard_credit_team_mode", "team");
   XAI_SAVE_BOOL("hazard_credit_ignore_same_team");
   XAI_SAVE_BOOL("hazard_credit_allow_bot_activator");
   XAI_SAVE_BOOL("hazard_credit_allow_human_activator");
   XAI_SAVE_BOOL("hazard_credit_debug");

   fprintf(fp, "\n# 16. Bhop / Strafe\n");
   XAI_SAVE_BOOL("bhop_enabled");
   XAI_SAVE_BOOL("player_bhop_enabled");
   XAI_SAVE_BOOL("bot_bhop_enabled");
   XAI_SAVE_BOOL("bhop_speed_gain_enabled");
   XAI_SAVE_BOOL("bhop_micro_boost_enabled");
   XAI_SAVE_STRING("bhop_micro_boost_visible_amount", "very_low");
   XAI_SAVE_FLOAT("bhop_micro_boost_scale");
   XAI_SAVE_FLOAT("bhop_micro_boost_max_velocity");
   XAI_SAVE_FLOAT("bhop_speed_cap_scale");
   XAI_SAVE_BOOL("bot_strafe_enabled");
   XAI_SAVE_BOOL("player_strafe_assist_enabled");
   XAI_SAVE_BOOL("bot_bhop_strategic_only");
   XAI_SAVE_INT("bot_bhop_min_goal_distance");
   XAI_SAVE_BOOL("bot_bhop_combat_dodge_enabled");
   XAI_SAVE_BOOL("bot_bhop_hazard_escape_enabled");

   fprintf(fp, "\n# 17. Health / Armor / Items\n");
   XAI_SAVE_BOOL("item_strategy_enabled");
   XAI_SAVE_BOOL("item_cover_before_pickup");
   XAI_SAVE_BOOL("item_hazard_avoidance");
   XAI_SAVE_INT("retreat_health_threshold");

   fprintf(fp, "\n# 18. Cosmetics / Assets\n");
   XAI_SAVE_BOOL("bot_skin_random_enabled");
   XAI_SAVE_BOOL("bot_cosmetics_enabled");
   XAI_SAVE_BOOL("bot_hat_enabled");
   XAI_SAVE_BOOL("bot_cape_enabled");
   XAI_SAVE_BOOL("bot_cosmetic_precache_safe");

   fprintf(fp, "\n# 19. Debug / Test\n");
   XAI_SAVE_BOOL("debug");
   XAI_SAVE_BOOL("combat_debug");
   XAI_SAVE_BOOL("weapon_debug");
   XAI_SAVE_INT("log_level");

   fprintf(fp, "\n# 20. Login / State\n");
   XAI_SAVE_BOOL("xai_login_enabled");
   XAI_SAVE_BOOL("xai_bot_accounts_enabled");
   XAI_SAVE_BOOL("xai_bot_auto_register");
   XAI_SAVE_BOOL("xai_bot_auto_login");
   XAI_SAVE_BOOL("xai_bot_display_names_from_profile");
   XAI_SAVE_BOOL("xai_bot_guest_alias_fallback");
   XAI_SAVE_BOOL("xai_bot_account_state_enabled");
   XAI_SAVE_BOOL("state_atomic_writes");
   XAI_SAVE_INT("state_max_file_size");
   XAI_SAVE_BOOL("state_backup_corrupt_json");
   XAI_SAVE_INT("state_write_queue_limit");

   fprintf(fp, "\n# 21. Economy / Shop\n");
   XAI_SAVE_BOOL("xai_economy_enabled");
   XAI_SAVE_BOOL("xai_coin_enabled");
   XAI_SAVE_INT("xai_coin_start_amount");
   XAI_SAVE_INT("xai_coin_kill_reward");
   XAI_SAVE_INT("xai_coin_assist_reward");
   XAI_SAVE_INT("xai_coin_objective_reward");
   XAI_SAVE_INT("xai_coin_event_reward");
   XAI_SAVE_INT("xai_coin_teamkill_reward");
   XAI_SAVE_BOOL("xai_coin_anti_farm_enabled");
   XAI_SAVE_BOOL("xai_shop_enabled");
   XAI_SAVE_BOOL("xai_shop_bots_enabled");
   XAI_SAVE_BOOL("xai_shop_admin_enabled");
   XAI_SAVE_BOOL("xai_shop_moderator_enabled");
   XAI_SAVE_BOOL("xai_shop_trails_enabled");
   XAI_SAVE_BOOL("xai_shop_lasers_enabled");
   XAI_SAVE_INT("xai_shop_max_health");
   XAI_SAVE_INT("xai_shop_max_armor");
   XAI_SAVE_BOOL("bot_shop_enabled");
   XAI_SAVE_FLOAT("bot_shop_min_interval_seconds");
   XAI_SAVE_INT("bot_shop_max_purchase_per_life");
   XAI_SAVE_BOOL("bot_shop_allow_admin_items");

   fprintf(fp, "\n# 21a. Spawn / Respawn Shield\n");
   XAI_SAVE_BOOL("xai_spawn_shield_enabled");
   XAI_SAVE_FLOAT("xai_spawn_shield_seconds");
   XAI_SAVE_BOOL("xai_spawn_shield_humans");
   XAI_SAVE_BOOL("xai_spawn_shield_bots");
   XAI_SAVE_BOOL("xai_spawn_shield_disable_on_attack");
   XAI_SAVE_BOOL("xai_spawn_shield_disable_on_use");
   XAI_SAVE_BOOL("xai_spawn_shield_visual_glow");
   XAI_SAVE_FLOAT("xai_spawn_shield_max_seconds");

   fprintf(fp, "\n# 21b. HUD / Dashboard\n");
   XAI_SAVE_BOOL("xai_hud_enabled");
   XAI_SAVE_FLOAT("xai_hud_update_interval");
   XAI_SAVE_BOOL("xai_hud_show_coin");
   XAI_SAVE_BOOL("xai_hud_show_account");
   XAI_SAVE_BOOL("xai_hud_show_team");
   XAI_SAVE_BOOL("xai_hud_show_hazard");
   XAI_SAVE_BOOL("xai_hud_show_shield");
   XAI_SAVE_BOOL("xai_hazard_shield_enabled");
   XAI_SAVE_INT("xai_hazard_shield_duration_seconds");
   XAI_SAVE_BOOL("xai_glow_enabled");

   fprintf(fp, "\n# 22. Events / Battleground\n");
   XAI_SAVE_BOOL("xai_events_enabled");
   XAI_SAVE_BOOL("xai_battleground_enabled");
   XAI_SAVE_BOOL("xai_battleground_auto_start");
   XAI_SAVE_INT("xai_battleground_team_size");
   XAI_SAVE_BOOL("xai_battleground_auto_expand_teams");
   XAI_SAVE_BOOL("xai_battleground_auto_fill_bots");
   XAI_SAVE_BOOL("xai_battleground_team_glow");
   XAI_SAVE_BOOL("xai_battleground_scoreboard_enabled");

   fprintf(fp, "\n# 23. Slots / Corpses / Security\n");
   XAI_SAVE_INT("xai_bot_reserve_human_slots");
   XAI_SAVE_BOOL("xai_bot_auto_kick_for_humans");
   XAI_SAVE_BOOL("xai_bot_never_kick_humans");
   XAI_SAVE_BOOL("xai_bot_reserve_applies_to_spawn_queue");
   XAI_SAVE_BOOL("xai_corpse_cleanup_enabled");
   XAI_SAVE_INT("xai_corpse_cleanup_delay_seconds");
   XAI_SAVE_BOOL("xai_corpse_cleanup_bots");
   XAI_SAVE_BOOL("xai_corpse_cleanup_players");
   XAI_SAVE_BOOL("xai_security_enabled");
   XAI_SAVE_STRING("xai_security_enforcement", "log");
   XAI_SAVE_INT("xai_command_rate_limit_per_10s");
   XAI_SAVE_INT("xai_chat_rate_limit_per_10s");
   XAI_SAVE_INT("remember_me_days");
   XAI_SAVE_INT("event_min_duration_minutes");
   XAI_SAVE_INT("event_max_duration_minutes");
   write_error = fflush(fp);
   close_error = fclose(fp);
   if (write_error != 0 || close_error != 0)
   {
      remove(temporary_path);
      return;
   }
#ifdef _WIN32
   if (MoveFileExA(temporary_path, path,
                   MOVEFILE_REPLACE_EXISTING |
                   MOVEFILE_WRITE_THROUGH))
      g_last_save_succeeded = 1;
   else
      remove(temporary_path);
#else
   if (rename(temporary_path, path) == 0)
      g_last_save_succeeded = 1;
   else
      remove(temporary_path);
#endif

#undef XAI_SAVE_BOOL
#undef XAI_SAVE_INT
#undef XAI_SAVE_FLOAT
#undef XAI_SAVE_STRING
   return;

#if 0
   fprintf(fp, "# %s config\n", XAI_VERSION_NAME);
   fprintf(fp, "xai_version = %s\n", XAI_VERSION_STRING);
   fprintf(fp, "xai_enabled = %d\n", g_xaibot_enabled);
   fprintf(fp, "language = %s\n", g_language);
   fprintf(fp, "menu_enabled = %d\n", g_menu_enabled);
   fprintf(fp, "menu_hint_enabled = %d\n", g_menu_hint_enabled);
   fprintf(fp, "debug = %d\n", g_debug);
   fprintf(fp, "ai_chat_enabled = %d\n", g_ai_chat_enabled);
   fprintf(fp, "local_fallback_enabled = %d\n", g_local_fallback_enabled);
   fprintf(fp, "respond_to_kills = %d\n", g_respond_to_kills);
   fprintf(fp, "respond_to_deaths = %d\n", g_respond_to_deaths);
   fprintf(fp, "respond_to_low_health = %d\n", g_respond_to_low_health);
   fprintf(fp, "idle_chatter_enabled = %d\n", g_idle_chatter_enabled);
   fprintf(fp, "player_chat_response_enabled = %d\n", g_player_chat_response_enabled);
   fprintf(fp, "map_location_comments_enabled = %d\n", g_map_location_comments_enabled);
   fprintf(fp, "groq_enabled = %d\n", g_groq_enabled);
   fprintf(fp, "groq_key_path = %s\n", g_groq_key_path);
   fprintf(fp, "groq_model = %s\n", g_groq_model);
   fprintf(fp, "groq_timeout = %d\n", g_groq_timeout);
   fprintf(fp, "groq_max_retries = %d\n", g_groq_max_retries);
   fprintf(fp, "groq_max_prompt_length = %d\n", g_groq_max_prompt_length);
   fprintf(fp, "groq_max_response_length = %d\n", g_groq_max_response_length);
   fprintf(fp, "groq_temperature = %.2f\n", g_groq_temperature);
   fprintf(fp, "groq_bridge_enabled = %d\n", g_groq_bridge_enabled);
   fprintf(fp, "personality_enabled = %d\n", g_personality_enabled);
   fprintf(fp, "personality_intensity = %.2f\n", g_personality_intensity);
   fprintf(fp, "random_personality_enabled = %d\n", g_random_personality_enabled);
   fprintf(fp, "emotion_enabled = %d\n", g_emotion_enabled);
   fprintf(fp, "atmosphere_enabled = %d\n", g_atmosphere_enabled);
   fprintf(fp, "rivalry_enabled = %d\n", g_rivalry_enabled);
   fprintf(fp, "fear_enabled = %d\n", g_fear_enabled);
   fprintf(fp, "frustration_enabled = %d\n", g_frustration_enabled);
   fprintf(fp, "revenge_memory_enabled = %d\n", g_revenge_memory_enabled);
   fprintf(fp, "bot_banter_enabled = %d\n", g_bot_banter_enabled);
   fprintf(fp, "help_requests_enabled = %d\n", g_help_requests_enabled);
   fprintf(fp, "tactical_radio_enabled = %d\n", g_tactical_radio_enabled);
   fprintf(fp, "bot_jokes_enabled = %d\n", g_bot_jokes_enabled);
   fprintf(fp, "rivalry_conversations_enabled = %d\n", g_rivalry_conversations_enabled);
   fprintf(fp, "global_chat_cooldown = %d\n", g_global_chat_cooldown);
   fprintf(fp, "per_bot_chat_cooldown = %d\n", g_per_bot_chat_cooldown);
   fprintf(fp, "per_event_chat_cooldown = %d\n", g_per_event_chat_cooldown);
   fprintf(fp, "max_messages_per_minute = %d\n", g_max_messages_per_minute);
   fprintf(fp, "duplicate_suppression_enabled = %d\n", g_duplicate_suppression_enabled);
   fprintf(fp, "emergency_mute_ai_chat = %d\n", g_emergency_mute_ai_chat);
   fprintf(fp, "auto_spawn_bots = %d\n", g_auto_spawn_bots);
   fprintf(fp, "auto_spawn_count = %d\n", g_auto_spawn_count);
   fprintf(fp, "allow_legacy_cfg_bot_spawn = %d\n", g_allow_legacy_cfg_bot_spawn);
   fprintf(fp, "auto_fill_server = %d\n", g_auto_fill_server);
   fprintf(fp, "target_bot_count = %d\n", g_target_bot_count);
   fprintf(fp, "manual_bot_control = %d\n", g_manual_bot_control);
   fprintf(fp, "bot_spawn_delay_seconds = %.2f\n", g_bot_spawn_delay_seconds);
   fprintf(fp, "bot_spawn_after_map_start_seconds = %.2f\n", g_bot_spawn_after_map_start_seconds);
   fprintf(fp, "classic_chat_enabled = %d\n", g_classic_chat_enabled);
   fprintf(fp, "fallback_chat_enabled = %d\n", g_fallback_chat_enabled);
   fprintf(fp, "xai_chat_enabled = %d\n", g_xaibot_chat_enabled);
   fprintf(fp, "chat_rate_limit_enabled = %d\n", g_chat_rate_limit_enabled);
   fprintf(fp, "chat_global_cooldown_seconds = %d\n", g_chat_global_cooldown_seconds);
   fprintf(fp, "chat_per_bot_cooldown_seconds = %d\n", g_chat_per_bot_cooldown_seconds);
   fprintf(fp, "chat_category_cooldown_seconds = %d\n", g_chat_category_cooldown_seconds);
   fprintf(fp, "chat_max_recent_lines = %d\n", g_chat_max_recent_lines);
   fprintf(fp, "chat_anti_repeat_cache = %d\n", g_chat_anti_repeat_cache);
   fprintf(fp, "chat_react_to_kills = %d\n", g_chat_react_to_kills);
   fprintf(fp, "chat_react_to_deaths = %d\n", g_chat_react_to_deaths);
   fprintf(fp, "chat_react_to_player_join = %d\n", g_chat_react_to_player_join);
   fprintf(fp, "chat_react_to_low_health = %d\n", g_chat_react_to_low_health);
   fprintf(fp, "chat_react_to_teamplay = %d\n", g_chat_react_to_teamplay);
   fprintf(fp, "groq_debug = %d\n", g_groq_debug);
   fprintf(fp, "log_level = %d\n", g_log_level);
   fprintf(fp, "gameplay_profile = %s\n", g_gameplay_profile);
   fprintf(fp, "combat_profile = %s\n", g_combat_profile);
   fprintf(fp, "movement_profile = %s\n", g_movement_profile);
   fprintf(fp, "teamplay_support_enabled = %d\n", g_teamplay_support_enabled);
   fprintf(fp, "weapon_ai_enabled = %d\n", g_weapon_ai_enabled);
   fprintf(fp, "weapon_pickup_scoring = %d\n", g_weapon_pickup_scoring);
   fprintf(fp, "weapon_switch_scoring = %d\n", g_weapon_switch_scoring);
   fprintf(fp, "weapon_low_ammo_behavior = %d\n", g_weapon_low_ammo_behavior);
   fprintf(fp, "weapon_prefer_stronger_pickups = %d\n", g_weapon_prefer_stronger_pickups);
   fprintf(fp, "weapon_allow_drop_weak = %d\n", g_weapon_allow_drop_weak);
   fprintf(fp, "weapon_debug = %d\n", g_weapon_debug);
   fprintf(fp, "respawn_loadout_enabled = %d\n", g_respawn_loadout_enabled);
   fprintf(fp, "respawn_loadout_profile = %s\n", g_respawn_loadout_profile);
   fprintf(fp, "respawn_loadout_randomize = %d\n", g_respawn_loadout_randomize);
   fprintf(fp, "respawn_loadout_give_armor_chance = %d\n", g_respawn_loadout_give_armor_chance);
   fprintf(fp, "respawn_loadout_give_grenade_chance = %d\n", g_respawn_loadout_give_grenade_chance);
   fprintf(fp, "respawn_loadout_strong_weapon_chance = %d\n", g_respawn_loadout_strong_weapon_chance);
   fprintf(fp, "respawn_loadout_ammo_multiplier = %.2f\n", g_respawn_loadout_ammo_multiplier);
   fprintf(fp, "combat_ai_enabled = %d\n", g_combat_ai_enabled);
   fprintf(fp, "combat_profile_name = %s\n", g_combat_profile_name);
   fprintf(fp, "combat_skill = %.2f\n", g_combat_skill);
   fprintf(fp, "combat_reaction_min_ms = %d\n", g_combat_reaction_min_ms);
   fprintf(fp, "combat_reaction_max_ms = %d\n", g_combat_reaction_max_ms);
   fprintf(fp, "combat_strafe = %d\n", g_combat_strafe);
   fprintf(fp, "combat_retreat_low_health = %d\n", g_combat_retreat_low_health);
   fprintf(fp, "combat_seek_weapon_when_weak = %d\n", g_combat_seek_weapon_when_weak);
   fprintf(fp, "combat_seek_ammo_when_low = %d\n", g_combat_seek_ammo_when_low);
   fprintf(fp, "combat_seek_health_when_low = %d\n", g_combat_seek_health_when_low);
   fprintf(fp, "combat_memory_seconds = %d\n", g_combat_memory_seconds);
   fprintf(fp, "combat_flanking = %d\n", g_combat_flanking);
   fprintf(fp, "combat_debug = %d\n", g_combat_debug);
   fprintf(fp, "teamplay_auto_detect = %d\n", g_teamplay_auto_detect);
   fprintf(fp, "team_balance_bots = %d\n", g_team_balance_bots);
   fprintf(fp, "friendly_fire_avoidance = %d\n", g_friendly_fire_avoidance);
   fprintf(fp, "team_support_behavior = %d\n", g_team_support_behavior);
   fprintf(fp, "movement_stuck_recovery = %d\n", g_movement_stuck_recovery);
   fprintf(fp, "movement_item_priority = %d\n", g_movement_item_priority);
   fprintf(fp, "movement_danger_memory = %d\n", g_movement_danger_memory);
   fprintf(fp, "environment_use_enabled = %d\n", g_environment_use_enabled);
   fprintf(fp, "environment_buttons_enabled = %d\n", g_environment_buttons_enabled);
   fprintf(fp, "environment_lifts_enabled = %d\n", g_environment_lifts_enabled);
   fprintf(fp, "environment_doors_enabled = %d\n", g_environment_doors_enabled);
   fprintf(fp, "environment_health_stations_enabled = %d\n", g_environment_health_stations_enabled);
   fprintf(fp, "environment_hev_stations_enabled = %d\n", g_environment_hev_stations_enabled);
   fprintf(fp, "dynamic_difficulty_enabled = %d\n", g_dynamic_difficulty_enabled);
   fprintf(fp, "pro_behavior_enabled = %d\n", g_pro_behavior_enabled);
   fprintf(fp, "classic_legacy_style_enabled = %d\n", g_classic_legacy_style_enabled);
   fprintf(fp, "classic_akimbot_style_enabled = %d\n", g_classic_akimbot_style_enabled);
   fprintf(fp, "humanlike_mistakes_enabled = %d\n", g_humanlike_mistakes_enabled);
   fprintf(fp, "aggression_modifier = %.2f\n", g_aggression_modifier);
   fprintf(fp, "reaction_modifier = %.2f\n", g_reaction_modifier);
   fprintf(fp, "dodge_frequency = %.2f\n", g_dodge_frequency);
   fprintf(fp, "retreat_health_threshold = %d\n", g_retreat_health_threshold);
   fprintf(fp, "weapon_intelligence_enabled = %d\n", g_weapon_intelligence_enabled);
   fprintf(fp, "stuck_recovery_enabled = %d\n", g_stuck_recovery_enabled);
   fprintf(fp, "atmosphere_intensity = %.2f\n", g_atmosphere_intensity);
   fprintf(fp, "emotional_memory_duration = %.2f\n", g_emotional_memory_duration);
   fprintf(fp, "banter_frequency = %d\n", g_banter_frequency);
   fprintf(fp, "banter_min_delay = %d\n", g_banter_min_delay);
   fprintf(fp, "\n# XAI gelismis ayarlar\n");
   for (int i = 0; i < XAIBOT_EXTRA_CONFIG_COUNT; ++i)
      fprintf(fp, "%s = %s\n", g_extra_config[i].key, g_extra_config[i].value);
   fclose(fp);
#endif
}

int XaibotConfig_LastSaveSucceeded(void)
{
   return g_last_save_succeeded;
}

int XaibotConfig_GetBool(const char *key, int def_value)
{
   if (!key) return def_value;
    if (!stricmp(key, "xai_enabled") || !stricmp(key, "xaibot_enabled")) return g_xaibot_enabled;
    if (!stricmp(key, "xai_system_platform_services")) return g_xai_system_platform_services;
   if (!stricmp(key, "allow_legacy_cfg_bot_spawn")) return g_allow_legacy_cfg_bot_spawn;
   if (!stricmp(key, "ai_chat_enabled")) return g_ai_chat_enabled;
   if (!stricmp(key, "local_fallback_enabled")) return g_local_fallback_enabled;
   if (!stricmp(key, "menu_enabled")) return g_menu_enabled;
   if (!stricmp(key, "menu_hint_enabled")) return g_menu_hint_enabled;
   if (!stricmp(key, "debug")) return g_debug;
   if (!stricmp(key, "groq_enabled")) return g_groq_enabled;
   if (!stricmp(key, "groq_bridge_enabled")) return g_groq_bridge_enabled;
   if (!stricmp(key, "respond_to_kills")) return g_respond_to_kills;
   if (!stricmp(key, "respond_to_deaths")) return g_respond_to_deaths;
   if (!stricmp(key, "respond_to_low_health")) return g_respond_to_low_health;
   if (!stricmp(key, "idle_chatter_enabled")) return g_idle_chatter_enabled;
   if (!stricmp(key, "player_chat_response_enabled")) return g_player_chat_response_enabled;
   if (!stricmp(key, "map_location_comments_enabled")) return g_map_location_comments_enabled;
   if (!stricmp(key, "personality_enabled")) return g_personality_enabled;
   if (!stricmp(key, "emotion_enabled")) return g_emotion_enabled;
   if (!stricmp(key, "atmosphere_enabled")) return g_atmosphere_enabled;
   if (!stricmp(key, "dynamic_difficulty_enabled")) return g_dynamic_difficulty_enabled;
   if (!stricmp(key, "bot_banter_enabled")) return g_bot_banter_enabled;
   if (!stricmp(key, "help_requests_enabled")) return g_help_requests_enabled;
   if (!stricmp(key, "tactical_radio_enabled")) return g_tactical_radio_enabled;
   if (!stricmp(key, "bot_jokes_enabled")) return g_bot_jokes_enabled;
   if (!stricmp(key, "rivalry_conversations_enabled")) return g_rivalry_conversations_enabled;
   if (!stricmp(key, "duplicate_suppression_enabled")) return g_duplicate_suppression_enabled;
   if (!stricmp(key, "emergency_mute_ai_chat")) return g_emergency_mute_ai_chat;
   if (!stricmp(key, "pro_behavior_enabled")) return g_pro_behavior_enabled;
   if (!stricmp(key, "classic_legacy_style_enabled")) return g_classic_legacy_style_enabled;
   if (!stricmp(key, "classic_akimbot_style_enabled")) return g_classic_akimbot_style_enabled;
   if (!stricmp(key, "humanlike_mistakes_enabled")) return g_humanlike_mistakes_enabled;
   if (!stricmp(key, "weapon_intelligence_enabled")) return g_weapon_intelligence_enabled;
   if (!stricmp(key, "stuck_recovery_enabled")) return g_stuck_recovery_enabled;
   if (!stricmp(key, "random_personality_enabled")) return g_random_personality_enabled;
   if (!stricmp(key, "rivalry_enabled")) return g_rivalry_enabled;
   if (!stricmp(key, "fear_enabled")) return g_fear_enabled;
   if (!stricmp(key, "frustration_enabled")) return g_frustration_enabled;
   if (!stricmp(key, "revenge_memory_enabled")) return g_revenge_memory_enabled;
   if (!stricmp(key, "auto_spawn_bots")) return g_auto_spawn_bots;
   if (!stricmp(key, "auto_fill_server")) return g_auto_fill_server;
   if (!stricmp(key, "manual_bot_control")) return g_manual_bot_control;
   if (!stricmp(key, "classic_chat_enabled")) return g_classic_chat_enabled;
   if (!stricmp(key, "fallback_chat_enabled")) return g_fallback_chat_enabled;
   if (!stricmp(key, "xai_chat_enabled") || !stricmp(key, "xaibot_chat_enabled")) return g_xaibot_chat_enabled;
   if (!stricmp(key, "chat_rate_limit_enabled")) return g_chat_rate_limit_enabled;
   if (!stricmp(key, "chat_anti_repeat_cache")) return g_chat_anti_repeat_cache;
   if (!stricmp(key, "chat_react_to_kills")) return g_chat_react_to_kills;
   if (!stricmp(key, "chat_react_to_deaths")) return g_chat_react_to_deaths;
   if (!stricmp(key, "chat_react_to_player_join")) return g_chat_react_to_player_join;
   if (!stricmp(key, "chat_react_to_low_health")) return g_chat_react_to_low_health;
   if (!stricmp(key, "chat_react_to_teamplay")) return g_chat_react_to_teamplay;
   if (!stricmp(key, "groq_debug")) return g_groq_debug;
   if (!stricmp(key, "teamplay_support_enabled")) return g_teamplay_support_enabled;
   if (!stricmp(key, "weapon_ai_enabled")) return g_weapon_ai_enabled;
   if (!stricmp(key, "weapon_pickup_scoring")) return g_weapon_pickup_scoring;
   if (!stricmp(key, "weapon_switch_scoring")) return g_weapon_switch_scoring;
   if (!stricmp(key, "weapon_low_ammo_behavior")) return g_weapon_low_ammo_behavior;
   if (!stricmp(key, "weapon_prefer_stronger_pickups")) return g_weapon_prefer_stronger_pickups;
   if (!stricmp(key, "weapon_allow_drop_weak")) return g_weapon_allow_drop_weak;
   if (!stricmp(key, "weapon_debug")) return g_weapon_debug;
   if (!stricmp(key, "respawn_loadout_enabled")) return g_respawn_loadout_enabled;
   if (!stricmp(key, "respawn_loadout_randomize")) return g_respawn_loadout_randomize;
   if (!stricmp(key, "combat_ai_enabled")) return g_combat_ai_enabled;
   if (!stricmp(key, "combat_strafe")) return g_combat_strafe;
   if (!stricmp(key, "combat_retreat_low_health")) return g_combat_retreat_low_health;
   if (!stricmp(key, "combat_seek_weapon_when_weak")) return g_combat_seek_weapon_when_weak;
   if (!stricmp(key, "combat_seek_ammo_when_low")) return g_combat_seek_ammo_when_low;
   if (!stricmp(key, "combat_seek_health_when_low")) return g_combat_seek_health_when_low;
   if (!stricmp(key, "combat_flanking")) return g_combat_flanking;
   if (!stricmp(key, "combat_debug")) return g_combat_debug;
   if (!stricmp(key, "teamplay_auto_detect")) return g_teamplay_auto_detect;
   if (!stricmp(key, "team_balance_bots")) return g_team_balance_bots;
   if (!stricmp(key, "friendly_fire_avoidance")) return g_friendly_fire_avoidance;
   if (!stricmp(key, "team_support_behavior")) return g_team_support_behavior;
   if (!stricmp(key, "movement_stuck_recovery")) return g_movement_stuck_recovery;
   if (!stricmp(key, "movement_item_priority")) return g_movement_item_priority;
   if (!stricmp(key, "movement_danger_memory")) return g_movement_danger_memory;
   if (!stricmp(key, "environment_use_enabled")) return g_environment_use_enabled;
   if (!stricmp(key, "environment_buttons_enabled")) return g_environment_buttons_enabled;
   if (!stricmp(key, "environment_lifts_enabled")) return g_environment_lifts_enabled;
   if (!stricmp(key, "environment_doors_enabled")) return g_environment_doors_enabled;
   if (!stricmp(key, "environment_health_stations_enabled")) return g_environment_health_stations_enabled;
   if (!stricmp(key, "environment_hev_stations_enabled")) return g_environment_hev_stations_enabled;
   {
      xaibot_extra_config_t *entry = extra_find(key);
      if (entry && entry->type == XAIBOT_EXTRA_BOOL)
         return parse_bool(entry->value);
   }
   return def_value;
}

int XaibotConfig_GetInt(const char *key, int def_value)
{
   if (!key) return def_value;
   if (!stricmp(key, "global_chat_cooldown")) return g_global_chat_cooldown;
   if (!stricmp(key, "per_bot_chat_cooldown")) return g_per_bot_chat_cooldown;
   if (!stricmp(key, "per_event_chat_cooldown")) return g_per_event_chat_cooldown;
   if (!stricmp(key, "max_messages_per_minute")) return g_max_messages_per_minute;
   if (!stricmp(key, "groq_timeout")) return g_groq_timeout;
   if (!stricmp(key, "groq_max_retries")) return g_groq_max_retries;
   if (!stricmp(key, "groq_max_prompt_length")) return g_groq_max_prompt_length;
   if (!stricmp(key, "groq_max_response_length")) return g_groq_max_response_length;
   if (!stricmp(key, "retreat_health_threshold")) return g_retreat_health_threshold;
   if (!stricmp(key, "banter_frequency")) return g_banter_frequency;
   if (!stricmp(key, "banter_min_delay")) return g_banter_min_delay;
   if (!stricmp(key, "auto_spawn_count")) return g_auto_spawn_count;
   if (!stricmp(key, "target_bot_count")) return g_target_bot_count;
   if (!stricmp(key, "chat_global_cooldown_seconds")) return g_chat_global_cooldown_seconds;
   if (!stricmp(key, "chat_per_bot_cooldown_seconds")) return g_chat_per_bot_cooldown_seconds;
   if (!stricmp(key, "chat_category_cooldown_seconds")) return g_chat_category_cooldown_seconds;
   if (!stricmp(key, "chat_max_recent_lines")) return g_chat_max_recent_lines;
   if (!stricmp(key, "log_level")) return g_log_level;
   if (!stricmp(key, "respawn_loadout_give_armor_chance")) return g_respawn_loadout_give_armor_chance;
   if (!stricmp(key, "respawn_loadout_give_grenade_chance")) return g_respawn_loadout_give_grenade_chance;
   if (!stricmp(key, "respawn_loadout_strong_weapon_chance")) return g_respawn_loadout_strong_weapon_chance;
   if (!stricmp(key, "combat_reaction_min_ms")) return g_combat_reaction_min_ms;
   if (!stricmp(key, "combat_reaction_max_ms")) return g_combat_reaction_max_ms;
   if (!stricmp(key, "combat_memory_seconds")) return g_combat_memory_seconds;
   {
      xaibot_extra_config_t *entry = extra_find(key);
      if (entry && entry->type == XAIBOT_EXTRA_INT)
         return atoi(entry->value);
   }
   return def_value;
}

float XaibotConfig_GetFloat(const char *key, float def_value)
{
   if (!key) return def_value;
   if (!stricmp(key, "personality_intensity")) return g_personality_intensity;
   if (!stricmp(key, "atmosphere_intensity")) return g_atmosphere_intensity;
   if (!stricmp(key, "emotional_memory_duration")) return g_emotional_memory_duration;
   if (!stricmp(key, "aggression_modifier")) return g_aggression_modifier;
   if (!stricmp(key, "reaction_modifier")) return g_reaction_modifier;
   if (!stricmp(key, "dodge_frequency")) return g_dodge_frequency;
   if (!stricmp(key, "groq_temperature")) return g_groq_temperature;
   if (!stricmp(key, "bot_spawn_delay_seconds")) return g_bot_spawn_delay_seconds;
   if (!stricmp(key, "bot_spawn_after_map_start_seconds")) return g_bot_spawn_after_map_start_seconds;
   if (!stricmp(key, "respawn_loadout_ammo_multiplier")) return g_respawn_loadout_ammo_multiplier;
   if (!stricmp(key, "combat_skill")) return g_combat_skill;
   {
      xaibot_extra_config_t *entry = extra_find(key);
      if (entry && entry->type == XAIBOT_EXTRA_FLOAT)
         return (float)atof(entry->value);
   }
   return def_value;
}

const char *XaibotConfig_GetString(const char *key, const char *def_value)
{
   if (!key) return def_value;
   if (!stricmp(key, "language")) return g_language;
   if (!stricmp(key, "gameplay_profile")) return g_gameplay_profile;
   if (!stricmp(key, "respawn_loadout_profile")) return g_respawn_loadout_profile;
   if (!stricmp(key, "combat_profile_name")) return g_combat_profile_name;
   if (!stricmp(key, "groq_key_path")) return g_groq_key_path;
   if (!stricmp(key, "groq_model")) return g_groq_model;
   if (!stricmp(key, "combat_profile")) return g_combat_profile;
   if (!stricmp(key, "movement_profile")) return g_movement_profile;
   {
      xaibot_extra_config_t *entry = extra_find(key);
      if (entry && entry->type == XAIBOT_EXTRA_STRING)
         return entry->value;
   }
   return def_value;
}

void XaibotConfig_SetBool(const char *key, int value)
{
   if (!key) return;
    if (!stricmp(key, "xai_enabled") || !stricmp(key, "xaibot_enabled")) g_xaibot_enabled = value;
    else if (!stricmp(key, "xai_system_platform_services")) g_xai_system_platform_services = value;
   else if (!stricmp(key, "ai_chat_enabled")) g_ai_chat_enabled = value;
   else if (!stricmp(key, "local_fallback_enabled")) g_local_fallback_enabled = value;
   else if (!stricmp(key, "menu_enabled")) g_menu_enabled = value;
   else if (!stricmp(key, "menu_hint_enabled")) g_menu_hint_enabled = value;
   else if (!stricmp(key, "debug")) g_debug = value;
   else if (!stricmp(key, "groq_enabled")) g_groq_enabled = value;
   else if (!stricmp(key, "groq_bridge_enabled")) g_groq_bridge_enabled = value;
   else if (!stricmp(key, "respond_to_kills")) g_respond_to_kills = value;
   else if (!stricmp(key, "respond_to_deaths")) g_respond_to_deaths = value;
   else if (!stricmp(key, "respond_to_low_health")) g_respond_to_low_health = value;
   else if (!stricmp(key, "idle_chatter_enabled")) g_idle_chatter_enabled = value;
   else if (!stricmp(key, "player_chat_response_enabled")) g_player_chat_response_enabled = value;
   else if (!stricmp(key, "map_location_comments_enabled")) g_map_location_comments_enabled = value;
   else if (!stricmp(key, "personality_enabled")) g_personality_enabled = value;
   else if (!stricmp(key, "emotion_enabled")) g_emotion_enabled = value;
   else if (!stricmp(key, "atmosphere_enabled")) g_atmosphere_enabled = value;
   else if (!stricmp(key, "dynamic_difficulty_enabled")) g_dynamic_difficulty_enabled = value;
   else if (!stricmp(key, "bot_banter_enabled")) g_bot_banter_enabled = value;
   else if (!stricmp(key, "help_requests_enabled")) g_help_requests_enabled = value;
   else if (!stricmp(key, "tactical_radio_enabled")) g_tactical_radio_enabled = value;
   else if (!stricmp(key, "bot_jokes_enabled")) g_bot_jokes_enabled = value;
   else if (!stricmp(key, "rivalry_conversations_enabled")) g_rivalry_conversations_enabled = value;
   else if (!stricmp(key, "duplicate_suppression_enabled")) g_duplicate_suppression_enabled = value;
   else if (!stricmp(key, "emergency_mute_ai_chat")) g_emergency_mute_ai_chat = value;
   else if (!stricmp(key, "pro_behavior_enabled")) g_pro_behavior_enabled = value;
   else if (!stricmp(key, "classic_legacy_style_enabled")) g_classic_legacy_style_enabled = value;
   else if (!stricmp(key, "classic_akimbot_style_enabled")) g_classic_akimbot_style_enabled = value;
   else if (!stricmp(key, "humanlike_mistakes_enabled")) g_humanlike_mistakes_enabled = value;
   else if (!stricmp(key, "weapon_intelligence_enabled")) g_weapon_intelligence_enabled = value;
   else if (!stricmp(key, "stuck_recovery_enabled")) g_stuck_recovery_enabled = value;
   else if (!stricmp(key, "random_personality_enabled")) g_random_personality_enabled = value;
   else if (!stricmp(key, "rivalry_enabled")) g_rivalry_enabled = value;
   else if (!stricmp(key, "fear_enabled")) g_fear_enabled = value;
   else if (!stricmp(key, "frustration_enabled")) g_frustration_enabled = value;
   else if (!stricmp(key, "revenge_memory_enabled")) g_revenge_memory_enabled = value;
   else if (!stricmp(key, "auto_spawn_bots")) g_auto_spawn_bots = value;
   else if (!stricmp(key, "auto_fill_server")) g_auto_fill_server = value;
   else if (!stricmp(key, "allow_legacy_cfg_bot_spawn")) g_allow_legacy_cfg_bot_spawn = value;
   else if (!stricmp(key, "manual_bot_control")) g_manual_bot_control = value;
   else if (!stricmp(key, "classic_chat_enabled")) g_classic_chat_enabled = value;
   else if (!stricmp(key, "fallback_chat_enabled")) g_fallback_chat_enabled = value;
   else if (!stricmp(key, "xai_chat_enabled") || !stricmp(key, "xaibot_chat_enabled")) g_xaibot_chat_enabled = value;
   else if (!stricmp(key, "chat_rate_limit_enabled")) g_chat_rate_limit_enabled = value;
   else if (!stricmp(key, "chat_anti_repeat_cache")) g_chat_anti_repeat_cache = value;
   else if (!stricmp(key, "chat_react_to_kills")) g_chat_react_to_kills = value;
   else if (!stricmp(key, "chat_react_to_deaths")) g_chat_react_to_deaths = value;
   else if (!stricmp(key, "chat_react_to_player_join")) g_chat_react_to_player_join = value;
   else if (!stricmp(key, "chat_react_to_low_health")) g_chat_react_to_low_health = value;
   else if (!stricmp(key, "chat_react_to_teamplay")) g_chat_react_to_teamplay = value;
   else if (!stricmp(key, "groq_debug")) g_groq_debug = value;
   else if (!stricmp(key, "teamplay_support_enabled")) g_teamplay_support_enabled = value;
   else if (!stricmp(key, "weapon_ai_enabled")) g_weapon_ai_enabled = value;
   else if (!stricmp(key, "weapon_pickup_scoring")) g_weapon_pickup_scoring = value;
   else if (!stricmp(key, "weapon_switch_scoring")) g_weapon_switch_scoring = value;
   else if (!stricmp(key, "weapon_low_ammo_behavior")) g_weapon_low_ammo_behavior = value;
   else if (!stricmp(key, "weapon_prefer_stronger_pickups")) g_weapon_prefer_stronger_pickups = value;
   else if (!stricmp(key, "weapon_allow_drop_weak")) g_weapon_allow_drop_weak = value;
   else if (!stricmp(key, "weapon_debug")) g_weapon_debug = value;
   else if (!stricmp(key, "respawn_loadout_enabled")) g_respawn_loadout_enabled = value;
   else if (!stricmp(key, "respawn_loadout_randomize")) g_respawn_loadout_randomize = value;
   else if (!stricmp(key, "combat_ai_enabled")) g_combat_ai_enabled = value;
   else if (!stricmp(key, "combat_strafe")) g_combat_strafe = value;
   else if (!stricmp(key, "combat_retreat_low_health")) g_combat_retreat_low_health = value;
   else if (!stricmp(key, "combat_seek_weapon_when_weak")) g_combat_seek_weapon_when_weak = value;
   else if (!stricmp(key, "combat_seek_ammo_when_low")) g_combat_seek_ammo_when_low = value;
   else if (!stricmp(key, "combat_seek_health_when_low")) g_combat_seek_health_when_low = value;
   else if (!stricmp(key, "combat_flanking")) g_combat_flanking = value;
   else if (!stricmp(key, "combat_debug")) g_combat_debug = value;
   else if (!stricmp(key, "teamplay_auto_detect")) g_teamplay_auto_detect = value;
   else if (!stricmp(key, "team_balance_bots")) g_team_balance_bots = value;
   else if (!stricmp(key, "friendly_fire_avoidance")) g_friendly_fire_avoidance = value;
   else if (!stricmp(key, "team_support_behavior")) g_team_support_behavior = value;
   else if (!stricmp(key, "movement_stuck_recovery")) g_movement_stuck_recovery = value;
   else if (!stricmp(key, "movement_item_priority")) g_movement_item_priority = value;
   else if (!stricmp(key, "movement_danger_memory")) g_movement_danger_memory = value;
   else if (!stricmp(key, "environment_use_enabled")) g_environment_use_enabled = value;
   else if (!stricmp(key, "environment_buttons_enabled")) g_environment_buttons_enabled = value;
   else if (!stricmp(key, "environment_lifts_enabled")) g_environment_lifts_enabled = value;
   else if (!stricmp(key, "environment_doors_enabled")) g_environment_doors_enabled = value;
   else if (!stricmp(key, "environment_health_stations_enabled")) g_environment_health_stations_enabled = value;
   else if (!stricmp(key, "environment_hev_stations_enabled")) g_environment_hev_stations_enabled = value;
   else
   {
      char text[16];
      safevoid_snprintf(text, sizeof(text), "%d", value ? 1 : 0);
      extra_set_text(key, text);
   }
}

void XaibotConfig_SetInt(const char *key, int value)
{
   if (!key) return;
   if (!stricmp(key, "global_chat_cooldown")) g_global_chat_cooldown = value;
   else if (!stricmp(key, "chat_global_cooldown_seconds")) g_chat_global_cooldown_seconds = value;
   else if (!stricmp(key, "chat_per_bot_cooldown_seconds")) g_chat_per_bot_cooldown_seconds = value;
   else if (!stricmp(key, "chat_category_cooldown_seconds")) g_chat_category_cooldown_seconds = value;
   else if (!stricmp(key, "chat_max_recent_lines")) g_chat_max_recent_lines = value;
   else if (!stricmp(key, "per_bot_chat_cooldown")) g_per_bot_chat_cooldown = value;
   else if (!stricmp(key, "per_event_chat_cooldown")) g_per_event_chat_cooldown = value;
   else if (!stricmp(key, "max_messages_per_minute")) g_max_messages_per_minute = value;
   else if (!stricmp(key, "groq_timeout")) g_groq_timeout = value;
   else if (!stricmp(key, "groq_max_retries")) g_groq_max_retries = value;
   else if (!stricmp(key, "groq_max_prompt_length")) g_groq_max_prompt_length = value;
   else if (!stricmp(key, "groq_max_response_length")) g_groq_max_response_length = value;
   else if (!stricmp(key, "retreat_health_threshold")) g_retreat_health_threshold = value;
   else if (!stricmp(key, "banter_frequency")) g_banter_frequency = value;
   else if (!stricmp(key, "banter_min_delay")) g_banter_min_delay = value;
   else if (!stricmp(key, "auto_spawn_count")) g_auto_spawn_count = value;
   else if (!stricmp(key, "target_bot_count")) g_target_bot_count = value;
   else if (!stricmp(key, "log_level")) g_log_level = value;
   else if (!stricmp(key, "respawn_loadout_give_armor_chance")) g_respawn_loadout_give_armor_chance = value;
   else if (!stricmp(key, "respawn_loadout_give_grenade_chance")) g_respawn_loadout_give_grenade_chance = value;
   else if (!stricmp(key, "respawn_loadout_strong_weapon_chance")) g_respawn_loadout_strong_weapon_chance = value;
   else if (!stricmp(key, "combat_reaction_min_ms")) g_combat_reaction_min_ms = value;
   else if (!stricmp(key, "combat_reaction_max_ms")) g_combat_reaction_max_ms = value;
   else if (!stricmp(key, "combat_memory_seconds")) g_combat_memory_seconds = value;
   else
   {
      char text[32];
      safevoid_snprintf(text, sizeof(text), "%d", value);
      extra_set_text(key, text);
   }
}

void XaibotConfig_SetFloat(const char *key, float value)
{
   if (!key) return;
   if (!stricmp(key, "personality_intensity")) g_personality_intensity = value;
   else if (!stricmp(key, "bot_spawn_delay_seconds")) g_bot_spawn_delay_seconds = value;
   else if (!stricmp(key, "bot_spawn_after_map_start_seconds")) g_bot_spawn_after_map_start_seconds = value;
   else if (!stricmp(key, "atmosphere_intensity")) g_atmosphere_intensity = value;
   else if (!stricmp(key, "emotional_memory_duration")) g_emotional_memory_duration = value;
   else if (!stricmp(key, "aggression_modifier")) g_aggression_modifier = value;
   else if (!stricmp(key, "reaction_modifier")) g_reaction_modifier = value;
   else if (!stricmp(key, "dodge_frequency")) g_dodge_frequency = value;
   else if (!stricmp(key, "groq_temperature")) g_groq_temperature = value;
   else
   {
      char text[32];
      safevoid_snprintf(text, sizeof(text), "%.3f", value);
      extra_set_text(key, text);
   }
}

void XaibotConfig_SetString(const char *key, const char *value)
{
   if (!key || !value) return;
   if (!stricmp(key, "language")) safe_strcopy(g_language, sizeof(g_language), value);
   else if (!stricmp(key, "combat_profile")) safe_strcopy(g_combat_profile, sizeof(g_combat_profile), value);
   else if (!stricmp(key, "movement_profile")) safe_strcopy(g_movement_profile, sizeof(g_movement_profile), value);
   else if (!stricmp(key, "gameplay_profile")) safe_strcopy(g_gameplay_profile, sizeof(g_gameplay_profile), value);
   else if (!stricmp(key, "groq_key_path")) safe_strcopy(g_groq_key_path, sizeof(g_groq_key_path), value);
   else if (!stricmp(key, "groq_model")) safe_strcopy(g_groq_model, sizeof(g_groq_model), value);
   else extra_set_text(key, value);
}

int XaibotConfig_IsEnabled(void) { return g_xaibot_enabled && g_ai_chat_enabled; }
const char *XaibotConfig_GetLanguage(void) { return g_language; }
int XaibotConfig_GroqEnabled(void) { return g_groq_enabled; }
int XaibotConfig_BotBanterEnabled(void) { return g_bot_banter_enabled; }
int XaibotConfig_PersonalityEnabled(void) { return g_personality_enabled; }
int XaibotConfig_EmotionEnabled(void) { return g_emotion_enabled; }
int XaibotConfig_AtmosphereEnabled(void) { return g_atmosphere_enabled; }
int XaibotConfig_DynamicDifficultyEnabled(void) { return g_dynamic_difficulty_enabled; }
int XaibotConfig_GlobalChatCooldown(void) { return g_global_chat_cooldown; }
int XaibotConfig_PerBotChatCooldown(void) { return g_per_bot_chat_cooldown; }
int XaibotConfig_MaxMessagesPerMinute(void) { return g_max_messages_per_minute; }
int XaibotConfig_GlobalChatCooldownSeconds(void) { return g_chat_global_cooldown_seconds; }
int XaibotConfig_PerBotChatCooldownSeconds(void) { return g_chat_per_bot_cooldown_seconds; }
int XaibotConfig_CategoryChatCooldownSeconds(void) { return g_chat_category_cooldown_seconds; }
int XaibotConfig_MaxRecentChatLines(void) { return g_chat_max_recent_lines; }
const char *XaibotConfig_GameplayProfile(void) { return g_gameplay_profile; }
const char *XaibotConfig_GroqKeyPath(void) { return g_groq_key_path; }
int XaibotConfig_MenuEnabled(void) { return g_menu_enabled; }
int XaibotConfig_Debug(void) { return g_debug; }
int XaibotConfig_LocalFallbackEnabled(void) { return g_local_fallback_enabled; }
int XaibotConfig_AiChatEnabled(void) { return g_ai_chat_enabled; }
int XaibotConfig_EmergencyMute(void) { return g_emergency_mute_ai_chat; }
int XaibotConfig_PlayerChatResponseEnabled(void) { return g_player_chat_response_enabled; }
int XaibotConfig_MapLocationCommentsEnabled(void) { return g_map_location_comments_enabled; }
int XaibotConfig_MenuHintEnabled(void) { return g_menu_hint_enabled; }
int XaibotConfig_GroqBridgeEnabled(void) { return g_groq_bridge_enabled; }
int XaibotConfig_RespondToKills(void) { return g_respond_to_kills; }
int XaibotConfig_RespondToDeaths(void) { return g_respond_to_deaths; }
int XaibotConfig_RespondToLowHealth(void) { return g_respond_to_low_health; }
int XaibotConfig_IdleChatterEnabled(void) { return g_idle_chatter_enabled; }
int XaibotConfig_PersonalityIntensityEnabled(void) { return g_personality_intensity_enabled; }
float XaibotConfig_PersonalityIntensity(void) { return g_personality_intensity; }
float XaibotConfig_AtmosphereIntensity(void) { return g_atmosphere_intensity; }
float XaibotConfig_EmotionMemoryDuration(void) { return g_emotional_memory_duration; }
float XaibotConfig_AggressionModifier(void) { return g_aggression_modifier; }
float XaibotConfig_ReactionModifier(void) { return g_reaction_modifier; }
float XaibotConfig_DodgeFrequency(void) { return g_dodge_frequency; }
int XaibotConfig_RetreatHealthThreshold(void) { return g_retreat_health_threshold; }
int XaibotConfig_WeaponIntelligenceEnabled(void) { return g_weapon_intelligence_enabled; }
int XaibotConfig_StuckRecoveryEnabled(void) { return g_stuck_recovery_enabled; }
int XaibotConfig_DuplicateSuppressionEnabled(void) { return g_duplicate_suppression_enabled; }
