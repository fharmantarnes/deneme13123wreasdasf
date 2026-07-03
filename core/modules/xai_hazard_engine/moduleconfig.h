#ifndef XAI_HAZARD_ENGINE_MODULE_CONFIG_H
#define XAI_HAZARD_ENGINE_MODULE_CONFIG_H

#define MODULE_NAME "XAI Hazard Engine"
#define MODULE_VERSION "1.1.0"
#define MODULE_AUTHOR "XAI-System Team"
#define MODULE_URL ""
#define MODULE_LOGTAG "XAI_HAZARD"
#define MODULE_LIBRARY "xai_hazard_engine"
#define MODULE_LIBCLASS ""
#define MODULE_DATE __DATE__

#define USE_METAMOD
#define FN_XAI_ATTACH OnAmxxAttach
#define FN_ServerActivate ServerActivate
#define FN_ServerDeactivate ServerDeactivate
#define FN_StartFrame StartFrame
#define FN_DispatchUse DispatchUse

#endif
