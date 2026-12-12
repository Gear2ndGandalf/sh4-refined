// v3.72 UN372: UTF-8 paths for the user content layer (SH4Refined\custom\). Content Manager writes pack folder names,
// load_order.txt, font stems and MenuFont as UTF-8; the A calls (FindFirstFileA, CreateFileA, a text read as the ACP) turn a
// Cyrillic name into cp1251 / '?' on a Russian / non-Cyrillic Windows and never match. Every custom\ path and name inside the dll
// is a UTF-8 char string; it is opened with the W APIs through the helpers below (UTF-16 made at the call). A string that is not
// valid UTF-8 (a path the ANSI APIs gave: the game folder) is taken as the ACP, so stock paths keep working through the same
// helpers. Pure rules: u8name_sim.h (test\u8name_test.c). Included before texpack.inc (it opens the files).
#include "u8name_sim.h"
#include "u8enc_sim.h"  // v3.75 B3-08: U8MixedFromAcp (handshake.inc)

// 1 = w holds the UTF-16 of s (UTF-8, else the ACP); 0 = no (too long for cap, empty).
static int U8W(const char *s, WCHAR *w, int cap)
{
    int n;
    if (!s || !s[0]) return 0;
    n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, w, cap);
    if (!n && GetLastError() == ERROR_NO_UNICODE_TRANSLATION) n = MultiByteToWideChar(CP_ACP, 0, s, -1, w, cap);
    return n > 0;
}
// 1 = out holds the UTF-8 of the UTF-16 w (n units, or -1 = to the terminator); 0 = it does not fit or w is not valid UTF-16.
static int U8FromW(const WCHAR *w, int n, char *out, int cap)
{
    const int r = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, n, out, cap, NULL, NULL);
    if (r <= 0) {
        if (cap > 0) out[0] = 0;
        return 0;
    }
    if (n >= 0) {  // (not terminated by the call)
        if (r >= cap) {
            out[0] = 0;
            return 0;
        }
        out[r] = 0;
    }
    return 1;
}
// buf (cap bytes, terminated) holds text from an ANSI API or a file: kept when it is valid UTF-8, else the ACP text turned into UTF-8
// (a value written by an older tool in the ACP). A value cut by the buffer loses its cut tail first. 1 = kept as UTF-8 / converted.
static int U8Normalize(char *buf, size_t cap)
{
    WCHAR *w;
    size_t n = strlen(buf);
    int wn, un;
    char *u;
    if (!n || !cap) return 1;
    if (n + 1 >= cap) {
        n = U8CutPartial(buf, n);
        buf[n] = 0;
    }
    if (U8Valid(buf, n)) return 1;
    w = (WCHAR *)malloc((n + 1) * sizeof(WCHAR));
    u = (char *)malloc(n * 3 + 4);
    if (!w || !u) {
        free(w);
        free(u);
        return 0;
    }
    wn = MultiByteToWideChar(CP_ACP, 0, buf, (int)n, w, (int)n + 1);
    un = wn > 0 ? WideCharToMultiByte(CP_UTF8, 0, w, wn, u, (int)(n * 3 + 3), NULL, NULL) : 0;
    if (un > 0 && (size_t)un < cap) {
        memcpy(buf, u, un);
        buf[un] = 0;
    }
    free(w);
    free(u);
    return un > 0;
}

static HANDLE U8CreateFile(const char *path, DWORD access, DWORD share, DWORD disp, DWORD flags)
{
    WCHAR w[MAX_PATH];
    if (!U8W(path, w, MAX_PATH)) {
        SetLastError(ERROR_BAD_PATHNAME);
        return INVALID_HANDLE_VALUE;
    }
    return CreateFileW(w, access, share, NULL, disp, flags, NULL);
}
static DWORD U8GetAttr(const char *path)
{
    WCHAR w[MAX_PATH];
    if (!U8W(path, w, MAX_PATH)) return INVALID_FILE_ATTRIBUTES;
    return GetFileAttributesW(w);
}
static BOOL U8GetAttrEx(const char *path, WIN32_FILE_ATTRIBUTE_DATA *a)
{
    WCHAR w[MAX_PATH];
    if (!U8W(path, w, MAX_PATH)) return FALSE;
    return GetFileAttributesExW(w, GetFileExInfoStandard, a);
}

// v3.75 E3-08: [Textures] Folder / PokeDir (and the paths made from them) are UTF-8 strings too; every call on them is a W call.
// base = the game folder from the A APIs (the ACP) + rel = the ini's value: one UTF-8 path (a mixed string would be neither).
static void U8JoinDir(char *out, size_t cap, const char *base, const char *rel)
{
    char b[MAX_PATH];
    strcpy_s(b, sizeof b, base);
    U8Normalize(b, sizeof b);
    sprintf_s(out, cap, "%s%s", b, rel);
}
static HANDLE U8FindFirst(const char *pat, WIN32_FIND_DATAW *fd)
{
    WCHAR w[MAX_PATH];
    if (!U8W(pat, w, MAX_PATH)) return INVALID_HANDLE_VALUE;
    return FindFirstFileW(w, fd);
}
static BOOL U8DeleteFile(const char *path)
{
    WCHAR w[MAX_PATH];
    return U8W(path, w, MAX_PATH) && DeleteFileW(w);
}
static BOOL U8MoveFileEx(const char *from, const char *to, DWORD flags)
{
    WCHAR a[MAX_PATH], b[MAX_PATH];
    return U8W(from, a, MAX_PATH) && U8W(to, b, MAX_PATH) && MoveFileExW(a, b, flags);
}
static BOOL U8CreateDir(const char *path)
{
    WCHAR w[MAX_PATH];
    return U8W(path, w, MAX_PATH) && CreateDirectoryW(w, NULL);
}
// fopen_s on a UTF-8 path (mode: "r" / "rb"); 0 = opened
static int U8Fopen(FILE **f, const char *path, const WCHAR *mode)
{
    WCHAR w[MAX_PATH];
    *f = NULL;
    if (!U8W(path, w, MAX_PATH)) return 1;
    return _wfopen_s(f, w, mode);
}
