#include <stdio.h>
#include <string.h>
#include <time.h>

#include "safe_snprintf.h"
#include "xaibot_startup.h"

#define XAI_STARTUP_PENDING_EVENTS 24
#define XAI_STARTUP_EVENT_LENGTH 96
#define XAI_STARTUP_LOG_LIMIT (64L * 1024L)

static xaibot_startup_state_t g_startup_state;
static char g_startup_log_path[512];
static char g_pending_events[XAI_STARTUP_PENDING_EVENTS]
                            [XAI_STARTUP_EVENT_LENGTH];
static int g_pending_event_count = 0;

static void startup_write_line(const char *event)
{
   FILE *fp;
   long size = 0;
   time_t now;
   struct tm *local;
   char timestamp[32] = "0000-00-00 00:00:00";

   if (!event || !event[0] || !g_startup_log_path[0])
      return;

   fp = fopen(g_startup_log_path, "rb");
   if (fp)
   {
      if (fseek(fp, 0, SEEK_END) == 0)
         size = ftell(fp);
      fclose(fp);
   }

   fp = fopen(g_startup_log_path,
              size >= XAI_STARTUP_LOG_LIMIT ? "w" : "a");
   if (!fp)
      return;

   now = time(NULL);
   local = localtime(&now);
   if (local)
      strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S",
               local);
   fprintf(fp, "[%s] %s\n", timestamp, event);
   fclose(fp);
}

void XaibotStartup_Log(const char *event)
{
   if (!event || !event[0])
      return;
   if (!g_startup_log_path[0])
   {
      if (g_pending_event_count < XAI_STARTUP_PENDING_EVENTS)
         safe_strcopy(g_pending_events[g_pending_event_count++],
                      XAI_STARTUP_EVENT_LENGTH, event);
      return;
   }
   startup_write_line(event);
}

void XaibotStartup_AttachBegin(void)
{
   memset(&g_startup_state, 0, sizeof(g_startup_state));
   g_startup_state.safe_mode = 1;
   g_startup_state.crash_guard_enabled = 1;
   safe_strcopy(g_startup_state.last_slow_operation,
                sizeof(g_startup_state.last_slow_operation), "none");
   g_startup_log_path[0] = '\0';
   g_pending_event_count = 0;
   XaibotStartup_Log("plugin attach begin");
}

void XaibotStartup_AttachEnd(void)
{
   g_startup_state.plugin_attached = 1;
   g_startup_state.shutting_down = 0;
   XaibotStartup_Log("plugin attach end");
}

void XaibotStartup_SetLogPath(const char *path)
{
   int i;
   if (!path || !path[0])
      return;
   safe_strcopy(g_startup_log_path, sizeof(g_startup_log_path), path);
   for (i = 0; i < g_pending_event_count; ++i)
      startup_write_line(g_pending_events[i]);
   g_pending_event_count = 0;
}

void XaibotStartup_ConfigLoadBegin(void)
{
   g_startup_state.config_loaded = 0;
   XaibotStartup_Log("config load begin");
}

void XaibotStartup_ConfigLoadEnd(int loaded, int safe_mode,
                                 int crash_guard_enabled)
{
   g_startup_state.config_loaded = loaded ? 1 : 0;
   g_startup_state.safe_mode = safe_mode ? 1 : 0;
   g_startup_state.crash_guard_enabled =
      crash_guard_enabled ? 1 : 0;
   XaibotStartup_Log(loaded ? "config load end: ok" :
                              "config load end: defaults");
   XaibotStartup_Log(g_startup_state.safe_mode ?
                     "safe mode: enabled" : "safe mode: disabled");
   XaibotStartup_Log(g_startup_state.crash_guard_enabled ?
                     "crash guard: enabled" : "crash guard: disabled");
   XaibotStartup_Log("Groq worker not started (on-demand)");
}

void XaibotStartup_MapActivateBegin(void)
{
   g_startup_state.map_active = 0;
   g_startup_state.first_frame_seen = 0;
   g_startup_state.waypoints_loaded = 0;
   g_startup_state.bots_available = 0;
   g_startup_state.runtime_initialized = 0;
   g_startup_state.shutting_down = 0;
   g_startup_state.frame_count = 0;
   g_startup_state.last_frame_ms = 0.0;
   XaibotStartup_Log("map activate begin");
}

void XaibotStartup_SetWaypointsLoaded(int loaded)
{
   g_startup_state.waypoints_loaded = loaded ? 1 : 0;
}

void XaibotStartup_MapActivateEnd(void)
{
   g_startup_state.map_active = 1;
   g_startup_state.shutting_down = 0;
   XaibotStartup_Log("map activate end");
}

void XaibotStartup_MapDeactivate(void)
{
   g_startup_state.shutting_down = 1;
   g_startup_state.map_active = 0;
   g_startup_state.runtime_initialized = 0;
   g_startup_state.bots_available = 0;
   XaibotStartup_Log("map deactivate");
}

void XaibotStartup_FirstFrame(void)
{
   if (!g_startup_state.first_frame_seen)
   {
      g_startup_state.first_frame_seen = 1;
      XaibotStartup_Log("first StartFrame");
   }
}

void XaibotStartup_RuntimeInitBegin(void)
{
   XaibotStartup_Log("runtime lazy init begin");
}

void XaibotStartup_RuntimeInitEnd(void)
{
   g_startup_state.runtime_initialized = 1;
   XaibotStartup_Log("runtime lazy init end");
   XaibotStartup_Log(g_startup_state.safe_mode ?
                     "entity scanner disabled by safe mode" :
                     "entity scanner controlled by feature gates");
}

void XaibotStartup_SetBotsAvailable(int available)
{
   g_startup_state.bots_available = available ? 1 : 0;
}

void XaibotStartup_RecordGuardedCall(const char *operation)
{
   (void)operation;
   ++g_startup_state.guarded_calls;
}

void XaibotStartup_RecordEntityScan(int performed)
{
   if (performed)
      ++g_startup_state.entity_scan_count;
   else
      ++g_startup_state.entity_scan_deferred_count;
}

void XaibotStartup_RecordFrame(double milliseconds)
{
   g_startup_state.last_frame_ms = milliseconds;
   if (milliseconds > g_startup_state.max_frame_ms)
      g_startup_state.max_frame_ms = milliseconds;
   ++g_startup_state.frame_count;
   if (milliseconds > 5.0)
      safevoid_snprintf(g_startup_state.last_slow_operation,
                        sizeof(g_startup_state.last_slow_operation),
                        "StartFrame %.2f ms", milliseconds);
}

void XaibotStartup_RecordFileQueue(unsigned long queued)
{
   g_startup_state.file_write_queue = queued;
}

int XaibotStartup_CanRunFrame(void)
{
   return g_startup_state.plugin_attached &&
          g_startup_state.config_loaded &&
          g_startup_state.map_active &&
          !g_startup_state.shutting_down;
}

int XaibotStartup_RuntimeReady(void)
{
   return XaibotStartup_CanRunFrame() &&
          g_startup_state.first_frame_seen &&
          g_startup_state.runtime_initialized;
}

int XaibotStartup_RiskyFeaturesAllowed(void)
{
   return XaibotStartup_RuntimeReady() &&
          !g_startup_state.safe_mode;
}

const xaibot_startup_state_t *XaibotStartup_State(void)
{
   return &g_startup_state;
}

const char *XaibotStartup_LogPath(void)
{
   return g_startup_log_path;
}
