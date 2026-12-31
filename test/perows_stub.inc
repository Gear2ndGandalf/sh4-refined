// perows_stub.inc: v3.97.0 OPTIONS: a stand-in for perows.inc (unit ROWS): 13 rows in memory. The main session replaces the one include in
// sh4windowmod.c (right after v373_iface.h) by perows.inc at the place that needs. Tests change g_psOn, g_psV, g_psShown, g_psWhy, g_psNote.
static const char *const kPsOnOff[] = { "Off", "On" }, *const kPsWho[] = { "Henry", "Eileen" }, *const kPsWith[] = { "Eileen", "Henry" }, *const kPsFit[] = { "Casual", "Dress", "Nurse" },
    *const kPsBlood[] = { "Bloody", "Clean" }, *const kPsCond[] = { "Healthy", "Injured" },
    *const kPsGrace[] = { "Both", "After Hits", "In Dodges", "Off" }, *const kPsSide[] = { "Hidden", "At Your Side" };
#define PS_ROW(id, label, help, kind, flags, head, page, hi, def, words) \
    { id, label, help, kind, 1, flags, 1, head, page, 1, 0, 0.0f, hi, 1.0f, def, words, (int)(sizeof words / sizeof words[0]), NULL, "" }
#define PS_N 13
static const PeRow kPsRow[PS_N] = {
    PS_ROW(1, "Play As", "Who you are. The change waits for a safe moment.", 16, 1, 1, 255, 1, 0, kPsWho),
    PS_ROW(101, "Outfit", "What she wears.", 3, 1, 2, 0, 2, 0, kPsFit),
    PS_ROW(102, "Blood", "Blood stains on her body and clothes.", 3, 1, 2, 0, 1, 0, kPsBlood),
    PS_ROW(103, "Condition", "Her healthy or injured body and moves.", 3, 1, 2, 0, 1, 0, kPsCond),
    PS_ROW(501, "Grace Period", "Brief safety after a hit and during dodges.", 3, 1, 3, 4, 3, 0, kPsGrace),
    PS_ROW(701, "Eileen", "Hidden keeps her story going unseen.", 3, 1, 4, 6, 1, 0, kPsSide),
    PS_ROW(801, "Eileen In Scenes", "She replaces Henry in story scenes.", 2, 1, 5, 7, 1, 1, kPsOnOff),
    PS_ROW(802, "Eileen In Endings", "She is in the first part of the endings.", 2, 1, 5, 7, 1, 1, kPsOnOff),
    PS_ROW(803, "Skip Scenes", "Skips every scene the game lets you skip.", 2, 3, 6, 7, 1, 0, kPsOnOff),
    PS_ROW(804, "Skip Movies", "Skip Scenes also skips movies and endings.", 2, 3, 6, 7, 1, 1, kPsOnOff),
    PS_ROW(805, "Skip Peepholes", "Skip Scenes also skips the peephole views.", 2, 3, 6, 7, 1, 1, kPsOnOff),
    PS_ROW(1001, "Fits", "Possession fits from 25 on the ring.", 2, 1, 3, 9, 1, 1, kPsOnOff),
    PS_ROW(709, "Companion", "Who walks with you when you play Eileen.", 3, 1, 1, 6, 1, 0, kPsWith),  // v3.108.0 COMPANION
};
static int g_psOn = 1, g_psGen, g_psShown = 0x1FFF, g_psRefuse, g_psFail, g_psSettled[2], g_psSets;
static float g_psV[PS_N] = { 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0 }, g_psIni[PS_N] = { 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0 };
static int g_psWhy, g_psNote;  // for Play As: 1 = the last fight / it waits
static int PsIx(int id) { int i; for (i = 0; i < PS_N; ++i) if ((int)kPsRow[i].id == id) return i; return -1; }
static int PrwOn(void) { return g_psOn; }
static int g_psGone;  // v3.117.0 REGEN: her table is read and has no row 502
static int PrwRegenGone(void) { return g_psGone; }
static int PrwGen(void) { return g_psGen; }
static const PeRow *PrwFind(int id) { const int i = PsIx(id); return g_psOn && i >= 0 ? &kPsRow[i] : NULL; }
static int PrwShown(int id) { const int i = PsIx(id); return g_psOn && i >= 0 && (g_psShown >> i & 1); }
static float PrwGet(int id) { const int i = PsIx(id); return g_psOn && i >= 0 ? g_psV[i] : -1.0f; }
static const char *PrwWhy(int id)
{
    return !g_psOn ? "Not ready" : id == PRW_PLAYAS ? (g_psWhy ? "Locked in the last fight" : NULL) : id == PRW_COMPANION ? (g_psV[0] == 1.0f ? NULL : "Only while you play Eileen") : (id == 804 || id == 805) && g_psV[PsIx(803)] != 1.0f ? "Needs Skip Scenes On" : NULL;
}
static const char *PrwNote(int id) { return id == PRW_PLAYAS && g_psNote ? "Waits for a safe moment" : id == PRW_COMPANION && g_psV[12] == 1.0f ? "Henry comes with you from the next door on." : NULL; }
static int PrwSet(int id, float v, int save)
{
    const int i = PsIx(id);
    if (!g_psOn || i < 0 || g_psRefuse || PrwWhy(id) || v < 0.0f || v > kPsRow[i].hi || v != (float)(int)v) return 0;
    g_psV[i] = v, ++g_psGen, ++g_psSets;
    if (save) g_psIni[i] = v;
    return id == PRW_PLAYAS ? 2 : 1;
}
static int PrwSettle(int keep)
{
    int i;
    ++g_psSettled[keep != 0], ++g_psGen;
    if (!g_psOn) return 0;
    for (i = 0; i < PS_N; ++i)
        if (keep && !g_psFail) g_psIni[i] = g_psV[i];
        else g_psV[i] = g_psIni[i];
    return !(keep && g_psFail);
}
static void PrwTick(void) {}
