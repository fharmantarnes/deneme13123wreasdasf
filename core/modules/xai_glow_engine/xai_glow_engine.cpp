#include <amxxmodule.h>

#include <cmath>
#include <string.h>

#define XAI_MAX_PLAYERS 32
#define XAI_GLOW_MAX_SECONDS 300.0f

struct xai_glow_state
{
	bool active;
	int saved_fx;
	int saved_mode;
	float saved_amount;
	Vector saved_color;
	Vector applied_color;
	float expires_at;
};

static xai_glow_state g_glows[XAI_MAX_PLAYERS + 1];

static bool same_color(const Vector &left, const Vector &right)
{
	return left.x == right.x && left.y == right.y && left.z == right.z;
}

static bool valid_player(int index)
{
	return index >= 1 && index <= gpGlobals->maxClients
		&& MF_IsPlayerIngame(index)
		&& MF_GetPlayerEdict(index) != nullptr;
}

static void glow_clear(int index)
{
	if (index < 1 || index > XAI_MAX_PLAYERS || !g_glows[index].active)
		return;
	edict_t *player = MF_GetPlayerEdict(index);
	if (player != nullptr && !player->free
		&& player->v.renderfx == kRenderFxGlowShell
		&& same_color(
			player->v.rendercolor, g_glows[index].applied_color))
	{
		player->v.renderfx = g_glows[index].saved_fx;
		player->v.rendermode = g_glows[index].saved_mode;
		player->v.renderamt = g_glows[index].saved_amount;
		player->v.rendercolor = g_glows[index].saved_color;
	}
	memset(&g_glows[index], 0, sizeof(g_glows[index]));
}

static cell AMX_NATIVE_CALL native_glow_apply(AMX *, cell *params)
{
	const int index = static_cast<int>(params[1]);
	const int red = static_cast<int>(params[2]);
	const int green = static_cast<int>(params[3]);
	const int blue = static_cast<int>(params[4]);
	const float seconds = amx_ctof(params[5]);
	if (!valid_player(index) || red < 0 || red > 255
		|| green < 0 || green > 255 || blue < 0 || blue > 255
		|| !std::isfinite(seconds) || seconds <= 0.0f
		|| seconds > XAI_GLOW_MAX_SECONDS)
		return 0;

	edict_t *player = MF_GetPlayerEdict(index);
	if (!g_glows[index].active)
	{
		g_glows[index].saved_fx = player->v.renderfx;
		g_glows[index].saved_mode = player->v.rendermode;
		g_glows[index].saved_amount = player->v.renderamt;
		g_glows[index].saved_color = player->v.rendercolor;
	}
	g_glows[index].active = true;
	g_glows[index].applied_color =
		Vector(static_cast<float>(red), static_cast<float>(green),
			static_cast<float>(blue));
	g_glows[index].expires_at = gpGlobals->time + seconds;
	player->v.renderfx = kRenderFxGlowShell;
	player->v.rendermode = kRenderNormal;
	player->v.renderamt = 16.0f;
	player->v.rendercolor = g_glows[index].applied_color;
	return 1;
}

static cell AMX_NATIVE_CALL native_glow_clear(AMX *, cell *params)
{
	const int index = static_cast<int>(params[1]);
	if (index < 1 || index > XAI_MAX_PLAYERS)
		return 0;
	const bool was_active = g_glows[index].active;
	glow_clear(index);
	return was_active ? 1 : 0;
}

static AMX_NATIVE_INFO g_natives[] = {
	{"xai_glow_apply", native_glow_apply},
	{"xai_glow_clear", native_glow_clear},
	{nullptr, nullptr}
};

void OnAmxxAttach()
{
	memset(g_glows, 0, sizeof(g_glows));
	MF_AddNatives(g_natives);
}

void StartFrame()
{
	for (int index = 1; index <= XAI_MAX_PLAYERS; ++index)
		if (g_glows[index].active
			&& g_glows[index].expires_at <= gpGlobals->time)
			glow_clear(index);
	RETURN_META(MRES_IGNORED);
}

void ClientDisconnect(edict_t *player)
{
	if (player != nullptr)
		glow_clear(ENTINDEX(player));
	RETURN_META(MRES_IGNORED);
}

void ServerDeactivate()
{
	for (int index = 1; index <= XAI_MAX_PLAYERS; ++index)
		glow_clear(index);
	RETURN_META(MRES_IGNORED);
}
