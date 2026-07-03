#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "bot.h"
#include "safe_snprintf.h"
#include "xaibot_groq_key.h"
#include "xaibot_config.h"
#include "xaibot_bridge_queue.h"
#include "xaibot_language.h"
#include "xaibot_groq_http.h"
#include "util.h"

static xaibot_groq_status_t g_status = XAIBOT_GROQ_MISSING;
static char g_last_path[512] = "";
static char g_key_format[16] = "bilinmiyor";
static char g_model[96] = "llama-3.1-8b-instant";
static char g_last_state[24] = "kapali";
static char g_api_key[320] = "";
static double g_last_http_submit = -10000.0;

static void trim_whitespace(char *s)
{
   if (!s) return;
   if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
      memmove(s, s + 3, strlen(s + 3) + 1);
   char *p = s;
   while (*p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
   if (p != s) memmove(s, p, strlen(p) + 1);
   int len = (int)strlen(s);
   while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) s[--len] = '\0';
}

static int b64_val(char c)
{
   if (c >= 'A' && c <= 'Z') return c - 'A';
   if (c >= 'a' && c <= 'z') return c - 'a' + 26;
   if (c >= '0' && c <= '9') return c - '0' + 52;
   if (c == '+') return 62;
   if (c == '/') return 63;
   return -1;
}

static int base64_decode(const char *in, unsigned char *out, int outlen)
{
   int len = 0;
   int val = 0;
   int valb = -8;
   for (const char *p = in; *p; ++p)
   {
      int c = b64_val(*p);
      if (c == -1)
      {
         if (*p == '=') break;
         if (*p == '\r' || *p == '\n' || *p == ' ' || *p == '\t') continue;
         return -1;
      }
      val = (val << 6) + c;
      valb += 6;
      if (valb >= 0)
      {
         if (len >= outlen) return -1;
         out[len++] = (unsigned char)((val >> valb) & 0xFF);
         valb -= 8;
      }
   }
   return len;
}

static int json_string(const char *json, const char *name, char *out, int out_size)
{
   char needle[96];
   const char *p;
   int used = 0;
   if (!json || !name || !out || out_size < 1) return 0;
   out[0] = '\0';
   safevoid_snprintf(needle, sizeof(needle), "\"%s\"", name);
   p = strstr(json, needle);
   if (!p) return 0;
   p += strlen(needle);
   while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
   if (*p++ != ':') return 0;
   while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
   if (*p++ != '"') return 0;
   while (*p && *p != '"' && used < out_size - 1)
   {
      if (*p == '\\')
      {
         ++p;
         if (!*p) break;
         if (*p == 'n' || *p == 'r') out[used++] = ' ';
         else if (*p == 't') out[used++] = '\t';
         else out[used++] = *p;
         ++p;
         continue;
      }
      out[used++] = *p++;
   }
   out[used] = '\0';
   return *p == '"' && used > 0;
}

static int plausible_key(const char *key)
{
   int i;
   int len;
   if (!key) return 0;
   len = (int)strlen(key);
   if (len < 7 || len > 256 || strncmp(key, "gsk_", 4) != 0) return 0;
   for (i = 4; i < len; ++i)
   {
      unsigned char c = (unsigned char)key[i];
      if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
         return 0;
   }
   return 1;
}

static int safe_basename(const char *name)
{
   int i;
   int length;
   if (!name) return 0;
   length = (int)strlen(name);
   if (length < 1 || length > 64 || strstr(name, "..") ||
       name[0] == '.')
      return 0;
   for (i = 0; i < length; ++i)
   {
      unsigned char c = (unsigned char)name[i];
      if (!((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.'))
         return 0;
   }
   return 1;
}

static int safe_model_name(const char *model)
{
   int i;
   int length;
   if (!model) return 0;
   length = (int)strlen(model);
   if (length < 1 || length > 80) return 0;
   for (i = 0; i < length; ++i)
   {
      unsigned char c = (unsigned char)model[i];
      if (!((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '/'))
         return 0;
   }
   return 1;
}

static int looks_like_base64(const char *text)
{
   int len;
   const char *p;
   if (!text) return 0;
   len = (int)strlen(text);
   if (len < 8 || (len % 4) != 0) return 0;
   for (p = text; *p; ++p)
      if (b64_val(*p) < 0 && *p != '=')
         return 0;
   return 1;
}

static int parse_key_value(const char *value, const char *encoding)
{
   unsigned char decoded[512];
   int decoded_len;
   int try_base64 = (encoding && !stricmp(encoding, "base64")) ||
                    looks_like_base64(value);

   if (try_base64)
   {
      decoded_len = base64_decode(value, decoded, (int)sizeof(decoded) - 1);
      if (decoded_len > 0)
      {
         decoded[decoded_len] = '\0';
         if (plausible_key((const char *)decoded))
         {
            safe_strcopy(g_key_format, sizeof(g_key_format), "base64");
            safe_strcopy(g_api_key, sizeof(g_api_key),
                         (const char *)decoded);
            memset(decoded, 0, sizeof(decoded));
            return 1;
         }
      }
      memset(decoded, 0, sizeof(decoded));
   }

   if (plausible_key(value))
   {
      safe_strcopy(g_key_format, sizeof(g_key_format), "plain");
      safe_strcopy(g_api_key, sizeof(g_api_key), value);
      return 1;
   }
   return -1;
}

static int try_load_path(const char *path)
{
   FILE *fp;
   char buf[8192];
   char key[512];
   char encoding[32];
   char model[96];
   size_t read_count;
   int result;
   int oversized;

   if (!path || !path[0]) return 0;
   fp = fopen(path, "rb");
   if (!fp) return 0;
   read_count = fread(buf, 1, sizeof(buf) - 1, fp);
   oversized = fgetc(fp) != EOF;
   fclose(fp);
   if (oversized)
   {
      memset(buf, 0, sizeof(buf));
      return -1;
   }
   buf[read_count] = '\0';
   trim_whitespace(buf);
   if (!buf[0]) return -1;

   key[0] = encoding[0] = model[0] = '\0';
   if (!json_string(buf, "api_key", key, sizeof(key)) &&
       !json_string(buf, "groq_api_key", key, sizeof(key)))
   {
      memset(buf, 0, sizeof(buf));
      return -1;
   }
   json_string(buf, "encoding", encoding, sizeof(encoding));
   json_string(buf, "model", model, sizeof(model));

   result = parse_key_value(key, encoding);
   if (result == 1)
   {
      safe_strcopy(g_last_path, sizeof(g_last_path), path);
      if (safe_model_name(model))
         safe_strcopy(g_model, sizeof(g_model), model);
   }

   memset(key, 0, sizeof(key));
   memset(buf, 0, sizeof(buf));
   return result;
}

static int try_configured_key_file(void)
{
   char path[512];
   const char *configured = XaibotConfig_GetString(
      "groq_key_file", "groq-api-key.json");
   int result;

   if (!configured || !configured[0])
      configured = "groq-api-key.json";

   if (!safe_basename(configured))
      return -1;

   {
      char relative[384];
      safevoid_snprintf(relative, sizeof(relative), "addons/xai-system/configs/%s", configured);
      UTIL_BuildFileName_N(path, sizeof(path), relative, NULL);
      result = try_load_path(path);
      if (result != 0) return result;

      result = try_load_path(relative);
      if (result != 0) return result;
   }

   return 0;
}

void XaibotGroq_Init(void)
{
   int result;
   g_status = XAIBOT_GROQ_MISSING;
   memset(g_api_key, 0, sizeof(g_api_key));
   g_last_path[0] = '\0';
   safe_strcopy(g_key_format, sizeof(g_key_format), "bilinmiyor");
   {
      const char *configured_model = XaibotConfig_GetString(
         "groq_model", "llama-3.1-8b-instant");
      safe_strcopy(g_model, sizeof(g_model),
                   safe_model_name(configured_model) ?
                   configured_model : "llama-3.1-8b-instant");
   }
   safe_strcopy(g_last_state, sizeof(g_last_state),
                XaibotConfig_GroqEnabled() ? "fallback" : "kapali");
   g_last_http_submit = -10000.0;

   if (!XaibotConfig_GroqEnabled())
      return;

   result = try_configured_key_file();
   if (result == 1)
   {
      g_status = XAIBOT_GROQ_VALID;
      safe_strcopy(g_last_state, sizeof(g_last_state),
                   XaibotConfig_GroqEnabled() ? "hazir" : "kapali");
   }
   else if (result < 0)
   {
      g_status = XAIBOT_GROQ_INVALID;
      safe_strcopy(g_last_state, sizeof(g_last_state),
                   XaibotConfig_GroqEnabled() ? "hata" : "kapali");
   }
   else
   {
      g_status = XAIBOT_GROQ_MISSING;
      safe_strcopy(g_last_state, sizeof(g_last_state),
                   XaibotConfig_GroqEnabled() ? "fallback" : "kapali");
   }
}

void XaibotGroq_Reload(void) { XaibotGroq_Init(); }

xaibot_groq_status_t XaibotGroq_GetStatus(void) { return g_status; }

const char *XaibotGroq_StatusText(void)
{
   if (g_status == XAIBOT_GROQ_VALID) return XaibotLanguage_Get("groq.status.connected");
   if (g_status == XAIBOT_GROQ_INVALID) return XaibotLanguage_Get("groq.status.invalid");
   if (g_status == XAIBOT_GROQ_OFFLINE) return XaibotLanguage_Get("groq.status.offline");
   return XaibotLanguage_Get("groq.status.missing");
}

const char *XaibotGroq_LastPath(void)
{
   return g_last_path[0] ? g_last_path : "";
}

const char *XaibotGroq_KeyFormat(void) { return g_key_format; }

const char *XaibotGroq_Model(void) { return g_model; }

const char *XaibotGroq_LastState(void) { return g_last_state; }

int XaibotGroq_QueuePrompt(const char *prompt)
{
   char sanitized[1280];
   int i;
   int max_length;
   if (!XaibotConfig_GroqEnabled() ||
       g_status != XAIBOT_GROQ_VALID || !prompt || !prompt[0])
   {
      safe_strcopy(g_last_state, sizeof(g_last_state),
                   XaibotConfig_GroqEnabled() ? "fallback" : "kapali");
      return 0;
   }

   max_length = XaibotConfig_GetInt("groq_max_prompt_length", 1200);
   if (max_length < 64) max_length = 64;
   if (max_length > (int)sizeof(sanitized) - 1)
      max_length = (int)sizeof(sanitized) - 1;
   safe_strcopy(sanitized, max_length + 1, prompt);
   for (i = 0; sanitized[i]; ++i)
      if ((unsigned char)sanitized[i] < 32 || sanitized[i] == '"' ||
          sanitized[i] == '\\')
         sanitized[i] = ' ';

   if (XaibotConfig_GroqBridgeEnabled())
      XaibotBridge_Push(sanitized);

   if (XaibotConfig_GetBool("groq_real_http_enabled", 0) &&
       UTIL_GetSecs() - g_last_http_submit >=
          XaibotConfig_GetInt("groq_rate_limit_seconds", 12) &&
       XaibotGroqHttp_Submit(
          g_api_key, g_model, sanitized,
          XaibotConfig_GetInt("groq_timeout_seconds", 8),
          XaibotConfig_GetInt("groq_max_retries", 1),
          XaibotConfig_GetFloat("groq_temperature", 0.75f),
          XaibotConfig_GetInt("groq_max_response_length", 160)))
   {
      g_last_http_submit = UTIL_GetSecs();
      safe_strcopy(g_last_state, sizeof(g_last_state), "pending");
      memset(sanitized, 0, sizeof(sanitized));
      return 1;
   }

   memset(sanitized, 0, sizeof(sanitized));
   safe_strcopy(g_last_state, sizeof(g_last_state),
                XaibotGroqHttp_Busy() ? "pending" : "fallback");
   return XaibotConfig_GroqBridgeEnabled() ? 1 : 0;
}

int XaibotGroq_Test(void)
{
   static const char prompt[] =
      "XAI baglanti testi. Yalnizca kisa bir Turkce ASCII selamlama yaz.";
   if (!XaibotConfig_GroqEnabled() || g_status != XAIBOT_GROQ_VALID ||
       !XaibotConfig_GetBool("groq_real_http_enabled", 0))
   {
      safe_strcopy(g_last_state, sizeof(g_last_state), "fallback");
      return 0;
   }
   if (XaibotGroqHttp_Busy())
   {
      safe_strcopy(g_last_state, sizeof(g_last_state), "pending");
      return 1;
   }
   if (!XaibotGroqHttp_Submit(
          g_api_key, g_model, prompt,
          XaibotConfig_GetInt("groq_timeout_seconds", 8),
          XaibotConfig_GetInt("groq_max_retries", 1),
          XaibotConfig_GetFloat("groq_temperature", 0.75f),
          XaibotConfig_GetInt("groq_max_response_length", 160)))
   {
      safe_strcopy(g_last_state, sizeof(g_last_state), "error");
      return 0;
   }
   g_last_http_submit = UTIL_GetSecs();
   safe_strcopy(g_last_state, sizeof(g_last_state), "pending");
   return 1;
}

int XaibotGroq_PollResponse(char *response, int response_size)
{
   int result = XaibotGroqHttp_Poll(response, response_size);
   if (result > 0)
      safe_strcopy(g_last_state, sizeof(g_last_state), "success");
   else if (result < 0)
      safe_strcopy(g_last_state, sizeof(g_last_state),
                   XaibotGroqHttp_State());
   return result;
}

int XaibotGroq_HttpBusy(void) { return XaibotGroqHttp_Busy(); }
const char *XaibotGroq_Transport(void) { return XaibotGroqHttp_Transport(); }
