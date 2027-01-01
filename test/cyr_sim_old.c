// v4.2.0 CYR: the words table as 4.1.0 made it (words_sim_410.h = src\words_sim.h of 4.1.0, untouched), for cyr_sim_test.c
#include <stdio.h>
#include "words_sim_410.h"
static WdTable g_old;
size_t OldSize(void) { return sizeof g_old; }
const void *OldTable(void) { return &g_old; }
void OldClear(void) { WdClear(&g_old); }
int OldRead(const void *p, size_t n) { return WdRead(&g_old, p, n); }
const char *OldText(const char *s) { return WdText(&g_old, s); }
const unsigned char *OldShow(const unsigned char *s) { return WdShow(&g_old, s); }
