// v3.64 HS364: a stock-code check by length + MD5, so that neither the source nor the dll carries the exe's bytes.
// A check of a long stretch of the game's code (a whole function, or byte checks of neighbouring addresses that would
// spell one) keeps only its length and the MD5 of the stock bytes (lower-case hex, 32 digits); the running exe passes
// when the MD5 of exactly that many bytes at the address is the same (any changed byte fails, as memcmp did). The MD5
// is loghealth_sim.h's (RFC 1321). Native test: test\stockhash_sim_test.c (test\build_stockhash_test.cmd) checks the
// MD5, the refusals and every hashed check in src\ against SH4Decomp orig\sh4.exe (GOG v7, md5 15a85581).
#ifndef STOCKHASH_SIM_H
#define STOCKHASH_SIM_H
#include <string.h>
#include "loghealth_sim.h"

#define STOCK_MD5_LEN 32
// 1 when the len bytes at p have the MD5 md5hex (lower-case hex); 0 for any other bytes, a bad length or no hash
static int StockHashOk(const void *p, int len, const char *md5hex)
{
    LhMd5 m;
    unsigned char d[16];
    char hex[STOCK_MD5_LEN + 1];
    if (!p || len <= 0 || !md5hex || strlen(md5hex) != STOCK_MD5_LEN) return 0;
    LhMd5Init(&m);
    LhMd5Update(&m, p, (size_t)len);
    LhMd5Final(&m, d);
    LhHex(d, 16, hex);
    return !memcmp(hex, md5hex, STOCK_MD5_LEN);
}
#endif
