#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "safe_snprintf.h"
#include "xaibot_groq_http.h"

#define XAI_GROQ_HTTP_PROMPT_MAX 1280
#define XAI_GROQ_HTTP_RESPONSE_MAX 512
#define XAI_GROQ_HTTP_KEY_MAX 320
#define XAI_GROQ_HTTP_MODEL_MAX 96

#ifdef _WIN32

#include <windows.h>
#include <winhttp.h>

typedef struct
{
   char key[XAI_GROQ_HTTP_KEY_MAX];
   char model[XAI_GROQ_HTTP_MODEL_MAX];
   char prompt[XAI_GROQ_HTTP_PROMPT_MAX];
   int timeout_seconds;
   int max_retries;
   float temperature;
   int max_response_length;
} xaibot_groq_http_request_t;

static CRITICAL_SECTION g_http_lock;
static int g_http_initialized = 0;
static HANDLE g_http_thread = NULL;
static volatile LONG g_http_state = 0; /* 0 idle, 1 busy, 2 success, 3 error */
static xaibot_groq_http_request_t g_http_request;
static char g_http_response[XAI_GROQ_HTTP_RESPONSE_MAX];
static char g_http_state_text[32] = "idle";

static void http_lock(void)
{
   if (g_http_initialized) EnterCriticalSection(&g_http_lock);
}

static void http_unlock(void)
{
   if (g_http_initialized) LeaveCriticalSection(&g_http_lock);
}

static void secure_zero(void *ptr, size_t size)
{
   volatile unsigned char *p = (volatile unsigned char *)ptr;
   while (size--) *p++ = 0;
}

static void set_worker_result(int success, const char *state,
                              const char *response)
{
   http_lock();
   safe_strcopy(g_http_state_text, sizeof(g_http_state_text),
                state ? state : "http-error");
   if (success && response)
      safe_strcopy(g_http_response, sizeof(g_http_response), response);
   else
      g_http_response[0] = '\0';
   InterlockedExchange(&g_http_state, success ? 2 : 3);
   http_unlock();
}

static int json_escape(const char *input, char *output, int output_size)
{
   int used = 0;
   const unsigned char *p = (const unsigned char *)input;
   if (!input || !output || output_size < 1) return 0;
   while (*p && used < output_size - 1)
   {
      unsigned char c = *p++;
      if (c == '"' || c == '\\')
      {
         if (used + 2 >= output_size) break;
         output[used++] = '\\';
         output[used++] = (char)c;
      }
      else if (c == '\r' || c == '\n' || c == '\t')
      {
         if (used + 2 >= output_size) break;
         output[used++] = '\\';
         output[used++] = c == '\t' ? 't' : 'n';
      }
      else if (c >= 32)
         output[used++] = (char)c;
   }
   output[used] = '\0';
   return used;
}

static int append_utf8(char *out, int out_size, int *used,
                       unsigned int codepoint)
{
   if (codepoint < 0x80)
   {
      if (*used + 1 >= out_size) return 0;
      out[(*used)++] = (char)codepoint;
   }
   else if (codepoint < 0x800)
   {
      if (*used + 2 >= out_size) return 0;
      out[(*used)++] = (char)(0xC0 | (codepoint >> 6));
      out[(*used)++] = (char)(0x80 | (codepoint & 0x3F));
   }
   else
   {
      if (*used + 3 >= out_size) return 0;
      out[(*used)++] = (char)(0xE0 | (codepoint >> 12));
      out[(*used)++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
      out[(*used)++] = (char)(0x80 | (codepoint & 0x3F));
   }
   return 1;
}

static int hex_value(char c)
{
   if (c >= '0' && c <= '9') return c - '0';
   if (c >= 'a' && c <= 'f') return c - 'a' + 10;
   if (c >= 'A' && c <= 'F') return c - 'A' + 10;
   return -1;
}

static int extract_content(const char *json, char *output, int output_size,
                           int max_response_length)
{
   const char *choices;
   const char *message;
   const char *p;
   int used = 0;
   if (!json || !output || output_size < 2) return 0;
   choices = strstr(json, "\"choices\"");
   if (!choices) return 0;
   message = strstr(choices, "\"message\"");
   if (!message) return 0;
   p = strstr(message, "\"content\"");
   if (!p) return 0;
   p = strchr(p, ':');
   if (!p) return 0;
   ++p;
   while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
   if (*p++ != '"') return 0;

   if (max_response_length < 16) max_response_length = 16;
   if (max_response_length > output_size - 1)
      max_response_length = output_size - 1;

   while (*p && *p != '"' && used < max_response_length)
   {
      unsigned char c = (unsigned char)*p++;
      if (c == '\\')
      {
         char escaped = *p++;
         if (!escaped) break;
         if (escaped == 'n' || escaped == 'r' || escaped == 't')
            c = ' ';
         else if (escaped == 'u')
         {
            int h0 = hex_value(p[0]);
            int h1 = hex_value(p[1]);
            int h2 = hex_value(p[2]);
            int h3 = hex_value(p[3]);
            unsigned int cp;
            if (h0 < 0 || h1 < 0 || h2 < 0 || h3 < 0) return 0;
            cp = (unsigned int)((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
            p += 4;
            if (!append_utf8(output, output_size, &used, cp)) break;
            continue;
         }
         else
            c = (unsigned char)escaped;
      }
      if (c < 32) c = ' ';
      output[used++] = (char)c;
   }
   while (used > 0 && output[used - 1] == ' ') --used;
   output[used] = '\0';
   return used > 0;
}

static int read_response(HINTERNET request, char *output, int output_size)
{
   int used = 0;
   for (;;)
   {
      DWORD available = 0;
      DWORD read_count = 0;
      DWORD wanted;
      if (!WinHttpQueryDataAvailable(request, &available)) return 0;
      if (!available) break;
      wanted = available;
      if (wanted > (DWORD)(output_size - used - 1))
         wanted = (DWORD)(output_size - used - 1);
      if (!wanted) return 0;
      if (!WinHttpReadData(request, output + used, wanted, &read_count))
         return 0;
      used += (int)read_count;
      if (!read_count || used >= output_size - 1) break;
   }
   output[used] = '\0';
   return used > 0;
}

static int perform_request(const xaibot_groq_http_request_t *job,
                           char *answer, int answer_size, char *state,
                           int state_size)
{
   HINTERNET session = NULL;
   HINTERNET connection = NULL;
   HINTERNET request = NULL;
   char escaped_prompt[2600];
   char body[4096];
   char headers_utf8[512];
   wchar_t headers[512];
   char raw[16384];
   DWORD status = 0;
   DWORD status_size = sizeof(status);
   int timeout_ms = job->timeout_seconds * 1000;
   int max_tokens = job->max_response_length / 3 + 8;
   int ok = 0;

   if (timeout_ms < 1000) timeout_ms = 1000;
   if (timeout_ms > 30000) timeout_ms = 30000;
   if (max_tokens < 24) max_tokens = 24;
   if (max_tokens > 128) max_tokens = 128;
   json_escape(job->prompt, escaped_prompt, sizeof(escaped_prompt));
   safevoid_snprintf(
      body, sizeof(body),
      "{\"model\":\"%s\",\"messages\":["
      "{\"role\":\"system\",\"content\":\"Half-Life deathmatch botu gibi, Turkce ASCII ve tek kisa cumleyle cevap ver. Gizli bilgi isteme.\"},"
      "{\"role\":\"user\",\"content\":\"%s\"}],"
      "\"temperature\":%.2f,\"max_completion_tokens\":%d}",
      job->model, escaped_prompt, job->temperature, max_tokens);
   safevoid_snprintf(headers_utf8, sizeof(headers_utf8),
                     "Authorization: Bearer %s\r\n"
                     "Content-Type: application/json\r\n",
                     job->key);
   if (!MultiByteToWideChar(CP_UTF8, 0, headers_utf8, -1,
                            headers, (int)(sizeof(headers) /
                                           sizeof(headers[0]))))
      goto cleanup;

   session = WinHttpOpen(L"XAI-System/1.1.0",
                         WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                         WINHTTP_NO_PROXY_NAME,
                         WINHTTP_NO_PROXY_BYPASS, 0);
   if (!session) goto cleanup;
   WinHttpSetTimeouts(session, timeout_ms, timeout_ms, timeout_ms, timeout_ms);
   connection = WinHttpConnect(session, L"api.groq.com",
                               INTERNET_DEFAULT_HTTPS_PORT, 0);
   if (!connection) goto cleanup;
   request = WinHttpOpenRequest(connection, L"POST",
                                L"/openai/v1/chat/completions",
                                NULL, WINHTTP_NO_REFERER,
                                WINHTTP_DEFAULT_ACCEPT_TYPES,
                                WINHTTP_FLAG_SECURE);
   if (!request) goto cleanup;
   if (!WinHttpSendRequest(request, headers, (DWORD)-1L, body,
                           (DWORD)strlen(body), (DWORD)strlen(body), 0))
      goto cleanup;
   if (!WinHttpReceiveResponse(request, NULL)) goto cleanup;
   if (!WinHttpQueryHeaders(request,
                            WINHTTP_QUERY_STATUS_CODE |
                            WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status,
                            &status_size, WINHTTP_NO_HEADER_INDEX))
      goto cleanup;
   if (status == 429)
   {
      safe_strcopy(state, state_size, "rate-limited");
      goto cleanup;
   }
   if (status != 200)
   {
      safe_strcopy(state, state_size, "http-error");
      goto cleanup;
   }
   if (!read_response(request, raw, sizeof(raw))) goto cleanup;
   if (!extract_content(raw, answer, answer_size, job->max_response_length))
   {
      safe_strcopy(state, state_size, "parse-error");
      goto cleanup;
   }
   safe_strcopy(state, state_size, "success");
   ok = 1;

cleanup:
   if (!ok && !state[0])
   {
      DWORD error = GetLastError();
      safe_strcopy(state, state_size,
         error == ERROR_WINHTTP_TIMEOUT ? "timeout" : "http-error");
   }
   if (request) WinHttpCloseHandle(request);
   if (connection) WinHttpCloseHandle(connection);
   if (session) WinHttpCloseHandle(session);
   secure_zero(headers_utf8, sizeof(headers_utf8));
   secure_zero(headers, sizeof(headers));
   secure_zero(body, sizeof(body));
   secure_zero(raw, sizeof(raw));
   return ok;
}

static DWORD WINAPI groq_worker(LPVOID)
{
   xaibot_groq_http_request_t job;
   char answer[XAI_GROQ_HTTP_RESPONSE_MAX];
   char state[32];
   int attempt;
   int success = 0;
   (void)0;

   http_lock();
   memcpy(&job, &g_http_request, sizeof(job));
   http_unlock();
   answer[0] = state[0] = '\0';

   for (attempt = 0; attempt <= job.max_retries; ++attempt)
   {
      if (perform_request(&job, answer, sizeof(answer), state,
                          sizeof(state)))
      {
         success = 1;
         break;
      }
      if (!strcmp(state, "rate-limited") || !strcmp(state, "parse-error"))
         break;
   }
   set_worker_result(success, state, answer);
   secure_zero(&job, sizeof(job));
   secure_zero(answer, sizeof(answer));
   return 0;
}

void XaibotGroqHttp_Init(void)
{
   if (g_http_initialized)
      return;
   InitializeCriticalSection(&g_http_lock);
   g_http_initialized = 1;
   http_lock();
   memset(&g_http_request, 0, sizeof(g_http_request));
   g_http_response[0] = '\0';
   safe_strcopy(g_http_state_text, sizeof(g_http_state_text), "idle");
   InterlockedExchange(&g_http_state, 0);
   http_unlock();
}

void XaibotGroqHttp_Shutdown(void)
{
   HANDLE thread;
   if (!g_http_initialized)
      return;
   http_lock();
   thread = g_http_thread;
   http_unlock();
   if (thread)
      WaitForSingleObject(thread, INFINITE);
   http_lock();
   if (g_http_thread)
   {
      CloseHandle(g_http_thread);
      g_http_thread = NULL;
   }
   secure_zero(&g_http_request, sizeof(g_http_request));
   secure_zero(g_http_response, sizeof(g_http_response));
   safe_strcopy(g_http_state_text, sizeof(g_http_state_text), "shutdown");
   InterlockedExchange(&g_http_state, 0);
   http_unlock();
   DeleteCriticalSection(&g_http_lock);
   g_http_initialized = 0;
}

int XaibotGroqHttp_Submit(const char *api_key, const char *model,
                          const char *prompt, int timeout_seconds,
                          int max_retries, float temperature,
                          int max_response_length)
{
   DWORD thread_id;
   if (!g_http_initialized) XaibotGroqHttp_Init();
   if (!api_key || !api_key[0] || !model || !model[0] ||
       !prompt || !prompt[0] || InterlockedCompareExchange(
          &g_http_state, 1, 0) != 0)
      return 0;

   http_lock();
   safe_strcopy(g_http_request.key, sizeof(g_http_request.key), api_key);
   safe_strcopy(g_http_request.model, sizeof(g_http_request.model), model);
   safe_strcopy(g_http_request.prompt, sizeof(g_http_request.prompt), prompt);
   g_http_request.timeout_seconds = timeout_seconds < 1 ? 1 :
                                    (timeout_seconds > 10 ? 10 :
                                     timeout_seconds);
   g_http_request.max_retries = max_retries < 0 ? 0 :
                                (max_retries > 1 ? 1 : max_retries);
   g_http_request.temperature = temperature;
   g_http_request.max_response_length = max_response_length;
   g_http_response[0] = '\0';
   safe_strcopy(g_http_state_text, sizeof(g_http_state_text), "pending");
   if (g_http_thread)
   {
      CloseHandle(g_http_thread);
      g_http_thread = NULL;
   }
   g_http_thread = CreateThread(NULL, 0, groq_worker, NULL, 0, &thread_id);
   if (!g_http_thread)
   {
      secure_zero(&g_http_request, sizeof(g_http_request));
      safe_strcopy(g_http_state_text, sizeof(g_http_state_text), "thread-error");
      InterlockedExchange(&g_http_state, 3);
      http_unlock();
      return 0;
   }
   http_unlock();
   return 1;
}

int XaibotGroqHttp_Poll(char *response, int response_size)
{
   LONG state;
   if (response && response_size > 0) response[0] = '\0';
   if (!g_http_initialized) return 0;
   state = InterlockedCompareExchange(&g_http_state, 0, 0);
   if (state == 1 || state == 0) return 0;
   http_lock();
   if (state == 2 && response && response_size > 0)
      safe_strcopy(response, response_size, g_http_response);
   secure_zero(&g_http_request, sizeof(g_http_request));
   g_http_response[0] = '\0';
   InterlockedExchange(&g_http_state, 0);
   http_unlock();
   return state == 2 ? 1 : -1;
}

int XaibotGroqHttp_Busy(void)
{
   return g_http_initialized &&
          InterlockedCompareExchange(&g_http_state, 0, 0) == 1;
}

const char *XaibotGroqHttp_State(void) { return g_http_state_text; }
const char *XaibotGroqHttp_Transport(void) { return "WinHTTP-worker"; }

#else

static char g_http_state_text[32] = "transport-unavailable";
void XaibotGroqHttp_Init(void) {}
void XaibotGroqHttp_Shutdown(void) {}
int XaibotGroqHttp_Submit(const char *, const char *, const char *, int, int,
                          float, int)
{
   return 0;
}
int XaibotGroqHttp_Poll(char *response, int response_size)
{
   if (response && response_size > 0) response[0] = '\0';
   return 0;
}
int XaibotGroqHttp_Busy(void) { return 0; }
const char *XaibotGroqHttp_State(void) { return g_http_state_text; }
const char *XaibotGroqHttp_Transport(void) { return "unavailable"; }

#endif
