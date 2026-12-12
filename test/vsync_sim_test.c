// v3.75 B3-06: native test of src\vsync_sim.h (which V-Sync state the frame-rate cap follows). test\build_vsync_test.cmd.
#include <stdio.h>
#include "../src/vsync_sim.h"
static int g_n, g_fail;
#define CHECK(c, m) (++g_n, (c) ? 0 : (++g_fail, printf("FAIL: %s\n", m)))
int main(void)
{
    CHECK(VsyncState(0, -1, VSD_ENABLED, 0) == 1 && VsyncState(0, -1, VSD_DISABLED, 1) == 0, "stock wrapper: dxcfg.ini enabled / disabled");
    CHECK(VsyncState(0, -1, VSD_APP, 1) == 1 && VsyncState(0, -1, VSD_APP, 0) == 0, "stock wrapper: application = full screen only");
    CHECK(VsyncState(1, 0, VSD_ENABLED, 0) == 0, "dgVoodoo, not forced: dxcfg.ini enabled is ignored (windowed: off)");
    CHECK(VsyncState(1, 0, VSD_DISABLED, 1) == 1, "dgVoodoo, not forced: dxcfg.ini disabled is ignored (exclusive: the game's own)");
    CHECK(VsyncState(1, 1, VSD_DISABLED, 0) == 1, "dgVoodoo ForceVerticalSync = true: on, whatever dxcfg.ini says");
    CHECK(VsyncState(1, -1, VSD_ENABLED, 1) == -1, "dgVoodoo with an unreadable conf: not known");
    printf("vsync_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
