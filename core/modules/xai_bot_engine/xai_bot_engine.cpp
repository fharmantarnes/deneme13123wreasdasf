#include <amxxmodule.h>

#include "../../../modules/xai_bot_engine/xai_bot_bridge.h"

#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
# include <windows.h>
#else
# include <dlfcn.h>
#endif

static const xai_bot_bridge_v1 *g_bridge = nullptr;

static bool bridge_valid(const xai_bot_bridge_v1 *bridge)
{
	return bridge != nullptr
		&& bridge->abi_version == XAI_BOT_BRIDGE_ABI_V1
		&& bridge->struct_size >= sizeof(xai_bot_bridge_v1)
		&& bridge->bot_add != nullptr
		&& bridge->bot_remove != nullptr
		&& bridge->bot_count != nullptr
		&& bridge->bot_get_account != nullptr
		&& bridge->bot_set_goal != nullptr
		&& bridge->bot_set_bg_team != nullptr
		&& bridge->bot_get_stats != nullptr
		&& bridge->bot_force_login != nullptr
		&& bridge->bot_shop_tick != nullptr
		&& bridge->bot_get_coin != nullptr
		&& bridge->bot_credit_coin != nullptr
		&& bridge->bot_spend_coin != nullptr
		&& bridge->config_reload != nullptr;
}

static const xai_bot_bridge_v1 *resolve_bridge()
{
	if (bridge_valid(g_bridge))
		return g_bridge;

	xai_bot_bridge_query_fn query = nullptr;
#if defined(_WIN32)
	HMODULE runtime = GetModuleHandleA("xai_system_metahook.dll");
	if (runtime != nullptr)
		query = reinterpret_cast<xai_bot_bridge_query_fn>(
			GetProcAddress(runtime, "XAI_BotBridge_Query"));
#else
	query = reinterpret_cast<xai_bot_bridge_query_fn>(
		dlsym(RTLD_DEFAULT, "XAI_BotBridge_Query"));
#endif
	if (query == nullptr)
		return nullptr;

	const auto bridge = query(XAI_BOT_BRIDGE_ABI_V1);
	if (!bridge_valid(bridge))
		return nullptr;
	g_bridge = bridge;
	return g_bridge;
}

static cell AMX_NATIVE_CALL native_bot_add(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	if (bridge == nullptr || params[1] < 1 || params[1] > 32)
		return 0;
	return bridge->bot_add(static_cast<int>(params[1]));
}

static cell AMX_NATIVE_CALL native_bot_remove(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_remove(static_cast<int>(params[1]));
}

static cell AMX_NATIVE_CALL native_bot_count(AMX *, cell *)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0 : bridge->bot_count();
}

static cell AMX_NATIVE_CALL native_bot_get_account(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: static_cast<cell>(
			bridge->bot_get_account(static_cast<int>(params[1])));
}

static cell AMX_NATIVE_CALL native_bot_set_goal(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_set_goal(
			static_cast<int>(params[1]), static_cast<int>(params[2]));
}

static cell AMX_NATIVE_CALL native_bot_set_bg_team(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_set_bg_team(
			static_cast<int>(params[1]), static_cast<int>(params[2]));
}

static cell AMX_NATIVE_CALL native_bot_get_stats(AMX *amx, cell *params)
{
	const auto bridge = resolve_bridge();
	char stats[512];
	if (bridge == nullptr || params[3] <= 0)
		return 0;
	const int length = bridge->bot_get_stats(
		static_cast<int>(params[1]), stats, sizeof(stats));
	if (length <= 0)
	{
		MF_SetAmxString(amx, params[2], "", static_cast<int>(params[3]));
		return 0;
	}
	MF_SetAmxString(
		amx, params[2], stats, static_cast<int>(params[3]));
	return length;
}

static cell AMX_NATIVE_CALL native_bot_force_login(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_force_login(static_cast<int>(params[1]));
}

static cell AMX_NATIVE_CALL native_bot_shop_tick(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_shop_tick(static_cast<int>(params[1]));
}

static cell AMX_NATIVE_CALL native_bot_bridge_ready(AMX *, cell *)
{
	return resolve_bridge() != nullptr ? 1 : 0;
}

static cell AMX_NATIVE_CALL native_bot_get_coin(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_get_coin(static_cast<int>(params[1]));
}

static cell AMX_NATIVE_CALL native_bot_credit_coin(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_credit_coin(
			static_cast<int>(params[1]), static_cast<int>(params[2]));
}

static cell AMX_NATIVE_CALL native_bot_spend_coin(AMX *, cell *params)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0
		: bridge->bot_spend_coin(
			static_cast<int>(params[1]), static_cast<int>(params[2]));
}

static cell AMX_NATIVE_CALL native_bot_config_reload(AMX *, cell *)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0 : bridge->config_reload();
}

static AMX_NATIVE_INFO g_xai_bot_natives[] = {
	{"xai_bot_add", native_bot_add},
	{"xai_bot_remove", native_bot_remove},
	{"xai_bot_count", native_bot_count},
	{"xai_bot_get_account", native_bot_get_account},
	{"xai_bot_set_goal", native_bot_set_goal},
	{"xai_bot_set_bg_team", native_bot_set_bg_team},
	{"xai_bot_get_stats", native_bot_get_stats},
	{"xai_bot_force_login", native_bot_force_login},
	{"xai_bot_shop_tick", native_bot_shop_tick},
	{"xai_bot_coin_get", native_bot_get_coin},
	{"xai_bot_coin_credit", native_bot_credit_coin},
	{"xai_bot_coin_spend", native_bot_spend_coin},
	{"xai_bot_config_reload", native_bot_config_reload},
	{"xai_bot_bridge_ready", native_bot_bridge_ready},
	{nullptr, nullptr}
};

void OnAmxxAttach()
{
	MF_AddNatives(g_xai_bot_natives);
}

void OnAmxxDetach()
{
	g_bridge = nullptr;
}

void OnPluginsLoaded()
{
	resolve_bridge();
}
