// v3.122.0 HALFPE: a half removed Playable Eileen. When only her dsound.dll was taken away and her data\henry01.bin is still there, the
// game crashes at the change from world 3 to world 4 (C0000005 at 0x417946; knowledge base: 3 of 3 runs, with any SH4 Refined). Her
// installer keeps the game's own file in PlayableEileen_Uninstall\vanilla\data: no dsound.dll in the game folder and a henry01.bin of
// another size than that copy = half removed, if another file of hers is there too (her own uninstaller leaves its folder behind, and a
// player's own body mod may have come since: that is no half). Looked at once, in the first tick of play. SH4 Refined changes no file: it says so for ten
// seconds and writes one line. Without her uninstall folder nothing is known and nothing is said (another mod's body is no fault).
// Included after playas.inc; quicksave.inc QsTick calls HlfTick. Needs g_dir, Log, MfSay, McInGame, PaLoading.
#ifndef HLF_SIM_ONLY
static void HlfTick(void);
#endif
static DWORD HlfSize(const char *dir, const char *rel)  // a file's size; 0 = not there (or empty)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    char p[MAX_PATH + 64];
    if (_snprintf_s(p, sizeof p, _TRUNCATE, "%s%s", dir, rel) < 0) return 0;
    if (!GetFileAttributesExA(p, GetFileExInfoStandard, &a) || a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || a.nFileSizeHigh) return 0;
    return a.nFileSizeLow;
}
static int HlfHalf(const char *dir)  // dir ends in a backslash; 1 = her body is there, her program is not
{
    const DWORD own = HlfSize(dir, "PlayableEileen_Uninstall\\vanilla\\data\\henry01.bin"), now = HlfSize(dir, "data\\henry01.bin");
    return own && now && own != now && !HlfSize(dir, "dsound.dll") &&
           (HlfSize(dir, "data\\henry01_healthy_dress_clean.bin") || HlfSize(dir, "data\\eileen_hd.manifest"));  // in every package v1.48.0 .. v1.62.0
}
#ifndef HLF_SIM_ONLY
static void HlfTick(void)
{
    static int s_st;  // 0 = not looked yet, 1 = to be said, 2 = done
    if (s_st == 2 || !McInGame() || PaLoading() || !*(void *volatile *)0xFD5BA4) return;
    if (!s_st) {
        s_st = HlfHalf(g_dir) ? 1 : 2;
        if (s_st == 2) return;
        Log("WARNING: Playable Eileen is only half there: her dsound.dll is missing, her data\\henry01.bin is still in the game. The game "
            "crashes on the way from world 3 to world 4 like this. Run her installer again, or take her out with her own uninstaller "
            "(PlayableEileen_Uninstall)");
    }
    s_st = 2;
    MfSay("Part of Playable Eileen is missing. Reinstall her.");
    if (g_mhSayT) g_mhSayT = (GetTickCount() + 10000) | 1;
}
#endif
