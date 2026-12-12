// v3.75 B2-02: IniInt / IniStr read a key through the settings table (kIniKeys); a key that is not in it returns 0 / "" and,
// before v3.75, said nothing (B2-01: [Input] PadWatchThread=0 never worked). This is the "say it once" part, pure so
// test\inikeys_test.c can run it: 1 the first time a (section, key) pair is seen, 0 after that (and 0 when the list is full:
// a full list is a build bug the --gate in tools\audit_keys.py catches, never a flood of log lines).
#ifndef INIKEYS_SIM_H
#define INIKEYS_SIM_H
#include <string.h>
#define INIUNK_MAX 48
typedef struct { char section[40], key[56]; } IniUnkSeen;
static int IniUnkFirst(IniUnkSeen *seen, int *n, const char *section, const char *key)
{
    int i;
    for (i = 0; i < *n; ++i)
        if (!strcmp(seen[i].section, section) && !strcmp(seen[i].key, key)) return 0;
    if (*n >= INIUNK_MAX) return 0;
    strncpy_s(seen[*n].section, sizeof seen[*n].section, section, _TRUNCATE);
    strncpy_s(seen[*n].key, sizeof seen[*n].key, key, _TRUNCATE);
    ++*n;
    return 1;
}
#endif
