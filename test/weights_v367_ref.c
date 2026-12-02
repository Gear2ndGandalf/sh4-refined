// v3.68 A368: v3.67.0's ini reader, kept apart (test\weights_v367_ref.h = v3.67.0's src\weights_sim.h, byte for byte, md5
// db7714025baa84586885343fdadb633d) so test\weights_sim_test.c can prove that v3.67 reads every value v3.68 writes (a
// downgrade keeps the user's weights). Its own translation unit: both headers define the same static names.
#include <string.h>
#include "weights_v367_ref.h"

int V367NumOfText(const char *s, unsigned long long *v) { return WtNumOfText(s, v); }
int V367Parse(int list, const char *sect, unsigned len, unsigned *s) { return WtParse(list, sect, len, s, NULL); }
