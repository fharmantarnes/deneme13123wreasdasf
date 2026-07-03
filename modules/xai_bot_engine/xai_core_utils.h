#ifndef XAI_CORE_UTILS_H
#define XAI_CORE_UTILS_H

int XaiCore_StrictChatPrefix(const char *text, int *prefix_length);
int XaiCore_CanonicalizeName(const char *input, char *output,
                             int output_size);
int XaiCore_AccountFilenameValid(const char *filename);
int XaiCore_CoinApply(unsigned long long current, long long delta,
                      unsigned long long *result);
int XaiCore_EventDurationValid(int minutes, int minimum, int maximum);
int XaiCore_BotAvailableSlots(int max_clients, int clients, int max_bots,
                              int reserve, int apply_reserve);
int XaiCore_ShouldRetarget(int has_current, int current_visible,
                           float current_distance, float candidate_distance,
                           int candidate_attacking, int candidate_attacker,
                           int stale, int close_enabled,
                           float close_distance);
int XaiCore_AddUniqueIndex(int index, int valid_count, int *values,
                           int *count, int capacity);
int XaiCore_SessionConflict(unsigned int account_id,
                            const unsigned int *active_ids,
                            int count, int own_slot);

enum
{
   XAI_ACCESS_PUBLIC = 0,
   XAI_ACCESS_REGISTERED = 1,
   XAI_ACCESS_MODERATOR = 2,
   XAI_ACCESS_ADMIN = 3,
   XAI_ACCESS_HUMAN_ADMIN = 4,
   XAI_ACCESS_DEVELOPER = 5,
   XAI_ACCESS_HIDDEN = 6
};

enum
{
   XAI_ROLE_GUEST = 0,
   XAI_ROLE_REGISTERED = 1,
   XAI_ROLE_MODERATOR = 2,
   XAI_ROLE_HUMAN_ADMIN = 3,
   XAI_ROLE_SERVER_CONSOLE = 4,
   XAI_ROLE_BOT = 5,
   XAI_ROLE_BOT_ADMIN = 6,
   XAI_ROLE_DEVELOPER_DEBUG = 7
};

enum
{
   XAI_PERMISSION_PUBLIC = 0,
   XAI_PERMISSION_REGISTERED = 1,
   XAI_PERMISSION_MODERATOR = 2,
   XAI_PERMISSION_HUMAN_ADMIN = 3,
   XAI_PERMISSION_SERVER_CONSOLE = 4,
   XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE = 5,
   XAI_PERMISSION_DEVELOPER_DEBUG = 6,
   XAI_PERMISSION_HIDDEN = 7
};

int XaiCore_AccessAllowed(int required, int account_role,
                          int human_admin, int debug_enabled);
int XaiCore_CommandVisible(int required, int account_role,
                           int human_admin, int debug_enabled);
int XaiCore_RoleAllows(int role, int permission);
const char *XaiCore_RoleName(int role);
const char *XaiCore_PermissionName(int permission);
int XaiCore_CommandPolicy(const char *command, const char *subcommand,
                          int *permission, int *visible);
int XaiCore_SafeRelativeAssetPath(const char *path);
int XaiCore_DiscountPrice(int price, int discount_percent,
                          int *final_price);
int XaiCore_RememberSessionValid(
   unsigned int index_account_id, long long index_expires_at,
   const char *index_fingerprint, unsigned int account_id,
   long long account_expires_at, const char *account_fingerprint,
   const char *current_fingerprint, long long now);
int XaiCore_VirtualTeamFriendly(int active, int left_team,
                                int right_team, int *authoritative);
enum
{
   XAI_MENU_ACTION_ITEM = 0,
   XAI_MENU_ACTION_CLOSE = 1,
   XAI_MENU_ACTION_PREVIOUS = 2,
   XAI_MENU_ACTION_NEXT = 3,
   XAI_MENU_ACTION_BACK = 4,
   XAI_MENU_ACTION_REFRESH = 5
};
int XaiCore_MenuNavigationAction(int selection, int *page_index,
                                 int page_count, int has_parent);
int XaiCore_DirectTriggerMatch(const char *text,
                               const char *trigger_list);

#endif
