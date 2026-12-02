// v3.66 PK366: Gameplay > About, the in-game credits (the user, 2026-12-01; staging\options_layout\V365_LAYOUT.md L365-8).
// The row's line is built once from the plan's words: line 1 (OLW_GAMEPLAY_ABOUT_D, "SH4 Refined v3.65.0. Thanks to the QA
// testers:") with its version replaced by the build's own (SH4WM_VERSION), then line 2 (OLW_ABOUT_TESTERS, the four names).
// The description box wraps it into two lines (descfit.inc). Pure: test\loglevel_test.c.
#ifndef ABOUT_SIM_H
#define ABOUT_SIM_H
#include <string.h>

#define ABOUT_MAX 160  // the built line's buffer (about 100 characters)

// out = plan with its first "v<digit>[.0-9]*" replaced by "v" + version, then " " + names. 1 = done; 0 = it did not fit
// (out then holds the plan line alone, cut to fit).
static int AboutBuild(char *out, size_t n, const char *plan, const char *version, const char *names)
{
    const char *v = plan, *e;
    size_t pre, need;
    if (!out || !n) return 0;
    out[0] = 0;
    if (!plan) return 0;
    while (*v && !(v[0] == 'v' && v[1] >= '0' && v[1] <= '9' && (v == plan || v[-1] == ' '))) ++v;
    if (!*v || !version || !version[0]) {
        e = v = plan + strlen(plan);  // no version in the line: as it is
    } else {
        e = v + 1;
        while ((*e >= '0' && *e <= '9') || (*e == '.' && e[1] >= '0' && e[1] <= '9')) ++e;
    }
    pre = (size_t)(v - plan);
    need = pre + (v != e ? 1 + strlen(version) : 0) + strlen(e) + (names && names[0] ? 1 + strlen(names) : 0) + 1;
    if (need > n) {
        strncpy_s(out, n, plan, _TRUNCATE);
        return 0;
    }
    memcpy(out, plan, pre);
    out[pre] = 0;
    if (v != e) {
        strcat_s(out, n, "v");
        strcat_s(out, n, version);
    }
    strcat_s(out, n, e);
    if (names && names[0]) {
        strcat_s(out, n, " ");
        strcat_s(out, n, names);
    }
    return 1;
}
#endif
