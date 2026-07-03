#include <ctype.h>
#include <string.h>

#include "xai_core_utils.h"

static int xai_ascii_nicmp(const char *left, const char *right, int length)
{
   int i;
   for (i = 0; i < length; ++i)
   {
      unsigned char a = (unsigned char)left[i];
      unsigned char b = (unsigned char)right[i];
      if (a >= 'A' && a <= 'Z') a = (unsigned char)(a - 'A' + 'a');
      if (b >= 'A' && b <= 'Z') b = (unsigned char)(b - 'A' + 'a');
      if (a != b || !a || !b) return (int)a - (int)b;
   }
   return 0;
}

int XaiCore_StrictChatPrefix(const char *text, int *prefix_length)
{
   int length = 0;
   if (prefix_length) *prefix_length = 0;
   if (!text || !text[0] || isspace((unsigned char)text[0]))
      return 0;
   if (!xai_ascii_nicmp(text, "xai", 3))
      length = 3;
   else if ((text[0] == '/' || text[0] == '!') &&
            !xai_ascii_nicmp(text + 1, "xai", 3))
      length = 4;
   else
      return 0;
   if (text[length] == '-')
      ++length;
   else if (text[length] && !isspace((unsigned char)text[length]))
      return 0;
   if (prefix_length) *prefix_length = length;
   return 1;
}

int XaiCore_CanonicalizeName(const char *input, char *output,
                             int output_size)
{
   static const char digits[] = "0123456789abcdef";
   int out = 0;
   int i;
   int previous_space = 1;
   if (!input || !output || output_size < 2) return 0;
   for (i = 0; input[i] && out < output_size - 1; ++i)
   {
      unsigned char c = (unsigned char)input[i];
      if (c < 32 || c == 127) continue;
      if (isspace(c))
      {
         if (!previous_space && out < output_size - 1)
            output[out++] = '-';
         previous_space = 1;
      }
      else if ((c >= 'a' && c <= 'z') ||
               (c >= '0' && c <= '9'))
      {
         output[out++] = (char)c;
         previous_space = 0;
      }
      else if (c >= 'A' && c <= 'Z')
      {
         output[out++] = (char)(c - 'A' + 'a');
         previous_space = 0;
      }
      else if (c == '-' || c == '_')
      {
         output[out++] = (char)c;
         previous_space = 0;
      }
      else if (out + 3 < output_size)
      {
         output[out++] = '~';
         output[out++] = digits[c >> 4];
         output[out++] = digits[c & 15];
         previous_space = 0;
      }
   }
   while (out > 0 && output[out - 1] == '-') --out;
   output[out] = '\0';
   return out > 0;
}

int XaiCore_AccountFilenameValid(const char *filename)
{
   int i;
   int digits = 0;
   if (!filename || !filename[0]) return 0;
   for (i = 0; filename[i] && filename[i] != '.'; ++i)
   {
      if (!isdigit((unsigned char)filename[i]) || ++digits > 10)
         return 0;
   }
   return digits > 0 && !strcmp(filename + i, ".json");
}

int XaiCore_CoinApply(unsigned long long current, long long delta,
                      unsigned long long *result)
{
   const unsigned long long maximum = 9000000000000000ULL;
   if (!result) return 0;
   if (delta < 0)
   {
      unsigned long long amount =
         (unsigned long long)(-(delta + 1)) + 1ULL;
      if (amount > current) return 0;
      *result = current - amount;
      return 1;
   }
   if ((unsigned long long)delta > maximum - current) return 0;
   *result = current + (unsigned long long)delta;
   return 1;
}

int XaiCore_EventDurationValid(int minutes, int minimum, int maximum)
{
   return minimum >= 1 && maximum >= minimum &&
          minutes >= minimum && minutes <= maximum;
}

int XaiCore_BotAvailableSlots(int max_clients, int clients, int max_bots,
                              int reserve, int apply_reserve)
{
   int available;
   if (max_clients < 0) max_clients = 0;
   if (clients < 0) clients = 0;
   if (reserve < 0) reserve = 0;
   if (reserve > max_clients) reserve = max_clients;
   available = max_clients - clients;
   if (apply_reserve) available -= reserve;
   if (max_bots >= 0)
   {
      int limited = max_bots - clients;
      if (limited < available) available = limited;
   }
   if (available < 0) available = 0;
   if (available > 32) available = 32;
   return available;
}

int XaiCore_ShouldRetarget(int has_current, int current_visible,
                           float current_distance, float candidate_distance,
                           int candidate_attacking, int candidate_attacker,
                           int stale, int close_enabled,
                           float close_distance)
{
   int close_emergency =
      close_enabled && candidate_distance <= close_distance &&
      (!current_visible ||
       candidate_distance + 96.0f < current_distance);
   return !has_current || candidate_attacker || candidate_attacking ||
          close_emergency || stale;
}

int XaiCore_AddUniqueIndex(int index, int valid_count, int *values,
                           int *count, int capacity)
{
   int i;
   if (!values || !count || index < 0 || index >= valid_count ||
       *count < 0 || *count >= capacity)
      return 0;
   for (i = 0; i < *count; ++i)
      if (values[i] == index) return 0;
   values[(*count)++] = index;
   return 1;
}

int XaiCore_SessionConflict(unsigned int account_id,
                            const unsigned int *active_ids,
                            int count, int own_slot)
{
   int i;
   if (!account_id || !active_ids || count < 0) return 0;
   for (i = 0; i < count; ++i)
      if (i != own_slot && active_ids[i] == account_id)
         return 1;
   return 0;
}

int XaiCore_AccessAllowed(int required, int account_role,
                          int human_admin, int debug_enabled)
{
   if (required < XAI_ACCESS_PUBLIC || required > XAI_ACCESS_HIDDEN)
      return 0;
   if (required == XAI_ACCESS_HIDDEN) return 0;
   if (required == XAI_ACCESS_DEVELOPER)
      return human_admin && debug_enabled;
   if (required == XAI_ACCESS_HUMAN_ADMIN)
      return human_admin ? 1 : 0;
   if (human_admin) return 1;
   return account_role >= required;
}

int XaiCore_CommandVisible(int required, int account_role,
                           int human_admin, int debug_enabled)
{
   if (required == XAI_ACCESS_HIDDEN) return 0;
   return XaiCore_AccessAllowed(required, account_role,
                                human_admin, debug_enabled);
}

typedef struct
{
   const char *command;
   const char *subcommand;
   int permission;
   int visible;
} xai_command_policy_t;

/*
 * This table is the single public command authority registry.  Specific
 * subcommands precede family wildcards.  A command absent from this table is
 * denied and hidden; that default is intentional.
 */
static const xai_command_policy_t g_xai_command_policies[] = {
   {"coin", "ver", XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE, 0},
   {"coin", "give", XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE, 0},
   {"coin", "al", XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE, 0},
   {"coin", "remove", XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE, 0},
   {"bg", "baslat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bg", "start", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bg", "durdur", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bg", "stop", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"battleground", "baslat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"battleground", "start", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"battleground", "durdur", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"battleground", "stop", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"cekirdek", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"core", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"reload", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"yenile", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"save", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"kaydet", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"set", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"config", "kaydet", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"config", "save", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"config", "yeniden-yukle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"config", "reload", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"config", "validate", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"selftest", "bots", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ayarlar", "kaydet", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ayarlar", "save", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ayarlar", "yeniden-yukle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ayarlar", "reload", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"settings", "save", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"settings", "reload", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ek-magaza", "yeniden-yukle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ek-magaza", "reload", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ek-magaza", "debug", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"extra-shop", "reload", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"extra-shop", "debug", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"guvenlik", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"guvenlik", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"security", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "liste", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "list", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "debug", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "sec", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "select", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "sifirla", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "reset", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "ceza", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"admin", "ceza-kaldir", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"moderator", "liste", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"moderator", "list", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"mod", "ata", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"mod", "assign", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"mod", "kaldir", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"mod", "remove", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"ban", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"unban", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"mute", "*", XAI_PERMISSION_MODERATOR, 0},
   {"unmute", "*", XAI_PERMISSION_MODERATOR, 0},
   {"warn", "*", XAI_PERMISSION_MODERATOR, 0},
   {"bot", "ekle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "add", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "remove", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "at", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "kick", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "hepsini-at", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "kickall", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "temizle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "clear", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "doldur", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "fill", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "auto", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "otomatik", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "hile", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "cheat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "silah-ver", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "give-weapon", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bot", "shop", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"assistant", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"assistant", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "ac", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "yeniden-yukle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "reload", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "test-gercek", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "test-real", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"groq", "trigger", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"kalkan", "ac", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"kalkan", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"kalkan", "sure", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"shield", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"shield", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"shield", "seconds", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"glow", "ac", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"glow", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"glow", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"glow", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"glow", "debug", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "ac", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "oyuncu", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "player", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bhop", "bot", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "bot", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "bot-debug", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "debug", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "ac", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "oyuncu", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"bunny", "player", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"tehlike", "ac", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"tehlike", "kapat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"tehlike", "test", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"tehlike", "temizle", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"hazard", "on", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"hazard", "off", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"hazard", "test", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"hazard", "clear", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"etkinlik", "baslat", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"etkinlik", "durdur", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"event", "start", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"event", "stop", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"gorev", "ver", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"task", "give", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"zorluk", "easy", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"zorluk", "normal", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"zorluk", "hard", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"zorluk", "impossible", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"difficulty", "easy", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"difficulty", "normal", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"difficulty", "hard", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"difficulty", "impossible", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"menu", "admin", XAI_PERMISSION_HUMAN_ADMIN, 0},
   {"menu", "moderator", XAI_PERMISSION_MODERATOR, 0},
   {"router", "*", XAI_PERMISSION_DEVELOPER_DEBUG, 0},
   {"kimlik", "*", XAI_PERMISSION_DEVELOPER_DEBUG, 0},
   {"oturum", "debug", XAI_PERMISSION_DEVELOPER_DEBUG, 0},
   {"state", "*", XAI_PERMISSION_HUMAN_ADMIN, 0},

   {"kayit", "*", XAI_PERMISSION_PUBLIC, 1},
   {"register", "*", XAI_PERMISSION_PUBLIC, 1},
   {"giris", "*", XAI_PERMISSION_PUBLIC, 1},
   {"login", "*", XAI_PERMISSION_PUBLIC, 1},
   {"cikis", "*", XAI_PERMISSION_PUBLIC, 1},
   {"logout", "*", XAI_PERMISSION_PUBLIC, 1},
   {"sifre-sifirla", "*", XAI_PERMISSION_REGISTERED, 1},
   {"password-reset", "*", XAI_PERMISSION_REGISTERED, 1},
   {"hesap", "*", XAI_PERMISSION_PUBLIC, 1},
   {"account", "*", XAI_PERMISSION_PUBLIC, 1},
   {"oturum", "*", XAI_PERMISSION_PUBLIC, 1},
   {"session", "*", XAI_PERMISSION_PUBLIC, 1},
   {"yetki", "*", XAI_PERMISSION_PUBLIC, 1},
   {"permission", "*", XAI_PERMISSION_PUBLIC, 1},
   {"coin", "durum", XAI_PERMISSION_PUBLIC, 1},
   {"coin", "status", XAI_PERMISSION_PUBLIC, 1},
   {"coin", "siralama", XAI_PERMISSION_PUBLIC, 1},
   {"coin", "ranking", XAI_PERMISSION_PUBLIC, 1},
   {"coin", "debug", XAI_PERMISSION_MODERATOR, 0},
   {"coin", "", XAI_PERMISSION_PUBLIC, 1},
   {"menu", "*", XAI_PERMISSION_PUBLIC, 1},
   {"shop", "", XAI_PERMISSION_PUBLIC, 1},
   {"shop", "menu", XAI_PERMISSION_PUBLIC, 1},
   {"shop", "durum", XAI_PERMISSION_PUBLIC, 1},
   {"shop", "status", XAI_PERMISSION_PUBLIC, 1},
   {"shop", "normal", XAI_PERMISSION_PUBLIC, 1},
   {"shop", "*", XAI_PERMISSION_REGISTERED, 1},
   {"magaza", "", XAI_PERMISSION_PUBLIC, 1},
   {"magaza", "menu", XAI_PERMISSION_PUBLIC, 1},
   {"magaza", "*", XAI_PERMISSION_REGISTERED, 1},
   {"satin-al", "*", XAI_PERMISSION_REGISTERED, 1},
   {"buy", "*", XAI_PERMISSION_REGISTERED, 1},
   {"tuslari", "*", XAI_PERMISSION_PUBLIC, 1},
   {"keys", "*", XAI_PERMISSION_PUBLIC, 1},
   {"hud", "*", XAI_PERMISSION_PUBLIC, 1},
   {"kalkan", "*", XAI_PERMISSION_PUBLIC, 1},
   {"shield", "*", XAI_PERMISSION_PUBLIC, 1},
   {"buff", "*", XAI_PERMISSION_PUBLIC, 1},
   {"hazard-shield", "*", XAI_PERMISSION_PUBLIC, 1},
   {"glow", "*", XAI_PERMISSION_PUBLIC, 1},
   {"groq", "*", XAI_PERMISSION_PUBLIC, 1},
   {"sohbet", "*", XAI_PERMISSION_PUBLIC, 1},
   {"chat", "*", XAI_PERMISSION_PUBLIC, 1},
   {"bg", "*", XAI_PERMISSION_PUBLIC, 1},
   {"battleground", "*", XAI_PERMISSION_PUBLIC, 1},
   {"tehlike", "*", XAI_PERMISSION_PUBLIC, 1},
   {"hazard", "*", XAI_PERMISSION_PUBLIC, 1},
   {"bhop", "*", XAI_PERMISSION_PUBLIC, 1},
   {"bunny", "*", XAI_PERMISSION_PUBLIC, 1},
   {"bot", "hesap", XAI_PERMISSION_MODERATOR, 0},
   {"bot", "profil", XAI_PERMISSION_MODERATOR, 0},
   {"bot", "profile", XAI_PERMISSION_MODERATOR, 0},
   {"bot", "*", XAI_PERMISSION_PUBLIC, 1},
   {"mod", "durum", XAI_PERMISSION_PUBLIC, 1},
   {"moderator", "durum", XAI_PERMISSION_PUBLIC, 1},
   {"admin", "durum", XAI_PERMISSION_PUBLIC, 1},
   {"admin", "status", XAI_PERMISSION_PUBLIC, 1},
   {"admin", "", XAI_PERMISSION_PUBLIC, 1},
   {"guvenlik", "*", XAI_PERMISSION_MODERATOR, 0},
   {"security", "*", XAI_PERMISSION_MODERATOR, 0},
   {"dm", "*", XAI_PERMISSION_REGISTERED, 1},
   {"mesajkutusu", "*", XAI_PERMISSION_REGISTERED, 1},
   {"messagebox", "*", XAI_PERMISSION_REGISTERED, 1},
   {"arkadas", "*", XAI_PERMISSION_REGISTERED, 1},
   {"friend", "*", XAI_PERMISSION_REGISTERED, 1},
   {"etkinlik", "*", XAI_PERMISSION_PUBLIC, 1},
   {"event", "*", XAI_PERMISSION_PUBLIC, 1},
   {"gorev", "*", XAI_PERMISSION_REGISTERED, 1},
   {"task", "*", XAI_PERMISSION_REGISTERED, 1},
   {"dil", "*", XAI_PERMISSION_REGISTERED, 1},
   {"language", "*", XAI_PERMISSION_REGISTERED, 1},
   {"ek-magaza", "*", XAI_PERMISSION_REGISTERED, 1},
   {"extra-shop", "*", XAI_PERMISSION_REGISTERED, 1},
   {"config", "*", XAI_PERMISSION_PUBLIC, 1},
   {"auth", "*", XAI_PERMISSION_PUBLIC, 1},
   {"assistant", "*", XAI_PERMISSION_PUBLIC, 1},
   {"modules", "*", XAI_PERMISSION_PUBLIC, 1},
   {"plugins", "*", XAI_PERMISSION_PUBLIC, 1},
   {"gamedata", "*", XAI_PERMISSION_PUBLIC, 1},
   {"diagnostics", "*", XAI_PERMISSION_PUBLIC, 1},
   {"selftest", "*", XAI_PERMISSION_PUBLIC, 1},

   {"", "*", XAI_PERMISSION_PUBLIC, 1},
   {"durum", "*", XAI_PERMISSION_PUBLIC, 1},
   {"status", "*", XAI_PERMISSION_PUBLIC, 1},
   {"surum", "*", XAI_PERMISSION_PUBLIC, 1},
   {"version", "*", XAI_PERMISSION_PUBLIC, 1},
   {"yardim", "*", XAI_PERMISSION_PUBLIC, 1},
   {"help", "*", XAI_PERMISSION_PUBLIC, 1},
   {"komutlar", "*", XAI_PERMISSION_PUBLIC, 1},
   {"commands", "*", XAI_PERMISSION_PUBLIC, 1},
   {"kurulum", "*", XAI_PERMISSION_PUBLIC, 1},
   {"setup", "*", XAI_PERMISSION_PUBLIC, 1},
   {"legacy", "*", XAI_PERMISSION_PUBLIC, 1},
   {"ayarlar", "*", XAI_PERMISSION_PUBLIC, 1},
   {"settings", "*", XAI_PERMISSION_PUBLIC, 1},
   {"ornekler", "*", XAI_PERMISSION_PUBLIC, 1},
   {"examples", "*", XAI_PERMISSION_PUBLIC, 1},
   {"sorun-gider", "*", XAI_PERMISSION_PUBLIC, 1},
   {"troubleshoot", "*", XAI_PERMISSION_PUBLIC, 1},
   {"dosyalar", "*", XAI_PERMISSION_PUBLIC, 1},
   {"files", "*", XAI_PERMISSION_PUBLIC, 1},
   {"yollar", "*", XAI_PERMISSION_PUBLIC, 1},
   {"paths", "*", XAI_PERMISSION_PUBLIC, 1},
   {"ozellikler", "*", XAI_PERMISSION_PUBLIC, 1},
   {"features", "*", XAI_PERMISSION_PUBLIC, 1},
   {"hakkinda", "*", XAI_PERMISSION_PUBLIC, 1},
   {"about", "*", XAI_PERMISSION_PUBLIC, 1},
   {"sistem", "*", XAI_PERMISSION_PUBLIC, 1},
   {"system", "*", XAI_PERMISSION_PUBLIC, 1},
   {"runtime", "*", XAI_PERMISSION_PUBLIC, 1},
   {"get", "*", XAI_PERMISSION_PUBLIC, 1},
   {"debug", "*", XAI_PERMISSION_DEVELOPER_DEBUG, 0},
   {"spawn", "*", XAI_PERMISSION_PUBLIC, 1},
   {"baslangic", "*", XAI_PERMISSION_PUBLIC, 1},
   {"personality", "*", XAI_PERMISSION_PUBLIC, 1},
   {"takim", "*", XAI_PERMISSION_PUBLIC, 1},
   {"team", "*", XAI_PERMISSION_PUBLIC, 1},
   {"silah", "*", XAI_PERMISSION_PUBLIC, 1},
   {"weapon", "*", XAI_PERMISSION_PUBLIC, 1},
   {"loadout", "*", XAI_PERMISSION_PUBLIC, 1},
   {"yukleme", "*", XAI_PERMISSION_PUBLIC, 1},
   {"savas", "*", XAI_PERMISSION_PUBLIC, 1},
   {"combat", "*", XAI_PERMISSION_PUBLIC, 1},
   {"hedef", "*", XAI_PERMISSION_PUBLIC, 1},
   {"target", "*", XAI_PERMISSION_PUBLIC, 1},
   {"hareket", "*", XAI_PERMISSION_PUBLIC, 1},
   {"movement", "*", XAI_PERMISSION_PUBLIC, 1},
   {"cevre", "*", XAI_PERMISSION_PUBLIC, 1},
   {"environment", "*", XAI_PERMISSION_PUBLIC, 1},
   {"slot", "*", XAI_PERMISSION_PUBLIC, 1},
   {"kapasite", "*", XAI_PERMISSION_PUBLIC, 1},
   {"ceset", "*", XAI_PERMISSION_PUBLIC, 1},
   {"corpse", "*", XAI_PERMISSION_PUBLIC, 1},
   {"camper", "*", XAI_PERMISSION_PUBLIC, 1},
   {"zorluk", "durum", XAI_PERMISSION_PUBLIC, 1},
   {"difficulty", "status", XAI_PERMISSION_PUBLIC, 1},
   {"crossbow", "*", XAI_PERMISSION_PUBLIC, 1},
   {"kozmetik", "*", XAI_PERMISSION_PUBLIC, 1},
   {"cosmetic", "*", XAI_PERMISSION_PUBLIC, 1},
   {"strateji", "*", XAI_PERMISSION_PUBLIC, 1},
   {"strategy", "*", XAI_PERMISSION_PUBLIC, 1},
   {"dagilim", "*", XAI_PERMISSION_PUBLIC, 1},
   {"spread", "*", XAI_PERMISSION_PUBLIC, 1},
   {"gauss", "*", XAI_PERMISSION_PUBLIC, 1},
   {"esya", "*", XAI_PERMISSION_PUBLIC, 1},
   {"item", "*", XAI_PERMISSION_PUBLIC, 1},
   {"kullanim", "*", XAI_PERMISSION_PUBLIC, 1},
   {"use", "*", XAI_PERMISSION_PUBLIC, 1},
   {"performans", "*", XAI_PERMISSION_PUBLIC, 1},
   {"performance", "*", XAI_PERMISSION_PUBLIC, 1},
   {"radio", "*", XAI_PERMISSION_PUBLIC, 1},
   {"nicktag", "*", XAI_PERMISSION_PUBLIC, 1}
};

int XaiCore_RoleAllows(int role, int permission)
{
   if (permission < XAI_PERMISSION_PUBLIC ||
       permission > XAI_PERMISSION_HIDDEN ||
       role < XAI_ROLE_GUEST || role > XAI_ROLE_DEVELOPER_DEBUG)
      return 0;
   if (permission == XAI_PERMISSION_HIDDEN) return 0;
   if (permission == XAI_PERMISSION_PUBLIC) return 1;
   if (permission == XAI_PERMISSION_REGISTERED)
      return role == XAI_ROLE_REGISTERED ||
             role == XAI_ROLE_MODERATOR ||
             role == XAI_ROLE_HUMAN_ADMIN ||
             role == XAI_ROLE_SERVER_CONSOLE ||
             role == XAI_ROLE_BOT ||
             role == XAI_ROLE_BOT_ADMIN ||
             role == XAI_ROLE_DEVELOPER_DEBUG;
   if (permission == XAI_PERMISSION_MODERATOR)
      return role == XAI_ROLE_MODERATOR ||
             role == XAI_ROLE_HUMAN_ADMIN ||
             role == XAI_ROLE_SERVER_CONSOLE ||
             role == XAI_ROLE_DEVELOPER_DEBUG;
   if (permission == XAI_PERMISSION_HUMAN_ADMIN)
      return role == XAI_ROLE_HUMAN_ADMIN ||
             role == XAI_ROLE_DEVELOPER_DEBUG;
   if (permission == XAI_PERMISSION_SERVER_CONSOLE)
      return role == XAI_ROLE_SERVER_CONSOLE;
   if (permission == XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE)
      return role == XAI_ROLE_HUMAN_ADMIN ||
             role == XAI_ROLE_SERVER_CONSOLE ||
             role == XAI_ROLE_DEVELOPER_DEBUG;
   return role == XAI_ROLE_DEVELOPER_DEBUG;
}

const char *XaiCore_RoleName(int role)
{
   switch (role)
   {
      case XAI_ROLE_REGISTERED: return "registered";
      case XAI_ROLE_MODERATOR: return "moderator";
      case XAI_ROLE_HUMAN_ADMIN: return "human_admin";
      case XAI_ROLE_SERVER_CONSOLE: return "server_console";
      case XAI_ROLE_BOT: return "bot";
      case XAI_ROLE_BOT_ADMIN: return "bot_admin";
      case XAI_ROLE_DEVELOPER_DEBUG: return "developer_debug";
      default: return "guest";
   }
}

const char *XaiCore_PermissionName(int permission)
{
   switch (permission)
   {
      case XAI_PERMISSION_REGISTERED: return "registered";
      case XAI_PERMISSION_MODERATOR: return "moderator";
      case XAI_PERMISSION_HUMAN_ADMIN: return "human_admin";
      case XAI_PERMISSION_SERVER_CONSOLE: return "server_console";
      case XAI_PERMISSION_HUMAN_ADMIN_OR_CONSOLE:
         return "human_admin|server_console";
      case XAI_PERMISSION_DEVELOPER_DEBUG: return "developer_debug";
      case XAI_PERMISSION_HIDDEN: return "hidden";
      default: return "public";
   }
}

int XaiCore_CommandPolicy(const char *command, const char *subcommand,
                          int *permission, int *visible)
{
   unsigned int i;
   const char *root = command ? command : "";
   const char *sub = subcommand ? subcommand : "";
   if (permission) *permission = XAI_PERMISSION_HIDDEN;
   if (visible) *visible = 0;
   for (i = 0; i < sizeof(g_xai_command_policies) /
                         sizeof(g_xai_command_policies[0]); ++i)
   {
      const xai_command_policy_t *policy = &g_xai_command_policies[i];
      if (xai_ascii_nicmp(root, policy->command,
                          (int)strlen(policy->command)) ||
          strlen(root) != strlen(policy->command))
         continue;
      if (strcmp(policy->subcommand, "*") &&
          (xai_ascii_nicmp(sub, policy->subcommand,
                           (int)strlen(policy->subcommand)) ||
           strlen(sub) != strlen(policy->subcommand)))
         continue;
      if (permission) *permission = policy->permission;
      if (visible) *visible = policy->visible;
      return 1;
   }
   return 0;
}

int XaiCore_SafeRelativeAssetPath(const char *path)
{
   int i;
   int segment_start = 0;
   if (!path || !path[0] || strlen(path) > 240 ||
       path[0] == '/' || path[0] == '\\' ||
       (isalpha((unsigned char)path[0]) && path[1] == ':'))
      return 0;
   for (i = 0; path[i]; ++i)
   {
      unsigned char c = (unsigned char)path[i];
      if (c < 32 || c == 127 || c == ':' || c == '\\')
         return 0;
      if (c == '/')
      {
         int length = i - segment_start;
         if (length <= 0 ||
             (length == 1 && path[segment_start] == '.') ||
             (length == 2 && path[segment_start] == '.' &&
              path[segment_start + 1] == '.'))
            return 0;
         segment_start = i + 1;
      }
   }
   if (i == segment_start ||
       (i - segment_start == 1 && path[segment_start] == '.') ||
       (i - segment_start == 2 && path[segment_start] == '.' &&
        path[segment_start + 1] == '.'))
      return 0;
   return strstr(path, "../") == NULL &&
          strstr(path, "/..") == NULL;
}

int XaiCore_DiscountPrice(int price, int discount_percent,
                          int *final_price)
{
   long long result;
   if (!final_price || price < 0 || discount_percent < 0 ||
       discount_percent > 100)
      return 0;
   result = ((long long)price * (100 - discount_percent) + 99) / 100;
   if (result < 0 || result > 2147483647LL) return 0;
   *final_price = (int)result;
   return 1;
}

int XaiCore_RememberSessionValid(
   unsigned int index_account_id, long long index_expires_at,
   const char *index_fingerprint, unsigned int account_id,
   long long account_expires_at, const char *account_fingerprint,
   const char *current_fingerprint, long long now)
{
   return index_account_id > 0 &&
          index_account_id == account_id &&
          index_expires_at > now &&
          index_expires_at == account_expires_at &&
          index_fingerprint && account_fingerprint &&
          current_fingerprint &&
          strlen(index_fingerprint) == 64 &&
          !strcmp(index_fingerprint, current_fingerprint) &&
          !strcmp(account_fingerprint, current_fingerprint);
}

int XaiCore_VirtualTeamFriendly(int active, int left_team,
                                int right_team, int *authoritative)
{
   if (authoritative) *authoritative = 0;
   if (!active || left_team < 0 || right_team < 0) return 0;
   if (authoritative) *authoritative = 1;
   return left_team == right_team;
}

int XaiCore_MenuNavigationAction(int selection, int *page_index,
                                 int page_count, int has_parent)
{
   if (!page_index || page_count < 1 || *page_index < 0 ||
       *page_index >= page_count)
      return XAI_MENU_ACTION_REFRESH;
   if (selection == 0 || selection == 10)
      return XAI_MENU_ACTION_CLOSE;
   if (selection == 6)
   {
      if (*page_index > 0)
      {
         --*page_index;
         return XAI_MENU_ACTION_PREVIOUS;
      }
      return XAI_MENU_ACTION_REFRESH;
   }
   if (selection == 7)
   {
      if (*page_index + 1 < page_count)
      {
         ++*page_index;
         return XAI_MENU_ACTION_NEXT;
      }
      return XAI_MENU_ACTION_REFRESH;
   }
   if (selection == 8)
      return has_parent ? XAI_MENU_ACTION_BACK :
                          XAI_MENU_ACTION_REFRESH;
   return selection >= 1 && selection <= 5 ?
      XAI_MENU_ACTION_ITEM : XAI_MENU_ACTION_REFRESH;
}

int XaiCore_DirectTriggerMatch(const char *text,
                               const char *trigger_list)
{
   const char *list = trigger_list;
   const char *candidate = text;
   if (!text || !text[0] || !list) return 0;
   while (*candidate && isspace((unsigned char)*candidate))
      ++candidate;
   while (*list)
   {
      char trigger[64];
      int used = 0;
      while (*list == ' ' || *list == '\t' ||
             *list == ';' || *list == ',') ++list;
      while (*list && *list != ';' && *list != ',' &&
             used < (int)sizeof(trigger) - 1)
         trigger[used++] = *list++;
      while (used > 0 &&
             isspace((unsigned char)trigger[used - 1]))
         --used;
      trigger[used] = '\0';
      if (trigger[0] && !xai_ascii_nicmp(candidate, trigger, used))
      {
         int after_ok = !candidate[used] ||
            !isalnum((unsigned char)candidate[used]);
         if (after_ok) return 1;
      }
      while (*list && *list != ';' && *list != ',') ++list;
   }
   return 0;
}
