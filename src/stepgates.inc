// ================================================================ v3.96.0 GATES: the player's stick gates follow the rate
// The move amount (flags+0 = push x 30 / rate) is compared with fixed numbers: at 60 and more a full push (0.5 / 0.25 /
// 0.167) never passes the ready stance's 0.9 (no step with Lock-On Walk Off), at 180 not even the dodge's 0.2 (always a back
// step). These operands point at floats of this dll, the stock number x 30 / rate (the stock bits at 30 and at a rate
// outside the tables, where the table keeps the 30 Hz step too). A fifth compare, 0x531C86 (0.2), stays: it only guards two
// floor probes whose results the game drops.
// Playable Eileen points the same places at her own floats (FlagGates, also while Off) and takes only stock bytes: ours
// are written only when her dll is not in the process. That is certain here: dsound.dll is in sh4.exe's import table, so it
// was loaded, and its DllMain ran, before the exe's first instruction; TailInstall runs at the first frame end.
// Proof: test\stepgates_test.c, the emulator run in staging\v396in\scratch_GATES.
static const struct { DWORD va; BYTE orig[6]; int g; } kStepGates[] = {
    { 0x53462E, { 0xD8, 0x1D, 0x20, 0x75, 0x5B, 0x00 }, 0 },  // the ready-stance step
    { 0x53CA17, { 0xD8, 0x1D, 0x20, 0x75, 0x5B, 0x00 }, 0 },  // its step clip
    { 0x53D126, { 0xD8, 0x1D, 0x20, 0x75, 0x5B, 0x00 }, 0 },  // a held attack: the clip's speed back to 1 on a push
    { 0x537B87, { 0xD8, 0x1D, 0x60, 0x74, 0x5B, 0x00 }, 1 },  // the dodge's side by the stick
};
#define NSTEPGATES ((int)(sizeof kStepGates / sizeof kStepGates[0]))
static float g_stepGate[2] = { 0.9f, 0.2f };
static void StepGatesRate(int ri)  // ri as T60FinalRate; the rate changes at a frame end or a phase change, never inside a player update
{
    g_stepGate[0] = ri < 0 ? 0.9f : (float)T60fValue(0.9f, T60F_SCALE, ri);
    g_stepGate[1] = ri < 0 ? 0.2f : (float)T60fValue(0.2f, T60F_SCALE, ri);
}
static void StepGatesInstall(void)
{
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    int i;
    if (ds && HasExport(ds, "SH4PE_Patches")) {
        Log("true 60: the ready stance's stick gates are Playable Eileen's (her dll is loaded)");
        return;
    }
    for (i = 0; i < NSTEPGATES; ++i)
        if (memcmp((const void *)(ULONG_PTR)kStepGates[i].va, kStepGates[i].orig, 6)) {
            Log("true 60: %08lX (a stick gate) is not stock: none of the %d is used (no ready-stance step above 30 with Lock-On Walk Off)",
                kStepGates[i].va, NSTEPGATES);
            return;
        }
    for (i = 0; i < NSTEPGATES; ++i) {
        const DWORD to = (DWORD)(ULONG_PTR)&g_stepGate[kStepGates[i].g];
        if (!Poke(kStepGates[i].va + 2, &to, 4)) {
            const DWORD bad = kStepGates[i].va;
            while (i--) Poke(kStepGates[i].va + 2, kStepGates[i].orig + 2, 4);
            Log("true 60: %08lX could not be written: the stick gates are put back", bad);
            return;
        }
    }
    Log("true 60: %d/%d stick gates follow the rate (ready-stance step, dodge side)", NSTEPGATES, NSTEPGATES);
}
