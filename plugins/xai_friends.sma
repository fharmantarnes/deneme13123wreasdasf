#include <xai_system>

#pragma reqlib xai_auth

#define XAI_MAX_FRIENDS 16
#define XAI_MAX_MESSAGES 8
#define XAI_MESSAGE_LENGTH 128

new g_friends[MAX_PLAYERS + 1][XAI_MAX_FRIENDS];
new g_friend_count[MAX_PLAYERS + 1];
new g_requests[MAX_PLAYERS + 1][XAI_MAX_FRIENDS];
new g_request_count[MAX_PLAYERS + 1];
new g_blocked[MAX_PLAYERS + 1][XAI_MAX_FRIENDS];
new g_block_count[MAX_PLAYERS + 1];
new g_message_sender[MAX_PLAYERS + 1][XAI_MAX_MESSAGES];
new g_messages[MAX_PLAYERS + 1][XAI_MAX_MESSAGES][XAI_MESSAGE_LENGTH];
new g_message_count[MAX_PLAYERS + 1];

public plugin_init()
{
  register_plugin("XAI Friends", XAI_SYSTEM_VERSION, "XAI-System Team");
}

public client_disconnected(id)
{
  g_friend_count[id] = 0;
  g_request_count[id] = 0;
  g_block_count[id] = 0;
  g_message_count[id] = 0;
}

public command_xai(id)
{
  new section[24];
  read_argv(1, section, charsmax(section));
  if (equali(section, "friends") || equali(section, "arkadas"))
  {
    show_social_status(id);
    return PLUGIN_HANDLED;
  }
  if (equali(section, "friend"))
    return command_friend(id);
  if (equali(section, "dm"))
    return command_dm(id);
  if (equali(section, "messagebox") || equali(section, "mesajkutusu"))
  {
    show_messagebox(id);
    return PLUGIN_HANDLED;
  }
  return PLUGIN_CONTINUE;
}

stock command_friend(id)
{
  new action[16], target_text[16];
  read_argv(2, action, charsmax(action));
  if (equali(action, "list"))
  {
    show_friend_list(id);
    return PLUGIN_HANDLED;
  }
  read_argv(3, target_text, charsmax(target_text));
  new target = str_to_num(target_text);
  if (target < 1 || target > MAX_PLAYERS || !is_user_connected(target)
      || target == id || !xai_account_id(target) || !xai_account_id(id))
  {
    client_print(id, print_chat,
      "[XAI] Usage: xai friend add|accept|reject|block <online-player-id>");
    return PLUGIN_HANDLED;
  }
  if (equali(action, "add"))
    send_friend_request(id, target);
  else if (equali(action, "accept"))
    accept_friend_request(id, target);
  else if (equali(action, "reject"))
    reject_friend_request(id, target);
  else if (equali(action, "block"))
    block_account(id, target);
  return PLUGIN_HANDLED;
}

stock send_friend_request(id, target)
{
  new account = xai_account_id(id);
  if (contains_account(g_blocked[target], g_block_count[target], account)
      || contains_account(g_requests[target], g_request_count[target], account)
      || contains_account(g_friends[target], g_friend_count[target], account)
      || g_request_count[target] >= XAI_MAX_FRIENDS)
  {
    client_print(id, print_chat, "[XAI] Friend request rejected.");
    return;
  }
  g_requests[target][g_request_count[target]++] = account;
  client_print(target, print_chat,
    "[XAI] Friend request from player %d. Use: xai friend accept %d", id, id);
  client_print(id, print_chat, "[XAI] Friend request sent.");
}

stock accept_friend_request(id, target)
{
  new requester = xai_account_id(target);
  new position = account_position(
    g_requests[id], g_request_count[id], requester);
  if (position < 0 || g_friend_count[id] >= XAI_MAX_FRIENDS
      || g_friend_count[target] >= XAI_MAX_FRIENDS)
  {
    client_print(id, print_chat, "[XAI] No matching friend request.");
    return;
  }
  remove_account(g_requests[id], g_request_count[id], position);
  g_friends[id][g_friend_count[id]++] = requester;
  g_friends[target][g_friend_count[target]++] = xai_account_id(id);
  client_print(id, print_chat, "[XAI] Friend added.");
  client_print(target, print_chat, "[XAI] Friend request accepted.");
}

stock block_account(id, target)
{
  new account = xai_account_id(target);
  if (!contains_account(g_blocked[id], g_block_count[id], account)
      && g_block_count[id] < XAI_MAX_FRIENDS)
    g_blocked[id][g_block_count[id]++] = account;
  remove_account_value(g_friends[id], g_friend_count[id], account);
  remove_account_value(
    g_friends[target], g_friend_count[target], xai_account_id(id));
  client_print(id, print_chat, "[XAI] Account blocked.");
}

stock reject_friend_request(id, target)
{
  new position = account_position(
    g_requests[id], g_request_count[id], xai_account_id(target));
  if (position < 0)
  {
    client_print(id, print_chat, "[XAI] No matching friend request.");
    return;
  }
  remove_account(g_requests[id], g_request_count[id], position);
  client_print(id, print_chat, "[XAI] Friend request rejected.");
}

stock show_friend_list(id)
{
  if (!g_friend_count[id])
  {
    client_print(id, print_chat, "[XAI] Friend list is empty.");
    return;
  }
  for (new index = 0; index < g_friend_count[id]; index++)
    console_print(id, "[XAI Friend] account=%d", g_friends[id][index]);
  client_print(id, print_chat, "[XAI] Friend list printed to console.");
}

stock command_dm(id)
{
  new target_text[16], message[XAI_MESSAGE_LENGTH];
  read_argv(2, target_text, charsmax(target_text));
  read_argv(3, message, charsmax(message));
  new target = str_to_num(target_text);
  trim(message);
  if (target < 1 || target > MAX_PLAYERS || !is_user_connected(target)
      || !message[0] || strlen(message) >= XAI_MESSAGE_LENGTH
      || !contains_account(g_friends[id], g_friend_count[id],
          xai_account_id(target))
      || contains_account(g_blocked[target], g_block_count[target],
          xai_account_id(id)))
  {
    client_print(id, print_chat,
      "[XAI] DM requires an online friend. Quote multi-word messages.");
    return PLUGIN_HANDLED;
  }
  push_message(target, xai_account_id(id), message);
  new sender_name[32];
  get_user_name(id, sender_name, charsmax(sender_name));
  client_print(target, print_chat, "[XAI DM] @%s: %s", sender_name, message);
  client_print(id, print_chat, "[XAI] DM delivered.");
  return PLUGIN_HANDLED;
}

stock push_message(target, sender_account, const message[])
{
  if (g_message_count[target] >= XAI_MAX_MESSAGES)
  {
    for (new index = 1; index < XAI_MAX_MESSAGES; index++)
    {
      g_message_sender[target][index - 1] =
        g_message_sender[target][index];
      copy(g_messages[target][index - 1], XAI_MESSAGE_LENGTH - 1,
        g_messages[target][index]);
    }
    g_message_count[target] = XAI_MAX_MESSAGES - 1;
  }
  new position = g_message_count[target]++;
  g_message_sender[target][position] = sender_account;
  copy(g_messages[target][position], XAI_MESSAGE_LENGTH - 1, message);
}

stock show_social_status(id)
{
  client_print(id, print_chat,
    "[XAI] Friends=%d requests=%d blocked=%d messages=%d",
    g_friend_count[id], g_request_count[id],
    g_block_count[id], g_message_count[id]);
}

stock show_messagebox(id)
{
  if (!g_message_count[id])
  {
    client_print(id, print_chat, "[XAI] Messagebox is empty.");
    return;
  }
  for (new index = 0; index < g_message_count[id]; index++)
    console_print(id, "[XAI DM] account=%d message=%s",
      g_message_sender[id][index], g_messages[id][index]);
  client_print(id, print_chat, "[XAI] Messagebox printed to console.");
}

stock contains_account(const values[], count, account)
{
  return account_position(values, count, account) >= 0;
}

stock account_position(const values[], count, account)
{
  for (new index = 0; index < count; index++)
    if (values[index] == account)
      return index;
  return -1;
}

stock remove_account(values[], &count, position)
{
  if (position < 0 || position >= count)
    return;
  for (new index = position + 1; index < count; index++)
    values[index - 1] = values[index];
  count--;
}

stock remove_account_value(values[], &count, account)
{
  remove_account(values, count, account_position(values, count, account));
}
