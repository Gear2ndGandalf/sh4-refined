// ================================================================ v3.60 EN360: a bank texture that cannot be locked
// The 09:35 crash of 2026-11-28 (LOGCHECK_v359.md section 2): the user's second monitor went away and came back at 09:34;
// at 09:35 the Load screen's backdrop (0xF000F00A) was drawn for the first time: RenderTextureBindPart 0x42ACD0 created
// its texture (0x417480) and, for each level, called RenderTextureLockRect 0x415E70 (the texture's LockRect; the hr is
// never tested) and copied the level (d3d->size[i] = 1 MB) to locked.bits with RenderCopyFast 0x404A00. The lock had
// failed and written nothing: bits was stack garbage, the copy wrote through it (0x404A40, C0000005).
// The game's three bank texture loaders share that loop: 0x42AAC0 (call at 0x42AB31), 0x42ABF0 (0x42AC84) and 0x42ACD0
// (0x42AD51); in each, edi = &record.offset[i] and [edi-20h] = the level's byte count, the copy's length. Each lock call
// goes to TlLock: the real call; on a failed lock (or no texture) the locked rect gets a scratch block of at least that
// many bytes, so the copy lands there and the picture stays empty (the device is lost anyway). Each unlock call goes to
// TlUnlock, which skips a NULL texture (0x415E90 reads its vtable). The fourth loader 0x417900 has another frame: left
// stock. [Graphics] TextureLockGuard=0 (hidden) leaves all six sites stock. Playable Eileen and the cheat table own none
// of them (ct_conflicts.py --span, 2026-11-28).
static int g_tlIni = 1, g_tlOn;
static volatile DWORD g_tlNeed;      // the level's byte count ([edi-20h] at the lock call; the game thread only)
static BYTE *volatile g_tlSrc;       // v3.75 E3-11: the copy's source ([edi] + ebx: the level's bytes in the bank; same moment)
static BYTE *g_tlScratch;
static DWORD g_tlScratchN;
static LONG g_tlFails, g_tlNoTex, g_tlTooBig;
static volatile LONG g_tlQuota;
#define TL_SCRATCH_MIN (4u << 20)
#define TL_SCRATCH_MAX (64u << 20)
typedef struct { INT Pitch; void *pBits; } TlLockedRect;  // D3DLOCKED_RECT
static BYTE *TlScratch(DWORD need)  // a block of at least need bytes (kept for the session; grown when needed), or NULL
{
    DWORD want;
    BYTE *p;
    if (need > TL_SCRATCH_MAX) return NULL;
    if (g_tlScratch && need <= g_tlScratchN) return g_tlScratch;
    want = need < TL_SCRATCH_MIN ? TL_SCRATCH_MIN : (need + 0xFFFFu) & ~0xFFFFu;
    p = (BYTE *)VirtualAlloc(NULL, want, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!p) return NULL;
    if (g_tlScratch) VirtualFree(g_tlScratch, 0, MEM_RELEASE);
    g_tlScratch = p, g_tlScratchN = want;
    return p;
}
static HRESULT __cdecl TlLock(void *tex, int level, TlLockedRect *lr, const RECT *rc, DWORD flags)
{
    const DWORD need = g_tlNeed;
    BYTE *const src = g_tlSrc;
    HRESULT hr = E_FAIL;
    BYTE *s;
    if (tex) {
        __try {
            hr = ((HRESULT(__cdecl *)(void *, int, TlLockedRect *, const RECT *, DWORD))0x415E70)(tex, level, lr, rc, flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            hr = E_FAIL;
        }
        if (SUCCEEDED(hr) && lr && lr->pBits) return hr;
    } else {
        InterlockedIncrement(&g_tlNoTex);
    }
    InterlockedIncrement(&g_tlFails);
    s = TlScratch(need);
    if (!s) InterlockedIncrement(&g_tlTooBig);
    if (LogQuota(&g_tlQuota, 3))
        LogAnomaly("textures", "a bank texture %s (hr %08lX, level %d, %lu bytes): the display device may be lost (a monitor unplugged?); "
                   "%s", tex ? "could not be locked" : "was not created", (unsigned long)hr, level, (unsigned long)need,
                   s ? "its level is copied into a scratch block (the picture stays empty)"
                     : "no scratch block for it: the level is copied onto its own bytes in the bank (nothing changes; the picture stays empty)");
    // v3.75 E3-11: with no scratch block (VirtualAlloc failed: address-space pressure, or past TL_SCRATCH_MAX) the copy used to
    // go through the failed lock's garbage pointer (the 2026-11-28 crash again). It now gets the copy's own source as its target:
    // RenderCopyFast 0x404A00 copies forward (rep movsb / movsd, movq / movntq per 64 bytes), so each byte is written with the
    // value already there; the source is `need` bytes of the bank's level that the game reads anyway, in the writable bank block
    // (the same block takes the texture pointer at [ebx+1Ch]). Every lock that returns here leaves pBits valid for `need` bytes.
    if (lr) {
        if (s) lr->pBits = s;
        else lr->pBits = src;
        lr->Pitch = (INT)(need < 0x7FFFFFFFu ? need : 0x7FFFFFFFu);
    }
    return hr;
}
static __declspec(naked) void hkTlLock(void)  // at the three `call 415E70`: the caller's edi = &record.offset[i]
{
    __asm {
        mov eax, [edi - 20h]         // the level's byte count (the copy's length, read again by the caller)
        mov g_tlNeed, eax
        mov eax, [edi]               // v3.75 E3-11: the copy's source, as the caller makes it (mov edx,[edi]; add edx,ebx)
        add eax, ebx
        mov g_tlSrc, eax
        jmp TlLock                   // (cdecl: the caller's five arguments and its return address stay as they are)
    }
}
static HRESULT __cdecl TlUnlock(void *tex, int level)
{
    if (!tex) return E_FAIL;
    return ((HRESULT(__cdecl *)(void *, int))0x415E90)(tex, level);
}
static void TexLockInstall(void)
{
    // the lock: push edx; push esi; push eax; call 415E70; mov ecx,[edi-20h]; mov edx,[edi]
    static const Site kLock[3] = {
        { 0x42AB2E, { 0x52, 0x56, 0x50, 0xE8, 0x3A, 0xB3, 0xFE, 0xFF, 0x8B, 0x4F, 0xE0, 0x8B, 0x17 }, 13 },
        { 0x42AC81, { 0x52, 0x56, 0x50, 0xE8, 0xE7, 0xB1, 0xFE, 0xFF, 0x8B, 0x4F, 0xE0, 0x8B, 0x17 }, 13 },
        { 0x42AD4E, { 0x52, 0x56, 0x50, 0xE8, 0x1A, 0xB1, 0xFE, 0xFF, 0x8B, 0x4F, 0xE0, 0x8B, 0x17 }, 13 },
    };
    // the unlock: mov ecx,[ebp+0]; push esi; push ecx; call 415E90
    static const Site kUnlock[3] = {
        { 0x42AB49, { 0x8B, 0x4D, 0x00, 0x56, 0x51, 0xE8, 0x3D, 0xB3, 0xFE, 0xFF }, 10 },
        { 0x42AC9C, { 0x8B, 0x4D, 0x00, 0x56, 0x51, 0xE8, 0xEA, 0xB1, 0xFE, 0xFF }, 10 },
        { 0x42AD69, { 0x8B, 0x4D, 0x00, 0x56, 0x51, 0xE8, 0x1D, 0xB1, 0xFE, 0xFF }, 10 },
    };
    GpPatch set[6];
    int i;
    if (!g_iniFallback) g_tlIni = GetPrivateProfileIntA("Graphics", "TextureLockGuard", 1, g_iniPath) != 0;
    if (!g_tlIni) {
        Log("textures: the lock guard is off ([Graphics] TextureLockGuard=0): the bank loaders' locks stay stock");
        return;
    }
    for (i = 0; i < 3; ++i)
        if (!SiteOk(&kLock[i]) || !SiteOk(&kUnlock[i])) {
            Log("textures: %08lX or %08lX differs from the GOG v7 exe (another mod?): no lock guard", kLock[i].va, kUnlock[i].va);
            return;
        }
    for (i = 0; i < 3; ++i) {
        GpBranch(&set[i], kLock[i].va + 3, 0xE8, hkTlLock, 5);
        GpBranch(&set[3 + i], kUnlock[i].va + 5, 0xE8, TlUnlock, 5);
    }
    g_tlOn = GpApplyAll(set, 6, "textures (lock guard)");
    if (g_tlOn)
        Log("textures: lock guard in (0042AB31 / 0042AC84 / 0042AD51 and their unlocks): a bank texture that cannot be locked (a lost "
            "display device) is filled into a scratch block, not through a garbage pointer ([Graphics] TextureLockGuard=1)");
}
