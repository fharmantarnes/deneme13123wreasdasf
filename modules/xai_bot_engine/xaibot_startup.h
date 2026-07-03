#ifndef XAIBOT_STARTUP_H
#define XAIBOT_STARTUP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
   int plugin_attached;
   int config_loaded;
   int map_active;
   int first_frame_seen;
   int waypoints_loaded;
   int bots_available;
   int shutting_down;
   int safe_mode;
   int runtime_initialized;
   int crash_guard_enabled;
   unsigned long frame_count;
   unsigned long guarded_calls;
   unsigned long entity_scan_count;
   unsigned long entity_scan_deferred_count;
   unsigned long file_write_queue;
   double last_frame_ms;
   double max_frame_ms;
   char last_slow_operation[96];
} xaibot_startup_state_t;

void XaibotStartup_AttachBegin(void);
void XaibotStartup_AttachEnd(void);
void XaibotStartup_SetLogPath(const char *path);
void XaibotStartup_ConfigLoadBegin(void);
void XaibotStartup_ConfigLoadEnd(int loaded, int safe_mode,
                                 int crash_guard_enabled);
void XaibotStartup_MapActivateBegin(void);
void XaibotStartup_SetWaypointsLoaded(int loaded);
void XaibotStartup_MapActivateEnd(void);
void XaibotStartup_MapDeactivate(void);
void XaibotStartup_FirstFrame(void);
void XaibotStartup_RuntimeInitBegin(void);
void XaibotStartup_RuntimeInitEnd(void);
void XaibotStartup_SetBotsAvailable(int available);
void XaibotStartup_RecordGuardedCall(const char *operation);
void XaibotStartup_RecordEntityScan(int performed);
void XaibotStartup_RecordFrame(double milliseconds);
void XaibotStartup_RecordFileQueue(unsigned long queued);
void XaibotStartup_Log(const char *event);

int XaibotStartup_CanRunFrame(void);
int XaibotStartup_RuntimeReady(void);
int XaibotStartup_RiskyFeaturesAllowed(void);
const xaibot_startup_state_t *XaibotStartup_State(void);
const char *XaibotStartup_LogPath(void);

#ifdef __cplusplus
}
#endif

#endif
