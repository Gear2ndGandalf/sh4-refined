// playas_fakepe.c: v3.92 PASA: a stand-in dsound.dll for test\playas_host_test.c: the exports of Playable Eileen that Play As asks, by
// SPEC_PLAYAS_EILEEN.md. Built twice: with the two new exports, and with /DOLD without them. Nothing of the real mod is in it.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define EXP __declspec(dllexport)
typedef struct { DWORD magic, version, count; struct { DWORD va, len; } item[512]; } List;
EXP List SH4PE_Patches = { 0x45504853, 1, 0 };
// what the test sets and reads
typedef struct { int on, want, who, seq, taken, done, status, why, wantNew, gate, locked, noBank, varStatus, switches, gateWhy, inputs, exits, calls; const volatile LONG *busy; } Ctl;
EXP Ctl T_Ctl;
EXP int T_Var[2];  // v3.92 PASB: the outfit asked for, how often
EXP int __cdecl SH4PE_Enabled(void) { return T_Ctl.on; }
EXP int __cdecl SH4PE_GetVariantStatus(int *o) { int i; for (i = 0; i < 9; ++i) o[i] = 0; o[0] = T_Ctl.varStatus; o[6] = T_Var[0]; return T_Var[1]; }
EXP int __cdecl SH4PE_RequestVariant(int state, int outfit, int skin, int flags)  // v3.92 PASB: her outfit
{
    if (state != -1 || skin != -1 || flags || outfit < 0 || outfit > 2) return 0;
    T_Var[0] = outfit;
    return ++T_Var[1];
}
#ifndef OLD
EXP int __cdecl SH4PE_RequestEnabled(int want, int flags)
{
    ++T_Ctl.calls;
    if (want < 0 || want > 1 || flags) return 0;  // (Refined may never ask for a change of her ini)
    T_Ctl.wantNew = want;
    return ++T_Ctl.seq;
}
EXP int __cdecl SH4PE_GetEnabledStatus(int *o)
{
    if (!o || o[0] < 0x30) return 0;
    o[1] = 1, o[2] = T_Ctl.on, o[3] = T_Ctl.want, o[4] = T_Ctl.who, o[5] = T_Ctl.taken, o[6] = T_Ctl.done, o[7] = T_Ctl.status, o[8] = T_Ctl.why, o[9] = 1, o[10] = T_Ctl.gate, o[11] = 0;
    return 1;
}
#endif
EXP void __cdecl T_Tick(void)  // one tick of hers: the request is taken up, the switch made when nothing is against it
{
    Ctl *c = &T_Ctl;
    if (c->taken != c->seq) c->taken = c->seq, c->want = c->wantNew, c->who = 3;
    if (c->on == c->want) { c->status = c->why = 0, c->done = c->taken; return; }
    if (c->noBank) { c->status = -1, c->why = 11; return; }
    if (c->locked) { c->status = 2, c->why = 12; return; }
    if (c->busy && *c->busy) { c->status = 2, c->why = 10; return; }
    if (!c->gate) { c->status = 2, c->why = c->gateWhy ? c->gateWhy : 3; return; }
    c->on = c->want, c->status = c->why = 0, c->done = c->taken, ++c->switches;
}
EXP DWORD __cdecl T_Input(void) { ++T_Ctl.inputs; return ((DWORD(__cdecl *)(void))0x52F260)(); }  // her place at 0x534B2E: calls the game's, then her frame work
EXP void __cdecl T_Exit(void) { ++T_Ctl.exits; ((void(__cdecl *)(void))0x4F06D0)(); }               // at 0x4F0CD3
EXP void __cdecl T_Any(void) {}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, void *p) { (void)h, (void)r, (void)p; return TRUE; }
