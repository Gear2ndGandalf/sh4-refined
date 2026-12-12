// v3.70 P2: native test of handshake_sim.h (the formats the Content Manager and Texture Studio read).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/handshake_sim.h"
static int g_fail, g_n;
#define CHECK(c) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int HasLine(const char *t, const char *line)  // a whole CRLF-terminated line
{
    char want[600];
    const char *p = t;
    size_t l = strlen(line);
    sprintf_s(want, sizeof want, "%s\r\n", line);
    while ((p = strstr(p, want)) != NULL) {
        if (p == t || p[-1] == '\n') return 1;
        p += l;
    }
    return 0;
}
int main(void)
{
    char buf[4096], line[2000];
    HsSession s;
    size_t n;
    memset(&s, 0, sizeof s);
    s.build = s.version = "3.70.0";
    s.game = "C:\\Games\\SILENT HILL 4";
    s.state = HsStateName(1, 0, 0);
    s.log = "C:\\Games\\SILENT HILL 4\\SH4Refined\\SH4Refined.log";
    s.customDir = "C:\\Games\\SILENT HILL 4\\SH4Refined\\custom";
    s.kinds = "widescreen,textures,fonts,presets,preview,cheats";
    s.pid = 4242; s.started = 1764000000; s.heartbeat = 1764000100; s.scanTime = 1764000050; s.cheatScanTime = 1764000050;
    s.contentEnabled = 1; s.layers = 3; s.packs = 2; s.wideKeys = 4; s.texKeys = 7; s.fonts = 1; s.ignored = 2; s.refused = 1;
    s.conflicts = 1; s.scan = 3; s.maxPacks = 31; s.cheatsEnabled = 1; s.cheatFiles = 1; s.cheats = 2; s.usable = 1; s.on = 1;
    s.menuFont = "EBGaramond"; s.menuFontFile = "C:\\Games\\SILENT HILL 4\\SH4Refined\\fonts\\EBGaramond.sh4font";  // v3.70 MERGE (P2 follow-up 4)
    s.cheatRefused = 1; s.cheatScan = 3; s.poke = 1; s.pokeDir = "D:\\x\\poke"; s.receiver = 0;
    n = HsFormatSession(buf, sizeof buf, &s);
    CHECK(n > 0 && n == strlen(buf));
    CHECK(strncmp(buf, "[Session]\r\nprotocol=1\r\n", 23) == 0);
    CHECK(HasLine(buf, "build=3.70.0") && HasLine(buf, "version=3.70.0") && HasLine(buf, "pid=4242"));
    CHECK(HasLine(buf, "started=1764000000") && HasLine(buf, "heartbeat=1764000100") && HasLine(buf, "state=play"));
    CHECK(HasLine(buf, "custom_dir=C:\\Games\\SILENT HILL 4\\SH4Refined\\custom"));
    CHECK(HasLine(buf, "[Content]") && HasLine(buf, "[Cheats]") && HasLine(buf, "[Live]"));
    CHECK(HasLine(buf, "wide_art_keys=4") && HasLine(buf, "texture_keys=7") && HasLine(buf, "scan=3") && HasLine(buf, "max_packs=31"));
    CHECK(HasLine(buf, "menu_font=EBGaramond") && HasLine(buf, "menu_font_file=C:\\Games\\SILENT HILL 4\\SH4Refined\\fonts\\EBGaramond.sh4font"));  // v3.70 MERGE
    CHECK(HasLine(buf, "kinds=widescreen,textures,fonts,presets,preview,cheats"));
    CHECK(HasLine(buf, "code_patches=0") && HasLine(buf, "usable=1") && HasLine(buf, "receiver=off") && HasLine(buf, "poke=1"));
    CHECK(strstr(buf, "[Content]") < strstr(buf, "[Cheats]") && strstr(buf, "[Cheats]") < strstr(buf, "[Live]"));
    // too small a buffer: 0, never an overrun
    CHECK(HsFormatSession(buf, 100, &s) == 0);
    // a hostile value cannot add a line or a section
    s.game = "C:\\a\r\n[Evil]\r\nx=1";
    HsFormatSession(buf, sizeof buf, &s);
    CHECK(!HasLine(buf, "[Evil]") && HasLine(buf, "game=C:\\a  [Evil]  x=1"));
    // states
    CHECK(!strcmp(HsStateName(0, 0, 0), "title") && !strcmp(HsStateName(1, 1, 0), "menu") && !strcmp(HsStateName(1, 0, 1), "movie"));
    // heartbeat timing, wrap-safe
    CHECK(HsHeartbeatDue(0, 0, 0) && !HsHeartbeatDue(1000, 0, 1) && !HsHeartbeatDue(4999, 0, 1) && HsHeartbeatDue(5000, 0, 1));
    CHECK(HsHeartbeatDue(100, 0xFFFFFF00u, 1) == 0 && HsHeartbeatDue(5000, 0xFFFFFF00u, 1) == 1);
    // the reader's rule
    CHECK(HsGameRunning(1000, 1015, 1) && !HsGameRunning(1000, 1016, 1) && !HsGameRunning(1000, 1001, 0) && !HsGameRunning(0, 5, 1));
    // time
    CHECK(HsUnixFromFileTime(116444736000000000ull) == 0 && HsUnixFromFileTime(116444736000000000ull + 25 * 10000000ull) == 25);
    CHECK(HsUnixFromFileTime(0) == 0 && HsUnixFromFileTime(116444736000000000ull - 1) == 0);
    // report header
    n = HsFormatReportHeader(line, sizeof line, "3.70.0", 3, 1764000050, "C:\\g\\custom");
    CHECK(n > 0 && strncmp(line, "# format 1\r\n# version 3.70.0\r\n# scan 3\r\n# scan_time 1764000050\r\n# custom_dir C:\\g\\custom\r\n# columns", 99) == 0);
    // report line: 8 columns = 7 TABs, CRLF
    n = HsFormatReportLine(line, sizeof line, "textures", "0123456789abcdef", "PackA", "PackA\\textures\\0123456789abcdef.dds", "conflict",
                           "lost to your own files", 349616ull, 1764000001);
    CHECK(n > 0 && n == strlen(line));
    {
        int tabs = 0;
        size_t i;
        for (i = 0; i < n; ++i) tabs += line[i] == '\t';
        CHECK(tabs == 7 && line[n - 2] == '\r' && line[n - 1] == '\n');
    }
    CHECK(strcmp(line, "textures\t0123456789abcdef\tPackA\tPackA\\textures\\0123456789abcdef.dds\tconflict\tlost to your own files\t349616\t1764000001\r\n") == 0);
    // a loose file: the layer column is empty (two TABs in a row); TAB / newline inside a name are cleaned
    n = HsFormatReportLine(line, sizeof line, "fonts", "my\tfont\n", "", "fonts\\my font.sh4font", "used", "", 10, 5);
    CHECK(n > 0 && strstr(line, "fonts\tmy font \t\tfonts\\my font.sh4font\tused\t\t10\t5\r\n") == line);
    // too long for the buffer: 0
    CHECK(HsFormatReportLine(line, 20, "textures", "k", "", "p", "used", "", 1, 1) == 0);
    // v3.75 B3-04: HsRemove's wait on a writer flag that is never cleared (a writer killed mid-write) ends: at process exit at
    // once, at an unload after HS_REMOVE_WAIT_MS (HsRemove's loop, with a fake clock of 1 ms a poll; the tick count wraps)
    {
        int exitMode;
        for (exitMode = 0; exitMode < 2; ++exitMode) {
            const unsigned t0 = 0xFFFFFF00u;  // GetTickCount near its wrap
            unsigned now = t0, polls = 0;
            volatile long writing = 1;        // set by the dead writer, never cleared
            while ((writing ? 1 : (writing = 1, 0)) && HsRemoveMayWait(exitMode, now - t0) && polls < 100000u) ++now, ++polls;
            CHECK(exitMode ? polls == 0 : polls == HS_REMOVE_WAIT_MS);
        }
        CHECK(HsRemoveMayWait(0, 0) && HsRemoveMayWait(0, HS_REMOVE_WAIT_MS - 1) && !HsRemoveMayWait(0, HS_REMOVE_WAIT_MS));
        CHECK(!HsRemoveMayWait(1, 0));
    }
    printf("handshake_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
