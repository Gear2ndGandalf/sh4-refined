// v3.100.1 PARK: native test of src\keptfile.inc + keptfile_sim.h (test\build_keptfile_test.cmd). The stock exe (SH4Decomp orig\sh4.exe,
// read only) is laid out at its own addresses in this program and its OWN code runs: the memory block 0x552000 / 0x5520A0 / 0x552080
// with its memmove, the file slots 0x5730B0 / 0x572F60 / 0x573380, the lists of the Direct3D objects 0x416B80 / 0x416C60 / 0x4172C0 /
// 0x417330 / 0x416540 (real red-black trees). Stood in for: operator new / delete, and the Direct3D objects (Release counted; it
// spoils eax, ecx and edx as a real one may). Without the hook the game's damage must be there (the scenes are real); with it no
// byte of a kept file may change, every holder of a released object must be 0, and no object is released twice or left over.
// Usage: keptfile_test.exe [stock]   (stock = the scenes without the hook count as failures: v3.100.0's behaviour)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define EXE "sh4.exe"
#define D(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define B(a) ((BYTE *)(ULONG_PTR)(a))

static int g_bad, g_n, g_logs, g_anoms;
static char g_last[700];
static void Say(const char *f, va_list a) { _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a); }
static void Log(const char *f, ...) { va_list a; ++g_logs; va_start(a, f), Say(f, a), va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anoms; va_start(a, f), Say(f, a), va_end(a); }
static void Chk(int ok, int line, const char *f, ...)
{
    va_list a;
    ++g_n;
    if (ok || ++g_bad >= 40) return;
    printf("FAIL line %d: ", line);
    va_start(a, f), vprintf(f, a), va_end(a), printf("   (last log: %s)\n", g_last);
}
#define T(c, ...) Chk((c) != 0, __LINE__, __VA_ARGS__)

// ---- what the mod gives keptfile.inc
#include "../src/stockhash_sim.h"
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return StockHashOk((const void *)(ULONG_PTR)s->va, s->len, s->md5); }
static int g_pokes, g_failAt;  // the failAt-th write fails (0 = none)
static int Poke(DWORD va, const void *bytes, int len)
{
    if (++g_pokes == g_failAt) return 0;
    memcpy((void *)(ULONG_PTR)va, bytes, len);
    return 1;
}
static int PokeBranch(DWORD va, BYTE op, const void *to, int len)
{
    BYTE b[32];
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    memset(b, 0x90, sizeof b);
    b[0] = op;
    memcpy(b + 1, &rel, 4);
    return Poke(va, b, len);
}
static char g_iniPath[] = "x.ini";
static int g_iniOn, g_pe, g_hers;
static UINT T_Ini(const char *sec, const char *key, INT def, const char *path)
{
    (void)path;
    T(!strcmp(sec, "Fixes") && !strcmp(key, "KeptFileGuard") && def == 1, "the hidden key is [Fixes] KeptFileGuard, default 1");
    return (UINT)g_iniOn;
}
static int RmPeHook(DWORD va) { return g_pe && *B(va) == 0xE9 && g_hers; }
#define GetPrivateProfileIntA T_Ini
#include "../src/keptfile.inc"

// ---- the game at its own addresses
static BYTE *g_file;
static DWORD g_fileN, g_textVa, g_textN;
// operator new / delete of the lists' nodes, and the Direct3D objects
typedef struct { void **vt; int freed; } Res;
#define NRES 60000
static Res g_res[NRES];
static int g_resN, g_nodes, g_twice;
static void *__cdecl FkNew(size_t n) { ++g_nodes; return malloc(n); }
static void __cdecl FkDelete(void *p) { --g_nodes; free(p); }
static void __cdecl Released(Res *r) { if (r->freed++) ++g_twice; }
static __declspec(naked) void FkRelease(void)
{
    __asm {
        push dword ptr [esp + 4]
        call Released
        add esp, 4
        xor eax, eax
        mov ecx, 0BAD0BAD1h
        mov edx, 0BAD0BAD3h
        ret 4
    }
}
static void *g_vt[3] = { NULL, NULL, (void *)FkRelease };
static const struct { DWORD va; void *fn; } kFake[] = { { 0x5761C2, FkNew }, { 0x5761BD, FkDelete } };
static void Jump(DWORD va, const void *to) { *B(va) = 0xE9, D(va + 1) = (DWORD)(ULONG_PTR)to - (va + 5); }
static void GameFresh(int fakes)
{
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(g_file + *(DWORD *)(g_file + 0x3C));
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    int i;
    memset((void *)0x400000, 0, nt->OptionalHeader.SizeOfImage);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const DWORD n = s[i].SizeOfRawData < s[i].Misc.VirtualSize ? s[i].SizeOfRawData : s[i].Misc.VirtualSize;
        memcpy(B(0x400000 + s[i].VirtualAddress), g_file + s[i].PointerToRawData, n);
        if (!memcmp(s[i].Name, ".text", 6)) g_textVa = 0x400000 + s[i].VirtualAddress, g_textN = n;
    }
    for (i = 0; fakes && i < (int)(sizeof kFake / sizeof kFake[0]); ++i) Jump(kFake[i].va, kFake[i].fn);
    FlushInstructionCache(GetCurrentProcess(), (void *)0x400000, g_textN + 0x1000);
}
static void GuardFresh(void)  // the module as the dll starts
{
    g_kfgDecision = KFD_OFF, g_kfgCleared = g_kfgKept = g_kfgAt = 0;
    g_pokes = g_failAt = 0, g_logs = g_anoms = 0, g_last[0] = 0;
    g_iniOn = 1, g_pe = g_hers = 0;
}

// ---- the lists, the memory block, the file slots
typedef struct Node { struct Node *l, *p, *r; Res *res; Res **holder; BYTE color, nil; } Node;
typedef struct { DWORD alloc; Node *head; DWORD size; Node *it; } Map;
typedef struct { DWORD id, addr, size, parked, used; } Slot;
static Map *const kMap[3] = { (Map *)0xED5794, (Map *)0xED5774, (Map *)0xED57A4 };  // index buffers, textures, vertex buffers
static Slot *const kSlot = (Slot *)0x13D1BF0;
#define NBLOCK 0x100000  // tight, as the game's own: the last place's kept files reach down into the next place's way
static __declspec(align(128)) BYTE g_block[NBLOCK];
static Node g_head[3];
static DWORD g_seed;
static DWORD Rnd(DWORD n) { g_seed = g_seed * 1103515245 + 12345; return (g_seed >> 12) % n; }
static void World(int hook)  // the game before the first room; hook: 0 none, 1 ours, 2 hers
{
    int i;
    void HersStub(void);
    GameFresh(1), GuardFresh();
    for (i = 0; i < 3; ++i) {
        memset(&g_head[i], 0, sizeof g_head[i]);
        g_head[i].l = g_head[i].p = g_head[i].r = &g_head[i], g_head[i].color = g_head[i].nil = 1;
        kMap[i]->alloc = 0, kMap[i]->head = &g_head[i], kMap[i]->size = 0, kMap[i]->it = NULL;
    }
    memset(kSlot, 0, 128 * sizeof(Slot)), memset(g_block, 0, sizeof g_block);
    D(0x11B6000) = D(0x11B6004) = (DWORD)(ULONG_PTR)g_block, D(0x11B6008) = (DWORD)(ULONG_PTR)(g_block + sizeof g_block);
    g_resN = g_nodes = g_twice = 0;
    if (hook == 2) g_pe = g_hers = 1, PokeBranch(0x4173BE, 0xE9, HersStub, 11);
    if (hook) KfgInstall();
    FlushInstructionCache(GetCurrentProcess(), (void *)0x417000, 0x1000);
}
// Playable Eileen v1.47.0's S88 PARK (her stub and what it does; read 2026-12-28)
static void __cdecl HersHolder(void **holder, void *res) { if (*holder == res) *holder = NULL; }
__declspec(naked) void HersStub(void)
{
    __asm {
        mov eax, [esi]
        push dword ptr [eax + 0Ch]
        push dword ptr [eax + 10h]
        call HersHolder
        add esp, 8
        push 4173C9h
        ret
    }
}
static Res *Make(int list, BYTE *holder)  // as 0x417410 / 0x417480 / 0x4174F0: the pointer into the holder, then the list's own insert
{
    struct { Res *k; Res **v; } pr;
    struct { Node *n; DWORD ok; } res = { 0, 0 };
    Map *const m = kMap[list];
    Res *r = &g_res[g_resN++];
    r->vt = g_vt, r->freed = 0;
    *(Res **)holder = r, pr.k = r, pr.v = (Res **)holder;
    __asm {
        lea eax, pr
        push eax
        lea eax, res
        push eax
        mov ecx, m
        mov eax, 416B80h
        call eax
    }
    T(res.ok & 1, "the list took the object");
    return r;
}
static char *Alloc(DWORD n) { return ((char *(__cdecl *)(DWORD))0x552000)(n); }
static int Park(void *mark) { return ((int(__cdecl *)(void *))0x5520A0)(mark); }
static int Unpark(Slot *s)
{
    int r;
    __asm {
        push ebx
        mov ebx, s
        mov eax, 573380h
        call eax
        pop ebx
        mov r, eax
    }
    return r;
}
static Node *Next(Node *n)
{
    if (!n->r->nil) { for (n = n->r; !n->l->nil; n = n->l) {} return n; }
    while (!n->p->nil && n == n->p->r) n = n->p;
    return n->p;
}
// every entry of the lists names a living object, and its holder still names that object (what a draw would use)
static int ListsGood(void)
{
    int i, bad = 0;
    for (i = 0; i < 3; ++i) {
        Node *n = kMap[i]->head->l;
        DWORD k = 0;
        for (; !n->nil; n = Next(n), ++k) bad += n->res->freed != 0 || *n->holder != n->res;
        bad += k != kMap[i]->size;
    }
    return !bad;
}

// ---- one move by hand: registers, the count, which holders become 0
static volatile DWORD c_ecx, c_a[3], c_esp0, c_esp1, c_eax, c_rbx, c_rsi, c_rdi, c_rbp, c_fl;
static __declspec(naked) void CallMove(void)  // thiscall 0x417330(start, end, delta)
{
    __asm {
        pushad
        mov c_esp0, esp
        mov ebx, 11111111h
        mov esi, 22222222h
        mov edi, 33333333h
        mov ebp, 44444444h
        push dword ptr [c_a + 8]
        push dword ptr [c_a + 4]
        push dword ptr [c_a + 0]
        mov ecx, c_ecx
        mov eax, 417330h
        call eax
        mov c_eax, eax
        mov c_rbx, ebx
        mov c_rsi, esi
        mov c_rdi, edi
        mov c_rbp, ebp
        mov c_esp1, esp
        pushfd
        pop c_fl
        mov esp, c_esp0
        popad
        ret
    }
}
static DWORD Move(int list, BYTE *start, BYTE *end, int delta)
{
    c_ecx = (DWORD)(ULONG_PTR)kMap[list], c_a[0] = (DWORD)(ULONG_PTR)start, c_a[1] = (DWORD)(ULONG_PTR)end, c_a[2] = (DWORD)delta;
    CallMove();
    T(c_rbx == 0x11111111 && c_rsi == 0x22222222 && c_rdi == 0x33333333 && c_rbp == 0x44444444 && c_esp0 == c_esp1 && !(c_fl & 0x400),
      "0x417330: ebx, esi, edi, ebp, esp and the direction flag are kept");
    return c_eax;
}
// the bytes 0x4173BE to 0x4173C8 alone: what the code after them gets
static volatile DWORD s_out[8];  // volatile: written by asm the compiler does not follow
static DWORD s_esp;
static Node *volatile s_cur;
static __declspec(naked) void Caught(void)
{
    __asm {
        mov s_out[0], eax
        mov s_out[4], ecx
        mov s_out[8], ebx
        mov s_out[12], esi
        mov s_out[16], edi
        mov s_out[20], ebp
        mov s_out[24], esp
        mov esp, s_esp
        popad
        ret
    }
}
static __declspec(naked) void Piece(void)
{
    __asm {
        pushad
        mov s_esp, esp
        mov ebx, 11111111h
        lea esi, s_cur
        mov edi, 33333333h
        mov ebp, 44444444h
        mov eax, 4173BEh
        jmp eax
    }
}
static void TestPiece(int hook)
{
    DWORD out[2][8];
    int i, k, same;
    for (same = 0; same < 2; ++same)
        for (i = 0; i < 2; ++i) {
            static Node n;
            Res r = { g_vt, 1 };
            Res *holder = same ? &r : (Res *)0x3F8CCCCD;
            World(i ? hook : 0);
            n.res = &r, n.holder = &holder, s_cur = &n;
            Jump(0x4173C9, Caught);
            Piece();
            for (k = 0; k < 8; ++k) out[i][k] = s_out[k];
            T(s_cur == &n && ((i && hook == 2) || (s_out[0] == (DWORD)(ULONG_PTR)&n && s_out[1] == (DWORD)(ULONG_PTR)&holder)),
              "%s: the cursor stays; eax = the node, ecx = its holder (not so with her stub: both are loaded anew before they are read)", i ? "hook" : "stock");
            T(holder == (i && !same ? (Res *)0x3F8CCCCD : NULL), "%s, the holder %s", i ? "hook" : "stock", same ? "still names the object: 0" : "was overwritten");
            for (k = 2; i && k < 7; ++k) T(out[0][k] == out[1][k], "register %d (ebx esi edi ebp esp) as in the stock code", k - 2);
        }
}
static void TestByHand(int hook)
{
    static const DWORD kFloat = 0x3F8CCCCD;
    int i, list;
    for (list = 0; list < 3; ++list) {
        BYTE *const from = g_block + 0x8000, *const to = g_block + 0x4000;
        Res *own, *gone[4], *far_;
        World(hook);
        for (i = 0; i < 4; ++i) gone[i] = Make(list, to + 0x100 + 0x40 * i);  // four objects of the file that is in the way
        own = Make(list, from + 0x500);                                        // one of the file that moves
        far_ = Make(list, g_block + 0x20000);                                  // one of a file far away
        // (nothing was copied yet: holders 0 and 1 still name their objects; 2 and 3 are overwritten by the file's own numbers)
        *(DWORD *)(to + 0x180) = *(DWORD *)(to + 0x1C0) = kFloat;
        *(Res **)(to + 0x500) = own;                                           // the copy of its own holder
        T(Move(list, from, from + 0x1000, -0x4000) == 5, "five released in one move (%lu)", c_eax);
        T(!*(DWORD *)(to + 0x100) && !*(DWORD *)(to + 0x140), "holders that were not overwritten become 0, as in the game");
        T(*(DWORD *)(to + 0x180) == kFloat && *(DWORD *)(to + 0x1C0) == kFloat, "holders that were overwritten stay as the file has them");
        T(!*(DWORD *)(to + 0x500) && own->freed == 1, "the moved file's own object: released, its holder 0");
        T(gone[0]->freed == 1 && gone[1]->freed == 1 && gone[2]->freed == 1 && gone[3]->freed == 1, "each released once");
        T(!far_->freed && *(Res **)(g_block + 0x20000) == far_ && kMap[list]->size == 1 && g_nodes == 1 && ListsGood(), "the list keeps only the one far away");
        if (hook == 1) T(g_kfgKept == 2 && g_kfgCleared == 3 && g_kfgAt >= (DWORD)(ULONG_PTR)to, "counted: 2 left out, 3 made (%lu, %lu)", g_kfgKept, g_kfgCleared);
    }
}

// ---- play: places with files of their own and shared ones, kept, moved, taken back, by the game's own code
#define NFILE 40
typedef struct { DWORD id, size, nh, at[12], list[12], seed; } File;
static File g_f[NFILE];
static BYTE g_want[0x20000];
static void Body(const File *f, BYTE *to)  // the file as it is on the disk: no zero dword, holders 0
{
    DWORD s = f->seed, i;
    for (i = 0; i < f->size; i += 4) s = s * 1664525 + 1013904223, *(DWORD *)(to + i) = s | 0x01010101;
    for (i = 0; i < f->nh; ++i) *(DWORD *)(to + f->at[i]) = 0;
}
static Slot *Find(DWORD id) { int i; for (i = 0; i < 128; ++i) if (kSlot[i].id == id) return &kSlot[i]; return NULL; }
static int Damage(int *badHolder)  // dwords of the files in memory that are not the file's
{
    int i, n = 0;
    DWORD k, h;
    for (i = 0; i < NFILE; ++i) {
        const Slot *s = Find(g_f[i].id);
        if (!s) continue;
        Body(&g_f[i], g_want);
        for (h = 0; h < g_f[i].nh; ++h) {
            DWORD *p = (DWORD *)(ULONG_PTR)(s->addr + g_f[i].at[h]);
            if (*p && ((Res *)(ULONG_PTR)*p < g_res || (Res *)(ULONG_PTR)*p >= g_res + g_resN || ((Res *)(ULONG_PTR)*p)->freed)) ++*badHolder;
            *(DWORD *)(g_want + g_f[i].at[h]) = *p;
        }
        for (k = 0; k < g_f[i].size; k += 4) n += *(DWORD *)(g_want + k) != *(DWORD *)(ULONG_PTR)(s->addr + k);
    }
    return n;
}
static int g_taken, g_damMoves;
static int Play(int hook, DWORD seed, int places)
{
    int dam = 0, was, bad = 0, i, k, p;
    char *mark;
    World(hook);
    g_seed = seed, g_taken = g_damMoves = 0;
    for (i = 0; i < NFILE; ++i) {
        File *f = &g_f[i];
        f->id = 0xF000F001 + i, f->size = 0x800 * (4 + Rnd(50)), f->seed = seed ^ (i * 0x9E3779B9), f->nh = 2 + Rnd(11);
        for (k = 0; k < (int)f->nh; ++k) f->at[k] = 4 * (1 + k * (f->size / 4 / 12) + Rnd(f->size / 4 / 12 - 2)), f->list[k] = Rnd(3);
    }
    mark = Alloc(0x1234);
    mark = Alloc(0);
    for (p = 0; p < places; ++p) {
        const int n = 3 + Rnd(8), first = Rnd(NFILE);
        for (i = 0; i < n; ++i) {
            File *f = &g_f[(first + i * i) % NFILE];
            Slot *s = Find(f->id);
            if (s && !s->parked) continue;
            if (s && Unpark(s)) ++g_taken;
            else {
                char *at = Alloc(f->size);
                if (!at) break;  // the block is full: a smaller place
                s = Find(1);  // as the game's own (0x572EC0): a free slot
                if (!s) s = Find(0);
                s->id = f->id, s->addr = (DWORD)(ULONG_PTR)at, s->size = f->size, s->parked = s->used = 0;
                Body(f, (BYTE *)at);
            }
            for (k = 0; k < (int)f->nh; ++k)  // made at the first draw, where the holder is 0
                if (Rnd(4) && !*(DWORD *)(ULONG_PTR)(s->addr + f->at[k])) Make(f->list[k], (BYTE *)(ULONG_PTR)(s->addr + f->at[k]));
        }
        was = Damage(&bad);
        Park(mark);
        i = Damage(&bad);
        if (i > was) dam += i - was, ++g_damMoves;
        if (hook) T(ListsGood(), "after place %d: every entry of the lists names a living object that its holder names", p);
    }
    T(!bad, "no holder in a kept file names a released object (%d)", bad);
    ((void(__cdecl *)(void))0x552080)();                      // the whole block is given back: the lists release what is left
    for (i = 0, k = 0; i < g_resN; ++i) k += g_res[i].freed != 1;
    T(!k && !g_twice && !g_nodes && !kMap[0]->size && !kMap[1]->size && !kMap[2]->size, "%d objects: each released exactly once, the lists empty (%d wrong, %d twice, %d nodes)",
      g_resN, k, g_twice, g_nodes);
    return dam;
}
static void TestPlay(int stock)
{
    int s, all = 0, hers = 0, moves = 0;
    for (s = 1; s <= 40; ++s) {
        const int d = Play(0, s * 7919, 60);
        all += d, moves += g_damMoves;
        if (stock) T(!d, "v3.100.0: play %d: %d dwords of kept files damaged in %d moves", s, d, g_damMoves);
        else {
            DWORD kept;
            T(!Play(1, s * 7919, 60), "play %d: with the hook no byte of a kept file changes", s);
            kept = g_kfgKept;
            T(d <= (int)kept && g_taken > 0, "play %d: %d damaged before, %lu writes left out, %d files taken back", s, d, kept, g_taken);
            hers += Play(2, s * 7919, 60);
        }
    }
    printf("  40 plays of 60 places: the stock game damages %d dwords of kept files in %d moves\n", all, moves);
    T(all > 100 && !hers, "the game's fault is there without a hook (%d); with Playable Eileen's own none (%d)", all, hers);
}

// nothing in the exe jumps into the middle of the overwritten bytes
static void TestNoEntry(void)
{
    DWORD i, hits = 0, abs = 0;
    GameFresh(0);
    for (i = 0; i + 6 < g_textN; ++i) {
        const BYTE *p = B(g_textVa + i);
        const DWORD va = g_textVa + i;
        DWORD to = 0;
        if (*p == 0xE8 || *p == 0xE9) to = va + 5 + *(const DWORD *)(p + 1);
        else if (*p == 0x0F && (p[1] & 0xF0) == 0x80) to = va + 6 + *(const DWORD *)(p + 2);
        hits += to >= 0x4173BE && to <= 0x4173C8;
        to = (*p & 0xF0) == 0x70 || *p == 0xEB ? va + 2 + (DWORD)(int)(signed char)p[1] : 0;
        hits += to >= 0x4173BE && to <= 0x4173C8;
    }
    for (i = 0x401000; i < 0x680000; ++i) abs += D(i) >= 0x4173BE && D(i) <= 0x4173C8;
    T(!hits && !abs, "no jump, call or table points at or into the overwritten bytes (%lu, %lu)", hits, abs);
}

// ---- who has the place
static BYTE g_was[212];
static void Remember(void) { memcpy(g_was, B(0x417330), 212), g_pokes = g_logs = 0; }
static int Untouched(void) { return !memcmp(g_was, B(0x417330), 212) && !g_pokes; }
static void Fresh(void) { GameFresh(0), GuardFresh(); }
static int HerExpect(void) { return !memcmp(B(0x4173BE), "\x8b\x06\x8b\x48\x10\xc7\x01\0\0\0\0", 11); }  // her byte check
static void TestOwner(void)
{
    int i;
    void HersStub(void);
    for (i = 0; i < 2; ++i) {
        Fresh(), g_pe = i, Remember(), KfgInstall();
        T(g_kfgDecision == KFD_OURS && *B(0x4173BE) == 0xE9 && *B(0x4173C3) == 0x90 && *B(0x4173C8) == 0x90 && g_pokes == 1 && g_logs == 1 &&
          !memcmp(g_was, B(0x417330), 0x8E) && !memcmp(g_was + 0x99, B(0x4173C9), 212 - 0x99), "%s: ours, 11 bytes, one line",
          i ? "she is loaded and has not patched (she comes later, or an older one)" : "without her");
        T(!HerExpect(), "... and when she comes later her byte check fails: she stays out");
    }
    Fresh(), g_pe = g_hers = 1, PokeBranch(0x4173BE, 0xE9, HersStub, 11), Remember(), KfgInstall();
    T(g_kfgDecision == KFD_HERS && Untouched() && g_logs == 1 && !g_anoms, "her jump is there: nothing written, one line");
    KfgSessionLine(), KfgFrameTick();
    T(g_logs == 1, "... and no counts of ours");
    Fresh(), g_iniOn = 0, g_pe = g_hers = 1, PokeBranch(0x4173BE, 0xE9, HersStub, 11), Remember(), KfgInstall();
    T(g_kfgDecision == KFD_HERS && Untouched(), "KeptFileGuard=0 does not take hers away");
    Fresh(), g_iniOn = 0, Remember(), KfgInstall();
    T(g_kfgDecision == KFD_OFF && Untouched() && g_logs == 1 && HerExpect(), "KeptFileGuard=0: nothing written, one line (hers may still come)");
    Fresh(), PokeBranch(0x4173BE, 0xE9, HersStub, 11), Remember(), KfgInstall();
    T(g_kfgDecision == KFD_FOREIGN && Untouched() && g_logs == 1, "a jump of somebody else: nothing written, one line");
    for (i = 0; i < 212; i += 7) {
        Fresh(), *B(0x417330 + i) ^= 1, Remember(), KfgInstall();
        T(g_kfgDecision == KFD_FOREIGN && Untouched() && g_logs == 1, "byte %d of the function is another mod's: nothing written", i);
    }
    Fresh(), Remember(), g_failAt = 1, KfgInstall();
    T(g_kfgDecision != KFD_OURS && !memcmp(g_was, B(0x417330), 212) && g_anoms == 1, "the write fails: as before, one ANOMALY");
}
static void TestSay(void)
{
    Fresh(), KfgInstall(), g_logs = 0;
    KfgFrameTick(), KfgSessionLine();
    T(!g_logs, "nothing left out: no line");
    g_kfgCleared = 7, g_kfgKept = 3, KfgFrameTick();
    T(g_logs == 1 && strstr(g_last, "first repair: 3 write(s)") && strstr(g_last, "7 made"), "the first ones: one line");
    g_kfgKept = 90, KfgFrameTick(), KfgFrameTick();
    T(g_logs == 1, "no more lines in play");
    KfgSessionLine();
    T(g_logs == 2 && strstr(g_last, "session: 90 write(s)"), "the counts at the end");
}

int main(int argc, char **argv)
{
    const int stock = argc > 1 && !strcmp(argv[1], "stock");
    FILE *f = fopen(EXE, "rb");
    DWORD old;
    if (!f) { printf("FAIL: cannot read %s\n", EXE); return 1; }
    fseek(f, 0, SEEK_END), g_fileN = (DWORD)ftell(f), fseek(f, 0, SEEK_SET);
    g_file = (BYTE *)VirtualAlloc(NULL, g_fileN, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_file || fread(g_file, 1, g_fileN, f) != g_fileN || !StockHashOk(g_file, (int)g_fileN, "15a85581eca3d0664089c440b0acada1")) {
        printf("FAIL: %s is not the GOG v7 exe\n", EXE);
        return 1;
    }
    fclose(f);
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E3000 ||
        !VirtualProtect((void *)0x400000, 0xFE3000, PAGE_EXECUTE_READWRITE, &old)) {
        printf("FAIL: the stand-in's memory is not where the game's is (%p)\n", (void *)g_arena);
        return 1;
    }
    TestPlay(stock);
    if (!stock) {
        TestPiece(1), TestPiece(2);
        TestByHand(1), TestByHand(2);
        TestNoEntry();
        TestOwner();
        TestSay();
    } else TestByHand(0);
    printf("keptfile_test%s: %s: %d checks, %d failed\n", stock ? " (the stock code)" : "", g_bad ? "FAILED" : "OK", g_n, g_bad);
    return g_bad != 0;
}
