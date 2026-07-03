#include <stdio.h>
#include <string.h>

#include <extdll.h>
#include <dllapi.h>
#include <h_export.h>
#include <meta_api.h>

#include "safe_snprintf.h"
#include "xaibot_bridge_queue.h"
#include "xaibot_config.h"
#include "xaibot_language.h"
#include "xaibot_groq_key.h"
#include "test_common.h"

static const char *mock_key_file = "";
static int mock_groq_enabled = 0;
static int mock_bridge_enabled = 0;
static char mock_bridge_payload[1280];

extern "C" {
const char *XaibotConfig_GetString(const char *key, const char *def_value)
{
   if (!strcmp(key, "groq_key_file")) return mock_key_file;
   if (!strcmp(key, "groq_model")) return "llama-3.1-8b-instant";
   return def_value;
}
int XaibotConfig_GroqEnabled(void) { return mock_groq_enabled; }
int XaibotConfig_GroqBridgeEnabled(void) { return mock_bridge_enabled; }
int XaibotConfig_GetInt(const char *, int def_value) { return def_value; }
int XaibotConfig_GetBool(const char *, int def_value) { return def_value; }
float XaibotConfig_GetFloat(const char *, float def_value) { return def_value; }
const char *XaibotLanguage_Get(const char *key) { return key; }
void XaibotBridge_Push(const char *payload)
{
   safe_strcopy(mock_bridge_payload, sizeof(mock_bridge_payload), payload);
}
void XaibotGroqHttp_Init(void) {}
int XaibotGroqHttp_Submit(const char *, const char *, const char *, int,
                          int, float, int) { return 0; }
int XaibotGroqHttp_Poll(char *response, int response_size)
{
   if (response && response_size > 0) response[0] = '\0';
   return 0;
}
int XaibotGroqHttp_Busy(void) { return 0; }
const char *XaibotGroqHttp_State(void) { return "idle"; }
const char *XaibotGroqHttp_Transport(void) { return "test"; }
}

double UTIL_GetSecs(void) { return 100.0; }

void UTIL_BuildFileName_N(char *filename, int size, const char *arg1,
                          const char *arg2)
{
   const char *base = arg1 ? strrchr(arg1, '/') : NULL;
   safevoid_snprintf(filename, size, "%s%s",
                     base ? base + 1 : (arg1 ? arg1 : ""),
                     arg2 ? arg2 : "");
}

#include "../xaibot_groq_key.cpp"

static void write_json(const char *path, const char *json)
{
   FILE *file = fopen(path, "wb");
   if (!file) return;
   fwrite(json, 1, strlen(json), file);
   fclose(file);
}

static int test_plain_key(void)
{
   TEST("Groq JSON accepts plain api_key without exposing it");
   mock_groq_enabled = 1;
   mock_key_file = "test_groq_plain.json";
   write_json(mock_key_file,
              "{\"api_key\":\"gsk_xxx\",\"model\":\"test-model\"}");
   XaibotGroq_Init();
   ASSERT_INT(XaibotGroq_GetStatus(), XAIBOT_GROQ_VALID);
   ASSERT_STR(XaibotGroq_KeyFormat(), "plain");
   ASSERT_STR(XaibotGroq_Model(), "test-model");
   ASSERT_TRUE(strstr(XaibotGroq_LastState(), "gsk_") == NULL);
   remove(mock_key_file);
   mock_groq_enabled = 0;
   PASS();
   return 0;
}

static int test_base64_key_alias(void)
{
   TEST("Groq JSON accepts base64 groq_api_key alias");
   mock_groq_enabled = 1;
   mock_key_file = "test_groq_base64.json";
   write_json(mock_key_file,
              "{\"groq_api_key\":\"Z3NrX3h4eA==\",\"encoding\":\"base64\"}");
   XaibotGroq_Init();
   ASSERT_INT(XaibotGroq_GetStatus(), XAIBOT_GROQ_VALID);
   ASSERT_STR(XaibotGroq_KeyFormat(), "base64");
   remove(mock_key_file);
   mock_groq_enabled = 0;
   PASS();
   return 0;
}

static int test_invalid_and_missing(void)
{
   TEST("Groq invalid and missing key files stay safe");
   mock_groq_enabled = 1;
   mock_key_file = "test_groq_invalid.json";
   write_json(mock_key_file, "{\"api_key\":\"not-a-key\"}");
   XaibotGroq_Init();
   ASSERT_INT(XaibotGroq_GetStatus(), XAIBOT_GROQ_INVALID);
   remove(mock_key_file);

   mock_key_file = "test_groq_missing.json";
   XaibotGroq_Init();
   ASSERT_INT(XaibotGroq_GetStatus(), XAIBOT_GROQ_MISSING);
   mock_groq_enabled = 0;
   PASS();
   return 0;
}

static int test_nonblocking_bridge_fallback(void)
{
   TEST("Groq bridge queues sanitized prompt and remains fallback");
   mock_key_file = "test_groq_queue.json";
   mock_groq_enabled = 1;
   mock_bridge_enabled = 1;
   mock_bridge_payload[0] = '\0';
   write_json(mock_key_file, "{\"api_key\":\"gsk_xxx\"}");
   XaibotGroq_Init();
   ASSERT_INT(XaibotGroq_QueuePrompt("selam\\nserver"), 1);
   ASSERT_TRUE(strstr(mock_bridge_payload, "selam") != NULL);
   ASSERT_TRUE(strchr(mock_bridge_payload, '\\') == NULL);
   ASSERT_STR(XaibotGroq_LastState(), "fallback");
   ASSERT_TRUE(strstr(mock_bridge_payload, "gsk_") == NULL);
   remove(mock_key_file);
   mock_groq_enabled = 0;
   mock_bridge_enabled = 0;
   PASS();
   return 0;
}

static int test_path_traversal_is_rejected(void)
{
   TEST("Groq key filename cannot escape addons/xai-system");
   mock_groq_enabled = 1;
   mock_key_file = "../secret.json";
   XaibotGroq_Init();
   ASSERT_INT(XaibotGroq_GetStatus(), XAIBOT_GROQ_INVALID);
   ASSERT_STR(XaibotGroq_LastPath(), "");
   mock_groq_enabled = 0;
   PASS();
   return 0;
}

int main(void)
{
   int fail = 0;
   fail |= test_plain_key();
   fail |= test_base64_key_alias();
   fail |= test_invalid_and_missing();
   fail |= test_nonblocking_bridge_fallback();
   fail |= test_path_traversal_is_rejected();
   return fail;
}
