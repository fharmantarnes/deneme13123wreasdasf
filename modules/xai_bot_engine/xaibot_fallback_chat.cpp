#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "safe_snprintf.h"
#include "xaibot_fallback_chat.h"
#include "xaibot_config.h"
#include "xaibot_language.h"
#include "xaibot_personality.h"
#include "xaibot_emotion.h"
#include "xaibot_atmosphere.h"
#include "xaibot_groq_key.h"
#include "xaibot_prompt_builder.h"
#include "xaibot_runtime.h"
#include "xai_core_utils.h"
#include "util.h"

#define XAIBOT_CHAT_BOT_COUNT 32
#define XAIBOT_CHAT_RECENT_COUNT 16

extern bot_t bots[32];

static double g_last_chat_time = -10000.0;
static double g_last_bot_chat[XAIBOT_CHAT_BOT_COUNT];
static double g_last_event_chat[XAIBOT_FALLBACK_EVENT_COUNT];
static double g_last_strategy_chat[XAIBOT_STRATEGY_COUNT];
static double g_penalty_until[XAIBOT_CHAT_BOT_COUNT];
static double g_next_idle_chat[XAIBOT_CHAT_BOT_COUNT];
static double g_bot_window_start[XAIBOT_CHAT_BOT_COUNT];
static int g_bot_window_count[XAIBOT_CHAT_BOT_COUNT];
static double g_minute_window_start = 0.0;
static int g_chat_counter = 0;
static double g_groq_player_next[XAIBOT_CHAT_BOT_COUNT];
static double g_groq_global_next = -10000.0;
static const char *g_recent_lines[XAIBOT_CHAT_RECENT_COUNT];
static int g_recent_cursor = 0;

static const char *const g_strategy_names[XAIBOT_STRATEGY_COUNT] = {
   "help-request", "team-assist", "pushing", "retreating",
   "low-health", "low-ammo", "weapon-switch", "enemy-spotted",
   "objective-move", "hazard-warning", "bunker-call",
   "environment-use", "covering-teammate", "admin-warning",
   "admin-moderation", "map-spread", "gauss-tactic",
   "bhop-fast-move", "sniper-crossbow", "rpg-danger",
   "item-armor", "flank", "healing", "regroup", "mounted-weapon"
};

static const char *const
g_strategy_lines[XAIBOT_STRATEGY_COUNT][10] = {
   {
      "Yardim lazim, konumuma gelin.",
      "Tek kaldim, bir kisi destek versin.",
      "Burada baski var, yardim istiyorum.",
      "Takim, bana yakin oynayin.",
      "Bu koridoru tek tutamiyorum.",
      "Biriniz benim tarafa donsun.",
      "Temastayim, destek gerekiyor.",
      "Canli cikmak icin yardim lazim.",
      "Konumum sicak, destek bekliyorum.",
      "Yakindaki takim arkadasi bana gelsin."
   },
   {
      "Yardima geliyorum, rotayi actim.",
      "Sana dogru ilerliyorum.",
      "Destek icin en yakin yolu aldim.",
      "Dayan, yanina geliyorum.",
      "Takim destegi bende, hareket halindeyim.",
      "Konumuna yoneldim, geri cekilme.",
      "Seni yalniz birakmiyorum.",
      "Yardim rotasindayim, az kaldi.",
      "Destek gorevini aldim.",
      "Yaklasiyorum, atesini surdur."
   },
   {
      "Ileri basiyorum, arkam temiz kalsin.",
      "Hatti itiyorum, beni takip edin.",
      "Bosluk buldum, ilerliyorum.",
      "Rakibi geri suruyorum.",
      "On koridora baski kuruyorum.",
      "Tempo bende, ileri cikiyorum.",
      "Bu taraftan ilerleme basladi.",
      "Alan acildi, one geciyorum.",
      "Hucum rotasina girdim.",
      "Karsiyi zorluyorum, destek hazir olsun."
   },
   {
      "Geri cekiliyorum, aciyi kapatin.",
      "Bu temas kotu, mesafe aciyorum.",
      "Canimi koruyup yeniden girecegim.",
      "Geri rota aldim, pesimden gelmeyin.",
      "Baski fazla, savunmaya donuyorum.",
      "Kisa sure geri cikiyorum.",
      "Pozisyonu birakip guvenli alana geciyorum.",
      "Burada kalmak riskli, cekiliyorum.",
      "Temasi kesip yeniden konumlanacagim.",
      "Geri adim, sonra tekrar baski."
   },
   {
      "Canim az, once sipere gidiyorum.",
      "Dusuk candayim, acikta kalmayacagim.",
      "Bir vurusluk canim var, geri cikiyorum.",
      "Health aramadan once atesten kaciyorum.",
      "Can kritik, guvenli rota aldim.",
      "Beni koruyun, can toplamam gerek.",
      "Yaraliyim, duvar arkasina geciyorum.",
      "Can dusuk, gereksiz duelloya girmiyorum.",
      "Once siper, sonra health.",
      "Saglam bir kacis acisi ariyorum."
   },
   {
      "Mermim az, uygun silaha gececegim.",
      "Cephane bitiyor, envanteri kontrol ediyorum.",
      "Sarjor bos, hemen silah degistiriyorum.",
      "Bu silah sustu, yedek silaha geciyorum.",
      "Ammo lazim, yakin kaynaga yoneliyorum.",
      "Mermi kalmadi, baska secenek kullaniyorum.",
      "Cephane kritik, atislarimi kisiyorum.",
      "Bos silahla kalmam, simdi degistiriyorum.",
      "Yedek mermi ararken savunmada kalacagim.",
      "Cephane rotasi aldim, beni kapatin."
   },
   {
      "Baska silaha geciyorum, bu mesafeye daha iyi.",
      "Yeni silah daha guclu, simdi onu seciyorum.",
      "Bos silahi biraktim, dolu olana gectim.",
      "Mesafeye uygun silahi hazirliyorum.",
      "Envanter tarandi, daha iyi secenek bulundu.",
      "Silah gecisi basladi, bir an koruyun.",
      "Bu hedef icin ekipmani degistiriyorum.",
      "Yeni silah aktif, devam ediyorum.",
      "Atis gucunu artirmak icin silah degistirdim.",
      "Dogru silah elimde, temasa hazirim."
   },
   {
      "Dusman gordum, hedefi yeniledim.",
      "Temas var, gorunen hedefe dondum.",
      "Rakip acikta, hedef bende.",
      "Yeni tehdit tespit edildi.",
      "Karsida hareket var, nisani aldim.",
      "Gorunen dusman oncelikli.",
      "Yakinda saldiran rakip var.",
      "Hedef degisti, en buyuk tehdide bakiyorum.",
      "Dusman gorus hattinda, dikkat.",
      "Temiz temas, atisa hazirlaniyorum."
   },
   {
      "Hedef noktasina gidiyorum.",
      "Gorev rotasini aldim.",
      "Objektife dogru ilerliyorum.",
      "Harita hedefi bende, yol acik.",
      "Gorev icin kisa rotayi seciyorum.",
      "Hedefe odaklandim, yan yollari birakiyorum.",
      "Objektif konumuna hareket basladi.",
      "Gorev noktasi secildi.",
      "Ana hedefe yoneldim.",
      "Rotam objektif, beni dagitmayin."
   },
   {
      "Tehlike aktif, hemen guvenli rotaya gecin.",
      "Nuke tetiklendi, savasi birakip kaciyoruz.",
      "Harita geneli risk var, siginaga gidin.",
      "Patlama sayaci basladi, simdi hareket edin.",
      "Tehlike beklemiyor, guvenli alan oncelikli.",
      "Herkes hayatta kalma rotasina gecsin.",
      "Buyuk patlama geliyor, acik alani terk edin.",
      "Nuke uyarisi, son saniyeyi beklemeyin.",
      "Tehlike modu aktif, item pesine dusmeyin.",
      "Derhal kacis, normal savas askida."
   },
   {
      "Siginaga gidiyorum, rota secildi.",
      "Bunker hedefim hazir, beni takip edin.",
      "Guvenli odaya en hizli yoldan geciyorum.",
      "Siginak rotasindayim, oyalanmayin.",
      "Bunkere hareket, savasi yolda gerekirse yapin.",
      "Korunakli waypoint secildi.",
      "Guvenli bolgeye kosuyorum.",
      "Bunker oncelikli, diger hedefler iptal.",
      "Siginak kapisina yoneldim.",
      "Hayatta kalma noktasi bulundu, gidiyorum."
   },
   {
      "Dugmeye basiyorum, yakinda bekleyin.",
      "Asansoru cagiriyorum, use tusu aktif.",
      "Kapiyi acmak icin hedefe donuyorum.",
      "Dugme menzilindeyim, simdi kullaniyorum.",
      "Elevator kontrolunu deniyorum.",
      "Rotayi acan dugmeye gidiyorum.",
      "Use basili, mekanizmayi bekliyorum.",
      "Kapi kontrolunu calistiriyorum.",
      "Dugme icin ziplamiyorum, dogrudan kullaniyorum.",
      "Cevre etkilesimi basladi."
   },
   {
      "Seni koruyorum, healthini al.",
      "Takim arkadasinin acisini kapatiyorum.",
      "Sen iyilesirken koridor bende.",
      "Geri cekil, ben atesi tutuyorum.",
      "Destek atesi veriyorum.",
      "Takim arkadasina siper oluyorum.",
      "Bu hatti ben tutarim, sen toparlan.",
      "Yakindaki dostu koruma gorevi aldim.",
      "Atesi ustume cekiyorum, hareket et.",
      "Koruma pozisyonuna gectim."
   },
   {
      "Admin uyarisi: spam yapmayin.",
      "Admin: takim oyununu bozmayin.",
      "Admin: sohbeti temiz tutun.",
      "Admin: ayni mesaji tekrar etmeyin.",
      "Admin: oyuna devam, tartismayi kesin.",
      "Admin: tehlike uyarilarini dinleyin.",
      "Admin: asiri yigilmayi birakin.",
      "Admin: dost atesine dikkat edin.",
      "Admin: sunucu temposunu bozmayin.",
      "Admin: kurallar basit, saygili oynayin."
   },
   {
      "Moderasyon aktif, spam sinirlandi.",
      "Sohbet cezasi uygulandi, oyun devam.",
      "Tekrarlanan mesajlar durduruldu.",
      "Admin denetimi tamam, devam edin.",
      "Gereksiz sohbet azaltildi.",
      "Takim koordinasyonu yeniden kuruldu.",
      "Uyari kayda alindi.",
      "Sunucu duzeni icin mudahale edildi.",
      "Asiri mesaj trafigi kesildi.",
      "Moderasyon gorevi tamamlandi."
   },
   {
      "Kalabalik sektorden ayriliyorum.",
      "Haritaya yayilmak icin bos bolgeye gidiyorum.",
      "Ayni kavgaya yigilmiyorum, sektor degistirdim.",
      "Kesfedilmemis tarafa yoneldim.",
      "Bot yogunlugu yuksek, rota degistiriyorum.",
      "Bos sektore hareket ediyorum.",
      "Harita kontrolu icin dagiliyorum.",
      "Yeni bir bolgeyi tarayacagim.",
      "Kumeyi birakip yan rotaya geciyorum.",
      "Alan dagilimi icin hedefim degisti."
   },
   {
      "Gauss sarjini kontrollu tutuyorum.",
      "Ince duvar icin Gauss acisini kontrol ediyorum.",
      "Tau atisini mesafeye gore hazirliyorum.",
      "Gauss ile rastgele duvara sikmayacagim.",
      "Sarj seviyesi guvenli, hedefi bekliyorum.",
      "Gauss geri tepmesini sadece rota icin dusunuyorum.",
      "Yakinda Gauss ikincil kullanmiyorum.",
      "Duvar kalinligi uygun degilse atis yok.",
      "Gauss taktik modu aktif.",
      "Tau atisi icin temiz geometri ariyorum."
   },
   {
      "Uzak hedef icin hizli harekete geciyorum.",
      "Bhop rotasi acik, strafe ile ilerliyorum.",
      "Havada yonu koruyup hiz kazaniyorum.",
      "Tehlikeden cikmak icin hiz modundayim.",
      "Strafe yonunu degistirip rotayi tutuyorum.",
      "Yakin dugmede ziplama yok, simdi rota uygun.",
      "Hiz siniri icinde bhop yapiyorum.",
      "Uzun mesafe, stratejik ziplama basladi.",
      "Combat mesafesine hizli yaklasiyorum.",
      "Rota hizli harekete uygun."
   },
   {
      "Crossbow acisi var, uzun hatti tutuyorum.",
      "Uzak hedef icin arbalet hazir.",
      "Sniper koridorunu kontrol ediyorum.",
      "Crossbow ile temiz gorus bekliyorum.",
      "Uzun mesafe hedefi bende.",
      "Arbalet atisi icin merkez kutleyi aldim.",
      "Yuksek hatta crossbow kullanacagim.",
      "Keskin atis pozisyonuna geciyorum.",
      "Uzun koridorda dikkat, bolt geliyor.",
      "Crossbow mesafesi uygun."
   },
   {
      "RPG goruldu, duvar dibinden ayrilin.",
      "Roket tehlikesi, aciyi bozun.",
      "RPG kullanan rakip var, dagilin.",
      "Roket hattinda kalmayin.",
      "Patlama mesafesi tehlikeli, geri cikiyorum.",
      "RPG icin yakin duello yapmayin.",
      "Roket geliyor, yan rotaya gecin.",
      "Patlayici hedefte, takim aralansin.",
      "RPG tehlikesi oncelikli.",
      "Roket acisini kapatiyorum."
   },
   {
      "Armor guvenli ve yakin, onu aliyorum.",
      "Zirh agir savastan once iyi olur.",
      "Health rotasi guvenli, simdi gidiyorum.",
      "Item degeri yuksek, mesafe uygun.",
      "Cephane yakin, baski dusukken alacagim.",
      "Tehlikeli itemi simdilik birakiyorum.",
      "Once siper, sonra armor.",
      "Guvenli pickup secildi.",
      "Takim beni korurken health aliyorum.",
      "Item rotasi hazard disinda."
   },
   {
      "Yan rotadan dolasiyorum.",
      "Kumeden ayrilip flank deniyorum.",
      "Rakibin arkasina giden sektor bos.",
      "Ana catisma yerine yan koridoru aldim.",
      "Flank hedefi secildi.",
      "Dogrudan kosmak yerine aci degistiriyorum.",
      "Yan baski icin hareket ediyorum.",
      "Rakibin gorusunu disaridan kiracagim.",
      "Alternatif rota ile cevreliyorum.",
      "Flank mesafesi uygun, gidiyorum."
   },
   {
      "Health aliyorum, koruma lazim.",
      "Guvenli noktada iyilesiyorum.",
      "Can toparlayip tekrar donecegim.",
      "Health istasyonu icin use basili.",
      "Iyilesme rotasi tamam.",
      "Ates kesildi, simdi can topluyorum.",
      "Takim korurken health alacagim.",
      "Can yenileme oncelikli.",
      "Guvenli pickup ile toparlaniyorum.",
      "Iyilesip yeniden temasa girecegim."
   },
   {
      "Takim yeniden toplansin.",
      "Dagilan hatti birlestiriyorum.",
      "Ortak noktaya donuyorum.",
      "Takim konumuna geri gelin.",
      "Regroup hedefi secildi.",
      "Yalniz ilerlemeyin, toplanalim.",
      "Savunma noktasinda bulusalim.",
      "Takim mesafesi cok acildi.",
      "Koordinasyon icin geri donuyorum.",
      "Birlikte hareket noktasina gidiyorum."
   },
   {
      "Sabit silahi kullanmak icin konum aliyorum.",
      "Mounted weapon guvenli gorunuyor.",
      "Tank kontrolune yaklasiyorum.",
      "Sabit silah acisi avantajli.",
      "Kullanilabilir turret tespit edildi.",
      "Mounted weapon icin use hazir.",
      "Sabit silahi dusman hattina ceviriyorum.",
      "Turret konumu guvenliyse kullanacagim.",
      "Sabit silah kontrolunu deniyorum.",
      "Mounted weapon gorevi basladi."
   }
};

static int bot_slot(bot_t *pBot)
{
   int i;
   if (!pBot) return -1;
   for (i = 0; i < XAIBOT_CHAT_BOT_COUNT; ++i)
      if (&bots[i] == pBot)
         return i;
   return -1;
}

static int base_chat_enabled(void)
{
   return !XaibotConfig_EmergencyMute() &&
          XaibotConfig_AiChatEnabled() &&
          XaibotConfig_GetBool("xai_chat_enabled", 1) &&
          XaibotConfig_GetBool("fallback_chat_enabled", 1) &&
          XaibotConfig_LocalFallbackEnabled();
}

static int should_suppress(bot_t *pBot, xaibot_fallback_event_t event, int force)
{
   double now = UTIL_GetSecs();
   int slot = bot_slot(pBot);
   if (!base_chat_enabled()) return 1;
   if (slot >= 0 && g_penalty_until[slot] > now) return 1;
   if (force) return 0;

   if (now - g_minute_window_start >= 60.0 || now < g_minute_window_start)
   {
      g_minute_window_start = now;
      g_chat_counter = 0;
   }

   if (!XaibotConfig_GetBool("chat_rate_limit_enabled", 1))
      return 0;
   if (XaibotConfig_GlobalChatCooldownSeconds() > 0 &&
       now - g_last_chat_time < XaibotConfig_GlobalChatCooldownSeconds())
      return 1;
   if (slot >= 0 && XaibotConfig_PerBotChatCooldownSeconds() > 0 &&
       now - g_last_bot_chat[slot] < XaibotConfig_PerBotChatCooldownSeconds())
      return 1;
   if (event >= 0 && event < XAIBOT_FALLBACK_EVENT_COUNT &&
       XaibotConfig_CategoryChatCooldownSeconds() > 0 &&
       now - g_last_event_chat[event] < XaibotConfig_CategoryChatCooldownSeconds())
      return 1;
   if (XaibotConfig_MaxMessagesPerMinute() > 0 &&
       g_chat_counter >= XaibotConfig_MaxMessagesPerMinute())
      return 1;
   return 0;
}

static void sanitize(char *msg, int size)
{
   int i;
   if (!msg || size <= 0) return;
   for (i = 0; i < size; ++i)
   {
      if (msg[i] == '\n' || msg[i] == '\r') { msg[i] = '\0'; break; }
   }
}

static const char *pick_from(const char *const *pool, int count)
{
   int attempt;
   if (!pool || count <= 0) return "";
   for (attempt = 0; attempt < count + 2; ++attempt)
   {
      const char *candidate = pool[RANDOM_LONG2(0, count - 1)];
      int repeated = 0;
      if (XaibotConfig_GetBool("chat_anti_repeat_cache", 1))
      {
         int i;
         int limit = XaibotConfig_MaxRecentChatLines();
         if (limit < 1) limit = 1;
         if (limit > XAIBOT_CHAT_RECENT_COUNT) limit = XAIBOT_CHAT_RECENT_COUNT;
         for (i = 0; i < limit; ++i)
            if (g_recent_lines[i] && !strcmp(g_recent_lines[i], candidate))
               repeated = 1;
      }
      if (!repeated || attempt == count + 1)
      {
         g_recent_lines[g_recent_cursor] = candidate;
         g_recent_cursor = (g_recent_cursor + 1) % XAIBOT_CHAT_RECENT_COUNT;
         return candidate;
      }
   }
   return pool[0];
}

static const char *pick_message(xaibot_fallback_event_t event, bot_t *pBot)
{
   static const char *const greeting[] = {
      "Selam, hos geldin.", "Selam! Harita biraz hareketli.",
      "Merhaba, cephane sende mi?", "Selamlar, iyi oyunlar."
   };
   static const char *const kill[] = {
      "Temiz vurus.", "Bu raund benim.", "Hedef dustu.",
      "Tam zamaninda yakaladim.", "Bir sonraki nerede?"
   };
   static const char *const death[] = {
      "Guzel vurdun, geri donecegim.", "Bu kez hazirliksiz yakalandim.",
      "Takim, o tarafi kontrol edin.", "Rovansi alacagim."
   };
   static const char *const low_health[] = {
      "Canim az, geri cekiliyorum.", "Health bulmam lazim.",
      "Beni biraz koruyun.", "Bir vurusluk canim kaldi."
   };
   static const char *const low_ammo[] = {
      "Mermim az, silah ariyorum.", "Cephane lazim.",
      "Sarjor bosalmak uzere.", "Baska silaha geciyorum."
   };
   static const char *const weapon[] = {
      "Daha iyi bir silah buldum.", "Tam aradigim silah.",
      "Cephane tamam, devam.", "Bu is gorur."
   };
   static const char *const spotted[] = {
      "Dusman gordum.", "Temas var, dikkat.",
      "Rakip yakinda.", "Karsida hareket var."
   };
   static const char *const assist[] = {
      "Yardima geliyorum.", "Seni takip ediyorum.",
      "Sol tarafi tutuyorum.", "Geri cekil, canin az."
   };
   static const char *const idle[] = {
      "Haritayi dolasiyorum.", "Planim yok ama ozguvenim var.",
      "Sessizlik biraz supheli.", "Silah sesi neredeyse oraya yoneliyorum."
   };
   static const char *const banter[] = {
      "Ping bahanemi simdiden hazirladim.", "Bu haritanin mimari bana karsi.",
      "Asansor yine benden hizli.", "Biri su roketciye dikkat etsin.",
      "Tamam sakin, daha bitmedi."
   };
   static const char *const mild_banter[] = {
      "Ulan roket yine sacimin dibinden gecti.",
      "Bu asansor de beni gorunce naz yapiyor.",
      "Hay aksi, o koseyi yine bos biraktim.",
      "Lan takim, biraz da haritaya yayilin."
   };
   static const char *const revenge[] = {
      "Seni buldum, simdi rovansta.", "Bu artik kisisel.",
      "Ayni hatayi iki kez yapmam.", "Rovans tamam."
   };
   static const char *const admin[] = {
      "Sunucu sakin, oyun devam.", "Spam yapmayin, iyi oyunlar.",
      "Takimlar dengeli kalsin.", "Kurallar basit: oyna ve saygili ol."
   };
   static const char *const warning[] = {
      "Dikkat, tehlikeli alan.", "Geri cekilin.",
      "Bu taraf guvenli degil.", "Patlama ihtimali var."
   };
   static const char *const penalty[] = {
      "Sohbet cezasi uygulandi.", "Spam azaltildi, oyun devam.",
      "Biraz sessizlik iyi gelecek."
   };
   (void)pBot;
   switch (event)
   {
      case XAIBOT_FALLBACK_EVENT_GREETING: return pick_from(greeting, 4);
      case XAIBOT_FALLBACK_EVENT_KILL: return pick_from(kill, 5);
      case XAIBOT_FALLBACK_EVENT_DEATH: return pick_from(death, 4);
      case XAIBOT_FALLBACK_EVENT_LOW_HEALTH:
      case XAIBOT_FALLBACK_EVENT_COWARD_PANIC: return pick_from(low_health, 4);
      case XAIBOT_FALLBACK_EVENT_LOW_AMMO: return pick_from(low_ammo, 4);
      case XAIBOT_FALLBACK_EVENT_WEAPON_FOUND: return pick_from(weapon, 4);
      case XAIBOT_FALLBACK_EVENT_ENEMY_SPOTTED: return pick_from(spotted, 4);
      case XAIBOT_FALLBACK_EVENT_TEAM_ASSIST:
      case XAIBOT_FALLBACK_EVENT_TACTICAL_RADIO: return pick_from(assist, 4);
      case XAIBOT_FALLBACK_EVENT_REVENGE:
      case XAIBOT_FALLBACK_EVENT_RIVAL_KILLED: return pick_from(revenge, 4);
      case XAIBOT_FALLBACK_EVENT_ADMIN: return pick_from(admin, 4);
      case XAIBOT_FALLBACK_EVENT_WARNING: return pick_from(warning, 4);
      case XAIBOT_FALLBACK_EVENT_SPAM_PENALTY: return pick_from(penalty, 3);
      case XAIBOT_FALLBACK_EVENT_IDLE:
      case XAIBOT_FALLBACK_EVENT_JOIN: return pick_from(idle, 4);
      case XAIBOT_FALLBACK_EVENT_GROQ_OFFLINE: return XaibotLanguage_Get("fallback.groq_offline.1");
      case XAIBOT_FALLBACK_EVENT_MAP_CHAOS:
      case XAIBOT_FALLBACK_EVENT_ATMOSPHERE_CHANGE:
      case XAIBOT_FALLBACK_EVENT_CINEMATIC: return pick_from(warning, 4);
      default:
         if (XaibotConfig_GetBool("bot_mild_slang_enabled", 1) &&
             !stricmp(XaibotConfig_GetString(
                "bot_profanity_level", "mild"), "mild") &&
             RANDOM_LONG2(1, 100) <= 15)
            return pick_from(mild_banter, 4);
         return pick_from(banter, 5);
   }
}

static int emit_message(bot_t *pBot, xaibot_fallback_event_t event,
                        const char *message)
{
   char msg[192];
   double now = UTIL_GetSecs();
   int slot = bot_slot(pBot);
   if (!message || !message[0]) return 0;
   if (slot >= 0 &&
       XaibotConfig_GetBool("bot_admin_moderation_enabled", 1))
   {
      if (now - g_bot_window_start[slot] >= 60.0 ||
          now < g_bot_window_start[slot])
      {
         g_bot_window_start[slot] = now;
         g_bot_window_count[slot] = 0;
      }
      if (++g_bot_window_count[slot] > 6)
      {
         g_penalty_until[slot] = now +
            XaibotConfig_GetInt("bot_admin_min_penalty_seconds", 60);
         return 0;
      }
   }
   safe_strcopy(msg, sizeof(msg), message);
   sanitize(msg, sizeof(msg));
   if (!msg[0]) return 0;
   g_last_chat_time = now;
   if (slot >= 0) g_last_bot_chat[slot] = now;
   if (event >= 0 && event < XAIBOT_FALLBACK_EVENT_COUNT)
      g_last_event_chat[event] = now;
   if (now - g_minute_window_start >= 60.0 || now < g_minute_window_start)
   {
      g_minute_window_start = now;
      g_chat_counter = 0;
   }
   ++g_chat_counter;
   if (!pBot || !pBot->pEdict || pBot->pEdict->free) return 0;
   safe_strcopy(pBot->bot_say_msg, sizeof(pBot->bot_say_msg), msg);
   pBot->b_bot_say = TRUE;
   pBot->f_bot_say = (float)gpGlobals->time + 0.25f;
   return 1;
}

void XaibotFallback_Init(void)
{
   int i;
   g_last_chat_time = -10000.0;
   g_minute_window_start = UTIL_GetSecs();
   g_chat_counter = 0;
   g_recent_cursor = 0;
   for (i = 0; i < XAIBOT_CHAT_BOT_COUNT; ++i)
   {
      g_last_bot_chat[i] = -10000.0;
      g_penalty_until[i] = 0.0;
      g_next_idle_chat[i] = UTIL_GetSecs() + 45.0 + i * 2.0;
      g_bot_window_start[i] = UTIL_GetSecs();
      g_bot_window_count[i] = 0;
   }
   for (i = 0; i < XAIBOT_FALLBACK_EVENT_COUNT; ++i)
      g_last_event_chat[i] = -10000.0;
   for (i = 0; i < XAIBOT_STRATEGY_COUNT; ++i)
      g_last_strategy_chat[i] = -10000.0;
   for (i = 0; i < XAIBOT_CHAT_RECENT_COUNT; ++i)
      g_recent_lines[i] = NULL;
}

int XaibotFallback_TryTrigger(bot_t *pBot, xaibot_fallback_event_t event, int force)
{
   const char *message = pick_message(event, pBot);
   if (event < 0 || event >= XAIBOT_FALLBACK_EVENT_COUNT) return 0;
   if (should_suppress(pBot, event, force)) return 0;
   return emit_message(pBot, event, message);
}

int XaibotFallback_TryStrategy(bot_t *pBot,
                               xaibot_strategy_category_t category,
                               int force)
{
   double now = UTIL_GetSecs();
   int cooldown;
   const char *message;
   if (category < 0 || category >= XAIBOT_STRATEGY_COUNT ||
       !XaibotConfig_GetBool("strategy_speech_enabled", 1))
      return 0;
   cooldown = XaibotConfig_GetInt(
      "strategy_speech_cooldown_seconds", 12);
   if (cooldown < 0) cooldown = 0;
   if (!force && now - g_last_strategy_chat[category] < cooldown)
      return 0;
   if (should_suppress(pBot, XAIBOT_FALLBACK_EVENT_TACTICAL_RADIO,
                       force))
      return 0;
   message = pick_from(g_strategy_lines[category], 10);
   if (!emit_message(pBot, XAIBOT_FALLBACK_EVENT_TACTICAL_RADIO,
                     message))
      return 0;
   g_last_strategy_chat[category] = now;
   return 1;
}

int XaibotFallback_StrategyFromName(const char *name)
{
   int i;
   if (!name || !name[0]) return -1;
   for (i = 0; i < XAIBOT_STRATEGY_COUNT; ++i)
      if (!stricmp(name, g_strategy_names[i]))
         return i;
   if (!stricmp(name, "help") || !stricmp(name, "yardim"))
      return XAIBOT_STRATEGY_HELP_REQUEST;
   if (!stricmp(name, "assist") || !stricmp(name, "destek"))
      return XAIBOT_STRATEGY_TEAM_ASSIST;
   if (!stricmp(name, "hazard") || !stricmp(name, "tehlike"))
      return XAIBOT_STRATEGY_HAZARD_WARNING;
   if (!stricmp(name, "bunker") || !stricmp(name, "siginak"))
      return XAIBOT_STRATEGY_BUNKER_CALL;
   if (!stricmp(name, "button") || !stricmp(name, "dugme"))
      return XAIBOT_STRATEGY_ENVIRONMENT_USE;
   if (!stricmp(name, "gauss"))
      return XAIBOT_STRATEGY_GAUSS_TACTIC;
   if (!stricmp(name, "bhop"))
      return XAIBOT_STRATEGY_BHOP_FAST_MOVE;
   return -1;
}

const char *XaibotFallback_StrategyName(int category)
{
   return category >= 0 && category < XAIBOT_STRATEGY_COUNT ?
          g_strategy_names[category] : "";
}

int XaibotFallback_StrategyCategoryCount(void)
{
   return XAIBOT_STRATEGY_COUNT;
}

int XaibotFallback_StrategyVariantCount(int category)
{
   return category >= 0 && category < XAIBOT_STRATEGY_COUNT ? 10 : 0;
}

void XaibotFallback_Trigger(bot_t *pBot, xaibot_fallback_event_t event)
{
   XaibotFallback_TryTrigger(pBot, event, 0);
}

static int contains_word(const char *text, const char *needle)
{
   return text && needle && strstr(text, needle) != NULL;
}

static int sensitive_human_chat(const char *text)
{
   return contains_word(text, "password") ||
          contains_word(text, "parola") ||
          contains_word(text, "sifre") ||
          contains_word(text, "api_key") ||
          contains_word(text, "apikey") ||
          contains_word(text, "gsk_") ||
          contains_word(text, "token=") ||
          contains_word(text, "xai giris") ||
          contains_word(text, "xai kayit");
}

static int direct_groq_address(const char *text)
{
   const char *configured = XaibotConfig_GetString(
      "groq_trigger_phrases",
      "hey asistan;asistan;hey xai;xai asistan;@xai;@asistan;groq");
   return XaiCore_DirectTriggerMatch(text, configured);
}

int XaibotFallback_OnHumanChat(edict_t *speaker, const char *text)
{
   char normalized[256];
   int i;
   int event = -1;
   int force = 0;
   int slot = speaker ? ENTINDEX(speaker) - 1 : -1;
   double now = UTIL_GetSecs();
   bot_t *speaker_bot;
   (void)speaker;
   if (!XaibotConfig_PlayerChatResponseEnabled() || !base_chat_enabled() ||
       !text || !text[0])
      return 0;

   safe_strcopy(normalized, sizeof(normalized), text);
   for (i = 0; normalized[i]; ++i)
   {
      unsigned char c = (unsigned char)normalized[i];
      if (c >= 'A' && c <= 'Z') normalized[i] = (char)(c - 'A' + 'a');
      if (normalized[i] == '"' || normalized[i] == '\r' ||
          normalized[i] == '\n' || normalized[i] == ';')
         normalized[i] = ' ';
   }

   if (contains_word(normalized, "deneme"))
   {
      event = XAIBOT_FALLBACK_EVENT_BANTER;
      force = 0;
   }
   else if (contains_word(normalized, "selam") ||
            contains_word(normalized, "merhaba") ||
            contains_word(normalized, "hello") ||
            !strcmp(normalized, "sa") ||
            contains_word(normalized, " sa "))
      event = XAIBOT_FALLBACK_EVENT_GREETING;
   else if (contains_word(normalized, "yardim") || contains_word(normalized, "help"))
      event = XAIBOT_FALLBACK_EVENT_TEAM_ASSIST;
   if (XaibotConfig_GroqEnabled() &&
       direct_groq_address(normalized) &&
       !sensitive_human_chat(normalized) &&
       slot >= 0 && slot < XAIBOT_CHAT_BOT_COUNT &&
       now >= g_groq_player_next[slot] &&
       now >= g_groq_global_next)
   {
      char context[384];
      const char *name = speaker && speaker->v.netname ?
         STRING(speaker->v.netname) : "oyuncu";
      safevoid_snprintf(context, sizeof(context),
         "direct_assistant_request=1; player_full_nick=%s; "
         "human_chat=%s; reply in Turkish, briefly, no commands; "
         "the runtime will add the @player tag",
         name, normalized);
      if (XaibotGroq_QueuePrompt(
            XaibotPromptBuilder_Build(
               NULL, context,
               XaibotConfig_GetInt(
                  "groq_max_prompt_length", 1200))))
      {
         g_groq_player_next[slot] = now +
            XaibotConfig_GetInt(
               "groq_player_cooldown_seconds", 20);
         g_groq_global_next = now +
            XaibotConfig_GetInt(
               "groq_global_cooldown_seconds", 8);
         XaibotRuntime_SetGroqRequester(speaker);
      }
      return 1;
   }
   if (event < 0)
   {
      if (RANDOM_LONG2(1, 100) <= 15)
         event = XAIBOT_FALLBACK_EVENT_BANTER;
      else
         return 0;
   }

   for (i = 0; i < XAIBOT_CHAT_BOT_COUNT; ++i)
   {
      speaker_bot = &bots[i];
      if (!speaker_bot->is_used || !speaker_bot->pEdict ||
          speaker_bot->pEdict->free ||
          !(speaker_bot->pEdict->v.flags & FL_FAKECLIENT))
         continue;
      if (XaibotFallback_TryTrigger(speaker_bot,
                                    (xaibot_fallback_event_t)event, force))
         return 1;
   }
   return 0;
}

void XaibotFallback_OnBotThink(bot_t *pBot)
{
   int slot = bot_slot(pBot);
   double now;
   if (slot < 0 || !pBot || !pBot->pEdict || !base_chat_enabled()) return;
   now = UTIL_GetSecs();
   if (pBot->pEdict->v.health > 0 && pBot->pEdict->v.health <= 25 &&
       XaibotConfig_RespondToLowHealth())
      XaibotFallback_TryStrategy(
         pBot, XAIBOT_STRATEGY_LOW_HEALTH, 0);
   else if (pBot->current_weapon.iId > 0 &&
            pBot->current_weapon.iClip <= 1 &&
            pBot->current_weapon.iAmmo1 <= 1)
      XaibotFallback_TryStrategy(
         pBot, XAIBOT_STRATEGY_LOW_AMMO, 0);

   if (XaibotConfig_IdleChatterEnabled() &&
       XaibotConfig_BotBanterEnabled() &&
       now >= g_next_idle_chat[slot])
   {
      g_next_idle_chat[slot] = now + 60.0 + RANDOM_LONG2(0, 60);
      XaibotFallback_TryTrigger(pBot, XAIBOT_FALLBACK_EVENT_IDLE, 0);
   }
}

void XaibotFallback_SetPenalty(bot_t *pBot, int seconds)
{
   int slot = bot_slot(pBot);
   int minimum = XaibotConfig_GetInt("bot_admin_min_penalty_seconds", 60);
   int maximum = XaibotConfig_GetInt("bot_admin_max_penalty_seconds", 600);
   if (slot < 0) return;
   if (minimum < 60) minimum = 60;
   if (maximum > 600) maximum = 600;
   if (maximum < minimum) maximum = minimum;
   if (seconds < minimum) seconds = minimum;
   if (seconds > maximum) seconds = maximum;
   g_penalty_until[slot] = UTIL_GetSecs() + seconds;
}

void XaibotFallback_ClearPenalty(bot_t *pBot)
{
   int slot = bot_slot(pBot);
   if (slot >= 0) g_penalty_until[slot] = 0.0;
}

int XaibotFallback_GetPenaltySeconds(bot_t *pBot)
{
   int slot = bot_slot(pBot);
   double remaining;
   if (slot < 0) return 0;
   remaining = g_penalty_until[slot] - UTIL_GetSecs();
   return remaining > 0.0 ? (int)(remaining + 0.999) : 0;
}

int XaibotFallback_IsEnabled(void)
{
   return base_chat_enabled();
}
