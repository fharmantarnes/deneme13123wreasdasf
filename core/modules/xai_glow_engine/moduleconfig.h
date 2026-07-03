#ifndef XAI_GLOW_ENGINE_MODULE_CONFIG_H
#define XAI_GLOW_ENGINE_MODULE_CONFIG_H

#define MODULE_NAME "XAI Glow Engine"
#define MODULE_VERSION "1.1.0"
#define MODULE_AUTHOR "XAI-System Team"
#define MODULE_URL ""
#define MODULE_LOGTAG "XAI_GLOW"
#define MODULE_LIBRARY "xai_glow_engine"
#define MODULE_LIBCLASS ""
#define MODULE_DATE __DATE__

#define USE_METAMOD
#define FN_XAI_ATTACH OnAmxxAttach
#define FN_StartFrame StartFrame
#define FN_ClientDisconnect ClientDisconnect
#define FN_ServerDeactivate ServerDeactivate

#endif
