#ifndef XAI_SHIELD_ENGINE_MODULE_CONFIG_H
#define XAI_SHIELD_ENGINE_MODULE_CONFIG_H

#define MODULE_NAME "XAI Shield Engine"
#define MODULE_VERSION "1.1.0"
#define MODULE_AUTHOR "XAI-System Team"
#define MODULE_URL ""
#define MODULE_LOGTAG "XAI_SHIELD"
#define MODULE_LIBRARY "xai_shield_engine"
#define MODULE_LIBCLASS ""
#define MODULE_DATE __DATE__

#define USE_METAMOD
#define FN_XAI_ATTACH OnAmxxAttach
#define FN_StartFrame StartFrame
#define FN_PlayerPreThink PlayerPreThink
#define FN_ClientDisconnect ClientDisconnect
#define FN_ServerDeactivate ServerDeactivate
#define FN_DispatchTouch DispatchTouch

#endif
