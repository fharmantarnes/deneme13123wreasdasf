#include <string.h>

#include "xaibot_startup.h"
#include "test_common.h"

static int test_lifecycle_gate(void)
{
   const xaibot_startup_state_t *state;
   TEST("startup lifecycle blocks runtime until first active map frame");
   XaibotStartup_AttachBegin();
   ASSERT_INT(XaibotStartup_CanRunFrame(), 0);
   XaibotStartup_AttachEnd();
   XaibotStartup_ConfigLoadBegin();
   XaibotStartup_ConfigLoadEnd(1, 1, 1);
   XaibotStartup_MapActivateBegin();
   XaibotStartup_SetWaypointsLoaded(1);
   ASSERT_INT(XaibotStartup_CanRunFrame(), 0);
   XaibotStartup_MapActivateEnd();
   ASSERT_INT(XaibotStartup_CanRunFrame(), 1);
   ASSERT_INT(XaibotStartup_RuntimeReady(), 0);
   XaibotStartup_FirstFrame();
   XaibotStartup_RuntimeInitBegin();
   XaibotStartup_RuntimeInitEnd();
   ASSERT_INT(XaibotStartup_RuntimeReady(), 1);
   ASSERT_INT(XaibotStartup_RiskyFeaturesAllowed(), 0);
   state = XaibotStartup_State();
   ASSERT_INT(state->waypoints_loaded, 1);
   ASSERT_INT(state->safe_mode, 1);
   XaibotStartup_MapDeactivate();
   ASSERT_INT(XaibotStartup_CanRunFrame(), 0);
   PASS();
   return 0;
}

static int test_bounded_counters(void)
{
   const xaibot_startup_state_t *state;
   TEST("startup performance counters record bounded work");
   XaibotStartup_RecordEntityScan(1);
   XaibotStartup_RecordEntityScan(0);
   XaibotStartup_RecordGuardedCall("test-guard");
   XaibotStartup_RecordFrame(6.25);
   XaibotStartup_RecordFileQueue(3);
   state = XaibotStartup_State();
   ASSERT_INT(state->entity_scan_count, 1);
   ASSERT_INT(state->entity_scan_deferred_count, 1);
   ASSERT_INT(state->guarded_calls, 1);
   ASSERT_INT(state->file_write_queue, 3);
   ASSERT_TRUE(strstr(state->last_slow_operation, "StartFrame") != NULL);
   PASS();
   return 0;
}

int main(void)
{
   int fail = 0;
   fail |= test_lifecycle_gate();
   fail |= test_bounded_counters();
   return fail;
}
