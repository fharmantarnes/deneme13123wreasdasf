#include <xai_system>

#pragma reqlib xai_groq_bridge

#define XAI_ASSISTANT_PLAYER_COOLDOWN 15
#define XAI_ASSISTANT_GLOBAL_COOLDOWN 4

new g_player_cooldown[MAX_PLAYERS + 1];
new g_global_cooldown;

public plugin_init()
{
  register_plugin("XAI Assistant", XAI_SYSTEM_VERSION, "XAI-System Team");
  set_task(0.5, "poll_assistant", 9401, "", 0, "b");
}

public command_chat(id)
{
  new message[192];
  read_args(message, charsmax(message));
  remove_quotes(message);
  trim(message);
  if (!directly_addressed(message))
    return PLUGIN_CONTINUE;
  submit_prompt(id, message);
  return PLUGIN_HANDLED;
}

public command_xai(id)
{
  new section[24], prompt[192];
  read_argv(1, section, charsmax(section));
  if (!equali(section, "assistant") && !equali(section, "asistan")
      && !equali(section, "groq"))
    return PLUGIN_CONTINUE;
  read_argv(2, prompt, charsmax(prompt));
  trim(prompt);
  if (!prompt[0])
  {
    client_print(id, print_chat,
      "[XAI] Usage: xai assistant ^"question^"");
    return PLUGIN_HANDLED;
  }
  submit_prompt(id, prompt);
  return PLUGIN_HANDLED;
}

stock directly_addressed(const original[])
{
  new message[192];
  copy(message, charsmax(message), original);
  strtolower(message);
  trim(message);
  return direct_prefix(message, "hey asistan")
    || direct_prefix(message, "asistan")
    || direct_prefix(message, "hey xai")
    || direct_prefix(message, "xai asistan")
    || direct_prefix(message, "@xai")
    || direct_prefix(message, "@asistan")
    || direct_prefix(message, "groq");
}

stock direct_prefix(const message[], const prefix[])
{
  new length = strlen(prefix);
  if (!equali(message, prefix, length))
    return 0;
  new next = message[length];
  return next == 0 || next == ' ' || next == ':' || next == ','
    || next == '!' || next == '?' || next == '-';
}

stock submit_prompt(id, const prompt[])
{
  new now = get_systime();
  if (now < g_player_cooldown[id] || now < g_global_cooldown
      || xai_groq_busy())
  {
    client_print(id, print_chat, "[XAI] Assistant cooldown is active.");
    return 0;
  }
  if (!xai_groq_submit(id, prompt))
  {
    new name[32];
    get_user_name(id, name, charsmax(name));
    client_print(0, print_chat,
      "@%s XAI Assistant su anda cevrimdisi.", name);
    g_player_cooldown[id] = now + XAI_ASSISTANT_PLAYER_COOLDOWN;
    g_global_cooldown = now + XAI_ASSISTANT_GLOBAL_COOLDOWN;
    return 0;
  }
  g_player_cooldown[id] = now + XAI_ASSISTANT_PLAYER_COOLDOWN;
  g_global_cooldown = now + XAI_ASSISTANT_GLOBAL_COOLDOWN;
  return 1;
}

public poll_assistant()
{
  new response[192], player;
  new result = xai_groq_poll(response, charsmax(response), player);
  if (result <= 0 || player < 1 || player > MAX_PLAYERS
      || !is_user_connected(player))
    return;
  sanitize_chat(response);
  new name[32];
  get_user_name(player, name, charsmax(name));
  client_print(0, print_chat, "@%s %s", name, response);
}

stock sanitize_chat(value[])
{
  for (new index = 0; value[index]; index++)
    if (value[index] < 32)
      value[index] = ' ';
  value[180] = 0;
}
