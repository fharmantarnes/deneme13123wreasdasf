#ifndef XAIBOT_ATMOSPHERE_H
#define XAIBOT_ATMOSPHERE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
   XAIBOT_ATMOS_NORMAL = 0,
   XAIBOT_ATMOS_CHAOTIC,
   XAIBOT_ATMOS_COMPETITIVE,
   XAIBOT_ATMOS_TOXIC,
   XAIBOT_ATMOS_FUNNY,
   XAIBOT_ATMOS_CINEMATIC,
   XAIBOT_ATMOS_TACTICAL_RADIO,
   XAIBOT_ATMOS_COMEBACK,
   XAIBOT_ATMOS_RIVALRY,
   XAIBOT_ATMOS_COUNT
} xaibot_atmosphere_t;

void XaibotAtmos_Init(void);
void XaibotAtmos_SetMood(xaibot_atmosphere_t mood);
xaibot_atmosphere_t XaibotAtmos_GetMood(void);
const char *XaibotAtmos_GetName(xaibot_atmosphere_t mood);
const char *XaibotAtmos_GetLocalizedName(xaibot_atmosphere_t mood);

#ifdef __cplusplus
}
#endif

#endif
