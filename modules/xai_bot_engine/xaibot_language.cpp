#include <string.h>
#include <stdlib.h>

#include "safe_snprintf.h"
#include "xaibot_language.h"
#include "xaibot_config.h"
#include "xai_version.h"

static char g_language_code[8] = "tr";

typedef struct {
   const char *key;
   const char *tr;
   const char *en;
} lang_entry_t;

static const lang_entry_t lang_table[] = {
   {"menu.title", "[" XAI_VERSION_NAME " MENUSU]", "[" XAI_VERSION_NAME " MENU]"},
   {"menu.category.ai_chat", "Yapay Zeka Sohbeti", "AI Chat"},
   {"menu.category.groq", "Groq API", "Groq API"},
   {"menu.category.personality", "Kisilik Ayarlari", "Personality Settings"},
   {"menu.category.emotion", "Duygu ve Atmosfer", "Emotion & Atmosphere"},
   {"menu.category.banter", "Bot Muhabbeti", "Bot Banter"},
   {"menu.category.dynamic", "Dinamik Zorluk", "Dynamic Difficulty"},
   {"menu.category.gameplay", "Oynanis Profili", "Gameplay Profile"},
   {"menu.category.spam", "Spam Korumasi", "Spam Protection"},
   {"menu.category.language", "Dil Ayarlari", "Language Settings"},
   {"menu.category.debug", "Debug / Tanilama", "Debug & Diagnostics"},
   {"menu.category.status", "Durum / Hakkinda", "Status / About"},
   {"menu.option.ai_chat", "Yapay Zeka Sohbeti: %s", "AI Chat: %s"},
   {"menu.option.local_fallback", "Yerel Yedek Sohbet: %s", "Local Fallback Chat: %s"},
   {"menu.option.groq", "Groq: %s", "Groq: %s"},
   {"menu.option.reload_groq", "Groq anahtarini yeniden yukle", "Reload Groq key"},
   {"menu.option.save_config", "Ayarlari kaydet", "Save config"},
   {"menu.option.reload_config", "Ayarlari yeniden yukle", "Reload config"},
   {"menu.hint.bind_p", "P tusuna baglamak icin: bind p \"xai_menu\"", "To bind to P: bind p \"xai_menu\""},
   {"menu.current.language", "Aktif dil: %s", "Active language: %s"},
   {"menu.current.profile", "Profil: %s", "Profile: %s"},
   {"menu.current.emergency_mute", "Acil susturma: %s", "Emergency mute: %s"},
   {"menu.status.ready", "XAI hazir", "XAI ready"},
   {"menu.status.planned", "planli", "planned"},
   {"menu.status.not_wired", "baglanmadi", "not wired"},
   {"menu.status.wired", "bagli", "wired"},
   {"status.language", "Dil: %s", "Language: %s"},
   {"status.groq", "Groq durumu: %s", "Groq status: %s"},
   {"status.fallback", "Yedek sohbet: %s", "Fallback chat: %s"},
   {"status.profile", "Oynanis profili: %s", "Gameplay profile: %s"},
   {"status.queue", "Kuyruk: %d", "Queue: %d"},
   {"status.emergency_mute", "Acil susturma: %s", "Emergency mute: %s"},
   {"groq.status.connected", "Groq: Bagli", "Groq: Connected"},
   {"groq.status.missing", "Groq: Anahtar Yok", "Groq: Missing Key"},
   {"groq.status.invalid", "Groq: Hatali Anahtar", "Groq: Invalid Key"},
   {"groq.status.offline", "Groq: Cevrimdisi", "Groq: Offline"},
   {"groq.status.waiting", "Groq: Kopru Bekleniyor", "Groq: Waiting for Bridge"},
   {"fallback.kill.1", "tamam abi bu artik kisisel", "okay, this is personal now"},
   {"fallback.kill.2", "gauss beni baska evrene yolladi", "that gauss shot sent me to another dimension"},
   {"fallback.death.1", "canim az, biri cover atsin", "cover me, I am low"},
   {"fallback.lowhealth.1", "ben bu mapten sag cikamam galiba", "I do not think I am surviving this map"},
   {"fallback.idle.1", "planim yok ama ozguvenim var", "no plan, only confidence"},
   {"fallback.groq_offline.1", "Groq anahtari yok, yerel mesajlar calisiyor", "Groq key missing, local messages are active"},
   {"fallback.map_chaos.1", "sunucu kaosa dondu", "this server turned into chaos"},
   {"fallback.banter.1", "biri su adami durdursun", "someone stop this guy"},
   {"fallback.tactical.1", "ping bahanem hazir", "gg but I am blaming ping"},
   {"fallback.coward.1", "ben bu catismadan cikamam", "I am not surviving this fight"},
   {"fallback.cinematic.1", "bu sahne cok agir", "this scene is getting dramatic"},
   {"fallback.comeback.1", "bu kez geri donecegim", "this time I am coming back"},
   {"personality.toxic_rager", "Toksik Ofkeli", "Toxic Rager"},
   {"personality.chill_veteran", "Sakin Tecrubeli", "Chill Veteran"},
   {"personality.silent_pro", "Sessiz Profesyonel", "Silent Pro"},
   {"personality.confused_noob", "Kafasi Karisik Yeni", "Confused Noob"},
   {"personality.funny_troll", "Komik Troll", "Funny Troll"},
   {"personality.coward_survivor", "Korkak Hayatta Kalan", "Coward Survivor"},
   {"personality.tryhard", "Cok Caliskan", "Tryhard Competitive"},
   {"personality.friendly_helper", "Dostca Yardimci", "Friendly Helper"},
   {"personality.sarcastic", "Alayci Bot", "Sarcastic Bot"},
   {"personality.roleplay_soldier", "Rol Yapma Asker", "Roleplay Soldier"},
   {"personality.chaotic_wildcard", "Kaotik Wildcard", "Chaotic Wildcard"},
   {"personality.dramatic_cinematic", "Dramatik Sinematik", "Dramatic Cinematic Bot"},
   {"atmosphere.normal", "Normal", "Normal"},
   {"atmosphere.chaotic", "Kaotik", "Chaotic"},
   {"atmosphere.competitive", "Rekabetci", "Competitive"},
   {"atmosphere.toxic", "Toksik", "Toxic"},
   {"atmosphere.funny", "Komik", "Funny"},
   {"atmosphere.cinematic", "Sinematik", "Cinematic"},
   {"atmosphere.tactical_radio", "Taktik Radyo", "Tactical Radio"},
   {"atmosphere.comeback", "Donus", "Comeback"},
   {"atmosphere.rivalry", "Rakip Yogun", "Rivalry Heavy"},
   {"profile.casual", "Casual", "Casual"},
   {"profile.normal", "Normal", "Normal"},
   {"profile.skilled", "Yetkin", "Skilled"},
   {"profile.pro", "Pro", "Pro"},
   {"profile.chaotic", "Kaotik", "Chaotic"},
   {"profile.humanlike", "Insan gibi", "Humanlike"},
   {"profile.classic_legacy", "Klasik Miras", "Classic Legacy"},
   {"profile.classic_akimbot", "Classic Akimbot", "Classic Akimbot"},
   {NULL, NULL, NULL}
};

void XaibotLanguage_Init(const char *language_code)
{
   if (!language_code || !language_code[0])
      safe_strcopy(g_language_code, sizeof(g_language_code), "tr");
   else if (!stricmp(language_code, "en"))
      safe_strcopy(g_language_code, sizeof(g_language_code), "en");
   else
      safe_strcopy(g_language_code, sizeof(g_language_code), "tr");
}

const char *XaibotLanguage_Get(const char *key)
{
   static char buf[512];
   int i;
   if (!key || !key[0]) return "";
   for (i = 0; lang_table[i].key != NULL; ++i)
   {
      if (!strcmp(lang_table[i].key, key))
      {
         if (!stricmp(g_language_code, "en") && lang_table[i].en)
            return lang_table[i].en;
         if (lang_table[i].tr)
            return lang_table[i].tr;
         break;
      }
   }
   safevoid_snprintf(buf, sizeof(buf), "%s", key);
   return buf;
}

const char *XaibotLanguage_GetCurrentCode(void)
{
   return g_language_code;
}
