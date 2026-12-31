// v3.110.0 EDITOR E6: the editor's save on the disk (the texts: edsave_sim.h; test\edsave_test.c). The only place where the dll
// writes below custom\ (custom.inc's rule "the dll only reads custom\" changes by exactly this):
// - only into <custom>\<name>, a folder it makes itself or whose editor\changes.txt begins with "sh4edit 1";
// - never through a link inside custom: the pack's folder, its places\ and editor\ and the files written may be no reparse point (custom itself may be the player's own junction: everything of the mod reads through it);
// - a new pack is built in <custom>\_edtmp_<pid>_<tick> and renamed once; a pack written again: every new file to a temp name
//   first (CREATE_NEW, written, flushed, read back, compared), then renamed one by one, the old ones kept aside until all stand;
//   editor\changes.txt last, replaced in one step. A failure puts the old names back.
// - it deletes only what it wrote: its temps, and old files whose size and sum its own list names.
// Needs: windows.h. Paths are UTF-8. Call from one thread.
#include "edsave_sim.h"

#ifndef EDW_CreateFile  // (test\edsave_test.c: the same calls, made to fail)
#define EDW_CreateFile CreateFileW
#define EDW_WriteFile WriteFile
#define EDW_Flush FlushFileBuffers
#define EDW_ReadFile ReadFile
#define EDW_Close CloseHandle
#define EDW_Move MoveFileExW
#define EDW_MkDir CreateDirectoryW
#define EDW_Delete DeleteFileW
#define EDW_RmDir RemoveDirectoryW
#endif

enum { EDW_OK, EDW_TAKEN, EDW_OURS, EDW_FAILED, EDW_HAND };  // OURS: a pack of this editor has the name: ask "Add to it / Another name"
// HAND: a pack of this editor that was changed by hand since (or its list is damaged): nothing was saved, only another name helps
enum { EDW_NAME_FREE, EDW_NAME_OURS, EDW_NAME_TAKEN, EDW_NAME_UNREAD };
typedef struct {
    int code;
    char name[EDS_NAME_BYTES + 1];  // the folder (saved, or the one that is taken)
    char why[160];                  // one plain sentence when code != EDW_OK
} EdwResult;
static char g_edwPack[EDS_NAME_BYTES + 1];
static const char *EdwPackName(void) { return g_edwPack; }  // for the pack row: PkPacksFront(EdwPackName(), .., "editor"); "" = none

#ifndef SH4WM_VERSION  // (the tests; the dll has it from sh4windowmod.c)
#define SH4WM_VERSION "0.0.0"
#endif
#ifndef EDW_Today
#define EDW_Today GetLocalTime
#endif
#define EDW_PATH MAX_PATH
static const char *const kEdwFile[EDS_ALL] = { "places\\1 places.patch.txt", "places\\2 more.patch.txt", "pack.ini", "editor\\changes.txt", "places\\new.things.txt" };  // (EDS_F_*)
#define EDW_READ_MAX (16u << 20)  // (a file of ours is far smaller)
#define EDW_TAIL 56  // behind the folder: the longest file and a temp ending

static int EdwW(const char *s, WCHAR *w) { return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, w, EDW_PATH) > 0; }
static int EdwJoin(char *out, const char *a, const char *b)
{
    return snprintf(out, EDW_PATH, "%s\\%s", a, b) > 0 && strlen(a) + 1 + strlen(b) < EDW_PATH;
}
static DWORD EdwAttr(const char *p)
{
    WCHAR w[EDW_PATH];
    return EdwW(p, w) ? GetFileAttributesW(w) : INVALID_FILE_ATTRIBUTES;
}
static int EdwThere(const char *p) { return EdwAttr(p) != INVALID_FILE_ATTRIBUTES; }
static int EdwIsDir(const char *p)  // a real folder: no link
{
    const DWORD a = EdwAttr(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) && !(a & FILE_ATTRIBUTE_REPARSE_POINT);
}
static int EdwMkDir(const char *p)
{
    WCHAR w[EDW_PATH];
    return EdwW(p, w) && EDW_MkDir(w, NULL);
}
static int EdwMove(const char *a, const char *b, DWORD flags)
{
    WCHAR wa[EDW_PATH], wb[EDW_PATH];
    return EdwW(a, wa) && EdwW(b, wb) && EDW_Move(wa, wb, flags);
}
static int EdwDelete(const char *p)
{
    WCHAR w[EDW_PATH];
    return EdwW(p, w) && EDW_Delete(w);
}
static void EdwRmDir(const char *p)
{
    WCHAR w[EDW_PATH];
    if (EdwW(p, w)) EDW_RmDir(w);
}
// the whole file (malloc, one byte more, zero); NULL = not there, a link, over max or unreadable
static unsigned char *EdwRead(const char *p, unsigned max, unsigned *len)
{
    WCHAR w[EDW_PATH];
    HANDLE f;
    LARGE_INTEGER size;
    unsigned char *b = NULL;
    DWORD got = 0, all = 0;
    *len = 0;
    if (!EdwW(p, w)) return NULL;
    f = EDW_CreateFile(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    if (GetFileSizeEx(f, &size) && size.QuadPart <= max && (b = (unsigned char *)malloc((size_t)size.QuadPart + 1)) != NULL) {
        while (all < size.LowPart && EDW_ReadFile(f, b + all, size.LowPart - all, &got, NULL) && got) all += got;
        if (all != size.LowPart) free(b), b = NULL;
        else b[all] = 0, *len = all;
    }
    EDW_Close(f);
    return b;
}
// a new file (never over one): written, flushed, read back and compared. A failure leaves nothing; GetLastError says why
static int EdwWriteNew(const char *p, const EdsText *t)
{
    WCHAR w[EDW_PATH];
    HANDLE f;
    DWORD put = 0, err = 0;
    unsigned len = 0;
    unsigned char *back;
    int ok;
    if (!EdwW(p, w)) return 0;
    f = EDW_CreateFile(w, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    ok = EDW_WriteFile(f, t->b, t->len, &put, NULL) && put == t->len && EDW_Flush(f);
    if (!ok) err = GetLastError(), err = err ? err : ERROR_DISK_FULL;  // (a short write without an error: the disk is full)
    if (!EDW_Close(f) && ok) ok = 0, err = GetLastError();
    if (ok) {
        back = EdwRead(p, t->len, &len);
        ok = back && len == t->len && !memcmp(back, t->b, len);
        if (!ok) err = back || !GetLastError() ? ERROR_CRC : GetLastError();
        free(back);
    }
    if (!ok) {
        EdwDelete(p);
        SetLastError(err);
    }
    return ok;
}
static int EdwFail(EdwResult *r, const char *why)
{
    r->code = EDW_FAILED;
    snprintf(r->why, sizeof r->why, "%s", why);
    return 0;
}
static int EdwFailHand(EdwResult *r, const char *why) { EdwFail(r, why), r->code = EDW_HAND; return 0; }
static int EdwFailErr(EdwResult *r, DWORD e)
{
    r->code = EDW_FAILED;
    if (e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL) snprintf(r->why, sizeof r->why, "The disk is full: nothing was saved.");
    else if (e == ERROR_ACCESS_DENIED || e == ERROR_WRITE_PROTECT)
        snprintf(r->why, sizeof r->why, "Windows does not allow writing there (read-only folder or disk): nothing was saved.");
    else if (e == ERROR_SHARING_VIOLATION || e == ERROR_LOCK_VIOLATION)
        snprintf(r->why, sizeof r->why, "Another program holds a file of this pack open: nothing was saved.");
    else if (e == ERROR_CRC) snprintf(r->why, sizeof r->why, "What was written could not be read back the same: nothing was saved.");
    else snprintf(r->why, sizeof r->why, "The pack could not be written (Windows error %lu): nothing was saved.", e);
    return 0;
}

// is the name free, a pack of this editor, or somebody else's (a folder, a file, an archive)? name: a safe one
static int EdwNameState(const char *custom, const char *name)
{
    static const char *const sfx[4] = { "", ".zip", ".7z", ".rar" };
    char dir[EDW_PATH], p[EDW_PATH], with[EDS_NAME_BYTES + 8];
    unsigned len = 0;
    unsigned char *b;
    int i, mine;
    if (!EdwJoin(dir, custom, name)) return EDW_NAME_TAKEN;
    if (!EdwThere(dir)) {
        for (i = 1; i < 4; ++i) {
            snprintf(with, sizeof with, "%s%s", name, sfx[i]);
            if (EdwJoin(p, custom, with) && EdwThere(p)) return EDW_NAME_TAKEN;
        }
        return EDW_NAME_FREE;
    }
    if (!EdwIsDir(dir) || !EdwJoin(p, dir, "editor") || !EdwIsDir(p) || !EdwJoin(p, dir, kEdwFile[EDS_F_LIST]) ||
        (EdwAttr(p) & FILE_ATTRIBUTE_REPARSE_POINT))  // (also: not there)
        return EDW_NAME_TAKEN;
    b = EdwRead(p, EDS_LIST_MAX, &len);
    if (!b) return EDW_NAME_UNREAD;  // (it may be ours: not now)
    mine = EdsIsMine(b, len);
    free(b);
    return mine ? EDW_NAME_OURS : EDW_NAME_TAKEN;
}
// the list of a pack of this editor (to go on with it). 0 = read; else EDS_* (kEdsWhy)
static int EdwLoad(const char *custom, const char *name, unsigned exeSize, PlcU64 exeMark, EdsChange *out, int cap, EdsList *l)
{
    char safe[EDS_NAME_BYTES + 1], dir[EDW_PATH], p[EDW_PATH];
    unsigned len = 0;
    unsigned char *b;
    int why;
    memset(l, 0, sizeof *l);
    if (!EdsSafeName(name, safe) || strcmp(safe, name) || EdwNameState(custom, name) != EDW_NAME_OURS || !EdwJoin(dir, custom, name) ||
        !EdwJoin(p, dir, kEdwFile[EDS_F_LIST]))
        return EDS_HEAD;
    b = EdwRead(p, EDS_LIST_MAX, &len);
    if (!b) return EDS_CUT;
    why = EdsReadList(b, len, exeSize, exeMark, out, cap, l);
    free(b);
    return why;
}

// v3.117.0 PACKS: 1 = its place lists are to the byte what the editor wrote (l: its list, just read by EdwLoad)
static int EdwAsWritten(const char *custom, const char *name, const EdsList *l)
{
    char dir[EDW_PATH], p[EDW_PATH];
    int i;
    for (i = EDS_F_PLACES1; i <= EDS_F_PLACES2; ++i) {
        unsigned len = 0;
        unsigned char *b;
        int same;
        if (!EdwJoin(dir, custom, name) || !EdwJoin(p, dir, kEdwFile[i])) return 0;
        if (EdwThere(p) != l->rec[i].has) return 0;
        if (!l->rec[i].has) continue;
        b = EdwRead(p, l->rec[i].size, &len);
        same = b && len == l->rec[i].size && PlcFnv(PLC_FNV0, b, len) == l->rec[i].sum;
        free(b);
        if (!same) return 0;
    }
    return 1;
}
// the new things of a pack (places\new.things.txt). 1 = out has them (n 0: the pack has none); 0 = the file is there and is not good, or cannot be read now
static int EdwThings(const char *custom, const char *name, NthList *out)
{
    char dir[EDW_PATH], p[EDW_PATH];
    unsigned len = 0;
    unsigned char *b;
    NthResult r;
    int ok;
    memset(out, 0, sizeof *out);
    if (!EdwJoin(dir, custom, name) || !EdwJoin(p, dir, kEdwFile[EDS_F_THINGS])) return 0;
    if (!EdwThere(p)) return 1;
    b = EdwRead(p, NTH_FILE_MAX, &len);
    ok = b && NthRead(b, len, out, &r);
    free(b);
    if (!ok) out->n = 0;
    return ok;
}

static void EdwTag(char *tag, size_t n)
{
    static unsigned s_n;
    snprintf(tag, n, "%lx_%lx_%x", GetCurrentProcessId(), GetTickCount(), ++s_n);
}
// a new pack: built aside, then one rename
static int EdwMake(const char *custom, const EdsPack *p, EdwResult *r)
{
    static const char *const sub[2] = { "places", "editor" };
    char tag[40], tmpName[56], stage[EDW_PATH], dir[EDW_PATH], path[EDW_PATH], part[EDW_PATH];
    int i, ok = 1, made[EDS_ALL] = { 0 };
    DWORD err = 0;
    EdwTag(tag, sizeof tag);
    snprintf(tmpName, sizeof tmpName, "_edtmp_%s", tag);  // (a leading "_": never loaded as a pack)
    if (!EdwJoin(stage, custom, tmpName) || strlen(stage) + EDW_TAIL >= EDW_PATH || !EdwJoin(dir, custom, r->name))
        return EdwFail(r, "The path to the game's folder is too long for Windows: nothing was saved.");
    if (!EdwMkDir(stage)) return EdwFailErr(r, GetLastError());
    for (i = 0; i < 2 && ok; ++i)
        if (!EdwJoin(path, stage, sub[i]) || !EdwMkDir(path)) ok = 0, err = GetLastError();
    for (i = 0; i < EDS_ALL && ok; ++i) {
        if (!p->f[i].len) continue;
        EdwJoin(path, stage, kEdwFile[i]);
        snprintf(part, sizeof part, "%s.tmp", path);
        if (!EdwWriteNew(part, &p->f[i])) ok = 0, err = GetLastError();
        else if (!EdwMove(part, path, 0)) ok = 0, err = GetLastError(), EdwDelete(part);
        else made[i] = 1;
    }
    if (ok && !EdwMove(stage, dir, 0)) ok = 0, err = GetLastError();
    if (ok) return 1;
    for (i = 0; i < EDS_ALL; ++i)
        if (made[i] && EdwJoin(path, stage, kEdwFile[i])) EdwDelete(path);
    for (i = 0; i < 2; ++i)
        if (EdwJoin(path, stage, sub[i])) EdwRmDir(path);
    EdwRmDir(stage);
    return EdwFailErr(r, err);
}
// What a crash or a power cut in the middle of EdwAgain left behind ("<file>.<tag>.edold" / ".edtmp", names only it gives): as long
// as the old list stands, an old file it names goes back to its place; with the new one standing the leftovers go. Gives the files put right
static int EdwMend(const char *custom, const char *name)
{
    static const char *const kEnd[2] = { ".edold", ".edtmp" };
    char dir[EDW_PATH], list[EDW_PATH], path[EDW_PATH], with[EDW_PATH], left[EDW_PATH];
    WCHAR w[EDW_PATH];
    WIN32_FIND_DATAW fd;
    EdsList l, next;
    HANDLE f;
    unsigned len = 0, size;
    unsigned char *b;
    int i, k, back = 0, good;
    if (EdwNameState(custom, name) != EDW_NAME_OURS || !EdwJoin(dir, custom, name) || strlen(dir) + EDW_TAIL >= EDW_PATH) return 0;
    EdwJoin(list, dir, kEdwFile[EDS_F_LIST]);
    b = EdwRead(list, EDS_LIST_MAX, &len);
    good = b && !EdsReadList(b, len, 0, 0, NULL, 0, &l);
    free(b);
    if (!good) return 0;
    for (k = 0; k < 2; ++k)
        for (i = 0; i < EDS_ALL; ++i) {
            char *slash, part[32], u[EDW_PATH];
            unsigned a, c, d;
            EdwJoin(path, dir, kEdwFile[i]);
            snprintf(with, sizeof with, "%s.*%s", path, kEnd[k]);
            if (!EdwW(with, w) || (f = FindFirstFileW(w, &fd)) == INVALID_HANDLE_VALUE) continue;
            do {
                int same = 0, stands = 0, at = 0;
                if ((fd.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
                    WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, u, sizeof u, NULL, NULL) <= 0) continue;
                strcpy_s(left, sizeof left, path);
                slash = strrchr(left, '\\');
                if (strncmp(u, slash + 1, strlen(slash + 1)) || strlen(dir) + 10u + strlen(u) >= EDW_PATH) continue;
                strncpy_s(part, sizeof part, u + strlen(slash + 1), _TRUNCATE);
                if (sscanf_s(part, ".%x_%x_%x%n", &a, &c, &d, &at) != 3 || strcmp(part + at, kEnd[k])) continue;  // (not a name of ours)
                strcpy_s(slash + 1, sizeof left - (size_t)(slash + 1 - left), u);
                if (!k && i != EDS_F_LIST && l.rec[EdsRecOf(i)].has) {
                    const PlcU64 sum = l.rec[EdsRecOf(i)].sum;
                    size = l.rec[EdsRecOf(i)].size;
                    b = EdwRead(left, size, &len), same = b && len == size && PlcFnv(PLC_FNV0, b, len) == sum, free(b);
                    b = EdwRead(path, size, &len), stands = b && len == size && PlcFnv(PLC_FNV0, b, len) == sum, free(b);
                    if (same && !stands) { back += EdwMove(left, path, MOVEFILE_REPLACE_EXISTING); continue; }
                    if (!stands) continue;     // (nothing is sure here: it stays)
                }
                if (k && i == EDS_F_LIST && (b = EdwRead(left, EDS_LIST_MAX, &len)) != NULL) {  // the list that never came to stand: its files
                    int j;                                                                      // of which the old one knows nothing go
                    if (EdsReadList(b, len, 0, 0, NULL, 0, &next)) memset(&next, 0, sizeof next);
                    free(b);
                    for (j = 0; j < EDS_ALL; ++j) {
                        const int rec = EdsRecOf(j);
                        if (j == EDS_F_LIST || l.rec[rec].has || !next.rec[rec].has || !EdwJoin(with, dir, kEdwFile[j])) continue;
                        b = EdwRead(with, next.rec[rec].size, &len);
                        same = b && len == next.rec[rec].size && PlcFnv(PLC_FNV0, b, len) == next.rec[rec].sum;
                        free(b);
                        if (same) back += EdwDelete(with);
                    }
                }
                EdwDelete(left);
            } while (FindNextFileW(f, &fd));
            FindClose(f);
        }
    return back;
}
// a pack of this editor written again
static int EdwAgain(const char *custom, const EdsPack *p, EdwResult *r)
{
    char dir[EDW_PATH], path[EDS_ALL][EDW_PATH], fresh[EDS_ALL][EDW_PATH], aside[EDS_ALL][EDW_PATH], sub[EDW_PATH], tag[40];
    int i, there[EDS_ALL], write[EDS_ALL], movedOld[EDS_ALL] = { 0 }, movedNew[EDS_ALL] = { 0 }, wrote[EDS_ALL] = { 0 };
    int ok = 1, madePlaces = 0;
    unsigned len = 0;
    unsigned char *b;
    EdsList old;
    DWORD err = 0;
    if (!EdwJoin(dir, custom, r->name) || strlen(dir) + EDW_TAIL >= EDW_PATH)
        return EdwFail(r, "The path to the game's folder is too long for Windows: nothing was saved.");
    EdwTag(tag, sizeof tag);
    for (i = 0; i < EDS_ALL; ++i) {
        EdwJoin(path[i], dir, kEdwFile[i]);
        snprintf(fresh[i], EDW_PATH, "%s.%s.edtmp", path[i], tag);
        snprintf(aside[i], EDW_PATH, "%s.%s.edold", path[i], tag);
    }
    b = EdwRead(path[EDS_F_LIST], EDS_LIST_MAX, &len);
    if (!b) return EdwFail(r, "The editor's list of that pack cannot be read now: nothing was saved.");
    i = EdsReadList(b, len, 0, 0, NULL, 0, &old);
    free(b);
    if (i) return EdwFailHand(r, "The editor's list in this pack is damaged: save under another name.");
    EdwJoin(sub, dir, "places");
    if (EdwThere(sub) && !EdwIsDir(sub)) return EdwFail(r, "A link stands in this pack: the editor does not write through it.");
    for (i = 0; i < EDS_ALL; ++i) {
        const DWORD a = EdwAttr(path[i]);
        there[i] = a != INVALID_FILE_ATTRIBUTES;
        write[i] = p->f[i].len != 0;
        if (!there[i]) continue;
        if (a & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))
            return EdwFail(r, "A link or folder stands where a file of this pack belongs: nothing was saved.");
        if (i != EDS_F_LIST) {
            int same = 0;
            if (old.rec[EdsRecOf(i)].has) {
                b = EdwRead(path[i], EDW_READ_MAX, &len);
                if (!b) return EdwFail(r, "A file of this pack cannot be read now: nothing was saved.");
                same = len == old.rec[EdsRecOf(i)].size && PlcFnv(PLC_FNV0, b, len) == old.rec[EdsRecOf(i)].sum;
                free(b);
            }
            if (!same) {
                if (i != EDS_F_PACKINI)
                    return EdwFailHand(r, "A change list in this pack was added or edited by hand: save under another name.");
                write[i] = 0, there[i] = 0;  // (a pack.ini edited by hand stays as it is)
                continue;
            }
        }
        if (a & FILE_ATTRIBUTE_READONLY) return EdwFail(r, "A file of this pack is read-only: nothing was saved.");
    }
    if (!EdwThere(sub)) {
        if (!EdwMkDir(sub)) return EdwFailErr(r, GetLastError());
        madePlaces = 1;
    }
    for (i = 0; i < EDS_ALL && ok; ++i)
        if (write[i]) {
            if (!EdwWriteNew(fresh[i], &p->f[i])) ok = 0, err = GetLastError();
            else wrote[i] = 1;
        }
    for (i = 0; i < EDS_ALL && ok; ++i) {
        if (i == EDS_F_LIST) continue;           // (the list last of all)
        if (there[i]) {  // (also a second file or new.things.txt that is no longer wanted)
            if (!EdwMove(path[i], aside[i], 0)) { ok = 0, err = GetLastError(); break; }
            movedOld[i] = 1;
        }
        if (write[i]) {
            if (!EdwMove(fresh[i], path[i], 0)) { ok = 0, err = GetLastError(); break; }
            movedNew[i] = 1;
        }
    }
    if (ok && !EdwMove(fresh[EDS_F_LIST], path[EDS_F_LIST], MOVEFILE_REPLACE_EXISTING)) ok = 0, err = GetLastError();
    if (ok) {
        for (i = 0; i < EDS_ALL; ++i)
            if (movedOld[i]) EdwDelete(aside[i]);
        return 1;
    }
    for (i = EDS_ALL - 1; i >= 0; --i) {  // the old names back
        if (movedNew[i] && EdwMove(path[i], fresh[i], 0)) movedNew[i] = 0;
        if (movedOld[i]) EdwMove(aside[i], path[i], 0);
    }
    for (i = 0; i < EDS_ALL; ++i)
        if (wrote[i] && !movedNew[i]) EdwDelete(fresh[i]);  // (gone already when it was renamed and not put back)
    if (madePlaces) EdwRmDir(sub);
    return EdwFailErr(r, err);
}

// custom: <game>\SH4Refined\custom. name: as typed ("" = "My Edit n"). addToIt: the player chose "Add to it". c[0 .. n): the
// whole list the pack is to hold, its new things among them; id: the pack's number for those (EdnId; not used without). 1 = saved (r->name = the folder); else r->code and, for EDW_FAILED / EDW_TAKEN, r->why
static int EdwSave(const char *custom, const char *name, int addToIt, const char *author, const char *text, const EdsChange *c, int n,
                   unsigned exeSize, PlcU64 exeMark, unsigned id, EdwResult *r)
{
    EdsPack p;
    int state = EDW_NAME_TAKEN, k, why, ok;
    SYSTEMTIME day;
    char made[16];
    memset(r, 0, sizeof *r);
    if (!EdsSafeName(name, r->name)) {
        for (k = 1; k <= 99; ++k) {
            snprintf(r->name, sizeof r->name, "My Edit %d", k);
            if ((state = EdwNameState(custom, r->name)) == EDW_NAME_FREE) break;
        }
        if (state != EDW_NAME_FREE) return EdwFail(r, "My Edit 1 to 99 are all taken: give the pack a name of its own.");
        addToIt = 0;
    } else
        state = EdwNameState(custom, r->name);
    if (state == EDW_NAME_UNREAD) return EdwFail(r, "The editor's list of that pack cannot be read now: nothing was saved.");
    if (state == EDW_NAME_TAKEN || (state == EDW_NAME_OURS && !addToIt)) {
        r->code = state == EDW_NAME_OURS ? EDW_OURS : EDW_TAKEN;
        snprintf(r->why, sizeof r->why, "The name is taken.");
        return 0;
    }
    EDW_Today(&day), snprintf(made, sizeof made, "%04u-%02u-%02u", day.wYear % 10000u, day.wMonth % 100u, day.wDay % 100u);  // v3.117.0 PACKS
    why = EdsBuildPack(&p, c, n, exeSize, exeMark, r->name, author, text, id, SH4WM_VERSION, made);
    if (why) return EdwFail(r, kEdsWhy[why]);
    if (!EdwThere(custom)) EdwMkDir(custom);
    if (state == EDW_NAME_OURS) EdwMend(custom, r->name);
    ok = state == EDW_NAME_OURS ? EdwAgain(custom, &p, r) : EdwMake(custom, &p, r);
    EdsFree(&p);
    if (ok) strcpy_s(g_edwPack, sizeof g_edwPack, r->name);
    return ok;
}
