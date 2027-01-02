// fogpreset_sim.h - v3.89 FB: a preset, a pack's settings.ini or an undo record of v3.88 and earlier that sets the fog with the old keys (Fog,
// FogDensity) is read as today's (FogType, FogWeight, FogCeiling), by the rule the player's own ini went through (fogtype_sim.h FogRowsFrom).
// Pure: called by presets.inc after a file is parsed, tested by test\fogtype_sim_test.c.
#ifndef FOGPRESET_SIM_H
#define FOGPRESET_SIM_H
#include "preset_sim.h"
#include "fogtype_sim.h"
#include "dark_sim.h"  // v3.91 DROW
#include "lens_sim.h"  // v3.93 LENS
#include "lantern_sim.h"  // v4.7.0 BARS
static int PsFogAt(const PsFile *pf, const char *key)  // the entry of [ScreenEffects] key; -1: none
{
    int i;
    for (i = 0; i < pf->n; ++i)
        if (!PsICmp(kPkKeys[pf->e[i].pk].sect, "ScreenEffects") && !PsICmp(kPkKeys[pf->e[i].pk].key, key)) return i;
    return -1;
}
static void PsFogPut(PsFile *pf, int at, const char *key, const char *value)  // entry at (or a new one) becomes key = value
{
    int k;
    for (k = 0; k < PK_N; ++k)
        if (!PsICmp(kPkKeys[k].sect, "ScreenEffects") && !PsICmp(kPkKeys[k].key, key)) break;
    if (k >= PK_N || (at < 0 && pf->n >= PK_N)) return;
    if (at < 0) at = pf->n++;
    pf->e[at].pk = k;
    memcpy(pf->e[at].value, value, strlen(value) + 1);  // (one of our own words: short)
}
// v3.91 DROW: the same for the old Darkness row ([ScreenEffects] Darkness of v3.90 and earlier) -> DarkLevel (dark_sim.h DsFromOldWord). A file
// that has DarkLevel too keeps that one. had: the record says the key Darkness did not exist (undo records): DarkLevel goes back to Off.
// The old key itself is never written. 1 = something was translated
static int PsDarkOld(PsFile *pf, int had)
{
    const int o = PsFogAt(pf, "Darkness"), t = PsFogAt(pf, "DarkLevel");
    int v = o >= 0 ? DsFromOldWord(pf->e[o].value) : -1, i, n = 0;
    if (o < 0 && !had) return 0;
    if (t < 0 && (v >= 0 || had)) PsFogPut(pf, o, "DarkLevel", kDsName[v >= 0 ? v : DS_OFF]);
    for (i = 0; i < pf->n; ++i)
        if (PsICmp(kPkKeys[pf->e[i].pk].sect, "ScreenEffects") || PsICmp(kPkKeys[pf->e[i].pk].key, "Darkness")) pf->e[n++] = pf->e[i];
    pf->n = n;
    return 1;
}
// v4.7.0 BARS: the Lantern of v3.91 .. v4.6 (Short, Long) in a preset, a pack or an undo record -> On and its range. A file that has LanternRange too keeps
// that one. 1 = translated
static int PsLanOld(PsFile *pf)
{
    const int l = PsFogAt(pf, "Lantern");
    const int lng = l >= 0 && !PsICmp(pf->e[l].value, "Long");
    if (l < 0 || (!lng && PsICmp(pf->e[l].value, "Short"))) return 0;
    PsFogPut(pf, l, "Lantern", kLanName[LAN_ON]);
    if (PsFogAt(pf, "LanternRange") < 0) PsFogPut(pf, -1, "LanternRange", lng ? "7" : "4");
    return 1;
}
// v3.93 LENS: NoiseType=Rain (a Grain Type up to v3.91.3) in a preset, a pack or an undo record -> NoiseType=Fine, LensEffect=Rain and, when the
// file sets a NoiseStrength, LensStrength from it (lens_sim.h). A file that has LensEffect too keeps that one. rainNow: an undo record is read
// and the player's Lens Effect is Rain now: a record with another NoiseType then takes the pack's old rain away again. 1 = translated
static int PsLensOld(PsFile *pf, int rainNow)
{
    const int t = PsFogAt(pf, "NoiseType"), n = PsFogAt(pf, "NoiseStrength"), e = PsFogAt(pf, "LensEffect"), s = PsFogAt(pf, "LensStrength");
    const int rain = t >= 0 && !PsICmp(pf->e[t].value, "Rain");
    if (s >= 0 && !PsICmp(pf->e[s].value, LENS_STR_WAS)) PsFogPut(pf, s, "LensStrength", kLensStrName[LENSS_NORMAL]);  // v3.93.1 NAMES (not counted: no Rain)
    if (t < 0 || (!rain && (e >= 0 || !rainNow))) return 0;
    if (rain) {
        if (e < 0 && n >= 0 && s < 0) PsFogPut(pf, -1, "LensStrength", kLensStrName[LensStrFromNoise(pf->e[n].value)]);
        PsFogPut(pf, t, "NoiseType", "Fine");
    }
    if (e < 0) PsFogPut(pf, -1, "LensEffect", kLensName[rain ? LENS_RAIN : LENS_OFF]);
    return 1;
}
// cplx: the player's Fog Style now (used when the file has none). 1 = something was translated
static int PsFogOld(PsFile *pf, int cplx)
{
    const int f = PsFogAt(pf, "Fog"), d = PsFogAt(pf, "FogDensity"), s = PsFogAt(pf, "FogStyle"), t = PsFogAt(pf, "FogType"), w = PsFogAt(pf, "FogWeight");
    int fog, den, i, n = 0;
    FogRowsNewT r;
    if (f < 0 && d < 0) return 0;
    fog = f >= 0 ? FogParseWord(pf->e[f].value, kFogName, FOG_N) : FOG_OFF, den = d >= 0 ? FogParseWord(pf->e[d].value, kFogDenName, FOGD_N) : FOGD_DEF;
    if (s >= 0) cplx = !PsICmp(pf->e[s].value, "Complex");
    r = FogRowsFrom(fog < 0 ? FOG_OFF : fog, den < 0 ? FOGD_DEF : den, cplx);
    if (w < 0 && (d >= 0 || r.type == FTY_CUSTOM)) {  // (a file for both versions: today's keys win)
        PsFogPut(pf, d, "FogWeight", kFogWName[r.level]);
        PsFogPut(pf, PsFogAt(pf, "FogCeiling"), "FogCeiling", r.ceil == 25 ? "25" : r.ceil == 50 ? "50" : r.ceil == 75 ? "75" : "0");
    }
    if (t < 0 && f >= 0) PsFogPut(pf, f, "FogType", kFtyName[r.type]);
    for (i = 0; i < pf->n; ++i)  // the old keys themselves are never written
        if (PsICmp(kPkKeys[pf->e[i].pk].sect, "ScreenEffects") || (PsICmp(kPkKeys[pf->e[i].pk].key, "Fog") && PsICmp(kPkKeys[pf->e[i].pk].key, "FogDensity")))
            pf->e[n++] = pf->e[i];
    pf->n = n;
    return 1;
}
#endif
