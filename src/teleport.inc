// ================================================================ v3.43 GT343: Ghost Teleport (Option 5 > Special)
// [Gameplay] GhostTeleport = Off / On (0 / 1; default Off). Plans, RE and the live checklists:
// staging/v343_feedback/w2_teleport/PLAN.md (v3.43: the target, the room checks) and staging/v344_feedback/w3_teleport/
// PLAN.md (v3.44). The pure rules: teleport_sim.h (test/gt_sim_test.c).
//
// v3.44 GT344 (the user's v3.43 QA: "Pass!", three wishes):
// (a) The trigger is Run + Action pressed together (both down within 80 ms, either first; no standing still, no hold;
//     teleport_sim.h GtChordStep). When Action is the second press, its press is taken back on this tick before the
//     player's update reads it (the game tick's first call 0x4EF982 runs before the phase's tasks): the bits of its
//     binding (gInputActionMask[0] 0x107A1A0) are cleared from this frame's pressed mask (gPad.pressed 0x1236C34, the
//     word InputGetPressedMask 0x554250 returns), so the doors, pick-ups and examines (InputActionPressed(0, 0) and the
//     move builder 0x52EEE0's action flags) do not fire. When Action went first its press reached the game a tick
//     before; whatever it started (a door, an event, a pick-up) then refuses the warp by the usual gates. The press is
//     only taken back when the warp's gates pass (in Room 302, a raised weapon, an event, ... Action stays the game's).
// (b) The transition is ghost Richard's (EnemyScratchGhostState06 / 07): his warp sound 0xEC86 at her place, his
//     see-through fade: 0.5 s out, the warp, 0.5 s in (ScratchUpdateAlpha 0x4B9900), drawn on her model with his
//     draw's own states: the ghost's pre-draw 0x45C7A0 (pixel shader 4, c0 = FIX / 128, GS ALPHA (Cs - Cd) x FIX + Cd
//     by 0x429ED0(FIX << 32 | 0x64), the blend mode of TEST 0x53001 (z write off, colour only) by 0x429F00, the flag
//     0x429F60(1)) and his post-draw 0x507240 (the stock ALPHA, blend mode 8, pixel shader 8). They are put in her body's
//     and her weapon's actor records (+0x24 pre-draw, +0x28 post-draw: the slots ActorDrawModels 0x52AE50 calls around
//     each model draw, the ghost's own way: ActorSetPreDraw 0x52ACB0 / ActorSetPostDraw 0x52ACD0 in func_0045D490) only
//     while the fade runs, only into empty slots, and taken out again (only while still ours). No exe patch: the draw
//     loop's two calls and every function used are byte-checked. Echo Doubles' smoke (v3.43's stand-in) is gone:
//     Richard's warp has none.
// (c) With no standing enemy in range she warps [Gameplay] GhostTeleportForward (hidden, 800 u) the way she faces,
//     shortened 100 u a try down to 200 u, onto a floor spot that passes the same spot rules from her own place (her
//     line of sight, the room's box and door lines: fail closed), keeping her facing. None fits: refused.
// The target is fixed when the fade-out ends (Richard's ScratchWarp runs then too): the search runs at the chord (no
// spot = refused at once, no fade) and again at the warp (the enemy may have moved; none now = she fades back in where
// she stands). During the fade-out an event, a hit or a grab (GtCanGo refuses) calls it off and she fades back in where
// she stands (GtCallOff). A room change, a cut-scene, an overlay (the pause, a menu, a message), a movie, no player or the
// option Off end the fade at once instead: she is drawn as stock on that tick and the draw slots come off (the room's actor
// records are freed and reused at a room change, so the slots are never kept across one; Codex inspection 6,
// GT344-ROOMFADE-1: by design, this comment corrected).
//
// Game functions called (each prologue byte-checked at the start; none is a Playable Eileen hook or a cheat-table
// site, ct_conflicts --span: none): 0x4F8440 InputActionHeld / 0x4F84A0 InputActionPressed (Run 0x10, Action 0),
// 0x463F50 EnemyEventPauseTest, 0x45CE10 the enemy model's rotation, 0x46F700 not inside geometry, 0x459490
// EnemyFloorRayCheck, 0x458F00 room to stand, 0x454000 line test, 0x46F5A0 the sub-area of a point, 0x52CDA0
// PlayerSetPosition, 0x52CDF0 PlayerSetYaw, 0x46E7C0 a one-shot 3D sound, 0x4FA040 / 0x4FA070 ExitGetNum / ExitGet,
// 0x561A70 the room's collision box; v3.44: 0x404B80 RenderSetPixelShader, 0x429ED0 / 0x429F00 / 0x429F60 (the GS
// mirror), 0x507240 (the ghost's post-draw); read-checked: 0x554250 (gPad.pressed's address), 0x4F82C0 (the action
// masks' address), 0x52AE88 / 0x52AEBD (ActorDrawModels' pre-draw / post-draw calls).
// Never during events, cut-scenes, menus, movies, door moves, peeps, grabs, hits, falls, a raised weapon, any mode but
// the free one, or in Room 302 (stages 1 and 0x0A); no valid spot = no warp (a LogV line). Henry and Playable Eileen
// alike (both are gPlayer[0]; her body record is the player's model record either way).
//
// v3.49 GT349 (the user's v3.48 QA: a crash after two warps in Subway room 2:2, and "keep holding the combo to teleport
// continuously, no 3 s cooldown"; staging/v349_feedback/w2_teleport/PLAN.md and CRASH_ANALYSIS.md):
// (a) The crash: warp 15 jumped over the walk-in box of the stock cut-scene event 00A (record 0x62A6D0, story flag 0x130
//     "Creatures I"), which the stock game cannot skip; Cynthia's companion task stayed alive, the door to 2:3 brought
//     it back in a room without her files and EileenAnimIkUpdate 0x43E670 read a NULL clip (0x43E775). Now every spot is
//     also tested against the room's walk-in event zones the game would still fire (GtZonesRead: the event objects
//     0x13D8200 that EventObjectsTick 0x4D00F0 tests, of actor type 7 / 9, enabled, not running, no use-item, shape
//     cylinder / box / sphere without the action-button or inverted flag): a straight path from her place that crosses
//     one, or a spot in one, is refused like a wall (GTS_EVENT; teleport_sim.h GtZoneHit). Nearer spots still go.
// (b) More gates (GtCanGo: before the warp, through its fade-out and at the warp): a door in use (gGame.exit 0xFD5C3C), a
//     room change requested (gGame.nextStage / nextRoom 0xFD5AA0 / AA4), the player update held by a script (0x10A1E98),
//     an interaction event (0xFD5C28), the screen fading (0x137F98C / 0x137F990: a door, a cut-scene's start).
// (c) No cooldown by default ([Gameplay] GhostTeleportCooldown, hidden, now 0; a value in the ini still applies).
//     Holding Run + Action keeps warping: the next warp starts once she has faded back in (GtHold); a refused try waits
//     GT_FAIL_COOL. The hold's warps after the first GT_HOLD_LOGN are logged per tick only (LogT); its end logs one
//     summary line. A press let go before the fade ends starts nothing more (one press = one warp).
//
// v3.50 TP350 (the user's v3.49 QA, staging/v350_feedback/USER_FEEDBACK_v349.md A1-A3; staging/v350_feedback/w1_teleport/
// PLAN.md):
// (a) A2 / A3: with standing enemies near, ONLY the one she faces: nearest her facing inside +-[Gameplay]
//     GhostTeleportCone (hidden, 35 degrees; ties within 5 degrees: the nearer), never another; not in this room (beyond
//     a door line, outside the box): the next one in the cone. Its spots all refused: no warp (never another enemy, never
//     the warp ahead). None in the cone: the warp ahead. The reach doubled: GhostTeleportRange 5000 (was 2500; 500 ..
//     12000; an old value in the ini still applies).
// (b) A1: the warp ahead may pass a wall, a turnstile, a fence, a counter or a gap in the floor ([Gameplay]
//     GhostTeleportThroughWalls, hidden, 1; 0 = v3.49's warp ahead only): teleport_sim.h GtThruSearch along her facing and
//     +-10 / +-20 degrees, every 40 u up to GhostTeleportForward; past the first sample she could not walk to straight
//     (GtThruOpen on the room's solid map), the nearest spot that passes GtThruLand: v3.49's spot rules without the line
//     of sight (the enemies' gap, the room's box incl. its height, its door lines and no doorway crossed, the walk-in
//     event zones on the straight segment from her feet, not inside geometry, the game's floor ray 0x459490 at her level,
//     room to stand 0x458F00, the sub-area), her body's three spheres (GtBodyFree: 0x561B80) and the room's floor map
//     (GtMapHas: the floor a route of the room reaches, flooded from the room's doors and every place she stood at a warp,
//     teleport_sim.h GtMap; built once a room visit, GT_MAP_PRESS cells at the press, GT_MAP_TICK a tick through the
//     fade-out, GT_MAP_PRESS more at the warp). Not past any obstacle: v3.44's warp ahead (farthest first). At the press a
//     spot the unfinished map does not hold yet starts the fade; the warp decides (refused there: v3.44's warp ahead,
//     else she fades back in). The collision queries are No Clip's (noclip_world.h: 0x561CD0 / 0x41E9C0 the tree2 line,
//     0x561CB0 solid, 0x561B80 the sphere), byte-checked here too; a room without a solid map (tree2): no through-warp.
// (c) The fade-out owns Action: a press of Action (0) or Check (0xE, the examine points' InputActionPressed(0, 0xE) in
//     0x52C410) during the fade-out is taken back like the chord's own (v3.49's log: 7 fades called off by an
//     "interaction event" 0.15 .. 0.27 s after the press, in Subway rooms 2:4 and 2:7).
// (d) The log: a quota per refusal kind (GTN_*), and one line a room visit with its counts (warps by kind, refusals by
//     kind, presses taken back, the floor map's cells and time); logcheck's "ghost teleport" line sums them.
//
// v3.51 TP351 (the user's v3.50 QA item 2, staging/v351_feedback/USER_FEEDBACK_v350.md; staging/v351_feedback/w1_teleport/
// PLAN.md): "If there is collision in the way, do not teleport behind enemies on the other side, just teleport to or
// through the collision." An enemy in the cone counts as the one she faces only in the open: teleport_sim.h GtFoeSight
// on the through-warp's collision (the tree2 line 0x561CD0 from her chest to its chest, and her low line to its on one
// level; its chest not inside solid 0x561CB0; a victim / story ghost with its own wall portal open is in its wall). One
// behind collision is skipped (GtPickFacedVia: the next in the cone with a clear line); none left = the warp ahead
// (through the wall onto reachable floor, or up to it), as with no enemy in the cone. Hidden [Gameplay]
// GhostTeleportBehindCollision 1 = v3.50's rule. The warp / refusal lines say what was skipped and why; the room visit's
// line counts the skips. No exe patch, no new site (the queries are v3.50's byte-checked ones; the mover line 0x454000
// stands in when they are not stock).
//
// v3.52 TP352 (the user's v3.51 QA D4, staging/v352_feedback/USER_FEEDBACK_v351.md; staging/v352_feedback/w5_teleport/
// PLAN.md): stuck in a Water Prison wall after warp 129 (behind type 09, spot 2 on its far side). The spots behind the
// enemy and v3.44's spots ahead never tested her body against the walls. Now:
// (a) every landing kind (behind, ahead, through) passes the same proof (teleport_sim.h GtLandProof): her body's three
//     spheres free and on the room's floor map (a route of the room reaches it by her walk rules); the map is built for
//     every try (it was built only for the through-warp); a room without a solid map, or the queries not stock: no
//     landing is proven, no warp (GTS_PROOF). At the press an unfinished map's spot starts the fade; the warp decides.
// (b) the map takes no seed inside collision (GtCellFree): her feet inside a wall never make a closed space "reached".
// (c) after every warp her body is watched (GtFreeWatch, 1 s): inside collision 0.15 s in a row (GtStuck) = she is moved
//     to the nearest proven floor cell within 480 u (GtFreeCell; the same proof plus the game's floor ray, room to stand,
//     the door lines, the walk-in zones); a "freed from a wall" line (bounded) and the room visit's count.
// (d) a warp that starts inside a wall and finds no other landing moves her to that cell too (kind 3, "freed").
// No exe patch, no new game function (every query is v3.50's byte-checked kWorld / kFn).
//
// v3.58 GT358 (the user's v3.57 QA, staging/v358_feedback/USER_FEEDBACK_v357.md; staging/v358_feedback/w6_teleport/PLAN.md):
// "Ghost Teleport shows all these weird black line artifacts during fade" and "on Thermal and Spirit Vision give our Ghost
// Teleport power the proper seamless effects too". The causes (teleport_sim.h GT358): pixel shader 4 gives every texel the
// fade's alpha (the cut-out texels of her lashes and hair cards drawn as dark strips) and blend mode 5 writes no depth (the
// seams of her body parts and the hair over the scalp blend twice). Now (hidden [Gameplay] GhostTeleportFadeDraw, default
// 2 Clean): her stock draw in the actor loop builds the pose only, and right after the loop (the one exe call 0x4EF905,
// byte-checked, listed) her body and weapon are drawn on a depth pre-pass with one blend through the game's pixel shader 5
// (GtLateDraw); 1 = one pass in place with shader 5, 0 = v3.57. Under Thermal her heat body fades with her (screenfx.inc
// ThRedraw: GtHeatFade), under Spirit Vision her soul fire (spiritfire.inc SfBuild: GtSoulOp); her real-time shadow is
// drawn from half opacity on (ThermShadowC: GtShadowC). Night Vision and the other filters work on the finished picture:
// the clean body is all they need.
//
// v3.59 GT359 (the user's v3.58 QA: "Give it the ability to teleport on the Z axis pretty far. Enough to transcend or
// descend those circular stair cases or the building world stairs."; staging/v359_feedback/w7_teleport/PLAN.md):
// (a) the room's floor map keeps every floor a route of the room reaches over a cell (teleport_sim.h GtMap's lv: the
//     spiral staircase's coils, the stairwell's storeys; v3.58 kept the first one only), and which of them are walkable
//     from each other (its parts);
// (b) with no enemy she faces, the floor the way she faces decides (GtAimLevel): rising = up the stairs, falling = down,
//     flat = v3.58's warp exactly. Up or down: the floors of the map GT_LV_MIN .. [Gameplay] GhostTeleportHeight (hidden,
//     default 1700 u = a storey of the spiral staircase and of the Building World stairwell, measured in the map banks;
//     0 = off) above / below hers, within GhostTeleportForward of her along her facing (or straight up / down), the
//     farthest in height first (GtLevelCands); each proven by the through-warp's rules at its level (GtLvLand: the game's
//     floor ray and room to stand there, her body, the room's box with its height, the door lines of both levels, the
//     walk-in zones, on the floor map) and walkable from where she stands (GtMapLinked, in place of the sub-area); no line
//     of sight (a ghost's warp passes the floor between, as TP350's warp through walls). None proven: the flat warp, and
//     once a room visit a line saying why. One LogV line a warp: the heights, the candidates;
// (c) no exe patch, no new game function (every query is v3.50's byte-checked kWorld / kFn); her fade is v3.58's (GT358).
//
// v3.60 GT360 (the user's v3.59 QA 12: "some stairs are very narrow, and this prevents easy teleportation. Allow
// teleporting to stairs too!"; staging/v360_feedback/w7_teleport/PLAN.md): a step (or a ramp) is a landing. Hidden
// [Gameplay] GhostTeleportStairs (default 1; 0 = v3.59 exactly):
// (a) after the level warp (GT359) and before the warp through walls: the walk onto the stairs (GtStairFind, teleport_sim.h
//     GtStairCands): along her facing and the fan, 20 u at a time by her own walk rules up to GhostTeleportForward; the
//     farthest walked point whose floor is off her level (> 40 u) is proven by the level landing's rules at its height
//     (GtLvLandEx: clear of the enemies there, the room's box with its height, the door lines of both levels, the walk-in
//     zones, not inside geometry, the game's floor ray within 40 u of the step, room to stand, her body, on the floor map;
//     the walk is the route: no sub-area test), her feet on the step; kind 5, "onto the stairs";
// (b) room to stand on a step: the game's 0x458F00 with a step of 10 (60 on flat floor and wherever the floor map shows no
//     step: GtStandOk, every landing kind): the five rays on the step's own tread (10 u from its edges; the step is also
//     the rays' depth), which a tread of 40 u or more gives one walked candidate; and her footing: floor within a riser
//     40 u round her feet (no drop beside her);
// (c) through walls / a railing onto a step: a sample past the obstacle with no floor at her level takes the floor map's
//     steps there within 400 u of her floor (GtThruLandCb), walkable from where she stands (one part of the map; one floor
//     a cell: her sub-area);
// (d) no exe patch, no new game function (0x458F00 is v3.43's byte-checked kFn); flat floors are v3.59's warps exactly.
//
// v3.61 GX361 (the user's v3.60 QA 15: "It's still hard to Z teleport downwards in the room"; staging/v361_feedback/
// w4_ghostfx/PLAN.md): the drop she faces is aiming down. Hidden [Gameplay] GhostTeleportEdge (default 1; 0 = v3.60
// exactly). When the floor she faces is flat and her walk along it ends within 400 u (a railing, a low wall, a ledge),
// and past it the room's floor map holds a void over a floor 150 u or more below hers that her chest line reaches over
// (teleport_sim.h GtAimEdge), GtLevelFind warps her down a level onto the floors past the edge (GtLevelCandsMin), proven
// as every level landing. A gap with her own level again within 300 u past the void: the flat warps first (through walls
// lands across), the warp down when they find nothing. No exe patch, no new game function.

#include "teleport_sim.h"

enum { GTM_L, GTM_D0, GTM_D1, GTM_NA, GTM_N };
static BYTE g_txtGt[GTM_N][64];
typedef char GtTextsFit[GTM_N <= MSG_FN0 - MSG_GT0 ? 1 : -1];  // the MSG_GT0 block (16 ids)

static volatile LONG g_gtSet;  // the row: 0 Off, 1 On
static LONG g_gtSnap;
static int g_gtUnsaved, g_gtReady, g_gtFault;
static DWORD g_gtIds[2];
static volatile float g_gtRange = GT_RANGE_DEF, g_gtCoolS = GT_COOL_DEF, g_gtFwd = GT_FWD_DEF;  // GT344: + Forward
static volatile LONG g_gtSound = 1;
static const char *const kGtName[2] = { "Off", "On" };
// game thread from here on (GtTick, the draw)
static GtChord g_gtChord;           // v3.44 GT344: Run + Action
static GtFade g_gtFade;             // v3.44 GT344: Richard's fade
static float g_gtCool;              // seconds of cooldown left
static float g_gtEat;               // v3.44 GT344: a chord's Action press is taken back while this runs (Action held)
static DWORD g_gtRoomKey = 0xFFFFFFFFu;
static struct { int on; float t, spot[3]; } g_gtHeld;  // the check after a move
static int g_gtWarps, g_gtRefused, g_gtMaskSaid;
static float g_gtFrom[3];           // v3.44 GT344: where the fade started (the log)
static volatile LONG g_gtQGo, g_gtQNo, g_gtQCool, g_gtQAn, g_gtQStart, g_gtQOff, g_gtQDraw;
// v3.49 GT349: the hold (Run + Action kept down) and the room's walk-in event zones
#define GT_HOLD_LOGN 3              // a hold's first warps get their LogV lines, the rest LogT (its summary says how many)
#define GT_ZONE_MAX 64
static GtHold g_gtHold;
static volatile LONG g_gtQHold, g_gtQZone;
static GtZone g_gtZone[GT_ZONE_MAX];
static int g_gtZoneKey[GT_ZONE_MAX];  // each zone's event key (the log)
static int g_gtZoneN, g_gtZoneSkipped;
static DWORD g_gtZoneSaid = 0xFFFFFFFFu;  // the room key the zones were last logged for
static float g_gtHerAt[3];          // her feet at this search (the start of every warp path)
// v3.50 TP350: the faced enemy's cone, the through-warp, the room's floor map, the room's counts
#define GT_MAP_PRESS 3000           // the floor map's cells expanded at a press and at a warp (2:9's whole map: 2648)
#define GT_MAP_TICK 600             //   and each tick of a fade-out
#define GT_NO_KIND_MAX 60           // LogV lines per refusal kind (the rest LogT; the room's line counts them all)
enum { GTN_STATE, GTN_NONE, GTN_EDGES, GTN_ZONES, GTN_INZONE, GTN_FACED, GTN_AHEAD, GTN_N };
static const char *const kGtNoKind[GTN_N] = { "her state", "nothing in reach", "the room's edges", "the zones",
                                              "inside a zone", "behind the faced enemy", "ahead" };
static volatile float g_gtCone = GT_CONE_DEF;
static volatile LONG g_gtThruOn = 1;
static int g_gtWorldOk;             // the tree2 / sphere queries are stock (GtInstall)
static GtMap g_gtMap;
static DWORD g_gtMapKey = 0xFFFFFFFFu;
static double g_gtMapMs;
static int g_gtMapSaid;             // 1 begun, 2 finished, 3 overflow said (this map)
static volatile LONG g_gtQNoK[GTN_N], g_gtQMap, g_gtQRoom, g_gtQBack;
static float g_gtThruFrom[3];       // her feet on her floor (GtThruSearch's callbacks)
static const float (*g_gtOthersP)[3];
static int g_gtNOthers;
static int g_gtRoomW[3], g_gtRoomNo[GTN_N], g_gtRoomBack;  // this room visit: warps by kind, refusals by kind, presses taken back
// v3.51 TP351: an enemy she faces only through collision is skipped (teleport_sim.h GtFoeSight); hidden [Gameplay]
// GhostTeleportBehindCollision 1 = v3.50's rule (allowed; default 0); this room visit: enemies skipped, the tries with one
static volatile LONG g_gtBehindColl;
static int g_gtRoomSkip, g_gtRoomSkipTries;
// v3.52 TP352: the landing proof (this search's: the solid map's queries stock and present), the watch after a warp,
// this room visit's frees (after a warp, at a warp from inside a wall)
static int g_gtProofOk;
static GtFreeWatch g_gtFreeW;
static int g_gtFreeWarp, g_gtFreeKind, g_gtFreeSaid;  // the watched warp's number and kind; its gate wait said
static int g_gtRoomFreed;
static volatile LONG g_gtQFree;
// v3.59 GT359: across heights: the reach (hidden [Gameplay] GhostTeleportHeight; 0 = off), the floor map's further floors,
// this room visit's warps up / down a level, the room key the "flat warp here" line was said for
static volatile float g_gtHeight = GT_HEIGHT_DEF;
static GtMapLv g_gtMapLv;
static int g_gtRoomLv[2];
static DWORD g_gtLvSaid = 0xFFFFFFFFu;
static volatile LONG g_gtQLv;
// v3.60 GT360: onto the stairs (hidden [Gameplay] GhostTeleportStairs; 0 = v3.59), this room visit's warps onto the stairs,
// the last room-to-stand test's answer (1 = a step's smaller test), the room key the "no step proven here" line was said for
static volatile LONG g_gtStairs = 1;
static int g_gtRoomSt, g_gtStandStep;
static DWORD g_gtStSaid = 0xFFFFFFFFu;
static volatile LONG g_gtQSt;
// v3.61 GX361: down over the edge she faces (hidden [Gameplay] GhostTeleportEdge; 0 = v3.60)
static volatile LONG g_gtEdge = 1;

typedef struct { const BYTE *t, *w; float pos[3], rad, floorY; int type; } GtFoe;
enum { GTS_OK, GTS_ENEMY, GTS_SIGHT, GTS_WALL, GTS_RAY, GTS_FLOOR, GTS_LEDGE, GTS_ROOM, GTS_AREA,
       GTS_BOX, GTS_DOOR_NEAR, GTS_DOOR_BEYOND, GTS_DOOR_CROSS, GTS_FOE_DOOR, GTS_EVENT,
       GTS_BODY, GTS_ROUTE, GTS_PENDING, GTS_PROOF, GTS_APART, GTS_N };  // GT343-001: + the room's edges  // v3.50 TP350: + body, route, pending  // v3.52 TP352: + proof  // v3.59 GT359: + apart
static const char *const kGtWhy[GTS_N] = { "", "near an enemy", "a wall between", "in a wall", "no free floor ray",
                                           "no floor", "another level", "no room to stand", "another area",
                                           "outside the room's box", "at a door line", "beyond a door line (the next room)",
                                           "through a doorway", "the enemy beyond a door line",
                                           "an event's trigger zone on the way",  // v3.49 GT349: + GTS_EVENT
                                           "no room for her body", "no route of the room reaches it",  // v3.50 TP350
                                           "not on the room's floor map yet",
                                           "the landing cannot be proven (no solid map, or its queries are not stock)",  // v3.52 TP352
                                           "not walkable from where she stands (another part of the room)" };  // v3.59 GT359
typedef char GtWhyFit[sizeof kGtWhy / sizeof kGtWhy[0] == GTS_N ? 1 : -1];  // v3.52 TP352
// GT343-001: this room's edges, read once an attempt (GtRoomRead): its door lines and its collision box
static GtExit g_gtExit[GT_EXIT_MAX];
static int g_gtExitN, g_gtBoxOk, g_gtAreaHer, g_gtExitAsked;  // GT343-001c: + ExitGetNum's own count
static float g_gtBoxLo[3], g_gtBoxHi[3];
// v3.44 GT344: a found target (GtFind): behind an enemy (kind 0) or ahead of her (kind 1)
typedef struct {
    int kind, type, foe, np, spot, fromFace, tries, nTries;
    float at[3], yaw, d, gap;
    int ray, kObst, refusedBefore, pending, nCone;  // v3.50 TP350: kind 2 = through a wall (GtThru); kind 0: the cone's count
    float dObst, ang;                               //   the obstacle's distance; the faced enemy's angle (degrees)
    int nSkip, skipWhy, skipType;                   // v3.51 TP351: enemies in the cone skipped behind collision (the first's
    float skipD, skipAng;                           //   GTV_* reason, type, distance, angle off her facing in degrees)
    int lvAim, lvFound, lvTried;                    // v3.59 GT359: kind 4 = up / down a level: +1 up, -1 down; the floor
    float lvRise, lvRiseD, lvDy;                    //   cells in reach, tested; the floor ahead's rise over its distance; the
                                                    //   landing's height over hers (+ up)
    int stFound, stTried, stStand, stRay;           // v3.60 GT360: kind 5 = onto the stairs: the walked candidates, tested;
    float stFar, stRise;                            //   room to stand by a step's test; its ray; the walk's reach and largest
                                                    //   height change
    GtEdge lvEdge;                                  // v3.61 GX361: kind 4 down over the edge she faces (lvEdge.kind GTE_*)
} GtPlan;

// ---------------------------------------------------------------- the game's queries
static int GtHeld(int action) { return ((int(__cdecl *)(int, int))0x4F8440)(0, action) != 0; }
static int GtPressed(int action) { return ((int(__cdecl *)(int, int))0x4F84A0)(0, action) != 0; }  // GT344
static int GtFloorHit(const float p[3], float pos[4], float nrm[4])  // 1 found, 0 none, -1 no free mover ray (echo.inc's rule)
{
    __declspec(align(16)) float in[4], out[12];
    int k, freeSlot = 0;
    for (k = 0; k < 4; ++k) freeSlot |= *(const volatile int *)(0xFCEE40 + 0x30 * k) == 3;
    if (!freeSlot) return -1;
    memcpy(in, p, 12);
    in[3] = 1.0f;
    memset(out, 0, sizeof out);
    if (((int(__cdecl *)(float *, float *))0x459490)(out, in) != 1) return 0;
    memcpy(pos, out, 16), memcpy(nrm, out + 4, 16);
    return _finite(pos[0]) && _finite(pos[1]) && _finite(pos[2]);
}
static int GtArea(const float p[3])  // 0x46F5A0: the sub-area (stages 2 and 5), else 0
{
    __declspec(align(16)) float a[4];
    memcpy(a, p, 12);
    a[3] = 1.0f;
    return ((int(__cdecl *)(float *))0x46F5A0)(a);
}
// v3.49 GT349: does the warp from her feet (g_gtHerAt) to p skip or land in a walk-in event zone?
static int GtZoneBlocks(const float p[3]) { return GtZonesHit(g_gtZone, g_gtZoneN, g_gtHerAt, p) >= 0; }
static int GtProveSpot(const float hp[3]);  // v3.52 TP352 (after the world's queries below)
static int GtStandOk(float *hp, float *hn);  // v3.60 GT360: room to stand (0x458F00; on a step its smaller test)
// Spot candidate c (xz; y = the anchor's floor) seen from the anchor `from` (x, its floor y, z: the enemy, or v3.44
// GT344 her own place for the warp ahead; areaFrom = its sub-area): GTS_OK (out = the floor point) or why not
// v3.52 TP352: + the landing proof (GTS_PENDING: the floor map is not finished; out holds the floor point then too)
static int GtSpotTest(const float from[3], int areaFrom, const float c[3], const float (*others)[3], int nOthers, float out[3])
{
    __declspec(align(16)) float p[4], hp[4], hn[4];
    float ec[3], sc[3];
    int r;
    if (!GtClearOf(c, others, nOthers)) return GTS_ENEMY;
    if (g_gtBoxOk && !GtInBox(g_gtBoxLo, g_gtBoxHi, c)) return GTS_BOX;  // GT343-001: the room's own edges first
    r = GtExitTest(g_gtExit, g_gtExitN, from, c);
    if (r != GTX_OK) return r == GTX_NEAR ? GTS_DOOR_NEAR : r == GTX_BEYOND ? GTS_DOOR_BEYOND : GTS_DOOR_CROSS;
    if (GtZoneBlocks(c)) return GTS_EVENT;  // v3.49 GT349: her path from where she stands, not the anchor's
    ec[0] = from[0], ec[1] = from[1] - ECHO_CHEST_DY, ec[2] = from[2];
    sc[0] = c[0], sc[1] = from[1] - ECHO_CHEST_DY, sc[2] = c[2];
    if (!EchoClear(ec, sc)) return GTS_SIGHT;  // the spot is on the anchor's side of every wall
    p[0] = c[0], p[1] = from[1] - 4.0f, p[2] = c[2], p[3] = 1.0f;
    if (!((int(__cdecl *)(float *))0x46F700)(p)) return GTS_WALL;
    p[1] = from[1] - 60.0f;
    if ((r = GtFloorHit(p, hp, hn)) < 0) return GTS_RAY;
    if (!r) return GTS_FLOOR;
    if (fabsf(hp[1] - from[1]) > GT_FLOOR_TOL) return GTS_LEDGE;
    if (!GtStandOk(hp, hn)) return GTS_ROOM;  // v3.60 GT360: (was 0x458F00(hp, hn, 60, 1) == 2; a step's own test on a step)
    if (GtArea(hp) != areaFrom || GtArea(hp) != g_gtAreaHer) return GTS_AREA;  // GT343-001: + hers (stages 2 / 5)
    if (g_gtBoxOk && !GtInBox(g_gtBoxLo, g_gtBoxHi, hp)) return GTS_BOX;  // (the floor point itself, again)
    r = GtExitTest(g_gtExit, g_gtExitN, from, hp);
    if (r != GTX_OK) return r == GTX_NEAR ? GTS_DOOR_NEAR : r == GTX_BEYOND ? GTS_DOOR_BEYOND : GTS_DOOR_CROSS;
    if (GtZoneBlocks(hp)) return GTS_EVENT;  // v3.49 GT349: (the floor point itself, again)
    out[0] = hp[0], out[1] = hp[1], out[2] = hp[2];
    return GtProveSpot(hp);  // v3.52 TP352: her body and the room's floor map (GTS_OK, or body / route / pending / proof)
}
// v3.49 GT349: this room's walk-in event zones that the game would still fire, read like EventObjectsTick 0x4D00F0
// reads them (gEventObjList 0x13D8200: +0 record, +4 task, +0x0C next): no use-item (0x4CF090), its record not running
// (EventIsRecordRunning 0x4CFFC0), enabled by the game's last test (ActorIsEnabled 0x52B1C0), actor type 7 (examine)
// or 9 (trigger) (ActorGetType 0x52B230), its zone (task + 0x424: +0 pos, +0x10 shape, +0x14 flags, +0x18 heading,
// +0x20 size) a cylinder, box or sphere without flag 4 (needs the action button) or 0x10 (inverted). Read-only; the
// calls are the ones the game makes every tick. 0 = complete; else the list could not be read whole (no warp).
static int GtZonesRead(void)
{
    typedef int(__cdecl * GtFn1)(const void *);
    const BYTE *o = *(const BYTE *const volatile *)0x13D8200;
    int guard = 0;
    g_gtZoneN = 0, g_gtZoneSkipped = 0;
    for (; o; o = *(const BYTE *const *)(o + 0x0C)) {
        const BYTE *task, *rec, *z;
        int type, shape, flags, armed;
        if ((ULONG_PTR)o < 0x10000 || ++guard > 512) return 1;  // a broken list
        task = *(const BYTE *const *)(o + 4), rec = *(const BYTE *const *)o;
        if ((ULONG_PTR)task < 0x10000 || !TaskSlotOk(task)) continue;
        z = *(const BYTE *const *)(task + 0x424);
        if ((ULONG_PTR)z < 0x10000) continue;                       // no zone: nothing a walk fires
        type = ((GtFn1)0x52B230)(task);
        shape = *(const int *)(z + 0x10), flags = *(const int *)(z + 0x14);
        // v3.49 GT349-001: the filter is teleport_sim.h GtZoneArmed (use-item, running, enabled: the game's own calls)
        if ((armed = GtZoneArmed(((GtFn1)0x4CF090)(task) != 0, ((GtFn1)0x4CFFC0)(rec) != 0, ((GtFn1)0x52B1C0)(task) != 0,
                                 type, shape, flags)) <= 0) {
            if (armed < 0) ++g_gtZoneSkipped;                       // view / always / door zones, a press, inverted
            continue;
        }
        if (g_gtZoneN >= GT_ZONE_MAX) return 2;                     // more than can be checked
        {
            GtZone *g = &g_gtZone[g_gtZoneN];
            const ULONG_PTR rp = (ULONG_PTR)rec & 0x4FFFFFFFu;  // EVENT_PTR
            g->x = *(const float *)(z + 0x00), g->y = *(const float *)(z + 0x04), g->z = *(const float *)(z + 0x08);
            g->shape = shape, g->heading = *(const float *)(z + 0x18);
            g->sx = *(const float *)(z + 0x20), g->sy = *(const float *)(z + 0x24), g->sz = *(const float *)(z + 0x28);
            g_gtZoneKey[g_gtZoneN] = rp >= 0x400000u && rp < 0x13E0000u ? (int)(*(const DWORD *)rp & 0xFFF) : -1;
            ++g_gtZoneN;
        }
    }
    return 0;
}
static void GtZonesSay(void)  // once a room (and again when the count changes): the zones a warp may not cross
{
    const DWORD key = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF) | (DWORD)g_gtZoneN << 24;
    char list[200];
    int k, o = 0;
    if (key == g_gtZoneSaid || !LogQuota(&g_gtQZone, 60)) return;
    g_gtZoneSaid = key;
    list[0] = 0;
    for (k = 0; k < g_gtZoneN && k < 4 && o < (int)sizeof list - 60; ++k) {
        const GtZone *z = &g_gtZone[k];
        if (z->shape == 2)
            o += sprintf_s(list + o, sizeof list - (size_t)o, "%skey %03X box at (%.0f, %.0f) %.0f x %.0f", o ? "; " : "",
                           g_gtZoneKey[k] & 0xFFF, z->x, z->z, z->sx, z->sz);
        else
            o += sprintf_s(list + o, sizeof list - (size_t)o, "%skey %03X %s at (%.0f, %.0f) r %.0f", o ? "; " : "",
                           g_gtZoneKey[k] & 0xFFF, z->shape == 1 ? "cylinder" : "sphere", z->x, z->z, z->sx);
    }
    LogV("ghost teleport: room %d:%d: %d walk-in event zone(s) the game would still fire: no warp across or into them%s%s%s "
         "(%d other zone(s) need a press or a look)", *(volatile int *)0xFD5A90, *(volatile int *)0xFD5A94, g_gtZoneN,
         g_gtZoneN ? " (" : "", list, g_gtZoneN > 4 ? ", ...)" : g_gtZoneN ? ")" : "", g_gtZoneSkipped);
}
// GT343-001: this room's door lines (ExitGetNum 0x4FA040 / ExitGet 0x4FA070 with gGame.room, as the game's own exit
// checks 0x4F06D0 / 0x46FB50 ask them; Exit: +0 x0, +8 z0, +0x10 x1, +0x14 y, +0x18 z1, +0x20 pos on the room's side)
// and its collision box (0x561A70: out[0] = max, out[1] = min, written only with a tree; No Clip's NwBox)
// GT343-001c: returns GTB_OK only when all of it is complete and valid (GtBoundsVerdict); else the warp is refused
static int GtRoomRead(const float pp[3])
{
    const int room = *(volatile const int *)0xFD5A94;
    const int roomOk = room >= 1 && room < 0x100;
    __declspec(align(16)) float box[8];
    int i, n, k;
    g_gtExitN = 0, g_gtBoxOk = 0;
    n = roomOk ? ((int(__cdecl *)(unsigned))0x4FA040)((unsigned)room) : 0;
    g_gtExitAsked = n;
    for (i = 0; i < n && g_gtExitN < GT_EXIT_MAX; ++i) {
        const BYTE *x = ((const BYTE *(__cdecl *)(unsigned, unsigned))0x4FA070)((unsigned)room, (unsigned)i);
        GtExit *e = &g_gtExit[g_gtExitN];
        if (!x) continue;  // (counted as invalid: nValid < n)
        e->x0 = *(const float *)(x + 0x00), e->z0 = *(const float *)(x + 0x08);
        e->x1 = *(const float *)(x + 0x10), e->y = *(const float *)(x + 0x14), e->z1 = *(const float *)(x + 0x18);
        e->px = *(const float *)(x + 0x20), e->pz = *(const float *)(x + 0x28);
        if (_finite(e->x0) && _finite(e->z0) && _finite(e->x1) && _finite(e->z1) && _finite(e->y) && _finite(e->px) && _finite(e->pz))
            ++g_gtExitN;
    }
    for (k = 0; k < 8; ++k) box[k] = 1e30f;
    ((void(__cdecl *)(float *))0x561A70)(box);
    g_gtBoxOk = box[0] < 1e29f && box[4] < 1e29f;
    for (k = 0; k < 3 && g_gtBoxOk; ++k) {
        const float a = box[4 + k], b = box[k];
        g_gtBoxLo[k] = a < b ? a : b, g_gtBoxHi[k] = a < b ? b : a;
        if (!(g_gtBoxHi[k] - g_gtBoxLo[k] > 1.0f) || !(g_gtBoxHi[k] - g_gtBoxLo[k] < 1e6f)) g_gtBoxOk = 0;
    }
    g_gtAreaHer = GtArea(pp);
    return GtBoundsVerdict(roomOk, n, g_gtExitN, g_gtBoxOk, g_gtBoxOk && GtInBox(g_gtBoxLo, g_gtBoxHi, pp));
}

// ---------------------------------------------------------------- v3.44 GT344: Richard's see-through fade on her model
#define GT_REC_LO 0x1093AF0u                    // gActorRecords: 300 records of 0xB0 bytes
#define GT_REC_HI (0x1093AF0u + 300u * 0xB0u)
static volatile float g_gtSee;  // the transparency her draw takes now (0 = stock; GhostSetAlpha's value for Richard)
static int g_gtFadeOk;          // the draw side's game code is stock (GtInstall)
static BYTE *g_gtRec[2];        // the actor records our pre / post draw sits in (0 her body, 1 her weapon)
static int g_gtPreOn[2];        // our pre-draw set the ghost's states for this draw (its post-draw puts them back)
static int g_gtDrawn[2];        // draws made see-through in this fade (body, weapon)
static int g_gtBusySaid[2];     // a record's slots were not free (said once a fade)
static volatile LONG g_gtDrawFault;
static void __cdecl GtPreDraw(BYTE *task);
static void __cdecl GtPostDraw(BYTE *task);
static int GtDrawWhich(const BYTE *task)  // 0 her body's task, 1 her weapon's, -1 neither
{
    if (!task) return -1;
    if (task == *(BYTE *const volatile *)(0x10A0F20 + 0x210)) return 0;  // gPlayer[0].unk_210: ActorSetModel(.., model)
    if (task == *(BYTE *const volatile *)(0x10A0F20 + 0x344)) return 1;  // weapon_task
    return -1;
}
static BYTE *GtRecOf(int k)  // her body's (0) or weapon's (1) actor record, validated, else NULL
{
    const BYTE *t = *(BYTE *const volatile *)(0x10A0F20 + (k ? 0x344 : 0x210));
    BYTE *r;
    if (!t || !TaskSlotOk(t)) return NULL;
    r = *(BYTE *const *)(t + 0x41C);
    if ((DWORD)(size_t)r < GT_REC_LO || (DWORD)(size_t)r >= GT_REC_HI || ((DWORD)(size_t)r - GT_REC_LO) % 0xB0u) return NULL;
    return *(const BYTE *const *)(r + 0x10) == t ? r : NULL;
}
// ---------------------------------------------------------------- v3.58 GT358: the clean fade (teleport_sim.h GtFadePlan)
// The user's v3.57 QA: "Ghost Teleport shows all these weird black line artifacts during fade"; "on Thermal and Spirit
// Vision give our Ghost Teleport power the proper seamless effects too" (staging/v358_feedback/w6_teleport/PLAN.md).
// Clean (hidden [Gameplay] GhostTeleportFadeDraw 2, the default): her pre-draw lets the stock call build her pose and
// draws nothing there (the draw-call override GtOvrNull: no colour, no depth, no stencil); the call 0x4EF905 (0x4EF900's
// ActorDrawModels, phase 0's step 8) is ours: after every actor model is drawn, her body and weapon are drawn again on
// this frame's pose (no rebuild, the face morph kept: depthfix.inc's way): a depth pre-pass of both (GtOvrDepth: the
// texel's alpha > GT_PRE_REF writes her nearest surface), then one colour pass of both (GtOvrColour: the game's pixel
// shader 5 = texel x vertex colour, alpha = the texel's x the fade; GREATEREQUAL on her own depth, no depth write, the
// alpha test on). The enemies drawn after her in the loop are in the picture before her (none cut out behind her
// see-through body); the pass-2 effects and particles after the loop are depth-tested against her nearest surface (as
// behind her opaque body). One pass (1) and Stock (0, v3.57: pixel shader 4) draw in place. Thermal (screenfx.inc
// ThRedraw): her heat body is a blended one at the heat's alpha x her opacity on a depth pre-pass of its own; Spirit
// Vision (spiritfire.inc SfBuild): her soul fire's sprites x her opacity; her real-time shadow (ThermShadowC) is drawn
// from half opacity (Fade In's rule). Every counter is per fade (GtFadeEnded's line) and per filter once a session.
static volatile LONG g_gtFadeDraw = GT_FD_DEF;   // the hidden key (GtReadKeys; read again live)
typedef char GtPreRefFit[GT_PRE_REF == 127 ? 1 : -1];  // (screenfx.inc's heat pre-pass writes 127: the same ref)
static int g_gtLateIn;                            // the 0x4EF905 call is ours (GtInstall: Clean at the start, the override in)
static int g_gtLateFaults;                        // faults in the late draw (3: the late path off for this session)
static const DWORD g_gtModelsFn = 0x52AE50;       // ActorDrawModels: 0x4EF905's own call
typedef struct { BYTE *model; LONG frame; int fix; } GtLate;
static volatile LONG g_gtAfterDof = 1;          // v3.69 DF369: hidden [Gameplay] GhostTeleportFadeAfterDof (1 = her fade after depth of field's 0x4EFBCA)
static LONG g_gtLateDefer = -1;                   // v3.69 DF369: the frame whose fade waits for hkDofGrid (-1 none)
static LONG g_gtLiveFrame = -1;                   // v3.69 DF369: the last frame a fade was live (her pose built for it)
static int g_gtDeferN, g_gtDeferDrop, g_gtDeferSaid;  // v3.69 DF369: fades drawn after depth of field / deferred but dropped
static GtLate g_gtLate[2];                        // this frame's body / weapon (their stock call built the pose, drew nothing)
static DWORD g_gtNullRs[2][3];                    // the states the pose-only call changes (ZWRITE, COLORWRITE, STENCIL), put back
static int g_gtNullGot[2];                        //   by its post-draw (bit per state read)
static float g_gtDepthC[6][4];                    // the pre-pass's heat-shader constants: all 0 but c5.w = 1 (alpha = the texel's)
static float g_gtColC[4];                         // the colour pass's c0 (the fade's alpha)
static DWORD g_gtPs5;                             // the game's pixel shader 5 (read at each late draw through 0x404B80)
static volatile LONG g_gtOvrCalls;                // (diagnostic) draw calls our overrides saw this fade
static DWORD g_gtLateFaultCode;
static void *g_gtLateFaultAt;
// this fade's counts (GtFadeEnded): frames drawn late / of them with the pre-pass / in place (by shader 4 or 5), late frames
// that never came (pose built, no late draw), the heat body / the soul fire faded, her shadow hidden; the frame each was last
// counted in (one count a frame)
static int g_gtFrLate, g_gtFrPre, g_gtFrIn[2], g_gtFrMiss, g_gtFrHeat, g_gtFrSoul, g_gtFrShadow;
static LONG g_gtStIn = -1, g_gtStHeat = -1, g_gtStSoul = -1, g_gtStShadow = -1;
static DWORD g_gtFilterSaid;                      // the filters whose first fade was logged (a bit each)
static volatile LONG g_gtQLate;
static void __cdecl GtOvrNull(void *dev)  // the stock call: her pose is built, nothing of her is drawn here
{
    SetRS(dev, 168 /*COLORWRITEENABLE*/, 0);
    SetRS(dev, 14 /*ZWRITEENABLE*/, 0);
    SetRS(dev, 52 /*STENCILENABLE*/, 0);
    InterlockedIncrement(&g_gtOvrCalls);
}
static void __cdecl GtOvrDepth(void *dev)  // the pre-pass: her nearest surface's depth (the cut-out texels left out)
{
    SetRS(dev, 7 /*ZENABLE*/, 1);
    SetRS(dev, 23 /*ZFUNC*/, 7 /*GREATEREQUAL: the port's reversed depth*/);
    SetRS(dev, 14 /*ZWRITEENABLE*/, 1);
    SetRS(dev, 168 /*COLORWRITEENABLE*/, 0);
    SetRS(dev, 27 /*ALPHABLENDENABLE*/, 0);
    SetRS(dev, 52 /*STENCILENABLE*/, 0);
    SetRS(dev, 15 /*ALPHATESTENABLE*/, 1);
    SetRS(dev, 25 /*ALPHAFUNC*/, 5 /*GREATER*/);
    SetRS(dev, 24 /*ALPHAREF*/, GT_PRE_REF);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_fxPs[FXT_HEAT]);  // (kPsHeat with these constants: alpha = t0.a; depthfix.inc's way)
    ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, g_gtDepthC, 6);
    InterlockedIncrement(&g_gtOvrCalls);
}
static void __cdecl GtOvrColour(void *dev)  // the one blend: her nearest surface at the fade's alpha x the texel's
{
    SetRS(dev, 7 /*ZENABLE*/, 1);
    SetRS(dev, 23 /*ZFUNC*/, 7 /*GREATEREQUAL*/);
    SetRS(dev, 14 /*ZWRITEENABLE*/, 0);
    SetRS(dev, 168 /*COLORWRITEENABLE*/, 7 /*RGB: as the ghost's blend mode 5*/);
    SetRS(dev, 27 /*ALPHABLENDENABLE*/, 1);
    SetRS(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    SetRS(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    SetRS(dev, 171 /*BLENDOP*/, 1 /*ADD*/);
    SetRS(dev, 52 /*STENCILENABLE*/, 0);
    SetRS(dev, 15 /*ALPHATESTENABLE*/, 1);
    SetRS(dev, 25 /*ALPHAFUNC*/, 5 /*GREATER*/);
    SetRS(dev, 24 /*ALPHAREF*/, 0);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_gtPs5);
    ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, g_gtColC, 1);
    InterlockedIncrement(&g_gtOvrCalls);
}
static int GtLateReady(void) { return g_gtLateIn && g_gvDipHooks && g_gtLateFaults < 3; }
static int GtLateFaultNote(EXCEPTION_POINTERS *e)
{
    g_gtLateFaultCode = e->ExceptionRecord->ExceptionCode;
    g_gtLateFaultAt = e->ExceptionRecord->ExceptionAddress;
    return EXCEPTION_EXECUTE_HANDLER;
}
// her model again on this frame's pose (no skeleton rebuild: Playable Eileen's springs step once; the face morph kept)
// with the override ovr at each of its draw calls. 0 = it faulted (the override is off again either way)
static int GtModelAgain(BYTE *m, void(__cdecl *ovr)(void *))
{
    void *const sk0 = *(void **)(m + 0xE0);
    DfxMorphSv sv[DFX_MORPH_N + 1];
    int ok = 1, nsv = 0;
    *(void **)(m + 0xE0) = NULL;
    if (ovr) InterlockedExchangePointer((void *volatile *)&g_fxDipOvr, (void *)ovr);
    __try {
        nsv = DfxMorphHold(m, sv, DFX_MORPH_N);
        ((void(__cdecl *)(void *))(ULONG_PTR)g_fnModel)(m);
    } __except (GtLateFaultNote(GetExceptionInformation())) {
        ok = 0;
    }
    if (ovr) InterlockedExchangePointer((void *volatile *)&g_fxDipOvr, NULL);
    while (nsv > 0) --nsv, *sv[nsv].at = sv[nsv].v;
    *(void **)(m + 0xE0) = sk0;
    return ok;
}
// After ActorDrawModels (0x4EF905): this frame's body / weapon, the pre-pass of both, then the colour pass of both. Every
// device state it changes goes back (render states, pixel shader and its selector 0x5D5640, c0..c5, the index buffer).
static void GtLateDrawC(void)
{
    static const DWORD kRs[] = { 7, 14, 15, 19, 20, 23, 24, 25, 27, 52, 168, 171 };
    enum { NRS = sizeof kRs / sizeof kRs[0] };
    void *dev = DEV, *ib = NULL;
    BYTE *m[2];
    DWORD rs[NRS], ps = 0;
    float psc[6][4];
    UINT base = 0;
    int k, n = 0, fix = 0, got = 0, psOk, pscOk, ibOk, sel, pre, hot, ok = 1, drawn = 0;
    for (k = 0; k < 2; ++k) {
        m[k] = g_gtLate[k].model && g_gtLate[k].frame == g_fxFrame && !((ULONG_PTR)g_gtLate[k].model & 15u) ? g_gtLate[k].model : NULL;
        if (m[k]) ++n, fix = g_gtLate[k].fix;
        g_gtLate[k].model = NULL;
    }
    if (!n) return;
    if (!dev) {
        ++g_gtFrMiss;
        return;
    }
    ++g_gtFrLate;
    if (fix <= 0) return;  // gone this frame: nothing of her is drawn (as the stock fade at its end)
    pre = FxShader(dev, FXT_HEAT);  // (FxShader logs a failure once: then the colour pass alone, her layers blended)
    for (k = 0; k < NRS; ++k)
        if (SUCCEEDED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kRs[k], &rs[k]))) got |= 1 << k;
    psOk = SUCCEEDED(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps));
    pscOk = SUCCEEDED(((FxPsc_t)VT(dev, FXV_GETPSC))(dev, 0, psc, 6));
    ibOk = SUCCEEDED(((GvGetIdx_t)VT(dev, FXV_GETIDX))(dev, &ib, &base));  // AddRef'd on success
    sel = *(volatile int *)0x5D5640;  // RenderSetPixelShader's selector (0x404B80 is byte-checked: kFade)
    g_gtPs5 = 0;
    ((void(__cdecl *)(int))0x404B80)(5);  // the game's own pixel shader 5, its handle read back
    if (FAILED(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &g_gtPs5))) g_gtPs5 = 0;
    g_gtColC[0] = g_gtColC[1] = g_gtColC[2] = g_gtColC[3] = (float)fix * 0.0078125f;
    hot = ThermalLive() && !ThHeatOk();  // Thermal's fallback look: her body drawn hot (the stock call's ambient boost)
    __try {
        if (g_gtPs5) {
            if (pre)
                for (k = 0; k < 2 && ok; ++k)
                    if (m[k]) ok = GtModelAgain(m[k], GtOvrDepth);
            for (k = 0; k < 2 && ok; ++k) {
                if (!m[k]) continue;
                if (hot && k == 0) g_thermHeat = 1.0f, InterlockedExchange(&g_thermHot, 1);
                ok = GtModelAgain(m[k], GtOvrColour);
                InterlockedExchange(&g_thermHot, 0);
                if (ok) ++g_gtDrawn[k], ++drawn;
            }
        }
    } __finally {
        InterlockedExchangePointer((void *volatile *)&g_fxDipOvr, NULL);
        InterlockedExchange(&g_thermHot, 0);
        if (ibOk) {
            ((GvSetIdx_t)VT(dev, FXV_SETIDX))(dev, ib, base);
            if (ib) ((Release_t)VT(ib, VT_RELEASE))(ib);
        }
        if (psOk) ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, ps);
        *(volatile int *)0x5D5640 = sel;
        if (pscOk) ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, psc, 6);
        for (k = 0; k < NRS; ++k)
            if (got >> k & 1) SetRS(dev, kRs[k], rs[k]);
    }
    if (pre && ok && drawn) ++g_gtFrPre;
    if (!g_gtPs5 && LogQuota(&g_gtQAn, 10))
        LogAnomaly("ghost teleport", "the game's pixel shader 5 has no handle: her see-through body is not drawn this frame");
    if (!ok) {
        ++g_gtLateFaults;
        LogAnomaly("ghost teleport", "the clean fade's draw faulted (code %08lX at %p)%s", g_gtLateFaultCode, g_gtLateFaultAt,
                   g_gtLateFaults >= 3 ? ": one pass in place from now on (this session)" : "");
    }
}
static LONG g_gtFixFrame = -1;                    // v3.69 DF369: the frame and opacity (x128) of her last drawn fade step
static int g_gtFixNow;
static int GtFadeFixNow(void) { return g_gtFixFrame == g_fxFrame ? g_gtFixNow : -1; }
static int GtFadeLiveNow(void) { return g_gtLiveFrame == g_fxFrame; }  // v3.69 DF369: a fade is live this frame (dof.inc's probe skips)
static void __cdecl GtLateDraw(void)  // 0x4EF905's stub, after ActorDrawModels (game thread)
{
    if (g_gtAfterDof && g_dofOn && g_fxOn) {  // v3.69 DF369: drawn by hkDofGrid after depth of field (GtLateAfterDof)
        if (g_gtLateDefer == g_fxFrame) return;  // (a second call in one frame: still waiting)
        if (g_gtLate[0].model || g_gtLate[1].model) {
            if (g_gtLateDefer >= 0 && g_gtLateDefer != g_fxFrame) ++g_gtDeferDrop;  // the last deferred one never drew
            g_gtLateDefer = g_fxFrame;
            return;
        }
    }
    __try {
        GtLateDrawC();
    } __except (GtLateFaultNote(GetExceptionInformation())) {
        InterlockedExchangePointer((void *volatile *)&g_fxDipOvr, NULL);
        g_gtLate[0].model = g_gtLate[1].model = NULL;
        ++g_gtLateFaults;
        LogAnomaly("ghost teleport", "the clean fade faulted after the actor models (code %08lX at %p)%s", g_gtLateFaultCode,
                   g_gtLateFaultAt, g_gtLateFaults >= 3 ? ": one pass in place from now on (this session)" : "");
    }
}
static void GtLateAfterDof(void)  // v3.69 DF369: hkDofGrid, after depth of field and the item / bar marks (game thread)
{
    if (g_gtLateDefer != g_fxFrame) return;
    g_gtLateDefer = -1;
    if (!g_gtDeferSaid) {
        g_gtDeferSaid = 1;
        Log("ghost teleport: the fade is drawn after depth of field (004EFBCA): the background seen through her is blurred like the rest");
    }
    ++g_gtDeferN;
    __try {
        GtLateDrawC();
    } __except (GtLateFaultNote(GetExceptionInformation())) {
        InterlockedExchangePointer((void *volatile *)&g_fxDipOvr, NULL);
        g_gtLate[0].model = g_gtLate[1].model = NULL;
        ++g_gtLateFaults;
        LogAnomaly("ghost teleport", "the clean fade faulted after depth of field (code %08lX at %p)%s", g_gtLateFaultCode,
                   g_gtLateFaultAt, g_gtLateFaults >= 3 ? ": one pass in place from now on (this session)" : "");
    }
}
static __declspec(naked) void hkGtModels(void)  // 4EF905: was `call 52AE50` (ActorDrawModels; no arguments, no result)
{
    __asm {
        call dword ptr [g_gtModelsFn]
        pushad
        pushfd
        call GtLateDraw
        popfd
        popad
        ret
    }
}
static int GtHerFaded(void) { return g_gtSee > 0.0f && g_gtRec[0] != NULL && (int)g_gtFadeDraw != GT_FD_STOCK; }
// screenfx.inc ThRedraw (Thermal's heat redraw): her body's opacity in the fade (1 = not hers, not fading, or Stock)
static float GtHeatOp(const BYTE *model)
{
    if (!model || model != *(BYTE *const volatile *)(0x10A0F20 + 0x1B0) || !GtHerFaded()) return 1.0f;
    return GtFadeOp(g_gtSee);
}
// ThRedraw, inside its __try with the heat mode on and ThConsts(heat) in g_thC: her faded heat body. Clean: a depth pre-pass
// (the call ThRedraw makes for every body: its rebuild as before), then the heat x her opacity, blended, on this frame's pose
// again; One pass: the heat x her opacity in that one call
static void GtHeatFade(BYTE *m, float op)
{
    const float a = g_thC[5][3];
    if (g_gtStHeat != g_fxFrame) g_gtStHeat = g_fxFrame, ++g_gtFrHeat;
    if ((int)g_gtFadeDraw == GT_FD_CLEAN) {
        g_thC[5][3] = 1.0f;  // (alpha = the texel's: the alpha test leaves the cut-out texels out of the depth)
        InterlockedExchange(&g_thGtPass, 1);
        ((void(__cdecl *)(void *))(ULONG_PTR)g_fnModel)(m);
        InterlockedExchange(&g_thGtPass, 0);
        g_thC[5][3] = a * op;
        GtModelAgain(m, NULL);  // (the heat mode's override stays on: ThRedraw's)
    } else {
        g_thC[5][3] = a * op;
        ((void(__cdecl *)(void *))(ULONG_PTR)g_fnModel)(m);
    }
    g_thC[5][3] = a;
}
// spiritfire.inc SfBuild: her soul fire's alpha factor (1 = not fading)
static float GtSoulOp(void)
{
    if (!GtHerFaded()) return 1.0f;
    if (g_gtStSoul != g_fxFrame) g_gtStSoul = g_fxFrame, ++g_gtFrSoul;
    return GtSoulK((int)g_gtFadeDraw, g_gtSee);
}
// screenfx.inc ThermShadowC (0x52AF95, her shadow volume's draw): 0 = not drawn (her opacity is below GT_SHADOW_OP)
static int GtShadowC(const BYTE *task)
{
    const int k = GtDrawWhich(task);
    if (k < 0 || !(g_gtSee > 0.0f) || !g_gtRec[k] || GtShadowKeep((int)g_gtFadeDraw, g_gtSee)) return 1;
    if (g_gtStShadow != g_fxFrame) g_gtStShadow = g_fxFrame, ++g_gtFrShadow;
    return 0;
}
static void __cdecl GtPreDraw(BYTE *task)  // ActorDrawModels: before her model (the ghost's 0x45C7A0 with her FIX)
{
    const int k = GtDrawWhich(task);
    float see = g_gtSee, c[4];
    int fix;
    void *dev;
    GtFadeDraw pl;  // v3.58 GT358
    if (k < 0 || !g_gtFadeOk || g_gtFault || !(see > 0.0f)) return;
    dev = DEV;
    if (!dev) return;
    // v3.58 GT358: Clean: the pose only here (GtOvrNull), her draw after the actor loop (GtLateDraw); else in place
    if (g_gtLate[k].model && g_gtLate[k].frame != g_fxFrame) ++g_gtFrMiss, g_gtLate[k].model = NULL;  // (a late draw never came)
    GtFadePlan(&pl, (int)g_gtFadeDraw, see, GtLateReady(), *(volatile int *)0xFD5C20 == 0, g_fxDipOvr == NULL);
    g_gtFixFrame = g_fxFrame, g_gtFixNow = pl.fix;  // v3.69 DF369
    if (pl.path == GTD_LATE) {
        BYTE *const r = g_gtRec[k], *const mdl = r ? *(BYTE *const *)(r + 0x14) : NULL;
        if (mdl && InterlockedCompareExchangePointer((void *volatile *)&g_fxDipOvr, (void *)GtOvrNull, NULL) == NULL) {
            int i;
            static const DWORD kNs[3] = { 14, 168, 52 };
            g_gtNullGot[k] = 0;
            for (i = 0; i < 3; ++i)
                if (SUCCEEDED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kNs[i], &g_gtNullRs[k][i]))) g_gtNullGot[k] |= 1 << i;
            g_gtLate[k].model = mdl, g_gtLate[k].frame = g_fxFrame, g_gtLate[k].fix = pl.fix, g_gtLiveFrame = g_fxFrame;
            g_gtPreOn[k] = 2;
            return;
        }
        pl.ps = 5;  // (the override is someone else's after all: in place, the game's shader 5)
    }
    if (g_gtStIn != g_fxFrame) g_gtStIn = g_fxFrame, ++g_gtFrIn[pl.ps == 4 ? 0 : 1];
    fix = GtFadeFix(see);
    c[0] = c[1] = c[2] = c[3] = (float)fix * 0.0078125f;
    g_gtPreOn[k] = 1;
    __try {
        ((void(__cdecl *)(int))0x404B80)(pl.ps);  // v3.58 GT358: 4 (Stock, v3.57) or 5 (the texel's alpha too)
        ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, c, 1);
        ((void(__cdecl *)(unsigned __int64))0x429ED0)(((unsigned __int64)(unsigned)fix << 32) | 0x64u);
        ((void(__cdecl *)(unsigned __int64))0x429F00)((unsigned __int64)0x53001u);
        ((void(__cdecl *)(int))0x429F60)(1);
        ++g_gtDrawn[k];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_gtFadeOk = 0;  // fail closed: no fade for this session (the tick logs it and takes ours out)
        InterlockedExchange(&g_gtDrawFault, (LONG)GetExceptionCode());
    }
}
static void __cdecl GtPostDraw(BYTE *task)  // after her model: the ghost's own post-draw 0x507240
{
    const int k = GtDrawWhich(task);
    if (k < 0 || !g_gtPreOn[k]) return;
    if (g_gtPreOn[k] == 2) {  // v3.58 GT358: the pose-only call: our override off, its three states back
        static const DWORD kNs[3] = { 14, 168, 52 };
        void *dev = DEV;
        int i;
        g_gtPreOn[k] = 0;
        InterlockedCompareExchangePointer((void *volatile *)&g_fxDipOvr, NULL, (void *)GtOvrNull);
        if (dev)
            for (i = 0; i < 3; ++i)
                if (g_gtNullGot[k] >> i & 1) SetRS(dev, kNs[i], g_gtNullRs[k][i]);
        return;
    }
    g_gtPreOn[k] = 0;
    __try {
        ((void(__cdecl *)(BYTE *))0x507240)(task);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_gtFadeOk = 0;
        InterlockedExchange(&g_gtDrawFault, (LONG)GetExceptionCode());
    }
}
// Every tick: her records carry our pre / post draw while see > 0, else not. Only empty slots are taken; ours are taken
// out only while still ours (a record freed and reused at a room change is cleared by ActorRecordAlloc 0x52B2C0)
static void GtDrawSync(float see)
{
    int k;
    g_gtSee = see > 0.0f && g_gtFadeOk && !g_gtFault ? see : 0.0f;
    for (k = 0; k < 2; ++k) {
        BYTE *want = g_gtSee > 0.0f ? GtRecOf(k) : NULL, *r = g_gtRec[k];
        if (r && r != want) {
            if (*(void *volatile *)(r + 0x24) == (void *)GtPreDraw) *(void *volatile *)(r + 0x24) = NULL;
            if (*(void *volatile *)(r + 0x28) == (void *)GtPostDraw) *(void *volatile *)(r + 0x28) = NULL;
            g_gtRec[k] = NULL, g_gtPreOn[k] = 0;
            g_gtLate[k].model = NULL;  // v3.58 GT358: no late draw of a record that is not ours any more
        }
        if (want && !g_gtRec[k]) {
            void *pre = *(void *volatile *)(want + 0x24), *post = *(void *volatile *)(want + 0x28);
            if (!pre && !post) {
                *(void *volatile *)(want + 0x28) = (void *)GtPostDraw;
                *(void *volatile *)(want + 0x24) = (void *)GtPreDraw;
                g_gtRec[k] = want;
            } else if (!g_gtBusySaid[k]) {
                g_gtBusySaid[k] = 1;
                if (LogQuota(&g_gtQDraw, 20))
                    LogV("ghost teleport: her %s's draw already has a pre / post draw (%p / %p: a scene or another mod): not "
                         "faded", k ? "weapon" : "body", pre, post);
            }
        }
    }
}
static void GtDrawOff(void)  // (also from the fault handler)
{
    __try {
        GtDrawSync(0.0f);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_gtSee = 0.0f;
    }
}
static void GtFadeBegin(void)
{
    g_gtDrawn[0] = g_gtDrawn[1] = 0, g_gtBusySaid[0] = g_gtBusySaid[1] = 0;
    // v3.58 GT358: this fade's draw-path counts
    g_gtFrLate = g_gtFrPre = g_gtFrIn[0] = g_gtFrIn[1] = g_gtFrMiss = g_gtFrHeat = g_gtFrSoul = g_gtFrShadow = 0;
    InterlockedExchange(&g_gtOvrCalls, 0);
}
static const char *GtFilterName(void)  // v3.58 GT358: the scene filter now (sh4windowmod.c's names)
{
    const int f = (int)g_fx[FX_FILTER];
    return f >= 0 && f < FX_FILTERS ? kFxName[FX_FILTER][f] : "?";
}
static void GtFadeEnded(void)  // the fade is over: how often it was drawn (an anomaly if never)
{
    // v3.58 GT358: + the draw path (logcheck GT_FADE / GT_FADE_PATH): late frames (with the pre-pass), in place by shader 4 / 5,
    // the filter, its parts faded with her, her shadow hidden
    char path[320];
    const int f = (int)g_fx[FX_FILTER];
    _snprintf_s(path, sizeof path, _TRUNCATE, "the draw: late %d frame(s) (%d with the depth pre-pass), in place %d (shader 4) / %d "
                "(shader 5), %d missed; filter %s: heat body faded %d, soul fire faded %d; her shadow hidden %d", g_gtFrLate, g_gtFrPre,
                g_gtFrIn[0], g_gtFrIn[1], g_gtFrMiss, GtFilterName(), g_gtFrHeat, g_gtFrSoul, g_gtFrShadow);
    if (g_gtHold.on && g_gtHold.warps > GT_HOLD_LOGN)  // v3.49 GT349: a long hold: per tick only
        LogT("ghost teleport: Richard's fade ended (drawn see-through on %d body and %d weapon draw(s)); %s", g_gtDrawn[0], g_gtDrawn[1], path);
    else
        LogV("ghost teleport: Richard's fade ended (drawn see-through on %d body and %d weapon draw(s)); %s", g_gtDrawn[0], g_gtDrawn[1], path);
    if (g_gtFadeOk && !g_gtDrawn[0] && LogQuota(&g_gtQAn, 10))
        LogAnomaly("ghost teleport", "the fade ran but her body was never drawn see-through (record %p)", (void *)GtRecOf(0));
    if (g_gtFrMiss && LogQuota(&g_gtQAn, 10))  // v3.58 GT358
        LogAnomaly("ghost teleport", "her pose was built for the clean fade but she was not drawn after the actor models in %d frame(s)",
                   g_gtFrMiss);
    if (f >= 0 && f < 32 && !(g_gtFilterSaid >> f & 1) && (g_gtFrLate || g_gtFrIn[0] || g_gtFrIn[1]) && LogQuota(&g_gtQLate, 16)) {
        g_gtFilterSaid |= 1u << f;  // v3.58 GT358: the first fade under each filter (a session holds at most 10 such lines)
        Log("ghost teleport: the first fade under the filter %s: %s; %s", GtFilterName(),
            g_gtFrLate ? "clean (after the actor models: her nearest surface on a depth pre-pass, one blend, the game's pixel shader 5)" :
            g_gtFrIn[1] ? "one pass in place (the game's pixel shader 5: no cut-out texels)" : "Stock (v3.57: one pass, pixel shader 4)",
            path);
    }
}

// v3.43 GT343 Echo Doubles' teleport smoke: gone in v3.44 GT344 (Richard's warp has no smoke); echo.inc still asks
static int GtSmokeLive(void) { return 0; }
static int GtSmokeList(int look, EchoSpr *o, int n, int max)
{
    (void)look, (void)o, (void)max;
    return n;
}

// ---------------------------------------------------------------- a warp
// The refusals before the search (why = the reason; 0 = refused); *floorY = the floor under her
static int GtCanGo(const float pp[3], float *floorY, char *why, size_t nw)
{
    const BYTE *P = (const BYTE *)0x10A0F20;
    const DWORD stage = *(volatile DWORD *)0xFD5A90;
    const int mode = *(volatile const int *)(P + 0x214);
    float fl;
    if (stage == 1 || stage == 0x0A) return sprintf_s(why, nw, "Room 302"), 0;
    if (*(void *volatile *)0xFD5BA0 != (void *)P) return sprintf_s(why, nw, "the game is not running the player's own update"), 0;
    if (*(volatile int *)0x10A1914 || *(volatile int *)0xFD5BB0 || *(volatile int *)0x10835D8)
        return sprintf_s(why, nw, "the game holds the controls (an event, a door, a look)"), 0;
    // v3.49 GT349: never across a door transition or a cut-scene's start (CRASH_ANALYSIS.md)
    if (*(void *volatile *)0xFD5C3C) return sprintf_s(why, nw, "a door is in use"), 0;  // gGame.exit
    if (*(volatile int *)0xFD5AA0 || *(volatile int *)0xFD5AA4)
        return sprintf_s(why, nw, "a room change is pending (room %d:%d asked)", *(volatile int *)0xFD5AA0, *(volatile int *)0xFD5AA4), 0;
    if (*(volatile int *)0x10A1E98) return sprintf_s(why, nw, "a script holds the player's update"), 0;
    if (*(volatile int *)0xFD5C28) return sprintf_s(why, nw, "an interaction event runs"), 0;
    if (*(volatile int *)0x137F98C || *(volatile int *)0x137F990)
        return sprintf_s(why, nw, "the screen is fading (a door or a scene; level %d, to %d)", *(volatile int *)0x137F98C,
                         *(volatile int *)0x137F990), 0;
    // v3.43 REV343 GT343-002: [0xFD6C78] gRoomModels.drawn is NONZERO in ordinary play (0 = the room is not drawn: a
    // peep / look / load); the old test refused every attempt in play
    if (!*(volatile int *)0xFD6C78 || *(volatile int *)0xFD5BE8 || *(volatile int *)0x10A12FC)
        return sprintf_s(why, nw, "the room is not drawn, a peep, a room change or a move of the player is on"), 0;
    if (((int(__cdecl *)(void))0x463F50)()) return sprintf_s(why, nw, "a menu is opening"), 0;
    if (mode != 0) return sprintf_s(why, nw, "she is busy (mode %X: weapon raised, an attack, a hit, a dodge or a scripted state)", mode), 0;
    if (*(volatile const int *)(P + 0x220) || *(volatile const int *)(P + 0x228))
        return sprintf_s(why, nw, "she is hit or held (hit phase %d, grab %d)", *(volatile const int *)(P + 0x220), *(volatile const int *)(P + 0x228)), 0;
    {
        float q[3];
        memcpy(q, pp, sizeof q);
        q[1] -= 40.0f;
        if (!EchoFloorY(q, &fl)) return sprintf_s(why, nw, "no floor found under her"), 0;
        if (fabsf(fl - pp[1]) > 50.0f) return sprintf_s(why, nw, "she is not on the floor (%+.0f u: a fall?)", fl - pp[1]), 0;
    }
    *floorY = fl;
    return 1;
}
static int GtListMore(int *guard, int nf)  // GT343-004: 0 = stop (only a list longer than GT_ACTOR_MAX: an anomaly)
{
    if (++*guard <= GT_ACTOR_MAX && nf < GT_ACTOR_MAX) return 1;
    if (LogQuota(&g_gtQAn, 10)) LogAnomaly("ghost teleport", "the enemy list is longer than %d: the rest is not looked at", GT_ACTOR_MAX);
    return 0;
}
static const char *GtWhyList(const int *cnt, char *list, size_t nl)  // "reason n, reason n" of the refused spots
{
    int k, o = 0;
    list[0] = 0;
    for (k = 1; k < GTS_N; ++k)
        if (cnt[k] && o < (int)nl - 48) o += sprintf_s(list + o, nl - (size_t)o, "%s%s %d", o ? ", " : "", kGtWhy[k], cnt[k]);
    return list;
}
// ---------------------------------------------------------------- v3.50 TP350: through walls on the room's collision
// teleport_sim.h's world: No Clip's queries (noclip_world.h; game thread, its aligned buffers)
static int GtWFloor(void *c, float x, float yTop, float yBot, float z, float *fy) { return NwFloor(c, x, yTop, yBot, z, fy); }
static int GtWSphere(void *c, float x, float y, float z, float r) { (void)c; return NwSphereCount(x, y, z, r); }
static int GtWSolid(void *c, float x, float y, float z) { return NwSolid(c, x, y, z); }
static int GtWLine(void *c, const float a[3], const float b[3])  // 0x561CD0: the line enters solid (tree2, the event polygons)
{
    (void)c;
    g_nwLine[0] = a[0], g_nwLine[1] = a[1], g_nwLine[2] = a[2], g_nwLine[3] = 1.0f;
    g_nwLine[4] = b[0], g_nwLine[5] = b[1], g_nwLine[6] = b[2], g_nwLine[7] = 1.0f;
    return ((int(__cdecl *)(float *, float *))0x561CD0)(g_nwLine, g_nwPlane) != 0;
}
static const GtWorld g_gtWorld = { NULL, GtWFloor, GtWSphere, GtWLine, GtWSolid };
static int GtRayFree(void)  // a free mover ray (0x459490 / 0x458F00 / 0x454000 take one; echo.inc's rule)
{
    int k, n = 0;
    for (k = 0; k < 4; ++k) n |= *(const volatile int *)(0xFCEE40 + 0x30 * k) == 3;
    return n;
}
static DWORD GtRoomKeyNow(void) { return *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF); }
// The room's floor map (teleport_sim.h GtMap): begun at this room visit's first through-warp search (the room's box and
// door lines from GtRoomRead, every door's point a seed), her feet a seed at every search, `cells` more expanded now
static void GtMapGrow(int cells);
static void GtMapEnsure(const float pp[3], float herFloor, int cells)
{
    const DWORD key = GtRoomKeyNow();
    const int multi = g_gtHeight > 0.0f;  // v3.59 GT359: several floors a cell (GhostTeleportHeight on)
    const int fine = g_gtStairs != 0;     // v3.60 GT360: the flood climbs two risers in a cell's step (a steep flight)
    int k;
    if (key != g_gtMapKey || (g_gtMap.lv != NULL) != multi || g_gtMap.fine != fine) {  // (v3.59 GT359: the key turned on /
        g_gtMap.lv = multi ? &g_gtMapLv : NULL;                                        //  off: built again; v3.60 GT360: + Stairs)
        g_gtMap.fine = fine;
        GtMapBegin(&g_gtMap, g_gtBoxLo, g_gtBoxHi, g_gtExit, g_gtExitN);
        for (k = 0; k < g_gtExitN; ++k)  // every door's point on the room's side
            GtMapSeed(&g_gtMap, &g_gtWorld, g_gtExit[k].px, g_gtExit[k].y, g_gtExit[k].pz, GT_MAP_SEED_DY);
        g_gtMapKey = key, g_gtMapMs = 0.0, g_gtMapSaid = 0;
        if (LogQuota(&g_gtQMap, 200))
            LogV("ghost teleport: room %d:%d: the floor map begins (a grid of %d x %d cells of %.0f u on the room's box; %d of %d "
                 "door(s) seeded, %d without a floor there, %d inside collision)%s", *(volatile int *)0xFD5A90, *(volatile int *)0xFD5A94,
                 g_gtMap.nx, g_gtMap.ny, g_gtMap.cell, g_gtMap.seeds, g_gtExitN, g_gtMap.seedsNoFloor, g_gtMap.seedsBlocked,
                 g_gtMap.on ? "" : ": NO MAP (the box)");  // v3.52 TP352: + inside collision
    }
    if (!g_gtMap.on) return;
    GtMapSeed(&g_gtMap, &g_gtWorld, pp[0], herFloor, pp[2], GT_REACH_UP);  // where she stands is the room's floor
    GtMapGrow(cells);
}
static void GtMapGrow(int cells)  // up to `cells` more of this room's floor map (timed; its finish or overflow logged once)
{
    LARGE_INTEGER a, b, f;
    if (!g_gtMap.on || GtMapFinished(&g_gtMap) || g_gtMap.overflow || cells <= 0) return;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    GtMapRun(&g_gtMap, &g_gtWorld, cells);
    QueryPerformanceCounter(&b);
    g_gtMapMs += f.QuadPart ? (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)f.QuadPart : 0.0;
    if (g_gtMap.overflow && g_gtMapSaid < 3) {
        g_gtMapSaid = 3;
        if (LogQuota(&g_gtQAn, 10))
            LogAnomaly("ghost teleport", "room %d:%d: the floor map's queue overflowed at %d cells: spots it does not hold are "
                       "refused", *(volatile int *)0xFD5A90, *(volatile int *)0xFD5A94, g_gtMap.cells);
    } else if (GtMapFinished(&g_gtMap) && g_gtMapSaid < 2) {
        g_gtMapSaid = 2;
        if (LogQuota(&g_gtQMap, 200))
        {
            char lv[160];  // v3.59 GT359: the floors over another floor's cell, the parts of the room
            lv[0] = 0;
            if (g_gtMap.lv) {
                int k, roots = 0;
                for (k = 1; k <= g_gtMap.lv->nParts; ++k) roots += GtPartRoot(g_gtMap.lv, k) == k;
                sprintf_s(lv, sizeof lv, "; levels: %d cell(s) over another floor's, %d part(s) walkable apart of %d seed(s)%s",
                          g_gtMap.lvCells, roots, g_gtMap.lv->nParts, g_gtMap.lv->full ? ", the pool FULL (more floors not held)" : "");
            }
            LogV("ghost teleport: room %d:%d: the floor map is finished: %d cell(s) a route of the room reaches, from %d seed(s) "
                 "(%d without a floor); %.1f ms over %d run(s)%s; %d seed(s) inside collision refused%s", *(volatile int *)0xFD5A90,
                 *(volatile int *)0xFD5A94, g_gtMap.cells, g_gtMap.seeds, g_gtMap.seedsNoFloor, g_gtMapMs, g_gtMap.runs,
                 g_gtMap.unknown ? " (some queries could not answer: blocked)" : "", g_gtMap.seedsBlocked, lv);  // v3.52 TP352: + the seeds refused
        }
    }
}
// v3.52 TP352: the landing proof of every kind (teleport_sim.h GtLandProof on this room's floor map): GTS_OK, GTS_BODY,
// GTS_ROUTE, GTS_PENDING (the map is not finished) or GTS_PROOF (no map for this room: this search could not build one)
static int GtProveSpot(const float hp[3])
{
    static const int kWhy[GTP_N] = { GTS_OK, GTS_BODY, GTS_ROUTE, GTS_PENDING, GTS_PROOF };
    int r;
    if (!g_gtProofOk || g_gtMapKey != GtRoomKeyNow()) return GTS_PROOF;
    r = GtLandProof(&g_gtMap, &g_gtWorld, hp);
    return r >= 0 && r < GTP_N ? kWhy[r] : GTS_PROOF;
}
// v3.60 GT360: room to stand at the game's floor point hp (normal hn; both 16-byte aligned, as 0x458F00 takes them): its
// five rays 60 u apart on one plane (v3.43 .. v3.59, flat floor); on a step of this room's floor map (teleport_sim.h
// GtMapIsStep: a riser or a slope next to it) with GhostTeleportStairs on, the same test with a step of GT_STAIR_STAND_R
// (a tread of 40 u or more), and her footing round her feet (teleport_sim.h GtStepFooting: no drop beside her on the tree2
// floor: the small test alone no longer keeps her 60 u from an edge). g_gtStandStep = 1 when the step's test passed.
static int GtStandOk(float *hp, float *hn)
{
    g_gtStandStep = 0;
    if (((int(__cdecl *)(float *, float *, float, float))0x458F00)(hp, hn, 60.0f, 1.0f) == 2) return 1;
    if (!g_gtStairs || !g_gtProofOk || g_gtMapKey != GtRoomKeyNow() || !GtMapIsStep(&g_gtMap, hp)) return 0;
    if (!g_gtWorldOk || !NwHasTree2() || !GtStepFooting(&g_gtWorld, hp)) return 0;
    if (((int(__cdecl *)(float *, float *, float, float))0x458F00)(hp, hn, GT_STAIR_STAND_R, 1.0f) != 2) return 0;
    g_gtStandStep = 1;
    return 1;
}
static int GtThruOpenCb(void *c, const float p[3])  // could she walk straight to p?
{
    (void)c;
    return g_gtBoxOk && GtInBox(g_gtBoxLo, g_gtBoxHi, p) && GtThruOpen(&g_gtWorld, g_gtThruFrom, p);
}
// A sample past an obstacle: GTS_OK (out = the floor point) or why not. v3.49's spot rules from her own place without the
// line of sight (her feet g_gtThruFrom, on her floor), her body, the room's floor map
// v3.60 GT360: v3.59's GtThruLandCb (her level); GtThruLandCb below adds the steps at the sample's place
static int GtThruLandFlat(const float p[3], float out[3])
{
    __declspec(align(16)) float q[4], hp[4], hn[4];
    const float *from = g_gtThruFrom;
    int r;
    if (!GtClearOf(p, g_gtOthersP, g_gtNOthers)) return GTS_ENEMY;
    if (!g_gtBoxOk || !GtInBox(g_gtBoxLo, g_gtBoxHi, p)) return GTS_BOX;
    r = GtExitTest(g_gtExit, g_gtExitN, from, p);
    if (r != GTX_OK) return r == GTX_NEAR ? GTS_DOOR_NEAR : r == GTX_BEYOND ? GTS_DOOR_BEYOND : GTS_DOOR_CROSS;
    if (GtZoneBlocks(p)) return GTS_EVENT;  // the straight segment from her feet
    q[0] = p[0], q[1] = from[1] - GT_REACH_LOW, q[2] = p[2], q[3] = 1.0f;
    if (!((int(__cdecl *)(float *))0x46F700)(q)) return GTS_WALL;
    if ((r = GtFloorHit(q, hp, hn)) < 0) return GTS_RAY;
    if (!r) return GTS_FLOOR;
    if (fabsf(hp[1] - from[1]) > GT_FLOOR_TOL) return GTS_LEDGE;
    if (!GtStandOk(hp, hn)) return GTS_ROOM;  // v3.60 GT360: (was 0x458F00(hp, hn, 60, 1) == 2)
    if (GtArea(hp) != g_gtAreaHer) return GTS_AREA;
    if (!GtInBox(g_gtBoxLo, g_gtBoxHi, hp) || !(hp[1] >= g_gtBoxLo[1] && hp[1] <= g_gtBoxHi[1])) return GTS_BOX;
    r = GtExitTest(g_gtExit, g_gtExitN, from, hp);
    if (r != GTX_OK) return r == GTX_NEAR ? GTS_DOOR_NEAR : r == GTX_BEYOND ? GTS_DOOR_BEYOND : GTS_DOOR_CROSS;
    if (GtZoneBlocks(hp)) return GTS_EVENT;
    out[0] = hp[0], out[1] = hp[1], out[2] = hp[2];
    return GtProveSpot(hp);  // v3.52 TP352: the one landing proof (was: GtBodyFree, then GtMapHas here)
}
// v3.60 GT360: the level landing's rules (GtLvLandEx, below); link: GT_LK_LEVEL = walkable from her place required (GT359),
// GT_LK_WALK = the walk onto the stairs is the route (no link, no sub-area), GT_LK_STEP = through walls onto a step
// (walkable from her place on a map with several floors a cell, else her sub-area)
enum { GT_LK_LEVEL = 0, GT_LK_WALK = 1, GT_LK_STEP = 2 };
static int GtLvLandEx(const float c[3], float out[3], int link);
// v3.60 GT360: a sample past an obstacle: at her level as v3.59; when her level has no floor there (in a wall: the sample is
// under a step; no floor; another level), the floor map's steps at that place within GT_STAIR_THRU_DY of her floor,
// nearest in height first (teleport_sim.h GtStairFloorsAt), each proven by the level landing's rules (GT_LK_STEP)
static int GtThruLandCb(void *c, const float p[3], float out[3])
{
    float fy[4];
    int r, n, k, rs;
    (void)c;
    r = GtThruLandFlat(p, out);
    if ((r != GTS_WALL && r != GTS_FLOOR && r != GTS_LEDGE) || !g_gtStairs || !g_gtProofOk || g_gtMapKey != GtRoomKeyNow())
        return r;
    n = GtStairFloorsAt(&g_gtMap, p[0], p[2], g_gtThruFrom[1], fy, 4);
    for (k = 0; k < n; ++k) {
        const float s[3] = { p[0], fy[k], p[2] };
        if ((rs = GtLvLandEx(s, out, GT_LK_STEP)) == GTS_OK || rs == GTS_PENDING) return rs;
        r = rs;  // (the step's own reason: the log says why the stairs there were refused)
    }
    return r;
}
// 1 = *pl holds a spot past an obstacle (kind 2), 2 = one the map does not hold yet (at the press only), 0 = none (tw why)
static int GtThruFind(const float pp[3], float herFloor, float yaw, GtPlan *pl, int atWarp, char *tw, size_t ntw)
{
    GtThruFns fn;
    GtThru t;
    int cnt[GTS_N], nObst = 0, r;
    char list[200];
    tw[0] = 0;
    if (!g_gtThruOn || !g_gtWorldOk)
        return _snprintf_s(tw, ntw, _TRUNCATE, "through walls off%s", g_gtThruOn ? " (its queries are not stock)" : ""), 0;
    if (!NwHasTree2()) return _snprintf_s(tw, ntw, _TRUNCATE, "through walls: the room has no solid map"), 0;
    if (!GtRayFree()) return _snprintf_s(tw, ntw, _TRUNCATE, "through walls: no free mover ray now"), 0;
    g_gtThruFrom[0] = pp[0], g_gtThruFrom[1] = herFloor, g_gtThruFrom[2] = pp[2];
    // v3.52 TP352: the room's floor map is begun / grown by GtFind for every kind (GtMapEnsure there), not here
    memset(cnt, 0, sizeof cnt);
    memset(&t, 0, sizeof t);
    fn.ctx = NULL, fn.open = GtThruOpenCb, fn.land = GtThruLandCb, fn.pending = atWarp ? 0 : GTS_PENDING;
    r = GtThruSearch(&fn, g_gtThruFrom, yaw, g_gtFwd, &t, cnt, GTS_N, &nObst);
    if (r) {
        pl->kind = 2, pl->yaw = t.yaw, pl->d = t.d, pl->ray = t.ray, pl->kObst = t.kObst, pl->dObst = t.dObst;
        pl->refusedBefore = t.refused, pl->pending = r == 2;
        memcpy(pl->at, t.at, sizeof pl->at);
        return r;
    }
    _snprintf_s(tw, ntw, _TRUNCATE, "through walls: %d of %d ray(s) met an obstacle within %.0f u%s%s; the room's floor map %d "
                "cell(s)%s", nObst, GT_FAN_N, g_gtFwd, nObst ? ", past it: " : "", nObst ? (GtWhyList(cnt, list, sizeof list)[0] ?
                list : "nothing to try") : "", g_gtMap.cells, GtMapFinished(&g_gtMap) ? "" : " (not finished)");
    return 0;
}
// ---------------------------------------------------------------- v3.59 GT359: up or down a level (teleport_sim.h)
// A candidate on another level (its cell's centre on that floor): GTS_OK (out = the floor point) or why not. The
// through-warp's rules at the candidate's level from her feet g_gtThruFrom (no line of sight: the warp passes the floor
// between): clear of the enemies at that height, the room's box with its height, the door lines at the landing's level
// and her own on the way (GtExitTestLv), the walk-in zones on the straight path from her feet, not inside geometry, the
// game's floor ray at that level and room to stand, the landing proof (her body, on the floor map), and walkable from
// where she stands (GtMapLinked; it stands in for the sub-area test: a part of the room she walks to is this room)
// v3.60 GT360: GtLvLandEx: + link (GT_LK_*: the stairs' landings use the same rules), room to stand by GtStandOk (on a
// step its smaller test)
static int GtLvLandEx(const float c[3], float out[3], int link)
{
    __declspec(align(16)) float q[4], hp[4], hn[4];
    const float *from = g_gtThruFrom;
    int r;
    if (!GtClearOfAt(c, g_gtOthersP, g_gtNOthers)) return GTS_ENEMY;
    if (!g_gtBoxOk || !GtInBox(g_gtBoxLo, g_gtBoxHi, c) || !(c[1] >= g_gtBoxLo[1] && c[1] <= g_gtBoxHi[1])) return GTS_BOX;
    r = GtExitTestLv(g_gtExit, g_gtExitN, from, c);
    if (r != GTX_OK) return r == GTX_NEAR ? GTS_DOOR_NEAR : r == GTX_BEYOND ? GTS_DOOR_BEYOND : GTS_DOOR_CROSS;
    if (GtZoneBlocks(c)) return GTS_EVENT;
    q[0] = c[0], q[1] = c[1] - GT_REACH_LOW, q[2] = c[2], q[3] = 1.0f;
    if (!((int(__cdecl *)(float *))0x46F700)(q)) return GTS_WALL;
    if ((r = GtFloorHit(q, hp, hn)) < 0) return GTS_RAY;
    if (!r) return GTS_FLOOR;
    if (fabsf(hp[1] - c[1]) > GT_FLOOR_TOL) return GTS_LEDGE;
    if (!GtStandOk(hp, hn)) return GTS_ROOM;  // v3.60 GT360: (was 0x458F00(hp, hn, 60, 1) == 2)
    if (!GtInBox(g_gtBoxLo, g_gtBoxHi, hp) || !(hp[1] >= g_gtBoxLo[1] && hp[1] <= g_gtBoxHi[1])) return GTS_BOX;
    r = GtExitTestLv(g_gtExit, g_gtExitN, from, hp);
    if (r != GTX_OK) return r == GTX_NEAR ? GTS_DOOR_NEAR : r == GTX_BEYOND ? GTS_DOOR_BEYOND : GTS_DOOR_CROSS;
    if (GtZoneBlocks(hp)) return GTS_EVENT;
    out[0] = hp[0], out[1] = hp[1], out[2] = hp[2];
    if ((r = GtProveSpot(hp)) != GTS_OK) return r;
    if (link == GT_LK_WALK) return GTS_OK;  // v3.60 GT360: walked there by her own rules (GtStairCands): the route itself
    if (link == GT_LK_STEP && !g_gtMap.lv)  // v3.60 GT360: one floor a cell (GhostTeleportHeight 0): v3.59's sub-area rule
        return GtArea(hp) == g_gtAreaHer ? GTS_OK : GTS_AREA;
    r = GtMapLinked(&g_gtMap, &g_gtWorld, from, hp);
    return r == GTL_LINKED ? GTS_OK : r == GTL_PENDING ? GTS_PENDING : r == GTL_APART ? GTS_APART : GTS_PROOF;
}
static int GtLvLand(const float c[3], float out[3]) { return GtLvLandEx(c, out, GT_LK_LEVEL); }  // v3.59 GT359's
// v3.61 GX361: the edge she faces, for the log lines: "over the edge she faces (a void from N u ahead, V u of it read, over
// a floor D u below[, her own level again A u ahead: a gap, after the flat warps])"
static const char *GtEdgeSay(const GtEdge *e, char *b, size_t nb)
{
    char gap[96];
    gap[0] = 0;
    if (e->kind == GTE_GAP)
        _snprintf_s(gap, sizeof gap, _TRUNCATE, ", her own level again %.0f u ahead: a gap, after the flat warps", e->across);
    _snprintf_s(b, nb, _TRUNCATE, "over the edge she faces (a void from %.0f u ahead, %.0f u of it read, over a floor %.0f u "
                "below%s)", e->at, e->voidLen, e->drop, gap);
    return b;
}
// The landing on another level along her aim. 1 = *pl holds it (kind 4), 2 = the best one is not known yet (at the press
// only: the fade starts, the warp decides; nothing worse is taken before it), 0 = none: lw says why when she faces up /
// down the stairs ("" when the floor ahead is flat or the height is off: the flat warp as v3.58)
// v3.61 GX361: + the edge she faces (GtAimEdge, [Gameplay] GhostTeleportEdge): a drop is aiming down; late 0 = the search's
// first try (a stairs aim or a drop), late 1 = after the flat warps found nothing (a gap: her own level again past the void)
static int GtLevelFind(const float pp[3], float herFloor, float yaw, GtPlan *pl, int atWarp, char *lw, size_t nlw, int late)
{
    static GtLvCand cand[GT_LV_KEEP];  // (game thread only)
    const float from[3] = { pp[0], herFloor, pp[2] };
    int cnt[GTS_N], aim, n, found, k, tests = 0, r;
    float rise, dist;
    char list[200], ew[160];
    GtEdge edge;
    lw[0] = 0;
    if (!(g_gtHeight > 0.0f) || !g_gtMap.lv || !g_gtMap.on || !g_gtProofOk || g_gtMapKey != GtRoomKeyNow() || !(g_gtFwd > 0.0f))
        return 0;
    aim = GtAimLevel(&g_gtWorld, from, yaw, &rise, &dist);
    pl->lvRise = rise, pl->lvRiseD = dist;
    memset(&edge, 0, sizeof edge);
    if (!aim && g_gtEdge) GtAimEdge(&g_gtWorld, &g_gtMap, from, yaw, rise, dist, g_gtHeight, &edge);  // v3.61 GX361
    if (late) {  // v3.61 GX361: the gap's turn (the flat warps found nothing)
        if (aim || edge.kind != GTE_GAP) return 0;
        aim = -1;
    } else if (!aim) {
        if (edge.kind != GTE_DROP) return 0;  // flat ahead (no drop she faces): v3.58's warp
        aim = -1;
    } else {
        edge.kind = GTE_NONE;  // (a flight she faces: v3.59's aim)
    }
    pl->lvAim = aim;
    pl->lvEdge = edge;
    if (edge.kind != GTE_NONE)  // v3.61 GX361: the floors past the edge (short of the far side of a gap)
        n = GtLevelCandsMin(&g_gtMap, from, yaw, aim, g_gtHeight, edge.kind == GTE_GAP ? edge.across : g_gtFwd, edge.at, cand,
                            GT_LV_KEEP, &found, g_gtStairs != 0);
    else
        n = GtLevelCandsEx(&g_gtMap, from, yaw, aim, g_gtHeight, g_gtFwd, cand, GT_LV_KEEP, &found, g_gtStairs != 0);  // v3.60 GT360
    pl->lvFound = found;
    memcpy(g_gtThruFrom, from, sizeof g_gtThruFrom);
    memset(cnt, 0, sizeof cnt);
    for (k = 0; k < n && tests < GT_LV_TESTS; ++k) {
        float out[3];
        ++tests;
        if (!GtRayFree()) {  // (GtFloorHit needs a free mover ray: none now = not known; at the warp: refused)
            r = GTS_RAY;
        } else {
            r = GtLvLand(cand[k].at, out);
        }
        if (r == GTS_OK || (r == GTS_PENDING && !atWarp)) {
            pl->kind = 4, pl->yaw = yaw, pl->pending = r == GTS_PENDING, pl->lvTried = tests, pl->refusedBefore = tests - 1;
            pl->stStand = g_gtStandStep;  // v3.60 GT360: (its room to stand by a step's test)
            memcpy(pl->at, out, sizeof pl->at);
            pl->d = sqrtf((out[0] - pp[0]) * (out[0] - pp[0]) + (out[2] - pp[2]) * (out[2] - pp[2]));
            pl->lvDy = herFloor - out[1];
            return r == GTS_OK ? 1 : 2;
        }
        if (r > 0 && r < GTS_N) ++cnt[r];
    }
    pl->lvTried = tests;
    if (edge.kind != GTE_NONE)  // v3.61 GX361
        GtEdgeSay(&edge, ew, sizeof ew);
    else
        _snprintf_s(ew, sizeof ew, _TRUNCATE, "the floor the way she faces %s %.0f u in %.0f u", aim > 0 ? "rises" : "falls",
                    fabsf(rise), dist);
    _snprintf_s(lw, nlw, _TRUNCATE, "%s a level (%s): %d floor cell(s) %.0f .. %.0f u %s hers within %.0f u on the room's floor "
                "map (%d level cell(s) in it)%s%s", aim > 0 ? "up" : "down", ew, found, GT_LV_MIN, g_gtHeight,
                aim > 0 ? "above" : "below", edge.kind == GTE_GAP ? edge.across : g_gtFwd, g_gtMap.lvCells, tests ? ", tested " : "",
                tests ? GtWhyList(cnt, list, sizeof list) : "");  // v3.61 GX361: ew (was the floor's rise only)
    return 0;
}
// No landing on another level was proven though she faced up / down the stairs: the flat warp. Said once a room visit
// (LogV), the rest per tick (the brief's item 3: "keep the flat warp there and log it once")
static void GtLvSay(const char *lw)
{
    const DWORD key = GtRoomKeyNow();
    if (!lw[0]) return;
    if (key != g_gtLvSaid && LogQuota(&g_gtQLv, 100)) {
        g_gtLvSaid = key;
        LogV("ghost teleport: room %d:%d: no landing on another level is proven here (%s): the flat warp", (int)(key >> 16),
             (int)(key & 0xFFFF), lw);
    } else {
        LogT("ghost teleport: no landing on another level (%s): the flat warp", lw);
    }
}
// ---------------------------------------------------------------- v3.60 GT360: onto the stairs (teleport_sim.h)
// The walk onto the stairs along her aim. 1 = *pl holds it (kind 5), 2 = the best one is not known yet (at the press only:
// the fade starts, the warp decides; nothing worse is taken before it), 0 = none: sw says why when the walk met floor off
// her level ("" when it stayed on her level, or the key is off: the flat warps as v3.59)
static int GtStairFind(const float pp[3], float herFloor, float yaw, GtPlan *pl, int atWarp, char *sw, size_t nsw)
{
    static GtStCand cand[GT_ST_KEEP];  // (game thread only)
    const float from[3] = { pp[0], herFloor, pp[2] };
    int cnt[GTS_N], n, found, k, tests = 0, r;
    float reach, rise;
    char list[200];
    sw[0] = 0;
    if (!g_gtStairs || !g_gtMap.on || !g_gtProofOk || g_gtMapKey != GtRoomKeyNow() || !(g_gtFwd > 0.0f)) return 0;
    n = GtStairCands(&g_gtWorld, from, yaw, g_gtFwd, g_gtExit, g_gtExitN, cand, GT_ST_KEEP, &found, &reach, &rise);
    pl->stFound = found, pl->stFar = reach, pl->stRise = rise;
    if (!found) return 0;  // (the walk stayed on her level, or met a wall first: the warps through walls / ahead)
    memcpy(g_gtThruFrom, from, sizeof g_gtThruFrom);
    memset(cnt, 0, sizeof cnt);
    for (k = 0; k < n && tests < GT_ST_TESTS; ++k) {
        float out[3];
        // (the pure rules first, not counted as a test: an enemy there, a walk-in zone on the way; GtLvLandEx repeats them)
        if (!GtClearOfAt(cand[k].at, g_gtOthersP, g_gtNOthers)) {
            ++cnt[GTS_ENEMY];
            continue;
        }
        if (GtZoneBlocks(cand[k].at)) {
            ++cnt[GTS_EVENT];
            continue;
        }
        ++tests;
        r = !GtRayFree() ? GTS_RAY : GtLvLandEx(cand[k].at, out, GT_LK_WALK);  // (no free mover ray: not now)
        if (r == GTS_OK || (r == GTS_PENDING && !atWarp)) {
            pl->kind = 5, pl->yaw = yaw, pl->pending = r == GTS_PENDING, pl->stTried = tests, pl->refusedBefore = tests - 1;
            pl->stStand = g_gtStandStep, pl->stRay = cand[k].ray;
            memcpy(pl->at, out, sizeof pl->at);
            pl->d = sqrtf((out[0] - pp[0]) * (out[0] - pp[0]) + (out[2] - pp[2]) * (out[2] - pp[2]));
            return r == GTS_OK ? 1 : 2;
        }
        if (r > 0 && r < GTS_N) ++cnt[r];
    }
    pl->stTried = tests;
    _snprintf_s(sw, nsw, _TRUNCATE, "onto the stairs: %d step(s) off her level walked within %.0f u (the floor %s %.0f u at most), "
                "tested %d: %s", found, reach, rise >= 0.0f ? "rises" : "falls", fabsf(rise), tests, GtWhyList(cnt, list, sizeof list));
    return 0;
}
// No step was proven though the walk met some: the warps through walls / ahead. Said once a room visit (LogV), then LogT
static void GtStSay(const char *sw)
{
    const DWORD key = GtRoomKeyNow();
    if (!sw[0]) return;
    if (key != g_gtStSaid && LogQuota(&g_gtQSt, 100)) {
        g_gtStSaid = key;
        LogV("ghost teleport: room %d:%d: no landing on the stairs is proven here (%s): the warps through walls / ahead",
             (int)(key >> 16), (int)(key & 0xFFFF), sw);
    } else {
        LogT("ghost teleport: no landing on the stairs (%s)", sw);
    }
}
// ---------------------------------------------------------------- v3.51 TP351: the faced enemy must be in the open
// The line test's collision (teleport_sim.h GtFoeSight): the through-warp's tree2 queries (0x561CD0 line, 0x561CB0 inside
// solid) when they are stock and the room has a solid map; else the mover line 0x454000 (EchoClear, v3.43's spot test;
// it takes a free mover ray: none = cannot answer = skipped) without the inside-solid test
static int GtWLineMover(void *c, const float a[3], const float b[3]) { (void)c; return !GtRayFree() ? -1 : !EchoClear(a, b); }
static int GtWSolidNone(void *c, float x, float y, float z) { (void)c, (void)x, (void)y, (void)z; return 0; }
static const GtWorld g_gtWorldMover = { NULL, GtWFloor, GtWSphere, GtWLineMover, GtWSolidNone };
// A victim or story ghost (types 0B .. 0E) in its wall state: the ghost framework's own wall portal is open (GhostWork =
// work + 0x28, its +0x3C = the enemy's task, +0x50 the portal's work that HauntingGhostObjectOpen 0x482B70 makes and
// HauntingGhostObjectClose 0x482C90 drops; the portal's +0xEC open 0 .. 1, KB 113; fadein.inc FiGhostPortal reads the same).
// Not the arriving placeholder (task 0x486030: no ghost block there).
static int GtFoeInWall(const GtFoe *f)
{
    const BYTE *g, *pw;
    float open;
    // v3.51 TP351-001 (Codex): Richard (0F) too; a ghost without the shared GhostWork layout fails the +0x3C check below
    if (f->type < 0x0B || f->type > 0x0F || *(const DWORD *)(f->t + 0x404) == 0x486030) return 0;
    g = *(const BYTE *const *)(f->w + 0x28);
    if ((ULONG_PTR)g < 0x10000 || *(const BYTE *const *)(g + 0x3C) != f->t) return 0;
    pw = *(const BYTE *const *)(g + 0x50);
    if ((ULONG_PTR)pw < 0x10000) return 0;
    open = *(const float *)(pw + 0xEC);
    return _finite(open) && open > 0.02f;
}
// GtPickFacedVia's test of a pick: in this room (v3.50: not beyond a door line, inside the box), then (v3.51) in the open
typedef struct { GtFoe *foe; const GtCand *cand; float her[3]; int *cnt; GtPlan *pl; const GtWorld *w; } GtFaceCtx;
static int GtFaceTest(void *ctx, int i)
{
    GtFaceCtx *x = (GtFaceCtx *)ctx;
    GtFoe *f = &x->foe[i];
    float e[3], fq[3];
    int v;
    memcpy(e, f->pos, sizeof e);
    e[1] -= 40.0f;
    if (!EchoFloorY(e, &f->floorY)) f->floorY = f->pos[1];
    fq[0] = f->pos[0], fq[1] = f->floorY, fq[2] = f->pos[2];
    if (GtExitTest(g_gtExit, g_gtExitN, NULL, fq) == GTX_BEYOND || !GtInBox(g_gtBoxLo, g_gtBoxHi, fq)) {
        ++x->cnt[GTS_FOE_DOOR];
        return 1;
    }
    if (g_gtBehindColl) return 0;  // [Gameplay] GhostTeleportBehindCollision 1: v3.50's rule
    if ((v = GtFoeSight(x->w, x->her, fq, GtFoeInWall(f))) == GTV_CLEAR) return 0;
    if (!x->pl->nSkip++)
        x->pl->skipWhy = v, x->pl->skipType = f->type & 0xFF, x->pl->skipD = x->cand[i].d, x->pl->skipAng = x->cand[i].ang / GT_DEG;
    LogT("ghost teleport: type %02X %.0f u, %.0f degrees off her facing: behind collision (%s): not the enemy she faces",
         f->type & 0xFF, x->cand[i].d, x->cand[i].ang / GT_DEG, kGtSightWhy[v]);
    return 2;
}
// "; N enemy(ies) in the cone skipped: behind collision (the first: why; type XX N u, N degrees off)", or ""
static const char *GtSkipSay(const GtPlan *pl, char *b, size_t nb)
{
    b[0] = 0;
    if (pl->nSkip > 0)
        _snprintf_s(b, nb, _TRUNCATE, "; %d enemy(ies) in the cone skipped: behind collision (the first: %s; type %02X %.0f u, "
                    "%.0f degrees off)", pl->nSkip, kGtSightWhy[pl->skipWhy >= 0 && pl->skipWhy < GTV_N ? pl->skipWhy : GTV_UNKNOWN],
                    pl->skipType, pl->skipD, pl->skipAng);
    return b;
}
static void GtSkipCount(const GtPlan *pl)  // the try's decision was made: the room visit counts its skips
{
    if (pl->nSkip > 0) g_gtRoomSkip += pl->nSkip, ++g_gtRoomSkipTries;
}
// v3.44 GT344 (was v3.43's GtTry without the move): the target now. 1 = *pl holds it; 0 = why says why not
// v3.50 TP350: *kind = the refusal's kind (GTN_*); atWarp: the end of the fade-out (a through-spot must be proven); the
// long texts are cut to the buffer (_TRUNCATE: a sprintf_s overflow would end the game)
static int g_gtFindRead;  // v3.52 TP352: this search read the room's edges and zones and she is in none (GtFind's free)
static float g_gtFoeAt[GT_ACTOR_MAX][3];  // v3.52 TP352: every enemy's place at this search (GtFreeOkCb)
static int g_gtFoeN;
static int GtFindLanding(const float pp[3], float herFloor, GtPlan *pl, char *why, size_t nw, int atWarp, int *kind)
{
    static GtFoe foe[GT_ACTOR_MAX];  // GT343-004 (game thread only; static: 3 KB less stack per call)
    static GtCand cand[GT_ACTOR_MAX];
    static float others[GT_ACTOR_MAX][3];
    const float yaw = *(volatile const float *)0x10A0FC4;  // gPlayer[0].rot.y
    int nf = 0, no, k, guard = 0, cnt[GTS_N], faced;
    const BYTE *t = NULL;
    char list[240];
    memset(pl, 0, sizeof *pl);
    *kind = GTN_NONE;
    // GT343-004: the whole list, every actor kept (GT_ACTOR_MAX only bounds a broken list): a nearer one late in the
    // list (Enemy Copies) is never dropped
    while ((t = DpNext(t)) != NULL && GtListMore(&guard, nf)) {  // this room's enemies
        BYTE *w;
        float *hp;
        int type;
        const BYTE *ww = *(const BYTE *const *)(t + 0x408);
        GtFoe *f = &foe[nf];
        if (!ww) continue;
        memcpy(f->pos, ww, 12);
        if (!EchoF3(f->pos)) continue;
        f->t = t, f->w = ww, f->type = *(const int *)(ww + 0x20);
        cand[nf].ok = EchoHittable(t, &w, &hp, &type) && !EchoIsDown(t);
        cand[nf].d = sqrtf((f->pos[0] - pp[0]) * (f->pos[0] - pp[0]) + (f->pos[2] - pp[2]) * (f->pos[2] - pp[2]));
        cand[nf].dy = f->pos[1] - pp[1];
        cand[nf].ang = GtOffFacing(pp, yaw, f->pos), cand[nf].skip = 0;  // v3.50 TP350
        {
            const BYTE *hb = *(const BYTE *const *)(ww + 0x38);  // the mover's HitBody: +0x10 its bounding radius
            const float rr = hb ? *(const float *)(hb + 0x10) : 40.0f;
            f->rad = _finite(rr) ? EchoClampF(rr, 20.0f, 90.0f) : 40.0f;
        }
        ++nf;
    }
    // v3.50 TP350 A2: only the standing enemy she faces (teleport_sim.h GtPickFaced), never the nearest elsewhere
    faced = _finite(yaw) ? GtPickFaced(cand, nf, g_gtRange, g_gtCone) : -1;
    for (k = 0; k < nf; ++k) memcpy(g_gtFoeAt[k], foe[k].pos, 12);  // v3.52 TP352
    g_gtFoeN = nf;
    memset(cnt, 0, sizeof cnt);
    if ((k = GtRoomRead(pp)) != GTB_OK)  // GT343-001: the room's door lines and box; GT343-001c: complete, else no warp
        return *kind = GTN_EDGES, _snprintf_s(why, nw, _TRUNCATE, "the room's edges are not known (%s; room %d, %d of %d exit(s) "
                                              "read): no same-room check, no warp", kGtBoundsWhy[k], *(volatile const int *)0xFD5A94,
                                              g_gtExitN, g_gtExitAsked), 0;
    // v3.49 GT349: the walk-in event zones (fail closed: a list that cannot be read whole = no warp)
    memcpy(g_gtHerAt, pp, sizeof g_gtHerAt);
    if ((k = GtZonesRead()) != 0)
        return *kind = GTN_ZONES, _snprintf_s(why, nw, _TRUNCATE, "the room's event zones are not known (%s): no warp", k == 1 ?
                                              "the event object list is broken or longer than 512" : "more than 64 walk-in zones"), 0;
    GtZonesSay();
    // v3.49 GT349-001: she stands inside a walk-in zone whose event has not started (she may have run in during the
    // fade-out): it fires first; no warp out of it (at the press and again at the end of the fade-out)
    if ((k = GtZonesInside(g_gtZone, g_gtZoneN, pp)) >= 0)
        return *kind = GTN_INZONE, _snprintf_s(why, nw, _TRUNCATE, "inside an event's trigger zone (key %03X, not fired yet): no "
                                               "warp out of it", g_gtZoneKey[k] & 0xFFF), 0;
    // v3.52 TP352 (a): the landing proof's floor map for every kind (was: the through-warp's only, in GtThruFind); no solid
    // map or its queries not stock: no landing is proven (GtProveSpot: GTS_PROOF)
    g_gtProofOk = g_gtWorldOk && NwHasTree2();
    if (g_gtProofOk) GtMapEnsure(pp, herFloor, GT_MAP_PRESS);
    g_gtFindRead = 1;
    if (faced < 0 && !(g_gtFwd > 0.0f))  // (v3.52 TP352: after the room's reads, was before them)
        return _snprintf_s(why, nw, _TRUNCATE, "no standing enemy she faces within %.0f u (+-%.0f degrees; %d enemies in the room)",
                           g_gtRange, g_gtCone, nf), 0;
    // v3.50 TP350: the faced enemy must stand in this room (GT343-001: not beyond one of its door lines; inside its box);
    // v3.51 TP351: and in the open (no collision between her and it: GtFoeSight); else the next one in the cone
    if (faced >= 0) {
        GtFaceCtx fc;
        fc.foe = foe, fc.cand = cand, fc.cnt = cnt, fc.pl = pl;
        fc.her[0] = pp[0], fc.her[1] = herFloor, fc.her[2] = pp[2];
        fc.w = g_gtWorldOk && NwHasTree2() ? &g_gtWorld : &g_gtWorldMover;
        faced = GtPickFacedVia(cand, nf, g_gtRange, g_gtCone, GtFaceTest, &fc);
    }
    if (faced < 0) {  // v3.44 GT344 (c): no standing enemy she faces: the way she faces (v3.50 TP350: through walls first)
        const float from[3] = { pp[0], herFloor, pp[2] };
        const int n = GtFwdTries(g_gtFwd);
        char tw[400], sk[224], lw[320], sw[320], lw2[320];  // v3.59 GT359: + lw (up / down a level)  // v3.60 GT360: + sw (the stairs)  // v3.61 GX361: + lw2 (a gap's turn)
        int r;
        GtSkipSay(pl, sk, sizeof sk);  // v3.51 TP351
        if (!_finite(yaw))
            return *kind = GTN_AHEAD, _snprintf_s(why, nw, _TRUNCATE, "no standing enemy she faces and her facing is not a number"), 0;
        if (!(g_gtFwd > 0.0f))  // v3.51 TP351: the enemies in the cone were skipped and the warp ahead is off
            return *kind = GTN_FACED, _snprintf_s(why, nw, _TRUNCATE, "no standing enemy she faces in this room and in the open, and "
                                                  "the warp ahead is off ([Gameplay] GhostTeleportForward 0; %d beyond a door line%s)",
                                                  cnt[GTS_FOE_DOOR], sk), 0;
        for (k = 0; k < nf; ++k) memcpy(others[k], foe[k].pos, 12);
        g_gtOthersP = (const float (*)[3])others, g_gtNOthers = nf;
        // v3.59 GT359: facing up / down the stairs: a landing on another level first; none proven: the flat warp below
        if (GtLevelFind(pp, herFloor, yaw, pl, atWarp, lw, sizeof lw, 0) != 0) return 1;  // (pl->pending = r == 2)  // v3.61 GX361: + late 0
        GtLvSay(lw);
        // v3.60 GT360: the walk onto the stairs (steps / a ramp off her level along her aim); none proven: the warps below
        if (GtStairFind(pp, herFloor, yaw, pl, atWarp, sw, sizeof sw) != 0) return 1;  // (pl->pending = r == 2)
        GtStSay(sw);
        if ((r = GtThruFind(pp, herFloor, yaw, pl, atWarp, tw, sizeof tw)) != 0) return 1;  // (pl->pending = r == 2)
        for (k = 0; k < n; ++k) {
            float c[3];
            int rr;
            GtFwdCand(from, yaw, g_gtFwd, k, c);
            // v3.52 TP352: + the landing proof (at the press a spot the unfinished map does not hold yet starts the fade)
            if ((rr = GtSpotTest(from, g_gtAreaHer, c, (const float (*)[3])others, nf, pl->at)) != GTS_OK &&
                !(rr == GTS_PENDING && !atWarp)) {
                ++cnt[rr];
                continue;
            }
            pl->kind = 1, pl->yaw = yaw, pl->tries = k + 1, pl->nTries = n, pl->pending = rr == GTS_PENDING;
            pl->d = sqrtf((pl->at[0] - pp[0]) * (pl->at[0] - pp[0]) + (pl->at[2] - pp[2]) * (pl->at[2] - pp[2]));
            return 1;
        }
        // v3.61 GX361: a gap she faces (her own level again past a void over a lower floor): the flat warps found nothing, so
        // down a level past the edge
        if (GtLevelFind(pp, herFloor, yaw, pl, atWarp, lw2, sizeof lw2, 1) != 0) return 1;  // (pl->pending = r == 2)
        GtLvSay(lw2);
        *kind = GTN_AHEAD;
        return _snprintf_s(why, nw, _TRUNCATE, "no free floor ahead of her in this room (no standing enemy she faces within %.0f u%s; %d "
                           "tries from %.0f down to %.0f u, %d door line(s): %s; %s%s%s%s%s%s%s)", g_gtRange, sk, n, g_gtFwd, GtFwdDist(g_gtFwd, n - 1),
                           g_gtExitN, GtWhyList(cnt, list, sizeof list), tw, lw[0] ? "; " : "", lw, sw[0] ? "; " : "", sw,
                           lw2[0] ? "; " : "", lw2), 0;  // v3.51 TP351: + sk  // v3.59 GT359: + lw  // v3.60 GT360: + sw  // v3.61 GX361: + lw2
    }
    {   // v3.50 TP350 A2: behind the faced enemy only (v3.43's spot rings; its floor read above)
        GtFoe *f = &foe[faced];
        __declspec(align(16)) float q[4];
        float back[2], fq[3];
        int j, s, fromFace;
        fq[0] = f->pos[0], fq[1] = f->floorY, fq[2] = f->pos[2];
        memcpy(q, ((const float *(__cdecl *)(const BYTE *))0x45CE10)(f->t), 16);
        fromFace = GtBackDir(q, f->pos, pp, back);
        for (j = 0, no = 0; j < nf; ++j)
            if (j != faced) memcpy(others[no++], foe[j].pos, 12);
        for (s = 0; s < GT_SPOT_N; ++s) {
            float c[3];
            int r;
            GtSpotCand(fq, back, f->rad, s, c);
            // v3.52 TP352: + the landing proof (D4: warp 129's spot 2 stood in the wall's reach of her body)
            if ((r = GtSpotTest(fq, GtArea(f->pos), c, (const float (*)[3])others, no, pl->at)) != GTS_OK &&
                !(r == GTS_PENDING && !atWarp)) {
                ++cnt[r];
                continue;
            }
            pl->pending = r == GTS_PENDING;
            pl->kind = 0, pl->type = f->type & 0xFF, pl->foe = 1, pl->np = 1, pl->spot = s, pl->fromFace = fromFace;
            pl->yaw = GtFaceYaw(pl->at, f->pos), pl->d = cand[faced].d;
            pl->gap = sqrtf((pl->at[0] - f->pos[0]) * (pl->at[0] - f->pos[0]) + (pl->at[2] - f->pos[2]) * (pl->at[2] - f->pos[2]));
            pl->ang = cand[faced].ang / GT_DEG, pl->nCone = GtConeCount(cand, nf, g_gtRange, g_gtCone);
            return 1;
        }
        *kind = GTN_FACED;
        {
            char sk[224];
            return _snprintf_s(why, nw, _TRUNCATE, "no free floor behind the enemy she faces (type %02X %.0f u, %.0f degrees off her "
                               "facing; %d spots, %d door line(s): %s%s)", f->type & 0xFF, cand[faced].d, cand[faced].ang / GT_DEG,
                               GT_SPOT_N, g_gtExitN, GtWhyList(cnt, list, sizeof list), GtSkipSay(pl, sk, sizeof sk)), 0;  // v3.51 TP351: + the skips
        }
    }
}
// ---------------------------------------------------------------- v3.52 TP352: out of a wall, onto the nearest proven floor
// A cell GtFreeCell may give her (teleport_sim.h: on the room's floor map, her body free and not stuck there): the
// rules of a spot from her own place without the line of sight (she stands inside collision): the room's box, its door
// lines (not near, not beyond, not crossed from her feet g_gtHerAt), the walk-in zones on the straight path, clear of the
// enemies (g_gtFoeAt), the game's floor ray at her level, room to stand 0x458F00, her sub-area
static int GtFreeOkCb(void *c, const float p[3])
{
    __declspec(align(16)) float q[4], hp[4], hn[4];
    (void)c;
    if (!g_gtBoxOk || !GtInBox(g_gtBoxLo, g_gtBoxHi, p) || !GtClearOf(p, (const float (*)[3])g_gtFoeAt, g_gtFoeN)) return 0;
    if (GtExitTest(g_gtExit, g_gtExitN, g_gtHerAt, p) != GTX_OK || GtZoneBlocks(p)) return 0;
    q[0] = p[0], q[1] = p[1] - GT_REACH_LOW, q[2] = p[2], q[3] = 1.0f;
    if (GtFloorHit(q, hp, hn) <= 0 || !(fabsf(hp[1] - p[1]) <= GT_FLOOR_TOL)) return 0;
    if (!GtStandOk(hp, hn)) return 0;  // v3.60 GT360: (was 0x458F00(hp, hn, 60, 1) == 2; a step's own test on a step)
    return GtArea(hp) == g_gtAreaHer;
}
// The nearest proven floor cell from her feet (x, herFloor, z) into *pl (kind 3: she keeps her facing). 1 = found, 2 = none
// yet but the map is not finished (at the press only: the fade starts, the warp decides), 0 = none (*tried: cells tested)
static int GtFreeFind(const float pp[3], float herFloor, GtPlan *pl, int atWarp, int *tried)
{
    const float from[3] = { pp[0], herFloor, pp[2] };
    float at[3];
    *tried = 0;
    if (!g_gtProofOk || g_gtMapKey != GtRoomKeyNow() || !g_gtMap.on || !GtRayFree()) return 0;
    if (GtFreeCell(&g_gtMap, &g_gtWorld, from, GT_FREE_R, GtFreeOkCb, NULL, at, tried)) {
        pl->kind = 3, pl->pending = 0, pl->yaw = *(volatile const float *)0x10A0FC4;
        memcpy(pl->at, at, sizeof pl->at);
        pl->d = sqrtf((at[0] - pp[0]) * (at[0] - pp[0]) + (at[2] - pp[2]) * (at[2] - pp[2]));
        return 1;
    }
    if (atWarp || GtMapFinished(&g_gtMap) || g_gtMap.overflow) return 0;
    pl->kind = 3, pl->pending = 1, pl->yaw = *(volatile const float *)0x10A0FC4, pl->d = 0.0f;
    memcpy(pl->at, from, sizeof pl->at);
    return 2;
}
// The target now (v3.44's GtFind, v3.52 TP352: GtFindLanding + (d)): when no landing is found and she stands inside
// collision (GtStuck), the nearest proven floor cell (kind 3, "freed from a wall") instead of the refusal
static int GtFind(const float pp[3], float herFloor, GtPlan *pl, char *why, size_t nw, int atWarp, int *kind)
{
    int r, tried = 0;
    size_t o;
    g_gtFindRead = 0;
    if ((r = GtFindLanding(pp, herFloor, pl, why, nw, atWarp, kind)) != 0) return r;
    if (!g_gtFindRead || !g_gtProofOk || GtStuck(&g_gtWorld, pp) != 1) return 0;
    if ((r = GtFreeFind(pp, herFloor, pl, atWarp, &tried)) != 0) return 1;
    o = strlen(why);
    if (o + 1 < nw)
        _snprintf_s(why + o, nw - o, _TRUNCATE, "; she stands inside collision and no proven floor is within %.0f u (%d cell(s) "
                    "tried)", GT_FREE_R, tried);
    return 0;
}
static void GtMove(const float pp[3], const GtPlan *pl)  // the warp itself (the fade-out has ended)
{
    __declspec(align(16)) float spot[4];
    spot[0] = pl->at[0], spot[1] = pl->at[1], spot[2] = pl->at[2], spot[3] = 1.0f;
    ((void(__cdecl *)(float *, int))0x52CDA0)(spot, 0);       // PlayerSetPosition (pos + draw_pos)
    if (pl->kind != 3 || _finite(pl->yaw))                    // v3.52 TP352: (kind 3: her own facing, as read)
        ((void(__cdecl *)(float, int))0x52CDF0)(pl->yaw, 0);  // PlayerSetYaw (facing it, or her own facing kept)
    g_gtHeld.on = 1, g_gtHeld.t = 0.0f;
    memcpy(g_gtHeld.spot, pl->at, sizeof g_gtHeld.spot);
    ++g_gtWarps;
    if (pl->kind == 3) ++g_gtRoomFreed;                        // v3.52 TP352: (not a warp of the three kinds)
    else if (pl->kind == 4) ++g_gtRoomLv[pl->lvDy > 0.0f ? 0 : 1];  // v3.59 GT359: up / down a level
    else if (pl->kind == 5) ++g_gtRoomSt;                          // v3.60 GT360: onto the stairs
    else ++g_gtRoomW[pl->kind >= 0 && pl->kind < 3 ? pl->kind : 1];  // v3.50 TP350: the room's counts
    GtFreeWatchStart(&g_gtFreeW);                              // v3.52 TP352 (c): her body is watched now
    g_gtFreeWarp = g_gtWarps, g_gtFreeKind = pl->kind, g_gtFreeSaid = 0;
    g_gtCool = g_gtCoolS;
    if (g_gtHold.on && ++g_gtHold.warps > GT_HOLD_LOGN) {  // v3.49 GT349: a long hold: per tick only (its summary counts)
        LogT("ghost teleport: held, warp %d in a row: to (%.0f, %.0f)%s", g_gtHold.warps, pl->at[0], pl->at[2],
             pl->kind == 4 ? (pl->lvDy > 0.0f ? ", up a level" : ", down a level") : pl->kind == 5 ? ", onto the stairs" : "");  // v3.59 GT359  // v3.60 GT360
        return;
    }
    if (!LogQuota(&g_gtQGo, 300)) return;
    {
        char sk[224];  // v3.51 TP351: the enemies in the cone skipped behind collision ("" for none)
        GtSkipSay(pl, sk, sizeof sk);
        if (pl->kind == 3) {  // v3.52 TP352 (d)
            if (LogQuota(&g_gtQFree, 60))
                Log("ghost teleport: freed from a wall: at the warp she stood inside collision at (%.0f, %.0f) and no other landing "
                    "was proven: to the nearest proven floor cell (%.0f, %.0f), %.0f u away, floor %+.0f u of hers (warp %d)", pp[0],
                    pp[2], pl->at[0], pl->at[2], pl->d, pl->at[1] - pp[1], g_gtWarps);
            return;
        }
        if (pl->kind == 4) {  // v3.59 GT359: up / down a level (one LogV line a warp: the heights, the candidates)
            char aimw[200];  // v3.61 GX361: the aim: the floor she faces (a flight), or the edge she faces
            if (pl->lvEdge.kind != GTE_NONE)
                GtEdgeSay(&pl->lvEdge, aimw, sizeof aimw);
            else
                _snprintf_s(aimw, sizeof aimw, _TRUNCATE, "the floor the way she faces %s %.0f u in %.0f u", pl->lvAim > 0 ? "rises" :
                            "falls", fabsf(pl->lvRise), pl->lvRiseD);
            LogV("ghost teleport: %s a level: height (y) from %.0f to %.0f (%.0f u %s), %.0f u off her place; candidates: %d floor "
                 "cell(s) %.0f .. %.0f u %s hers within %.0f u, %d tested (%d refused first); %s; proven: her body free, on the "
                 "room's floor map, walkable from where she stood%s: from (%.0f, %.0f) to (%.0f, %.0f) (the fade began at (%.0f, "
                 "%.0f)); cooldown %.1f s (warp %d; same room: %d door line(s), box %s)",
                 pl->lvDy > 0.0f ? "up" : "down", pp[1], pl->at[1], fabsf(pl->lvDy), pl->lvDy > 0.0f ? "up" : "down", pl->d,
                 pl->lvFound, GT_LV_MIN, g_gtHeight, pl->lvAim > 0 ? "above" : "below",
                 pl->lvEdge.kind == GTE_GAP ? pl->lvEdge.across : g_gtFwd, pl->lvTried, pl->refusedBefore, aimw,
                 pl->stStand ? ", on a step (room to stand 10 u)" : "", pp[0], pp[2], pl->at[0], pl->at[2],
                 g_gtFrom[0], g_gtFrom[2], g_gtCoolS, g_gtWarps, g_gtExitN, g_gtBoxOk ? "in" : "unknown");  // v3.60 GT360: + on a step  // v3.61 GX361: aimw
            return;
        }
        if (pl->kind == 5) {  // v3.60 GT360: onto the stairs (one LogV line a warp: the walk, the candidates, the step)
            char ray[24];
            if (pl->stRay) sprintf_s(ray, sizeof ray, "%+.0f degrees off", GtFanYaw(0.0f, pl->stRay) / GT_DEG);
            else sprintf_s(ray, sizeof ray, "straight ahead");
            LogV("ghost teleport: onto the stairs: %.0f u the way she faces (%s), %.0f u %s (height (y) from %.0f to %.0f); walked by "
                 "her own rules up to %.0f u (the floor %s %.0f u at most), %d step(s) off her level, %d tested (%d refused first); "
                 "proven: her body free, on the room's floor map%s: from (%.0f, %.0f) to (%.0f, %.0f) (the fade began at (%.0f, "
                 "%.0f)); cooldown %.1f s (warp %d; same room: %d door line(s), box %s%s)", pl->d, ray, fabsf(pp[1] - pl->at[1]),
                 pl->at[1] < pp[1] ? "up" : "down", pp[1], pl->at[1], pl->stFar, pl->stRise >= 0.0f ? "rises" : "falls",
                 fabsf(pl->stRise), pl->stFound, pl->stTried, pl->refusedBefore,
                 pl->stStand ? ", room to stand on the step (10 u)" : "", pp[0], pp[2], pl->at[0], pl->at[2], g_gtFrom[0],
                 g_gtFrom[2], g_gtCoolS, g_gtWarps, g_gtExitN, g_gtBoxOk ? "in" : "unknown", sk);
            return;
        }
        if (pl->kind == 2) {  // v3.50 TP350 A1
            char ray[24];
            if (pl->ray) sprintf_s(ray, sizeof ray, "%+.0f degrees off", GtFanYaw(0.0f, pl->ray) / GT_DEG);
            else sprintf_s(ray, sizeof ray, "straight ahead");
            LogV("ghost teleport: through %.0f u the way she faces (%s; the obstacle from %.0f u, %d spot(s) past it refused first; "
                 "her body free, on the room's floor map, floor %+.0f u of hers%s): from (%.0f, %.0f) to (%.0f, %.0f) (the fade began at (%.0f, %.0f)); "
                 "cooldown %.1f s (warp %d; same room: %d door line(s), box %s%s)", pl->d, ray, pl->dObst, pl->refusedBefore,
                 pl->at[1] - pp[1], fabsf(pl->at[1] - pp[1]) > GT_FLOOR_TOL + 1.0f ? ", onto a step" : "",  // v3.60 GT360
                 pp[0], pp[2], pl->at[0], pl->at[2], g_gtFrom[0], g_gtFrom[2], g_gtCoolS, g_gtWarps, g_gtExitN,
                 g_gtBoxOk ? "in" : "unknown", sk);
            return;
        }
        if (pl->kind == 1)
            LogV("ghost teleport: ahead %.0f u the way she faces (no standing enemy she faces within %.0f u; try %d of %d, floor %+.0f u of hers, "
                 "proven: her body free, on the room's floor map): "  // v3.52 TP352: + proven
                 "from (%.0f, %.0f) to (%.0f, %.0f) (the fade began at (%.0f, %.0f)); cooldown %.1f s (warp %d; same room: %d door "
                 "line(s), box %s%s)", pl->d, g_gtRange, pl->tries, pl->nTries, pl->at[1] - pp[1], pp[0], pp[2], pl->at[0], pl->at[2],
                 g_gtFrom[0], g_gtFrom[2], g_gtCoolS, g_gtWarps, g_gtExitN, g_gtBoxOk ? "in" : "unknown", sk);
        else
            LogV("ghost teleport: behind type %02X %.0f u away (the enemy she faces, %.0f degrees off her facing, %d in the +-%.0f "
                 "degree cone; spot %d: %.0f u %s, floor %+.0f u of hers, proven: her body free, on the room's floor map): from (%.0f, "
                 "%.0f) to (%.0f, %.0f), facing it; cooldown %.1f s "  // v3.52 TP352: + proven
                 "(warp %d; same room: %d door line(s), box %s%s)", pl->type, pl->d, pl->ang, pl->nCone, g_gtCone, pl->spot, pl->gap,
                 pl->fromFace ? "behind its back" : "on its far side (no usable facing)", pl->at[1] - pp[1], pp[0], pp[2], pl->at[0],
                 pl->at[2], g_gtCoolS, g_gtWarps, g_gtExitN, g_gtBoxOk ? "in" : "unknown", sk);  // v3.50 TP350
    }
}
// v3.44 GT344: take back this tick's Action press (Run + Action, Action last): 1 = the game no longer sees it pressed
static int GtTakeBackAction(void)
{
    const DWORD mask = *(volatile const DWORD *)0x107A1A0;  // gInputActionMask[0]
    *(volatile DWORD *)0x1236C34 &= ~mask;                    // gPad.pressed (InputGetPressedMask)
    if (!GtPressed(0)) return 1;
    if (LogQuota(&g_gtQAn, 10))  // (a script's override press: InputButtonsPressed returns its buttons instead)
        LogAnomaly("ghost teleport", "Action's press could not be taken back (mask %08lX, override %08lX): it may also act", mask,
                   *(volatile const DWORD *)0x107BE48);
    return 0;
}
// v3.50 TP350 (c): during the fade-out a new press of Action (0) or Check (0xE: the examine points, 0x52C410) is taken
// back too (the bits of both bindings that are not Run's); v3.49 saw examines call 7 fades off 0.15 .. 0.27 s in
static void GtTakeBackFade(void)
{
    const DWORD m0 = *(volatile const DWORD *)0x107A1A0, mE = *(volatile const DWORD *)(0x107A1A0 + 4 * 0xE);
    const DWORD mRun = *(volatile const DWORD *)(0x107A1A0 + 4 * 0x10), bits = (m0 | mE) & ~mRun;
    *(volatile DWORD *)0x1236C34 &= ~bits;  // gPad.pressed (InputGetPressedMask)
    ++g_gtRoomBack;
    if (!GtPressed(0) && !GtPressed(0xE)) {
        LogT("ghost teleport: a press of Action / Check during the fade-out taken back (masks %08lX / %08lX)", m0, mE);
        return;
    }
    if (LogQuota(&g_gtQBack, 10))  // (a script's override press, or a Check bound to Run's button)
        LogAnomaly("ghost teleport", "an Action / Check press during the fade-out could not be taken back (masks %08lX / %08lX, Run "
                   "%08lX, override %08lX)", m0, mE, mRun, *(volatile const DWORD *)0x107BE48);
}
// v3.50 TP350 (d): a room visit's counts, one line when it is left (or the option goes off), if it saw a try
static void GtRoomSay(DWORD key)
{
    int k, o = 0, nNo = 0;
    char list[200];
    list[0] = 0;
    for (k = 0; k < GTN_N; ++k) {
        nNo += g_gtRoomNo[k];
        if (g_gtRoomNo[k] && o < (int)sizeof list - 40)
            o += sprintf_s(list + o, sizeof list - (size_t)o, "%s%s %d", o ? ", " : "", kGtNoKind[k], g_gtRoomNo[k]);
    }
    if ((g_gtRoomW[0] + g_gtRoomW[1] + g_gtRoomW[2] + nNo + g_gtRoomBack + g_gtRoomFreed + g_gtRoomLv[0] + g_gtRoomLv[1] +
         g_gtRoomSt) && LogQuota(&g_gtQRoom, 300)) {  // v3.52 TP352: + freed  // v3.59 GT359: + up / down a level  // v3.60 GT360: + stairs
        char map[160], lv[96];
        if (g_gtMapKey == key && g_gtMap.on)
            sprintf_s(map, sizeof map, "%d cell(s)%s, %.1f ms over %d run(s)", g_gtMap.cells, GtMapFinished(&g_gtMap) ? ", finished" :
                      g_gtMap.overflow ? ", OVERFLOW" : ", not finished", g_gtMapMs, g_gtMap.runs);
        else
            sprintf_s(map, sizeof map, "not built");
        lv[0] = 0;  // v3.59 GT359 (only with GhostTeleportHeight on, or a level warp made)
        if (g_gtHeight > 0.0f || g_gtRoomLv[0] + g_gtRoomLv[1])
            sprintf_s(lv, sizeof lv, "; %d up a level, %d down a level", g_gtRoomLv[0], g_gtRoomLv[1]);
        if (g_gtStairs || g_gtRoomSt)  // v3.60 GT360 (after the levels' part: logcheck GT_ROOM's optional group)
            sprintf_s(lv + strlen(lv), sizeof lv - strlen(lv), "; %d onto the stairs", g_gtRoomSt);
        LogV("ghost teleport: room %d:%d left: %d warp(s) (%d through walls, %d behind the enemy she faces, %d ahead), %d refused%s%s%s; "
             "%d Action / Check press(es) taken back in fade-outs; %d enemy(ies) in the cone skipped behind collision in %d try(ies); "
             "%d time(s) freed from a wall%s; floor map %s", (int)(key >> 16), (int)(key & 0xFFFF),
             g_gtRoomW[0] + g_gtRoomW[1] + g_gtRoomW[2], g_gtRoomW[2], g_gtRoomW[0], g_gtRoomW[1], nNo, nNo ? " (" : "", list,
             nNo ? ")" : "", g_gtRoomBack, g_gtRoomSkip, g_gtRoomSkipTries, g_gtRoomFreed, lv, map);  // v3.51 TP351: + the skips  // v3.52 TP352: + freed  // v3.59 GT359: + lv
    }
    memset(g_gtRoomW, 0, sizeof g_gtRoomW), memset(g_gtRoomNo, 0, sizeof g_gtRoomNo), g_gtRoomBack = 0;
    memset(g_gtRoomLv, 0, sizeof g_gtRoomLv);  // v3.59 GT359
    g_gtRoomSt = 0;                            // v3.60 GT360
    g_gtRoomSkip = g_gtRoomSkipTries = 0;  // v3.51 TP351
    g_gtRoomFreed = 0;                     // v3.52 TP352
}
// A chord (c: GTC_ACT_LAST / GTC_RUN_LAST) on a gameplay tick. v3.44 GT344-INPUT-1: every immediate refusal (her state,
// a fade running, the cooldown, no enemy spot / forward spot) comes BEFORE Action is taken back: a refused chord leaves
// the press to the game. Once the fade begins the press is the warp's: a later call-off (GtCallOff, a room change, a
// cut-scene, the end-of-fade GtFind refusal) does not give it back (a press 0.5 s old replayed would act late, out of
// the player's hands), and the log line says so.
// v3.49 GT349: a refusal while Run + Action are held: counted on the hold (its next try waits GT_FAIL_COOL); only the
// hold's first refusal gets a LogV line (the rest LogT; the hold's summary counts them). 1 = log it with LogV.
static int GtSayNo(int kind)  // v3.50 TP350: + a quota per refusal kind (GT_NO_KIND_MAX) and the room's count
{
    const int first = !g_gtHold.on || g_gtHold.refused == 0;
    if (kind < 0 || kind >= GTN_N) kind = GTN_STATE;
    GtHoldRefused(&g_gtHold);
    ++g_gtRoomNo[kind];
    return first && LogQuota(&g_gtQNoK[kind], GT_NO_KIND_MAX) && LogQuota(&g_gtQNo, 300);
}
static const char *GtChordWhat(int c, int back)  // the chord line's first words (logcheck GT_CHORD)
{
    if (c == GTC_HELD) return "held: the next warp";  // v3.49 GT349
    if (c == GTC_ACT_LAST) return back ? "Action last: its own use taken back" : "Action last: NOT taken back";
    return "Action first: its press reached the game";
}
static void GtOnChord(int c, const float pp[3])
{
    const int maskRun = *(volatile const int *)(0x107A1A0 + 4 * 0x10), maskAct = *(volatile const int *)0x107A1A0;
    char why[1024];  // v3.50 TP350: 640 (the through-walls summary)  // v3.61 GX361: 1024 (+ the gap's level line)
    float fl;
    GtPlan pl;
    int back = 0, kind = GTN_STATE;
    if (!GtMasksOk(maskRun, maskAct)) {  // (InputActionHeld never sees a zero mask held; a shared bit = every press a chord)
        if (!g_gtMaskSaid++) LogV("ghost teleport: Run and Action share a button (masks %08X / %08X): no chord", maskRun, maskAct);
        GtHoldReset(&g_gtHold);  // v3.49 GT349: no chord, no hold
        return;
    }
    if (!GtCanGo(pp, &fl, why, sizeof why)) {  // Action stays the game's: nothing taken back
        ++g_gtRefused;
        if (GtSayNo(GTN_STATE)) LogV("ghost teleport: not now: %s", why);
        else LogT("ghost teleport: not now (held): %s", why);
        return;
    }
    if (g_gtFade.phase != GTF_IDLE) {  // Action stays the game's (v3.49 GT349: still held when the fade ends = the next warp)
        LogT("ghost teleport: Run + Action during the fade: nothing more now (Action left to the game)");
        return;
    }
    if (g_gtCool > 0.0f) {  // Action stays the game's
        if (LogQuota(&g_gtQCool, 100))
            LogV("ghost teleport: Run + Action during the cooldown (%.1f s left): no warp (Action left to the game)", g_gtCool);
        return;
    }
    if (!GtFind(pp, fl, &pl, why, sizeof why, 0, &kind)) {  // Action stays the game's
        GtSkipCount(&pl);  // v3.51 TP351: this try ends here (a started fade's skips are counted by the warp's own search)
        ++g_gtRefused;
        g_gtCool = GT_FAIL_COOL;
        if (GtSayNo(kind)) LogV("ghost teleport: not now: %s (Action left to the game)", why);
        else LogT("ghost teleport: not now (held): %s", why);
        return;
    }
    // GT344-INPUT-1: the warp is on: only now is an Action-last press taken back (and a press the pad reports a tick late)
    if (c == GTC_ACT_LAST) back = GtTakeBackAction(), g_gtEat = 0.1f;
    {   // Richard's warp begins: his sound at her place, his fade-out
        __declspec(align(16)) float at[4];
        at[0] = pp[0], at[1] = pp[1], at[2] = pp[2], at[3] = 1.0f;
        if (g_gtSound) ((int(__cdecl *)(int, float, float *))0x46E7C0)(0xEC86, 1.0f, at);
    }
    memcpy(g_gtFrom, pp, sizeof g_gtFrom);
    GtFadeStart(&g_gtFade);
    GtFadeBegin();
    GtFreeWatchStop(&g_gtFreeW);  // v3.52 TP352: a new warp's own search frees her (kind 3); its move starts a new watch
    if (c == GTC_HELD && g_gtHold.warps >= GT_HOLD_LOGN) {  // v3.49 GT349: a long hold: per tick only
        LogT("ghost teleport: Run + Action (held: the next warp, %d so far)", g_gtHold.warps);
    } else if (LogQuota(&g_gtQStart, 300)) {
        static const char kPend[] = " (the room's floor map is not finished: the warp decides)";  // v3.52 TP352: every kind
        if (pl.kind == 4)  // v3.59 GT359
            LogV("ghost teleport: Run + Action (%s; a later call-off keeps it): Richard's fade out (0.5 s), then %s a level: %.0f u "
                 "%s, %.0f u off her place%s%s", GtChordWhat(c, back), pl.lvDy > 0.0f ? "up" : "down", fabsf(pl.lvDy),
                 pl.lvDy > 0.0f ? "up" : "down", pl.d, pl.lvEdge.kind != GTE_NONE ? ", over the edge she faces" : "",
                 pl.pending ? kPend : "");  // v3.61 GX361: + over the edge
        else if (pl.kind == 5)  // v3.60 GT360
            LogV("ghost teleport: Run + Action (%s; a later call-off keeps it): Richard's fade out (0.5 s), then %.0f u ahead the way "
                 "she faces, onto the stairs (%.0f u %s)%s", GtChordWhat(c, back), pl.d, fabsf(pp[1] - pl.at[1]),
                 pl.at[1] < pp[1] ? "up" : "down", pl.pending ? kPend : "");
        else if (pl.kind == 3)  // v3.52 TP352 (d)
            LogV("ghost teleport: Run + Action (%s; a later call-off keeps it): Richard's fade out (0.5 s), then out of the wall she "
                 "stands in: the nearest proven floor cell %.0f u away%s", GtChordWhat(c, back), pl.d, pl.pending ? kPend : "");
        else if (pl.kind == 2)  // v3.50 TP350
            LogV("ghost teleport: Run + Action (%s; a later call-off keeps it): Richard's fade out (0.5 s), then %.0f u ahead the way "
                 "she faces, through a wall%s", GtChordWhat(c, back), pl.d, pl.pending ? kPend : "");
        else if (pl.kind == 1)
            LogV("ghost teleport: Run + Action (%s; a later call-off keeps it): Richard's fade out (0.5 s), then %.0f u ahead the way "
                 "she faces%s", GtChordWhat(c, back), pl.d, pl.pending ? kPend : "");
        else
            LogV("ghost teleport: Run + Action (%s; a later call-off keeps it): Richard's fade out (0.5 s), then behind type %02X "
                 "%.0f u away (the enemy she faces, %.0f degrees off)%s", GtChordWhat(c, back), pl.type, pl.d, pl.ang,
                 pl.pending ? kPend : "");
    }
}
static void GtCallOff(const char *why)  // the fade-out stops: she fades back in where she stands
{
    GtFadeBack(&g_gtFade);
    g_gtCool = GT_FAIL_COOL;
    GtHoldRefused(&g_gtHold);  // v3.49 GT349: (counted on a hold; the cooldown above makes it wait)
    if (LogQuota(&g_gtQOff, 100)) LogV("ghost teleport: called off during the fade: %s (she fades back in)", why);
    if (g_gtFade.phase == GTF_IDLE) GtFadeEnded();
}
// v3.49 GT349: a hold ended (let go, a menu / scene / load, a room change, the option off): one summary line when it
// did more than one try
static void GtHoldSay(const char *how)
{
    if (g_gtHold.warps + g_gtHold.refused > 1 && LogQuota(&g_gtQHold, 200))
        LogV("ghost teleport: Run + Action %s after %d warp(s) in a row (%d try(ies) refused or called off while held)", how,
             g_gtHold.warps, g_gtHold.refused);
    GtHoldReset(&g_gtHold);
}
// v3.52 TP352 (c): after a warp her body overlaps the room's collision (GtFreeWatch says so): the nearest proven floor
// cell within GT_FREE_R. 1 = done (moved, or no cell: said), 0 = wait (a gate, no free mover ray, the map being built)
static int GtFreeNow(const float p[3])
{
    static const char *const kKind[6] = { "behind the enemy she faces", "ahead", "through a wall", "out of a wall",
                                          "up or down a level", "onto the stairs" };  // v3.59 GT359: + kind 4  // v3.60 GT360: + 5
    const BYTE *t = NULL;
    char why[1024];  // v3.61 GX361: 1024 (+ the gap's level line)
    float fl, at[3], from[3];
    int tried = 0, guard = 0, k;
    if (!GtCanGo(p, &fl, why, sizeof why)) {  // (an event, a hit, a door, a menu opening: later, while the watch runs)
        if (!g_gtFreeSaid++ && LogQuota(&g_gtQFree, 60))
            LogV("ghost teleport: inside collision after warp %d: the move out waits (%s)", g_gtFreeWarp, why);
        return 0;
    }
    if ((k = GtRoomRead(p)) != GTB_OK || GtZonesRead() != 0 || GtZonesInside(g_gtZone, g_gtZoneN, p) >= 0 ||
        !(g_gtProofOk = g_gtWorldOk && NwHasTree2())) {
        if (LogQuota(&g_gtQFree, 60))
            LogV("ghost teleport: inside collision after warp %d at (%.0f, %.0f): not moved (%s)", g_gtFreeWarp, p[0], p[2],
                 k != GTB_OK ? kGtBoundsWhy[k] : !g_gtProofOk ? "no solid map: no floor is proven" : "the room's event zones are "
                 "not known, or she stands in one");
        return 1;
    }
    memcpy(g_gtHerAt, p, sizeof g_gtHerAt);
    g_gtFoeN = 0;
    while ((t = DpNext(t)) != NULL && GtListMore(&guard, g_gtFoeN)) {  // the enemies' places now (GtFreeOkCb)
        const BYTE *ww = *(const BYTE *const *)(t + 0x408);
        if (!ww) continue;
        memcpy(g_gtFoeAt[g_gtFoeN], ww, 12);
        if (EchoF3(g_gtFoeAt[g_gtFoeN])) ++g_gtFoeN;
    }
    GtMapEnsure(p, fl, GT_MAP_PRESS);  // (her feet inside the wall do not seed it: GtCellFree)
    if (!GtRayFree()) return 0;
    from[0] = p[0], from[1] = fl, from[2] = p[2];
    if (!GtFreeCell(&g_gtMap, &g_gtWorld, from, GT_FREE_R, GtFreeOkCb, NULL, at, &tried)) {
        if (g_gtMap.on && !GtMapFinished(&g_gtMap) && !g_gtMap.overflow) return 0;  // (built on next tick)
        if (LogQuota(&g_gtQFree, 60))
            LogV("ghost teleport: inside collision after warp %d at (%.0f, %.0f): no proven floor cell within %.0f u (%d tried; "
                 "floor map %d cell(s)): not moved (Ghost Teleport or No Clip moves her)", g_gtFreeWarp, p[0], p[2], GT_FREE_R, tried,
                 g_gtMap.cells);
        return 1;
    }
    {
        __declspec(align(16)) float spot[4];
        const float d = sqrtf((at[0] - p[0]) * (at[0] - p[0]) + (at[2] - p[2]) * (at[2] - p[2]));
        spot[0] = at[0], spot[1] = at[1], spot[2] = at[2], spot[3] = 1.0f;
        ((void(__cdecl *)(float *, int))0x52CDA0)(spot, 0);  // PlayerSetPosition (her facing kept)
        g_gtHeld.on = 1, g_gtHeld.t = 0.0f;
        memcpy(g_gtHeld.spot, at, sizeof g_gtHeld.spot);
        ++g_gtRoomFreed;
        if (LogQuota(&g_gtQFree, 60))
            Log("ghost teleport: freed from a wall: after warp %d (%s) her body stood inside collision at (%.0f, %.0f) for %.2f s: "
                "moved %.0f u to the nearest proven floor cell (%.0f, %.0f), floor %+.0f u of hers (%d cell(s) tried)", g_gtFreeWarp,
                kKind[g_gtFreeKind >= 0 && g_gtFreeKind < 6 ? g_gtFreeKind : 1], p[0], p[2], g_gtFreeW.stuck, d, at[0], at[2],
                at[1] - fl, tried);
    }
    return 1;
}
static void GtFreeTick(int play, float dt)  // every tick while the watch runs (her place read now: a warp may have moved her)
{
    float p[3];
    int st;
    memcpy(p, (const void *)0x10A0F60, sizeof p);
    if (!EchoF3(p)) {
        GtFreeWatchStop(&g_gtFreeW);
        return;
    }
    st = play && g_gtWorldOk ? GtStuck(&g_gtWorld, p) : -1;
    if (GtFreeWatchStep(&g_gtFreeW, play, st, dt) && GtFreeNow(p)) GtFreeWatchStop(&g_gtFreeW);
}
static void GtTickC(void)
{
    const int rate = *(volatile int *)0x5D5248;
    const int on = (int)g_gtSet == 1 && !PaMeNow();  // v3.102.0 PLAYAS: Run + Action is a running being's blow: the unseen Henry may not warp for it
    const int play = *(volatile int *)0xFD5C20 == 0 && *(volatile int *)0xECB1B4 == 0 && *(void *volatile *)0xFD5BA0 != NULL;
    float dt, pp[3];
    int c, run, act;
    DWORD roomKey;
    if (rate < 1 || rate > 1000) return;
    dt = 1.0f / (float)rate;
    if (g_gtDrawFault) {
        LogAnomaly("ghost teleport", "her see-through draw faulted (code %08lX): no fade for this session", (DWORD)g_gtDrawFault);
        g_gtDrawFault = 0;
    }
    roomKey = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    if (roomKey != g_gtRoomKey) {  // a new room: no fade or check carried over (the cooldown runs on)
        if (g_gtRoomKey != 0xFFFFFFFFu) GtRoomSay(g_gtRoomKey);  // v3.50 TP350: the room visit's counts
        g_gtMapKey = 0xFFFFFFFFu;                                 //   and its floor map is dropped
        g_gtRoomKey = roomKey;
        if (g_gtFade.phase != GTF_IDLE) {
            if (LogQuota(&g_gtQOff, 100)) LogV("ghost teleport: called off during the fade: a room change");
            GtFadeReset(&g_gtFade);
        }
        g_gtHeld.on = 0;
        GtFreeWatchStop(&g_gtFreeW);  // v3.52 TP352
        if (g_gtHold.on) GtHoldSay("held over a room change: stopped");  // v3.49 GT349: a new room = a new press
    }
    if (g_gtFade.phase != GTF_IDLE && (*(volatile int *)0xFD5C20 != 0 || *(volatile int *)0xECB1B4 != 0 ||
                                        *(void *volatile *)0xFD5BA0 == NULL)) {
        // v3.44 GT344-FADE-1: every state that stops `play` calls the fade off, none freezes it (a frozen fade kept her
        // see-through): game phase [0xFD5C20] 1 (a cut-scene) or 2 (an overlay: the pause, a menu, a message), the movie
        // loop [0xECB1B4] != 0, no player [0xFD5BA0]. She is drawn as stock at once: this tick's GtDrawSync(0) takes the
        // draw slots off. (The press stays the warp's, as for every later call-off; no cooldown.)
        if (LogQuota(&g_gtQOff, 100))
            LogV("ghost teleport: called off during the fade: %s", *(volatile int *)0xECB1B4 != 0 ? "a movie began" :
                 *(void *volatile *)0xFD5BA0 == NULL ? "no player" : *(volatile int *)0xFD5C20 == 1 ? "a cut-scene began" :
                 "an overlay (the pause, a menu, a message) began");
        GtFadeReset(&g_gtFade);
    }
    // the chord's buttons are followed in every phase and setting (a press held over a menu, a load or the row's
    // change is no new press)
    run = GtHeld(0x10), act = GtHeld(0);
    c = GtChordStep(&g_gtChord, run, act, dt, play);  // GT344-CHORD-1: not play = every press used
    if (!on) {
        if (g_gtFade.phase != GTF_IDLE) GtFadeReset(&g_gtFade);
        GtDrawSync(0.0f);
        g_gtHeld.on = 0;
        GtFreeWatchStop(&g_gtFreeW);  // v3.52 TP352
        if (g_gtHold.on) GtHoldSay("stopped: the option was turned off");  // v3.49 GT349
        return;
    }
    memcpy(pp, (const void *)0x10A0F60, sizeof pp);
    if (!EchoF3(pp)) {
        GtFadeReset(&g_gtFade);
        GtDrawSync(0.0f);
        return;
    }
    if (play) g_gtCool = g_gtCool > dt ? g_gtCool - dt : 0.0f;
    if (g_gtHeld.on && play) {  // the move held? (the game may put her back: an event, a scripted placement)
        const float dx = pp[0] - g_gtHeld.spot[0], dz = pp[2] - g_gtHeld.spot[2], d = sqrtf(dx * dx + dz * dz);
        g_gtHeld.t += dt;
        if (!GtHeldOk(d, g_gtHeld.t)) {
            g_gtHeld.on = 0;
            if (LogQuota(&g_gtQAn, 10)) LogAnomaly("ghost teleport", "the move did not hold: she is %.0f u from the spot %.2f s after the warp", d, g_gtHeld.t);
        } else if (g_gtHeld.t >= GT_HELD_CHECK) {
            g_gtHeld.on = 0;
            LogT("ghost teleport: the move held (%.0f u from the spot after %.2f s)", d, g_gtHeld.t);
        }
    }
    if (g_gtEat > 0.0f) {  // the chord's Action press: still held, a late press report is taken back too
        if (!GtHeld(0) || !play) g_gtEat = 0.0f;
        else {
            if (GtPressed(0)) GtTakeBackAction();
            g_gtEat -= dt;
        }
    }
    if (c != GTC_NONE && play && on) {  // v3.49 GT349: a fresh chord starts a hold (one press = one warp unless kept down)
        if (g_gtHold.on) GtHoldSay("let go");
        GtHoldStart(&g_gtHold);
        GtOnChord(c, pp);
    } else {
        const int h = GtHoldStep(&g_gtHold, run, act, play && on, g_gtFade.phase == GTF_IDLE, g_gtCool, dt);
        if (h == GTH_GO) GtOnChord(GTC_HELD, pp);
        else if (h == GTH_END) GtHoldSay(play ? "let go" : "stopped by a menu, a scene or a load");
    }
    // v3.50 TP350 (c): the fade-out owns Action: a new press of Action or Check is taken back before the game reads it
    if (g_gtFade.phase == GTF_OUT && play && (GtPressed(0) || GtPressed(0xE))) GtTakeBackFade();
    if (g_gtFade.phase != GTF_IDLE && play) {
        char why[1024];  // v3.61 GX361: 1024 (+ the gap's level line)
        float fl;
        int kind = GTN_STATE;
        if (g_gtFade.phase == GTF_OUT && !GtCanGo(pp, &fl, why, sizeof why)) {
            GtCallOff(why);
        } else if (GtFadeStep(&g_gtFade, dt)) {  // the fade-out has ended: Richard's ScratchWarp moment
            GtPlan pl;
            if (!GtCanGo(pp, &fl, why, sizeof why)) kind = GTN_STATE;
            else if (GtFind(pp, fl, &pl, why, sizeof why, 1, &kind)) {
                GtSkipCount(&pl);  // v3.51 TP351: the try's deciding search
                GtMove(pp, &pl);
                kind = -1;
            } else {
                GtSkipCount(&pl);  // v3.51 TP351
            }
            if (kind >= 0) {
                ++g_gtRefused;
                g_gtCool = GT_FAIL_COOL;
                if (GtSayNo(kind)) LogV("ghost teleport: not now: at the end of the fade-out: %s (she fades back in where she is)", why);
                else LogT("ghost teleport: not now (held): at the end of the fade-out: %s", why);
            }
        } else if (g_gtFade.phase == GTF_IDLE) {
            GtFadeEnded();
        } else if (g_gtFade.phase == GTF_OUT && g_gtMapKey == GtRoomKeyNow()) {
            GtMapGrow(GT_MAP_TICK);  // v3.50 TP350: an unfinished floor map is built on through the fade-out
        }
    }
    if (g_gtFreeW.on) GtFreeTick(play, dt);  // v3.52 TP352 (c): her body after a warp
    GtDrawSync(GtFadeSee(&g_gtFade));
}
static void GtTick(void)  // the 0x4EF982 dispatcher (quicksave.inc QsTick)
{
    if (!g_gtReady || g_gtFault) return;
    __try {
        GtTickC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_gtFault = 1;  // fail closed: no warp for this session; her draw back to stock
        GtDrawOff();
        LogAnomaly("ghost teleport", "faulted (code %08lX): off for this session", GetExceptionCode());
    }
}

// ---------------------------------------------------------------- the row and [Gameplay] GhostTeleport
static void GtSetLocked(int v)
{
    if (v < 0 || v > 1) return;
    InterlockedExchange(&g_gtSet, v);
    g_gtUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "GhostTeleport", kGtName[v], g_iniPath)) {
        g_gtUnsaved = 1;
        Log("gameplay: GhostTeleport %s applies now but could not be saved in SH4Refined.ini (error %lu)", kGtName[v], GetLastError());
    } else {
        Log("gameplay: GhostTeleport %s", kGtName[v]);
    }
}
static int GtAvail(void) { return g_gtReady && g_qsTickOn; }  // (the 0x4EF982 dispatcher runs the trigger)
static int __cdecl GtIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!GtAvail()) {
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold
    }
    GpLock();
    v = StepValue((int)g_gtSet, 2);
    if (v >= 0) GtSetLocked(v);
    GpUnlock();
    return 0;
}
static int __cdecl GtGet(void) { return GtAvail() ? (int)g_gtSet : 0; }  // unavailable: shown Off
static int __cdecl GtDesc(void) { return MSG_GT0 + (!GtAvail() ? GTM_NA : g_gtSet ? GTM_D1 : GTM_D0); }
static void GtFillRow(DWORD *r)  // a complete 7-dword row (gameplay.inc GpBuildPages: the Special page, under Echo Count)
{
    g_gtIds[0] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 0;  // Off / On: One-Hit Kill's value texts (as No Clip's row)
    g_gtIds[1] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 1;
    FillRow(r, GtIn, GtGet, g_gtIds, 2, MSG_GT0 + GTM_L, GtDesc);
}
static const BYTE *GtText(int id)
{
    return id >= MSG_GT0 && id < MSG_GT0 + GTM_N ? g_txtGt[id - MSG_GT0] : g_txtGt[GTM_NA];
}
static void GtTextOn(void)  // the On line carries the cooldown in force
{
    char d[64];
    if (g_gtCoolS > 0.0f)  // v3.49 GT349: hold to keep warping; no cooldown unless the ini asks for one
        sprintf_s(d, sizeof d, OLW_TELEPORT_ON_CD, (double)(int)(g_gtCoolS * 10.0f + 0.5f) / 10.0);  // v3.53 OL1  // v3.57 OLP1: to
                                                                    // 0.1 s (%g at most 4 characters, "12.3": the line stays <= 52)
    else
        strcpy_s(d, sizeof d, OLW_POWERS_GHOST_TELEPORT_VD_ON);  // v3.53 OL1
    Encode(g_txtGt[GTM_D1], 64, d);
}
static void GtTexts(void)
{
    Encode(g_txtGt[GTM_L], 64, OLW_POWERS_GHOST_TELEPORT_L);
    Encode(g_txtGt[GTM_D0], 64, OLW_POWERS_GHOST_TELEPORT_VD_OFF);  // v3.44 GT344  // v3.50 TP350  // v3.53 OL1: Off's line (the row line: OLW_POWERS_GHOST_TELEPORT_D)
    GtTextOn();
    Encode(g_txtGt[GTM_NA], 64, "Not available in this game (see SH4Refined.log).");
}
static int GtParse(const char *s) { return !_stricmp(s, "On") || !strcmp(s, "1"); }
// the hidden keys GhostTeleportRange / Cooldown / Sound / (v3.44 GT344) Forward / (v3.50 TP350) Cone, ThroughWalls;
// 1 = something changed (v3.59 GT359: + Height, said on its own line when it changes)
static int GtReadKeys(void)
{
    char buf[32];
    float range, cool, fwd, cone;
    LONG snd, thru, behind;
    int ch;
    GetPrivateProfileStringA("Gameplay", "GhostTeleportRange", "", buf, sizeof buf, g_iniPath);
    range = GtRangeKey(buf[0] != 0, buf[0] ? (float)atof(buf) : 0.0f);
    GetPrivateProfileStringA("Gameplay", "GhostTeleportCooldown", "", buf, sizeof buf, g_iniPath);
    cool = GtCoolKey(buf[0] != 0, buf[0] ? (float)atof(buf) : 0.0f);
    GetPrivateProfileStringA("Gameplay", "GhostTeleportForward", "", buf, sizeof buf, g_iniPath);
    fwd = GtFwdKey(buf[0] != 0, buf[0] ? (float)atof(buf) : 0.0f);
    snd = IniFlag("Gameplay", "GhostTeleportSound", 1);
    GetPrivateProfileStringA("Gameplay", "GhostTeleportCone", "", buf, sizeof buf, g_iniPath);  // v3.50 TP350
    cone = GtConeKey(buf[0] != 0, buf[0] ? (float)atof(buf) : 0.0f);
    thru = IniFlag("Gameplay", "GhostTeleportThroughWalls", 1);
    behind = IniFlag("Gameplay", "GhostTeleportBehindCollision", 0);  // v3.51 TP351 (hidden; 1 = v3.50)
    g_gtAfterDof = IniFlag("Gameplay", "GhostTeleportFadeAfterDof", 1);  // v3.69 DF369 (hidden; 0 = v3.68's order)
    {   // v3.58 GT358: hidden GhostTeleportFadeDraw 0 Stock (v3.57) / 1 One pass / 2 Clean (default); a word or anything else:
        // Clean (said once a value)
        static char s_bad[32];
        char *end = NULL;
        long v;
        LONG fd;
        GetPrivateProfileStringA("Gameplay", "GhostTeleportFadeDraw", "", buf, sizeof buf, g_iniPath);
        v = buf[0] ? strtol(buf, &end, 10) : -1;
        fd = GtFadeDrawKey(buf[0] && end && !*end, (int)v);
        if (buf[0] && (!end || *end || v != fd) && strcmp(s_bad, buf)) {
            strcpy_s(s_bad, sizeof s_bad, buf);
            Log("gameplay: [Gameplay] GhostTeleportFadeDraw=%s is not 0, 1 or 2: %d (%s)", buf, (int)fd, GtFadeDrawName((int)fd));
        }
        if (fd != g_gtFadeDraw) {
            InterlockedExchange(&g_gtFadeDraw, fd);
            if (g_gtReady)  // (a change after the start: the clean draw needs the call 0x4EF905, hooked only for Clean at the start)
                Log("gameplay: [Gameplay] GhostTeleportFadeDraw %d: %s%s", (int)fd, GtFadeDrawName((int)fd),
                    fd == GT_FD_CLEAN && !g_gtLateIn ? " (not hooked at the start: one pass in place until the game is started again)" : "");
        }
    }
    {   // v3.59 GT359: hidden GhostTeleportHeight: the reach in height (u; 0 = off: v3.58's one level; 400 .. 4000; missing,
        // negative or not a number: 1700, said once a value)
        static char s_badH[32];
        char *end = NULL;
        double v;
        float h;
        GetPrivateProfileStringA("Gameplay", "GhostTeleportHeight", "", buf, sizeof buf, g_iniPath);
        v = buf[0] ? strtod(buf, &end) : 0.0;
        h = GtHeightKey(buf[0] && end && !*end, (float)v);
        if (buf[0] && (!end || *end || (float)v != h) && strcmp(s_badH, buf)) {
            strcpy_s(s_badH, sizeof s_badH, buf);
            Log("gameplay: [Gameplay] GhostTeleportHeight=%s is not 0 or %.0f .. %.0f: %.0f u%s", buf, GT_HEIGHT_MIN, GT_HEIGHT_MAX,
                h, h > 0.0f ? "" : " (off)");
        }
        if (h != g_gtHeight) {
            if (g_gtReady) Log("gameplay: [Gameplay] GhostTeleportHeight %.0f u%s", h, h > 0.0f ? "" : " (off: one level, as v3.58)");
            g_gtHeight = h;
        }
    }
    {   // v3.60 GT360: hidden GhostTeleportStairs: 1 (default; missing or a word = 1) a step or a ramp is a landing; 0 = v3.59
        // exactly (said when it changes after the start)
        char *end = NULL;
        long v;
        LONG st;
        GetPrivateProfileStringA("Gameplay", "GhostTeleportStairs", "", buf, sizeof buf, g_iniPath);
        v = buf[0] ? strtol(buf, &end, 10) : 1;
        st = GtStairsKey(buf[0] && end && !*end, (int)v);
        if (st != g_gtStairs) {
            InterlockedExchange(&g_gtStairs, st);
            if (g_gtReady)
                Log("gameplay: [Gameplay] GhostTeleportStairs %d: %s", (int)st, st ? "a step or a ramp is a landing" :
                    "off (the landings of v3.59: no step off her level)");
        }
    }
    {   // v3.61 GX361: hidden GhostTeleportEdge: 1 (default; missing or a word = 1) the drop she faces is aiming down; 0 =
        // v3.60 exactly (said when it changes after the start)
        char *end = NULL;
        long v;
        LONG ed;
        GetPrivateProfileStringA("Gameplay", "GhostTeleportEdge", "", buf, sizeof buf, g_iniPath);
        v = buf[0] ? strtol(buf, &end, 10) : 1;
        ed = GtEdgeKey(buf[0] && end && !*end, (int)v);
        if (ed != g_gtEdge) {
            InterlockedExchange(&g_gtEdge, ed);
            if (g_gtReady)
                Log("gameplay: [Gameplay] GhostTeleportEdge %d: %s", (int)ed, ed ? "down a level over the edge she faces" :
                    "off (as v3.60: down a level only facing a falling flight)");
        }
    }
    ch = range != g_gtRange || cool != g_gtCoolS || snd != g_gtSound || fwd != g_gtFwd || cone != g_gtCone || thru != g_gtThruOn ||
         behind != g_gtBehindColl;
    g_gtRange = range, g_gtCoolS = cool, g_gtSound = snd, g_gtFwd = fwd, g_gtCone = cone, g_gtThruOn = thru, g_gtBehindColl = behind;
    if (ch) GtTextOn();
    return ch;
}
static void GtReadIni(void)
{
    char buf[32];
    IniStr("Gameplay", "GhostTeleport", buf, sizeof buf);
    g_gtSet = GtParse(buf);
    if (!g_iniFallback) GtReadKeys();
}
static void GtIniReread(void)  // under GpLock (GpIniReread)
{
    char buf[32];
    int v;
    if (g_iniFallback) return;
    if (GtReadKeys())
        Log("gameplay: [Gameplay] GhostTeleportRange / Cooldown / Sound / Forward / Cone / ThroughWalls / BehindCollision read again: "
            "%.0f u, %.1f s, sound %s, ahead %.0f u, +-%.0f degrees, through walls %s, behind an enemy past collision %s", g_gtRange,
            g_gtCoolS, g_gtSound ? "on" : "off", g_gtFwd, g_gtCone, g_gtThruOn ? "on" : "off",
            g_gtBehindColl ? "allowed (v3.50)" : "never");  // v3.50 TP350  // v3.51 TP351: + BehindCollision
    if (g_gtUnsaved) return;
    GetPrivateProfileStringA("Gameplay", "GhostTeleport", kGtName[g_gtSet ? 1 : 0], buf, sizeof buf, g_iniPath);
    v = GtParse(buf);
    if (v == (int)g_gtSet) return;
    InterlockedExchange(&g_gtSet, v);
    g_gtSnap = v;
    Log("gameplay: [Gameplay] GhostTeleport read again: %s", kGtName[v]);
}
static void GtSnapshot(void) { g_gtSnap = g_gtSet; }
static int GtChanged(void) { return g_gtSet != g_gtSnap; }
static int GtRowChanged(void) { return g_snapOn && g_gtSet != g_gtSnap; }
static void GtDiscard(void)  // under GpLock (GpDiscard)
{
    if (g_gtSet != g_gtSnap) GtSetLocked((int)g_gtSnap);
}
static void GtInstall(void)  // GameplayInstall (after the ini read): no exe patch; the called functions byte-checked
{
    static const Site kFn[] = {
        { 0x52CDA0, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C, 0x8B, 0x4D }, 8 },  // PlayerSetPosition
        { 0x52CDF0, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C, 0x8B, 0x55 }, 8 },  // PlayerSetYaw
        { 0x46E7C0, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x85, 0xF6, 0x74 }, 8 },  // a 3D sound at a point
        { 0x4F8440, { 0x53, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x14, 0x33, 0xDB, 0xE8, 0xF2, 0xFD, 0xFF, 0xFF }, 14 },  // InputActionHeld
        { 0x4F84A0, { 0x53, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x14, 0x33, 0xDB, 0xE8, 0x92, 0xFD, 0xFF, 0xFF }, 14 },  // GT344: InputActionPressed
        { 0x554250, { 0x8B, 0x4C, 0x24, 0x04, 0x33, 0xC0, 0x85, 0xC9, 0x8B, 0x0D, 0x34, 0x6C, 0x23, 0x01 }, 14 },  // GT344: gPad.pressed
        { 0x4F82C0, { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x04, 0x85, 0xA0, 0xA1, 0x07, 0x01, 0xC3 }, 12 },  // GT344: gInputActionMask
        { 0x46F5A0, { 0x55, 0x8B, 0xEC, 0x8B, 0x0D, 0x90, 0x5A, 0xFD }, 8 },  // the sub-area of a point
        { 0x45CE10, { 0x8B, 0x44, 0x24, 0x04, 0x0F, 0xBF, 0x88, 0x14 }, 8 },  // the enemy model's rotation
        { 0x463F50, { 0xE8, 0x5B, 0x4E, 0x09, 0x00, 0x85, 0xC0, 0x74 }, 8 },  // EnemyEventPauseTest
        { 0x458F00, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC }, 8 },  // room to stand
        { 0x46F700, { 0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x1D, 0x90, 0x5A }, 8 },  // not inside geometry
        { 0x459490, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC }, 8 },  // EnemyFloorRayCheck
        { 0x454000, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC }, 8 },  // a line test
        { 0x4FA040, { 0x55, 0x8B, 0xEC, 0xA1, 0x90, 0x5A, 0xFD, 0x00 }, 8 },  // GT343-001: ExitGetNum
        { 0x4FA070, { 0x55, 0x8B, 0xEC, 0xA1, 0x90, 0x5A, 0xFD, 0x00 }, 8 },  // GT343-001: ExitGet
        { 0x561A70, { 0x8B, 0x15, 0x74, 0x6D, 0x2F, 0x01, 0x85, 0xD2 }, 8 },  // GT343-001: the room's collision box
        // v3.49 GT349: the event objects' tests (GtZonesRead; the same bytes pickup.inc checks)
        { 0x4CF090, { 0x8B, 0x44, 0x24, 0x04, 0x50, 0xE8 }, 6 },                          // the object's use-item
        { 0x4CFFC0, { 0x56, 0x8B, 0x74, 0x24, 0x08 }, 5 },                                // EventIsRecordRunning
        { 0x52B1C0, { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x75, 0x04 }, 8 },              // ActorIsEnabled
        { 0x52B230, { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x74, 0x0A }, 8 },              // ActorGetType
        { 0x4D00F0, { 0x55, 0x56, 0x8B, 0x35, 0x00, 0x82, 0x3D, 0x01 }, 8 } };            // EventObjectsTick (the list 0x13D8200)
    // v3.44 GT344: Richard's fade on her model: the ghost's pre-draw calls, his post-draw, the draw loop's two calls
    static const Site kFade[] = {
        { 0x404B80, { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xF8, 0x08, 0xA3, 0x40, 0x56, 0x5D, 0x00 }, 12 },  // RenderSetPixelShader
        { 0x429ED0, { 0x8B, 0x44, 0x24, 0x08, 0x8B, 0x4C, 0x24, 0x04, 0x50, 0x51, 0xE8, 0x81, 0xDC, 0xFF, 0xFF }, 15 },  // GS ALPHA
        { 0x429F00, { 0x8B, 0x44, 0x24, 0x08, 0x8B, 0x4C, 0x24, 0x04, 0x50, 0x51, 0xE8, 0xC1, 0xD7, 0xFF, 0xFF }, 15 },  // blend of TEST
        { 0x429F60, { 0xE9, 0x8B, 0xDC, 0xFF, 0xFF }, 5 },                                                    // the flag (-> 0x427BF0)
        { 0x507240, { 0xE8, 0xAB, 0x2C, 0xF2, 0xFF, 0xE8, 0xD6, 0x2C, 0xF2, 0xFF, 0xC7, 0x44, 0x24, 0x04, 0x08, 0x00 }, 16 },  // his post-draw
        { 0x52AE88, { 0x8B, 0xB7, 0x1C, 0x04, 0x00, 0x00, 0x8B, 0x46, 0x24, 0x85, 0xC0, 0x74, 0x06, 0x57, 0xFF, 0xD0 }, 16 },  // pre-draw call
        { 0x52AEBD, { 0x8B, 0x76, 0x28, 0x85, 0xF6, 0x74, 0x06, 0x57, 0xFF, 0xD6 }, 10 } };  // post-draw call
    // v3.50 TP350: the through-warp's collision queries (noclip_world.h's; the same bytes noclip.inc relies on)
    static const Site kWorld[] = {
        { 0x561CD0, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x24, 0x53, 0x56, 0x57 }, 12 },  // the tree2 line's plane
        { 0x41E9C0, { 0x8B, 0x4C, 0x24, 0x08, 0x56, 0x8B, 0x74, 0x24, 0x08, 0xD9, 0x46, 0x08 }, 12 },  // the point on it
        { 0x561B80, { 0xA1, 0x74, 0x6D, 0x2F, 0x01, 0x85, 0xC0, 0x75, 0x03, 0x33, 0xC0, 0xC3 }, 12 },  // the sphere's polygons
        { 0x561CB0, { 0xA1, 0x78, 0x6D, 0x2F, 0x01, 0x85, 0xC0, 0x75, 0x01, 0xC3, 0x8B, 0x4C }, 12 },  // inside solid
        { 0x561CA0, { 0x8B, 0x0D, 0x78, 0x6D, 0x2F, 0x01, 0x33, 0xC0, 0x85, 0xC9, 0x0F, 0x95 }, 12 } };  // tree2 present
    int i, ok = 1, fade = 1, world = 1;
    char hgt[640];  // v3.59 GT359  // v3.60 GT360: 320 (+ the stairs)  // v3.61 GX361: 640 (+ the edge: 300 at most measured)
    for (i = 0; i < (int)(sizeof kWorld / sizeof kWorld[0]); ++i)
        if (!SiteOk(&kWorld[i])) {
            Log("ghost teleport: %08lX is not the game's code (another mod?): no warp through walls", kWorld[i].va);
            world = 0;
        }
    for (i = 0; i < (int)(sizeof kFn / sizeof kFn[0]); ++i)
        if (!SiteOk(&kFn[i])) {
            Log("ghost teleport: %08lX is not the game's code (another mod?): the option does nothing", kFn[i].va);
            ok = 0;
        }
    for (i = 0; i < (int)(sizeof kFade / sizeof kFade[0]); ++i)
        if (!SiteOk(&kFade[i])) {
            Log("ghost teleport: %08lX is not the game's code (another mod?): the warp keeps Richard's timing and sound, no fade", kFade[i].va);
            fade = 0;
        }
    GtChordReset(&g_gtChord);
    GtFadeReset(&g_gtFade);
    GtHoldReset(&g_gtHold);  // v3.49 GT349
    g_gtFadeOk = fade;
    g_gtWorldOk = world;  // v3.50 TP350
    g_gtReady = ok;
    g_gtDepthC[5][3] = 1.0f;  // v3.58 GT358: the pre-pass's constants (alpha = the texel's)
    {   // v3.58 GT358: the clean fade's one exe call: 0x4EF900 = call ActorDrawPass01; call ActorDrawModels; jmp ActorDrawPass2
        // (phase 0's step 8, byte-checked whole): its `call 52AE50` at 0x4EF905 -> hkGtModels (that call, then GtLateDraw).
        // Only with Clean at the start, the option's functions and the fade's draw stock, and the draw-call override in place.
        static const Site kModels = { 0x4EF900, { 0xE8, 0x7B, 0xBA, 0x03, 0x00, 0xE8, 0x46, 0xB5, 0x03, 0x00, 0xE9, 0x61, 0xB4, 0x03,
                                                  0x00 }, 15 };
        const char *no = NULL;
        if ((int)g_gtFadeDraw != GT_FD_CLEAN) no = "GhostTeleportFadeDraw is not 2 (Clean)";
        else if (!ok || !fade) no = "the option's or the fade's game code is not stock";
        else if (!g_gvDipHooks) no = "the draw-call override (004292EF / 00429338) is not in";
        else if (!SiteOk(&kModels)) no = "004EF900 is not the game's code (another mod?)";
        else if (!PokeBranch(0x4EF905, 0xE8, (const void *)hkGtModels, 5)) no = "004EF905 could not be written";
        g_gtLateIn = !no;
        if ((int)g_gtFadeDraw == GT_FD_STOCK)
            Log("ghost teleport: the fade's draw: %s ([Gameplay] GhostTeleportFadeDraw=0: v3.57's look; no filter part fades with her)",
                GtFadeDrawName(GT_FD_STOCK));
        else
            Log("ghost teleport: the fade's draw: %s%s; Thermal: her heat body fades with her (%s); Spirit Vision: her soul fire "
                "fades with her; her real-time shadow drawn from half opacity", GtFadeDrawName(g_gtLateIn ? GT_FD_CLEAN : GT_FD_ONE),
                g_gtLateIn ? " (the call 004EF905 to ActorDrawModels hooked)" : "",
                g_gtLateIn ? "a depth pre-pass, then the heat x her opacity" : "the heat x her opacity, one pass");
        if (no && (int)g_gtFadeDraw == GT_FD_CLEAN) Log("ghost teleport: the clean fade's draw is not in (%s): one pass in place", no);
    }
    if (!(g_gtHeight > 0.0f))  // v3.59 GT359: across heights (the floor map keeps every floor of a cell then)
        strcpy_s(hgt, sizeof hgt, "across heights off ([Gameplay] GhostTeleportHeight 0: one level, as v3.58)");
    else
        sprintf_s(hgt, sizeof hgt, "facing up / down the stairs: up / down a level within %.0f u %s", g_gtHeight,
                  world ? "(onto floor walkable from where she stands)" : "OFF (the tree2 queries are not stock)");
    // v3.60 GT360: onto the stairs (hidden GhostTeleportStairs)
    sprintf_s(hgt + strlen(hgt), sizeof hgt - strlen(hgt), "; onto the stairs %s", !g_gtStairs ? "off ([Gameplay] "
              "GhostTeleportStairs 0: no step off her level, as v3.59)" : world ? "on (a step or a ramp along her way, walked by her "
              "own rules, or past a wall within 400 u of her floor; room to stand 10 u on a step)" : "OFF (the tree2 queries are not stock)");
    // v3.61 GX361: down over the edge she faces (hidden GhostTeleportEdge)
    if (g_gtHeight > 0.0f)
        sprintf_s(hgt + strlen(hgt), sizeof hgt - strlen(hgt), "; down over the edge she faces %s", !g_gtEdge ? "off ([Gameplay] "
                  "GhostTeleportEdge 0: as v3.60)" : world ? "on (a railing, a low wall or a ledge within 400 u, a void past it over a "
                  "floor 150 u or more below that her chest line reaches over)" : "OFF (the tree2 queries are not stock)");
    Log("ghost teleport: %s (%s; %d game functions checked), [Gameplay] GhostTeleport %s; Run + Action together "
        "(within %.0f ms): behind the standing enemy she faces (+-%.0f degrees) within %.0f u%s, else up to %.0f u ahead the way she "
        "faces, through walls %s (onto floor a route of the room reaches), %s, cooldown %.1f s; "  // v3.50 TP350  // v3.59 GT359: + heights
        "every landing proven (her body free, on the room's floor map); inside a wall after a warp: moved to the nearest proven floor; "  // v3.52 TP352
        "held: the next warp once she has faded in; never across or into a walk-in event zone; "  // v3.49 GT349
        "Richard's transition: his warp sound 0xEC86 %s, his see-through fade (%.1f s out, %.1f s in) on her model %s",
        ok ? "in" : "OFF", g_gtLateIn ? "no exe patch but the clean fade's call 004EF905" : "no exe patch",  // v3.58 GT358
        (int)(sizeof kFn / sizeof kFn[0] + sizeof kFade / sizeof kFade[0] + sizeof kWorld / sizeof kWorld[0]) + g_gtLateIn,
        kGtName[g_gtSet ? 1 : 0], GT_CHORD_S * 1000.0f, g_gtCone, g_gtRange,
        g_gtBehindColl ? " (also past collision: GhostTeleportBehindCollision 1)" : world ? " in the open (none past collision)" :
        " in the open (none past collision; the mover line: the tree2 queries are not stock)",  // v3.51 TP351
        g_gtFwd, !g_gtThruOn ? "off" : world ? "on" : "OFF", hgt,
        g_gtCoolS, g_gtSound ? "on" : "off", GT_FADE_S, GT_FADE_S, fade ? "in" : "OFF");
    if (!ok && g_gtSet) LogAnomaly("ghost teleport", "[Gameplay] GhostTeleport is On but its game functions are not stock: the option does nothing");
}
