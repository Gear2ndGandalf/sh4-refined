// v3.60 SD360: native test of src\sndfollow_sim.h (test\build_sndfollow_test.cmd): the Audio Device row's short names (the
// user's own output devices of 2026-11-28 as Windows names them) and its list, GUID text, SH4Refined.muted's endpoint part,
// the target device, the follow state machine (the device gone, back, the default changed, a flapping Bluetooth headset, a
// failure mid-way, a pause, a stream starting, Quick Load's hold, a pick in the row, the give-up), the slot refill against the
// game's own fill loop (copied from the decomp's SndPack::Play2D), the stream quarters, the flags of a re-made buffer and
// which slots play.
#include <stdio.h>
#include <stdlib.h>
#include "../src/sndfollow_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void Dev(SdvDev *d, const char *name, const char *guid, const WCHAR *id)
{
    memset(d, 0, sizeof *d);
    strcpy_s(d->name, sizeof d->name, name);
    d->hasGuid = SdfParseGuid(guid, &d->guid);
    wcscpy_s(d->id, SDV_ID, id);
}

static void TestShort(void)
{
    static const struct { const char *full, *want; } k[] = {
        { "Headphones (S6520)", "S6520" },
        { "Headphones (G522 LIGHTSPEED - Wireless Mode)", "G522" },
        { "Headphones (G522 Gaming Headset)", "G522 Headset" },
        { "1 - XZ320QU S3 (AMD High Definition Audio Device)", "1 XZ320QU S3" },
        { "Realtek Digital Output (Realtek(R) Audio)", "Realtek" },
        { "Speakers (Realtek(R) Audio)", "Realtek" },
        { "Digital Audio (HDMI) (High Definition Audio Device)", "Digital Audio" },
        { "Speakers (Wireless Stereo Headset)", "Wireless" },
        { "LG TV (NVIDIA High Definition Audio)", "LG TV" },
        { "", "Device" },
        { "Speakers", "Speakers" },
    };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        char s[SDV_SHORT + 1];
        SdvShort(k[i].full, s);
        CHECK(!strcmp(s, k[i].want), "short name of \"%s\": \"%s\", want \"%s\"", k[i].full, s, k[i].want);
        CHECK(strlen(s) <= SDV_SHORT, "short name of \"%s\" within 13", k[i].full);
    }
}

static void TestShortAll(void)
{
    SdvDev d[6];
    int i, j;
    // the user's five active outputs (MMDevices, 2026-11-28)
    Dev(&d[0], "Headphones (S6520)", "{9f8154eb-8fe4-4a3c-bf9e-0c03970f091d}", L"{0.0.0.00000000}.{9f8154eb-8fe4-4a3c-bf9e-0c03970f091d}");
    Dev(&d[1], "Headphones (G522 LIGHTSPEED - Wireless Mode)", "{7c9dca87-c757-4a9f-be89-c4412d1254e0}", L"{0.0.0.00000000}.{7c9dca87-c757-4a9f-be89-c4412d1254e0}");
    Dev(&d[2], "1 - XZ320QU S3 (AMD High Definition Audio Device)", "{22e77220-970b-40bd-aba2-0620d66424b4}", L"{0.0.0.00000000}.{22e77220-970b-40bd-aba2-0620d66424b4}");
    Dev(&d[3], "2 - XZ320QU S3 (AMD High Definition Audio Device)", "{f432372d-5e62-4945-a9cc-4f979269cab8}", L"{0.0.0.00000000}.{f432372d-5e62-4945-a9cc-4f979269cab8}");
    Dev(&d[4], "Realtek Digital Output (Realtek(R) Audio)", "{6a0eeafb-5ad9-4e49-9025-de53987a9554}", L"{0.0.0.00000000}.{6a0eeafb-5ad9-4e49-9025-de53987a9554}");
    SdvShortAll(d, 5);
    CHECK(!strcmp(d[0].shortName, "S6520"), "S6520: %s", d[0].shortName);
    CHECK(!strcmp(d[1].shortName, "G522"), "G522: %s", d[1].shortName);
    CHECK(!strcmp(d[2].shortName, "1 XZ320QU S3"), "1 XZ320QU S3: %s", d[2].shortName);
    CHECK(!strcmp(d[3].shortName, "2 XZ320QU S3"), "2 XZ320QU S3: %s", d[3].shortName);
    CHECK(!strcmp(d[4].shortName, "Realtek"), "Realtek: %s", d[4].shortName);
    // the G522's two modes and its Bluetooth pair (the names differ only after the shared words)
    Dev(&d[0], "Headphones (G522 LIGHTSPEED - USB Mode)", "{365b57a2-d3b0-4006-8295-e90f805a7658}", L"a");
    Dev(&d[1], "Headphones (G522 LIGHTSPEED - Wireless Mode)", "{7c9dca87-c757-4a9f-be89-c4412d1254e0}", L"b");
    Dev(&d[2], "Headphones (G522 Gaming Headset)", "{11d27230-d516-4b66-9773-a70806795737}", L"c");
    Dev(&d[3], "Headset (G522 Gaming Headset Hands-Free)", "{1487575d-759e-44bd-8723-a1249b50b21f}", L"d");
    Dev(&d[4], "Realtek Digital Output (Realtek(R) Audio)", "{6a0eeafb-5ad9-4e49-9025-de53987a9554}", L"e");
    Dev(&d[5], "Speakers (Realtek(R) Audio)", "{62764bb6-4a85-4f8b-a211-a523273ef455}", L"f");
    SdvShortAll(d, 6);
    printf("short names: \"%s\" \"%s\" \"%s\" \"%s\" \"%s\" \"%s\"\n", d[0].shortName, d[1].shortName, d[2].shortName,
           d[3].shortName, d[4].shortName, d[5].shortName);
    for (i = 0; i < 6; ++i) {
        CHECK(strlen(d[i].shortName) > 0 && strlen(d[i].shortName) <= SDV_SHORT, "%d: \"%s\" 1..13", i, d[i].shortName);
        for (j = 0; j < i; ++j)
            CHECK(_stricmp(d[i].shortName, d[j].shortName), "unique: %d \"%s\" = %d \"%s\"", i, d[i].shortName, j, d[j].shortName);
    }
    CHECK(strstr(d[0].shortName, "USB") != NULL, "the USB mode says USB: %s", d[0].shortName);
    CHECK(strstr(d[1].shortName, "Wireless") != NULL || strstr(d[1].shortName, "Wirel") != NULL, "the wireless mode says it: %s", d[1].shortName);
    CHECK(!strcmp(d[3].shortName, "G522 HF"), "the hands-free one: HF (%s)", d[3].shortName);
    CHECK(!strcmp(d[4].shortName, "Realtek Dig") && !strcmp(d[5].shortName, "Realtek"), "the two Realteks: %s / %s", d[4].shortName, d[5].shortName);
    // two of exactly the same name: numbered
    Dev(&d[0], "Speakers (USB Audio)", "{00000000-0000-0000-0000-000000000001}", L"x");
    Dev(&d[1], "Speakers (USB Audio)", "{00000000-0000-0000-0000-000000000002}", L"y");
    SdvShortAll(d, 2);
    CHECK(_stricmp(d[0].shortName, d[1].shortName) && strlen(d[1].shortName) <= SDV_SHORT, "same names numbered: \"%s\" / \"%s\"",
          d[0].shortName, d[1].shortName);
}

static void TestGuid(void)
{
    GUID g, h;
    char s[64];
    WCHAR id[] = L"{0.0.0.00000000}.{12345678-9abc-4def-8123-456789abcdef}";
    CHECK(SdfParseGuid("{12345678-9abc-4def-8123-456789abcdef}", &g), "a GUID parses");
    CHECK(g.Data1 == 0x12345678 && g.Data2 == 0x9abc && g.Data3 == 0x4def && g.Data4[0] == 0x81 && g.Data4[7] == 0xef, "its parts");
    SdfFmtGuid(&g, s, sizeof s);
    CHECK(!strcmp(s, "{12345678-9ABC-4DEF-8123-456789ABCDEF}"), "formatted: %s", s);
    CHECK(SdfParseGuid(s, &h) && !memcmp(&g, &h, sizeof g), "a round trip");
    CHECK(SdfParseGuid("  {12345678-9ABC-4DEF-8123-456789ABCDEF}  ", &h), "spaces around it");
    CHECK(!SdfParseGuid("12345678-9ABC-4DEF-8123-456789ABCDEF", &h), "no braces: not one");
    CHECK(!SdfParseGuid("{12345678-9ABC-4DEF-8123-456789ABCDE}", &h), "short: not one");
    CHECK(!SdfParseGuid("{12345678-9ABC-4DEF-8123-456789ABCDEFF}", &h), "long: not one");
    CHECK(!SdfParseGuid("{G0D08909-6635-4E52-8DCF-4C8675D188BF}", &h), "not hex: not one");
    CHECK(!SdfParseGuid(NULL, &h), "NULL");
    CHECK(SdfGuidFromId(id, &h) && !memcmp(&g, &h, sizeof g), "an endpoint id's GUID");
    CHECK(!SdfGuidFromId(L"no braces", &h), "an id without one");
    CHECK(SdfParseDevice("Default", &h) == 0 && SdfParseDevice("default", &h) == 0 && SdfParseDevice("", &h) == 0, "Default");
    CHECK(SdfParseDevice("{12345678-9abc-4def-8123-456789abcdef}", &h) == 1 && !memcmp(&g, &h, sizeof g), "a device");
    CHECK(SdfParseDevice("Headphones", &h) == -1, "neither: -1 (logged, Default)");
}

static void TestMark(void)
{
    WCHAR out[256];
    // SH4Refined.muted's entry of 2026-11-27 22:03:56 (the play folder's copy): its device no longer exists
    const WCHAR *sess = L"{0.0.0.00000000}.{12345678-9abc-4def-8123-456789abcdef}|\\Device\\HarddiskVolume1\\Games\\Silent Hill 4\\SILENT HILL 4.exe%b{00000000-0000-0000-0000-000000000000}";
    CHECK(SdfMarkEndpoint(sess, out, 256) && !wcscmp(out, L"{0.0.0.00000000}.{12345678-9abc-4def-8123-456789abcdef}"), "the endpoint part");
    CHECK(!SdfMarkEndpoint(L"no bar here", out, 256), "no bar: none");
    CHECK(!SdfMarkEndpoint(L"|starts with a bar", out, 256), "an empty endpoint: none");
    CHECK(!SdfMarkEndpoint(sess, out, 10), "too long for the buffer: none");
    CHECK(SdfMarkAbsent(1, (HRESULT)0x80070490) == SDF_MARK_DROP, "GetDevice failed (E_NOTFOUND): dropped");
    CHECK(SdfMarkAbsent(1, S_OK) == SDF_MARK_KEEP, "the device exists (switched off, unplugged): kept");
    CHECK(SdfMarkAbsent(0, (HRESULT)0x80070490) == SDF_MARK_KEEP, "no endpoint part: kept as v3.58 does");
}

static void TestRow(void)
{
    SdvDev d[3];
    SdvItem it[SDV_MAX];
    GUID g;
    int n, cur;
    char line[128];
    Dev(&d[0], "Headphones (S6520)", "{9f8154eb-8fe4-4a3c-bf9e-0c03970f091d}", L"s");
    Dev(&d[1], "Headphones (G522 LIGHTSPEED - Wireless Mode)", "{7c9dca87-c757-4a9f-be89-c4412d1254e0}", L"g");
    Dev(&d[2], "1 - XZ320QU S3 (AMD High Definition Audio Device)", "{22e77220-970b-40bd-aba2-0620d66424b4}", L"m");
    SdvShortAll(d, 3);
    n = SdvRowBuild(d, 3, 0, NULL, NULL, it, &cur);
    CHECK(n == 4 && cur == 0 && it[0].kind == SDV_DEFAULT && !strcmp(it[0].shortName, "Default"), "Default + 3, on Default");
    CHECK(it[1].kind == SDV_PRESENT && it[1].dev == 0 && it[3].dev == 2, "the devices in their order");
    SdfParseGuid("{7c9dca87-c757-4a9f-be89-c4412d1254e0}", &g);
    n = SdvRowBuild(d, 3, 1, &g, "Headphones (G522 LIGHTSPEED - Wireless Mode)", it, &cur);
    CHECK(n == 4 && cur == 2, "the chosen device present: its value (2), %d %d", n, cur);
    SdfParseGuid("{11d27230-d516-4b66-9773-a70806795737}", &g);
    n = SdvRowBuild(d, 3, 1, &g, "Headphones (G522 Gaming Headset)", it, &cur);
    CHECK(n == 5 && cur == 1 && it[1].kind == SDV_ABSENT && !strcmp(it[1].shortName, "G522 Headset"),
          "the chosen device not connected: value 1 by its kept name (%d, %d, %s)", n, cur, it[1].shortName);
    n = SdvRowBuild(d, 0, 1, &g, "", it, &cur);
    CHECK(n == 2 && cur == 1 && it[1].kind == SDV_ABSENT, "no device at all: Default and the chosen one");
    {
        SdvDev many[12];
        int i;
        for (i = 0; i < 12; ++i) {
            char nm[32], gs[64];
            sprintf_s(nm, sizeof nm, "Speakers (Box %d)", i);
            sprintf_s(gs, sizeof gs, "{00000000-0000-0000-0000-0000000000%02d}", i);
            Dev(&many[i], nm, gs, L"z");
        }
        SdvShortAll(many, 12);
        n = SdvRowBuild(many, 12, 0, NULL, NULL, it, &cur);
        CHECK(n == SDV_MAX, "at most %d values (%d)", SDV_MAX, n);
    }
    SdvLineFull("S6520", "Headphones (S6520)", line, sizeof line);
    CHECK(!strcmp(line, "S6520: Headphones (S6520)."), "the line: %s", line);
    SdvLineFull("1 XZ320QU S3", "1 - XZ320QU S3 (AMD High Definition Audio Device)", line, sizeof line);
    CHECK(strlen(line) <= SDV_LINE && !strncmp(line, "1 XZ320QU S3: 1 - XZ320QU S3 (AMD", 33) && strstr(line, "...") != NULL,
          "a long name cut to 52 with ...: %s (%d)", line, (int)strlen(line));
}

static void TestTarget(void)
{
    SdvDev d[2];
    GUID g;
    int chosen, t;
    Dev(&d[0], "Headphones (S6520)", "{9f8154eb-8fe4-4a3c-bf9e-0c03970f091d}", L"{0.0.0.00000000}.{9f8154eb-8fe4-4a3c-bf9e-0c03970f091d}");
    Dev(&d[1], "1 - XZ320QU S3 (AMD High Definition Audio Device)", "{22e77220-970b-40bd-aba2-0620d66424b4}", L"{0.0.0.00000000}.{22e77220-970b-40bd-aba2-0620d66424b4}");
    t = SdfTarget(d, 2, 0, NULL, L"{0.0.0.00000000}.{22E77220-970B-40BD-ABA2-0620D66424B4}", &chosen);
    CHECK(t == 1 && !chosen, "Default: Windows' default (the id's case does not matter)");
    SdfParseGuid("{9f8154eb-8fe4-4a3c-bf9e-0c03970f091d}", &g);
    t = SdfTarget(d, 2, 1, &g, d[1].id, &chosen);
    CHECK(t == 0 && chosen, "a chosen device present: it, whatever the default");
    SdfParseGuid("{11d27230-d516-4b66-9773-a70806795737}", &g);
    t = SdfTarget(d, 2, 1, &g, d[1].id, &chosen);
    CHECK(t == 1 && !chosen, "the chosen device not connected: Windows' default");
    t = SdfTarget(d, 2, 1, &g, L"", &chosen);
    CHECK(t == -1, "neither: none");
}

static SdfIn In(int en, int have, int isCur, int dead, int safe)
{
    SdfIn in;
    in.enabled = en, in.haveTarget = have, in.targetIsCur = isCur, in.curDead = dead, in.safe = safe;
    return in;
}

static void TestFollow(void)
{
    SdfState s;
    SdfIn in;
    DWORD t = 100000;
    int k, remakes;
    memset(&s, 0, sizeof s);
    in = In(1, 1, 1, 0, 1);
    CHECK(SdfStep(&s, &in, t) == SDF_IDLE, "on the right device: nothing");
    in = In(0, 1, 0, 1, 1);
    CHECK(SdfStep(&s, &in, t) == SDF_IDLE, "FollowDevice=0: nothing");
    // the headset goes away (the default moves to the monitor): wait for the settle, then go
    SdfEvent(&s, t, SDF_SETTLE_DEF);
    in = In(1, 1, 0, 1, 1);
    CHECK(SdfStep(&s, &in, t + 500) == SDF_WAIT, "the device gone: settle first");
    CHECK(SdfStep(&s, &in, t + SDF_SETTLE_DEF) == SDF_GO, "after 2 s of quiet: go");
    SdfResult(&s, 1, t + SDF_SETTLE_DEF);
    in = In(1, 1, 1, 0, 1);
    CHECK(SdfStep(&s, &in, t + SDF_SETTLE_DEF + 10) == SDF_IDLE, "on the new device: nothing");
    // the headset comes back and becomes the default again: a second re-make after the settle and the minimum gap
    t += 3000;
    SdfEvent(&s, t, SDF_SETTLE_DEF);
    in = In(1, 1, 0, 0, 1);
    CHECK(SdfStep(&s, &in, t + 1999) == SDF_WAIT, "back: settle");
    CHECK(SdfStep(&s, &in, t + 2000) == SDF_WAIT, "back: settled, but 3 s after the last re-make: the 4 s gap first");
    CHECK(SdfStep(&s, &in, s.lastDone + SDF_MIN_GAP) == SDF_GO, "back: go 4 s after the last re-make");
    t = s.lastDone + SDF_MIN_GAP - 2000;
    SdfResult(&s, 1, t + 2000);
    // the same device comes back as itself (the id unchanged) after it was gone: dead -> re-made on it
    t += 10000;
    SdfEvent(&s, t, SDF_SETTLE_DEF);
    in = In(1, 1, 1, 1, 1);
    CHECK(SdfStep(&s, &in, t + 2500) == SDF_GO, "the same device back, the old DirectSound dead: made again on it");
    SdfResult(&s, 1, t + 2500);
    // no target at all (every output gone): stay silent, nothing to do
    in = In(1, 0, 0, 1, 1);
    CHECK(SdfStep(&s, &in, t + 9000) == SDF_IDLE, "no device: nothing");
    // not a safe moment (Quick Load's hold, a stream starting): wait
    t += 20000;
    SdfEvent(&s, t, SDF_SETTLE_DEF);
    in = In(1, 1, 0, 0, 0);
    CHECK(SdfStep(&s, &in, t + 5000) == SDF_WAIT, "not safe: wait");
    CHECK(!SdfSafeNow(1, 0, 0) && !SdfSafeNow(1, 0, 99999), "Quick Load's hold: never");
    CHECK(!SdfSafeNow(0, 1, 100) && SdfSafeNow(0, 1, SDF_STREAM_WAIT) && SdfSafeNow(0, 0, 0), "a starting stream: 3 s at most");
    // a pause, a menu or a real-time cut-scene is a safe moment (the frame end runs; the buffers keep their play state:
    // SdfSlotPlays); a cut-scene's voice stream that is starting is waited for (SdfSafeNow); a film's modal loop 0x412EF0
    // presents by itself (no frame end): the move comes after the film
    in = In(1, 1, 0, 0, 1);
    CHECK(SdfStep(&s, &in, t + 5000) == SDF_GO, "safe again: go");
    // failures: back-off 3, 6, 12, 24 s, then give up until the next event
    SdfResult(&s, 0, t + 5000);
    CHECK(s.attempts == 1 && SdfStep(&s, &in, t + 5000 + 2999) == SDF_WAIT && SdfStep(&s, &in, t + 5000 + 4000) == SDF_GO, "retry after 3 s");
    SdfResult(&s, 0, t + 9000);
    CHECK(SdfStep(&s, &in, t + 9000 + 5999) == SDF_WAIT && SdfStep(&s, &in, t + 9000 + 6000) == SDF_GO, "then 6 s");
    SdfResult(&s, 0, t + 15000);
    SdfResult(&s, 0, t + 27000);
    SdfResult(&s, 0, t + 51000);
    CHECK(s.gaveUp && SdfStep(&s, &in, t + 999999) == SDF_IDLE, "five failures: given up");
    SdfEvent(&s, t + 1000000, SDF_SETTLE_DEF);
    CHECK(!s.gaveUp && SdfStep(&s, &in, t + 1000000 + 2000) == SDF_GO, "a new device event: tried again");
    // a Bluetooth headset flapping every 1.5 s for 30 s (09:37 - 09:59 in the event log): no re-make until it is quiet
    memset(&s, 0, sizeof s);
    remakes = 0;
    t = 500000;
    in = In(1, 1, 0, 1, 1);
    for (k = 0; k < 20; ++k) {
        DWORD u;
        SdfEvent(&s, t + 1500u * k, SDF_SETTLE_DEF);
        for (u = 0; u < 1500; u += 100)
            if (SdfStep(&s, &in, t + 1500u * k + u) == SDF_GO) ++remakes, SdfResult(&s, 1, t + 1500u * k + u);
    }
    CHECK(remakes == 0, "flapping: no re-make while it flaps (%d)", remakes);
    CHECK(SdfStep(&s, &in, t + 1500u * 19 + SDF_SETTLE_DEF) == SDF_GO, "quiet 2 s after the last: one re-make");
    // a pick in the row: 0.8 s
    memset(&s, 0, sizeof s);
    SdfEvent(&s, 700000, SDF_PICK_SETTLE);
    in = In(1, 1, 0, 0, 1);
    CHECK(SdfStep(&s, &in, 700700) == SDF_WAIT && SdfStep(&s, &in, 700800) == SDF_GO, "a pick: 0.8 s");
    SdfResult(&s, 1, 700800);
    SdfEvent(&s, 701000, SDF_PICK_SETTLE);
    CHECK(SdfStep(&s, &in, 701800) == SDF_WAIT && SdfStep(&s, &in, 700800 + SDF_MIN_GAP) == SDF_GO, "two re-makes 4 s apart at least");
    // the first start's state (no event yet) and a dead device: no settle needed
    memset(&s, 0, sizeof s);
    in = In(1, 1, 0, 1, 1);
    CHECK(SdfStep(&s, &in, 5) == SDF_GO, "no event yet: no settle");
    // dead but still the target with no device event (the keep-awake buffer lost, a create that failed): twice, then not again
    // until a device event (no loop of re-makes on a device that keeps failing)
    memset(&s, 0, sizeof s);
    in = In(1, 1, 1, 1, 1);
    CHECK(SdfStep(&s, &in, 1000) == SDF_GO, "dead on the target: made again");
    SdfResult(&s, 1, 1000);
    CHECK(SdfStep(&s, &in, 1000 + SDF_MIN_GAP) == SDF_GO, "still dead: once more");
    SdfResult(&s, 1, 1000 + SDF_MIN_GAP);
    CHECK(SdfStep(&s, &in, 1000 + 9 * SDF_MIN_GAP) == SDF_IDLE, "a third time: no (%d)", s.same);
    SdfEvent(&s, 100000, SDF_SETTLE_DEF);
    CHECK(SdfStep(&s, &in, 100000 + SDF_SETTLE_DEF) == SDF_GO, "a device event: again");
    in = In(1, 1, 0, 1, 1);
    SdfResult(&s, 1, 100000 + SDF_SETTLE_DEF);
    CHECK(SdfStep(&s, &in, 100000 + SDF_SETTLE_DEF + SDF_MIN_GAP) == SDF_GO, "another device as the target: not bounded by it");
}

// the decomp's SndPack::Play2D fill loop (sndpack_4089e0.cpp lines 524-557), word for word, as the reference
static void RefFill(unsigned char *p1, const unsigned char *data, SdfSlotSt *s)
{
    char *st = s->qstate;
    unsigned off, n, left;
    for (off = 0; off < 0x80000; off += 0x20000, st++) {
        if (s->rd + 0x20000 <= s->end) {
            memcpy(p1 + off, data + s->rd, 0x20000);
            s->rd += 0x20000;
            *st = 1;
        } else if (s->loop) {
            n = s->end - s->rd;
            memcpy(p1 + off, data + s->rd, n);
            left = 0x20000 - n;
            *st = 1;
            while (left != 0) {
                n = s->end - s->loopStart;
                if (n >= left) {
                    memcpy(p1 + off + 0x20000 - left, data + s->loopStart, left);
                    s->rd = s->loopStart + left;
                    break;
                }
                memcpy(p1 + off + 0x20000 - left, data + s->loopStart, n);
                left -= s->end - s->loopStart;
            }
        } else if (s->end > s->rd) {
            n = s->end - s->rd;
            memcpy(p1 + off, data + s->rd, n);
            left = 0x20000 - n;
            s->rd = s->end;
            memset(p1 + off + 0x20000 - left, 0, left);
            *st = 2;
        } else {
            memset(p1 + off, 0, 0x20000);
            *st = 2;
        }
    }
}

static void TestRefill(void)
{
    const unsigned size = 0x300000;
    unsigned char *src = (unsigned char *)malloc(size), *a = (unsigned char *)malloc(0x80000), *b = (unsigned char *)malloc(0x80000);
    static const struct { unsigned rd, loopStart, end; int loop; const char *what; } k[] = {
        { 0x2C, 0x2C, 0x2C0000, 0, "a long one-shot from its start" },
        { 0x250000, 0x2C, 0x2C0000, 0, "a one-shot near its end (rest + silence)" },
        { 0x2C0000, 0x2C, 0x2C0000, 0, "a one-shot at its end (silence)" },
        { 0x1F0000, 0x10000, 0x200000, 1, "a loop across its end" },
        { 0x1000, 0x1000, 0x9000, 1, "a short loop, many turns in a quarter" },
        { 0x150000, 0x100000, 0x180000, 1, "a music layer (seq*.pac) from the middle" },
    };
    unsigned i;
    int c;
    for (i = 0; i < size; ++i) src[i] = (unsigned char)(i * 7 + (i >> 9));
    for (c = 0; c < (int)(sizeof k / sizeof k[0]); ++c) {
        SdfSlotSt x, y;
        memset(&x, 0, sizeof x);
        x.rd = k[c].rd, x.loopStart = k[c].loopStart, x.end = k[c].end, x.loop = k[c].loop;
        y = x;
        memset(a, 0xAA, 0x80000), memset(b, 0x55, 0x80000);
        CHECK(SdfSlotOk(&x, size), "%s: refillable", k[c].what);
        SdfRefill(a, src, &x);
        RefFill(b, src, &y);
        CHECK(!memcmp(a, b, 0x80000), "%s: the same bytes as the game's fill", k[c].what);
        CHECK(x.rd == y.rd && !memcmp(x.qstate, y.qstate, 4), "%s: the same read position and quarter states", k[c].what);
    }
    {
        SdfSlotSt s;
        memset(&s, 0, sizeof s);
        s.rd = 0x10, s.end = size + 1;
        CHECK(!SdfSlotOk(&s, size), "an end past the block: not refilled");
        s.end = 0x100, s.rd = 0x200;
        CHECK(!SdfSlotOk(&s, size), "a read position past the end: not refilled");
        s.rd = 0x10, s.loop = 1, s.loopStart = 0x100;
        CHECK(!SdfSlotOk(&s, size), "a loop with no length: not refilled (the game's loop would never end)");
    }
    free(src), free(a), free(b);
}

static void TestBuffers(void)
{
    char q1[4] = { 2, 2, 1, 0 }, q2[4] = { 0, 5, 0, 4 }, q3[4] = { 0, 0, 0, 0 };
    CHECK(SdfStreamMask(q1) == 3, "quarters 0, 1 in the buffer");
    CHECK(SdfStreamMask(q2) == 2, "the last quarter copied (5)");
    CHECK(SdfStreamMask(q3) == 0, "none");
    CHECK(SdfSlotPlays(1, 0) && SdfSlotPlays(3, 0) && SdfSlotPlays(4, 0) && SdfSlotPlays(5, 0), "playing layers");
    CHECK(!SdfSlotPlays(1, 1), "a paused request (the pause menu): not played");
    CHECK(!SdfSlotPlays(0, 0) && !SdfSlotPlays(2, 0), "waiting / stopped layers: not played");
    CHECK(SdfMuteAgain(1, 1, 1), "behind other windows with Mute: the new session muted at once");
    CHECK(!SdfMuteAgain(1, 1, 0) && !SdfMuteAgain(0, 1, 1) && !SdfMuteAgain(1, 0, 1), "in front / SessionMute=0 / no watch thread: left");
    CHECK(SdfCreateFlags(1, 0x000080C0, 0, 0) == 0x80C0, "the old buffer's flags (GLOBALFOCUS kept)");
    CHECK(SdfCreateFlags(1, 0x0000029A, 1, 1) == 0x290, "LOCSOFTWARE / LOCHARDWARE dropped");
    CHECK(SdfCreateFlags(0, 0, 1, 1) == 0x290 && SdfCreateFlags(0, 0, 0, 0) == 0xC0, "no caps: the kind's own flags");
    CHECK(SdfCreateFlags(1, 0x11, 0, 0) == 0xC0, "caps without CTRLVOLUME (not a game buffer): the kind's own");
}

int main(void)
{
    TestShort();
    TestShortAll();
    TestGuid();
    TestMark();
    TestRow();
    TestTarget();
    TestFollow();
    TestRefill();
    TestBuffers();
    printf("sndfollow_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
