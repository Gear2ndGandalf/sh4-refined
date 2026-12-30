// SH4 Refined: the in-game editor's light (key B). menu.inc includes it after editor.inc. The editor's own test has no device (EDE_NO_DEVICE).
// the light of the editor: the finished picture (the game's own darkness, ours, the filters) twice, four or eight times as bright; the signs come after it
#ifdef EDE_NO_DEVICE
static void EdeLightDraw(void *dev) { (void)dev; }
#else
static void EdeLightDraw(void *dev)
{
    FxSaved sv;
    SpVtx v[4];
    int i;
    if (!g_edeLight || !FxSave(dev, &sv, 0)) return;
    __try {
        for (i = 0; i < 4; ++i) {
            v[i].x = (i & 1 ? FxW() : 0.0f) - 0.5f, v[i].y = (i & 2 ? FxH() : 0.0f) - 0.5f, v[i].z = 0.0f, v[i].rhw = 1.0f;
            v[i].c = 0xFFFFFFFF, v[i].u = v[i].v = 0.0f;
        }
        FxBase(dev);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 9 /*DESTCOLOR*/);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 2 /*ONE*/);
        for (i = 0; i < g_edeLight; ++i) ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, v, sizeof(SpVtx));
    } __finally {
        FxRestore(dev, &sv);
    }
}
#endif
