#ifndef XAIBOT_GROQ_KEY_H
#define XAIBOT_GROQ_KEY_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
   XAIBOT_GROQ_MISSING = 0,
   XAIBOT_GROQ_INVALID,
   XAIBOT_GROQ_VALID,
   XAIBOT_GROQ_OFFLINE
} xaibot_groq_status_t;

void XaibotGroq_Init(void);
void XaibotGroq_Reload(void);
xaibot_groq_status_t XaibotGroq_GetStatus(void);
const char *XaibotGroq_StatusText(void);
const char *XaibotGroq_LastPath(void);
const char *XaibotGroq_KeyFormat(void);
const char *XaibotGroq_Model(void);
const char *XaibotGroq_LastState(void);
int XaibotGroq_QueuePrompt(const char *prompt);
int XaibotGroq_Test(void);
int XaibotGroq_PollResponse(char *response, int response_size);
int XaibotGroq_HttpBusy(void);
const char *XaibotGroq_Transport(void);

#ifdef __cplusplus
}
#endif

#endif
