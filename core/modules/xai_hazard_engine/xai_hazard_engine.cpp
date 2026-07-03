#include <amxxmodule.h>

#include <string.h>

#define XAI_HAZARD_MAX_ENTITIES 256
#define XAI_HAZARD_MAX_SAFEZONES 64
#define XAI_HAZARD_SAFE_DISTANCE 384.0f

struct xai_hazard_node
{
	edict_t *entity;
	const char *classname;
	const char *target;
	const char *targetname;
	bool hazard;
};

static xai_hazard_node g_nodes[XAI_HAZARD_MAX_ENTITIES];
static Vector g_safezones[XAI_HAZARD_MAX_SAFEZONES];
static int g_node_count;
static int g_hazard_count;
static int g_safezone_count;
static float g_chain_active_until;
static float g_next_refresh;
static bool g_active;

static bool class_is(const char *value, const char *expected)
{
	return value != nullptr && expected != nullptr
		&& strcmp(value, expected) == 0;
}

static bool is_hazard_class(const char *classname)
{
	return class_is(classname, "trigger_hurt")
		|| class_is(classname, "env_explosion");
}

static bool is_chain_class(const char *classname)
{
	return class_is(classname, "func_button")
		|| class_is(classname, "multi_manager");
}

static bool is_spawn_class(const char *classname)
{
	return class_is(classname, "info_player_start")
		|| class_is(classname, "info_player_deathmatch")
		|| class_is(classname, "info_player_coop");
}

static float distance_squared(const Vector &left, const Vector &right)
{
	const float x = left.x - right.x;
	const float y = left.y - right.y;
	const float z = left.z - right.z;
	return x * x + y * y + z * z;
}

static int find_node(edict_t *entity)
{
	for (int index = 0; index < g_node_count; ++index)
		if (g_nodes[index].entity == entity)
			return index;
	return -1;
}

static bool chain_reaches_hazard(edict_t *origin)
{
	int queue[XAI_HAZARD_MAX_ENTITIES];
	bool visited[XAI_HAZARD_MAX_ENTITIES];
	int head = 0;
	int tail = 0;
	memset(visited, 0, sizeof(visited));
	const int first = find_node(origin);
	if (first < 0)
		return false;
	queue[tail++] = first;
	visited[first] = true;

	while (head < tail)
	{
		const xai_hazard_node &current = g_nodes[queue[head++]];
		if (current.hazard)
			return true;
		if (current.target == nullptr || current.target[0] == '\0')
			continue;
		for (int index = 0; index < g_node_count; ++index)
		{
			if (!visited[index] && g_nodes[index].targetname != nullptr
				&& strcmp(current.target, g_nodes[index].targetname) == 0)
			{
				visited[index] = true;
				queue[tail++] = index;
				if (tail >= XAI_HAZARD_MAX_ENTITIES)
					break;
			}
		}
	}
	return false;
}

static void scan_map(edict_t *entities, int entity_count)
{
	g_node_count = 0;
	g_hazard_count = 0;
	g_safezone_count = 0;
	g_chain_active_until = 0.0f;
	g_active = false;

	const int bounded = entity_count < XAI_HAZARD_MAX_ENTITIES
		? entity_count : XAI_HAZARD_MAX_ENTITIES;
	for (int index = 0; index < bounded; ++index)
	{
		edict_t *entity = &entities[index];
		if (entity->free || FStringNull(entity->v.classname))
			continue;
		xai_hazard_node &node = g_nodes[g_node_count++];
		node.entity = entity;
		node.classname = STRING(entity->v.classname);
		node.target = FStringNull(entity->v.target)
			? nullptr : STRING(entity->v.target);
		node.targetname = FStringNull(entity->v.targetname)
			? nullptr : STRING(entity->v.targetname);
		node.hazard = is_hazard_class(node.classname);
		if (node.hazard)
			++g_hazard_count;
	}

	const float minimum = XAI_HAZARD_SAFE_DISTANCE * XAI_HAZARD_SAFE_DISTANCE;
	for (int index = 0; index < g_node_count
		&& g_safezone_count < XAI_HAZARD_MAX_SAFEZONES; ++index)
	{
		if (!is_spawn_class(g_nodes[index].classname))
			continue;
		bool safe = true;
		for (int hazard = 0; hazard < g_node_count; ++hazard)
		{
			if (g_nodes[hazard].hazard
				&& distance_squared(
					g_nodes[index].entity->v.origin,
					g_nodes[hazard].entity->v.origin) < minimum)
			{
				safe = false;
				break;
			}
		}
		if (safe)
			g_safezones[g_safezone_count++] =
				g_nodes[index].entity->v.origin;
	}
}

static void refresh_active_state()
{
	bool active = gpGlobals->time < g_chain_active_until;
	for (int index = 0; index < g_node_count && !active; ++index)
	{
		if (g_nodes[index].hazard && g_nodes[index].entity != nullptr
			&& !g_nodes[index].entity->free
			&& (class_is(g_nodes[index].classname, "env_explosion")
				|| g_nodes[index].entity->v.solid != SOLID_NOT))
			active = true;
	}
	g_active = active;
}

static cell AMX_NATIVE_CALL native_hazard_active(AMX *, cell *)
{
	return g_active ? 1 : 0;
}

static cell AMX_NATIVE_CALL native_hazard_count(AMX *, cell *)
{
	return g_hazard_count;
}

static cell AMX_NATIVE_CALL native_safezone_count(AMX *, cell *)
{
	return g_safezone_count;
}

static cell AMX_NATIVE_CALL native_safezone_get(AMX *amx, cell *params)
{
	const int index = static_cast<int>(params[1]);
	if (index < 0 || index >= g_safezone_count)
		return 0;
	cell *origin = MF_GetAmxAddr(amx, params[2]);
	if (origin == nullptr)
		return 0;
	origin[0] = amx_ftoc(g_safezones[index].x);
	origin[1] = amx_ftoc(g_safezones[index].y);
	origin[2] = amx_ftoc(g_safezones[index].z);
	return 1;
}

static AMX_NATIVE_INFO g_natives[] = {
	{"xai_hazard_active", native_hazard_active},
	{"xai_hazard_count", native_hazard_count},
	{"xai_hazard_safezone_count", native_safezone_count},
	{"xai_hazard_safezone_get", native_safezone_get},
	{nullptr, nullptr}
};

void OnAmxxAttach()
{
	memset(g_nodes, 0, sizeof(g_nodes));
	MF_AddNatives(g_natives);
}

void ServerActivate(edict_t *entities, int entity_count, int)
{
	if (entities != nullptr && entity_count > 0)
		scan_map(entities, entity_count);
	g_next_refresh = gpGlobals->time;
	RETURN_META(MRES_IGNORED);
}

void DispatchUse(edict_t *used, edict_t *)
{
	if (used != nullptr && !used->free
		&& !FStringNull(used->v.classname)
		&& is_chain_class(STRING(used->v.classname))
		&& chain_reaches_hazard(used))
		g_chain_active_until = gpGlobals->time + 30.0f;
	RETURN_META(MRES_IGNORED);
}

void StartFrame()
{
	if (gpGlobals->time >= g_next_refresh)
	{
		refresh_active_state();
		g_next_refresh = gpGlobals->time + 0.5f;
	}
	RETURN_META(MRES_IGNORED);
}

void ServerDeactivate()
{
	memset(g_nodes, 0, sizeof(g_nodes));
	g_node_count = g_hazard_count = g_safezone_count = 0;
	g_active = false;
	g_chain_active_until = 0.0f;
	RETURN_META(MRES_IGNORED);
}
