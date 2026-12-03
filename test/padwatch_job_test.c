// v3.70 P5: native test of padwatch_sim.h's job slot (the pad watch's list read on a worker thread, padwatch.inc), built by
// test\build_pwjob_test.cmd. Part 1: the state rules on one thread. Part 2: a real worker thread fills a list while the main
// thread asks, peeks, copies and releases as the game thread does; every copied list must be whole (its checksum) and of the
// generation it was asked for, and the main thread never waits.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../src/padwatch_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define ITEMS 64
typedef struct { unsigned long gen, seq, v[ITEMS], sum; } Payload;
static PwJob g_job;
static Payload g_res;  // the worker's result buffer
static HANDLE g_evt;
static volatile LONG g_quit, g_runs;

static DWORD WINAPI Worker(void *u)
{
    (void)u;
    for (;;) {
        int i;
        WaitForSingleObject(g_evt, INFINITE);
        if (g_quit) return 0;
        if (!PwJobStart(&g_job)) continue;
        g_res.gen = g_job.gen, g_res.seq = (unsigned long)InterlockedIncrement(&g_runs), g_res.sum = 0;
        for (i = 0; i < ITEMS; ++i) {  // slow, piecewise writes: a reader at the wrong time would see a torn list
            g_res.v[i] = g_res.seq * 2654435761u + (unsigned long)i;
            g_res.sum += g_res.v[i];
            if ((i & 15) == 0) SwitchToThread();
        }
        if (g_res.seq % 7 == 0) Sleep(2);  // a slow read now and then
        PwJobFinish(&g_job, ITEMS, 1.5, 0);
    }
}

int main(void)
{
    // part 1: the rules
    {
        PwJob j, r;
        memset(&j, 0, sizeof j);
        CHECK(PwJobState(&j) == PWJ_IDLE && PwJobBusyMs(&j, 100) == 0, "starts idle");
        CHECK(PwJobPeek(&j, 1, &r) == PWJT_NONE, "nothing to take while idle");
        CHECK(!PwJobStart(&j), "the worker cannot start an idle slot");
        CHECK(PwJobAsk(&j, 5, 1000) && PwJobState(&j) == PWJ_ASKED && j.askGen == 5, "ask: generation 5");
        CHECK(!PwJobAsk(&j, 6, 1001), "a second ask while one is out is refused (the game thread keeps its want)");
        CHECK(PwJobBusyMs(&j, 1300) == 300, "busy for 300 ms");
        CHECK(PwJobPeek(&j, 5, &r) == PWJT_NONE, "not finished: nothing to take");
        CHECK(PwJobStart(&j) && j.gen == 5 && PwJobState(&j) == PWJ_RUNNING, "the worker takes it");
        CHECK(!PwJobStart(&j), "only once");
        CHECK(!PwJobReclaim(&j), "a running read is never taken back");
        PwJobFinish(&j, 3, 214.5, 0);
        CHECK(PwJobBusyMs(&j, 5000) == 0, "done: not busy");
        CHECK(!PwJobAsk(&j, 7, 2000), "no ask before the result is taken");
        CHECK(PwJobPeek(&j, 5, &r) == PWJT_OK && r.n == 3 && r.ms == 214.5 && r.gen == 5, "the result of generation 5");
        CHECK(PwJobState(&j) == PWJ_DONE, "a peek keeps the slot until the release");
        PwJobRelease(&j);
        CHECK(PwJobState(&j) == PWJ_IDLE, "released");
        CHECK(PwJobAsk(&j, 8, 3000) && PwJobStart(&j), "asked and started (generation 8)");
        PwJobFinish(&j, 1, 1.0, 0);
        CHECK(PwJobPeek(&j, 9, &r) == PWJT_STALE, "a result asked before a newer change is stale");
        PwJobRelease(&j);
        CHECK(PwJobAsk(&j, 9, 4000) && PwJobReclaim(&j) && PwJobState(&j) == PWJ_IDLE, "an ask nobody started is taken back");
        CHECK(!PwJobReclaim(&j), "only once");
        CHECK(PwJobAsk(&j, 10, 5000) && PwJobStart(&j), "the worker's failure answer");
        PwJobFinish(&j, -1, 0.0, (long)0x80004005);
        CHECK(PwJobPeek(&j, 10, &r) == PWJT_OK && r.n < 0, "n < 0 says: no worker");
        PwJobRelease(&j);
    }
    // part 2: two threads
    {
        HANDLE t;
        Payload copy;
        unsigned long gen = 1, taken = 0, stale = 0, torn = 0, wrongGen = 0, asks = 0, spins = 0, lastSeq = 0, seqBack = 0;
        DWORD t0 = GetTickCount();
        g_evt = CreateEventA(NULL, FALSE, FALSE, NULL);
        t = CreateThread(NULL, 0, Worker, NULL, 0, NULL);
        CHECK(g_evt && t, "the worker starts");
        while (taken + stale < 1500 && GetTickCount() - t0 < 20000) {  // the "game thread": never blocks on the worker
            PwJob r;
            const int k = PwJobPeek(&g_job, gen, &r);
            ++spins;
            if (k != PWJT_NONE) {
                memcpy(&copy, &g_res, sizeof copy);  // the copy BEFORE the release
                PwJobRelease(&g_job);
                if (k == PWJT_OK) {
                    unsigned long s = 0;
                    int i;
                    for (i = 0; i < ITEMS; ++i) s += copy.v[i];
                    if (s != copy.sum || copy.v[ITEMS - 1] != copy.seq * 2654435761u + (ITEMS - 1)) ++torn;
                    if (copy.gen != gen) ++wrongGen;
                    if (copy.seq <= lastSeq) ++seqBack;
                    lastSeq = copy.seq;
                    ++taken;
                } else
                    ++stale;
            }
            if (PwJobAsk(&g_job, gen, GetTickCount())) {
                ++asks, SetEvent(g_evt);
                if (asks % 3 == 0) ++gen;  // a new change right after every third ask: that answer is stale when it arrives
            }
            if ((spins & 63) == 0) SwitchToThread();
        }
        InterlockedExchange(&g_quit, 1);
        SetEvent(g_evt);
        WaitForSingleObject(t, 5000);
        printf("two threads: %lu asks, %lu taken, %lu stale, %lu polls\n", asks, taken, stale, spins);
        CHECK(taken > 100 && stale > 0, "results taken (%lu) and stale ones dropped (%lu)", taken, stale);
        CHECK(torn == 0, "no torn list (%lu)", torn);
        CHECK(wrongGen == 0, "every taken list is of the generation asked (%lu)", wrongGen);
        CHECK(seqBack == 0, "never an old result twice (%lu)", seqBack);
        CloseHandle(t);
        CloseHandle(g_evt);
    }
    printf("padwatch job: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
