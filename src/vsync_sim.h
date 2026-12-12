// v3.75 B3-06: which V-Sync state the frame-rate cap follows (test\vsync_sim_test.c). GOG's wrapper reads dxcfg.ini's
// [general] vsync; dgVoodoo2 ignores that file and reads its own dgVoodoo.conf [DirectX] ForceVerticalSync.
#ifndef VSYNC_SIM_H
#define VSYNC_SIM_H
enum { VSD_APP, VSD_ENABLED, VSD_DISABLED };  // dxcfg.ini vsync= application / enabled / disabled
// dgv: the dgVoodoo renderer is active (d3d9.dll and dgVoodoo.conf in the game folder); force: its ForceVerticalSync 1 / 0, -1 unknown
// (the conf cannot be read); dx: the dxcfg.ini value; exclusive: full screen exclusive (what "application" V-Syncs in).
// Returns 1 = V-Sync on, 0 = off, -1 = not known (the cap is not applied).
static int VsyncState(int dgv, int force, int dx, int exclusive)
{
    if (!dgv) return dx == VSD_ENABLED ? 1 : dx == VSD_DISABLED ? 0 : exclusive ? 1 : 0;  // the stock wrapper: dxcfg.ini
    if (force < 0) return -1;
    return force ? 1 : exclusive ? 1 : 0;  // not forced: the game's own present interval, which is what "application" assumes
}
#endif
