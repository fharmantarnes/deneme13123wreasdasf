#include <amxxmodule.h>

#include <cmath>
#include <string.h>

#define XAI_MAX_PLAYERS 32
#define XAI_SHIELD_MAX_SECONDS 60.0f

struct xai_shield_state
{
	bool active;
	int saved_flags;
	float saved_takedamage;
	float expires_at;
	int options;
};

static xai_shield_state g_shields[XAI_MAX_PLAYERS + 1];

static int player_index(edict_t *player)
{
	if (player == nullptr)
		return 0;
	const int index = ENTINDEX(player);
	return index >= 1 && index <= XAI_MAX_PLAYERS ? index : 0;
}

static bool valid_player(int index)
{
	return index >= 1 && index <= gpGlobals->maxClients
		&& MF_IsPlayerIngame(index)
		&& MF_GetPlayerEdict(index) != nullptr;
}

static void shield_remove(int index)
{
	if (index < 1 || index > XAI_MAX_PLAYERS || !g_shields[index].active)
		return;

	edict_t *player = MF_GetPlayerEdict(index);
	if (player != nullptr && !player->free)
	{
		if ((player->v.flags & FL_GODMODE) != 0)
		{
			player->v.flags &= ~FL_GODMODE;
			player->v.flags |= g_shields[index].saved_flags & FL_GODMODE;
		}
		if (player->v.takedamage == DAMAGE_NO)
			player->v.takedamage = g_shields[index].saved_takedamage;
	}
	memset(&g_shields[index], 0, sizeof(g_shields[index]));
}

static cell AMX_NATIVE_CALL native_shield_apply(AMX *, cell *params)
{
	const int index = static_cast<int>(params[1]);
	float seconds = amx_ctof(params[2]);
	if (!valid_player(index) || !std::isfinite(seconds)
		|| seconds <= 0.0f || seconds > XAI_SHIELD_MAX_SECONDS)
		return 0;

	edict_t *player = MF_GetPlayerEdict(index);
	if (!g_shields[index].active)
	{
		g_shields[index].saved_flags = player->v.flags;
		g_shields[index].saved_takedamage = player->v.takedamage;
	}
	g_shields[index].active = true;
	g_shields[index].expires_at = gpGlobals->time + seconds;
	g_shields[index].options = static_cast<int>(params[3]);
	player->v.flags |= FL_GODMODE;
	player->v.takedamage = DAMAGE_NO;
	return 1;
}

static cell AMX_NATIVE_CALL native_shield_remove(AMX *, cell *params)
{
	const int index = static_cast<int>(params[1]);
	if (index < 1 || index > XAI_MAX_PLAYERS)
		return 0;
	const bool was_active = g_shields[index].active;
	shield_remove(index);
	return was_active ? 1 : 0;
}

static cell AMX_NATIVE_CALL native_shield_active(AMX *, cell *params)
{
	const int index = static_cast<int>(params[1]);
	return index >= 1 && index <= XAI_MAX_PLAYERS
		&& g_shields[index].active
		&& g_shields[index].expires_at > gpGlobals->time;
}

static AMX_NATIVE_INFO g_natives[] = {
	{"xai_shield_apply", native_shield_apply},
	{"xai_shield_remove", native_shield_remove},
	{"xai_shield_active", native_shield_active},
	{nullptr, nullptr}
};

void OnAmxxAttach()
{
	memset(g_shields, 0, sizeof(g_shields));
	MF_AddNatives(g_natives);
}

void StartFrame()
{
	for (int index = 1; index <= XAI_MAX_PLAYERS; ++index)
		if (g_shields[index].active
			&& g_shields[index].expires_at <= gpGlobals->time)
			shield_remove(index);
	RETURN_META(MRES_IGNORED);
}

void PlayerPreThink(edict_t *player)
{
	const int index = player_index(player);
	if (index && g_shields[index].active
		&& (player->v.button & (IN_ATTACK | IN_ATTACK2)) != 0)
		shield_remove(index);
	RETURN_META(MRES_IGNORED);
}

void DispatchTouch(edict_t *touched, edict_t *other)
{
	const int index = player_index(other);
	const char *classname = touched == nullptr
		? nullptr : STRING(touched->v.classname);
	if (index && g_shields[index].active && classname != nullptr
		&& strcmp(classname, "trigger_hurt") == 0)
		RETURN_META(MRES_SUPERCEDE);
	RETURN_META(MRES_IGNORED);
}

void ClientDisconnect(edict_t *player)
{
	shield_remove(player_index(player));
	RETURN_META(MRES_IGNORED);
}

void ServerDeactivate()
{
	for (int index = 1; index <= XAI_MAX_PLAYERS; ++index)
		shield_remove(index);
	RETURN_META(MRES_IGNORED);
}
