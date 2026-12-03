// ================================================================ v3.69.1 PS3691: where the shipped stock picture is read from
// The release package installs SH4Refined_preview_stock.* into SH4Refined\preview\ (tools365\assemble365.py; the installer moves
// an old package's root copies there, Install-SH4Refined.ps1 $OldLayoutStock). v3.66's OwnPreviewFile reads only the game
// folder in the root layout (SH4Refined\ not writable this session) and prefers the game folder's copy whenever preview\ has
// none. The shipped picture is only read, never written, so it does not follow the layout: SH4Refined\preview\ when the file
// is there, else the game folder when it is there, else (missing) the place the package puts it. Pure (test\fix3691_test.c).
#ifndef PVSHIP_SIM_H
#define PVSHIP_SIM_H

#define PVSHIP_SUB 0   // <game>\SH4Refined\preview\<file>
#define PVSHIP_ROOT 1  // <game>\<file>
static int PvShipWhere(int subExists, int rootExists, int subPathOk)
{
    if (subPathOk && subExists) return PVSHIP_SUB;
    if (rootExists) return PVSHIP_ROOT;
    return subPathOk ? PVSHIP_SUB : PVSHIP_ROOT;
}

#endif
