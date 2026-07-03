#include <amxxmodule.h>

#include "../../../modules/xai_groq_bridge/xai_groq_bridge.h"

#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
# include <windows.h>
#else
# include <dlfcn.h>
#endif

static const xai_groq_bridge_v1 *g_bridge;

static bool bridge_valid(const xai_groq_bridge_v1 *bridge)
{
	return bridge != nullptr
		&& bridge->abi_version == XAI_GROQ_BRIDGE_ABI_V1
		&& bridge->struct_size >= sizeof(xai_groq_bridge_v1)
		&& bridge->submit != nullptr
		&& bridge->poll != nullptr
		&& bridge->busy != nullptr;
}

static const xai_groq_bridge_v1 *resolve_bridge()
{
	if (bridge_valid(g_bridge))
		return g_bridge;
	xai_groq_bridge_query_fn query = nullptr;
#if defined(_WIN32)
	HMODULE runtime = GetModuleHandleA("xai_system_metahook.dll");
	if (runtime != nullptr)
		query = reinterpret_cast<xai_groq_bridge_query_fn>(
			GetProcAddress(runtime, "XAI_GroqBridge_Query"));
#else
	query = reinterpret_cast<xai_groq_bridge_query_fn>(
		dlsym(RTLD_DEFAULT, "XAI_GroqBridge_Query"));
#endif
	if (query == nullptr)
		return nullptr;
	const auto bridge = query(XAI_GROQ_BRIDGE_ABI_V1);
	if (!bridge_valid(bridge))
		return nullptr;
	g_bridge = bridge;
	return g_bridge;
}

static cell AMX_NATIVE_CALL native_submit(AMX *amx, cell *params)
{
	const auto bridge = resolve_bridge();
	int length = 0;
	const char *prompt = MF_GetAmxString(amx, params[2], 0, &length);
	if (bridge == nullptr || params[1] < 1 || params[1] > 32
		|| prompt == nullptr || length < 1 || length > 1200)
		return 0;
	return bridge->submit(static_cast<int>(params[1]), prompt);
}

static cell AMX_NATIVE_CALL native_poll(AMX *amx, cell *params)
{
	const auto bridge = resolve_bridge();
	char response[512];
	int player = 0;
	if (bridge == nullptr || params[2] <= 0)
	{
		MF_SetAmxString(amx, params[1], "", static_cast<int>(params[2]));
		*MF_GetAmxAddr(amx, params[3]) = 0;
		return 0;
	}
	const int result = bridge->poll(response, sizeof(response), &player);
	*MF_GetAmxAddr(amx, params[3]) = player;
	if (result <= 0)
	{
		MF_SetAmxString(amx, params[1], "", static_cast<int>(params[2]));
		return result;
	}
	MF_SetAmxString(
		amx, params[1], response, static_cast<int>(params[2]));
	return result;
}

static cell AMX_NATIVE_CALL native_busy(AMX *, cell *)
{
	const auto bridge = resolve_bridge();
	return bridge == nullptr ? 0 : bridge->busy();
}

static AMX_NATIVE_INFO g_natives[] = {
	{"xai_groq_submit", native_submit},
	{"xai_groq_poll", native_poll},
	{"xai_groq_busy", native_busy},
	{nullptr, nullptr}
};

void OnAmxxAttach()
{
	MF_AddNatives(g_natives);
}

void OnAmxxDetach()
{
	g_bridge = nullptr;
}

void OnPluginsLoaded()
{
	resolve_bridge();
}
