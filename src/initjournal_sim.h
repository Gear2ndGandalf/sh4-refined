// v3.72 FIX (R372-001): the init journal and the patch gate (pure: memcpy only; test\initjournal_test.c).
// While Init runs (g_initJournalOn), every write into the exe / a module image / an IAT / a vtable first passes the
// gate, which copies the bytes about to be overwritten into a fixed pool (no heap). If Init faults, DllMain sets the
// fault flag (the gate refuses every later write) and restores the journal in reverse order: overlapping ranges end at
// the bytes from before the first write. A full journal sets `overflow` (the write still goes ahead; the rollback is
// then reported incomplete).
#ifndef INITJOURNAL_SIM_H
#define INITJOURNAL_SIM_H
#include <string.h>

#ifndef IJ_MAX_ENTRIES
#define IJ_MAX_ENTRIES 4096u          // ranges (v3.71 lists ~300 code ranges; data pokes come on top)
#endif
#ifndef IJ_POOL_BYTES
#define IJ_POOL_BYTES (256u * 1024u)  // original bytes of every range
#endif

typedef struct { unsigned char *addr; unsigned len, off; } IjEntry;
typedef struct {
    IjEntry e[IJ_MAX_ENTRIES];
    unsigned char pool[IJ_POOL_BYTES];
    unsigned n, used;   // entries recorded, pool bytes used
    int overflow;       // 1 = a range did not fit (entries or pool): the journal is not complete
} IjJournal;

typedef int (*IjWriteFn)(void *dst, const void *src, unsigned len);  // 1 = written

static void IjReset(IjJournal *j) { j->n = 0, j->used = 0, j->overflow = 0; }

// Copies len bytes at p (the bytes about to be overwritten). 1 = recorded, 0 = no room (overflow set).
static int IjRecord(IjJournal *j, const void *p, unsigned len)
{
    if (!len) return 1;
    if (j->n >= IJ_MAX_ENTRIES || len > IJ_POOL_BYTES - j->used) { j->overflow = 1; return 0; }
    j->e[j->n].addr = (unsigned char *)p;
    j->e[j->n].len = len;
    j->e[j->n].off = j->used;
    memcpy(j->pool + j->used, p, len);
    j->used += len;
    j->n++;
    return 1;
}

// The gate: 0 = refused (the fault flag is set: the caller skips its write); 1 = go ahead (recorded first when the
// journal is on).
static int IjGate(const volatile long *faulted, const volatile long *journalOn, IjJournal *j, const void *p, unsigned len)
{
    if (*faulted) return 0;
    if (*journalOn) IjRecord(j, p, len);
    return 1;
}

// Writes every recorded range back, the last one first. Returns the ranges written; *failed = 1 when a write failed
// (the others are still tried).
static unsigned IjRestore(const IjJournal *j, IjWriteFn w, int *failed)
{
    unsigned i, done = 0;
    *failed = 0;
    for (i = j->n; i-- > 0;) {
        const IjEntry *e = &j->e[i];
        if (w(e->addr, j->pool + e->off, e->len)) ++done;
        else *failed = 1;
    }
    return done;
}
#endif
