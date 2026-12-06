// ================================================================ v3.69 P5: your data cheats (custom\cheats\cheats.ini)
// PLATFORM_DESIGN.md 3.7 (data cheats only). The pure rules (the cheats.ini parser, the validator, the overlap rule and the
// pointer-chain resolver) are in cheats_sim.h (test\cheats_sim_test.c); this file reads the files, holds the table and writes.
// - Where: custom\cheats\cheats.ini (loose, the top layer) and custom\<pack>\cheats\cheats.ini, in the custom layer's order
//   (custom.inc g_cuLayer: loose, load_order.txt, A..Z; "_" and "-" packs are not layers). Read at the start (CuInit) and at
//   every re-read (CuRescanNow: an Options exit, Gameplay > Your Content).
// - What: kind=value (written once when the cheat starts) and kind=freeze (written at every game tick), types u8 u16 u32 i32
//   f32, at a fixed address inside the exe's writable data sections (taken from the image's section table at run time:
//   writable and not executable) or through a pointer chain whose every step is checked (not null, readable) and whose end
//   must be writable game data: the exe's data sections or the game's private heap. Never code, never another module.
//   v3.69 fix 1 (CHE-001): a chain must START at a game global (its first number inside the exe's writable .data / .bss) and EVERY
//   step (each pointer cell read, and the final address) must be committed writable MEM_PRIVATE memory or the exe's own writable
//   sections: never another module's image, never MEM_MAPPED, never inside a thread's stack (the calling thread's StackLimit ..
//   StackBase and the game thread's, remembered at its first tick), never inside Refined's own dll image (CheMemWritable, CheDeny).
//   kind=patch (code bytes) is parsed and checked, then refused: v3.70.
// - When it runs: its section says on=1 (written by hand or by the SH4 Content Manager; there are no per-cheat rows yet) AND
//   Gameplay > Your Cheats is On (default Off; [Custom] Cheats) AND Your Content is On. Off anywhere = removed at the next
//   tick: a freeze stops, a value stays where it was written (nothing is written back). A bad cheat never stops the others:
//   its refusal is logged (layer, line, name, reason).
// - Priority: CheTick runs LAST in the 0x4EF982 dispatcher, after Refined's own per-tick writes, so a user's cheat is the last
//   writer of its address each tick; between two user layers the first layer wins an overlapping address (the other is
//   refused, logged). The game's own code after the dispatcher may still change the value; a freeze puts it back next tick.
//   v3.69 fix 1 (CHE-003): CheTick is now truly the last call of the dispatcher's Refined part (after g_bldTick, g_subTick and the quick
//   save / load step; quicksave.inc). (CHE-002): at every write the RESOLVED destinations are compared too (a chain against a fixed
//   address, or two chains that end on the same bytes): the later cheat in the layer order is not written while it overlaps an earlier
//   one, logged once per change (CheDestClash).
// - Safety: every read and write is inside __try; a cheat that faults is stopped (3 faults: all cheats off for the session).
//   Never VirtualProtect, never executable memory.
#include "cheats_sim.h"  // v3.69 P5: the pure rules (test\cheats_sim_test.c)
static int g_cheEnabled;       // [Custom] Cheats (Gameplay > Your Cheats), default 0
static int g_cheRowKeep;       // the row's value could not be saved in the ini: the ini read keeps it
static int g_cheDead;          // 3 faults: off for the session
static int g_cheFaults;
static CheCheat g_cheT[CHE_TOTAL];
static int g_cheN, g_cheFiles, g_cheRefused;
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail);  // v3.70 MERGE: handshake.inc
typedef struct { BYTE active, applied; unsigned lastAt; int why, logs; unsigned ovAt; int ovWith; } CheRun;  // v3.69 fix 1 (CHE-002): ovWith = 1 + the earlier cheat this one overlaps (0 = none), ovAt = its destination then
static CheRun g_cheRun[CHE_TOTAL];
static int g_cheGen;  // v3.69 fix 2 (audit D2): the restart generation seen (randomizer.inc g_rsGen)
static CheRange g_cheRg[16];
static int g_cheRgN;
static CRITICAL_SECTION g_cheLock;
static int g_cheLockOk;
static volatile LONG g_cheLogQ;
static DWORD g_cheRefHash = 0xFFFFFFFFu;  // the last refusal list logged (a re-read with the same list logs nothing)

static const char *CheLayerName(int layer) { return layer <= 0 ? "your own files" : CuLayerLabel(layer); }

// ---------------------------------------------------------------- the exe's writable data and the memory checks
static void CheReadSections(void)  // the image's section table: writable, not executable
{
    const BYTE *base = (const BYTE *)0x400000;
    g_cheRgN = 0;
    __try {
        const IMAGE_DOS_HEADER *d = (const IMAGE_DOS_HEADER *)base;
        const IMAGE_NT_HEADERS32 *nt;
        const IMAGE_SECTION_HEADER *s;
        int i;
        if (d->e_magic != IMAGE_DOS_SIGNATURE) return;
        nt = (const IMAGE_NT_HEADERS32 *)(base + d->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return;
        s = IMAGE_FIRST_SECTION(nt);
        for (i = 0; i < nt->FileHeader.NumberOfSections && g_cheRgN < 16; ++i) {
            const DWORD ch = s[i].Characteristics;
            const DWORD sz = s[i].Misc.VirtualSize ? s[i].Misc.VirtualSize : s[i].SizeOfRawData;
            if ((ch & IMAGE_SCN_MEM_WRITE) && !(ch & IMAGE_SCN_MEM_EXECUTE) && sz) {
                g_cheRg[g_cheRgN].lo = 0x400000u + s[i].VirtualAddress;
                g_cheRg[g_cheRgN].hi = g_cheRg[g_cheRgN].lo + sz;
                ++g_cheRgN;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_cheRgN = 0;
    }
}

// [va, va + len) committed in one run of pages, all with a protection in okMask and none guarded; *type = the first page's Type
static int CheQuery(unsigned va, unsigned len, DWORD okMask, DWORD *type)
{
    unsigned p = va;
    const unsigned end = va + len;
    if (end < va) return 0;
    while (p < end) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((LPCVOID)(ULONG_PTR)p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT) return 0;
        if ((mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mbi.Protect & okMask)) return 0;
        if (p == va && type) *type = mbi.Type;
        p = (unsigned)((ULONG_PTR)mbi.BaseAddress + mbi.RegionSize);
        if (!p) break;
    }
    return 1;
}
static int CheMemRead(void *ctx, unsigned va, unsigned *out)
{
    (void)ctx;
    if (!CheQuery(va, 4, PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY, NULL))
        return 0;
    *out = *(volatile const unsigned *)(ULONG_PTR)va;  // (inside the caller's __try)
    return 1;
}
// v3.69 fix 1 (CHE-001): the ranges a chain step may never land in: Refined's own dll image, the calling thread's stack (StackLimit ..
// StackBase) and the game thread's stack (remembered at the first tick, CheTick: the thread that runs the dispatcher)
static CheRange g_cheMainStack;
static void CheDeny(CheRange *d, int *n)
{
    const NT_TIB *tib = (const NT_TIB *)NtCurrentTeb();
    *n = 0;
    if (g_self) {  // Refined's own image (the PE header's SizeOfImage)
        const BYTE *b = (const BYTE *)g_self;
        const IMAGE_DOS_HEADER *dh = (const IMAGE_DOS_HEADER *)b;
        if (dh->e_magic == IMAGE_DOS_SIGNATURE) {
            const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(b + dh->e_lfanew);
            if (nt->Signature == IMAGE_NT_SIGNATURE) {
                d[*n].lo = (unsigned)(ULONG_PTR)b;
                d[*n].hi = d[*n].lo + nt->OptionalHeader.SizeOfImage;
                ++*n;
            }
        }
    }
    d[*n].lo = (unsigned)(ULONG_PTR)tib->StackLimit, d[*n].hi = (unsigned)(ULONG_PTR)tib->StackBase, ++*n;
    if (g_cheMainStack.hi > g_cheMainStack.lo) d[(*n)++] = g_cheMainStack;
}
// v3.69 fix 2 (CHE-004): the process heaps' committed ranges (HeapWalk over GetProcessHeaps: every PROCESS_HEAP_REGION's committed bytes and every
// large busy block), kept in g_cheHeap and built again at most once a second, and only after a miss (CheHeapDue: the wait grows while the misses go
// on). Game thread only (CheTick, under g_cheLock). Heap blocks are not checked for liveness (the documented limit); thread stacks and other
// VirtualAlloc'd memory are outside every heap, so they are never targets.
static CheRange g_cheHeap[CHE_HEAP_MAX];
static int g_cheHeapN, g_cheHeapFull, g_cheHeapUseless, g_cheHeapRefreshes;
static DWORD g_cheHeapT;
static void CheHeapRefresh(void)
{
    static CheRange t[CHE_HEAP_MAX];
    HANDLE hs[64];
    DWORD nh = GetProcessHeaps(64, hs), h;
    int n = 0, full = 0;
    if (nh > 64) nh = 64;
    for (h = 0; h < nh && !full; ++h) {
        PROCESS_HEAP_ENTRY e;
        if (!hs[h] || !HeapLock(hs[h])) continue;
        memset(&e, 0, sizeof e);
        __try {  // (no allocation and no logging while the heap is locked)
            while (HeapWalk(hs[h], &e)) {
                unsigned lo = 0, hi = 0;
                if (e.wFlags & PROCESS_HEAP_REGION) {
                    lo = (unsigned)(ULONG_PTR)e.Region.lpFirstBlock, hi = lo + e.Region.dwCommittedSize;
                } else if ((e.wFlags & PROCESS_HEAP_ENTRY_BUSY) && e.cbData >= CHE_HEAP_BIG) {
                    lo = (unsigned)(ULONG_PTR)e.lpData, hi = lo + e.cbData;
                }
                if (hi <= lo) continue;
                if (n >= CHE_HEAP_MAX) {
                    full = 1;
                    break;
                }
                t[n].lo = lo, t[n].hi = hi, ++n;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        HeapUnlock(hs[h]);
    }
    memcpy(g_cheHeap, t, (size_t)n * sizeof t[0]);
    g_cheHeapN = n;
    g_cheHeapFull = full;
    ++g_cheHeapRefreshes;
}
// 1 = [va, va + len) lies inside one committed heap range (the list as it is; built once, then again on a miss when CheHeapDue)
static int CheInHeap(unsigned va, unsigned len)
{
    DWORD now;
    if (CheInRanges(g_cheHeap, g_cheHeapN, va, len)) {
        g_cheHeapUseless = 0;
        return 1;
    }
    now = GetTickCount();
    if (!now) now = 1;
    if (!CheHeapDue(now, g_cheHeapT, g_cheHeapUseless)) return 0;
    g_cheHeapT = now;
    CheHeapRefresh();
    if (CheInRanges(g_cheHeap, g_cheHeapN, va, len)) {
        g_cheHeapUseless = 0;
        return 1;
    }
    if (g_cheHeapUseless < 3) ++g_cheHeapUseless;
    return 0;
}
static int CheClass(DWORD type) { return type == MEM_PRIVATE ? CHEM_PRIVATE : type == MEM_IMAGE ? CHEM_IMAGE : type == MEM_MAPPED ? CHEM_MAPPED : CHEM_OTHER; }
static int CheMemWritable(void *ctx, unsigned va, unsigned len)  // writable game data only (cheats_sim.h CheTargetOk): the exe's data sections or the process heaps (v3.69 fix 2)
{
    CheRange deny[4];
    int nDeny;
    unsigned p = va;
    const unsigned end = va + len;
    (void)ctx;
    if (!len || end < va) return 0;
    CheDeny(deny, &nDeny);
    while (p < end) {  // every region the bytes touch must be fine (the type of each, not only the first)
        MEMORY_BASIC_INFORMATION mbi;
        unsigned rend;
        if (!VirtualQuery((LPCVOID)(ULONG_PTR)p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT) return 0;
        if ((mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY))) return 0;  // (no executable page, no read-only page)
        rend = (unsigned)((ULONG_PTR)mbi.BaseAddress + mbi.RegionSize);
        if (!rend || rend > end) rend = end;
        if (mbi.Type == MEM_PRIVATE && !CheInHeap(p, rend - p)) return 0;  // v3.69 fix 2 (CHE-004): private memory only inside a process heap
        if (!CheTargetOk(CheClass(mbi.Type), p, rend - p, g_cheRg, g_cheRgN, deny, nDeny, g_cheHeap, g_cheHeapN)) return 0;
        p = rend;
    }
    return 1;
}
static const CheMem kCheMem = { CheMemRead, CheMemWritable, NULL };

// ---------------------------------------------------------------- the files
static int CheReadFile(const char *path, char *out, DWORD cap, DWORD *got)  // 1 = read, 0 = none, -1 = over the cap
{
    HANDLE f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);  // v3.72 UN372: a pack folder may be Cyrillic
    DWORD size, n = 0;
    *got = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    size = GetFileSize(f, NULL);
    if (size == INVALID_FILE_SIZE || size > cap) {
        CloseHandle(f);
        return -1;
    }
    if (!ReadFile(f, out, size, &n, NULL)) n = 0;
    CloseHandle(f);
    *got = n;
    return 1;
}
static int CheSameDef(const CheCheat *a, const CheCheat *b)  // the same cheat (so its run state is kept across a re-read)
{
    return a->layer == b->layer && a->status == b->status && a->kind == b->kind && a->type == b->type && a->on == b->on && a->usePtr == b->usePtr &&
           a->nOff == b->nOff && a->at == b->at && !memcmp(a->off, b->off, sizeof a->off) && !memcmp(a->bytes, b->bytes, 4) && !strcmp(a->name, b->name);
}
static void CheDesc(const CheCheat *c, char *buf, size_t n) { CheDescribe(c, buf, n); }

// CuInit and CuRescanNow (custom.inc), the game thread: read every layer's cheats.ini again and swap the table
static void CheReload(const char *why)
{
    static CheCheat nt[CHE_TOTAL];
    static char text[CHE_FILE_MAX + 8];
    CheRun nr[CHE_TOTAL];
    int n = 0, dropped = 0, files = 0, k, i, j, bad = 0, ok = 0, onN = 0;
    DWORD hash = 2166136261u;
    char ini[MAX_PATH], line[360];
    if (!g_cheLockOk) {
        InitializeCriticalSection(&g_cheLock);
        g_cheLockOk = 1;
    }
    if (g_exe != (HMODULE)0x400000 || g_cheDead) return;
    if (!g_cuInitDone && !why) return;
    if (!g_cheRowKeep)
        g_cheEnabled = 1;  // v3.74 PACKS374 (A5): [Custom] Cheats is ignored (left in the ini): the active pack's cheats marked on run
#ifndef CHE_NO_SECTIONS  // (test\cheats_scan_test.c sets its own ranges)
    CheReadSections();
#endif
    memset(nt, 0, sizeof nt);
    if (g_cuEnabled && g_cuLayerN) {
        for (k = g_cuLooseOff ? 1 : 0; k < g_cuLayerN; ++k) {  // v3.74 PACKS374: not the loose cheats.ini once [Content] Pack exists
            char dir[MAX_PATH];
            DWORD got = 0;
            int r, added;
            if (!CuJoin(dir, sizeof dir, g_cuLayer[k].dir, "cheats") || !CuJoin(ini, sizeof ini, dir, "cheats.ini")) continue;
            r = CheReadFile(ini, text, CHE_FILE_MAX, &got);
            if (r == 0) continue;
            ++files;
            if (r < 0) {
                Log("cheats: %s: refused: the file is over 64 KB", CuRel(ini));
                HsNoteFile("cheats", k, "cheats.ini", ini, "refused", "the file is over 64 KB");  // v3.70 MERGE (handshake.inc)
                hash = (hash ^ (DWORD)k) * 16777619u;
                ++bad;
                continue;
            }
            added = CheParse(text, got, k, nt, &n, CHE_TOTAL, g_cheRg, g_cheRgN, &dropped);
            (void)added;
        }
        CheResolveOverlaps(nt, n);
    }
    for (i = 0; i < n; ++i) {
        const CheCheat *c = &nt[i];
        if (c->status != CHE_OK) {
            ++bad;
            hash = (hash ^ (DWORD)(c->status * 131 + c->line)) * 16777619u;
            for (j = 0; c->name[j]; ++j) hash = (hash ^ (BYTE)c->name[j]) * 16777619u;
        } else {
            ++ok;
            onN += c->on != 0;
        }
    }
    if (dropped) {
        bad += dropped;
        hash = (hash ^ (DWORD)dropped) * 16777619u;
    }
    if (!g_cheLockOk) return;
    EnterCriticalSection(&g_cheLock);
    memset(nr, 0, sizeof nr);
    for (i = 0; i < n; ++i)  // a cheat that is unchanged keeps its run state; a changed or removed one is removed (below)
        for (j = 0; j < g_cheN; ++j)
            if (g_cheRun[j].active && CheSameDef(&g_cheT[j], &nt[i])) {
                nr[i] = g_cheRun[j];
                g_cheRun[j].active = 0;
                break;
            }
    for (j = 0; j < g_cheN; ++j)
        if (g_cheRun[j].active) {
            CheDesc(&g_cheT[j], line, sizeof line);
            Log("cheats: %s (%s) removed: the cheats.ini changed (%s)%s", line, CheLayerName(g_cheT[j].layer), why ? why : "start",
                g_cheT[j].kind == CHEK_FREEZE ? "; the last value stays" : "");
        }
    memcpy(g_cheT, nt, sizeof g_cheT);
    memcpy(g_cheRun, nr, sizeof g_cheRun);
    g_cheN = n;
    g_cheFiles = files;
    g_cheRefused = bad;
    LeaveCriticalSection(&g_cheLock);
    if (hash != g_cheRefHash) {  // the refusals: once per list
        g_cheRefHash = hash;
        for (i = 0; i < n; ++i)
            if (nt[i].status != CHE_OK && LogQuota(&g_cheLogQ, 80))
                Log("cheats: %s\\cheats\\cheats.ini line %d [Cheat.%s]: refused: %s", CheLayerName(nt[i].layer), nt[i].line, nt[i].name,
                    CheReason(nt[i].status));
        if (dropped) Log("cheats: %d more cheat(s) refused: %s", dropped, CheReason(CHE_TOO_MANY));
    }
    if (g_cuEnabled || n || files)
        Log("cheats: %d cheats.ini file(s), %d cheat(s): %d usable (%d with on=1), %d refused; Your Cheats %s%s; writable data of the exe: %d range(s)%s%s",
            files, n, ok, onN, bad, g_cheEnabled ? "On" : "Off", g_cuEnabled ? "" : " (Your Content is Off: no cheat runs)", g_cheRgN,
            why ? "; re-read " : "", why ? why : "");
}

// ---------------------------------------------------------------- Gameplay > Your Cheats ([Custom] Cheats): the switch
static int CheSetEnabled(int on, const char *from)
{
    const int was = g_cheEnabled != 0;
    int saved = 0;
    on = on != 0;
    if (on == was) return 0;
    g_cheEnabled = on;
    if (!g_iniFallback) saved = WritePrivateProfileStringA("Custom", "Cheats", on ? "1" : "0", g_iniPath) != 0;
    g_cheRowKeep = !saved;
    Log("cheats: Your Cheats %s (was %s; %s): %s%s", on ? "On" : "Off", was ? "On" : "Off", from ? from : "?",
        on ? "the cheats with on=1 in cheats.ini start at the next game tick" : "the running cheats are removed at the next game tick (a freeze stops; the last value stays)",
        g_iniFallback ? "; SH4Refined.ini is not writable: for this session only" : !saved ? "; could not be saved in SH4Refined.ini: for this session only" : "");
    return 1;
}

// ---------------------------------------------------------------- the tick (quicksave.inc QsTick, the 0x4EF982 dispatcher, last)
static void CheTickBody(void)
{
    const int want = g_cheEnabled && g_cuEnabled && g_cuInitDone && !g_cheDead;
    int i;
    CheRange dest[CHE_TOTAL];  // v3.69 fix 1 (CHE-002): this tick's resolved destinations, in the layers' order
    unsigned char live[CHE_TOTAL];
    if (!g_cheLockOk) return;
    if (g_cheMainStack.hi <= g_cheMainStack.lo) {  // the game thread's stack, remembered once (the dispatcher's thread)
        const NT_TIB *tib = (const NT_TIB *)NtCurrentTeb();
        g_cheMainStack.lo = (unsigned)(ULONG_PTR)tib->StackLimit, g_cheMainStack.hi = (unsigned)(ULONG_PTR)tib->StackBase;
    }
    EnterCriticalSection(&g_cheLock);
    memset(live, 0, sizeof live);
    if (CheRearmDue(g_rsGen, &g_cheGen)) {  // v3.69 fix 2 (audit D2): a New Game / load / quick load / continue: the loaded globals replaced our value
        int again = 0;
        for (i = 0; i < g_cheN; ++i)
            if (g_cheRun[i].active && g_cheRun[i].applied && g_cheT[i].kind == CHEK_VALUE) g_cheRun[i].applied = 0, ++again;
        if (again) Log("cheats: %d value cheat(s) written again after a New Game / load / quick load / continue (the loaded game replaced the value)", again);
    }
    for (i = 0; i < g_cheN; ++i) {
        CheCheat *c = &g_cheT[i];
        CheRun *r = &g_cheRun[i];
        const int run = want && c->status == CHE_OK && c->on && (c->kind == CHEK_VALUE || c->kind == CHEK_FREEZE);
        unsigned at = 0;
        int res, clash = 0;
        char d[360];
        if (!run) {
            if (r->active) {
                CheDesc(c, d, sizeof d);
                Log("cheats: %s (%s) removed (%s)%s", d, CheLayerName(c->layer), g_cheDead ? "cheats stopped after a fault" : !g_cheEnabled ? "Your Cheats Off" : !g_cuEnabled ? "Your Content Off" : "no longer on",
                    c->kind == CHEK_FREEZE ? "; the last value stays" : "");
                memset(r, 0, sizeof *r);
            }
            continue;
        }
        if (!r->active) {
            r->active = 1;
            CheDesc(c, d, sizeof d);
            Log("cheats: %s (%s) on: %s", d, CheLayerName(c->layer), c->kind == CHEK_FREEZE ? "written at every game tick" : "written once");
        }
        if (c->kind == CHEK_VALUE && r->applied) {  // (written once: its bytes still have priority over a later cheat's)
            dest[i].lo = r->lastAt, dest[i].hi = r->lastAt + (unsigned)c->size, live[i] = 1;
            continue;
        }
        __try {
            res = CheResolve(c, &kCheMem, &at);
            if (res == CHER_OK) {
                clash = CheDestClash(dest, live, i, at, (unsigned)c->size);  // v3.69 fix 1 (CHE-002): checked before the write
                if (!clash && memcmp((const void *)(ULONG_PTR)at, c->bytes, (size_t)c->size)) memcpy((void *)(ULONG_PTR)at, c->bytes, (size_t)c->size);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            CheDesc(c, d, sizeof d);
            Log("cheats: %s faulted (code %08lX): stopped", d, (unsigned long)GetExceptionCode());
            c->on = 0;  // (until the next read of the file)
            memset(r, 0, sizeof *r);
            if (++g_cheFaults >= 3) {
                g_cheDead = 1;
                Log("cheats: 3 faults: all cheats off for this session");
            }
            continue;
        }
        if (res != CHER_OK) {
            if (r->why != res + 1 && r->logs < 6) {  // a refusal of the moment, once per reason (a chain waiting for a room is normal)
                ++r->logs;
                CheDesc(c, d, sizeof d);
                LogV("cheats: %s waits: %s", d, CheResolveWhy(res));
            }
            r->why = res + 1;
            continue;
        }
        r->why = 0;
        {   // v3.69 fix 1 (CHE-002): a destination that overlaps an earlier (higher-priority) cheat's was not written (above) while it does
            if (clash) {
                if ((r->ovWith != clash || r->ovAt != at) && LogQuota(&g_cheLogQ, 80)) {
                    CheDesc(c, d, sizeof d);
                    Log("cheats: %s (%s) is not written: its address 0x%08X overlaps [Cheat.%s] (%s), which has priority", d, CheLayerName(c->layer), at,
                        g_cheT[clash - 1].name, CheLayerName(g_cheT[clash - 1].layer));
                }
                r->ovWith = clash, r->ovAt = at;
                continue;
            }
            if (r->ovWith) {
                if (LogQuota(&g_cheLogQ, 80)) {
                    CheDesc(c, d, sizeof d);
                    Log("cheats: %s (%s) no longer overlaps [Cheat.%s]: written again", d, CheLayerName(c->layer), g_cheT[r->ovWith - 1].name);
                }
                r->ovWith = 0, r->ovAt = 0;
            }
            dest[i].lo = at, dest[i].hi = at + (unsigned)c->size, live[i] = 1;
        }
        if (r->lastAt != at && r->logs < 12) {
            ++r->logs;
            CheDesc(c, d, sizeof d);
            Log("cheats: %s: writing to 0x%08X", d, at);
        }
        r->lastAt = at;
        r->applied = 1;
    }
    LeaveCriticalSection(&g_cheLock);
}
static void CheTick(void)  // its own __try: a fault here is a bug in the lock or the table, never the game's
{
    __try {
        if (g_cheN) CheTickBody();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_n;
        if (!s_n++) Log("cheats: the tick faulted (code %08lX): cheats off", (unsigned long)GetExceptionCode());
        g_cheDead = 1;  // (the lock may be held: CheReload does nothing from now on)
        g_cheN = 0;
    }
}
