#ifndef XAIBOT_GROQ_HTTP_H
#define XAIBOT_GROQ_HTTP_H

#ifdef __cplusplus
extern "C" {
#endif

void XaibotGroqHttp_Init(void);
void XaibotGroqHttp_Shutdown(void);
int XaibotGroqHttp_Submit(const char *api_key, const char *model,
                          const char *prompt, int timeout_seconds,
                          int max_retries, float temperature,
                          int max_response_length);
int XaibotGroqHttp_Poll(char *response, int response_size);
int XaibotGroqHttp_Busy(void);
const char *XaibotGroqHttp_State(void);
const char *XaibotGroqHttp_Transport(void);

#ifdef __cplusplus
}
#endif

#endif
