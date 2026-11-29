// v3.60 SD360: the game's sound follows the sound device, and the Sound > Audio Device row (staging/v360_feedback/w9_sound/
// PLAN.md; LOGCHECK_v359.md section 3). The pure rules, no game memory and no Windows audio calls: test\sndfollow_test.c.
// - The row's list: Default, the chosen device while it is not connected, then every active output device by a short
//   name (13 characters at most; the full name is the value's line). SdvShort / SdvShortAll / SdvRowBuild.
// - The follow state machine (SdfStep): when the device DirectSound plays on is gone, or the target device (the chosen one,
//   else Windows' default) is another one, the game's sound is made again on the target, after a settle time with no
//   device event (Bluetooth headsets drop and come back in bursts), at a safe moment only, with a back-off after a failure
//   and a give-up after SDF_TRIES failures until the next device event.
// - A SndPack slot's four quarters filled again from its read position (SdfRefill: the game's own fill loop of Play2D /
//   Play3D / PlayMusic 0x409530 / 0x409A30 / 0x40A080, with bounds), a stream channel's quarters to copy (SdfStreamMask),
//   which slots play (SdfSlotPlays), the flags of a re-made buffer (SdfCreateFlags), GUID text, SH4Refined.muted's
//   endpoint part (SdfMarkEndpoint).
#ifndef SNDFOLLOW_SIM_H
#define SNDFOLLOW_SIM_H

#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#define SDV_MAX 10                 // the row's values: Default + 9 (the text ids MSG_V60 + 130 .. 139)
#define SDV_DEVS 9                 // output devices listed at most
#define SDV_SHORT 13               // a value's characters at most (the Options plan's limit)
#define SDV_NAME 96                // a friendly name kept (ASCII)
#define SDV_ID 256                 // an endpoint id (UTF-16)
#define SDV_LINE 52                // a description line at most
// v3.61 SD361: snappier (USER_FEEDBACK_v360 QA 2, "not very snappy"): 0.5 s of quiet (was 2 s), a pick at once (0.25 s, was
// 0.8 s, and no minimum gap after a pick), 1 s between two re-makes (was 4 s), the first retry after 1 s (was 3 s)
#define SDF_SETTLE_DEF 500u        // ms of quiet after a device event before the sound is made again ([Sound] FollowSettle)  // v3.61 SD361: was 2000
#define SDF_SETTLE_MIN 250u        // v3.61 SD361: was 500
#define SDF_SETTLE_MAX 10000u
#define SDF_PICK_SETTLE 250u       // after a pick in the row (the arrows step through the list)  // v3.61 SD361: was 800
#define SDF_MIN_GAP 1000u          // two re-makes for device events at least this far apart (a pick is not held by it)  // v3.61 SD361: was 4000
#define SDF_SETTLE_FLAP 2000u      // v3.61 SD361: the settle while a device flaps (a new burst of events within SDF_FLAP_GAP of the last)
#define SDF_FLAP_GAP 3000u         // v3.61 SD361: (a Bluetooth headset dropping and coming back every 1.5 s: v3.60's 2 s, no re-make each time)
#define SDF_SAME_MAX 2             // re-makes on the device it is already on (a dead one) per device event
#define SDF_TRIES 6                // failed attempts before giving up until the next device event  // v3.61 SD361: was 5
#define SDF_BACKOFF 1000u          // the first retry after a failure; doubled each time (1, 2, 4, 8, 16 s)  // v3.61 SD361: was 3000
#define SDF_STREAM_WAIT 3000u      // a stream that is starting (its header not read) is waited for at most this long
#define SDF_QUARTER 0x20000u
#define SDF_BUFBYTES 0x80000u

// ---------------------------------------------------------------- devices and their short names
typedef struct {
    WCHAR id[SDV_ID];              // the endpoint id ("{0.0.0.00000000}.{guid}")
    GUID guid;                     // DirectSound's device GUID (PKEY_AudioEndpoint_GUID)
    int hasGuid;
    char name[SDV_NAME];           // the friendly name ("Headphones (S6520)")
    char shortName[SDV_SHORT + 1]; // the row's value ("S6520")
} SdvDev;

static int SdvIeq(const char *a, const char *b) { return _stricmp(a, b) == 0; }
// the endpoint words Windows puts before the device's own name: "Headphones (S6520)" -> the name is "S6520"
static int SdvGenericOuter(const char *s)
{
    static const char *const k[] = { "Speakers", "Speaker", "Headphones", "Headphone", "Headset", "Earphones", "Digital Output",
                                     "Digital Audio (HDMI)", "Digital Audio (S/PDIF)", "Digital Audio", "Line Out", "Output",
                                     "Internal AUX Jack", "Communications", "SPDIF Out", "HDMI" };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i)
        if (SdvIeq(s, k[i])) return 1;
    return 0;
}
static int SdvFiller(const char *w)  // words that say nothing about which device it is
{
    static const char *const k[] = { "Audio", "Device", "High", "Definition", "Gaming", "(R)", "(TM)", "-", "Sound", "Stereo" };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i)
        if (SdvIeq(w, k[i])) return 1;
    return 0;
}
// the words of s (spaces; "(R)" / "(TM)" cut off a word and dropped; parentheses of a word removed): count, words in w
static int SdvWords(const char *s, char w[][SDV_NAME], int max)
{
    int n = 0;
    while (*s && n < max) {
        int k = 0;
        while (*s == ' ' || *s == '\t') ++s;
        if (!*s) break;
        while (*s && *s != ' ' && *s != '\t' && k < SDV_NAME - 1) {
            if (!_strnicmp(s, "(R)", 3)) { s += 3; continue; }
            if (!_strnicmp(s, "(TM)", 4)) { s += 4; continue; }
            if (*s != '(' && *s != ')') w[n][k++] = *s;
            ++s;
        }
        while (*s && *s != ' ' && *s != '\t') ++s;
        w[n][k] = 0;
        if (k) ++n;
    }
    return n;
}
// words joined while they fit in max characters (the first word cut hard when it alone is too long)
static void SdvJoinFit(char w[][SDV_NAME], int n, int max, char *out)
{
    int i, len = 0;
    out[0] = 0;
    for (i = 0; i < n; ++i) {
        const int l = (int)strlen(w[i]);
        if (!len) {
            int c = l > max ? max : l;
            memcpy(out, w[i], c);
            out[c] = 0;
            len = c;
            if (l > max) break;
            continue;
        }
        if (len + 1 + l > max) break;
        out[len++] = ' ';
        memcpy(out + len, w[i], l + 1);
        len += l;
    }
}
// the device part of a friendly name: the words used for the short name (filler dropped when others remain)
static int SdvBaseWords(const char *full, char w[][SDV_NAME], int max)
{
    char outer[SDV_NAME], inner[SDV_NAME], tmp[16][SDV_NAME];
    const char *open = NULL, *p;
    int depth = 0, n, i, k = 0;
    size_t ol;
    // "Outer (Inner)": the last top-level parenthesis group at the end is the inner part
    for (p = full; *p; ++p) {
        if (*p == '(') { if (depth == 0) open = p; ++depth; }
        else if (*p == ')' && depth > 0) --depth;
    }
    ol = strlen(full);
    while (ol && full[ol - 1] == ' ') --ol;
    inner[0] = 0;
    strncpy_s(outer, sizeof outer, full, _TRUNCATE);
    if (open && ol && full[ol - 1] == ')' && open > full) {
        size_t a = (size_t)(open - full), b = ol - 1 - (size_t)(open - full) - 1;
        while (a && full[a - 1] == ' ') --a;
        if (a < sizeof outer) { memcpy(outer, full, a); outer[a] = 0; }
        if (b < sizeof inner) { memcpy(inner, open + 1, b); inner[b] = 0; }
        if (!_stricmp(inner, "R") || !_stricmp(inner, "TM")) inner[0] = 0, strncpy_s(outer, sizeof outer, full, _TRUNCATE);
    }
    n = SdvWords(inner[0] && SdvGenericOuter(outer) ? inner : outer, tmp, 16);
    for (i = 0; i < n; ++i)
        if (!SdvFiller(tmp[i]) && k < max) strcpy_s(w[k++], SDV_NAME, tmp[i]);
    if (!k) {  // all filler: the outer words as they are ("Digital Audio (HDMI) (High Definition Audio Device)")
        n = SdvWords(outer, tmp, 16);
        for (i = 0; i < n && k < max; ++i)
            if (strcmp(tmp[i], "-")) strcpy_s(w[k++], SDV_NAME, tmp[i]);
    }
    if (!k) strcpy_s(w[k++], SDV_NAME, "Device");
    return k;
}
// a device's short name (13 characters at most)
static void SdvShort(const char *full, char *out /* SDV_SHORT + 1 */)
{
    char w[16][SDV_NAME];
    const int n = SdvBaseWords(full ? full : "", w, 16);
    SdvJoinFit(w, n, SDV_SHORT, out);
}
// every device's short name, unique in the list: a duplicate gets its first word the others lack, else a number
static void SdvShortAll(SdvDev *d, int n)
{
    static char orig[SDV_DEVS * 2][SDV_SHORT + 1];  // the names before any change: one duplicate set is judged as a whole
    int i, j;
    if (n > SDV_DEVS * 2) n = SDV_DEVS * 2;
    for (i = 0; i < n; ++i) SdvShort(d[i].name, d[i].shortName), strcpy_s(orig[i], sizeof orig[i], d[i].shortName);
    for (i = 0; i < n; ++i) {
        int dup = 0;
        for (j = 0; j < n; ++j)
            if (j != i && !_stricmp(orig[i], orig[j])) dup = 1;
        if (!dup) continue;
        {
            char wi[16][SDV_NAME], wj[16][SDV_NAME], pick[SDV_NAME] = "";
            const int ni = SdvBaseWords(d[i].name, wi, 16);
            int k;
            for (k = 0; k < ni && !pick[0]; ++k) {
                int inOther = 0, inShort = 0, m;
                char sw[16][SDV_NAME];
                const int ns = SdvWords(orig[i], sw, 16);
                for (m = 0; m < ns; ++m)
                    if (!_stricmp(sw[m], wi[k])) inShort = 1;
                for (j = 0; j < n && !inOther; ++j) {
                    int nj, q;
                    if (j == i || _stricmp(orig[i], orig[j])) continue;
                    nj = SdvBaseWords(d[j].name, wj, 16);
                    for (q = 0; q < nj; ++q)
                        if (!_stricmp(wj[q], wi[k])) inOther = 1;
                }
                if (!inShort && !inOther) strcpy_s(pick, sizeof pick, wi[k]);
            }
            if (pick[0]) {  // the short name's words + the pick (abbreviated); the short name's later words go first when long
                static const char *const kAbbr[][2] = { { "Hands-Free", "HF" }, { "Digital", "Dig" }, { "Output", "Out" },
                                                        { "Headphones", "Phones" }, { "Speakers", "Spk" } };
                char sw[16][SDV_NAME], t[SDV_NAME * 2];
                int ns = SdvWords(orig[i], sw, 15), a;
                for (a = 0; a < (int)(sizeof kAbbr / sizeof kAbbr[0]); ++a)
                    if (!_stricmp(pick, kAbbr[a][0])) strcpy_s(pick, sizeof pick, kAbbr[a][1]);
                for (;;) {
                    int m;
                    t[0] = 0;
                    for (m = 0; m < ns; ++m) strcat_s(t, sizeof t, sw[m]), strcat_s(t, sizeof t, " ");
                    strcat_s(t, sizeof t, pick);
                    if ((int)strlen(t) <= SDV_SHORT || ns <= 1) break;
                    --ns;  // drop the short name's last word (its first stays)
                }
                t[SDV_SHORT] = 0;
                while (t[0] && t[strlen(t) - 1] == ' ') t[strlen(t) - 1] = 0;
                strcpy_s(d[i].shortName, SDV_SHORT + 1, t);
            }
        }
    }
    for (i = 0; i < n; ++i) {  // still the same: a number
        int dup = 0, num = 1;
        for (j = 0; j < n; ++j)
            if (j != i && !_stricmp(d[i].shortName, d[j].shortName)) {
                dup = 1;
                if (j < i) ++num;
            }
        if (dup) {
            char t[SDV_SHORT + 8];
            sprintf_s(t, sizeof t, "%.*s %d", SDV_SHORT - 2, d[i].shortName, num);
            strcpy_s(d[i].shortName, SDV_SHORT + 1, t);
        }
    }
}

// ---------------------------------------------------------------- GUIDs as text ("{xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx}")
static void SdfFmtGuid(const GUID *g, char *out, size_t n)
{
    sprintf_s(out, n, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", (unsigned long)g->Data1, g->Data2, g->Data3,
              g->Data4[0], g->Data4[1], g->Data4[2], g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
}
static int SdfHex(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
// 1 = s is a GUID in braces (the case of the letters does not matter; spaces around it allowed)
static int SdfParseGuid(const char *s, GUID *g)
{
    static const int kLen[5] = { 8, 4, 4, 4, 12 };
    unsigned char b[16];
    int part, k = 0, i;
    if (!s) return 0;
    while (*s == ' ') ++s;
    if (*s++ != '{') return 0;
    for (part = 0; part < 5; ++part) {
        if (part && *s++ != '-') return 0;
        for (i = 0; i < kLen[part]; i += 2) {
            const int h = SdfHex(s[0]), l = h < 0 ? -1 : SdfHex(s[1]);
            if (h < 0 || l < 0) return 0;
            b[k++] = (unsigned char)(h * 16 + l);
            s += 2;
        }
    }
    if (*s++ != '}') return 0;
    while (*s == ' ') ++s;
    if (*s) return 0;
    g->Data1 = (DWORD)b[0] << 24 | (DWORD)b[1] << 16 | (DWORD)b[2] << 8 | b[3];
    g->Data2 = (WORD)(b[4] << 8 | b[5]);
    g->Data3 = (WORD)(b[6] << 8 | b[7]);
    memcpy(g->Data4, b + 8, 8);
    return 1;
}
static int SdfParseGuidW(const WCHAR *w, GUID *g)
{
    char s[64];
    int i;
    if (!w) return 0;
    for (i = 0; w[i] && i < 63; ++i) s[i] = w[i] < 128 ? (char)w[i] : '?';
    s[i] = 0;
    return w[i] == 0 && SdfParseGuid(s, g);
}
// the GUID part of an endpoint id ("{0.0.0.00000000}.{12345678-...}": the last brace group)
static int SdfGuidFromId(const WCHAR *id, GUID *g)
{
    const WCHAR *o = id ? wcsrchr(id, L'{') : NULL;
    return o && SdfParseGuidW(o, g);
}
// the endpoint id an SH4Refined.muted entry's session identifier starts with ("{endpoint id}|\Device\...")
static int SdfMarkEndpoint(const WCHAR *sess, WCHAR *out, int n)
{
    const WCHAR *bar = sess ? wcschr(sess, L'|') : NULL;
    int len;
    if (!bar || bar == sess || n < 2) return 0;
    len = (int)(bar - sess);
    if (len >= n) return 0;
    memcpy(out, sess, len * sizeof(WCHAR));
    out[len] = 0;
    return sess[0] == L'{';
}
// a marker entry whose endpoint Windows no longer knows at all (IMMDeviceEnumerator::GetDevice failed) is dropped: that
// session can never be found again. An endpoint that exists but is not active now (a headset switched off) keeps it.
enum { SDF_MARK_KEEP, SDF_MARK_DROP };
static int SdfMarkAbsent(int parsed, HRESULT getDevice) { return parsed && FAILED(getDevice) ? SDF_MARK_DROP : SDF_MARK_KEEP; }

// ---------------------------------------------------------------- the row's list
enum { SDV_DEFAULT, SDV_PRESENT, SDV_ABSENT };
typedef struct { int kind, dev; char shortName[SDV_SHORT + 1]; } SdvItem;  // dev = index in the device list (PRESENT)
// the values: Default; the chosen device when it is not in the list (its kept name); every listed device. *cur = the value
// of the choice (0 = Default). Returns the count (1 .. SDV_MAX).
static int SdvRowBuild(const SdvDev *d, int n, int haveChoice, const GUID *choice, const char *choiceName, SdvItem *out, int *cur)
{
    int i, k = 0, found = -1;
    if (n > SDV_DEVS) n = SDV_DEVS;
    out[k].kind = SDV_DEFAULT, out[k].dev = -1, strcpy_s(out[k].shortName, sizeof out[k].shortName, "Default"), ++k;
    *cur = 0;
    if (haveChoice)
        for (i = 0; i < n; ++i)
            if (d[i].hasGuid && !memcmp(&d[i].guid, choice, sizeof(GUID))) found = i;
    if (haveChoice && found < 0) {
        char t[SDV_SHORT + 1];
        SdvShort(choiceName && choiceName[0] ? choiceName : "Not connected", t);
        out[k].kind = SDV_ABSENT, out[k].dev = -1, strcpy_s(out[k].shortName, sizeof out[k].shortName, t);
        *cur = k++;
    }
    for (i = 0; i < n && k < SDV_MAX; ++i) {
        out[k].kind = SDV_PRESENT, out[k].dev = i;
        strcpy_s(out[k].shortName, sizeof out[k].shortName, d[i].shortName);
        if (i == found) *cur = k;
        ++k;
    }
    return k;
}
// a line of at most SDV_LINE characters: "<short>: <full name>." (the name cut with "..." when it does not fit)
static void SdvLineFull(const char *shortName, const char *full, char *out, size_t n)
{
    char t[160];
    const int room = SDV_LINE - (int)strlen(shortName) - 3;  // ": " and "."
    if (room < 8) {
        sprintf_s(t, sizeof t, "%s.", shortName);
    } else if ((int)strlen(full) <= room) {
        sprintf_s(t, sizeof t, "%s: %s.", shortName, full);
    } else {
        sprintf_s(t, sizeof t, "%s: %.*s...", shortName, room - 3, full);
    }
    t[SDV_LINE] = 0;
    strcpy_s(out, n, t);
}

// ---------------------------------------------------------------- the target device
// the device the game's sound should be on: the chosen one when it is listed (active), else Windows' default when it is
// listed; -1 = none (no output device). *chosen = 1 when it is the chosen one.
static int SdfTarget(const SdvDev *d, int n, int haveChoice, const GUID *choice, const WCHAR *defId, int *chosen)
{
    int i;
    *chosen = 0;
    if (haveChoice)
        for (i = 0; i < n; ++i)
            if (d[i].hasGuid && !memcmp(&d[i].guid, choice, sizeof(GUID))) {
                *chosen = 1;
                return i;
            }
    for (i = 0; defId && defId[0] && i < n; ++i)
        if (!_wcsicmp(d[i].id, defId)) return i;
    return -1;
}

// ---------------------------------------------------------------- the follow state machine
enum { SDF_IDLE, SDF_WAIT, SDF_GO };
typedef struct {
    DWORD lastEvent, settle;  // the last device event (or pick) and the quiet time it asks for
    DWORD nextTry, lastDone;  // a failed attempt: not before nextTry; the last re-make (done or failed)
    int attempts, gaveUp, everDone, events;
    int same, sameGo;         // re-makes on the same device since the last event (a dead device that is still the target)
    DWORD since;              // v3.61 SD361: the first notification (or pick) not yet answered by a re-make (valid while sinceOn)
    int sinceOn, sincePick;   // v3.61 SD361: since is set; it was a pick in the row
    int pick;                 // v3.61 SD361: the latest event is a pick: the minimum gap does not hold it
    int flaps;                // v3.61 SD361: bursts of device events that came soon after the one before (a flapping device)
    int lastPick;             // v3.61 SD361: the last event was a pick (kept after the re-make; not counted as a burst)
} SdfState;
typedef struct {
    int enabled;      // [Sound] FollowDevice and the game has its sound
    int haveTarget;   // SdfTarget found a device
    int targetIsCur;  // it is the device DirectSound plays on now
    int curDead;      // the device DirectSound plays on went away (or its buffers are lost) since it was made
    int safe;         // a safe moment (SdfSafeNow)
} SdfIn;
// a device event (or a pick: pick = 1). at = when Windows' notification came (the callback's tick; 0 = now): the time to the
// sound back counts from the first one not yet answered (v3.61 SD361; at more than a minute before now counts as now)
static void SdfEvent(SdfState *s, DWORD now, DWORD settle, DWORD at, int pick)
{
    if (!pick && !s->lastPick && s->events) {  // a new burst soon after a re-make answered the last one (not a pick): a flapping device waits the longer settle
        const DWORD gap = now - s->lastEvent;
        if (gap >= SDF_FLAP_GAP) s->flaps = 0;
        else if (gap >= s->settle && s->everDone && (LONG)(s->lastDone - s->lastEvent) >= 0) ++s->flaps;
    }
    if (!pick && s->flaps && settle < SDF_SETTLE_FLAP) settle = SDF_SETTLE_FLAP;
    s->lastEvent = now, s->settle = settle;
    s->attempts = 0, s->gaveUp = 0, s->same = 0;
    s->pick = pick, s->lastPick = pick;
    if (!at || now - at > 60000u) at = now;
    if (!s->sinceOn) s->sinceOn = 1, s->since = at, s->sincePick = pick;
    ++s->events;
}
// v3.61 SD361: after a re-make that worked: ms from the first unanswered notification (or pick) to now (the sound back);
// -1 = none (a dead device made again with no event); *pick = it began with a pick. Clears it.
static long SdfTakeLatency(SdfState *s, DWORD now, int *pick)
{
    long ms = -1;
    *pick = 0;
    if (s->sinceOn) ms = (long)(now - s->since), *pick = s->sincePick;
    s->sinceOn = 0, s->sincePick = 0;
    return ms;
}
static int SdfStep(SdfState *s, const SdfIn *in, DWORD now)
{
    if (!in->enabled || !in->haveTarget) return SDF_IDLE;  // nothing to move to: stay (silent when the device is gone)
    if (in->targetIsCur && !in->curDead) {
        s->attempts = 0, s->gaveUp = 0;
        return SDF_IDLE;
    }
    if (s->gaveUp) return SDF_IDLE;  // until the next device event
    if (in->targetIsCur && s->same >= SDF_SAME_MAX) return SDF_IDLE;  // dead but still the target: twice per device event at most
    if (s->events && now - s->lastEvent < s->settle) return SDF_WAIT;
    if (s->attempts && (LONG)(now - s->nextTry) < 0) return SDF_WAIT;
    if (s->everDone && !s->pick && now - s->lastDone < SDF_MIN_GAP) return SDF_WAIT;  // v3.61 SD361: + a pick goes at once
    if (!in->safe) return SDF_WAIT;
    s->sameGo = in->targetIsCur;
    return SDF_GO;
}
static void SdfResult(SdfState *s, int ok, DWORD now)
{
    s->lastDone = now, s->everDone = 1;
    s->same += s->sameGo, s->sameGo = 0;
    if (ok) {
        s->attempts = 0, s->gaveUp = 0;
        s->pick = 0;  // v3.61 SD361: the next device event keeps the gap again
        return;
    }
    if (++s->attempts >= SDF_TRIES) {
        s->gaveUp = 1;
        return;
    }
    s->nextTry = now + (SDF_BACKOFF << (s->attempts - 1));
}
// v3.61 SD361: the device open on a thread of its own (sndfollow.inc SdfPrep). The game thread starts it when SdfStep says go and,
// at each frame end until it is done, still asks SdfStep: a done open is used when SdfStep says go and its device is still the
// target; kept while SdfStep waits (a moment that is not safe, a new event settling) on the same target for SDF_PREP_KEEP at most;
// dropped otherwise (the target changed, nothing to do any more, too old: the next go opens again). A thread that has not
// returned after SDF_PREP_MAX is let go (a failed attempt: the back-off); it releases what it made when it returns.
#define SDF_PREP_MAX 8000u
#define SDF_PREP_KEEP 10000u
enum { SDP_IDLE, SDP_RUN, SDP_DONE, SDP_LET_GO };  // the job's state (the open's thread: RUN -> DONE; let go: RUN -> LET_GO -> IDLE)
enum { SDP_KEEP, SDP_USE, SDP_DROP };
static int SdfPrepUse(int step, int sameTarget, DWORD age)
{
    if (!sameTarget || age >= SDF_PREP_KEEP) return SDP_DROP;
    if (step == SDF_GO) return SDP_USE;
    return step == SDF_WAIT ? SDP_KEEP : SDP_DROP;
}
static int SdfPrepHung(DWORD running) { return running >= SDF_PREP_MAX; }

// a safe moment: never while Quick Load from the pause holds the sound; a stream whose header is still being read is waited
// for (SDF_STREAM_WAIT at most: its buffer does not exist yet, so going on then is harmless)
static int SdfSafeNow(int qlHeld, int streamStarting, DWORD waited)
{
    if (qlHeld) return 0;
    if (streamStarting && waited < SDF_STREAM_WAIT) return 0;
    return 1;
}

// after a move: the game's new sound session is muted at once when Refined holds the game muted behind other windows (Background
// Mute by the sound session); in front, or with Play, it is left as Windows makes it
static int SdfMuteAgain(int sessionMute, int watchAlive, int muteWanted) { return sessionMute && watchAlive && muteWanted; }

// ---------------------------------------------------------------- the game's buffers
// a SndPack slot plays when the request layer that holds it is playing (states 1, 3 fading out, 4 fading in, 5) and its
// request is not paused (SndMgr 0x40E4C0 pauses every request: Pause stops the buffer; Resume plays it again)
static int SdfSlotPlays(int layerState, int paused)
{
    return (layerState == 1 || layerState == 3 || layerState == 4 || layerState == 5) && !paused;
}
// the creation flags of a re-made buffer from the old one's DSBCAPS flags (the location bits dropped); fallback = the kind's
#define SDF_DSBCAPS_KEEP 0x0007FFF0u  // CTRL3D .. LOCDEFER, without PRIMARYBUFFER / STATIC / LOCHARDWARE / LOCSOFTWARE
static DWORD SdfCreateFlags(int capsOk, DWORD caps, int is3d, int fx)
{
    if (capsOk && (caps & 0x80u)) return caps & SDF_DSBCAPS_KEEP & ~0x0000000Cu;
    return (is3d ? 0x10u : 0x40u) | 0x80u | (fx ? 0x200u : 0u);  // CTRL3D or CTRLPAN, CTRLVOLUME, CTRLFX
}
// a stream channel's quarters that are in its DirectSound buffer (copied there, not played out yet: states 2 and 5): copied
// again into the new buffer from the channel's own decoded pcm; the others stay silent until the game's next Feed
static int SdfStreamMask(const char qstate[4])
{
    int q, m = 0;
    for (q = 0; q < 4; ++q)
        if (qstate[q] == 2 || qstate[q] == 5) m |= 1 << q;
    return m;
}
// a SndPack slot's read state (SndPackSlot +0x20 .. +0x37)
typedef struct { unsigned rd, loopStart, end; int loop; char qstate[4]; } SdfSlotSt;
// 1 = the state can be refilled from a block of size bytes (offsets inside it; a loop that cannot advance is not one)
static int SdfSlotOk(const SdfSlotSt *s, SIZE_T size)
{
    if (s->end > size || s->rd > s->end) return 0;
    if (s->loop && (s->loopStart >= s->end || s->loopStart > size)) return 0;
    return 1;
}
// the four quarters of a 0x80000-byte buffer filled from src at s->rd, as the game's Play2D / Play3D / PlayMusic do (each
// quarter: a whole 0x20000 of the sound; or its rest, then from the loop start again; or its rest and silence, state 2;
// or silence, state 2). The caller checked SdfSlotOk.
static void SdfRefill(BYTE *dst, const BYTE *src, SdfSlotSt *s)
{
    unsigned off, n, left;
    int q;
    for (q = 0, off = 0; q < 4; ++q, off += SDF_QUARTER) {
        if (s->rd + SDF_QUARTER <= s->end) {
            memcpy(dst + off, src + s->rd, SDF_QUARTER);
            s->rd += SDF_QUARTER;
            s->qstate[q] = 1;
        } else if (s->loop) {
            n = s->end - s->rd;
            memcpy(dst + off, src + s->rd, n);
            left = SDF_QUARTER - n;
            s->qstate[q] = 1;
            while (left != 0) {
                n = s->end - s->loopStart;
                if (n >= left) {
                    memcpy(dst + off + SDF_QUARTER - left, src + s->loopStart, left);
                    s->rd = s->loopStart + left;
                    break;
                }
                memcpy(dst + off + SDF_QUARTER - left, src + s->loopStart, n);
                left -= n;
            }
        } else if (s->end > s->rd) {
            n = s->end - s->rd;
            memcpy(dst + off, src + s->rd, n);
            left = SDF_QUARTER - n;
            s->rd = s->end;
            memset(dst + off + SDF_QUARTER - left, 0, left);
            s->qstate[q] = 2;
        } else {
            memset(dst + off, 0, SDF_QUARTER);
            s->qstate[q] = 2;
        }
    }
}

// ---------------------------------------------------------------- the ini
// [Sound] Device: "Default" (or empty / missing) = Windows' default; "{GUID}" = that device. 1 = a device, 0 = Default,
// -1 = neither (the caller logs it and uses Default)
static int SdfParseDevice(const char *s, GUID *g)
{
    if (!s || !s[0] || !_stricmp(s, "Default")) return 0;
    return SdfParseGuid(s, g) ? 1 : -1;
}

#endif
