// v3.75 B3-01: which installs ApplyAspectMenu's neighbours run, as a pure function (test\aspectgate_sim_test.c).
// [Window] AspectMenu=0 means "the stock Options pages" (README): it removes Refined's Options rows and pages only. 4:3 menus,
// the wide cut-scenes, Movies and Frame Pacing read their own ini keys and check their own sites, so none of them depends on
// the Options-site checks nor on AspectMenu. Menus43 alone also has its own key.
#ifndef AspectGateSim_h
#define AspectGateSim_h

#define AG_OPTIONS 1   // Refined's Options rows and pages (Aspect Ratio, Display Mode, ...) and the aspect camera
#define AG_MENUS43 2   // ApplyMenus43 (4:3 menus; [Window] Menus43)
#define AG_WIDE    4   // WsInstall (wide cut-scenes, Cut-scene View)
#define AG_MOVIES  8   // MvInstall (Display > Movies)
#define AG_PACING  16  // FpcInstall (Display > Frame Pacing)

// aspectMenu: [Window] AspectMenu; menus43: [Window] Menus43; optionsSitesOk: every Options-site check of ApplyAspectMenu passed
// (pass 1 when AspectMenu=0: the checks do not run then). Returns the AG_ bits that install.
static int AgInstalls(int aspectMenu, int menus43, int optionsSitesOk)
{
    int m = AG_WIDE | AG_MOVIES | AG_PACING;
    if (aspectMenu && optionsSitesOk) m |= AG_OPTIONS;
    if (menus43) m |= AG_MENUS43;
    return m;
}

#endif
