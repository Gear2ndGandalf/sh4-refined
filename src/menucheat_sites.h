// menucheat_sites.h: v3.87 M4: the machine-code stubs and the patch table of menucheat.inc, on their own so that
// test\menucheat_test.c can run them (the table against orig\sh4.exe). The includer declares g_mcAtk, g_mcEhp, g_mcAtkBack, g_mcFogBack.
#ifndef MENUCHEAT_SITES_H
#define MENUCHEAT_SITES_H
static __declspec(naked) void McAtkStart(void)  // 0x52E9BF: st0 = the blow's speed; esi = the player's record; eax is free there
{
    __asm {
        mov eax, [esi + 214h]
        sub eax, 3
        cmp eax, 3
        ja mc_out                       // his act is no attack (3..6)
        cmp dword ptr [esi + 220h], 0
        jne mc_out                      // hit or held
        mov eax, [esi + 244h]
        cmp eax, 10h
        je mc_out                       // the two guns keep their pace (Rapid Fire is theirs)
        cmp eax, 11h
        je mc_out
        fmul dword ptr [g_mcAtk]
    mc_out:
        fst dword ptr [ebp + 8]         // the 9 bytes this jump replaced
        fld dword ptr [esi + 3D0h]
        jmp dword ptr [g_mcAtkBack]
    }
}
static __declspec(naked) void McFogOrig(void)  // the game's FogSetRange: its first 8 bytes, then the rest of it
{
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 0Ch]
        jmp dword ptr [g_mcFogBack]
    }
}
static __declspec(naked) void McEhpStub(void)  // 0x44FCAA in EnemyHpInit: was mov ecx,[esp+0Ch]; mov edx,ecx. eax = the record: kept
{
    __asm {
        fld dword ptr [esp + 10h]
        fmul dword ptr [g_mcEhp]
        push ecx
        fstp dword ptr [esp]
        pop ecx
        mov edx, ecx
        ret
    }
}
enum { MP_HEAL, MP_SWORD, MP_CANDLE, MP_STEAL, MP_ATTACK, MP_STAND, MP_TINT, MP_FOG, MP_ZOOM, MP_CURSE, MP_FOLLOW, MP_EHP, MP_STORE,
       MP_MAGP, MP_MAGR, MP_RAPID, MP_N };
#define N5 { 0x90, 0x90, 0x90, 0x90, 0x90 }
static McPatch g_mcP[] = {  // stock bytes: scratch_MROWS\check_bytes.py and test\menucheat_test.c against orig\sh4.exe
    { 0x53030A, 5, { 0xE8, 0x21, 0x6B, 0xFE, 0xFF }, N5 },                                    // 0 healing: the item stays
    { 0x543683, 5, { 0xE8, 0x28, 0x38, 0xFD, 0xFF }, N5 },                                    // 1 Sword of Obedience
    { 0x5402A1, 5, { 0xE8, 0x0A, 0x6C, 0xFD, 0xFF }, N5 },                                    // 2, 3 Holy Candle (world, Room 302)
    { 0x54072B, 5, { 0xE8, 0x80, 0x67, 0xFD, 0xFF }, N5 },
    { 0x4635C0, 6, { 0x81, 0xEC, 0x94, 0x01, 0x00, 0x00 }, { 0x33, 0xC0, 0xC3, 0x90, 0x90, 0x90 } },  // 4 the thieves
    { 0x52E9BF, 9, { 0xD9, 0x55, 0x08, 0xD9, 0x86, 0xD0, 0x03, 0x00, 0x00 }, { 0 } },         // 5..7 attack speed
    { 0x53AD7A, 5, { 0xE8, 0x01, 0x36, 0xFF, 0xFF }, { 0 } },
    { 0x53ADAE, 5, { 0xE8, 0xCD, 0x35, 0xFF, 0xFF }, { 0 } },
    { 0x4EF890, 5, { 0xE8, 0xBB, 0x3F, 0x06, 0x00 }, { 0 } },                                 // 8 the enemies' task group
    { 0x432D60, 3, { 0x55, 0x8B, 0xEC }, { 0x33, 0xC0, 0xC3 } },                              // 9 haunting tint
    { 0x55E3C0, 8, { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x0C }, { 0 } },               // 10 FogSetRange
    { 0x501570, 6, { 0xD9, 0x05, 0x14, 0x37, 0x08, 0x01 }, { 0xD9, 0xE8, 0xC3, 0x90, 0x90, 0x90 } },  // 11 run zoom
    { 0x43FB87, 3, { 0xD8, 0x46, 0x08 }, { 0xD8, 0xE0, 0x90 } },                              // 12, 13 her curse
    { 0x43E790, 3, { 0x83, 0xEC, 0x08 }, { 0xD9, 0xEE, 0xC3 } },
    { 0x449F54, 15, { 0x7A, 0x19, 0xD8, 0x1D, 0x58, 0x80, 0x5B, 0x00, 0xDF, 0xE0, 0xF6, 0xC4, 0x05, 0x7A, 0x0E },
                    { 0x90, 0x90, 0xD8, 0x1D, 0x58, 0x80, 0x5B, 0x00, 0xDF, 0xE0, 0xF6, 0xC4, 0x05, 0x90, 0x90 } },  // 14 she follows
    { 0x44FCAA, 6, { 0x8B, 0x4C, 0x24, 0x0C, 0x8B, 0xD1 }, { 0 } },                           // 15 new enemies' health
    { 0x4FC1E0, 5, { 0xE8, 0x2B, 0x71, 0x03, 0x00 }, { 0 } },                                 // 16 the save image's player block
    { 0x5BF15C, 4, { 0x0C, 0x0C, 0x0A, 0x08 }, { 0 } },                                       // 17 magazine by difficulty (data)
    { 0x5BF160, 4, { 0x06, 0x06, 0x06, 0x06 }, { 0 } },                                       // 18 revolver
    { 0x696CC8, 4, { 0x2D, 0xB2, 0xDD, 0x3E }, { 0 } },                                       // 19 the pistol's wait 0.433
};
#undef N5
#define MCP_ALL ((int)(sizeof g_mcP / sizeof g_mcP[0]))
static const unsigned char kMcSet[MP_N][2] = { { 0, 1 }, { 1, 1 }, { 2, 2 }, { 4, 1 }, { 5, 3 }, { 8, 1 }, { 9, 1 }, { 10, 1 }, { 11, 1 },
    { 12, 2 }, { 14, 1 }, { 15, 1 }, { 16, 1 }, { 17, 1 }, { 18, 1 }, { 19, 1 } };  // first, count
#endif
