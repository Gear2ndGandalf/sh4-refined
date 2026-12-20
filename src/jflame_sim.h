// v3.82.1 JF3821: Jasper's flame textures (the crash of 2026-12-19 21:14:01: C0000005 reading 00000000 at 004C5585).
// Pure parts (test\jflame_sim_test.c); enemies.inc EnmJfHere reads the game and asks JfVerdict.
//
// Jasper (type 0D variant 0) is the only enemy whose draw needs an enemy effect texture that is not one of the files his
// create reads (enemies.inc EnmTypeKeys: model, second file, shadow, motions): his create makes 17 flame lists
// (en_47dc40.c:1284 JasperFlameCreate, variant 0 only), his draw 0x47DFA0 -> JasperFlameEmit 0x47DEC0 -> FlameListDraw
// 0x469870 -> FlameDrawStrip 0x4693D0 cuts its piece from enemy texture slot 0x0B / 0x0C / 0x0D (anim 0 / 1 / 2) and the
// embers from 0x0E (FlameDrawEmber 0x4696D0). The slot's picture comes from the getter table at 0x617B78 (16 bytes a
// slot, get_image first): slots 0x0B..0x0D -> 0x4C4FA0 / 0x4C4FB0 / 0x4C4FC0 = block 0 / 1 of file F000F0BF and block 0
// of F001F0BF (the same whole file F000F0BF); slot 0x0E -> 0x4C4F80 = block 0 of F003F020 (whole file F000F020). Each is
// "push block; push id; call 0x4C5500" (FileLookupResident 0x5736D0, NULL when the file is not resident; then the block).
// The first piece cut reads the picture's width (0x4C5570: image[0]) without a test: a NULL picture is the crash. The
// stage file lists (0x62D514) hold F000F0BF only in stage 3's second table (every room), stage 5's second table rooms 0A
// / 0F and stage 8 room 5 (both tables): a Jasper made anywhere else (Subway 2:2 in the crash) faults at his first
// burning frame. The draw also makes the slot's texture from the picture at every frame (0x4C5850), so a picture size
// cached from an earlier room does not protect either.
// Every other slot a randomizer target's draw uses is resident wherever that target can be made: slot 0 / 1 / 0x0A /
// 0x0E / 0x0F (file F000F020: every room of stages 1..8, the ghosts' common effect), slots 4 / 5 (the Tremer's ribbon:
// file F000F06E = the Tremer's own model file F002F06E, read by EnmEnsureFiles). Slots 2 / 3 (type 01), 6..10 (type 04's
// field, its own model file F000F069) and 0x10 (the Wall Man 05) belong to types Refined never makes elsewhere.
#ifndef JFLAME_SIM_H
#define JFLAME_SIM_H

#define JF_SLOT_FIRST 0x0B
#define JF_SLOT_N 4                       // slots 0x0B..0x0E
#define JF_SLOTS_ALL ((1u << JF_SLOT_N) - 1u)
#define JF_TABLE_VA 0x617B78u             // the getter table (EnemyTexFuncs, 16 bytes a slot)
// the stock get_image of slots 0x0B..0x0E (GOG v7)
static const unsigned long kJfGetter[JF_SLOT_N] = { 0x4C4FA0, 0x4C4FB0, 0x4C4FC0, 0x4C4F80 };

// 1 = this type / variant's draw asks the flame slots (Jasper 0D v0 only: 0D v1, the old man, makes no flames)
static int JfNeedsFlames(int type, int variant) { return type == 0x0D && variant == 0; }

enum { JF_OK, JF_NO_IMAGE, JF_NOT_STOCK, JF_FAULT, JF_N };
static const char *const kJfWhy[JF_N] = {
    "his flame textures are here",
    "Jasper's flame textures (file F000F0BF) are not in this room (his draw would read a missing picture: the 004C5585 crash)",
    "Jasper's flame texture getters are not the stock ones (another mod?): they cannot be checked",
    "checking Jasper's flame textures faulted",
};
// the verdict for one make: needs = JfNeedsFlames; codeOk = the table and getters are the stock ones (1; 0 / -1 = not or
// not known: fail closed); images = bit i set when slot 0x0B + i's get_image() returned a picture; faulted = the reads
// faulted. Only a type that needs the flames can be refused.
static int JfVerdict(int needs, int codeOk, unsigned images, int faulted)
{
    if (!needs) return JF_OK;
    if (codeOk != 1) return JF_NOT_STOCK;
    if (faulted) return JF_FAULT;
    return (images & JF_SLOTS_ALL) == JF_SLOTS_ALL ? JF_OK : JF_NO_IMAGE;
}

// v3.82.1 fix 2 (Codex pass 2): the game's own untagged ghost arrival (enemies.inc GfArriveGate, the stock rule's yes).
// JF-A-001: 1 = refused whatever the hidden [Gameplay] GhostArriveFiles says (his pictures are known missing here, or
// reading them faulted: the 004C5585 crash). The switch keeps its opt-out meaning for every other test and type.
static int JfArriveRefuses(int verdict) { return verdict == JF_NO_IMAGE || verdict == JF_FAULT; }
// JF-C-001: 1 = the arrival's files test leaves the flames out. The getters are not the stock ones (another mod), so
// Refined made no Jasper this session (every make of his is refused: EnmEnsureFiles / EnmLoadedHere) and an untagged
// Jasper arriving is the game's own: he gets v3.82.0's answer (his create files only; the game's yes when the switch is off)
static int JfArriveSkipsFlames(int verdict) { return verdict == JF_NOT_STOCK; }

#endif
