// v3.103.0 CH: the player's own five presets on the disk: SH4Refined\presets\My Preset 1.ini .. 5.ini (the pure rules: ownpreset_sim.h).
// Included at the end of presets.inc (its PsWriteFile / PsEnsureDir / PsApplyBack); chances.inc's Preset and Save Preset rows call it.
// OpsScan reads the five files into memory; it is called when the Chances page opens, after a save and when the game window comes back to the
// front (chances.inc CnOwnFrame), never per frame. The table and a load both use the text read then: what the table shows is what is loaded.
#include "ownpreset_sim.h"
typedef struct { int state, said; char name[OPS_NAME_MAX + 1]; char *text; DWORD len; SYSTEMTIME when; } OpsSlot;
static OpsSlot g_ops[OPS_N];
static int g_opsRev;      // + 1 at every scan (the table's signature)
static PsFile g_opsPf;    // the check's parse

static int OpsPath(int k, char *out, size_t cap, int tmp)
{
    char d[MAX_PATH];
    return PsOwnDir(d, sizeof d) && _snprintf_s(out, cap, _TRUNCATE, "%s\\presets\\My Preset %d.%s", d, k + 1, tmp ? "sh4rtmp" : "ini") > 0;
}
static unsigned OpsMask(void)
{
    unsigned m = 0;
    int k;
    for (k = 0; k < OPS_N; ++k) m |= g_ops[k].state != OPS_EMPTY ? 1u << k : 0u;
    return m;
}
static void OpsReadSlot(int k)
{
    OpsSlot *s = &g_ops[k];
    char p[MAX_PATH], *buf = NULL;
    WCHAR w[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA a;
    DWORD got = 0;
    int why = 0, r;  // 1 a link or a folder, 2 64 KB or more, 3 could not be read, 4 not a preset
    static const char *const kWhy[5] = { "", "it is a link or a folder", "it is 64 KB or more", "it could not be opened", "it is not a whole preset file" };
    if (s->text) HeapFree(GetProcessHeap(), 0, s->text);
    s->text = NULL, s->len = 0, s->state = OPS_EMPTY, s->name[0] = 0;
    memset(&s->when, 0, sizeof s->when);
    if (!OpsPath(k, p, sizeof p, 0) || !U8W(p, w, MAX_PATH) || !GetFileAttributesExW(w, GetFileExInfoStandard, &a)) {
        s->said = 0;
        return;
    }
    {
        FILETIME lt;
        if (FileTimeToLocalFileTime(&a.ftLastWriteTime, &lt)) FileTimeToSystemTime(&lt, &s->when);
    }
    s->state = OPS_BAD;
    if (a.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) why = 1;
    else if (a.nFileSizeHigh || a.nFileSizeLow >= PS_FILE_MAX) why = 2;
    else if (!(buf = (char *)HeapAlloc(GetProcessHeap(), 0, a.nFileSizeLow + 4096))) why = 3;
    else if ((r = CuReadRaw(p, buf, a.nFileSizeLow + 4096, &got)) != 1) why = r == -1 ? 2 : 3;
    else if (!OpsCheck(buf, got, &g_opsPf)) why = 4;
    if (!why) {
        s->state = OPS_OK, s->text = buf, s->len = got;
        OpsName(buf, got, s->name, sizeof s->name);
    } else if (buf) {
        HeapFree(GetProcessHeap(), 0, buf);
    }
    if (why && why != s->said) Log("presets: %s is not used: %s", CuRel(p), kWhy[why]);
    s->said = why;
}
static void OpsScan(void)
{
    int k;
    for (k = 0; k < OPS_N; ++k) OpsReadSlot(k);
    ++g_opsRev;
}

// ---------------------------------------------------------------- save
// the values in use as texts, one per kPkKeys key of the scope: the ini's own text where the parser takes it (so a load gives it back to the
// character), else what the game made of it: a word's default, the live number. 1 = done, 0 = no room
static int OpsGather(const char **val, char *fine, size_t fineCap)
{
    static char pool[PK_N][PS_VALUE_MAX + 1], sect[DT_SECT_F_BYTES];
    DtTable t;
    int k, l, i, whole[WT_LISTS];
    DWORD n;
    GpLock();
    t = g_dtT;
    GpUnlock();
    for (k = 0; k < PK_N; ++k) {
        char v[256];
        const char *def;
        val[k] = NULL;
        if (!OpsScope(k)) continue;
        GetPrivateProfileStringA(kPkKeys[k].sect, kPkKeys[k].key, "", v, sizeof v, g_iniPath);
        if (PsKeyCheck(kPkKeys[k].sect, kPkKeys[k].key, v, NULL) == PK_OK) {
            strcpy_s(pool[k], sizeof pool[k], v), val[k] = pool[k];
        } else if ((def = OpsWordDef(k)) != NULL) {
            strcpy_s(pool[k], sizeof pool[k], def), val[k] = pool[k];
        } else if (!PsICmp(kPkKeys[k].sect, "DropTable")) {
            const int r = DtRowFind(kPkKeys[k].key, strlen(kPkKeys[k].key));
            if (r < 0 || (r >= DT_ROWS_PAGE && !v[0])) continue;  // (a row that is only in the ini and is not there: no preset adds it)
            DtFormatRowFor(r, t.num[r], pool[k], sizeof pool[k]), val[k] = pool[k];
        } else if (g_dtNone && !PsICmp(kPkKeys[k].sect, "DropRarity")) {  // v3.119.0 PRE: the file names no drop: the defaults in use are written out
            const int it = DtItemFind(kPkKeys[k].key, strlen(kPkKeys[k].key));
            if (it >= 0 && t.rar[it] != kWtItems[it].drop) strcpy_s(pool[k], sizeof pool[k], kDtRarWord[t.rar[it]]), val[k] = pool[k];
        }   // (a [DropRarity] line that is missing or refused is the item's default: the section replaces all of them)
    }
    // a share list is one thing (the shares are parts of their sum): the ini's texts only when every key is there and good, else the live list
    for (l = 0; l < WT_LISTS; ++l) {
        whole[l] = 1;
        for (k = 0; k < PK_N; ++k)
            if (!PsICmp(kPkKeys[k].sect, kWtSect[l]) && !val[k]) whole[l] = 0;
        if (whole[l]) continue;
        for (i = 0; i < WtListN(l); ++i)
            for (k = 0; k < PK_N; ++k)
                if (!PsICmp(kPkKeys[k].sect, kWtSect[l]) && !PsICmp(kPkKeys[k].key, WtKey(l, i))) {
                    WtFormatValue(g_wtS[l][i], pool[k], sizeof pool[k]);
                    val[k] = pool[k];
                }
    }
    n = GetPrivateProfileSectionA("DropFine", sect, sizeof sect, g_iniPath);
    if (g_dtNone) {  // v3.119.0 PRE: (without the note: the ini's reader gives none either)
        const DWORD all = DtFormatFineSect(&t, NULL, 0, sect, sizeof sect), note = all ? (DWORD)strlen(sect) + 1 : 0;
        PsFineFilter(all > note ? sect + note : NULL, all - note, fine, fineCap);
        return 1;
    }
    PsFineFilter(n ? sect : NULL, n, fine, fineCap);
    return 1;
}
static int OpsUnsaved(void)  // a changed number is not in the ini (its write failed): the ini is not what is set now
{
    int l, u;
    GpLock();
    u = g_dtUnsaved || g_dtT.dirty;
    for (l = 0; l < WT_LISTS; ++l) u |= g_wtUnsaved[l] || g_wtDirty[l];
    GpUnlock();
    return u;
}
static int OpsPut(int k, const char *text, int n)  // the whole file: a temp file, then swapped. 1 = written
{
    char p[MAX_PATH], t[MAX_PATH], d[MAX_PATH];
    if (!OpsPath(k, p, sizeof p, 0) || !OpsPath(k, t, sizeof t, 1)) return 0;
    if (!PsOwnDir(d, sizeof d) || !PsEnsureDir(d) || !PsEnsureParent(p)) return 0;
    return PsWriteFile(p, t, text, (DWORD)n, 1) == 1;
}
static int OpsSave(int k)  // 1 = written; 0 = nothing changed on the disk (logged)
{
    static const char *val[PK_N];
    static char fine[PS_FINE_MAX], text[PS_FILE_MAX];
    char p[MAX_PATH];
    int n;
    if (k < 0 || k >= OPS_N) return 0;
    WtFlush(1);  // the waiting edits of the Chances pages are written first
    if (g_iniFallback || OpsUnsaved()) {
        Log("presets: My Preset %d not saved: SH4Refined.ini could not be written, so it does not hold what is set now", k + 1);
        return 0;
    }
    OpsReadSlot(k);  // (the name a person gave the file is kept)
    ++g_opsRev;
    n = OpsGather(val, fine, sizeof fine) ? OpsText(val, fine, g_ops[k].name, text, sizeof text) : -1;
    if (n < 0 || !OpsProve(text, (size_t)n, val, fine, &g_opsPf)) {
        Log("presets: My Preset %d not saved: its text does not read back", k + 1);
        return 0;
    }
    if (!OpsPut(k, text, n)) return 0;
    OpsScan();
    if (g_ops[k].state != OPS_OK || !OpsPath(k, p, sizeof p, 0)) return 0;
    Log("presets: saved %s (%d bytes)", CuRel(p), n);
    return 1;
}
static int OpsLoad(int k)  // 1 = loaded, -1 = not (nothing is changed then: PsApplyBack)
{
    char lab[24], what[64];
    if (k < 0 || k >= OPS_N || g_ops[k].state != OPS_OK || g_iniFallback) return -1;
    _snprintf_s(lab, sizeof lab, _TRUNCATE, "My Preset %d", k + 1);
    _snprintf_s(what, sizeof what, _TRUNCATE, "the preset \"%s\"", lab);
    return PsApplyBack(lab, what, g_ops[k].text, g_ops[k].len, 1);
}
// v3.106.0 CHP: slot k gets another name ("" = none). The file is read again first; only its [Preset] Name= changes, and it keeps its date (the row's line
// says when the preset was saved). 1 = written, 2 = that is its name already, 0 = nothing changed on the disk (logged)
static int OpsNameSet(int k, const char *name)
{
    static char text[PS_FILE_MAX];
    char p[MAX_PATH], back[OPS_NAME_MAX + 1];
    WCHAR w[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA a;
    HANDLE h;
    int n, dated;
    if (k < 0 || k >= OPS_N) return 0;
    OpsReadSlot(k);
    ++g_opsRev;
    n = g_ops[k].state == OPS_OK ? OpsRename(g_ops[k].text, g_ops[k].len, name, text, sizeof text) : -1;
    if (n < 0 || !OpsCheck(text, (size_t)n, &g_opsPf) || (OpsName(text, (size_t)n, back, sizeof back), strcmp(back, name))) {
        Log("presets: My Preset %d not renamed: %s", k + 1, g_ops[k].state != OPS_OK ? "its file cannot be used" : "its text does not read back");
        return 0;
    }
    if ((DWORD)n == g_ops[k].len && !memcmp(text, g_ops[k].text, (size_t)n)) return 2;
    if (!OpsPath(k, p, sizeof p, 0)) return 0;
    dated = U8W(p, w, MAX_PATH) && GetFileAttributesExW(w, GetFileExInfoStandard, &a);
    if (!OpsPut(k, text, n)) return 0;
    if (dated && (h = CreateFileW(w, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL)) != INVALID_HANDLE_VALUE) {
        SetFileTime(h, NULL, NULL, &a.ftLastWriteTime);
        CloseHandle(h);
    }
    OpsReadSlot(k);
    ++g_opsRev;
    if (g_ops[k].state != OPS_OK || strcmp(g_ops[k].name, name)) return 0;
    Log("presets: %s is now called \"%s\"", CuRel(p), name);
    return 1;
}
