// playas.inc: v3.92 PASA: Play As, the host half. Contract for the page: playas_fwd.h; pure half: playas_sim.h; tests: test\playas_sim_test.c,
// test\playas_host_test.c. Included after menucheat_a.inc (McInGame, the cheats' values), before menurows.inc.
//
// SH4Refined\playas.dat (made by the Decompile session, interface 1) is one piece of finished machine code. It is read once at the start; a
// missing or wrong file = one line in the log, no tab, nothing else. The block never writes code: every place it needs is borrowed here.
//   * Borrowing: all places of group 0, of the being's own groups and 0x4F0CD3, or none. A place must hold the game's bytes or a call / jump of
//     Playable Eileen that her list names and kPaHers allows; what was found is kept and put back, last one first.
//   * Hooks are written only in PaTick (QsTick, the top of the main loop: no code of a room runs), never while the block may still be entered
//     (its own PlayIdle, no task of the game with an update inside the block; after 60 s, or 10 s after a fault, all the same: at that place in the
//     main loop no code of the block runs, and its memory stays).
//   * 0x4F0CD3 (the room's "does he leave the room") = PaRoomStep: what was found there, then PlayFrame inside a fault guard.
//   * The being's own code runs in the game's enemy update (task +0x404), not in PlayFrame. Refined holds that loop already (0x553877, TaskRun):
//     while a being is played every update goes through PaRunTask. It takes a fault when the update that ran is the block's own (then everything
//     under it was called by the block), or, in another task, when the faulting instruction lies inside the block. Any other fault goes on as if no
//     guard stood there. The rest of that one update is left out, the frame goes on, nothing of the block's own update or PlayFrame runs again,
//     and PlayAbort(3) is called at the next safe point: PaRoomStep or PaTick, whichever comes first. Then Play As is off for the session.
//     Not guarded: a block function the game calls outside the task loop, and a game function that faults below a hook inside another task.
//   * PlayAbort is called again while it faults (it goes on behind the failed step), PA_ABORT_CALLS times at most, then Play As is off for
//     the session. What a failed step left undone PaByHand does, as far as Refined knows it.
//   * The block's memory is never freed: a task may still end through it long after.
//   * Playable Eileen: she must be Off. New exports of hers (SH4PE_RequestEnabled / GetEnabledStatus) let Refined ask her; without them the rows
//     are grey. SH4R_PlayAs.busy tells her to hold still.
//   * 0x534B2E (the player's input) = PaInput: everything of hers hangs on her function there, so whoever stood there is called exactly once in
//     every call: by the block through its pointer (PaChain), or by PaInput when the block did not (a fault, or it never asked).
//   * v3.92 MAKE: a being made for the player (PaCreate, by the game's 0x45C280). Its end function is always the block's SpawnGone, so it leaves no
//     record; by that function in its actor record it is known for as long as it lives (PaIsMade). Files are read at one moment only: PaRoomLoad, before
//     a new room's script. So a being whose files are not here comes behind the next door (g_paNext), and one that goes through a door waits there for
//     its files. What cannot be made is given back whole and stays wished for (PaArm): so saves open and Eileen comes back meanwhile.
//     The places of groups 30 to 33 stay for as long as a body that was made with them lies in the room (PaPlacesOut), without busy: saves are open then.
//   * busy goes to 0 in PaFree alone, the last thing on every way out; left at 1 it would block her own switch for the whole session.
#include "playas_sim.h"

// ---------------------------------------------------------------- the export Playable Eileen reads (winmm.def, SH4R_PlayAs, data)
typedef struct { DWORD magic, version, size; volatile LONG busy, kind; LONG spare[3]; } PaExport;
typedef char PaExportFit[sizeof(PaExport) == 0x20 ? 1 : -1];
PaExport SH4R_PlayAs = { 0x50524853 /* 'SHRP' */, 1, sizeof(PaExport), 0, 0, { 0, 0, 0 } };

// ---------------------------------------------------------------- the nine places of hers (SPEC_PLAYAS_EILEEN.md section 5): one line each, `open` = 0 takes it back
static struct { DWORD va; int open; } g_paHers[] = {
    { 0x534B2E, 1 },  // her frame work: stays in the chain
    { 0x4F0CD3, 1 },  // [VanillaCurse]: stays in the chain
    { 0x53ED20, 1 }, { 0x56C9B0, 1 }, { 0x4F079D, 1 }, { 0x52C466, 1 }, { 0x542474, 1 }, { 0x4DEA93, 1 }, { 0x4DF398, 1 },
};
#define PA_HERS_N ((int)(sizeof g_paHers / sizeof g_paHers[0]))

// ---------------------------------------------------------------- the state struct `play`: offsets, and what Refined takes a value for
// as the notes of the Decompile session's first build have them (SH4Decomp\cheat_table\playas\NOTES.md, 0x120 bytes)
enum { PF_MODE = 0, PF_TASK = 4, PF_WORK = 8, PF_WORLD = 0xC, PF_ROOM = 0x10, PF_STOP = 0x14, PF_WHY = 0x18, PF_REFUSED = 0x1C, PF_KIND = 0x20, PF_LOOK = 0x24, PF_MADE = 0x2C, PF_ALLOW = 0x30, PF_FAILED = 0x3C, PF_PEND = 0x40,
       PF_MAKE = 0x4C, PF_GONE = 0x50, PF_NODOORS = 0x54, PF_AIM = 0x58, PF_STRENGTH = 0x5C, PF_ALONE = 0x60, PF_HURTHER = 0x64, PF_MSG = 0x70, PF_HEALTH = 0x74, PF_TAKEN = 0x7C, PF_HELD = 0x84, PF_BITS = 0xA0, PF_OVER = 0xA8 };
#define PA_I(o) (*(volatile int *)(g_paState + (o)))
#define PA_F(o) (*(volatile float *)(g_paState + (o)))
#define PA_G(a) (*(volatile int *)(ULONG_PTR)(a))

typedef struct { DWORD va, chain; int len, how, in, group, make, keep, stuck; BYTE stock[8], found[8], ours[8]; } PaSite;
typedef struct { BYTE *task; unsigned id; int type, kindIndex, look; float dist; } PaBody;
enum { PAS_OFF, PAS_HER, PAS_PLAY, PAS_STOP, PAS_COOL };  // Henry | she was asked to go | a being | it was asked to end | it has ended, the places come out
#define PA_SITES 64
#define PA_BODIES 64
#define PA_QUEUE_MS 5000u
#define PA_STOP_MS 2000u
#define PA_COOL_MS 60000u  // the longest a give-back may take

static volatile int g_paShut;                // no save now: from the moment a being is taken until PaFree. (busy, for Playable Eileen, can last longer: PaFree)
static int g_paOn, g_paDead, g_paSt, g_paInside, g_paFaults;
static volatile int g_paSick;                // a fault of the block was caught in the enemy update: given back at the next safe point
static PaFile g_paFile;
static BYTE *g_paMem, *g_paState;  // the block; its struct
static PaSite g_paSite[PA_SITES];
static int g_paSites;
static PaBody g_paBody[PA_BODIES], g_paWish, g_paNow;
static int g_paBodies, g_paWishOn;
static DWORD g_paWishT, g_paStopT, g_paCoolT, g_paTaskFn, g_paCode;
static const void *g_paAt;
static int g_paAim, g_paStayHenry, g_paGhostSaid;
static float g_paV[PAV_N] = { 3.0f, 1.0f, 0.0f };
static int g_paOwed, g_paReq, g_paRet, g_paLater, g_paLaterKey;  // she was switched off for a being | her request's number | she is on her way back | to be asked again in another room
static DWORD g_paReqT;
static volatile int g_paNoDoors;             // play +0x54 points here: 1 = the room's exits are not looked at
static DWORD g_paRoomFound = 0x4F06D0;       // what stood at 0x4F0CD3
static DWORD g_paInputFound = 0x52F260;      // what stood at 0x534B2E
static DWORD g_paRide;                       // the block's function for it
static DWORD g_paChainRet;                   // what it returned in this call
static int g_paChainN, g_paInChain, g_paRideBad, g_paCancel;
static DWORD g_paFitT;                       // the notice "one moment" was last shown
// v3.92 MAKE
static int g_paMadeOn;                       // the being that is played is one made for the player
static PaBody g_paNext;                      // the one that is wished for and cannot be here yet
static int g_paNextOn, g_paNextNow, g_paNextReady, g_paFromNext, g_paTold;  // now = as soon as the scene is over; ready = its files came with this room; told = the notice was shown
static float g_paNextHp, g_paHp;             // its health in percent, 0 = full
static int g_paLoadN, g_paWishLoad, g_paFilesOk;           // room loads; the files of the wanted being are in this room
static const char *g_paLate;                 // a notice for the first moment of play
static int g_paMiss;                         // v3.104.0 PLAYASFIX (F3): the rooms the wished being could not come into, one after the other
static PaPair g_paPair;                      // v3.104.0 PLAYASFIX (F8)
static DWORD g_paBornT, g_paWaitMs, g_paStepT;
static volatile LONG g_paQLog;
#define PA_LOG(...) do { if (LogQuota(&g_paQLog, 200)) Log(__VA_ARGS__); } while (0)

static const char kPaSave[] = "No saving until you are yourself again.", kPaStop[] = "Stopped after an error.", kPaMoment[] = "One moment.",
                  kPaNow[] = "Not right now.", kPaHerBusy[] = "Eileen is busy, try again.", kPaHerLocked[] = "Eileen cannot change in this room.",
                  kPaHerNo[] = "Eileen cannot be switched now.", kPaBackNote[] = "You are Henry again.",
                  kPaDoor[] = "It comes behind the next door.", kPaNotHere[] = "Not here. It comes behind the next door.", kPaWorld[] = "It cannot be in this world.",
                  kPaNever[] = "It cannot come. Choose another one.",  // v3.104.0 PLAYASFIX (F3)
                  kPaNotYet[] = "Not yet. Wait, or go nearer to it.", kPaNotIt[] = "This one cannot be you.";  // (F9)

static int PaNote(EXCEPTION_POINTERS *e)
{
    g_paCode = e->ExceptionRecord->ExceptionCode, g_paAt = e->ExceptionRecord->ExceptionAddress;
    return EXCEPTION_EXECUTE_HANDLER;
}
// whole = everything that ran was the block's; else only a fault at an address inside the block is ours. Never a full stack
static int PaBlockFault(EXCEPTION_POINTERS *e, int whole);
static void PaFpu(WORD cw)  // after a fault: numbers may be left on the FPU's stack
{
    __asm fninit
    __asm fldcw cw
    __asm cld
}
static WORD PaFpuNow(void)
{
    WORD cw;
    __asm fnstcw cw
    return cw;
}
static int PaInBlock(DWORD a) { return g_paMem && a - (DWORD)(ULONG_PTR)g_paMem < g_paFile.mem; }

// ---------------------------------------------------------------- what needs facts of the real block: this one function refuses it, politely
static const char *PaNotYet(int what)
{
    // PAX_BUTTONS: gPadButtons from the player's bindings (14 rows of 4: pad, key, mouse, 0). (v3.92 MAKE: beings are made, the attacks have their names)
    return what == PAX_BUTTONS ? "Its buttons cannot be changed yet." : NULL;
}
static int __cdecl PaMakeNotYet(void) { return 0; }  // play +0x4C / +0x50 of a being of the room: "not now"; both are cdecl, so it may stand for either
static void PaButtons(void)
{
    if (PaNotYet(PAX_BUTTONS)) return;  // the block keeps the buttons it was built with
}

// ---------------------------------------------------------------- Playable Eileen
typedef struct { DWORD size, version; int enabled, want, who, taken, done, status, why, ini, now, spare; } PaHerStatus;  // SH4PE_EnabledStatus, 0x30 bytes
typedef int(__cdecl *PaFn0)(void);
typedef int(__cdecl *PaFnReq)(int, int);
typedef int(__cdecl *PaFnStat)(void *);
static HMODULE PaPe(void)
{
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    return ds && HasExport(ds, "SH4PE_Patches") ? ds : NULL;
}
static void PaHerRead(PaHer *h)
{
    const HMODULE ds = PaPe();
    PaFn0 on;
    PaFnStat st, var;
    int v[9] = { 0 };
    memset(h, 0, sizeof *h);
    if (!ds) return;
    h->pe = 1;
    __try {
        on = (PaFn0)(void *)GetProcAddress(ds, "SH4PE_Enabled");
        st = (PaFnStat)(void *)GetProcAddress(ds, "SH4PE_GetEnabledStatus");
        var = (PaFnStat)(void *)GetProcAddress(ds, "SH4PE_GetVariantStatus");
        h->on = !on || on() != 0;  // (a version without the question has no Off)
        if (var) var(v), h->changing = v[0] == 1 || v[0] == 2;
        if (st && GetProcAddress(ds, "SH4PE_RequestEnabled")) {
            PaHerStatus s;
            memset(&s, 0, sizeof s);
            s.size = sizeof s;
            if (st(&s) == 1 && s.version >= 1)
                h->api = 1, h->on = s.enabled != 0, h->want = s.want, h->who = s.who, h->taken = s.taken, h->status = s.status, h->why = s.why;
        }
    } __except (PaNote(GetExceptionInformation())) {
        memset(h, 0, sizeof *h);
        h->pe = h->on = 1;  // nothing is taken while she cannot be asked
    }
}
static int PaHerAsk(int want)  // for this session only (flags 0); the request's number, <= 0 = refused
{
    const HMODULE ds = PaPe();
    int r = 0;
    __try {
        const PaFnReq f = ds ? (PaFnReq)(void *)GetProcAddress(ds, "SH4PE_RequestEnabled") : NULL;
        if (f) r = f(want, 0);
    } __except (PaNote(GetExceptionInformation())) {
        r = 0;
    }
    PA_LOG("play as: Playable Eileen asked to be %s for this session: request %d", want ? "On" : "Off", r);
    return r;
}
static int PaListed(DWORD va, int len, const CamPeList *L)
{
    DWORD i, n = L && L->magic == 0x45504853 ? L->count : 0;
    if (n > 512) n = 512;
    for (i = 0; i < n; ++i)
        if (PaMeets(va, (unsigned)len, L->item[i].va, L->item[i].len)) return 1;
    return 0;
}
static int PaPlace(const PaSite *s)  // PAP_*: who holds this place now
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)s->va;
    const HMODULE ds = PaPe();
    int branch = 0, listed = 0, known = 0, open = 0, i;
    DWORD k;
    for (k = 0; k < SH4WM_Patches.count; ++k)  // Refined's own: a place another module of ours writes, whatever stands there now
        if (PaMeets(s->va, (unsigned)s->len, SH4WM_Patches.item[k].va, SH4WM_Patches.item[k].len) &&
            !(SH4WM_Patches.item[k].va == s->va && SH4WM_Patches.item[k].len == (DWORD)s->len)) return PAP_FOREIGN;  // (the very same range: ours, from the last time)
    if (ds) {
        listed = PaListed(s->va, s->len, (const CamPeList *)GetProcAddress(ds, "SH4PE_Patches"));
        if (s->how != PAH_DATA && (p[0] == 0xE8 || (p[0] == 0xE9 && !s->chain && s->va != PA_ROOM_SITE))) {  // (a chained place must be a call: it is called on)
            DWORD lo = 0, hi = 0, to = s->va + 5 + *(const DWORD *)(p + 1);
            CamModRange(ds, &lo, &hi);
            branch = to >= lo && to < hi;
        }
    }
    for (i = 0; i < PA_HERS_N; ++i)
        if (g_paHers[i].va == s->va) known = 1, open = g_paHers[i].open;
    return PaPlaceOf(!memcmp(p, s->stock, (size_t)s->len), branch, listed, ds != NULL, known, open);
}

// ---------------------------------------------------------------- the places: all or none
static void PaSiteFill(PaSite *s, const PaHook *h)
{
    const DWORD to = (DWORD)(ULONG_PTR)g_paMem + h->target;
    memset(s, 0, sizeof *s);
    s->va = h->site, s->len = h->len, s->how = h->how, s->chain = h->chain, s->group = h->group;
    memcpy(s->stock, h->stock, 8);
    memset(s->ours, 0x90, 8);
    if (h->how == PAH_DATA) memcpy(s->ours, &to, 4);
    else {
        const DWORD rel = to - (h->site + 5);
        s->ours[0] = h->how == PAH_CALL ? 0xE8 : 0xE9;
        memcpy(s->ours + 1, &rel, 4);
    }
}
static void __cdecl PaRoomStep(void);
static volatile LONG g_paStepN;  // v3.104.0 PLAYASFIX (7.4): frames of a room so far (PaRoomStep)
static DWORD __cdecl PaInput(void);
static DWORD __cdecl PaChain(void);
static int PaJumpsTo(DWORD va, const void *fn) { return *(const BYTE *)(ULONG_PTR)va == 0xE9 && va + 5 + *(const DWORD *)(ULONG_PTR)(va + 1) == (DWORD)(ULONG_PTR)fn; }
static int PaAndrewOurs(void) { return PaJumpsTo(RM_AN_CREATE, (const void *)RmAndCreate) && PaJumpsTo(RM_AN_UPDATE, (const void *)RmAndUpdate); }  // rzmon.inc RmAndInstall
#define PA_CEIL_SITE 0x4941E0u  // v3.104.0 PLAYASFIX (7.5): GumHeadMoveAboveTarget's call of EnemyIsOffScreenAt
static int __cdecl PaCeilSeen(void *task, void *at)  // the game lets a Gum Head up only where the picture does not show it; the player's own one may be seen
{
    const int r = ((int(__cdecl *)(void *, void *))0x45D6C0)(task, at);
    return r || (g_paSt == PAS_PLAY && g_paState && task && task == *(void *volatile *)(g_paState + PF_TASK));
}
static int PaHeldSite(DWORD va) { int i; for (i = 0; i < g_paSites; ++i) if (g_paSite[i].in && g_paSite[i].va == va) return 1; return 0; }  // still ours for a body that lies here
static int PaPlan(const PaKind *k, int made, PaSite *s)  // the places this being needs; 0 = too many
{
    const DWORD rel = (DWORD)(ULONG_PTR)PaRoomStep - (PA_ROOM_SITE + 5);
    static const BYTE kRoom[5] = { 0xE8, 0xF8, 0xF9, 0xFF, 0xFF };  // call 4F06D0
    const int andrew = k->kind == 14 && PaAndrewOurs();
    unsigned i;
    int n = 0, use;
    PaHook h;
    for (i = 0; i < g_paFile.hookN; ++i) {
        PaHookAt(&g_paFile, i, &h);
        if ((use = PaSiteUse(k, h.group, h.site, made, andrew)) == 0) continue;
        if (n >= PA_SITES - 2) return 0;
        PaSiteFill(&s[n], &h), s[n].make = use == 2;
        if (h.site == PA_INPUT_SITE) {  // through PaInput
            const DWORD in = (DWORD)(ULONG_PTR)PaInput - (PA_INPUT_SITE + 5);
            memcpy(s[n].ours + 1, &in, 4);
            g_paRide = (DWORD)(ULONG_PTR)g_paMem + h.target;
        }
        ++n;
    }
    memset(&s[n], 0, sizeof s[n]);
    s[n].va = PA_ROOM_SITE, s[n].len = 5;
    memcpy(s[n].stock, kRoom, 5);
    s[n].ours[0] = 0xE8, memcpy(s[n].ours + 1, &rel, 4);
    if (k->kind == 7) {  // v3.104.0 PLAYASFIX (7.5)
        static const BYTE kCeil[5] = { 0xE8, 0xDB, 0x94, 0xFC, 0xFF };  // call 45D6C0
        const DWORD up = (DWORD)(ULONG_PTR)PaCeilSeen - (PA_CEIL_SITE + 5);
        memset(&s[++n], 0, sizeof s[n]);
        s[n].va = PA_CEIL_SITE, s[n].len = 5;
        memcpy(s[n].stock, kCeil, 5);
        s[n].ours[0] = 0xE8, memcpy(s[n].ours + 1, &up, 4);
    }
    return n + 1;
}
static const char *PaPlacesWhyM(int kindIndex, int made, int fresh)  // NULL = every place may be borrowed
{
    static struct { DWORD t; int said; const char *why; } s_m[2][PA_KIND_MAX], *s_c;
    static PaSite s_s[PA_SITES];
    const DWORD now = GetTickCount();
    PaKind k;
    int i, n;
    s_c = s_m[made != 0];
    if (!fresh && s_c[kindIndex].t && now - s_c[kindIndex].t < 500) return s_c[kindIndex].why;  // (the page asks for every row of every picture)
    s_c[kindIndex].t = now | 1, s_c[kindIndex].why = NULL;
    PaKindRead(&g_paFile, (unsigned)kindIndex, &k);
    n = PaPlan(&k, made, s_s);
    if (!n) return s_c[kindIndex].why = kPaNow;
    for (i = 0; i < n; ++i) {
        const int who = PaPlace(&s_s[i]);
        const BYTE *p = (const BYTE *)(ULONG_PTR)s_s[i].va;
        if (who == PAP_STOCK || who == PAP_HERS || PaHeldSite(s_s[i].va)) continue;
        s_c[kindIndex].why = who == PAP_SHUT ? "Playable Eileen uses these places." : "Another mod uses these places.";
        if (!s_c[kindIndex].said++)
            PA_LOG("play as: %s cannot be played now: %08lX (%02X %02X %02X %02X %02X) %s: nothing written", PaLookText(&g_paFile, &k, PaLookFirst(&g_paFile, &k)), s_s[i].va, p[0], p[1], p[2], p[3],
                p[4], who == PAP_SHUT ? "is Playable Eileen's and not lent" : "is neither the game's code nor a listed hook of hers");
        break;
    }
    return s_c[kindIndex].why;
}
static const char *PaPlacesWhy(int kindIndex, int fresh) { return PaPlacesWhyM(kindIndex, 0, fresh); }
#ifndef PA_PUT_FAILS  // (the test has its own)
#define PA_PUT_FAILS(va) 0
#endif
static int PaPut(DWORD va, const BYTE *b, int len)
{
    return !PA_PUT_FAILS(va) && Poke(va, b, len) && !memcmp((const void *)(ULONG_PTR)va, b, (size_t)len);
}
static int PaBodyNeeds(int group)  // v3.92 MAKE: a being made with this group's help is in the room, played or not
{
    int i;
    PaKind k;
    for (i = 0; i < g_tpN; ++i) {
        const BYTE *const t = TaskSlotAt(i), *w;
        unsigned j;
        if (!PaIsMade(t)) continue;
        if (!McPtr(w = *(const BYTE *const *)(t + 0x408))) return 1;  // (nobody can say what it is: kept until its task is gone)
        for (j = 0; j < g_paFile.kindN; ++j)
            if (PaKindRead(&g_paFile, j, &k), k.kind == *(const int *)(w + 0x20) && PaMakeGroup(&k, group)) return 1;
    }
    return 0;
}
static void PaPlacesOut(int all)  // last one first, exactly what was found; then every place is compared: nobody else would notice one that is wrong
{                                 // all = 0: what a body in the room was made with stays (v3.92 MAKE)
    int i, n = 0, lost = 0;
    DWORD at = 0;
    for (i = g_paSites; i-- > 0;) {
        PaSite *s = &g_paSite[i];
        s->keep = !all && s->in && s->make && PaBodyNeeds(s->group);
        if (!s->in || s->keep) continue;
        s->in = 0;
        if (!memcmp((const void *)(ULONG_PTR)s->va, s->ours, (size_t)s->len) && !PaPut(s->va, s->found, s->len) && !memcmp((const void *)(ULONG_PTR)s->va, s->ours, (size_t)s->len)) {
            if (!s->stuck++) LogAnomaly("play as", "%08lX could not be given back: tried again in every tick; Play As is off for the session", s->va);
            s->in = 1, g_paDead = 1;  // v3.92 MAKE (F2): it stays in the list; the block hands on whoever comes there
        }
        // (else somebody wrote over it: theirs stays; the block stays in memory, so an old way into it is harmless)
    }
    for (i = 0; i < g_paSites; ++i)
        if (!g_paSite[i].keep && !g_paSite[i].in && memcmp((const void *)(ULONG_PTR)g_paSite[i].va, g_paSite[i].found, (size_t)g_paSite[i].len) && !lost++) at = g_paSite[i].va;
    if (lost) {
        g_paDead = 1;
        LogAnomaly("play as", "%d of %d borrowed places (the first %08lX) do not hold what was found there: Play As is off for the session", lost, g_paSites, at);
    }
    for (i = 0; i < g_paSites; ++i)
        if (g_paSite[i].in) g_paSite[n++] = g_paSite[i];
    if (!lost && n != g_paSites) LogV("play as: every borrowed place holds again what was found there%s", n ? ", but for those a body in this room still needs or that could not be written" : "");
    g_paSites = g_paHeld = n;
}
static int PaHersStuck(void)  // one of Playable Eileen's places could not be given back yet
{
    int i;
    for (i = 0; i < g_paSites; ++i) if (g_paSite[i].in && g_paSite[i].stuck && memcmp(g_paSite[i].found, g_paSite[i].stock, (size_t)g_paSite[i].len)) return 1;
    return 0;
}
static void PaPlacesBack(void) { PaPlacesOut(1); }
static int PaPlacesTake(const PaKind *k, int made)  // what a body in the room still holds stays as it is, the rest is added behind it
{
    static PaSite plan[PA_SITES];
    const int base = g_paSites, n = PaPlan(k, made, plan);
    int i, add = base;
    if (!n) return 0;
    for (i = 0; i < n; ++i) {
        const int who = PaHeldSite(plan[i].va) ? -1 : PaPlace(&plan[i]);
        if (who < 0) continue;
        if ((who != PAP_STOCK && who != PAP_HERS) || add >= PA_SITES) return 0;
        memcpy(plan[i].found, (const void *)(ULONG_PTR)plan[i].va, (size_t)plan[i].len);
        g_paSite[add++] = plan[i];
    }
    for (i = base; i < add; ++i) {  // whom the two chained places call on, before anything leads there
        PaSite *s = &g_paSite[i];
        const DWORD to = s->va + 5 + *(const DWORD *)(s->found + 1);
        if (s->va == PA_ROOM_SITE) g_paRoomFound = to;
        else if (s->chain) {
            const DWORD chain = (DWORD)(ULONG_PTR)PaChain;
            g_paInputFound = to;
            memcpy(g_paMem + s->chain, &chain, 4);
        }
    }
    g_paSites = add;
    for (i = base; i < add; ++i) {
        g_paSite[i].in = 1;
        if (!PaPut(g_paSite[i].va, g_paSite[i].ours, g_paSite[i].len)) {
            LogAnomaly("play as", "%08lX could not be written: every place is put back", g_paSite[i].va);
            PaPlacesOut(0);
            return 0;
        }
    }
    return 1;
}

// ---------------------------------------------------------------- v3.92 MAKE: making a being and ending it
static int PaLoading(void);
static void PaFaulted(const char *where);
#ifndef PA_FILES_HERE  // (the test has files of its own)
#define PA_FILES_HERE PaKeysHere
#define PA_FILES_LOAD PaKeysLoad
#define PA_FILES_KNOWN(kind, look) (PaKeys(kind, look, NULL) > 0)
#define PA_FILES_CAN (g_enmLoadFiles && g_enmFileFns)
#endif
// v3.104.0 PLAYASFIX (F3): the files a being is made of. EnmTypeKeys knows only the looks the game has health for; the other three are asked from the
// game's getters all the same. A mushroom is made with the set of its own look (SpawnStool tells the game another room meanwhile: 66 = Toadstool, 67 =
// Whitestool) and moves with the set of the room it is in: both. Every other being goes the old way (Jasper with his flames).
static int PaOddLook(int kind, int look) { return kind == 2 || (kind > 0 && kind <= 0x12 && look >= *(const int *)(ULONG_PTR)(0x5B8BA0 + 4 * kind)); }
static int PaKeys(int kind, int look, unsigned *keys)  // whole files; 0 = the game knows no such model
{
    unsigned own[ENM_TYPE_KEYS];
    int n;
    if (!keys) keys = own;
    n = EnmTypeKeysAny(kind, look, keys, ENM_TYPE_KEYS);
    return n && kind == 2 ? EnmKeyAdd(keys, n, ENM_TYPE_KEYS, look ? 0xF000F067u : 0xF000F066u) : n;
}
static int PaKeysHere(int kind, int look)
{
    unsigned keys[ENM_TYPE_KEYS];
    int i, n;
    if (!PaOddLook(kind, look)) return EnmLoadedHere(kind, look);
    n = PaKeys(kind, look, keys);
    for (i = 0; i < n; ++i)
        if (!EnmResident(keys[i])) return 0;
    return n > 0;
}
static int PaKeysLoad(int kind, int look, int *kb)
{
    unsigned keys[ENM_TYPE_KEYS];
    int n;
    if (!PaOddLook(kind, look)) return EnmEnsureFiles(kind, look, kb);
    *kb = 0;
    if ((n = PaKeys(kind, look, keys)) == 0) return g_enmFilesWhy = "the game knows no such model", 0;
    return EnmEnsureFileKeys(keys, n, kb);
}
#define PA_GONE_STEP 0x52B020u  // the game's ActorDestroy: as a task's update it ends the task in the next frame
#define PA_ROW(kind) ((const DWORD *)(ULONG_PTR)(0x615348 + 16 * (kind)))  // update, create, destroy, draw
static int PaMadeWish(const PaBody *b) { return !b->task && b->type > 0 && b->type < 20; }
static int PaSaveLoad(void) { return PA_G(0xFD5A74) || g_qsLoading; }           // the world is made anew from a save
static int PaCarries(void) { return g_paMadeOn && g_paSt == PAS_PLAY && !g_paSick && !g_paDead && EnmRoomHookIn(); }  // it goes through doors
static int PaFilesHere(int kindIndex, int look, int fresh)  // kept for one room load: the page asks for every line of every picture
{
    static signed char s_ok[PA_KIND_MAX][PA_LOOK_MAX];
    static int s_key[3] = { -1, -1, -1 };
    const int key[3] = { g_paLoadN, g_enmExtraN, PA_G(0xFD5A90) << 16 | (PA_G(0xFD5A94) & 0xFFFF) };
    PaKind k;
    if (memcmp(key, s_key, sizeof key)) memcpy(s_key, key, sizeof key), memset(s_ok, -1, sizeof s_ok);
    if (fresh || s_ok[kindIndex][look] < 0) PaKindRead(&g_paFile, (unsigned)kindIndex, &k), s_ok[kindIndex][look] = (signed char)(PA_FILES_HERE(k.kind, look) != 0);
    return s_ok[kindIndex][look];
}
static const char *PaLimitWhy(const PaKind *k)  // NULL = there is room for one more
{
    if (PA_G(0xFCEFC8) >= PA_FOES) return "Too many enemies are here.";
    return PaBonesOk(PA_G(0xED73E4), PA_G(0xED73EC), k->bones) ? NULL : "There is no room for one more here.";
}
static const char *PaMakeWhy(int kindIndex, int look, int fresh)  // NULL = it can be made here and now, kPaDoor = behind the next door
{
    PaKind k;
    PaKindRead(&g_paFile, (unsigned)kindIndex, &k);
    if (!PaWorldOk(&k, PA_G(0xFD5A90))) return kPaWorld;
    if (!PA_FILES_KNOWN(k.kind, look)) return "This game has no files for it.";  // v3.104.0 PLAYASFIX (F3): no door would help
    if (PaFilesHere(kindIndex, look, fresh)) return PaLimitWhy(&k);
    return EnmRoomHookIn() && PA_FILES_CAN ? kPaDoor : "It cannot be brought into this room.";
}
static void PaGo(BYTE *t)  // ended as the game ends its own, in the next step of the task loop
{
    __try {
        if (TaskSlotOk(t) && PaIsMade(t) && *(DWORD *)(t + 0x404) != PA_GONE_STEP) ((void(__cdecl *)(void *))0x462510)(t);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void __cdecl PaDestroy(void *task) { PaGo((BYTE *)task); }  // play +0x50: only what Play As made, whatever stands in that slot by now
static void PaSweep(void)  // nobody is played any more: what was made and still lives goes; what lies defeated stays, with an update of the game's own
{
    int i;
    for (i = 0; i < g_tpN; ++i) {
        BYTE *const t = TaskSlotAt(i);
        __try {
            BYTE *w, *mv;
            const float *hp;
            if (!PaIsMade(t) || *(DWORD *)(t + 0x404) == PA_GONE_STEP) continue;
            w = *(BYTE **)(t + 0x408), hp = McPtr(w) ? *(const float **)(w + 0x34) : NULL;
            if (!McPtr(hp) || hp[0] > 0.0f || *(int *)(w + 0x20) < 1 || *(int *)(w + 0x20) > 19) { PaGo(t); continue; }
            if (!PaInBlock(*(DWORD *)(t + 0x404))) continue;
            *(DWORD *)(t + 0x404) = PA_ROW(*(int *)(w + 0x20))[0];
            if (McPtr(mv = *(BYTE **)(w + 0x38))) *(int *)(mv + 0x98) = 0;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    g_paBorn = NULL;
}
static void PaHalfGone(const BYTE *before)  // a fault while it was made: its task ends as one whose making the game itself breaks off (0x45CD50)
{
    int i;
    for (i = 0; i < g_tpN; ++i) {
        BYTE *const t = TaskSlotAt(i);
        if (before[i] || !PaIsMade(t)) continue;
        __try {
            ((void(__cdecl *)(void *))0x45CD50)(t);
        } __except (EXCEPTION_EXECUTE_HANDLER) {  // not even that: without an end function of its own
            *(DWORD *)(*(BYTE **)(t + 0x41C) + 0x1C) = 0, *(DWORD *)(t + 0x404) = PA_GONE_STEP;
        }
    }
}
static int PaIdLives(unsigned id)  // a task of the game carries it (one that is just ending does not count)
{
    int i;
    for (i = 0; i < g_tpN; ++i) {
        const BYTE *const t = TaskSlotAt(i);
        const DWORD fn = *(const DWORD *)(t + 0x404);
        if (fn && fn != PA_GONE_STEP && McPtr(*(const BYTE *const *)(t + 0x41C)) && PaRecId(t) == id) return 1;
    }
    return 0;
}
#define PA_W_TYPE 0x24   // the work of a being: its kind's own block | its ghost's
#define PA_W_GHOST 0x28
#define PA_CYNTHIA_VA 0x13D80C7u  // story flag 0x13E, bit 0x40 (kKeep[0])
static BYTE *PaMake(const PaKind *k, int look, const float *at, float yaw)  // NULL = not now; then nobody and no record is left behind
{
    static const DWORD kKeep[] = { 0x13D80C7, 0x13D80E7, 0x13D80FA, 0x13D8143, RM_AN_2E4_VA, RM_AN_665_VA };  // story bytes some kinds write while they are made
    static BYTE before[TP_MAX_N], rec[64];
    __declspec(align(16)) float pos[4];
    const DWORD *const row = PA_ROW(k->kind);
    const int entry = PaMakerOf(k->kind, PaAndrewOurs()), stage = PA_G(0xFD5A90), room = PA_G(0xFD5A94), depth = PA_G(0x10A1B78);
    const float lent = stage == 2 && room == 3 ? k->kind == 12 ? 200.0f : k->kind == 9 ? 100.0f : 0.0f : 0.0f;
    const WORD cw = PaFpuNow();
    BYTE keep[sizeof kKeep / sizeof kKeep[0]], *t = NULL, *w;
    volatile int fault = 0;
    int i;
    for (i = 0; i < (int)sizeof keep; ++i) keep[i] = *(volatile BYTE *)(ULONG_PTR)kKeep[i];
    for (i = 0; i < g_tpN; ++i) before[i] = (BYTE)PaIsMade(TaskSlotAt(i));
    for (i = 0; i < 64; ++i) rec[i] = *(const short *)(ENM_RECORDS + 0x50 * i + 0x26) != 0;
    memcpy(pos, at, 12), pos[3] = 1.0f;
    __try {
        if (lent != 0.0f) *(volatile float *)0x10A1B78 = lent;
        if (k->kind == 12 && !look) *(volatile BYTE *)PA_CYNTHIA_VA |= 0x40;  // v3.104.0 PLAYASFIX (F4): PickgirlCreate 0x4B58C0 gives Cynthia up before her story (flag 0x13E); put back below
        t = ((BYTE *(__cdecl *)(int, int, float *, float, int, DWORD, DWORD, DWORD, DWORD))0x45C280)(0, 0, pos, yaw, look << 8, row[0],
            entry ? (DWORD)(ULONG_PTR)g_paMem + g_paFile.at[entry] : row[1], g_paGoneFn, row[3]);
    } __except (PaBlockFault(GetExceptionInformation(), 1)) {
        PaFpu(cw);
        fault = 1;
    }
    if (lent != 0.0f) PA_G(0x10A1B78) = depth;
    for (i = 0; i < (int)sizeof keep; ++i) *(volatile BYTE *)(ULONG_PTR)kKeep[i] = keep[i];
    if (fault) {
        PA_G(0xFD5A90) = stage, PA_G(0xFD5A94) = room;  // (SpawnStool lends them)
        t = NULL, g_paSick = 1;
        PaFaulted("making the being");
        PaHalfGone(before);
    }
    if (t && (!TaskSlotOk(t) || !PaIsMade(t) || !McPtr(w = *(BYTE **)(t + 0x408)) || *(int *)(w + 0x20) != k->kind)) {
        PA_LOG("play as: the game made something else than kind %02X at %p: ended", k->kind, t);
        PaGo(t), t = NULL;
    }
    for (i = 0; !t && i < 64; ++i) {  // a record of one that did not come
        BYTE *const e = ENM_RECORDS + 0x50 * i;
        const unsigned id = *(const unsigned *)(e + 0x20);
        if (!rec[i] && *(const short *)(e + 0x26) != 0 && !EnmIsScriptId(id) && !EnmIsGhostId(id) && !EnmIsCopyId(id) && !PaIdLives(id)) ENM_RECDEL(e);  // (F4: never that of one who came in the same call and lives)
    }
    return t;
}
static void *__cdecl PaCreate(int kind, int look, float *pos, float yaw)  // play +0x4C, called in PlayFrame; NULL = not now
{
    PaKind k;
    BYTE *t;
    const char *why = NULL;
    if (!g_paMadeOn || g_paSt != PAS_PLAY || kind != g_paNow.type || look != g_paNow.look || !PaMadeWish(&g_paNow) || g_paSick || PaLoading()) return NULL;
    PaKindRead(&g_paFile, (unsigned)g_paNow.kindIndex, &k);
    if (g_paBorn) PaGo((BYTE *)g_paBorn), g_paBorn = NULL;  // (it was never taken: one at a time)
    if (!McPtr(pos) || !EnmFinite3(pos) || !(yaw == yaw)) why = "no place for it";
    else why = PaMakeWhy(g_paNow.kindIndex, look, 1);
    if (!why && (EnmFreeTasks() < TP_MARGIN || EnmFreeActors() < ENM_FREE_ACTORS)) why = "the game's own lists are full";
    t = why ? NULL : PaMake(&k, look, pos, yaw);
    if (t) g_paBorn = t, g_paAway = 0, g_paBornT = GetTickCount();
    PA_LOG("play as: %s (kind %02X, look %d) %s%s in room %d:%d, task %p", PaLookText(&g_paFile, &k, look), kind, look, t ? "made" : "not made: ", t ? "" : why ? why : "the game refused it", PA_G(0xFD5A90),
           PA_G(0xFD5A94), t);
    return t;
}
static void PaArm(int now)  // the made being is wished for again: once the scene is over (1), or behind the next door
{
    const float hp = PA_F(PF_HEALTH);
    if (!g_paMadeOn || g_paDead || g_paSick) return;
    g_paNext = g_paNow, g_paNext.task = NULL, g_paNextOn = 1, g_paNextNow = now, g_paNextReady = 0;
    g_paNextHp = hp > 0.0f && hp < 100.0f ? hp : 0.0f;
}
static void PaNextOff(void) { g_paNextOn = g_paNextNow = g_paNextReady = g_paFromNext = g_paTold = g_paMiss = 0, g_paLate = NULL; }
static int PaMissedNow(const char *why)  // v3.104.0 PLAYASFIX (F3): not in this room either: 1 = that was the last try, the wish is over
{
    if (!g_paNextOn || ++g_paMiss < PA_MISS_MAX) return 0;
    PA_LOG("play as: the wished being did not come into %d rooms (%s): the wish is over", g_paMiss, why);
    PaNextOff();
    return 1;
}

// ---------------------------------------------------------------- giving back
static void PaByHand(WORD bits)  // bits = what the block hid of Henry, read before PlayAbort (a later step of it forgets them)
                                 // a step of PlayAbort faulted, or the mode is still on: the same by Refined, each step by itself, no pointer trusted (after a good step it changes nothing)
{
    static const DWORD kModel[2] = { 0x10A10D0, 0x10A1260 };  // Henry's model, his weapon's
    int i;
    PA_I(PF_MODE) = PA_I(PF_BITS) = 0;
    __try {
        PA_G(0x10A0F44) = g_paAim;
        if (!PA_G(0x10A1914)) PA_G(0x10A1144) = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    for (i = 0; i < 2; ++i) {
        __try {
            BYTE *const m = *(BYTE *volatile *)(ULONG_PTR)kModel[i];
            if (McPtr(m)) *(WORD *)(m + 0xE4) &= (WORD)~bits;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    __try {
        BYTE *const t = g_paNow.task;
        if (TaskSlotOk(t) && PaInBlock(*(DWORD *)(t + 0x404))) {
            BYTE *const w = *(BYTE **)(t + 0x408), *mv;
            *(DWORD *)(t + 0x404) = g_paTaskFn;  // the update it had when it was taken
            mv = McPtr(w) ? *(BYTE **)(w + 0x38) : NULL;
            if (McPtr(mv)) *(int *)(mv + 0x98) = 0;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_paNoDoors = 0;
    LogAnomaly("play as", "the block may not have given everything back: looked through and done by Refined");
}
static int PaAbort(int why, int *faults)  // PlayAbort until it returns; -1 = it never did
{
    const WORD cw = PaFpuNow();
    int i, r;
    for (i = 0; i < PA_ABORT_CALLS; ++i) {
        __try {
            r = ((int(__cdecl *)(int))(g_paMem + g_paFile.at[PAE_ABORT]))(why);
            return r < 0 ? 0 : r;
        } __except (PaBlockFault(GetExceptionInformation(), 1)) {
            PaFpu(cw);
            ++*faults;
            PA_LOG("play as: PlayAbort(%d), call %d: code %08lX at %p (block %p): called again, it goes on behind that step", why, i + 1, g_paCode, g_paAt, g_paMem);
        }
    }
    return -1;
}
static void PaForce(int why)  // at once; the places come out in a later tick
{
    static const char *const kWhy[] = { "", "the title screen", "a loading", "a fault", "Playable Eileen comes", "a scene, a death or a wait that was too long" };
    const WORD bits = g_paState ? (WORD)PA_I(PF_BITS) : 0;
    int r, faults = 0;
    if (g_paSt != PAS_PLAY && g_paSt != PAS_STOP && !(g_paSt == PAS_COOL && g_paSick)) return;
    g_paSt = PAS_COOL, g_paCoolT = GetTickCount();
    if (g_paAway || (g_paMadeOn && !PaIsMade((const void *)(ULONG_PTR)PA_I(PF_TASK)))) PA_I(PF_TASK) = PA_I(PF_WORK) = 0;  // v3.92 MAKE: its body is gone (with the old room); another one may stand in its slot by now
    r = PaAbort(why, &faults);
    if (r < 0) {
        g_paDead = 1;
        LogAnomaly("play as", "PlayAbort(%d) did not come back in %d calls (the last fault: code %08lX at %p, block %p): off for the session", why, PA_ABORT_CALLS, g_paCode, g_paAt, g_paMem);
    }
    if (faults || PA_I(PF_MODE)) PaByHand(bits);
    PaSweep();
    if (g_paDead) g_paNextOn = 0;
    g_paNoDoors = 0, g_paSick = 0;
    PA_LOG("play as: given back by force (%s): PlayAbort said %d", kWhy[why], r);
}
static void PaLeave(int why)
{
    if (!g_paOn) return;
    if (g_paSt == PAS_HER) PaHerAsk(1), g_paSt = PAS_OFF;
    g_paWishOn = 0;
    PaNextOff();  // v3.92 MAKE
    PaForce(why);
}
static void PaFaulted(const char *where)  // the note and "off for the session"; the caller says when it is given back
{
    g_paDead = 1;
    LogAnomaly("play as", "%s faulted: code %08lX at %p (block %p%s%lX, interface %u, build %u), being %d, look %d, mode %d: given back, off for the session", where, g_paCode, g_paAt,
               g_paMem, PaInBlock((DWORD)(ULONG_PTR)g_paAt) ? " + " : ", outside it: ", PaInBlock((DWORD)(ULONG_PTR)g_paAt) ? (DWORD)((const BYTE *)g_paAt - g_paMem) :
               (DWORD)(ULONG_PTR)g_paAt, PA_IFACE, g_paFile.build, g_paNow.type, g_paNow.look, PA_I(PF_MODE));
}
static int PaBlockFault(EXCEPTION_POINTERS *e, int whole)
{
    const DWORD c = e->ExceptionRecord->ExceptionCode;
    if ((c >> 30 != 3 && c != EXCEPTION_BREAKPOINT) || c == EXCEPTION_STACK_OVERFLOW) return EXCEPTION_CONTINUE_SEARCH;
    if (!whole && !PaInBlock((DWORD)(ULONG_PTR)e->ExceptionRecord->ExceptionAddress)) return EXCEPTION_CONTINUE_SEARCH;
    return PaNote(e);
}
static void __cdecl PaRunTask(BYTE *task, void(__cdecl *fn)(void *))  // sh4windowmod.c TaskRun, only while a being is played
{
    const int own = PaInBlock((DWORD)(ULONG_PTR)fn);
    const WORD cw = PaFpuNow();
    if (own && g_paSick) return;  // it stands still until it is given back
    __try {
        if (g_mcIgnore) McRunTask(task, fn);
        else fn(task);
    } __except (PaBlockFault(GetExceptionInformation(), own)) {
        PaFpu(cw);
        g_paSick = 1;
        PaFaulted(own ? "the being's own update" : "a place of the block in another enemy's update");
    }
}
static DWORD __cdecl PaChain(void)  // the block's pointer leads here: hers or the game's function, once in a call
{
    if (g_paChainN) return g_paChainRet;
    g_paChainN = 1, g_paInChain = 1;
    g_paChainRet = ((DWORD(__cdecl *)(void))(ULONG_PTR)g_paInputFound)();
    g_paInChain = 0;
    return g_paChainRet;
}
static DWORD __cdecl PaInput(void)  // the call at 0x534B2E: the player's input of this step
{
    const WORD cw = PaFpuNow();
    DWORD r = 0;
    g_paChainN = g_paInChain = 0;
    if (!g_paRideBad && !g_paSick) {
        __try {
            r = ((DWORD(__cdecl *)(void))(ULONG_PTR)g_paRide)();
        } __except (g_paInChain ? EXCEPTION_CONTINUE_SEARCH : PaBlockFault(GetExceptionInformation(), 1)) {  // (a fault of hers is hers)
            PaFpu(cw);
            r = 0, g_paRideBad = g_paSick = 1;
            PaFaulted("RideInput");
        }
    }
    if (!g_paChainN) PaChain();
    return r ? r : g_paChainRet;
}
static int PaLoading(void) { return PA_G(0xFD5A74) || PA_G(0xFD5AA0) || PA_G(0xFD5AA4) || g_qsLoading; }
static void __cdecl PaRoomStep(void)  // the call at 0x4F0CD3: once per frame of a room
{
    const WORD cw = PaFpuNow();
    ++g_paStepN;
    if (!g_paNoDoors) ((void(__cdecl *)(void))(ULONG_PTR)g_paRoomFound)();
    if (g_paSt < PAS_PLAY || g_paInside || (g_paDead && g_paSt == PAS_COOL)) return;
    if (g_paSick) {
        PaForce(PAB_FAULT);
        return;
    }
    if (PaLoading() && (PaSaveLoad() || !PaCarries())) {  // he leaves the room in this very frame: before the room's things go. v3.92 MAKE: a made being goes with him
        PaForce(PAB_LOADING);
        return;
    }
    g_paInside = 1;
    __try {
        ((void(__cdecl *)(void))(g_paMem + g_paFile.at[PAE_FRAME]))();
    } __except (PaBlockFault(GetExceptionInformation(), 1)) {
        PaFpu(cw);
        PaFaulted("PlayFrame");
        PaForce(PAB_FAULT);
    }
    if (g_paSick && g_paSt != PAS_COOL) PaForce(PAB_FAULT);  // v3.92 MAKE: a fault while it was made
    if (g_paBorn) {
        if (*(void *volatile *)(g_paState + PF_TASK) == g_paBorn) g_paBorn = NULL;
        else if (!PA_I(PF_MODE) || GetTickCount() - g_paBornT >= 2000) PaGo((BYTE *)g_paBorn), g_paBorn = NULL;  // made, and the block does not take it: nobody is left behind
    }
    g_paInside = 0;
}
static void PaCoolClock(DWORD now)  // the block ends its last things in frames of the room: a time in which the room stands still (the game's menu, ours) does not count
{
    static DWORD s_last;
    static LONG s_n;
    const LONG n = g_paStepN;
    if (s_last && n == s_n && !g_paDead && McInGame() && !PaLoading() && (int)(s_last - g_paCoolT) >= 0) g_paCoolT += now - s_last;
    s_n = n, s_last = now;
}
static int PaIdleNow(void)  // may the places come out? The block says so, and no task of the game updates inside it
{
    const WORD cw = PaFpuNow();
    const int late = GetTickCount() - g_paCoolT >= (g_paDead ? 10000u : PA_COOL_MS);
    int i, idle = 0;
    if (PA_I(PF_MODE) && !g_paDead && !late) return 0;
    for (i = 0; i < g_tpN; ++i) {
        BYTE *const t = TaskSlotAt(i);
        const int in = PaInBlock(*(DWORD *)(t + 0x404));
        if (!in && !(*(DWORD *)(t + 0x404) == PA_GONE_STEP && PaIsMade(t))) continue;  // v3.92 MAKE: + one that is just ending
        if (!late) return 0;
        if (in) {  // v3.92 MAKE: it never let go of this one: the game's own update again, or saving would never come back
            const BYTE *const w = *(const BYTE *const *)(t + 0x408);
            const int kind = McPtr(w) ? *(const int *)(w + 0x20) : 0;
            *(DWORD *)(t + 0x404) = t == g_paNow.task && g_paTaskFn ? g_paTaskFn : kind > 0 && kind < 20 ? PA_ROW(kind)[0] : PA_GONE_STEP;
            PA_LOG("play as: task %p still ran in the block: it has the game's own update again", t);
        }
    }
    if (late) {  // it never says so: no code of a room runs here, its memory stays, so they may
        PA_LOG("play as: the block is still not idle: its places come out all the same");
        return 1;
    }
    __try {
        idle = ((int(__cdecl *)(void))(g_paMem + g_paFile.at[PAE_IDLE]))() == 1;
    } __except (PaNote(GetExceptionInformation())) {  // it cannot say: after a second its own signs count (nothing hidden, no button held back)
        PaFpu(cw);
        g_paDead = 1;
        idle = GetTickCount() - g_paCoolT >= 1000 && !PA_I(PF_BITS) && !*(volatile int *)(g_paMem + g_paFile.at[PAE_PADCELLS]);
    }
    return idle;
}

// ---------------------------------------------------------------- who stands here
static int PaKindOf(int type)
{
    unsigned i;
    for (i = 0; i < g_paFile.kindN; ++i)
        if ((int)PaU16(g_paFile.b + g_paFile.kindOff + 64 * i) == type) return (int)i;
    return -1;
}
static int PaBodyRead(BYTE *t, int companion, PaBody *b)  // 1 = this one can be played now
{
    const float *pp = (const float *)0x10A0F60;
    const BYTE *w;
    const float *hp;
    PaKind k;
    float dx, dz;
    if (!TaskSlotOk(t) || !McPtr(w = *(const BYTE *const *)(t + 0x408)) || !EnmFinite3((const float *)w)) return 0;
    b->task = t, b->type = companion ? companion : *(const int *)(w + 0x20);
    if ((b->kindIndex = PaKindOf(b->type)) < 0) return 0;
    PaKindRead(&g_paFile, (unsigned)b->kindIndex, &k);
    if (((k.flags & PAK_COMPANION) != 0) != (companion != 0)) return 0;
    b->id = 0, b->look = 0;
    if (!companion) {
        hp = *(const float *const *)(w + 0x34);
        if (!McPtr(hp) || !(hp[0] > 0.0f) || !(hp[1] > 0.0f) || !EnmStanding(*(const int *)(w + 0x3C)) || EnmIsBoss(t, w)) return 0;
        b->id = ENM_ID(t);
        if (FiHolds(t, b->id)) return 0;  // (still coming out of a wall)
        b->look = *(const int *)(w + 0x40);
    }
    if (!PaLookText(&g_paFile, &k, b->look) && (b->look = PaLookFirst(&g_paFile, &k)) < 0) return 0;  // v3.92 PASB: a look the file does not have: the first it has
    dx = ((const float *)w)[0] - pp[0], dz = ((const float *)w)[2] - pp[2];
    b->dist = sqrtf(dx * dx + dz * dz);
    return _finite(b->dist) != 0;
}
static BYTE *PaCompanion(int kind)  // the one who walks with you, NULL = not here
{
    return kind == 20 ? (McHerWork() ? *(BYTE *volatile *)0xFCE6B4 : NULL) : kind == 21 && McCynthiaTask() ? *(BYTE *volatile *)0xFD5A50 : NULL;
}
static int PaHereBuild(void)
{
    PaBody b;
    const BYTE *t = NULL;
    int n = 0, i, guard = 0, kind;
    g_paBodies = 0;
    if (!g_paOn) return 0;
    __try {
        if (!McInGame() || PA_G(0xFD5A90) == 1 || PaLoading()) return 0;
        while ((t = ENM_NEXT(t)) != NULL && guard++ < 96 && n < PA_BODIES - 2) {
            if (!PaBodyRead((BYTE *)t, 0, &b)) continue;
            for (i = n++; i > 0 && g_paBody[i - 1].dist > b.dist; --i) g_paBody[i] = g_paBody[i - 1];
            g_paBody[i] = b;
        }
        for (kind = 20; kind <= 21; ++kind) {
            BYTE *const c = PaCompanion(kind);
            if (c && PaBodyRead(c, kind, &b)) g_paBody[n++] = b;
        }
    } __except (PaNote(GetExceptionInformation())) {
        PA_LOG("play as: looking round the room faulted (code %08lX): nobody listed", g_paCode);
        n = 0;
    }
    return g_paBodies = n;
}
static const char *PaReadyWhy(const PaBody *b)  // v3.104.0 PLAYASFIX (F9): NULL = the block can take this one now (it waits a second and gives up)
{
    const BYTE *const t = b->task, *w;
    int r, parts;
    if (b->type >= 20 || !TaskSlotOk((BYTE *)t) || !McPtr(w = *(const BYTE *const *)(t + 0x408)) || !McPtr(*(const BYTE *const *)(t + 0x41C))) return NULL;
    parts = b->type == 13 || b->type == 10 ? McPtr(*(const void *const *)(w + PA_W_TYPE)) && (b->type != 13 || McPtr(*(const void *const *)(w + PA_W_GHOST))) : 1;
    r = PaReady(b->type, ENM_AISTATE(t), *(const int *)(w + 0x3C), *(const int *)(*(const BYTE *const *)(t + 0x41C) + 0x40), *(const BYTE *)0x13D80C6 & 1, parts);
    return r > 0 ? NULL : r < 0 ? kPaNotIt : kPaNotYet;
}
static int PaStillHere(const PaBody *was, PaBody *b)  // the same being, right before it is taken
{
    const BYTE *t = NULL;
    int guard = 0;
    if (was->type >= 20) return PaCompanion(was->type) == was->task && PaBodyRead(was->task, was->type, b);
    while ((t = ENM_NEXT(t)) != NULL && guard++ < 96)
        if (t == was->task) return PaBodyRead(was->task, 0, b) && b->id == was->id && b->type == was->type;
    return 0;
}

// ---------------------------------------------------------------- taking
static const char *PaWhyWorld(void)  // the state of the game; NULL = a being may be taken
{
    const int stage = PA_G(0xFD5A90);
    if (!McInGame()) return "Not in a game.";
    if (stage == 1) return "Not in Room 302.";
    if (stage == 9 || stage == 10) return "Not in this world.";
    if (PA_G(0x10A1138) || PA_G(0x10A1E98) || PA_G(0x10A1914) || PA_G(0xFD5C28)) return "Not during a scene.";
    if (!*(void *volatile *)0xFD5BA0 || QsGuardHard(1, 0, 1)) return kPaNow;
    if (PA_G(0x10A1148)) return "Not while he is held.";  // v3.92 MAKE
    if (!g_gateHooks) return "Needs the frame rate hooks.";  // (without TaskRun nothing guards the being's own update)
    if (g_mcV[MC_STAND] != 0.0f) return "Turn Stand Still off first.";
    if (g_mcV[MC_INVISIBLE] != 0.0f) return "Turn Invisible Body off first.";
    if (g_ncSet) return "Turn No Clip off first.";
    return NULL;
}
static const char *PaWhyHer(const PaHer *h)
{
    switch (PaHerTake(h, PA_G(0xFD5A90), PA_G(0xFD5A94))) {
    case PAT_OLD: return "Switch to Henry first.";
    case PAT_BUSY: return kPaHerBusy;
    case PAT_LOCKED: return kPaHerLocked;
    case PAT_CANNOT: return kPaHerNo;
    }
    return NULL;  // free, or she can be asked
}
static void PaWishes(void)
{
    PA_F(PF_STRENGTH) = g_paV[PAV_STRENGTH];
    PA_I(PF_ALONE) = g_paV[PAV_HUNT] == 0.0f;
    PA_I(PF_HURTHER) = g_paV[PAV_HURT_HER] != 0.0f;
}
static int PaHersStuck(void);
static void PaFree(void)  // called last on every way out: saves open. busy goes to 0 here, or, while one of HER places could not be given back, in PaTickC / the next PaLast once it is
{
    g_paPlay = NULL, g_paSt = PAS_OFF, g_paSick = 0, g_paNoDoors = 0;
    g_paMadeOn = g_paAway = 0, g_paBorn = NULL;  // v3.92 MAKE
    InterlockedExchange(&SH4R_PlayAs.kind, 0);
    g_paShut = 0;
    InterlockedExchange(&SH4R_PlayAs.busy, PaHersStuck());
}
static const char *PaTakeNow(const PaBody *b)  // NULL = the player is this being
{
    PaKind k;
    const int made = PaMadeWish(b);  // v3.92 MAKE
    PaKindRead(&g_paFile, (unsigned)b->kindIndex, &k);
    InterlockedExchange(&SH4R_PlayAs.kind, b->type);
    InterlockedExchange(&SH4R_PlayAs.busy, 1);
    g_paShut = 1;
    memset(g_paState, 0, g_paFile.playSize);
    if (!made) PA_I(PF_TASK) = (int)(ULONG_PTR)b->task, PA_I(PF_WORK) = *(int *)(b->task + 0x408);
    PA_I(PF_WORLD) = PA_G(0xFD5A90), PA_I(PF_ROOM) = PA_G(0xFD5A94);
    PA_I(PF_KIND) = b->type, PA_I(PF_LOOK) = b->look;
    PA_I(PF_MAKE) = PA_I(PF_GONE) = (int)(ULONG_PTR)PaMakeNotYet;
    PA_I(PF_NODOORS) = (int)(ULONG_PTR)&g_paNoDoors;
    g_paNoDoors = 0;
    g_paAim = PA_I(PF_AIM) = PA_G(0x10A0F44);
    g_paTaskFn = made ? 0 : *(DWORD *)(b->task + 0x404);
    if (made) {  // v3.92 MAKE: its files are here: PlayFrame has it made in its next call
        PA_I(PF_MADE) = 1, PA_I(PF_ALLOW) = 1, PA_I(PF_PEND) = PaPend(PA_G(0x5D5248)), PA_F(PF_HEALTH) = g_paHp;
        PA_I(PF_MAKE) = (int)(ULONG_PTR)PaCreate, PA_I(PF_GONE) = (int)(ULONG_PTR)PaDestroy;
        g_paFilesOk = 1, g_paWaitMs = 0;
    } else g_paMeWork = (const void *)(ULONG_PTR)PA_I(PF_WORK), g_paMeId = PaRecId(b->task);
    if (!PaPlacesTake(&k, made)) {
        if (PaHersStuck()) g_paSt = PAS_COOL, g_paCoolT = GetTickCount();  // v3.92 MAKE (F2)
        else PaFree();
        return PaPlacesWhyM(b->kindIndex, made, 1) ? PaPlacesWhyM(b->kindIndex, made, 0) : kPaNow;
    }
    if (g_paLater) g_paOwed = 1, g_paLater = 0;  // v3.92 MAKE: (Eileen was to come in another room: now she comes after this being, not in the middle of it)
    g_paMadeOn = made, g_paAway = 0, g_paBorn = NULL;
    PaWishes();
    PaButtons();
    g_paNow = *b;
    memset(&g_paPair, 0, sizeof g_paPair), g_paPair.was = PAB_BIT_B;  // v3.104.0 PLAYASFIX (F8)
    g_paPlay = g_paState;
    g_paSt = PAS_PLAY;
    PA_I(PF_MODE) = b->type == 20 ? 2 : b->type == 21 ? 3 : 1;  // last: from here on it is the player
    return NULL;
}
static void PaHerBack(void)  // the being is gone: she comes again when Refined had sent her away
{
    const int owed = g_paOwed;
    if (PaHersStuck()) return;  // v3.92 MAKE (F2): asked once her places are back (PaTickC)
    g_paOwed = g_paRet = 0;
    if (!owed || g_paStayHenry) return;
    if ((g_paReq = PaHerAsk(1)) > 0) g_paRet = 1, g_paReqT = GetTickCount();
    else MfSay(kPaHerNo);
}
static void PaAllBack(void)
{
    PaPlacesOut(0);
    if (PaHersStuck() && GetTickCount() - g_paCoolT < PA_COOL_MS) return;  // v3.92 MAKE (F2): saving is never shut longer than this; busy keeps her off her places until they are back
    PaFree();
    PaHerBack();  // (her order: busy 0 first, then the request)
}
static void PaLast(void)  // Refined's own step faulted: whatever stands is put back, busy goes to 0
{
    __try {
        if (g_paSites) PaPlacesOut(0);
    } __except (PaNote(GetExceptionInformation())) {
        g_paDead = 1;
    }
    PaFree();
}
static const char *PaWishWhy(PaBody *b)  // NULL = *b can be taken now; kPaDoor = a made one that comes behind the next door
{
    if (!PaMadeWish(&g_paWish)) return PaStillHere(&g_paWish, b) ? PaReadyWhy(b) : "It is not here any more.";  // v3.104.0 PLAYASFIX (F9): + not ready
    *b = g_paWish;
    return PaMakeWhy(b->kindIndex, b->look, 1);
}
static void PaWishTake(DWORD now, const PaHer *her)  // the queued wish: the menu has closed
{
    const int made = PaMadeWish(&g_paWish);
    const char *why, *pass;
    PaBody b;
    if (g_paSt == PAS_OFF) {
        why = made && PaLoading() && !PaSaveLoad() ? kPaDoor : PaWhyWorld();  // v3.92 MAKE: + he goes through a door already
        if (!why && *(volatile int *)0xFD5BA4 == 0) why = kPaNow;
        pass = why ? why : QsGuardHard(1, 0, 0) || QsGuardPassing() ? kPaNow : NULL;
        if (pass && now - g_paWishT < PA_QUEUE_MS) return;  // (a fade, the menu's last frames)
        if (!why) why = pass;
        if (!why) why = PaWhyHer(her);
        if (!why) why = PaWishWhy(&b);
        if (why == kPaNotYet && now - g_paWishT < PA_QUEUE_MS) return;  // v3.104.0 PLAYASFIX (F9)
        if (!why) why = PaPlacesWhyM(b.kindIndex, made, 1);
        if (!why && PaHerTake(her, PA_G(0xFD5A90), PA_G(0xFD5A94)) == PAT_ASK) {  // all else is well: only now is she sent away
            if ((g_paReq = PaHerAsk(0)) > 0) {
                g_paSt = PAS_HER, g_paReqT = now, g_paFitT = now - 1900, g_paCancel = 0;
                return;
            }
            why = kPaHerNo;
        }
        if (!why) why = PaTakeNow(&b);
    } else {  // PAS_HER
        g_paWishT = now;  // v3.92 PASB: (the last tick of play, for the line in PaTickC that stops her clock under the menu)
        const int r = PaHerWait(her, 0, g_paReq, now - g_paReqT);
        if (r == PAW_WAIT && !PaLoading() && McInGame()) {
            if (PaHerFit(her, g_paReq) && now - g_paFitT >= 1900) g_paFitT = now, MfSay("Eileen is busy, one moment");
            return;
        }
        g_paSt = PAS_OFF;
        if (r != PAW_DONE) {
            why = r == PAW_LOCKED ? kPaHerLocked : r == PAW_CANNOT ? kPaHerNo : kPaHerBusy;
            if (r != PAW_OTHER) PaHerAsk(1);  // the wish is taken back: she stays (or comes back) as she was
            if (made && r == PAW_WAIT && PaLoading() && !PaSaveLoad()) why = kPaDoor;  // v3.92 MAKE: he went through a door meanwhile
        } else {
            g_paOwed = 1;
            why = PaWhyWorld();
            if (!why) why = PaWishWhy(&b);
            if (!why) why = PaTakeNow(&b);
            if (why) PaHerBack();
        }
    }
    g_paWishOn = 0;
    if (why && made && (why == kPaDoor || g_paFromNext)) {  // v3.92 MAKE: behind the next door then; said once
        g_paNext = g_paWish, g_paNextHp = g_paHp, g_paNextOn = 1, g_paNextNow = 0, g_paNextReady = g_paFilesOk && PaLoading() && g_paWishLoad != g_paLoadN;  // (the new room is loaded already)
        PA_LOG("play as: not here: %s", why);
        if (g_paFromNext && why != kPaDoor && PaMissedNow(why)) MfSay(kPaNever);  // v3.104.0 PLAYASFIX (F3)
        else if (!g_paTold++) MfSay(why == kPaDoor ? kPaDoor : kPaNotHere);
        return;
    }
    if (why) {
        MfSay(why);
        PA_LOG("play as: not taken: %s", why);
        return;
    }
    if (!made) g_paTold = 0;  // (a made one: once it is there)
    PA_LOG("play as: you are %s (type %02X, look %d, id %08X, task %p), %d places borrowed", PaLookName(b.kindIndex, b.look), b.type, b.look, b.id, b.task, g_paSites);
}

static const char *PaMessage(void)  // what the block has to say (+0x70); taken once
{
    static const char *const kSay[] = { NULL, "No wall here.", "No open way to another room.", "Not now.", "It is down: an attack button gets it up." };
    const int m = PA_I(PF_MSG);
    if (!m) return NULL;
    PA_I(PF_MSG) = 0;
    if (m > 0 && m < 5) return kSay[m];
    return m >= 0x100 && (m - 0x100) >> 4 == g_paNow.type ? PaWayName(g_paNow.kindIndex, m & 15) : NULL;  // its new way of moving
}

// ---------------------------------------------------------------- v3.92 MAKE: through a door, and behind it
static void PaRoomLoadC(void)
{
    const int plays = g_paMadeOn && g_paSt == PAS_PLAY, stage = PA_G(0xFD5A90), room = PA_G(0xFD5A94);
    const PaBody *const b = plays ? &g_paNow : g_paNextOn ? &g_paNext : g_paWishOn && PaMadeWish(&g_paWish) ? &g_paWish : NULL;
    const char *why = NULL;
    PaKind k;
    int kb = 0;
    g_paFilesOk = 0;
    if (plays) g_paAway = 1;
    if (!b || PaSaveLoad()) return;
    PaKindRead(&g_paFile, (unsigned)b->kindIndex, &k);
    if (!PaWorldOk(&k, stage)) why = "not in this world";
    else if (!PA_FILES_LOAD(k.kind, b->look, &kb)) why = g_enmFilesWhy && g_enmFilesWhy[0] ? g_enmFilesWhy : "its files";
    else g_paFilesOk = 1;
    if (why || kb) PA_LOG("play as: %s in room %d:%d: %s (%d KB read)", PaLookName(b->kindIndex, b->look), stage, room, why ? why : "its files were loaded for it", kb);
    if (g_paNextOn) g_paNextReady = g_paFilesOk;
    if (why && !plays && b == &g_paNext && PaWorldOk(&k, stage)) {  // v3.104.0 PLAYASFIX (F3): said, and not for ever
        if (PaMissedNow(why)) g_paLate = kPaNever;
        else if (!g_paTold++) g_paLate = kPaNotHere;
    }
    if (!why && plays && PA_I(PF_WORLD) == stage && PA_I(PF_ROOM) == room) {  // the very same room anew: the block would not see it, and take whoever gets its old slot
        PaArm(1), g_paNextReady = 1;
        PaForce(PAB_LOADING);
        return;
    }
    if (!why || !plays || ENM_NEXT(NULL)) return;  // (somebody is in the list already: PaMadeStep gives it back once the block has seen the new room)
    PaArm(0);                                     // the old room is gone, the new one empty: Henry is seen from its first picture on
    if (!g_paTold++) g_paLate = kPaNotHere;
    PaForce(PAB_LOADING);
}
static void PaRoomLoad(int room, int inBlock)
{
    static int s_done;
    const int again = !inBlock && s_done;
    s_done = inBlock, (void)room;
    if (again) return;
    ++g_paLoadN;
    if (!g_paOn) return;
    __try {
        if (inBlock) PaRoomLoadC();
        else g_paFilesOk = 0, g_paAway = g_paMadeOn;  // (Enemies is off after a fault of its own: no file is read, PaMadeStep gives back)
    } __except (PaNote(GetExceptionInformation())) {
        g_paFilesOk = 0;
        LogAnomaly("play as", "the room load faulted (code %08lX at %p): no being comes into this room", g_paCode, g_paAt);
    }
}
static const char *PaMadeStep(DWORD ms)  // a made being that is not there yet: NULL = it is coming, else why it cannot be here
{
    const char *why;
    PaKind k;
    if (PA_I(PF_WORLD) == PA_G(0xFD5A90) && PA_I(PF_ROOM) == PA_G(0xFD5A94)) {  // (the block has seen the room)
        if (PA_I(PF_TASK) && !g_paAway) return g_paWaitMs = 0, PaIsMade((const void *)(ULONG_PTR)PA_I(PF_TASK)) ? NULL : "its body is gone";
        if (PA_I(PF_FAILED)) return "five tries failed";
        if (!PA_I(PF_TASK) && !PA_I(PF_ALLOW)) {
            PaKindRead(&g_paFile, (unsigned)g_paNow.kindIndex, &k);
            if (!g_paFilesOk) return "its files are not in this room";
            if ((why = PaLimitWhy(&k)) != NULL) return why;
            PA_I(PF_ALLOW) = 1;
        }
    }
    if (PA_G(0xFD5BA4) && !MfOpen()) g_paWaitMs += ms > 100 ? 100 : ms;
    return g_paWaitMs >= PA_TRY_MS ? "it did not come" : NULL;
}
static void PaNextStep(DWORD now)  // Henry or Eileen, and a being is wished for: is this the moment?
{
    if (!McInGame() || PaSaveLoad() || g_paDead) {  // another game, a death: the wish belongs to the time that is over
        PaNextOff();
        return;
    }
    if (g_paWishOn || g_paRet || (!g_paNextReady && !g_paNextNow) || MfOpen() || PaLoading() || !*(volatile int *)0xFD5BA4 || PaWhyWorld() || QsGuardHard(1, 0, 0) || QsGuardPassing()) return;
    g_paWish = g_paNext, g_paHp = g_paNextHp, g_paWishOn = g_paFromNext = 1, g_paWishT = now, g_paWishLoad = g_paLoadN, g_paStayHenry = 0;
    g_paNextOn = g_paNextNow = g_paNextReady = 0;
}

// ---------------------------------------------------------------- the tick
static int PaPairNow(DWORD ms)  // v3.104.0 PLAYASFIX (F8): RB + B, read where the block has put the buttons that are down (gPadCells: +4 the game is in play, +0x10 the buttons, +0x14 they are of now)
{
    const volatile int *const c = (const volatile int *)(g_paMem + g_paFile.at[PAE_PADCELLS]);
    static DWORD s_door;  // (what is held over a door, and shortly after it, was not meant for the new room: it wants a new press)
    const DWORD now = GetTickCount();
    if (PaLoading()) s_door = now | 1;
    else if (s_door && now - s_door >= 300) s_door = 0;
    return PaPairStep(&g_paPair, c[5] == 1 ? c[4] : 0, g_paSt == PAS_PLAY && c[1] == 1 && !MfOpen() && !s_door, (float)(ms > 100 ? 100 : ms) * 0.001f);
}
static void PaTickC(void)
{
    const DWORD now = GetTickCount(), ms = now - g_paStepT;
    PaHer her;
    g_paStepT = now;
    if (g_paLate && McInGame() && !PaLoading() && PA_G(0xFD5BA4)) MfSay(g_paLate), g_paLate = NULL;
    if (g_paSt == PAS_OFF && g_paHeld) {  // v3.92 MAKE: nobody is played, a body lies here: its places go when it is gone
        if (g_paSick) g_paSick = 0, PaSweep();
        PaPlacesOut(0);
        if (!PaHersStuck()) {
            InterlockedExchange(&SH4R_PlayAs.busy, 0);  // (it can outlast PaFree)
            if (g_paOwed) PaHerBack();
        }
    }
    if (g_paInside || (g_paSt == PAS_OFF && !g_paWishOn && !g_paRet && !g_paLater && !g_paNextOn)) return;
    PaHerRead(&her);
    if (g_paRet) {  // she is on her way back
        const int r = PaHerWait(&her, 1, g_paReq, now - g_paReqT);
        if (r != PAW_WAIT) {
            g_paRet = 0;
            if (r == PAW_LOCKED || r == PAW_LATE) g_paLater = 1, g_paLaterKey = PA_G(0xFD5A90) << 16 | PA_G(0xFD5A94);  // (her own request goes on waiting; asked again only if it got lost)
            if (r != PAW_DONE && r != PAW_OTHER) {
                MfSay(r == PAW_LOCKED ? kPaHerLocked : r == PAW_LATE ? "Eileen comes back a little later." : kPaHerNo);
                PA_LOG("play as: Eileen is not back yet (status %d, why %d)", her.status, her.why);
            }
        }
    } else if (g_paLater) {
        if (her.on || her.who == 1 || her.who == 2) g_paLater = 0;
        else if (!her.want && !PaLoading() && g_paLaterKey != (PA_G(0xFD5A90) << 16 | PA_G(0xFD5A94))) {
            g_paLater = 0;
            if ((g_paReq = PaHerAsk(1)) > 0) g_paRet = 1, g_paReqT = now;
        }
    }
    if (g_paSt == PAS_PLAY || g_paSt == PAS_STOP) {
        const int over = !PA_I(PF_MODE);
        const char *say = NULL, *no = NULL;
        int quiet = 0;
        const int pair = PaPairNow(ms);  // v3.104.0 PLAYASFIX (F8)
        if (g_paOwed && (her.who == 1 || her.who == 2)) g_paOwed = 0;  // her page or her ini chose meanwhile: that wins
        if (g_paSick) PaForce(PAB_FAULT);
        else if (!McInGame()) PaForce(PA_G(0x1236D4C) == 6 ? PAB_OTHER : PAB_TITLE);
        else if (PaLoading() && !PaSaveLoad() && PaCarries()) return;  // v3.92 MAKE: it goes through the door with him
        else if (PaLoading() || PA_G(0xFD5A90) == 1) PaForce(PAB_LOADING);
        else if (her.on) PaForce(PAB_EILEEN);
        else if (PA_G(0xFD5BB0) || PA_G(0xFD5BB4) || PA_G(0xFD5BB8) || PA_G(0xFD5C20) == 1) {  // (a scene: a being of the room is given back for good)
            if (g_paSt == PAS_PLAY) PaArm(1);  // v3.92 MAKE: a made one comes again after it
            PaForce(PAB_OTHER), quiet = g_paNextOn;
        }
        else if (over) {
            g_paSt = PAS_COOL, g_paCoolT = now, g_paNoDoors = 0;
            if (PA_I(PF_REFUSED)) say = "It cannot be you now, try again.";
            PA_LOG("play as: the being's time is over (reason %d)", PA_I(PF_WHY));
            if (g_paAway && PA_I(PF_WHY) == 3 && g_paFilesOk) PaArm(1), quiet = 1;  // v3.92 MAKE: (the same room loaded anew: its body went with the old one)
            PaSweep();
        } else if (g_paSt == PAS_STOP) {
            if (now - g_paStopT >= PA_STOP_MS) PaForce(PAB_OTHER);
        } else if (g_paWishOn ? !MfOpen() : pair || (her.api && her.want)) {  // v3.104.0 PLAYASFIX (F8): + RB + B
            PA_I(PF_STOP) = 1, g_paSt = PAS_STOP, g_paStopT = now, g_paWishOn = 0;
        } else if (g_paMadeOn && (no = PaMadeStep(ms)) != NULL) {  // v3.92 MAKE: Henry is seen at once, and it is tried again behind the next door
            PA_LOG("play as: %s cannot be here: %s", PaYou(), no);
            PaArm(0), PaForce(PAB_OTHER);
            say = kPaNotHere;
            if (PaMissedNow(no)) say = kPaNever;  // v3.104.0 PLAYASFIX (F3)
            else if (g_paTold++) quiet = 1;  // (said once, until it is there again)
        } else {
            PaWishes();
            if ((say = PaMessage()) != NULL) MfSay(say);
        }
        if (g_paMadeOn && PA_I(PF_TASK) && !g_paAway) g_paTold = g_paMiss = 0;
        if (g_paSt == PAS_COOL) {
            g_paWishOn = 0;
            if (g_paDead || !quiet) MfSay(g_paDead ? kPaStop : say ? say : kPaBackNote);
        }
        return;
    }
    if (g_paSt == PAS_COOL) {
        static int s_said;
        PaCoolClock(now);  // v3.104.0 PLAYASFIX
        if (g_paSick) PaForce(PAB_FAULT);  // (its last update faulted after the end)
        if (PaIdleNow()) PaAllBack(), s_said = 0;
        else if (now - g_paCoolT > 10000 && !s_said++) PA_LOG("play as: the block is not idle 10 s after the end (a button still held?): its places stay until it is");
        return;
    }
    if (g_paCancel && g_paSt == PAS_HER) {  // also with the menu still open
        g_paSt = PAS_OFF, g_paWishOn = g_paCancel = 0, g_paStayHenry = 0, g_paOwed = 1;
        PaHerBack();
        MfSay("Eileen stays.");
        return;
    }
    g_paCancel = 0;
    if (g_paSt == PAS_OFF && g_paNextOn) PaNextStep(now);  // v3.92 MAKE
    if (g_paWishOn && g_paSt == PAS_OFF && (!McInGame() || PaSaveLoad())) g_paWishOn = 0, PaNextOff();  // v3.92 MAKE: another game, a death: the wish belongs to the time that is over
    if (!g_paWishOn) return;
    if (MfOpen()) g_paReqT += now - g_paWishT, g_paFitT += now - g_paWishT, g_paWishT = now;  // v3.92 PASB: + the wait for Eileen stands with the world
    else PaWishTake(now, &her);
}
static void PaTick(void)
{
    if (!g_paOn) return;
    if (g_paFaults >= 3) {
        if (SH4R_PlayAs.busy || g_paSites) PaLast();
        if (g_paOwed) PaHerBack();  // v3.92 MAKE: she comes back in this case too
        return;
    }
    __try {
        PaTickC();
    } __except (PaNote(GetExceptionInformation())) {
        g_paDead = 1, g_paWishOn = 0;
        PaNextOff();
        ++g_paFaults;
        LogAnomaly("play as", "its tick faulted (code %08lX at %p): off for the session", g_paCode, g_paAt);
        if (g_paSt >= PAS_PLAY) PaForce(PAB_FAULT);
        else {  // while it was being taken
            if (g_paSt == PAS_HER) g_paOwed = 1;
            PaLast();
            PaHerBack();
        }
    }
}

// ---------------------------------------------------------------- the page's side
static int PaThere(void) { return g_paOn; }
static int PaKindCount(void) { return g_paOn ? (int)g_paFile.kindN : 0; }
static int PaKindGet(int i, PaKind *k)
{
    if (i < 0 || i >= PaKindCount()) return 0;
    PaKindRead(&g_paFile, (unsigned)i, k);
    return 1;
}
static int PaKindAt(int i, PaKindInfo *o)
{
    PaKind k;
    if (!PaKindGet(i, &k)) return 0;
    o->kind = k.kind, o->looks = k.looks, o->attacks = k.attacks, o->ways = k.ways, o->flags = k.flags;
    return 1;
}
static const char *PaLookName(int i, int look) { PaKind k; return PaKindGet(i, &k) ? PaLookText(&g_paFile, &k, look) : NULL; }  // v3.92 PASB: an empty name = no such look
static const char *PaWayName(int i, int way) { PaKind k; return PaKindGet(i, &k) ? PaListText(&g_paFile, k.wayOff, 4, k.ways, way) : NULL; }
static const char *PaAttackName(int i, int a) { PaKind k; return !PaNotYet(PAX_ATTACKS) && PaKindGet(i, &k) ? PaListText(&g_paFile, k.attackOff, 8, k.attacks, a) : NULL; }
static int PaAttackAt(int i, int a, int *row, int *with)  // v3.92 MAKE
{
    PaKind k;
    const unsigned char *p;
    if (!PaAttackName(i, a) || !PaKindGet(i, &k)) return 0;
    p = g_paFile.b + k.attackOff + 8 * a, *row = p[4], *with = p[5] == 0xFF ? -1 : p[5];
    return 1;
}
static const unsigned char *PaButtonRow(int row) { return g_paOn && row >= 0 && row < PA_ROWS ? g_paMem + g_paFile.at[PAE_PADBUTTONS] + 4 * row : NULL; }
static int PaHereCount(void) { return g_paBodies; }
static int PaHereAt(int i, PaHereInfo *o)
{
    if (i < 0 || i >= g_paBodies) return 0;
    o->kindIndex = g_paBody[i].kindIndex, o->look = g_paBody[i].look, o->dist = g_paBody[i].dist;
    o->name = PaLookName(o->kindIndex, o->look);
    return 1;
}
static const char *PaWhy(int act, int arg)
{
    if (!g_paOn) return "The Play As file is missing.";
    __try {
        PaKind k;
        PaHer her;
        const char *why;
        if (act == PAA_BACK && g_paSt == PAS_OFF && g_paNextOn) return NULL;  // v3.92 MAKE: cancel
        if (act == PAA_BACK || act == PAA_HENRY) return g_paSt == PAS_PLAY || (g_paSt == PAS_HER && !g_paCancel) ? NULL : g_paSt == PAS_OFF ? (act == PAA_HENRY || !g_paRet ? "You are not a being now." : kPaMoment) : kPaMoment;
        if (g_paDead) return kPaStop;
        if (!g_paFile.kindN) return "This file holds no beings yet.";
        if (g_paSt == PAS_PLAY) return "Give this one back first.";
        if (g_paSt != PAS_OFF || g_paWishOn) return kPaMoment;
        if (act == PAA_TAKE_KIND) {
            if (!PaKindGet(arg >> 8, &k) || !PaLookText(&g_paFile, &k, arg & 0xFF)) return kPaNow;  // v3.92 PASB
            if (k.flags & PAK_COMPANION || k.kind >= 20) return PaCompanion(k.kind) ? "She is in the list of this room." : "She is not with you.";  // (never made)
            PaHerRead(&her);  // v3.92 MAKE
            if ((why = PaWhyHer(&her)) != NULL || (why = PaWhyWorld()) != NULL) return why;
            if ((why = PaMakeWhy(arg >> 8, arg & 0xFF, 0)) != NULL && why != kPaDoor) return why;
            return PaPlacesWhyM(arg >> 8, 1, 0);
        }
        if (act != PAA_TAKE_HERE || arg < 0 || arg >= g_paBodies) return kPaNow;
        PaHerRead(&her);
        if ((why = PaWhyHer(&her)) != NULL || (why = PaWhyWorld()) != NULL) return why;
        if ((why = PaReadyWhy(&g_paBody[arg])) != NULL) return why;  // v3.104.0 PLAYASFIX (F9)
        return PaPlacesWhy(g_paBody[arg].kindIndex, 0);
    } __except (PaNote(GetExceptionInformation())) {
        return kPaNow;
    }
}
static const char *PaAsk(int act, int arg)
{
    PaKind k;
    const int i = act == PAA_TAKE_HERE && arg >= 0 && arg < g_paBodies ? g_paBody[arg].kindIndex : act == PAA_TAKE_KIND ? arg >> 8 : -1;
    if (g_paGhostSaid || !PaKindGet(i, &k) || !(k.flags & PAK_WALLS)) return NULL;
    return "It can pass walls and skip parts of the story.";
}
static int PaAct(int act, int arg)
{
    if (PaWhy(act, arg)) return 0;
    if (act == PAA_TAKE_HERE) {
        if (PaAsk(act, arg)) g_paGhostSaid = 1;
        g_paWish = g_paBody[arg];
        PaNextOff();
    }
    if (act == PAA_TAKE_KIND) {  // v3.92 MAKE
        PaKind k;
        if (PaAsk(act, arg)) g_paGhostSaid = 1;
        PaNextOff(), g_paHp = 0.0f;
        memset(&g_paWish, 0, sizeof g_paWish), PaKindGet(arg >> 8, &k);
        g_paWish.type = k.kind, g_paWish.kindIndex = arg >> 8, g_paWish.look = arg & 0xFF;
        if (PaMakeWhy(arg >> 8, arg & 0xFF, 0) == kPaDoor) {
            g_paNext = g_paWish, g_paNextHp = 0.0f, g_paNextOn = 1, g_paTold = 0;  // (v3.104.0 PLAYASFIX (F3): when it does not come there, that is said, too)
            PA_LOG("play as: %s is wished for: behind the next door", PaLookName(arg >> 8, arg & 0xFF));
            MfSay(kPaDoor);
            return 1;
        }
    }
    if (act == PAA_BACK && g_paSt == PAS_OFF && g_paNextOn) {
        PaNextOff(), MfSay("All stays as it was.");
        return 1;
    }
    if (g_paSt == PAS_HER) return g_paCancel = 1;  // she is still waited for
    g_paStayHenry = act == PAA_HENRY;
    g_paWishOn = 1, g_paWishT = GetTickCount(), g_paWishLoad = g_paLoadN;
    return 1;
}
static float PaGet(int id) { return id < 0 || id >= PAV_N ? 0.0f : g_paV[id]; }
static void PaSet(int id, float v)
{
    if (id < 0 || id >= PAV_N || !(v == v)) return;
    g_paV[id] = id == PAV_STRENGTH ? (v < 1.0f ? 1.0f : v > 10.0f ? 10.0f : (float)(int)(v + 0.5f)) : v != 0.0f ? 1.0f : 0.0f;
}
static float PaHealth(void)
{
    if (g_paSt != PAS_PLAY && g_paSt != PAS_STOP) return -1.0f;
    return g_paMadeOn && !PA_I(PF_TASK) && !(PA_F(PF_HEALTH) > 0.0f) ? 100.0f : PA_F(PF_HEALTH);  // (0 = full until it is made)
}
static const char *PaNextDoor(void) { return g_paNextOn && g_paSt == PAS_OFF ? PaLookName(g_paNext.kindIndex, g_paNext.look) : NULL; }
static int PaWaiting(void) { return g_paSt == PAS_HER; }
static int PaPlaying(void) { return g_paShut; }
static int PaMissed(void) { return g_paNextOn ? g_paMiss : 0; }  // v3.104.0 PLAYASFIX (F3)
static const char *PaSaveWhy(void) { return g_paShut ? kPaSave : NULL; }
static const char *PaYou(void)
{
    PaHer h;
    const char *n = g_paSt == PAS_PLAY || g_paSt == PAS_STOP ? PaLookName(g_paNow.kindIndex, g_paNow.look) : NULL;
    if (n) return n;
    PaHerRead(&h);
    return h.pe && h.on ? "Eileen" : "Henry";
}

// ---------------------------------------------------------------- the start: the file is read once, nothing of the game is written
static BYTE *PaReadWhole(const char *path, DWORD max, DWORD *n)  // HeapFree it; NULL = not there, too large or not readable
{
    BYTE *b = NULL;
    DWORD got = 0;
    const HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    *n = GetFileSize(h, NULL);
    if (*n && *n <= max && (b = (BYTE *)HeapAlloc(GetProcessHeap(), 0, *n)) != NULL && (!ReadFile(h, b, *n, &got, NULL) || got != *n)) {
        HeapFree(GetProcessHeap(), 0, b);
        b = NULL;
    }
    CloseHandle(h);
    return b;
}
static int PaLoad(const char *path, const char *exePath)  // PAF_*, -1 = no file, -2 = no memory
{
    DWORD n = 0, en = 0;
    BYTE *b, *e, *bits;
    int r;
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return -1;
    if ((b = PaReadWhole(path, PA_FILE_MAX, &n)) == NULL) return PAF_SIZE;
    bits = (BYTE *)HeapAlloc(GetProcessHeap(), 0, PA_MEM_MAX / 8);
    r = bits ? PaFileRead(b, n, bits, &g_paFile) : -2;
    if (bits) HeapFree(GetProcessHeap(), 0, bits);
    if (r == PAF_OK) {  // the running exe, as it lies on the disk
        e = PaReadWhole(exePath, 0x4000000, &en);
        if (!e || !PaExeOk(e, en)) r = PAF_EXE;
        if (e) HeapFree(GetProcessHeap(), 0, e);
    }
    if (r == PAF_OK) {
        g_paMem = (BYTE *)VirtualAlloc(NULL, g_paFile.mem, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);  // (its variables lie in the same piece)
        if (!g_paMem) r = -2;
    }
    if (r != PAF_OK) {
        HeapFree(GetProcessHeap(), 0, b);  // (when it is good, its lists and texts are read from it for as long as the game runs)
        memset(&g_paFile, 0, sizeof g_paFile);
        return r;
    }
    PaLoadInto(&g_paFile, g_paMem, (unsigned)(ULONG_PTR)g_paMem);
    FlushInstructionCache(GetCurrentProcess(), g_paMem, g_paFile.mem);
    g_paState = g_paMem + g_paFile.at[PAE_PLAY];
    g_paGoneFn = (unsigned)(ULONG_PTR)g_paMem + g_paFile.at[PAE_GONE];  // v3.92 MAKE
    return PAF_OK;
}
static void PaInstall(void)
{
    char path[MAX_PATH], exe[MAX_PATH];
    int r;
    if (_snprintf_s(path, sizeof path, _TRUNCATE, "%splayas.dat", g_own) < 0 || !GetModuleFileNameA(NULL, exe, sizeof exe)) return;
    r = PaLoad(path, exe);
    g_paOn = r == PAF_OK;
    if (g_paOn)
        Log("play as: playas.dat build %u, interface %u: %u being(s), %u place(s), %u bytes at %p; nothing is written into the game before a being is chosen", g_paFile.build, PA_IFACE,
            g_paFile.kindN, g_paFile.hookN, g_paFile.mem, g_paMem);
    else if (r == -1) LogV("play as: no playas.dat in " OWN_DIR "\\");  // (F9: the normal log says nothing: nothing is missing)
    else
        Log("play as: hidden: %s", r == -2 ? "no memory for it" : kPaErr[r]);
}
