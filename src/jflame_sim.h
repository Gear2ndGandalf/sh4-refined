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

// v3.83 JF383 ("make his fire textures work anywhere"): a make of Jasper through EnmEnsureFiles (the room load before the
// script: the randomizer's files loop, the door / follow paths, EfTagFilesAtLoad, the pin loads, the copy planners' loads)
// also reads his flame file into the room when his pictures are missing (the same read and set-up 0x417D40 the room loader
// runs, the same 30 MB arena reserve and 16 extra files a room as every other file Refined reads), then asks the getters
// again: he is made only when all four pictures are there. Every other case keeps the v3.82.1 refusal (fail closed).
#define JF_FILE_KEY 0xF000F0BFu           // flame_tex.bin (whole key; slots 0x0B..0x0D)
// 1 = the make reads JF_FILE_KEY too: his pictures are known missing here AND the getters are the stock ones. NOT_STOCK
// (another mod's getters: no Jasper this session, as v3.82.1) and FAULT (reading them faulted) never load.
static int JfLoadable(int verdict, int codeOk) { return verdict == JF_NO_IMAGE && codeOk == 1; }
// the outcome of one EnmEnsureFiles for Jasper (any other type: its own files only, never a flame refusal):
// before = EnmJfHere before any read; codeOk = EnmJfCodeOk; loadOk = EnmEnsureFileKeys' answer (asked only when before is
// JF_OK or JfLoadable); after = EnmJfHere asked again after that read (only used when the flame file was loadable).
enum { JF_MAKE_YES,        // his pictures were here already: his create files decide (loadOk)
       JF_MAKE_LOADED,     // the flame file was read now and every picture is there: made
       JF_MAKE_NO_FILES,   // before = JF_OK but his create files could not be loaded (the type's ordinary files refusal)
       JF_MAKE_REFUSED,    // v3.82.1's refusal, no read at all (NOT_STOCK / FAULT / NO_IMAGE that is not loadable)
       JF_MAKE_NO_LOAD,    // loadable, but the read was refused (16 extras, file memory, the loader, FollowLoadFiles=0)
       JF_MAKE_STILL_NO,   // read, but the getters still miss a picture (or faulted): refused
       JF_MAKE_N };
static int JfMakeOutcome(int before, int codeOk, int loadOk, int after)
{
    if (before == JF_OK) return loadOk ? JF_MAKE_YES : JF_MAKE_NO_FILES;
    if (!JfLoadable(before, codeOk)) return JF_MAKE_REFUSED;
    if (!loadOk) return JF_MAKE_NO_LOAD;
    return after == JF_OK ? JF_MAKE_LOADED : JF_MAKE_STILL_NO;
}
// 1 = the outcome makes him (JF_MAKE_YES / JF_MAKE_LOADED); every other outcome refuses (and counts as a flame refusal
// except JF_MAKE_NO_FILES, which is the ordinary files refusal every type has)
static int JfMakeOk(int outcome) { return outcome == JF_MAKE_YES || outcome == JF_MAKE_LOADED; }
static int JfMakeCountsRefusal(int outcome) { return outcome >= JF_MAKE_REFUSED && outcome < JF_MAKE_N; }

#endif
