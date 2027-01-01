"""v3.33 LOG333: tests of tools/logcheck.py on synthetic logs (standard library only).

    python test\\logcheck_test.py

A v3.33 log (session header, room lines in the format loghealth.inc writes, ANOMALY lines, a missing end line), a
complete one with its end line, and a v3.32 log (no header: the fallbacks). Exit 0 when every check passed.
"""
import os
import re
from collections import Counter  # v3.62 WS362
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'tools'))
import logcheck  # noqa: E402

FAILS = []


def check(cond, msg):
    print(('ok    ' if cond else 'FAIL  ') + msg)
    if not cond:
        FAILS.append(msg)


V333 = """23:58:00.001 SH4 Refined v3.33.0 loading (winmm.dll proxy, game base 00400000)
23:58:00.002 log: level 2 (verbose; [Log] Level 1 normal, 2 verbose, 3 trace); grep "ANOMALY:" for states a feature should never reach
23:58:00.500 session: SH4 Refined v3.33.0 (file version 3.33.0.0), winmm.dll md5 0123456789abcdef0123456789abcdef, 1216512 bytes, built Nov 20 2026 12:00:00; log level 2
23:58:00.510 session: exe SILENT HILL 4.exe md5 15a85581eca3d0664089c440b0acada1 (GOG v7, the build every site is made for), 2793472 bytes, base 00400000
23:58:00.511 session: Playable Eileen loaded (dsound.dll v1.18.2.0)
23:58:00.512 settings not default: [Window] FrameRate=60; [Gameplay] Echo=Shadow Cast; [ScreenEffects] FilterStrength=Medium (hidden key)
23:58:00.513 patches: 181 code range(s) listed, 120 byte check(s) at the start, 0 did not match, 0 write(s) failed
23:58:00.514 [v] patches: 12 of 12 core features installed
23:59:09.000 [v] load: game time 35272 (first world frame; was 0), stage 2 room 4, difficulty 2, kills 12; the save's Supply Drops ledger 00 31000000000000 (this world visit 1 of 15), pickup records free 9 of 32 (0 of them drops)
23:59:09.001 ANOMALY: supply drops: the loaded game holds 23 of 32 pickup records (9 free, 0 of them drops): Supply Drops needs 17 free to place a drop, so none appears until records free up (stage 2 room 4, game time 35272)
23:59:10.000 display: Borderless, game size 2560x1440, window client 2560x1440, gameplay rate 60 (FrameMode 0); chain: d3d8.dll (game folder, v1.0.0.0) ori_d3d8.dll (game folder) d3d9.dll (game folder, v2.87.6.0)
00:00:30.000 [v] room: 2:04 left after 80.0 s (play 70.0, cutscene 0.0, paused 10.0); 4200 frames: mean 16.7 ms, p99 21.2, worst 153.7 at +0.4 s (entry; Refined 1.20 ms; echo draw 153.7 ms), spikes 2 (over 50 ms), stalls 0; VA 910 of 2048 MB (margin 1138)
00:00:30.001 [v] room: 2:04 features: Echo=Shadow Cast x3 acted 4000 f; After Shock=Long acted 0 f (stuns 0, walked 3000 u); Supply Drops=Generous acted 0 (drops) (kills 3 + copies 1, ledger here 0 of 15)
00:01:40.000 ANOMALY: frame: a 412 ms freeze in play, stage 2 room 2, 12.3 s into the room (target 16.7 ms; Refined's per-frame work 0.80 ms of it)
00:01:50.000 [v] room: 2:02 left after 70.0 s (play 60.0, cutscene 5.0, paused 5.0); 3600 frames: mean 16.9 ms, p99 25.0, worst 412.0 at +12.3 s (in play; Refined 0.80 ms), spikes 4 (over 50 ms), stalls 1; VA 920 of 2048 MB (margin 1128)
00:01:50.001 [v] room: 2:02 features: Echo=Shadow Cast x3 acted 3000 f; After Shock=Long acted 0 f (stuns 0, walked 2500 u); Supply Drops=Generous acted 1 (drops) (kills 4 + copies 0, ledger here 1 of 15)
00:02:00.000 ANOMALY: extra menu: the Quick Save row changed between grey and available 4 times in 3.2 s of one pause (it should hold still while paused; grey because: files are loading; stage 2 room 3)
00:02:30.000 ANOMALY: extra menu: the Quick Save row changed between grey and available 6 times in 5.0 s of one pause (it should hold still while paused; grey because: files are loading; stage 2 room 3)
00:03:00.000 [v] room: 2:03 left after 70.0 s (play 0.0, cutscene 70.0, paused 0.0); no play frames; stalls 0; VA 920 of 2048 MB (margin 1128)
00:03:10.000 ANOMALY: after shock: After Shock on for 3 rooms in a row in which she walked 1500 units or more (not Room 302) and no trail copy was drawn in any (last room 2:05, walked 2600 u)
00:03:11.000 echo: Echo faulted (code C0000005 at 12345678): the feature is off for this session
"""

HL362_LINES = (  # v3.62 HL362
    "10:00:00.450 screen effects: Spirit Vision holy light: v3.62's (the Saint Medallion a ward of turning sigil rings, rays and "
    "motes; the Holy Candle a pillar of warm light, rising sparks and a layered mist out to its reach, wild flames when a "
    "ghost is near) ([ScreenEffects] HolyLook 1); Thermal "
    "Vision: a Holy Candle's flame hot ([ScreenEffects] HolyHeat 1)\n"
    "10:01:00.000 screen effects: Spirit Vision holy light (stage 2 room 4): the medallion's ward full (1106 triangle(s)), 2 "
    "candle(s) (1520 triangle(s): 2 full, 0 low, 0 sprites only), 63 sprite(s); 2626 of 4000 triangles, 0 over\n"
    "10:01:30.000 screen effects: Spirit Vision holy light (stage 1 room 0): the medallion's ward low (480 triangle(s), Room 302: "
    "the floor seal only), 1 candle(s) (384 triangle(s): 0 full, 1 low, 0 sprites only), 30 sprite(s); 864 of 4000 triangles, 0 over\n"
    "10:02:00.000 screen effects: Holy Candles under Thermal Vision: 1 flame(s) drawn hot (31 triangle(s); depth-tested with the "
    "footprints: walls hide them)\n"
    "10:02:10.000 [v] screen effects: Holy Candles under Thermal Vision: no scene depth for the footprints this frame: their heat "
    "not drawn (walls could not hide it)\n")
V333_END = V333 + """00:04:00.000 session: end (process exit) after 0:06:00: 3 room visit(s) (3 rooms); frames 7800: mean 16.8 ms, p99 23.0, worst 412.0 in 2:02 at +12.3 s, spikes 6, stalls 1; VA peak 920 of 2048 MB (margin 1128); 4 ANOMALY line(s); 1 feature(s) faulted; ini fine
00:04:00.001 session: features: Echo acted in 2 of 2 room(s) on (7000 f); After Shock acted in 0 of 2 room(s) on (0 f)
"""

V332 = """22:31:52.674 SH4 Refined v3.32.0 loading (winmm.dll proxy, game base 00400000)
22:31:52.687 gameplay: MoveSpeed x2, MedallionDurability x4, OneHitKill Off, DeathPresence Off, AfterImage Off, Echo Shadow Cast x3, SupplyDrops Generous; Playable Eileen loaded (its regeneration x1)
22:31:52.700 items: 004EFBFD is not the stock HUD call (E9 00 00 00 00; another mod?): no item shine
22:45:23.449 enemies: room 2:4 copies x4: 1 placements (1 eligible, 1 in the room), 3 of 3 copies made
22:54:09.814 echo: stage 2 room 4: the shadows' slowest frame 10.79 ms (body passes 8.20, sprites 0.46; the tick 0.16)
""" + "".join("22:55:%02d.000 screen effects: Spirit Vision: a downed ghost (class 09, countdown %d.00 s, not running): its veins retract\n" % (i % 60, i)
              for i in range(200))


# v3.35 FX335: the room line's worst-frame context from the frame ledger, "after a load", the effect budget's lines, the
# warm-up line (the formats loghealth.inc, budget.inc and echo.inc write)
V335 = """10:00:00.001 SH4 Refined v3.35.0 loading (winmm.dll proxy, game base 00400000)
10:00:00.002 log: level 2 (verbose; [Log] Level 1 normal, 2 verbose, 3 trace); grep "ANOMALY:" for states a feature should never reach
10:00:00.500 session: SH4 Refined v3.35.0 (file version 3.35.0.0), winmm.dll md5 0123456789abcdef0123456789abcdef, 1216512 bytes, built Nov 20 2026 12:00:00; log level 2
10:00:01.000 budget: in (v3.35: one effect budget for Echo Doubles, After Shock and Death Presence; their draw work's target 6.0 ms of a 60 fps frame, 12.0 at 30 fps; a level down after 0.8 s of late frames (25 % over 1.25 x the frame) while they cost 50 % of it or more, back up after 3 s calm (to 30 s when a step up is taken back); 9 levels, each fades what it thins; [Graphics] EffectBudget=0 = v3.34's own guards)
10:00:05.000 [v] warm-up: stage 2 room 4: screen effects 12.3 ms (14 filter shaders, 16 textures); death presence 41.0 ms (fog, wisp, smoke, atlas and flame textures; 10 draw states); echo 97.1 ms (shaders, 3 textures, 5 body passes, 6 sprite batches); after shock 3.2 ms (her glow and heat passes: 2 drawn; 8 sprite / ribbon states; 2 new enemy type(s) for the shock pass: 0A 0C); 153.9 ms in all, under the room's fade-in
10:00:30.000 [v] budget: level 0 -> 5 (frames run over; 41 % of frames late, the effects 9.8 ms a frame against 6.0; stage 2 room 4): After Shock: fewer copies along the same path, 8 -> 5 and 5 -> 4
10:00:31.000 [v] budget: level 5 -> 6 (frames run over; 30 % of frames late, the effects 8.1 ms a frame against 6.0; stage 2 room 4): Echo: no weapon redraw, the ground discs fade
10:00:40.000 [v] budget: level 6 -> 5 (calm again; 0 % of frames late, the effects 3.0 ms a frame against 6.0; stage 2 room 4): Echo: no weapon redraw, the ground discs fade comes back
10:01:00.000 [v] room: 2:04 left after 60.0 s (play 58.0, cutscene 0.0, paused 2.0); 3480 frames: mean 16.9 ms, p99 24.0, worst 275.6 at +23.2 s (after a load; Refined 259.68 ms; after shock 259.2 ms, echo 0.4; budget level 0), spikes 2 (over 50 ms), stalls 0; VA 1057 of 2047 MB (margin 990)
10:01:00.001 [v] budget: room 2:04: level 5 now (After Shock: fewer copies along the same path, 8 -> 5 and 5 -> 4), at most 6 this room; 2 step(s) down, 1 up; 52 % of its play frames thinned; the effects 7.2 ms a frame on average, 21.4 at most (target 6.0); 6.3 % of the frames late
10:02:00.000 [v] room: 2:05 left after 60.0 s (play 60.0, cutscene 0.0, paused 0.0); 3600 frames: mean 16.7 ms, p99 18.0, worst 34.7 at +30.0 s (in play; Refined 34.71 ms; echo 21.3 ms, after shock 8.1, death presence 3.2; budget level 5), spikes 0 (over 50 ms), stalls 0; VA 1057 of 2047 MB (margin 990)
10:02:00.001 [v] budget: room 2:05: level 0 now (everything full), at most 0 this room; 0 step(s) down, 0 up; 0 % of its play frames thinned; the effects 2.1 ms a frame on average, 4.0 at most (target 6.0); 0.0 % of the frames late
"""


# v3.56 PW356: the effect budget's high-rate fallback (budget.inc: the rules line, blind steps, a verdict, a take-back, the
# frame-rate guard's go-ahead, the room line's high-rate part) and After Shock's over-the-shoulder fade (afterimage.inc)
V356PW = V335 + """10:03:00.000 budget: high rate fallback in (v3.56: at 115 fps and up a frame over 1.06 x the target is late; the effects' work counts from 25 % of their target; first the sparks, arcs and smoke at 60 / 35 %; a late run while the powers draw but cost little CPU takes a blind step, kept only if the frames get 3 % shorter in 1.5 s, else taken back and not tried for 20 s (to 120); [Graphics] EffectBudgetHighRate=0 = v3.55's rules)
10:03:00.100 after shock: [Gameplay] AfterImageOtsFade=45: a copy over her in the over-the-shoulder camera keeps 45 % of its light
10:03:02.000 [v] budget: 180 fps: the high-rate rules (late from 1.06 x the frame, the spark levels, blind steps)
10:03:03.000 [v] after shock: over-the-shoulder camera on: the copies between it and her fade where they cover her (to the light kept below; beside or behind her as before)
10:03:03.000 [v] after shock: over-the-shoulder fade: a copy right over her keeps 45 % of its light; her box 92 x 341 u (hips 24.1 u apart: a slight body, Eileen's build)
10:03:05.000 [v] budget: level 0 -> 1 (frames run over, no CPU evidence: a blind try; 41 % of frames late, the effects 0.3 ms a frame against 2.0; stage 2 room 6): high rate: the sparks, arcs and smoke at 60 %
10:03:06.500 [v] budget: the blind step to level 1 is kept: the frames 5 % shorter (5.70 ms a frame now, target 5.56; stage 2 room 6)
10:03:07.500 [v] budget: level 1 -> 2 (frames run over, no CPU evidence: a blind try; 30 % of frames late, the effects 0.3 ms a frame against 2.0; stage 2 room 6): high rate: the sparks, arcs and smoke at 35 %
10:03:09.000 [v] budget: level 2 -> 1 (a blind try taken back: the frames 0.4 % shorter, 3 % needed; 33 % of frames late, the effects 0.3 ms a frame against 2.0; stage 2 room 6): high rate: the sparks, arcs and smoke at 35 % comes back
10:03:10.000 [v] budget: nothing left to shed at 180 fps (level 1, high rate: the sparks, arcs and smoke at 60 %; 33 % of frames late, the effects 0.30 ms a frame; blind tries on hold): the frame-rate guard may step the rate down
10:03:30.000 [v] after shock: over-the-shoulder camera off: the copies as before
10:03:08.000 after shock: stage 2 room 6 (look full, Long trail): her model drawn (36 bones, 36 kept), ring 64 samples, 8 echoes and 40 sprites this frame, 0 stun(s) so far, the slowest frame 1.20 ms; charge 1.00, copies in line (her view distance 0 u); no glow on her body (Thermal hot points over 0 outline points; body build 0.00, radii x1.00)
10:04:00.500 [v] after shock: over-the-shoulder fade in stage 2 room 6: on 5400 frame(s), 21000 copy draw(s) dimmed, the least light 45 %
10:04:00.000 [v] room: 2:06 left after 60.0 s (play 60.0, cutscene 0.0, paused 0.0); 10800 frames: mean 5.7 ms, p99 6.4, worst 9.1 at +30.0 s (in play; Refined 0.90 ms; after shock 0.6 ms; budget level 1), spikes 0 (over 50 ms), stalls 0; VA 1057 of 2047 MB (margin 990)
10:04:00.001 [v] budget: room 2:06: level 1 now (high rate: the sparks, arcs and smoke at 60 %), at most 2 this room; 2 step(s) down, 1 up; 80 % of its play frames thinned; the effects 0.3 ms a frame on average, 0.5 at most (target 2.0); 33.0 % of the frames late; high rate: 10800 frame(s), 2 blind step(s), 1 kept, 1 taken back; the sparks at 60 %
"""


# v3.36 TP336: the task / IK pools' install lines and per-room lines (pools.inc)
V336 = """11:00:00.001 SH4 Refined v3.36.0 loading (winmm.dll proxy, game base 00400000)
11:00:00.100 task pool: 400 slots (was 300) at 011B6020..0121EB20, in place: the draw packet buffer behind it now starts at 0121EB20 with 87 KB (was 192 KB at 01204860; its use on PC is under 1 KB a frame). Slots 300 and up are taken only when the first 300 are all in use (a full pool crashes the game)
11:00:00.101 IK pool: 512 handles (was 160; 40 KB of the world arena) at the boot and every world reset (00414E30, 00414A2A), checked at every room change (004F0A5F); [Gameplay] IkPool=512
11:01:00.000 [v] pools: room 2:04 left: tasks 141 of 400 in use at most (fewest free 259; slots 300+ held 0 at most), IK handles 37 in use at most (fewest free 475 of 512), actor records fewest free 230 of 300, heap 9123 of 65536 units at most; this session at most tasks 141 (slots 300+ 0), IK 37
11:02:00.000 [v] pools: room 2:05 left: tasks 312 of 400 in use at most (fewest free 88; slots 300+ held 12 at most), IK handles 90 in use at most (fewest free 422 of 512), actor records fewest free 201 of 300, heap 9400 of 65536 units at most; this session at most tasks 312 (slots 300+ 12), IK 90
11:03:00.000 [v] pools: room 2:06 left: tasks 100 of 400 in use at most (fewest free 300; slots 300+ held 0 at most), IK list unreadable (3 samples), actor records fewest free 250 of 300, heap 9000 of 65536 units at most; this session at most tasks 312 (slots 300+ 12), IK 90
"""

# v3.36 HE336: the hit-shape pool's and the enemy records' room lines (hitpool.inc HpTick, recevict.inc EvTick)
V336H = V335 + """10:03:00.000 [v] hit shapes: room 2:5 left: lowest free 212 of 356 (144 in use at most), 0 refusal(s) here (0 this session), stomp guard 0 here; session lowest free 212; the game's 100 + this dll's block
10:03:00.001 [v] enemy records: room 2:5 left: 30 of 64 in use now (0 copies'), 64 at most at its exit's 44 write(s); 40 copies' record(s) purged; evictions: 20 copies' record(s), 1 real (1 of them for a copy's write); session 20 / 1 / 1, most in use 64 (copies first)
10:04:00.000 [v] hit shapes: room 2:4 left: lowest free 0 of 100 (100 in use at most), 7 refusal(s) here (7 this session), stomp guard 1 here; session lowest free 0; the stock pool
10:04:00.001 [v] enemy records: room 2:4 left: 12 of 64 in use now (0 copies'), 20 at most at its exit's 8 write(s); 0 copies' record(s) purged; evictions: 0 copies' record(s), 0 real (0 of them for a copy's write); session 20 / 1 / 1, most in use 64 (copies first)
"""

# v3.37 MN337: Supply Drops' lines against the caps 64 / 10 (the formats drops.inc writes)
V337 = """12:00:00.001 SH4 Refined v3.37.0 loading (winmm.dll proxy, game base 00400000)
12:00:00.100 supply drops: v3.37: ghosts drop (every full down: Normal 5 % / Generous 10 %, halved for the same ghost's 2nd down, a quarter from its 3rd, each world visit); anyone's kills roll; drops fade 120 s of gameplay after they land, in any room (no world budget) (lying caps 64 anywhere / 10 a room, 16 records kept free; a pickup or a fade frees its place at once)
12:00:00.101 supply drops: rolls seeded per session (a new seed at the game start, every New Game, load and quick load)
12:00:00.102 supply drops: in (calls 00463150 / 00459490 from the tick; ledger 00FD0B98, pickup records 10012345); level Generous
12:01:00.000 supply drops: Nutrition Drink from type 07/0 (weak, gauge 2.5, char 03020001, life 0) in stage 3 room 2 (record 40; world visit 1)
12:01:01.000 supply drops: Holy Candle from a copy of type 07/0 (strong, copy 1E000001, life 0) in stage 3 room 2 (record 41; copies this world visit: 1 / 30; 1 copy drops this session)
12:01:02.000 supply drops: Ampoule from Cynthia (stage 3, visit 0, top-level down 2) at 10 20 30 (record 42)
12:02:00.000 supply drops: no drop: Nutrition Drink won but the room's cap of drops lying here (room 3:2: 10 of ours lie here, cap 10; 40 lying, cap 64; pickup records free 70 of 128, a new drop needs 17)
12:02:30.000 supply drops: the cap of 64 lying drops: Nutrition Drink in stage 3 room 5 is taken away
12:03:00.000 supply drops: no drop: Ampoule won but the cap of drops lying (none may make way) (room 3:9: 0 of ours lie here, cap 10; 64 lying, cap 64; pickup records free 48 of 128, a new drop needs 17)
12:04:00.000 [v] supply drops: Nutrition Drink faded after 120 s (room 3:2, the room you are in; 1 faded this session)
12:05:00.000 [v] supply drops: drop numbers renumbered 1..64 (the highest was 3840 of 4095; their order is kept)
"""


# v3.65 RZ365D: weapon drops (Supply Weights): weapon names with digits and hyphens, counted apart from the supply groups
V365D = """12:00:00.001 SH4 Refined v3.65.0 loading (winmm.dll proxy, game base 00400000)
12:00:00.104 supply drops: in (calls 00463150 / 00459490 from the tick; ledger 00FD0B98, pickup records 10012345); level Normal
12:00:00.105 supply drops: Supply Weights now the weighted draw by class (two stages) (ClassTilt 1): Drink 50.00, Bat 25.00, Iron3 15.00, Knife 10.00 %
12:01:00.000 supply drops: Aluminium Bat from type 03/0 (weak, gauge 1.5, char 02040002, life 0) in stage 2 room 4 (record 34; world visit 0: 1 / 15)
12:01:00.001 [v] supply drops: Supply Weights drew Aluminium Bat: class weak, group weapons, its share 50.0 % of 3 eligible there
12:01:10.000 supply drops: 3-Iron from type 08/0 (strong, gauge 3.5, char 02040003, life 0) in stage 2 room 4 (record 35; world visit 0: 2 / 15)
12:01:20.000 supply drops: Paper-Cutting Knife from ghost 0B/3 (char FFFF0007, its down 1 this world visit, rare of the ghost chance 0.1200) in stage 2 room 5 at 1 2 3 (record 36; it fades in 120 s)
12:01:30.000 supply drops: Nutrition Drink from type 0A/0 (weak, gauge 2.2, char 02040001, life 0) in stage 2 room 4 (record 37; world visit 0: 3 / 15)
12:01:40.000 supply drops: a lying Aluminium Bat (room 2:4, record 34) is taken away: that weapon is yours now
12:01:50.000 supply drops: no drop: the roll won (0.0100 < 0.1200, the weak class) but nothing is eligible: every entry of Supply Weights that could drop now (a gun for its ammo, a weapon not yours, loaded here, not out in One Weapon games) is at 0 %
"""


# v3.38 DR338: Supply Drops' four levels and equal shares (the formats drops.inc / gameplay.inc write)
V338 = """12:00:00.001 SH4 Refined v3.38.0 loading (winmm.dll proxy, game base 00400000)
12:00:00.050 gameplay: SupplyDrops Generous (v3.29 - v3.37) reads as Abundant (Supply Drops: Off, Rare, Normal or Abundant; the same chances)
12:00:00.051 gameplay: MoveSpeed Normal, MedallionDurability Normal, OneHitKill Off, DeathPresence Off, AfterImage Off, Echo Off x1, SupplyDrops Abundant; Playable Eileen loaded (its regeneration x1)
12:00:00.100 supply drops: v3.38: ghosts drop (every full down: Rare 2.5 % / Normal 5 % / Abundant 10 %, halved for the same ghost's 2nd down, a quarter from its 3rd, each world visit); anyone's kills roll; drops fade 120 s of gameplay after they land, in any room (no world budget) (lying caps 64 anywhere / 10 a room, 16 records kept free; a pickup or a fade frees its place at once; the same for every level)
12:00:00.101 supply drops: levels Off / Rare / Normal / Abundant (Normal's chances x0.5 / x1 / x2): one roll a kill or full down, common / uncommon / rare on Normal: weak 11.45 / 0.5 / 0.05 %, strong 9.9 / 2 / 0.1 %, ghost 7.75 / 4 / 0.25 %, named ghost 5 / 4 / 3 %, Walter 7 / 4 / 1 % (any item 12 % for every class; every ghost down rolls the full chance)
12:00:00.102 supply drops: shares in each group: common Nutrition Drink 1 / Pistol Bullets 1 / Revolver Bullets 1, uncommon Portable Medical Kit 2 / Holy Candle 1, rare Saint Medallion 1 / Ampoule 1 / Silver Bullets 1 / Sword of Obedience 1; Pistol and Silver Bullets need the pistol, Revolver Bullets the revolver: a gun not owned gives its share to the others of its group
12:00:00.103 supply drops: rolls seeded per session (a new seed at the game start, every New Game, load and quick load)
12:00:00.104 supply drops: in (calls 00463150 / 00459490 from the tick; ledger 00FD0B98, pickup records 10012345); level Abundant
12:01:00.000 supply drops: Pistol Bullets from type 0A/0 (weak, gauge 2.2, char 02040001, life 0) in stage 2 room 4 (record 33; world visit 0: 1 / 15)
12:01:10.000 supply drops: Revolver Bullets from type 03/0 (weak, gauge 1.5, char 02040002, life 0) in stage 2 room 4 (record 34; world visit 0: 2 / 15)
12:01:20.000 supply drops: Silver Bullets from type 07/0 (strong, gauge 4.0, char 02040003, life 0) in stage 2 room 4 (record 35; world visit 0: 3 / 15)
12:01:30.000 supply drops: Revolver Bullets from ghost 0B/3 (char FFFF0007, its down 1 this world visit, common of the ghost chance 0.2400) in stage 2 room 5 at 1 2 3 (record 36; it fades in 120 s)
12:02:00.000 gameplay: SupplyDrops Rare
12:02:30.000 supply drops: Sword of Obedience from Jasper (stage 3, visit 0, top-level down 0; rare, the named ghost class) at 1 2 3 (record 37)
12:03:00.000 gameplay: [Gameplay] SupplyDrops read again: Normal
12:03:10.000 supply drops: Nutrition Drink from Cynthia (stage 3, visit 0, top-level down 1; common, the named ghost class) at 1 2 3 (record 38)
"""


# v3.37 CP337: the performance overlay's summary lines, the Direct3D chain, the pause Camera page (perfhud.inc, extramenu.inc)
V337P = V336H + """10:05:00.000 perf: Direct3D: GOG -> dgVoodoo2 D3D12 (Option 4's first row description; d3d9.dll from the game folder, dgVoodoo.conf present, OutputAPI "d3d12_fl12_0", d3d12.dll loaded, d3d11.dll not loaded)
10:06:00.000 [v] extra menu: Camera page opened (camera OTS; the view changes when play resumes)
10:06:10.000 [v] extra menu: Camera page closed: camera OTS, distance 600 side 25 height 330 tilt 17, turn 0.1 tilt 0.1, invert 0 0, wall zoom 1 margin 50, fixed cameras off
10:10:00.000 [v] perf: the last 5 minutes: 300 s, 18000 frames, 60.0 fps on average, the lowest 1% low 52.3 fps (now 58.1, p99 17.2 ms), worst frame 41.0 ms, Refined 1.20 ms a frame (17000 ledger frames), address space 812 of 2048 MB (most 840)
10:12:00.000 [v] perf: the overlay went off: 120 s, 3600 frames, 30.0 fps on average, the lowest 1% low 29.0 fps (now 29.5, p99 34.4 ms), worst frame 60.5 ms, Refined 2.05 ms a frame (3500 ledger frames), address space 900 of 2048 MB (most 910)
"""


# v3.41 CM341: who draws the player's curse ring (hudbars.inc HbPeOwnCheck)
V341C = V333_END + """10:00:01.000 hud bars: Playable Eileen draws the player's curse ring (SH4PE_DrawsPlayerCurse): only companion Eileen's ring here (CurseMeter Both; Player is grey in Options, the ini keeps the value)
10:00:02.000 [v] hud bars: CurseMeter Both with Playable Eileen drawing the player's ring (its ring can show): companion Eileen's small ring beside PE's ring
"""
V341R = V333_END + """10:00:01.000 hud bars: Playable Eileen's curse meter found (SH4PE_Curse, version 1)
10:00:02.000 hud bars: SH4PE_DrawsPlayerCurse is not exported (Playable Eileen up to v1.23.0): Refined draws the player's curse ring as before
"""
# v3.42 SM342: Curse Meter Off / On, Death Presence off in Room 302, Echo Doubles / After Shock hidden in views, the
# shadows' Darkness
V342S = V333_END + """10:00:00.500 hud bars: [Gameplay] CurseMeter=Both (v3.41 or older) reads as On: companion Eileen's ring (Both's player ring is Playable Eileen's own)
10:00:00.600 hud bars: Curse Meter Off / On (v3.42): On = companion Eileen's ring only; Refined never draws the player's curse ring (Playable Eileen v1.23.1+ draws it; with an older one or none, nobody does)
10:00:00.700 death presence: Room 302 (stages 1 and 0A): off (no fog there, the hauntings as stock; hidden [ScreenEffects] DeathPresenceRoom302=1 brings it back)
10:00:00.800 shadows: Darkness 85 % (of the game's inside darkness, after Playable Eileen's ShadowDarkness; Stock and Soft)
10:00:00.900 shadows: hooks in place (the composite's draw 0055FE43, the device reset 00402E0D); Edge Soft; Soft 12.0 px at 720 lines, scaled with the height (down, blur and up in 2x steps); preview on (the page backdrop 0x526A53)
10:00:01.000 hud bars: Playable Eileen draws the player's curse ring (SH4PE_DrawsPlayerCurse): only companion Eileen's ring here (CurseMeter On; her small ring beside PE's while PE's can show)
10:00:02.000 [v] death presence: Room 302 (stage 1 room 2): off here (no fog; the hauntings run as stock; [ScreenEffects] DeathPresenceRoom302=1 brings it back)
10:00:03.000 [v] echo: hidden in a view: the room is not drawn (a view, a load or a menu) (stage 2 room 5)
10:00:03.000 [v] after shock: hidden in a view: the room is not drawn (a view, a load or a menu) (stage 2 room 5)
10:00:04.500 [v] echo: shown again after 1.52 s hidden (the room is not drawn (a view, a load or a menu))
10:00:04.500 [v] after shock: shown again after 1.50 s hidden (the room is not drawn (a view, a load or a menu))
10:00:05.000 [v] echo: hidden in a view: the Room 302 peeping flag (stage 1 room 1)
10:00:06.000 [v] shadows: Darkness 85 % on Soft: darkness 4B000000, the composite's K 0.502 x 0.85: inside 0.426 of the game's 0.502
10:00:07.000 [v] shadows: Darkness 70 % (of the game's inside darkness, after Playable Eileen's ShadowDarkness; Stock and Soft)
10:00:08.000 [v] shadows: Darkness 70 % on Stock: darkness 32000000, the two copies' alpha x 172 / 255 (TFACTOR): inside 0.247 of the game's 0.354 (asked 0.248)
"""
V342R = V333_END + """10:00:00.600 hud bars: Curse Meter Off / On (v3.42): On = companion Eileen's ring only; Refined never draws the player's curse ring (Playable Eileen v1.23.1+ draws it; with an older one or none, nobody does)
10:00:00.700 death presence: Room 302 (stages 1 and 0A): on ([ScreenEffects] DeathPresenceRoom302=1: the fog clears the hauntings as in v3.41)
10:00:02.000 hud bars: SH4PE_DrawsPlayerCurse is not exported (Playable Eileen up to v1.23.0): no player curse ring (Refined no longer draws it; Playable Eileen v1.23.1+ does); companion Eileen's ring at the main place
"""
# v3.43 SH343: the c1.a the soft composite drew with (read back from the device): the page and play, one not read back,
# one mismatch (an anomaly)
V343S = V342S + """10:00:09.000 [v] shadows: the Shadows page's right half drew darkness 4B000000 at Darkness 55 %: c1.a 0.276 read back (asked 0.276): the inside lets 72 % of the light through (left of the line, the game's own: 50 %)
10:00:10.000 [v] shadows: in play the composite drew darkness 4B000000 at Darkness 55 %: c1.a 0.276 read back from the device before the draw (asked 0.276; the Shadows page's right half uses the same): the inside lets 72 % of the light through (the game's own 50 %)
10:00:11.000 [v] shadows: in play the composite drew darkness 44070707 at Darkness 55 % with c1.a 0.254 (not read back: the query failed): the inside lets 75 % of the light through (the game's own 54 %)
10:00:12.000 [v] shadows: the Shadows page's right half drew darkness 32000000 at Darkness 70 %: c1.a 0.248 read back (asked 0.248): the inside lets 75 % of the light through (left of the line, the game's own: 65 %)
10:00:13.000 [v] shadows: in play the composite drew darkness 32000000 at Darkness 70 %: c1.a 0.354 read back from the device before the draw (asked 0.354; the Shadows page's right half uses the same): the inside lets 65 % of the light through (the game's own 65 %)
10:00:14.000 ANOMALY: shadows: the in-play composite: c1.a read back 0.3540, asked 0.2480 (darkness 32000000, Darkness 70 %): the draw does not use the Darkness
"""
# v3.43 PP343: Bloom, Colour Grading, Otherworld Lens (post.inc)
V343P = V333_END + """10:00:00.500 post effects: in place (drawn in the scene pass before the filter; device reset 00402DF4 hooked); Bloom Low, Colour Grading Off, Otherworld Lens On
10:00:01.000 screen effects: Grading Apartment
10:00:01.500 [v] post effects: bloom chain at 2560x1440: 1280x720 down to 160x90 (4 levels), 2 blur passes, up in 2x steps: 10 draws, 4.7 MB of render targets
10:00:01.600 [v] post effects: bloom Low drawn over the Screen Effects page preview (before the filter None)
10:00:02.000 screen effects: Filter Thermal
10:00:02.100 [v] post effects: colour grading Apartment not drawn under the filter Thermal (it sets the colours itself)
10:00:03.000 [v] post effects: the Otherworld lens fades in (stage 3 room 5; haunting strength 1.20, nearness 0.43: 100 %)
10:00:09.000 [v] post effects: the Otherworld lens fades out (stage 3 room 5; haunting strength 0.00, nearness 0.00: 0 %)
10:00:10.000 [v] post effects: the Otherworld lens fades in (stage 1 room 2; haunting strength 0.80, nearness 0.00: 40 %)
10:00:11.000 post effects: bloom off for this session: its render targets could not be made 3 times in a row (hr 8007000E)
"""
# v3.44 CS344: Bloom Very High, the pixel checks (grade and shadow composite), the shader lint line
V344C = V333_END + """10:00:00.400 [v] post effects: every screen shader in use uses proven ps.1.1 forms only (PsLint; Noir unused)
10:00:00.500 post effects: in place (drawn in the scene pass before the filter; device reset 00402DF4 hooked); Bloom Very High, Colour Grading PS2, Otherworld Lens Off
10:00:01.000 screen effects: Bloom Very High
10:00:01.100 [v] post effects: bloom Very High drawn over the Screen Effects page preview (before the filter None)
10:00:01.200 [v] post effects: colour grading PS2: pixel check ok: a fixed test draw through the grading shader, read back: 1 level(s) off its sim at most, 7.4 levels changed on average (the sim 7.5): the grade reaches the pixels
10:00:01.200 [v] post effects: colour grading PS2: the test colours 38,38,38 -> 43,50,42 (sim 43,50,42); 128,128,128 -> 124,137,121 (sim 124,137,121)
10:00:02.000 [v] post effects: colour grading Bleach: pixel check FAILED: a fixed test draw through the grading shader, read back: 22 level(s) off its sim at most, 0.0 levels changed on average (the sim 14.0): the input came through unchanged: the grading shader did not reach the pixels
10:00:03.000 [v] post effects: colour grading Otherworld: pixel check not run (a test target could not be made)
10:00:04.000 [v] shadows: pixel check (the Shadows page, darkness 4B000000 at Darkness 55 %) ok: a fixed test draw through the composite, read back: full cover alpha 0.278, asked 0.276 (lets 72 % of the light through); 3/4 cover 0.260 (asked 0.259), half 0.208 (asked 0.208), none 0.000: the Darkness reaches the pixels
10:00:05.000 [v] shadows: pixel check (in play, darkness 4B000000 at Darkness 25 %) FAILED: a fixed test draw through the composite, read back: full cover alpha 1.000, asked 0.125 (lets 0 % of the light through); 3/4 cover 0.753 (asked 0.117), half 0.502 (asked 0.094), none 0.000: the coverage itself came through: the composite shader did not run (no Darkness)
10:00:05.000 ANOMALY: shadows: pixel check (in play, Darkness 25 %): the coverage itself came through: the composite shader did not run (no Darkness) (full cover alpha 1.000, asked 0.125)
10:00:06.000 [v] shadows: pixel check (in play, darkness 32000000 at Darkness 85 %) not run (the read back (CopyRects) failed)
"""
# v3.47 PX347: the pixel checks' new lines (the source as read back, the measured offset), as post.inc / shadows.inc write them
V347PX = V333_END + """10:00:01.000 read back: GPU -> CPU through a lockable render target on this backend (CopyRects, then LockRect; first used by a pixel check, 32x4): the pixel checks and the depth probe read back this way
10:00:01.000 [v] shadows: pixel check (in play, darkness 4B000000 at Darkness 70 %) ok: a fixed test draw through the composite, read back: full cover alpha 0.353, asked 0.351 (lets 65 % of the light through); 3/4 cover 0.330 (asked 0.330), half 0.263 (asked 0.264), none 0.000: the Darkness reaches the pixels
10:00:01.000 [v] shadows: pixel check (in play, Darkness 70 %): K 0.351, coverage asked 1.000 / 0.753 / 0.502 / 0.000, read at the cells' centres (green 165 / 171 / 188 / 255); the source read back as asked
10:00:01.000 [v] pixel check alignment (shadows in play): the test draw samples 0.50 texel(s) left of the texel centres (from 3 cell edge(s); each cell's first / centre / last column, green: 210 / 165 / 165 (top 165); 168 / 171 / 171 (top 171); 179 / 188 / 188 (top 188); 222 / 255 / 255 (top 255)): the backend's half-pixel rule (KB 194); the cells are read at their centres, which it does not reach
10:00:02.000 [v] post effects: colour grading PS2: pixel check ok: a fixed test draw through the grading shader, read back: 1 level(s) off its sim at most, 9.4 levels changed on average (the sim 9.3): the grade reaches the pixels
10:00:02.000 [v] post effects: colour grading PS2: the test colours (asked -> the source -> the cell's centre read back (sim)) 38,38,38 -> 38,38,38 -> 43,50,42 (sim 43,50,42); 128,128,128 -> 128,128,128 -> 124,137,121 (sim 124,137,121); 217,217,217 -> 217,217,217 -> 205,223,198 (sim 205,223,198); 153,77,51 -> 153,77,51 -> 140,90,59 (sim 140,90,59); the source read back as asked
10:00:02.000 [v] pixel check alignment (colour grading PS2): the test draw samples 0.50 texel(s) left of the texel centres (from 6 cell edge(s); each cell's first / centre / last column, green: 25 / 50 / 50 (top 50); 93 / 137 / 137 (top 137); 180 / 223 / 223 (top 223); 156 / 90 / 90 (top 90)): the backend's half-pixel rule (KB 194); the cells are read at their centres, which it does not reach
10:00:03.000 [v] shadows: pixel check (in play, darkness 32000000 at Darkness 70 %) ok: a fixed test draw through the composite, read back: full cover alpha 0.249, asked 0.248 (lets 75 % of the light through); 3/4 cover 0.232 (asked 0.232), half 0.000 (asked 0.000), none 0.000: the Darkness reaches the pixels
10:00:03.000 [v] shadows: pixel check (in play, Darkness 70 %): K 0.248, coverage asked 1.000 / 0.753 / 0.502 / 0.000, read at the cells' centres (green 191 / 196 / 255 / 255); the source held other values in 1 cell(s) (a Clear that did not land): 00000000 (asked 80000000); the "asked" values are the sim on the source as read back
10:00:03.000 [v] pixel check alignment (shadows in play): not measurable (no two neighbouring cells 16 levels apart; 191 / 191 / 191 (top 191); 196 / 196 / 196 (top 196); 255 / 255 / 255 (top 255); 255 / 255 / 255 (top 255))
"""
# v3.45 RB345: the read back: the path that worked (dgVoodoo2 D3D11), a switch; then a log with none on its backend
V345R = V333_END + """10:00:01.000 read back: GPU -> CPU through a lockable render target on this backend (CopyRects, then LockRect; first used by a pixel check, 8x2): the pixel checks and the depth probe read back this way
10:00:01.000 [v] shadows: pixel check (the Shadows page, darkness 4B000000 at Darkness 55 %) ok: a fixed test draw through the composite, read back: full cover alpha 0.278, asked 0.276 (lets 72 % of the light through); 3/4 cover 0.260 (asked 0.259), half 0.208 (asked 0.208), none 0.000: the composite reaches the pixels
10:00:02.000 [v] depth of field: stage 2 room 4: depth probe (2560x1440, 576 samples, 11.20 ms, read back ok via the lockable render target): codes 10 40 90 120 140 100 50 20 6 (the largest 24 %); her figure 9 sample(s), nearest code 2 (her depth 627 = code 2): the scene's depth: on
10:00:03.000 [v] read back: a lockable render target failed this time (the depth probe, 2560x1440): the copy (CopyRects) failed (hr 8876086C); it worked 2 time(s) before: tried again next time
10:00:03.000 [v] read back: now through a system-memory image surface (the depth probe, 2560x1440; a lockable render target: the copy (CopyRects) failed (hr 8876086C, 1 time(s)))
"""
V345N = V333_END + """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Low; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:02.000 [v] depth of field: stage 2 room 4: depth probe (2560x1440, 0 samples, 0.50 ms, no read back): codes 0 0 0 0 0 0 0 0 0 (the largest 0 %); her figure 0 sample(s), nearest code -1 (her depth 627 = code 2): not probed: no read back: on
10:00:03.000 read back: no GPU -> CPU read back on this backend (a lockable render target: the copy (CopyRects) failed (hr 8876086C, 2 time(s)); a system-memory image surface: the copy (CopyRects) failed (hr 8876086C, 2 time(s)); last by a pixel check, 8x2): the pixel checks are off and the depth probe does not run for this session (the effects draw as before; depth of field unprobed)
10:01:00.000 [v] depth of field: stage 2 room 4: drawn in 3000 of 3010 frames it was asked for (not drawn: the room's depth probe is pending 10; the cut-scene's own focus 0); skipped by design: none; focus 600 .. 700; ours 0.050 ms a frame on average, 0.100 at most; Always Low; probe: not probed: no read back: on; render targets 10.6 MB
10:02:00.000 [v] depth of field: stage 2 room 5: drawn in 2000 of 2000 frames it was asked for (not drawn: none; the cut-scene's own focus 0); skipped by design: none; focus 600 .. 900; ours 0.050 ms a frame on average, 0.100 at most; Always Low; probe: not probed: no read back: on; render targets 10.6 MB
"""
V343O = V333_END + """10:00:00.500 post effects: off ([ScreenEffects] PostEffects=0): no Bloom, Colour Grading or Otherworld Lens rows
"""

# v3.38 HB338: the curse meter under Hide Gauge, the Performance readout's place (hudbars.inc, perfhud.inc)
V338H = V333_END + """10:00:01.000 hud bars: Hide Gauge on: the curse meter fades with the health gauge (5 s without a change of its own, then 1 s; up while Possessed)
10:00:02.000 [v] perf: readout under Playable Eileen's HUD ([HUD] X 24, Y 24, Scale 1.00) (2048x1536, S 1.000; the HUD box 75..401 x 75..401 px): its box from 9, 429 px
10:00:03.000 [v] perf: readout at the top-left corner, clear of the stock health gauge (1920x1080, S 1.333; the HUD box 299..867 x 51..171 px): its box from 6, 6 px
10:00:10.000 [v] hud bars: Hide Gauge: the curse meter faded out: 5 s without a change, then 1 s (gauge fade 0.00)
10:00:20.000 [v] hud bars: Hide Gauge: companion Eileen's small ring shown: woken by the left-alone glyph (gauge fade 0.00)
10:00:30.000 [v] hud bars: Hide Gauge: the curse meter shown: with the health gauge (gauge fade 0.70)
10:00:40.000 [v] hud bars: Hide Gauge: the curse meter faded out: hidden with the HUD (pause, event) (gauge fade 0.00)
"""


V337I = V333_END + """10:00:00.100 inventory: Extended Toolbelt on ([Gameplay] ExtendedToolbelt On; 33 sites from 004F4A09 to 0053DED0), Stackable Items off (StackableItems Off; 10 sites), stack guards in (00463607 thief cap, 004F6A30 stacked break, 004F5DB2 use one: always)
10:05:00.000 [v] extended toolbelt: stays on: page 2 holds 7 item(s) for the Storage Chest and it has room for 3 (126 places): store or use some, then turn it off
10:06:00.000 [v] stackable items: on (10 exe sites; up to 99 a stack); 2 belt slot(s) show their count now
10:07:00.000 [v] inventory: toolbelt flips 12, overflows to page 2 3, page-2 story removals 1, re-equips from page 2 2, rounds fired from page 2 40, cross-page reloads 4, broken page-2 medallions 0; stacks: merges 9, chest take-outs 2, stacked breaks 1, broken ones dropped (no room) 0, full-belt pickups 1
10:08:00.000 [v] extended toolbelt: off: page 2's 3 item(s) moved: 1 to page 1 (the weapon in hand / the medallion in use), 2 into the Storage Chest (now 40 entries)
"""

# v3.39 PR339: the Renderer row and the Opening skip (presentation.inc, renderer.inc); the perf summary with the readout off
V339R = V333_END + """10:00:00.050 renderer: dgVoodoo.conf is Direct3D 11 (16-bit) (d3d11fd_rt16, C7E9253A95A07A1466306F417978204A); row open (offered); manifest read (4 offered, 4 recognised only); d3d9.dll CAA75C55D9B3121D17433BD3B38C7BB2 (dgVoodoo2 2.87.6)
10:00:00.060 opening: Skip Logos ([Window] Opening): 0042CD6A -> the skip (no KONAMI / KCET logos, no notice)
10:00:00.900 opening: the boot screens skipped (KONAMI, KCET, the notice; Skip Logos), 900 ms after the start: gamma 0 applied, the fade black, on to the title
10:00:01.000 perf: Direct3D: GOG -> dgVoodoo2, Direct3D 11 (16-bit) (Option 4's first row description; d3d9.dll from the game folder, dgVoodoo.conf present, OutputAPI "d3d11_fl11_0", d3d12.dll not loaded, d3d11.dll loaded)
10:01:00.000 renderer: Direct3D 12 (d3d12): not replaced: dgVoodoo.conf could not be replaced (error 5); dgVoodoo.conf left as it was
10:02:00.000 renderer: Direct3D 11 (16-bit) (d3d11fd_rt16, C7E9253A95A07A1466306F417978204A) -> Direct3D 12 (d3d12, 67FDE0CF1FA6E95EFB53F0F398540F4E): dgVoodoo.conf replaced (dgVoodoo.conf.new written and checked first); it applies at the next start (dgVoodoo reads dgVoodoo.conf when the game starts; running now: Direct3D 11 (16-bit))
10:02:00.001 opening: Fast saved ([Window] Opening); it applies at the next start (this start: Skip Logos)
10:05:00.000 [v] perf: the last 5 minutes: 300 s, 18000 frames, 60.0 fps on average, the lowest 1% low 52.3 fps (now 58.1, p99 17.2 ms), worst frame 41.0 ms, Refined 1.20 ms a frame (17000 ledger frames), address space 812 of 2048 MB (most 840)
"""

# v3.41 DP341: Death Presence's draw gate (deathpresence_draw.inc DpGateFrame); its room line still names the room
V341D = V333_END + """10:00:00.200 [v] death presence: stage 1 room 1: shown again after 0.32 s hidden (the start; still for 19 frames)
10:00:30.000 [v] death presence: stage 1 room 1: hidden: the room is not drawn (a view, a load or a menu)
10:00:52.000 [v] death presence: stage 1 room 1: still hidden after 20 s: the room is not drawn (a view, a load or a menu) (her model drawn no)
10:01:40.000 [v] death presence: stage 1 room 1: shown again after 70.25 s hidden (the room is not drawn (a view, a load or a menu); still for 18 frames)
10:02:00.000 [v] death presence: stage 1 room 1: hidden: the Room 302 peeping flag
10:02:05.000 [v] death presence: stage 1 room 1: shown again after 5.10 s hidden (the Room 302 peeping flag; still for 18 frames)
10:03:00.000 [v] death presence: stage 2 room 1: hidden: a room change
10:03:00.600 [v] death presence: stage 2 room 1: shown again after 0.61 s hidden (a jump of her position; still for 18 frames)
10:03:04.000 death presence: stage 2 room 1 (scene pass, look full): 4714 triangles, 447 sprites a frame (0 over the list, 0 ribbons over theirs), her model drawn yes, 0 being(s) shown, walls min 205 mean 3960 (R 400), viewport 3D, eye ok, resource misses 0, the slowest frame 2.11 ms; depth: exact, projection camera (m22 -0.00125156 m32 50.0626; per-model -0.00125156 50.0626), near 50 far 40000, camera 654 from her
10:04:00.000 [v] death presence: stage 2 room 1: a move of the player stayed pending for 2 s: no longer waited for
"""

# v3.38 EN338: Enemies Follow's lines (enemies.inc)
V338F = V333_END + """10:00:00.100 enemies: Wheelchair 85060002 (home room 12) was recorded in room 7 (state 01; it followed in v3.37): it goes home (Wheelchairs stay vanilla)
10:00:01.000 [v] enemies: monster 85040003 (type 03) spotted you in room 4 (came near you; 650 units away): it follows you through your next door, however far away it is then
10:00:02.000 [v] enemies: copy 1E001005 (type 0A) spotted you in room 4 (saw you; 2100 units away): it follows you through your next door, however far away it is then
10:00:03.000 enemies: through door 7 from room 4 to 5: 3 follow (2 monster(s), 1 of them copies, 1 ghost(s); 3 from that room, 0 pursuing from other rooms or on their way): 85040003 monster 03, 1E001005 copy 0A, FFFF0007 ghost 0B; 1 wait for a later door (0 FollowMax 32 full, 0 files, 1 story rule, 0 down in their room), 0 already here, 0 stopped, 2 in that room had not spotted you
10:00:03.001 [v] enemies: monster 8F030002 (type 11) does not come from room 3 into room 4: room 5:3 before story flag 3BF (30 s there set it: Richard's scripted exit) (it keeps pursuing you)
10:00:06.000 enemies: follower 85040003 (type 03) came through the door into room 5 after 3.0 s
10:00:07.000 [v] enemies: copy 1E001005 (type 0A) waits in front of room 5: hit shapes (24 kept free) (it comes once there is space, or through a later door)
10:00:08.000 [v] enemies: ghost FFFF0007 waits outside room 5: the room's enemy list is full (40) (it comes once there is space)
10:00:09.000 enemies: copy 1E001005 (type 0A) came through the door into room 5 after 7.5 s
10:00:20.000 enemies: through door 3 from room 5 to 6: 5 follow (4 monster(s), 2 of them copies, 1 ghost(s); 2 from that room, 3 pursuing from other rooms or on their way): a, b; 0 wait for a later door (0 FollowMax 32 full, 0 files, 0 story rule, 0 down in their room), 1 already here, 1 stopped, 0 in that room had not spotted you
10:00:21.000 [v] enemies: monster 85040003 (type 03 v0) stops pursuing you in room 6: killed
"""

# v3.41 SH341: the one Soft edge, the kept pause targets, the GPU pause picture, a read back (PreviewKey)
V341S = V333_END + """10:00:00.050 shadows: [Shadows] Edge=Softer (v3.40) reads as Soft: v3.41 has one soft edge, twice as wide as v3.40's Softer
10:00:00.100 shadows: hooks in place (the composite's draw 0055FE43, the device reset 00402E0D); Edge Soft; Soft 12.0 px at 720 lines, scaled with the height (down, blur and up in 2x steps); preview on (the page backdrop 0x526A53)
10:00:05.000 [v] shadows: Soft at 2560x1440: down to 320x180 (3 level(s)), 1 blur pass(es) (offsets 0.96), up in 2x steps: a 24.0 px edge (asked 24.0); 7 draws, at most a 2x stretch; 4.8 MB of render targets
10:00:05.001 [v] shadows: render target made: half size 1280x720 (3.5 MB; ours now 3.5 MB)
10:01:00.000 [v] shadows: render target made: the paused scene 2560x1440 (14.1 MB; ours now 18.9 MB)
10:01:00.001 [v] shadows: render target made: the paused mask 2560x1440 (14.1 MB; ours now 33.0 MB)
10:01:00.002 [v] shadows: the paused scene kept for the Shadows page: 2560x1440 picture + mask (28.1 MB; targets made 0.21 ms, copied 0.10 ms), darkness 4B000000 (frame 7000)
10:01:00.010 [v] screen effects: the pause picture kept on the GPU for the Screen Effects page: 2560x1440 (14.1 MB; target made 0.30 ms, copied 0.12 ms; nothing read back)
10:01:02.000 [v] shadows: the Shadows page's preview: the paused scene, split Stock | the chosen edge (the paused scene)
10:01:09.000 [v] shadows: the pause ended: its full-size targets (42.2 MB: the preview's copies and the pause picture) are kept for the next pause (the address space has 1300 MB left); ours now 47.0 MB
10:01:30.000 [v] shadows: the paused scene kept for the Shadows page: 2560x1440 picture + mask (28.1 MB; targets kept from an earlier pause: 0.00 ms, copied 0.09 ms), darkness 4B000000 (frame 8000)
10:01:30.010 [v] screen effects: the pause picture kept on the GPU for the Screen Effects page: 2560x1440 (14.1 MB; target kept from an earlier pause: 0.00 ms, copied 0.11 ms; nothing read back)
10:01:40.000 [v] screen effects: a frame read back from the GPU (2560x1440, route 2): copy 0.40 ms, read back 29.10 ms, shrink 2.00 ms
10:02:00.000 [v] shadows: room 1:02: 1200 composites over 1200 frames (at most 1 in a frame), 1200 soft; ours 0.050 ms a composite on average, 0.300 at most; edge Soft; render targets 47.0 MB
"""
# v3.41 EN341: ghost copies made in another room without their record (enemies.inc EnmFollowArrivals / EnmReplayCopyWanderers)
V341G = V333_END + """10:00:03.000 enemies: through door 37 from room 7 to 4: 2 follow (0 monster(s), 2 of them copies, 2 ghost(s); 2 from that room, 0 pursuing from other rooms or on their way): 1E001C09 ghost copy 0B, 1E001C05 ghost copy 0B; 0 wait for a later door (0 FollowMax 32 full, 0 files, 0 story rule, 0 down in their room), 0 already here, 0 stopped, 0 in that room had not spotted you
10:00:06.000 enemies: copy 1E001C09 (type 0B) came through the door into room 4 after 3.0 s
10:00:06.000 [v] enemies: ghost copy 1E001C09 (type 0B v3) came into room 4 as the game's own ghosts arrive: made without its record, standing at full HP (the room rule keeps ghosts out of room 4, and the game does not create a ghost whose record is there)
10:00:30.000 [v] enemies: ghost copy 1E001C05 (type 0B v0) is back in room 4 as the game's own ghosts arrive: made without its record, standing at full HP (the room rule keeps ghosts out of room 4, and the game does not create a ghost whose record is there)
"""

# v3.41 VW341: the window views' black sides and the Borderless edge-cover lines
V341W = V333_END + """10:00:00.100 window views: Room 302's window views keep the 4:3 view with black sides in wide shapes (0054CC10 hooked)
10:01:00.000 [v] window views: Room 302's window view: black sides 321 | 320 px beside the 4:3 view (2560x1440)
10:02:00.000 [v] window views: Room 302's window view: black sides 321 | 320 px beside the 4:3 view (2560x1440)
10:03:00.000 [v] window: borderless edges: 1 window(s) above the game cover its edges: right edge 2x1374 at 2558,15 (class Chrome_WidgetWin_1, its invisible border); the game is not in front (another program is active)
10:04:00.000 [v] window: borderless edges: nothing covers them now
10:05:00.000 [v] window: borderless edges: 1 window(s) above the game cover its edges: bottom edge 2560x2 at 0,1438 (class Shell_SecondaryTrayWnd, its frame); the game is in front
"""

# v3.42 EG342: the 2D edge decision lines (sh4windowmod.c SetConstants2D)
V342E = V333_END + """10:00:00.200 [v] 2D edges: 1024x768: the 2D canvases sit on pixel edges (half a pixel left / up: clip -0.000977, +0.001302), so full-screen pictures, fills and the grid cover column 0 / row 0 with half a pixel to spare; no black sides (4:3 or narrower)
10:00:00.300 [v] 2D edges: 2560x1440: the 2D canvases sit on pixel edges (half a pixel left / up: clip -0.000391, +0.000694), so full-screen pictures, fills and the grid cover column 0 / row 0 with half a pixel to spare
10:00:00.300 [v] 2D edges: 2560x1440: black sides 321 | 321 px (pixel columns 0..320 and 2239..2559), drawn as quads 1 px past the screen edges after the Clear
"""
# v3.63.1 PX363: the picture-edge inset lines (pxedge.inc) and the switch
V3631PX = V342E + """10:00:01.000 [v] 2D edges: picture edges: the title / Options backdrop (from 00553286) at 5120x1440: its picture ends inside its 512x512 texture (u 0.0 .. 512.0, v 0.0 .. 448.0): the bottom edge drawn half a texel in (24 vertices), so the last screen row does not blend in the texture's unused texels
10:00:02.000 [v] 2D edges: picture edges: the Load Game screen (from 00570584) at 5120x1440: its picture ends inside its 512x512 texture (u 0.0 .. 512.0, v 0.0 .. 448.0): the bottom edge drawn half a texel in (3 vertices), so the last screen row does not blend in the texture's unused texels
"""
V3631PX_OFF = V342E + """10:00:01.000 2D edges: [Window] PictureEdgeFix=0: the title / Options backdrop and the Load Game picture are drawn as in v3.63.0 (their last screen row blends in the texture's unused rows: a light line along the bottom)
"""

# v3.43 DF343: Depth of Field's lines (dof.inc)
V343D = V333_END + """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Low; probe on (once per room); preview on (the page backdrop 0x526A53, chained)
10:00:05.000 depth of field: first frame drawn (Always, Low): focus 1450 (the player), 3 slice(s), 3 blurred band(s), 0.41 ms; render targets 10.6 MB
10:00:05.100 [v] depth of field: stage 2 room 1: depth probe (2560x1440, 576 samples, 3.10 ms, read back ok): codes 10 40 90 120 140 100 50 20 6 (the largest 24 %); her figure 9 sample(s), nearest code 3 (her depth 1450 = code 3): the scene's depth: on
10:01:00.000 [v] depth of field: stage 2 room 1: drawn in 3500 of 3520 frames it was asked for (no focus 10, the probe 0; the cut-scene's own focus 0); focus 900 .. 2100; ours 0.420 ms a frame on average, 1.250 at most; Always Low; probe: the scene's depth: on; render targets 10.6 MB
10:01:00.100 [v] depth of field: stage 2 room 2: depth probe (2560x1440, 576 samples, 2.90 ms, read back ok): codes 0 0 0 0 0 0 0 570 6 (the largest 99 %); her figure 0 sample(s), nearest code -1 (her depth 1450 = code 3): flat (one depth almost everywhere: cleared or overwritten): off in this room
10:01:30.000 [v] depth of field: DepthOfField Cut-scenes (Strength Low)
10:01:31.000 [v] depth of field: Strength High (DepthOfField Cut-scenes)
10:01:40.000 [v] depth of field: the paused scene kept for the Depth of Field page: 2560x1440 copy + blur levels + its depth map (focus 1450, frame 9000)
10:02:00.000 [v] depth of field: stage 2 room 2: drawn in 0 of 300 frames it was asked for (no focus 0, the probe 290; the cut-scene's own focus 0); focus 0 .. 0; ours 0.000 ms a frame on average, 0.000 at most; Cut-scenes High; probe: flat (one depth almost everywhere: cleared or overwritten): off in this room; render targets 10.6 MB
10:03:00.000 depth of field: off for this session: the scene could not be copied (CopyRects) (hr 80004005): nothing is drawn from now on
"""

# v3.44 DF344: the room line's reasons (every asked frame not drawn has one; by-design skips apart)
V344D = V333_END + """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Low; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:04.000 [v] depth of field: stage 2 room 4: not drawn: the room's depth probe is pending (DepthOfField Always)
10:00:05.000 depth of field: first frame drawn (Always, Low): focus 1450 (the player), 3 slice(s), 3 blurred band(s), 0.41 ms; render targets 10.6 MB
10:01:00.000 [v] depth of field: stage 2 room 4: drawn in 3000 of 3146 frames it was asked for (not drawn: the player is behind the camera or too far 136, the room's depth probe is pending 10; the cut-scene's own focus 0); skipped by design: paused or an overlay 400; focus 900 .. 2100; ours 0.420 ms a frame on average, 1.250 at most; Always Low; probe: the scene's depth: on; render targets 10.6 MB
10:01:40.000 [v] depth of field: the paused scene kept for the Screen Effects preview: 2560x1440 copy + blur levels + its depth map (focus 1450, frame 9000)
10:02:00.000 [v] depth of field: stage 1 room 2: drawn in 0 of 0 frames it was asked for (not drawn: none; the cut-scene's own focus 0); skipped by design: Room 302's first-person view 900, paused or an overlay 50; focus 0 .. 0; ours 0.000 ms a frame on average, 0.000 at most; Always Low; probe: not probed: on; render targets 10.6 MB
10:03:00.000 [v] depth of field: stage 2 room 2: drawn in 0 of 946 frames it was asked for (not drawn: the player's position could not be projected 946; the cut-scene's own focus 0); skipped by design: none; focus 0 .. 0; ours 0.000 ms a frame on average, 0.000 at most; Always Low; probe: not probed: on; render targets 10.6 MB
"""


# v3.45 QS345: DoF Strength Low / Medium / High and the one-time migration of a v3.44 Low
V345D = V333_END + """10:00:00.090 depth of field: [ScreenEffects] DofStrength=Low (v3.43 / v3.44) is v3.45's Medium (the same look; v3.45 has a new, gentler Low): written as Medium (marker DofStrengthV=345)
10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Medium; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:01:30.000 [v] depth of field: Strength Low (DepthOfField Always)
10:01:31.000 [v] depth of field: DepthOfField Cut-scenes (Strength Low)
10:01:32.000 [v] depth of field: Strength High (DepthOfField Cut-scenes)
"""


# v3.47 DF347: the depth of field eases in (the install's ramp line, the first frame), and the fallback without the blend shader
V347D = V333_END + """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Medium; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:00.101 [v] depth of field: the blur eases in: Low 4 far + 4 near slices, Medium 8 + 4, High 12 + 8 (a quarter level each, the ramps centred on v3.46's steps)
10:00:05.000 depth of field: first frame drawn (Always, Medium): focus 627 (the player), 12 slice(s), 12 blurred band(s), 0.41 ms; render targets 33.6 MB; eased in (a quarter level a step)
10:01:00.000 [v] depth of field: stage 2 room 4: drawn in 3000 of 3010 frames it was asked for (not drawn: the room's depth probe is pending 10; the cut-scene's own focus 0); skipped by design: none; focus 600 .. 700; ours 0.120 ms a frame on average, 0.300 at most; Always Medium; probe: the scene's depth: on; render targets 33.6 MB
"""
V347DN = V333_END + """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength High; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:05.000 depth of field: the blend shader (bloom's up-step) could not be made: the blur steps by whole levels here (not eased in)
10:00:05.001 depth of field: first frame drawn (Always, High): focus 627 (the player), 20 slice(s), 5 blurred band(s), 0.30 ms; render targets 33.6 MB; whole levels (no blend shader: not eased in)
"""

# v3.59 DF359: Ultra, the gentler Medium / High (a stored High kept and noted once), Spirit Vision kept sharp, the hidden DofSpirit
V359D = V333_END + """10:00:00.090 depth of field: [ScreenEffects] DofStrength=High: kept; v3.59's High is a bit gentler than before (Ultra is v3.58's High)
10:00:00.091 depth of field: the marker DofStrengthV=345 -> 359 written (not noted again)
10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength High; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:00.101 [v] depth of field: the blur eases in: Low 4 far + 4 near slices, Medium 6 + 4, High 11 + 7, Ultra 12 + 8 (a quarter level each; Low and Ultra centred on v3.46's steps, Medium and High a bit gentler)
10:00:05.000 depth of field: first frame drawn (Always, High): focus 627 (the player), 18 slice(s), 18 blurred band(s), 0.41 ms; render targets 33.6 MB; eased in (a quarter level a step)
10:00:20.000 depth of field: Spirit Vision draws: depth of field keeps out of it (its edge world, ghosts, auras and soul fires stay sharp; the room line counts these frames as "Spirit Vision (its world stays sharp)"; [ScreenEffects] DofSpirit=1 blurs first, as v3.58)
10:00:20.001 [v] depth of field: stage 2 room 4: skipped: Spirit Vision (its world stays sharp) (DepthOfField Always)
10:00:30.000 [v] depth of field: Strength Ultra (DepthOfField Always)
10:01:00.000 [v] depth of field: stage 2 room 4: drawn in 3000 of 3010 frames it was asked for (not drawn: the room's depth probe is pending 10; the cut-scene's own focus 0); skipped by design: Spirit Vision (its world stays sharp) 1200; focus 600 .. 700; ours 0.120 ms a frame on average, 0.300 at most; Always Ultra; probe: the scene's depth: on; render targets 33.6 MB
"""
V359DK = V333_END + """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Cut-scenes, Strength Ultra; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:00.102 depth of field: [ScreenEffects] DofSpirit=1: the blur is drawn under Spirit Vision too (v3.58's order: its edge world is built from the blurred frame)
"""


# v3.46 OM346: Stick Movement's lines (omni.inc), in the formats the dll writes
OM_INSTALL = ("omni: %s (005543C0 after 00553D20: the stick floats; raw axes from GetDeviceState on the game's pad or the call "
              "sites 00407B15 / 00407B28, picked by a self-check); [Input] OmniMove %s, OmniDeadZone %s; gameplay only")
V346O = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'Off', '0.30') + """
10:00:05.000 omni: OmniMove Direction (was Off; Options)
10:00:05.100 omni: bindings: TurnRight 0003, TurnLeft 0001, MoveForward 0401, MoveBackward 0403 = the left stick (stock)
10:00:06.000 [v] omni: the stick is pushed in game state 6 / 2, overlay 2, phase 2: not gameplay, the game's own input stays
10:00:06.500 [v] omni: the stick is pushed in game state 6 / 2, overlay 2, phase 2: not gameplay, the game's own input stays
10:00:09.000 omni: self-check (check 1): GetDeviceState 40 of 40 agree, call sites 40 of 40 agree: source GetDeviceState
10:01:00.000 omni: OmniMove Analog (was Direction; Options); with Playable Eileen her walk / run speed stays its own (WalkInput / RunInput)
10:01:00.001 [v] omni: Direction: since the last change 3000 frame(s) written (0 of them from the call sites), 0 stopped inside the dead zone
10:02:00.000 ANOMALY: omni: GetDeviceState agreed with the game's direction bits in only 500 of 600 frames: self-check again with the other source
10:02:02.000 omni: self-check (check 2): GetDeviceState 0 of 0 agree, call sites 40 of 40 agree: source call sites
10:02:30.000 omni: [Input] OmniDeadZone read again: 0.25 (was 0.30)
10:03:00.000 omni: [Input] OmniMove read again: Off (was Analog)
10:03:00.001 [v] omni: Analog: since the last change 2000 frame(s) written (1500 of them from the call sites), 12 stopped inside the dead zone
"""
V346N = V333_END + """10:00:00.100 omni: 005543C0 (call 00553D20) is not the stock code (another mod?): Stick Movement does nothing
10:00:00.101 """ + OM_INSTALL % ('OFF', 'Direction', '0.30') + """
10:00:00.102 ANOMALY: omni: [Input] OmniMove is Direction but the hook is not in: the stick stays 8-way
"""
V346B = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'Analog', '0.25') + """
10:00:01.000 omni: bindings: TurnRight 3580, TurnLeft 3480, MoveForward 2001, MoveBackward 2003 = not a stick: Stick Movement does nothing until movement is on a stick (the left stick, or the sticks swapped)
10:00:02.000 omni: self-check (check 1): GetDeviceState 3 of 40 agree, call sites 2 of 40 agree: source none (neither matches the game's own direction bits: the game's 8 directions stay)
10:00:02.001 ANOMALY: omni: no raw stick source matches the game's direction bits (GetDeviceState 3 of 40, call sites 2 of 40 agree): Stick Movement does nothing this session
10:00:03.000 omni: the swapped-stick bindings need GetDeviceState, which is not used this session: the game's 8 directions stay
10:00:04.000 omni: faulted (code C0000005): Stick Movement is off for this session
"""
# v3.47 CT347: the row on Option 2, Playable Eileen's answer, the focus-loss lines (omni.inc OmRowInstall / OmPeProbe / OmFailTick)
V347O = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'Off', '0.30') + """
10:00:00.200 omni: the Stick Movement row is on Option 2 (Control), row 7 of 8 above Exit: Off
10:00:05.000 omni: Playable Eileen does not read SH4R_StickAmount (no SH4PE_StickAmountOn): her speed stays her own
10:00:06.000 omni: OmniMove Analog (was Off; Options); with Playable Eileen her walk / run speed stays its own (WalkInput / RunInput)
10:01:00.000 [v] omni: GetDeviceState on the game's pad failed (hr 8007001E) while the game window is not in front (focus lost): the game's own input until it reads the pad again
10:01:05.000 [v] omni: GetDeviceState reads the game's pad again after 300 failed frame(s) (the game window was not in front)
10:02:00.000 [v] omni: GetDeviceState on the game's pad failed (hr 8007001E) for 4 frame(s) around a focus loss (the game window not in front): it reads the pad again
10:03:00.000 ANOMALY: omni: GetDeviceState on the game's pad failed (hr 8007001E) after the game's own read, 61 frame(s) with the game window in front so far: those frames the game's own input
10:03:02.000 omni: GetDeviceState reads the game's pad again after 120 failed frame(s)
10:04:00.000 omni: Playable Eileen follows Analog's push (SH4PE_StickAmountOn 1): her walk / run speed scales with it
"""
V347N = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'Direction', '0.30') + """
10:00:00.200 omni: no Options pages (see above): no Stick Movement row; [Input] OmniMove still applies (also edited while the game runs)
"""
# v3.48 OM348: Omni-Directional Movement, Off / On: an old value written back at the start, the new names, an old value read
# again while the game runs, an unknown value, the faults (omni.inc OmReadIni / OmParseLogged / OmRowInstall / OmPeProbe)
V348O = V333_END + """10:00:00.050 omni: [Input] OmniMove=Analog (v3.46 / v3.47) is On now (Omni-Directional Movement: Off / On; On = v3.47's Analog): written as On
10:00:00.100 """ + OM_INSTALL % ('in', 'On', '0.30') + """
10:00:00.200 omni: the Omni-Directional Movement row is on Option 2 (Control), row 7 of 8 above Exit: On
10:00:05.000 omni: Playable Eileen follows the stick's push (SH4PE_StickAmountOn 1): her walk / run speed scales with it
10:00:06.000 omni: OmniMove Off (was On; Options)
10:00:07.000 omni: OmniMove On (was Off; Options)
10:00:09.000 omni: self-check (check 1): GetDeviceState 40 of 40 agree, call sites 40 of 40 agree: source GetDeviceState
10:01:00.000 omni: [Input] OmniMove=Direction (v3.46 / v3.47) is read as On (Omni-Directional Movement); the next start writes it as On
10:02:00.000 omni: [Input] OmniMove read again: Off (was On)
10:02:00.001 [v] omni: On: since the last change 900 frame(s) written (0 of them from the call sites), 3 stopped inside the dead zone
10:03:00.000 omni: [Input] OmniMove=Fast is not Off or On (0, 1): Off
"""
V348F = V333_END + """10:00:00.050 omni: [Input] OmniMove=2 (v3.46 / v3.47) is On now (Omni-Directional Movement: Off / On; On = v3.47's Analog): could not be written to SH4Refined.ini (error 5): On for this start, the next start tries again
10:00:00.100 """ + OM_INSTALL % ('in', 'On', '0.30') + """
10:00:00.200 omni: no Options pages (see above): no Omni-Directional Movement row; [Input] OmniMove still applies (also edited while the game runs)
10:00:01.000 omni: bindings: TurnRight 3580, TurnLeft 3480, MoveForward 2001, MoveBackward 2003 = not a stick: Omni-Directional Movement does nothing until movement is on a stick (the left stick, or the sticks swapped)
10:00:04.000 omni: faulted (code C0000005): Omni-Directional Movement is off for this session
10:00:04.001 ANOMALY: omni: the stick hook faulted: Omni-Directional Movement is off for this session
"""
# v3.49 LK349: the analog look ([Input] OmniLook; omni.inc OmInstall / OmReadLook / OmIniReread / OmLookBindNow /
# OmLookCheckLog / OmLookFlush), in the formats the dll writes
OL_START = ("omni: look: [Input] OmniLook %s (the analog look in Room 302's first-person view; while Omni-Directional Movement is "
            "On, with GetDeviceState the confirmed source and the look on a stick: the raw stick into stick[1] 01236C54 / "
            "01236C58, dead zone 0.20); Room 302's X-turns rule for the left stick's x: on")
OL_COUNT = ("[v] omni: look: %s, %d s (%s): the look stick pushed %d frame(s): %d analog (OmniLook Room302), the game's own %d "
            "(OmniLook not here %d, a look key %d, no pad read %d, look self-check %s %d, look not on a stick %d); the game's "
            "reversal latch %d frame(s) (x %d, y %d); a push the game's 8-way look missed %d frame(s); the right stick's turn "
            "kept from a small sideways push %d frame(s) (X turns)")
V349L = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'On', '0.30') + """
10:00:00.101 """ + OL_START % 'Room302' + """
10:00:05.000 omni: look bindings: LookRight 1403, LookLeft 1401, LookUp 0801, LookDown 0803 = the right stick (stock)
10:00:06.000 omni: look self-check: GetDeviceState 40 of 40 agree with the game's look bits: the analog look is on (OmniLook Room302)
10:05:00.000 """ + OL_COUNT % ('Room 302', 294, 'left', 5000, 4900, 100, 0, 60, 30, 'GetDeviceState', 10, 0, 120, 80, 40, 700, 2000) + """
10:06:00.000 omni: [Input] OmniLook read again: All (was Room302)
10:07:00.000 """ + OL_COUNT % ('stage 2', 60, 'Omni-Directional Movement Off', 300, 0, 300, 300, 0, 0, 'pending', 0, 0, 5, 5, 0, 20, 0) + """
10:08:00.000 omni: [Input] OmniLook=Sometimes is not Off, Room302 or All (0, 1, 2): Room302
"""
V349LN = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'On', '0.30') + """
10:00:00.101 """ + OL_START % 'Room302' + """
10:00:05.000 omni: look bindings: LookRight 3180, LookLeft 3280, LookUp 3380, LookDown 3480 = not a stick: the game's own look (no analog look)
10:00:06.000 omni: look self-check: GetDeviceState 3 of 40 agree with the game's look bits: the game's own 8-way look stays this session
10:00:06.001 ANOMALY: omni: the look stick's GetDeviceState axes agreed with the game's look bits in only 3 of 40 frames: no analog look this session
"""
V348W = V333_END + """10:00:00.050 omni: [Input] OmniMove=Direction (v3.46 / v3.47) is On now (Omni-Directional Movement: Off / On; On = v3.47's Analog): not written (SH4Refined.ini could not be made this start: nothing is written)
10:00:00.100 """ + OM_INSTALL % ('in', 'On', '0.30') + """
10:00:00.200 omni: Option 2's table is not the stock one (10001234, 9 rows): no Omni-Directional Movement row; [Input] OmniMove still applies
"""


# v3.47 RG347: Refined's own Regeneration (regen.inc), in the formats the dll writes
RG_INSTALL = ("regeneration: %s (no exe patch; tick 004EF982, heals through 0052D1D0 PlayerHealAmount, aura check [010A3320] / "
              "[010A2EE0], Room 302 after its own heal ends); [Gameplay] Regen %s (%s %% of max health a minute), RegenDelay %s s; "
              "who heals now: %s")
# v3.48 RZ348: the Randomizer's lines (randomizer.inc)
RZ_INSTALL = ('randomizer: [Randomizer] Items %s, KeepSpecials Off, Room302 In, PerVisit On, Seed 123456; self-check: %d plain '
              'pickup(s) and 27 weapon spot(s) in 17 script(s) (stock 137 / 27)%s; 19 weapons may move; applied at each room load '
              'through 004F0AF8 (patch-and-restore of the item and record words, no exe patch)')
V348RZ = V333_END + """10:00:00.040 randomizer: [Randomizer] Seed was "0" (missing, 0 or not a number): rolled 123456 and written
10:00:00.041 """ + RZ_INSTALL % ('Random', 137, ': the stock scripts') + """
10:00:05.000 randomizer: the first room load through 004F0AF8 (stage 2 room 1): Items Random
10:00:05.001 randomizer: stage 2 visit 0: Random, 12 of 12 pickup(s) in the pool (7 weapon spot(s)), 10 changed (seed 123456, Keep Specials Off, Room 302 In, Change Each Visit On, world visit 1); Holy Candle 1 (stock 0), Saint Medallion 0 (stock 0), Sword of Obedience 0 (stock 0), weapons 4 (stock 7)
10:00:09.000 randomizer: room 2:5 (visit 0, #1): 1 of 1 pickup(s) changed, 0 weapon(s) (Items Random)
10:00:09.001 [v] randomizer: room 2:5: bit 63 Pistol Bullets -> Holy Candle
10:00:40.000 randomizer: room 2:5 (visit 0, #2): 1 of 1 pickup(s) changed, 1 weapon(s) (Items Random)
10:01:00.000 randomizer: Items Shuffle (was Random; applies at the next room load)
10:01:01.000 randomizer: New Seed 777 (was 123456; saved; applies at the next room load)
10:01:02.000 randomizer: PerVisit Off (was On; applies at the next room load)
10:01:30.000 randomizer: stage 2 visit 1: Shuffle, 25 of 25 pickup(s) in the pool (7 weapon spot(s)), 20 changed (seed 777, Keep Specials Off, Room 302 In, Change Each Visit Off, world visit 0); Holy Candle 3 (stock 3), Saint Medallion 1 (stock 1), Sword of Obedience 1 (stock 1), weapons 7 (stock 7)
10:01:31.000 randomizer: room 2:7 (visit 1, #0): 2 of 3 pickup(s) changed, 1 weapon(s) (Items Shuffle); some words were not the stock value: left as found
10:01:31.001 ANOMALY: randomizer: room 2:7: 1 pickup word(s) did not hold the stock value (another mod?): left as found
10:02:00.000 randomizer: [Randomizer] KeepSpecials read again: On (applies at the next room load)
10:02:30.000 randomizer: stage 3 visit 1: Random, 12 of 18 pickup(s) in the pool (1 weapon spot(s)), 9 changed (seed 777, Keep Specials On, Room 302 In, Change Each Visit Off, world visit 0); Holy Candle 0 (stock 0), Saint Medallion 0 (stock 0), Sword of Obedience 0 (stock 1), weapons 1 (stock 1); fewer Swords of Obedience than the stock (no guarantee)
10:09:00.000 randomizer: session: Items Shuffle (seed 777, Keep Specials On, Room 302 In, Change Each Visit Off): 40 room load(s), 3 with pickups in the pool, 4 pickup(s) changed, 2 weapon(s) placed, 3 plan(s), 1 word(s) left as found
"""
# v3.49 EF349: Enemies Follow's value: the install line, the value's own lines, a change to Victims Only and back, the
# monsters sent home (enemies.inc EnmFollowSay / EnmPursueDropMonsters / EnmMonstersHomeAtLoad)
V349F = V333_END + """10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830, victims 00486199, room change 004F0A5A, save 00465438); EnemyCopies x2, EnemyFollow Monsters + Victims, EnemyRevive Off, BonePool -1 (-1 Auto = 4096 while Copies or Follow is on), FollowMax 32, FollowDelay 3.0 s, FollowRange 800, CopyStoryGhosts 1, ReviveEventDogs 1, FollowCopies 1, FollowRangeVictims 1500 (v3.38: every ghost in the room follows), FollowKeepDoors -1 (-1 = Always: the whole world visit), LateCopies 1, DownKeep 0 (the game's own down countdown), FollowStoryGhosts 1
10:00:01.000 enemies: Enemies Follow Monsters + Victims: monsters and the victims' ghosts follow you through doors (the story ghosts too, and their copies)
10:00:05.000 gameplay: EnemyFollow Victims Only
10:00:05.100 enemies: Enemies Follow Victims Only: only the victims' ghosts follow you through doors (the story ghosts too, and their copies); monsters and their copies stay in their rooms (any left in other rooms go home at the next room load)
10:00:05.101 [v] enemies: 2 monster(s) and monster cop(ies) stop pursuing you: Enemies Follow takes no monsters now (Victims Only)
10:00:09.000 enemies: Enemies Follow is Victims Only: 2 monster(s) left in other rooms went home (0 of them killed there: they stay dead)
10:00:09.001 enemies: Enemies Follow is Victims Only: 1 monster copy that followed you is made in its own room again (ghost copies stay)
10:00:12.000 enemies: through door 7 from room 4 to 5: 1 follow (0 monster(s), 0 of them copies, 1 ghost(s); 1 from that room, 0 pursuing from other rooms or on their way): FFFF0007 ghost 0B; 0 wait for a later door (0 FollowMax 32 full, 0 files, 0 story rule, 0 down in their room), 0 already here, 0 stopped, 0 in that room had not spotted you
10:01:00.000 gameplay: [Gameplay] EnemyFollow read again: Monsters + Victims
10:01:00.100 enemies: Enemies Follow Monsters + Victims: monsters and the victims' ghosts follow you through doors (the story ghosts too, and their copies)
"""
# v3.49 EF349: Victims Only from the start, a menu value that could not be saved, Off with the copies' ledger cleared
V349F2 = V333_END + """10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830); EnemyCopies Off, EnemyFollow Victims Only, EnemyRevive Off, BonePool -1 (-1 Auto = 4096 while Copies or Follow is on), FollowMax 32
10:00:01.000 enemies: Enemies Follow Victims Only: only the victims' ghosts follow you through doors (the story ghosts too, and their copies); but 00486199 is not in: no ghost can follow, so nobody does
10:00:30.000 gameplay: EnemyFollow Off applies now but could not be saved in SH4Refined.ini (error 5): it is lost at the next start
10:00:40.000 enemies: Enemies Follow is off: 3 copies that followed you are made in their own rooms again
"""
# v3.49 EF349: Off all along: no setting line
V349F3 = V333_END + """10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830); EnemyCopies Off, EnemyFollow Off, EnemyRevive Off, BonePool -1
10:00:01.000 enemies: Enemies Follow Off: nobody follows you through doors
"""
# v3.50 EF350: the value renamed Victims (its lines), followers kept at two saves, a load that finds them and their room
# load's restore, a load with none, a restore refused, Enemy Pursuit's install line, a change, the lost-track door lines
V350EF = V333_END + """10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830, victims 00486199, room change 004F0A5A, save 00465438); EnemyCopies x2, EnemyFollow Victims, EnemyRevive Off, BonePool -1 (-1 Auto = 4096 while Copies or Follow is on), FollowMax 32
10:00:00.201 enemies: followers across saves in (snapshot 004FC1A4, load 004FC6ED; side file D:\\Game\\save\\SH4Refined_follow.dat); Enemy Pursuit Normal (memory 10 s, doors away 2; Relentless = v3.49)
10:00:01.000 enemies: Enemies Follow Victims: only the victims' ghosts follow you through doors (the story ghosts too, and their copies); monsters and their copies stay in their rooms (any left in other rooms go home at the next room load)
10:00:02.000 enemies: Enemies Follow is Victims: 1 monster(s) left in other rooms went home (0 of them killed there: they stay dead)
10:00:02.001 enemies: Enemies Follow is Victims: 2 monster copies that followed you are made in their own rooms again (ghost copies stay)
10:00:03.000 gameplay: EnemyFollow Monsters + Victims
10:00:10.000 enemies: through door 4 from room 2 to 4: Enemy Pursuit Normal: 2 lost track of you (1 out of their senses, 1 down when you left, 0 did not catch up); 3 more had spotted you but forgot
10:00:20.000 enemies: through door 2 from room 4 to 2: Enemy Pursuit Normal: 0 lost track of you (0 out of their senses, 0 down when you left, 0 did not catch up); 1 more had spotted you but forgot
10:00:22.000 enemies: follow save: kept for this save (stage 2 room 2, game time 44565, key 1A2B3C4D): 3 pursuer(s) (2 here, 1 away), 1 on their way here, 2 ghost(s) let into this room, 0 cop(ies) that followed you; side file 1 entr(ies)
10:00:24.000 enemies: follow load: this save's followers are kept (stage 2 room 2, key 1A2B3C4D): 3 pursuer(s), 1 on their way, 2 ghost(s) let in, 0 cop(ies): they come back at its room load
10:00:25.000 enemies: follow restore: room 2:2 after a load: 3 pursuer(s) back (2 here with you, 1 away), 1 on their way here, 2 ghost(s) let in, 0 cop(ies) in the ledger; left out: 0 without their record (the save filter, or gone), 0 of a kind Enemies Follow Monsters + Victims takes no longer
10:00:30.000 gameplay: EnemyPursuit Forgetful
10:00:40.000 enemies: through door 4 from room 2 to 4: Enemy Pursuit Forgetful: 1 lost track of you (0 out of their senses, 0 down when you left, 1 did not catch up); 0 more had spotted you but forgot
10:00:50.000 enemies: follow save: kept for this save (stage 2 room 4, game time 47000, key 0000BEEF): 1 pursuer(s) (1 here, 0 away), 0 on their way here, 0 ghost(s) let into this room, 2 cop(ies) that followed you; side file 2 entr(ies) (not written: kept for this session)
10:00:55.000 [v] enemies: follow load: no followers kept for this save (stage 5 room 14, game time 820326, key 00000001): nothing to restore
10:01:00.000 enemies: follow restore: Enemies Follow is off: this save's followers are not restored
10:01:05.000 gameplay: [Gameplay] EnemyPursuit read again: Relentless
"""
# v3.51 EP351: Enemy Pursuit inside the room (pursuit_room.inc): the install line, the verbose give-ups, the rooms' lines
V351EP = V333_END + """10:00:00.201 enemies: followers across saves in (snapshot 004FC1A4, load 004FC6ED; side file D:\\Game\\save\\SH4Refined_follow.dat); Enemy Pursuit Forgetful (memory 4 s, doors away 1; Relentless = v3.49)
10:00:00.202 enemies: Enemy Pursuit in the room in (Normal / Forgetful: monsters give up after 10 / 4 s unsensed, ghosts after 12 / 6 s far or 25 / 12 s without touching you; Hummer, Gum Head, Sniffer Dog, Twin Victim, Wall Man, victims' ghosts; Relentless = stock)
10:00:10.000 [v] enemies: monster 03000005 (Hummer, type 03 v0) gave up the chase in room 4:5: it had not sensed you for 4 s (Enemy Pursuit Forgetful; AI state 6 -> 4, its own routine; it ignores you 3 s unless you hit it or come close)
10:00:11.000 [v] enemies: ghost FFFF0012 (type 0B v0) gave up the chase in room 4:5: farther than 1500 from you for 6 s (Enemy Pursuit Forgetful; AI state 2 -> 1; it drifts back towards its spot and rests 15 s)
10:00:12.000 [v] enemies: copy 1E000003 (Sniffer Dog, type 0A v0) gave up the chase in room 4:5: it was down when you walked off (Enemy Pursuit Forgetful; AI state 4: the dog's own give-up at its next step, then it wanders)
10:00:40.000 [v] enemies: ghost FFFF0012 (type 0B v0) gave up the chase in room 4:5: it chased you 12 s without touching you (Enemy Pursuit Forgetful; AI state 2 -> 1; it drifts back towards its spot and rests 15 s) (again)
10:00:50.000 enemies: room 4:5 (Enemy Pursuit Forgetful): 4 gave up the chase in the room (2 monster(s), 2 ghost(s); 1 of them again, 1 down when you walked off); 3 set back during their rest; 0 left to the game's own rules (you left the room)
10:00:50.001 enemies: through door 4 from room 5 to 6: Enemy Pursuit Forgetful: 2 lost track of you (2 out of their senses, 0 down when you left, 0 did not catch up); 1 more had spotted you but forgot
10:01:20.000 [v] enemies: monster 07000001 (Gum Head, type 07 v1) gave up the chase in room 4:6: it had not sensed you for 4 s (Enemy Pursuit Forgetful; AI state 11 -> 9, its own routine)
10:01:30.000 enemies: room 4:6 (Enemy Pursuit Forgetful): 1 gave up the chase in the room (1 monster(s), 0 ghost(s); 0 of them again, 0 down when you walked off); 0 set back during their rest; 1 left to the game's own rules (a save load)
"""
# v3.62 AI362: the wander watch, followers facing you, the per-tick rolls (wander.inc)
V362AI = V333_END + '''10:00:00.300 enemies: wander watch on (Gum Heads' and Twin Victims' wanders: no headway to their goal for 2.5 s, a failing path for 1.0 s; hidden [Gameplay] WanderWatch), WanderUnstick 1 (a Gum Head sent to its own step 1 for a new goal), WanderTrace 1; followers face you as they come in on (FollowFace 1)
10:00:00.400 frame rate: AI362: 5 per-tick rolls follow the rate (Gum Head 0049AAC1, victims' ghosts 004B093F / 004B0A1F, Wheelchair 004CACF3 / 004CAD3A: 1 - (1 - p)^(30 / N), the tail's rule; 30 Hz inside the entity gate's updates)
10:00:05.000 [v] wander trace: Gum Head 02020002 in room 2:4 +0.0 s: AI state 09 step 2, at 323 -2429, goal 600 -2000 (510 u), heading (none) 0 deg, turned 0 deg in its window, contact 0, HP 300, you 529 u away
10:00:08.000 [v] wander watch: Gum Head 02020002 (type 07 v0) in room 2:4: circling its goal for 2.5 s (AI state 09 step 2; 520 u from its goal; its path turned 150 deg, the world touched on 2 of 25 samples): sent on to a new goal (its own step 1)
10:00:09.000 [v] wander watch: Twin Victim 1E001006 (a copy, type 08 v1) in room 2:4: its path fails (it walks on unsteered) for 1.0 s (AI state 01 step 1; 1200 u from its goal; its path turned 0 deg, the world touched on 0 of 0 samples): logged only
10:00:10.000 [v] enemies: follower 02020002 (type 07) faces you as it comes in (-35 deg; you 412 u away): its own senses take it from there
10:00:20.000 [v] wander watch: room 2:4 (a room change): 3 wanderer(s) watched (Gum Head / Twin Victim); episodes: circling 1, into the world 0, no headway 0, path fails 1 (Gum Head 1, Twin Victim 1); 1 Gum Head(s) sent on to a new goal (WanderUnstick 1)
'''
# v3.64 SN364: the Sniffer Dog at the high rates and the dog watch (sniffer.inc)
V364SN = V333_END + '''10:00:00.300 enemies: dog watch on (a Sniffer Dog turning 540 deg or more within 2.5 s while it moves under 300 u is logged; hidden [Gameplay] DogWatch); a dog follower turns its own yaw to you on (hidden FollowFaceDog, with FollowFace)
10:00:00.400 frame rate: SN364: the Sniffer Dog's blocked test (0048DA6D: under 20 u a tick), its turn (0048D560 from 0048EED3 / 004901B0 / 0049241C) and its circling offset (0048D3FA / 0048D40A) follow the rate: x 30 / N, the tail's rule; 30 Hz inside the entity gate's updates (hidden [Window] DogRate)
10:00:00.401 frame rate: SN364 (v3.64 FIX1): the Sniffer Dog's per-tick rolls follow the rate too: its bark rolls % 10 / 15 / 45 (0048DE3A / 0048DEA3 / 0048DEE0) and state 13's % 30 (0048FE31) get the modulus with the same chance a second at 60 / 120 / 180 (a bark still only on Normal / Hard)
10:00:08.000 [v] dog watch: Sniffer Dog 1E001005 (a copy, type 0A v0) in room 2:4: spinning on the spot for 2.5 s (turned 1350 deg, moved 12 u; AI states 02 04); now AI state 04 step 1, target you, running 0, blocked count 0, you 180 u away (DogRate 1): logged only
10:00:20.000 [v] dog watch: room 2:4 (a room change): 10 Sniffer Dog(s) watched; 1 spin episode(s) (DogRate 1)
10:00:40.000 [v] dog watch: room 2:5 (a room change): 2 Sniffer Dog(s) watched; 0 spin episode(s) (DogRate 1)
'''
V364SN_OFF = V333_END + '''10:00:00.400 frame rate: SN364: the Sniffer Dog's blocked test, turn and circling stay 30 Hz ones (hidden [Window] DogRate=0)
'''
V364SN_BAD = V333_END + '''10:00:00.400 frame rate: SN364: the Sniffer Dog's site 0048DA6D (its blocked test (moved under 20 u a tick)) is not stock: none of its 6 is converted (they stay 30 Hz ones)
'''
# v3.64 FIX1 R1: the install lines' new words (the rolls in the off line, 10 sites in the not-stock line)
V364SN_OFF1 = V333_END + '''10:00:00.400 frame rate: SN364: the Sniffer Dog's blocked test, turn, circling and bark / growl rolls stay 30 Hz ones (hidden [Window] DogRate=0)
'''
V364SN_BAD1 = V333_END + '''10:00:00.400 frame rate: SN364: the Sniffer Dog's site 0048FE31 (state 13's end of the growl within 300 u (1 in 20 a tick: % 30)) is not stock: none of its 10 is converted (they stay 30 Hz ones)
'''
# v3.66 CO366: the player <-> companion collision at 60+ (collision.inc)
V366CO = V333_END + """10:00:00.500 companions: CO366 shove rate: 6/6 sites: Eileen's shove threshold (00448221: 15 x 30 / N u a tick), her knock-down ramps (004482E4 / 00448378 / 004483ED / 004484C8) and Cynthia's back-off ramp (004ECB42) x 30 / N; the stock values at 30 and in 30 Hz gated updates (hidden [Window] CompanionShoveRate)
10:00:00.501 companions: CO366 push carry: 2/2 sites (Eileen 004499F4, Cynthia 004ECFE6): a companion's 30 Hz push is fed over the player's ticks until her next one (CompanionGate=1) (hidden [Window] CompanionPushCarry)
10:00:20.000 [v] companions: CO366 room 7:3: contact 120 frame(s), shoves 2, gentle steps 3, back-offs 0; push carry 40 taken, 230 share(s) fed, 3 dropped; nearest 38 u between centres (shove threshold 2.50)
10:00:40.000 [v] companions: CO366 room 7:4: contact 30 frame(s), shoves 0, gentle steps 1, back-offs 0; push carry 10 taken, 58 share(s) fed, 1 dropped; nearest 41 u between centres (shove threshold 2.50)
"""
V366CO_OFF = V333_END + """10:00:00.500 companions: CO366 shove rate: off (hidden [Window] CompanionShoveRate=0): Eileen's shove keeps the 30 Hz threshold (15 u a tick) and her / Cynthia's speed ramps their 30 Hz step
10:00:00.501 companions: CO366 push carry: 2/2 sites (Eileen 004499F4, Cynthia 004ECFE6): idle (CompanionGate=0: her push runs every tick, the stock call) (hidden [Window] CompanionPushCarry)
"""
V366CO_BAD = V333_END + """10:00:00.500 companions: CO366 shove rate: 004484C8 (Eileen's shove back ramp) is not stock (E8 12 34 56 ...; another mod?): none of its 6 sites
10:00:00.501 companions: CO366 push carry: off (hidden [Window] CompanionPushCarry=0): with CompanionGate=1 the player's clamp keeps 30 / N of a companion's push
"""
# v3.52 EP352: Forgetful's ghosts: out of their sight, the calm after the rest, dives set back (the room line's calm part)
V352EP = V333_END + """10:00:00.201 enemies: followers across saves in (snapshot 004FC1A4, load 004FC6ED; side file D:\\Game\\save\\SH4Refined_follow.dat); Enemy Pursuit Forgetful (memory 4 s, doors away 1; Relentless = v3.49)
10:00:00.202 enemies: Enemy Pursuit in the room in (Normal / Forgetful: monsters give up after 10 / 4 s unsensed, ghosts after 12 / 3 s far (2500 / 1200 u) or 25 / 8 s without touching you, Forgetful's also after 3 s out of their sight, then rest 8 / 15 s and stay calm until they sense you again (2000 / 1200 u, nothing between); Hummer, Gum Head, Sniffer Dog, Twin Victim, Wall Man, victims' ghosts; Relentless = stock)
10:00:10.000 [v] enemies: ghost FFFF0007 (type 0B v3) gave up the chase in room 2:1: farther than 1200 from you for 3 s (Enemy Pursuit Forgetful; AI state 2 -> 1; it drifts back towards its spot and rests 15 s, then stays calm until it senses you again)
10:00:10.020 [v] enemies: ghost FFFF0007 in room 2:1 began a dive into a wall towards you in its rest (4512 u away; AI state 7 step 0): set back to its idle float (Enemy Pursuit Forgetful)
10:00:12.000 [v] enemies: ghost FFFF000A (type 0B v0) gave up the chase in room 2:1: you were out of its sight for 3 s (Enemy Pursuit Forgetful; AI state 2 -> 1; it drifts back towards its spot and rests 15 s, then stays calm until it senses you again)
10:00:40.000 [v] enemies: ghost FFFF000A in room 2:1 sensed you again and took up the chase (900 u away; AI state 2): its calm after the give-up ends (Enemy Pursuit Forgetful)
10:00:48.000 [v] enemies: ghost FFFF000A (type 0B v0) gave up the chase in room 2:1: it chased you 8 s without touching you (Enemy Pursuit Forgetful; AI state 2 -> 1; it drifts back towards its spot and rests 15 s, then stays calm until it senses you again) (again)
10:00:50.000 enemies: room 2:1 (Enemy Pursuit Forgetful): 3 gave up the chase in the room (0 monster(s), 3 ghost(s); 1 of them again, 0 down when you walked off); 4 set back during their rest; 0 left to the game's own rules (you left the room); ghosts' calm: 1 ghost dive(s) into a wall stopped, 1 ghost(s) sensed you again
10:01:30.000 enemies: room 2:2 (Enemy Pursuit Forgetful): 1 gave up the chase in the room (0 monster(s), 1 ghost(s); 0 of them again, 0 down when you walked off); 0 set back during their rest; 0 left to the game's own rules (a save load); ghosts' calm: 2 ghost dive(s) into a wall stopped, 0 ghost(s) sensed you again
"""
V348RZB = V333_END + """10:00:00.040 randomizer: [Randomizer] Items "Randomize" is not Off / Shuffle / Random: Random (the default)
10:00:00.041 """ + RZ_INSTALL % ('Random', 136, ': some scripts are not the stock ones (their pickups are left alone)') + """
10:00:06.000 ANOMALY: randomizer: stage 2 visit 1: the script at 00683AA0 is not the stock one (17 plain pickup(s), 7 weapon spot(s)): its pickups are left alone
10:00:07.000 randomizer: stage 5 visit 1: Shuffle, 25 of 25 pickup(s) in the pool (5 weapon spot(s)), 20 changed (seed 1, Keep Specials Off, Room 302 In, Change Each Visit On, world visit 3); Holy Candle 4 (stock 4), Saint Medallion 1 (stock 1), Sword of Obedience 1 (stock 1), weapons 5 (stock 5); SOME ITEMS COULD NOT BE PLACED (they keep their spots)
"""
# v3.56 RI356: v3.56's Randomizer lines: v3.55's keys migrated, the new start / plan / change / session words, the seed line,
# the world-visit rule (worldvisit.inc)
V356RZ = V333_END + """10:00:00.039 randomizer: [Randomizer] KeepSpecials=Off (v3.55) is Specials=On now (turned round: Specials On = they are drawn too): migrated once
10:00:00.040 randomizer: [Randomizer] Room302=In (v3.55) is Room302=Random now (In = drawn like Items): migrated once
10:00:00.041 randomizer: [Randomizer] PerVisit=Off (v3.55) is Reroll=By World now (Off = one fixed draw a seed, folded into By World: one draw a world visit): NOT written (applies for this session; read again at the next start)
10:00:00.042 randomizer: [Randomizer] Reroll "Sometimes" is not By Room / By World: By Room (the default)
10:00:00.043 randomizer: [Randomizer] Items Random, Specials On, Room302 Random, Reroll By World, Seed 123456; self-check: 137 plain pickup(s) and 27 weapon spot(s) in 17 script(s) (stock 137 / 27): the stock scripts; 19 weapons may move; applied at each room load through 004F0AF8 (patch-and-restore of the item and record words, no exe patch)
10:00:04.000 visits: world visit 1A2B3C4D begins: stage 1 entered (room 3; world entry 1 of this session, after a New Game / title load)
10:00:05.000 visits: world visit 0BADF00D begins: stage 2 entered (room 1; world entry 2 of this session)
10:00:05.001 randomizer: stage 2 visit 0: Random, 12 of 12 pickup(s) in the pool (7 weapon spot(s)), 10 changed (seed 123456, Specials On, Room 302 Items Random, Reroll By World, world visit 195948557); Holy Candle 1 (stock 0), Saint Medallion 0 (stock 0), Sword of Obedience 0 (stock 0), weapons 4 (stock 7)
10:00:06.000 randomizer: the seed 123456 is drawn under the page's description (x 64, y 386, 24 glyph(s), the smaller size)
10:00:07.000 randomizer: Reroll By Room (was By World; applies at the next room load)
10:00:07.100 randomizer: Room302 Shuffle (was Random; applies at the next room load)
10:00:07.200 randomizer: Specials Off (was On; applies at the next room load)
10:00:08.000 randomizer: [Randomizer] Reroll read again: By World (applies at the next room load)
10:00:30.000 visits: room 2:5 after a load (the save's apply): no room or world entry; world visit 0BADF00D goes on (room entries 2)
10:00:40.000 visits: room 4:2 after a load (the room of the save image): no room or world entry; world visit 00000000 = the seed's own (no visit of this stage this session) (room entries 0)
10:09:00.000 visits: session: 12 room entries, 2 world visit(s), 2 load(s) (0 resumed a stage's visit, 1 the seed's own), 1 world reset(s), 3 room load(s) ignored (room 0)
10:09:00.001 randomizer: session: Items Random (seed 123456, Specials Off, Room 302 Items Shuffle, Reroll By World): 14 room load(s), 3 with pickups in the pool, 4 pickup(s) changed, 2 weapon(s) placed, 1 plan(s), 0 word(s) left as found
"""
# v3.49 RZ349: the Randomizer's Monsters (rzmon.inc)
RZM_INSTALL = ('randomizer: [Randomizer] Monsters %s; self-check: %d source placement(s) of 783 enemy placement(s) in 17 script(s) (stock '
               '235 / 783)%s; targets Whitestool, Hummer, Gum Head, Gum Head (v1), Twin Victim, Twin Victim (v1), Tremer, Sniffer Dog, '
               'Sniffer Dog (v1) (Gum Heads only with a crash guard); applied at each room load through 004F0AF8 (patch-and-restore of '
               'the type / mode / y words); save filter 00465468 %s')
V349RZM = V333_END + """10:00:00.041 """ + RZ_INSTALL % ('Random', 137, ': the stock scripts') + """
10:00:00.042 """ + RZM_INSTALL % ('This World', 235, ': the stock scripts', 'in') + """
10:00:05.000 randomizer: monsters: Gum Heads may be rolled (Playable Eileen's crash guard of the Gum Head's group call: 0049B70A in, 0045C3C0 in)
10:00:05.001 randomizer: monsters: the first room with source placements (stage 2 room 4): Monsters This World
10:00:05.002 randomizer: monsters: Twin Victim is no monster of stage 2's scripts: its sounds may be missing there (allowed)
10:00:05.003 randomizer: monsters: room 2:4 (visit 0, #1): 1 of 1 placement(s) changed (This World): Tremer 1; 0 kept their record's type, 0 record(s) deleted; kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded for 1 type(s) (612 KB)
10:00:05.004 [v] randomizer: monsters: room 2:4: n1 Sniffer Dog v0 -> Tremer v0
10:00:30.000 randomizer: monsters: room 2:5 (visit 0, #2): 1 of 3 placement(s) changed (This World): Gum Head 1, Sniffer Dog 2; 1 kept their record's type, 1 record(s) deleted; kept as placed: 1 for the bone budget, 0 for files, 0 without a floor; some words were not the stock value: left as found; files loaded for 0 type(s) (0 KB)
10:00:30.001 ANOMALY: randomizer: monsters: room 2:5: 1 placement word(s) did not hold the stock value (another mod?): left as found
10:01:00.000 randomizer: Monsters This Room (was This World; applies at the next room load)
10:01:10.000 randomizer: monsters: room 3:5: Twin Victim's files could not be loaded (16 extra files in this room already): its placements stay as placed
10:01:20.000 randomizer: monsters: the cheat table's Enemy Randomizer (entry 7700: 0052CAA9 / 0052CB2B) is on: Refined's Monsters stay off while it is (it retypes the placements itself)
10:01:40.000 randomizer: monsters: the cheat table's Enemy Randomizer (entry 7700: 0052CAA9 / 0052CB2B) is off again: Refined's Monsters apply again
10:02:00.000 randomizer: Monsters Off (was This Room; applies at the next room load)
10:02:10.000 randomizer: monsters: room 4:11: 2 record(s) of monsters made as another type before are deleted (they come back as placed)
10:02:20.000 randomizer: [Randomizer] Monsters read again: This World (applies at the next room load)
10:03:00.000 randomizer: monsters: a save: 1 record(s) of monsters made as another type are left out of it (they come back as placed after a load)
10:03:00.001 [v] randomizer: monsters: a save: 02050003 (made as Gum Head v0, placed as another type) is left out of it
10:09:00.000 randomizer: session: Items Random (seed 123456, Keep Specials Off, Room 302 In, Change Each Visit On): 40 room load(s), 0 with pickups in the pool, 0 pickup(s) changed, 0 weapon(s) placed, 1 plan(s), 0 word(s) left as found
10:09:00.001 randomizer: monsters session: This World (seed 123456, Change Each Visit On): 40 room load(s), 2 with source placements randomized, 2 placement(s) changed, 1 kept their record's type, 1 record(s) deleted (+2 with Monsters off); kept as placed: 1 for the bone budget, 1 for files, 0 without a floor; files loaded 1 time(s) (612 KB); 1 room load(s) with the cheat table's Enemy Randomizer on; 1 save(s), 1 record(s) left out; 1 word(s) left as found
"""
V349RZMB = V333_END + """10:00:00.040 randomizer: [Randomizer] Monsters "Everywhere" is not Off / This Room / This World: This World (the default)
10:00:00.042 """ + RZM_INSTALL % ('This World', 230, ': some scripts are not the stock ones (their monsters are left alone)',
                                   'NOT in (unexpected bytes: a save may hold randomized monsters)') + """
10:00:05.000 randomizer: monsters: Gum Heads are never rolled (Playable Eileen's crash guard of the Gum Head's group call: 0049B70A not in, 0045C3C0 not in)
10:00:05.001 randomizer: monsters: the hit-shape pool is the stock 100 ([Gameplay] HitPool): Monsters stay as placed (a new type may need more shapes than the room's own)
10:00:06.000 ANOMALY: randomizer: monsters: stage 2 visit 1: the script at 00683AA0 is not the stock one (20 source placement(s) of 53): its monsters are left alone
"""
# v3.90 GUM: Refined's own crash guard (no Playable Eileen): Gum Heads may be rolled, the guard's lines are no warnings
V390GUM = V333_END + """10:00:00.040 gum head guard: in (0049B70A Refined's, 0045C3C0 Refined's): a Gum Head that follows the call of a monster that is gone no longer crashes the game; hidden [Fixes] GumHeadGuard=0 turns it off
10:00:05.000 randomizer: monsters: Gum Heads may be rolled (Refined's crash guard of the Gum Head's group call: 0049B70A in, 0045C3C0 in)
10:03:05.000 gum head guard: 0 call(s) without a caller, 1 position(s) of a monster that is gone (the player's instead): the stock game crashes there
"""
# v3.100.1 PARK: the kept-file guard's lines are no warnings
V31001PARK = V333_END + """10:00:00.041 kept files: guard in (004173BE): a file the game keeps in memory is no longer damaged when it is moved over an older one; hidden [Fixes] KeptFileGuard=0 turns it off
10:03:05.000 kept files: first repair: 12 write(s) into a kept file left out (last at 177B2C40), 30 made as in the stock game
10:09:00.000 kept files session: 165 write(s) into kept files left out, 402 made as in the stock game
"""
# v3.114.0 SIX: the event list's lines are no warnings
V3114SIX = V333_END + """10:00:00.042 events in one tick: guard in (004F7370): room for 13 events that start together, the game's own list ends at five and overwrites its way back; hidden [Fixes] EventListGuard=0 turns it off
10:03:05.000 events in one tick: first time: 6 together, the game's own list would have run over
10:09:00.000 events in one tick session: at most 6 together, the longer list was full in 0 tick(s)
"""
# v3.50 RM350: the Monsters in a save-based game (the game's own records adopted), All Worlds, the reasons, in the dll's formats
RM350_TAIL = ("; the game's own records: %d adopted (%d made as another type); stock type kept: %d rolled it, %d by a stock record, %d "
              "recorded elsewhere, %d for another writer's record, %d with no target")
V350RZM = V333_END + """10:00:00.042 """ + RZM_INSTALL % ('All Worlds', 235, ': the stock scripts', 'in') + """
10:00:05.001 randomizer: monsters: the first room with source placements (stage 5 room 11): Monsters All Worlds
10:00:05.002 randomizer: monsters: Twin Victim is no monster of stage 5's scripts: its sounds may be missing there (allowed)
10:00:05.003 randomizer: monsters: room 5:11 (visit 1, #1): 7 of 8 placement(s) changed (All Worlds): Whitestool 1, Hummer 2, Twin Victim 3, Sniffer Dog 2; 0 kept their record's type, 7 record(s) deleted; kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded for 1 type(s) (900 KB)""" + RM350_TAIL % (8, 7, 1, 0, 0, 0, 0) + """
10:00:05.004 [v] randomizer: monsters: room 5:11: n7 Whitestool v0 -> Hummer v0 [the game's record, adopted and deleted]; n8 Whitestool v0 kept as Whitestool v0 (rolled) [the game's record, adopted]
10:00:40.000 randomizer: monsters: room 5:4 (visit 1, #2): 0 of 2 placement(s) changed (All Worlds): Hummer 2; 0 kept their record's type, 0 record(s) deleted; kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded for 0 type(s) (0 KB)""" + RM350_TAIL % (0, 0, 0, 1, 1, 0, 0) + """
10:00:50.000 randomizer: monsters: room 2:4 (visit 0, #3): 0 of 1 placement(s) changed (This World): Sniffer Dog 1; 0 kept their record's type, 0 record(s) deleted; kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded for 0 type(s) (0 KB)
10:01:00.000 randomizer: Monsters All Worlds (was This World; applies at the next room load)
10:01:10.000 randomizer: [Randomizer] Monsters read again: All Worlds (applies at the next room load)
10:03:00.000 randomizer: monsters: a save: 7 record(s) of monsters made as another type are left out of it (they come back as placed after a load)
10:09:00.001 randomizer: monsters session: All Worlds (seed 794655925, Change Each Visit On): 40 room load(s), 3 with source placements randomized, 7 placement(s) changed, 0 kept their record's type, 7 record(s) deleted (+0 with Monsters off); kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded 1 time(s) (900 KB); 0 room load(s) with the cheat table's Enemy Randomizer on; 1 save(s), 7 record(s) left out; 0 word(s) left as found
10:09:00.002 randomizer: monsters session: the game's own records: 8 adopted (7 made as another type); stock type kept: 1 rolled it, 1 by a stock record, 1 recorded elsewhere, 0 with no target
"""
V350RZMB = V333_END + """10:00:00.040 randomizer: [Randomizer] Monsters "Everywhere" is not Off / This Room / This World / All Worlds: This World (the default)
"""
# v3.51 SN351: the Subway's event dogs (room 2:2) and the second roll, in the dll's formats
SN351_EVIN = ("randomizer: monsters: %d of the source placements are event Sniffer Dogs (spawn mode 6 / 7, stock: Subway room 2:2's 3): "
              "rolled once story flag 130 is set (their cut-scene is over), else as placed; a roll of the placement's own type rolls "
              "once more: %s ([Randomizer] MonsterRollAgain)")
SN351_ROOM = ("randomizer: monsters: room 2:%d (visit 0, #%d): %d of %d placement(s) changed (All Worlds): %s; 0 kept their record's type, "
              "%d record(s) deleted; kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded for 0 type(s) "
              "(0 KB)") + RM350_TAIL
V351SN = V333_END + """10:00:00.042 """ + RZM_INSTALL.replace('235 / 783', '238 / 783') % ('All Worlds', 238, ': the stock scripts', 'in') + """
10:00:00.043 """ + SN351_EVIN % (3, 'On') + """
10:00:05.001 randomizer: monsters: the first room with source placements (stage 2 room 2): Monsters All Worlds
10:00:05.003 """ + SN351_ROOM % (2, 1, 0, 3, 'Sniffer Dog 3', 0, 0, 0, 0, 0, 0, 0, 0) + """; event dogs: 3, story flag 130 clear (kept as placed for their event)
10:00:05.004 [v] randomizer: monsters: room 2:2: n1 Sniffer Dog v0 kept as Sniffer Dog v0 (asleep for its event); n2 Sniffer Dog v0 kept as Sniffer Dog v0 (asleep for its event); n3 Sniffer Dog v0 kept as Sniffer Dog v0 (asleep for its event)
10:01:05.003 """ + SN351_ROOM % (2, 2, 3, 3, 'Whitestool 1, Tremer 1, Twin Victim 1', 3, 3, 3, 0, 0, 0, 0, 0) + """; rolled again for their own type: 1; event dogs: 3, story flag 130 set (rolled as the others)
10:01:05.004 [v] randomizer: monsters: room 2:2: n1 Sniffer Dog v0 -> Whitestool v0 [the game's record, adopted and deleted]; n2 Sniffer Dog v0 -> Tremer v0 (rolled again) [the game's record, adopted and deleted]; n3 Sniffer Dog v0 -> Twin Victim v1 [the game's record, adopted and deleted]
10:01:20.000 """ + SN351_ROOM % (4, 12, 0, 1, 'Sniffer Dog 1', 0, 1, 0, 1, 0, 0, 0, 0) + """; rolled again for their own type: 1
10:01:20.001 [v] randomizer: monsters: room 2:4: n1 Sniffer Dog v0 kept as Sniffer Dog v0 (rolled it twice) [the game's record, adopted]
10:09:00.001 randomizer: monsters session: All Worlds (seed 1398963150, Change Each Visit On): 40 room load(s), 3 with source placements randomized, 3 placement(s) changed, 0 kept their record's type, 3 record(s) deleted (+0 with Monsters off); kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded 0 time(s) (0 KB); 0 room load(s) with the cheat table's Enemy Randomizer on; 0 save(s), 0 record(s) left out; 0 word(s) left as found
10:09:00.002 randomizer: monsters session: the game's own records: 4 adopted (3 made as another type); stock type kept: 1 rolled it, 0 by a stock record, 0 recorded elsewhere, 0 with no target
10:09:00.003 randomizer: monsters session: 2 placement(s) rolled again for their own type (MonsterRollAgain On); event dogs: 3 planned with story flag 130 set, 3 kept as placed for their event (flag clear)
"""
# v3.58 RZ358: the dead stay dead (a reroll never brings them back), Extra Enemies' copies drawn, the copies' record guard
V358RZ = V351SN + """10:10:00.003 """ + SN351_ROOM % (2, 5, 1, 3, 'Whitestool 1, Gum Head 2', 0, 0, 0, 0, 0, 0, 0, 0) + """; the dead stay dead: 2 bodies as they died (1 empty here), 1 by a kill bit
10:10:00.004 [v] randomizer: monsters: room 2:2: n1 lies dead here as another type (its files could not be loaded): its body record stays and its placement stays empty for this room's build (kill index 2)
10:10:00.005 [v] randomizer: monsters: room 2:2: n1 Sniffer Dog v0 kept as Sniffer Dog v0 (killed: its body stays, its placement empty here); n2 Sniffer Dog v0 -> Gum Head v0 (killed: its body stays); n3 Sniffer Dog v0 kept as Sniffer Dog v0 (killed: its kill bit)
10:10:01.000 enemies: room 2:2 copies: 1 not made: the enemy records would be full at this room's exit (a copy never takes a real record of this world; fewer copies instead)
10:10:01.001 [v] enemies: copies: the enemy records are full for this room's exit (0 free, 2 of other worlds, 9 real enemies to write): no copy is made (a copy never takes a real record of this world)
10:10:01.002 randomizer: monsters: copies x2: room 2:2: 2 made, types Hummer 1, Twin Victim 1; 3 drawn by the seed (1 at a site of their own), 1 kept their original's type (files), 1 not made (the copies' line says why)
10:10:01.003 randomizer: monsters: copies: room 2:2: Hummer's files could not be loaded (16 extra files in this room already): those copies keep their original's type
10:11:00.000 randomizer: monsters: a save: 2 randomized monster(s) lying dead are kept dead in it as kill bits (their records are left out: after a load they stay dead whatever they are made as; Enemies Return brings them back)
10:19:00.004 randomizer: monsters session: the dead stay dead: 2 bodies kept as they died, 1 kept by a kill bit, 1 kept with their placement empty for a room's build (type not makeable / Enemies Off), 0 lost (no kill index); saves: 2 randomized bodies kept dead as kill bits, 0 lost
10:19:00.005 randomizer: monsters session: copies: 1 room load(s) with copies drawn: 3 drawn by the seed (1 at a site of their own), 2 made, 1 kept their original's type (files); 3 descriptor(s) made as a drawn type (in their room or away)
"""
# v3.65 RZ365C: Enemy Types (rzmon.inc RmDrawSay / RmBeforeScriptC / RmSessionLine, enemies.inc G-S4), in the dll's formats
V365RZC = V358RZ + """10:20:00.000 randomizer: monsters: Enemy Types: 21 targets (v3.64's 15 + Wheelchair, Cynthia, Jasper, Andrew, Richard, Walter); the six new ones only past their guards (G-N1..G-N6, G-CY flags 130 + 13E, G-AN 665 + 2E4 (stage 4: 2DC), G-RI 3BF / never 5:3, G-W stages 2 / 3 / 4 / 8 with a nav file, G-WH 5:11 / 7:20 / Subway 2:0-1 with WheelchairSubway=1, now 0), one of each a room load, never as a copy; random story ghosts stay in their room (G-S4) and never pursue; this room's draw: weighted
10:20:00.001 randomizer: monsters: room 2:5: n3 Sniffer Dog v0 is made Walter (a new Enemy Types target; its guards passed: G-N, G-W stages 2 / 3 / 4 / 8 with a nav file)
10:20:00.002 [v] randomizer: monsters: room 2:5: draw weighted; the pool's shares: Hummer 6.6, Sniffer Dog 6.6, Walter 0.8; kept out: Cynthia (G-CY flag 130 / 13E clear); Wheelchair (G-WH no path table)
10:20:00.003 [v] randomizer: monsters: room 2:5: copies stand down: Walter (G-W5: no copies planned, as in his own rooms)
10:20:00.004 [v] randomizer: monsters: room 2:6: draw legacy (v3.64's); the pool's shares: Hummer 50.0, Tremer 50.0
10:20:00.005 [v] randomizer: monsters: room 2:7: draw none (no target with a share: as placed); the pool's shares: none
10:20:01.000 [v] enemies: random story ghost 02050003 (type 0E v0, the Randomizer's) stays in room 5: never into room 6 (G-S4)
10:20:01.001 [v] enemies: story ghost FFFF0003 (type 0D v0) stays in room 9: one of its kind stands in room 6 already (G-S7)
10:29:00.000 randomizer: monsters session: Enemy Types: 1 room plan(s) on the legacy draw (v3.64's), 1 weighted, 1 with no target with a share; rolls by target, drawn (expected by the pools' shares): Hummer 3 (2.9), Walter 1 (0.1)
10:29:00.001 randomizer: monsters session: Enemy Types: new targets made: Wheelchair 0, Cynthia 0, Jasper 0, Andrew 0, Richard 0, Walter 1; kept out of a room plan by: G-CY flag 130 / 13E clear 1; G-WH no path table 1; random story ghosts kept in their room: 1 (G-S4); 1 room(s) drew a Walter (copies stood down, G-W5); WheelchairSubway 0
"""
V358RZ_LOST = V351SN + """10:10:00.004 randomizer: monsters: room 2:2: n1 lies dead here as another type (a word was not the stock value) and has no kill index: its body record is deleted (it stands again)
"""
# v3.56 RE356: Enemies (Monsters renamed, + the victims' ghosts, the story rule) and Spawn Site (Ghosts renamed: every monster
# and victim at a site of its room), the renamed keys read once, in the dll's formats
RE356_INSTALL = ('randomizer: [Randomizer] Enemies %s; self-check: 238 source placement(s) of 783 enemy placement(s) in 17 script(s) (stock '
                 '238 / 783): the stock scripts; targets Whitestool, Hummer, Gum Head, Gum Head (v1), Twin Victim, Twin Victim (v1), Tremer, '
                 'Sniffer Dog, Sniffer Dog (v1), Victim 0B v0, Victim 0B v1, Victim 0B v2, Victim 0B v3, Victim 0C v1, Victim 0D v1 (Gum Heads '
                 "only with a crash guard; victims' ghosts by the story rule); applied at each room load through 004F0AF8 (patch-and-restore "
                 'of the type / mode / position words); save filter 00465468 in')
V356RE = V333_END + """10:00:00.030 randomizer: [Randomizer] Monsters "This World" is now Enemies Same World (v3.56: the row was renamed; written, the old key removed)
10:00:00.031 randomizer: [Randomizer] Ghosts "Spots" is now SpawnSite On (v3.56: the row was renamed; written, the old key removed)
10:00:00.041 randomizer: looks: [Randomizer] EileenOutfit Random, SpawnSite On (companion Eileen's outfit among every outfit, Dress and Nurse: at every room load of her world with Change Each Visit On, else once per world visit; every monster and victim a room places at a site of the room: monsters on floor you can walk to, ghosts anywhere in the room's box, their records in the room moved too: patch-and-restore of their position words, no exe patch)
10:00:00.042 """ + RE356_INSTALL % 'Same World' + """
10:00:05.000 randomizer: looks: the first room load (stage 2 room 4): Eileen Outfit Random, the companion only: Playable Eileen dresses the player ([Variant] in SH4PlayableEileen.ini); Spawn Site On, monsters and victim ghosts, never the story ghosts
10:00:05.001 randomizer: monsters: the first room with source placements (stage 2 room 4): Enemies Same World
10:00:05.002 randomizer: monsters: story rule in stage 2: no old man's ghost (0D v1) before story flag 23B (their create sets that flag; in the pool once it is set)
10:00:05.003 randomizer: spawn site: room 2:4 (#1): 1 of 1 monster(s) at a new site, 1 record(s) moved with them; floor map 1834 cell(s) (2.1 ms)
10:00:05.004 randomizer: monsters: room 2:4 (visit 0, #1): 1 of 1 placement(s) changed (Same World): victim ghost 1; 0 kept their record's type, 1 record(s) deleted; kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded for 1 type(s) (812 KB); the game's own records: 1 adopted (1 made as another type); stock type kept: 0 rolled it, 0 by a stock record, 0 recorded elsewhere, 0 for another writer's record, 0 with no target
10:00:05.005 [v] randomizer: monsters: room 2:4: n1 Sniffer Dog v0 -> victim ghost v3 [the game's record, adopted and deleted] at a new site
10:00:40.000 randomizer: spawn site: room 2:5 (#2): 2 of 3 monster(s) at a new site, 0 record(s) moved with them; floor map 2210 cell(s) (3.0 ms) (kept or refused: asleep for its event 1, near where you arrive 12, in a wall 3)
10:00:50.000 randomizer: spawn site: no floor map in room 2:9 (no solid map): its monsters keep their spots (said once)
10:01:00.000 randomizer: Enemies All Worlds (was Same World; applies at the next room load)
10:01:05.000 randomizer: SpawnSite Off (was On; applies at the next room load)
10:01:10.000 randomizer: [Randomizer] Enemies read again: Same World (applies at the next room load)
10:01:20.000 ANOMALY: randomizer: spawn site: room 2:6: 1 placement word(s) did not hold the stock value (another mod?): left as found
10:09:00.001 randomizer: monsters session: Same World (seed 123456, Change Each Visit On): 40 room load(s), 2 with source placements randomized, 1 placement(s) changed, 0 kept their record's type, 1 record(s) deleted (+0 with Monsters off); kept as placed: 0 for the bone budget, 0 for files, 0 without a floor; files loaded 1 time(s) (812 KB); 0 room load(s) with the cheat table's Enemy Randomizer on; 0 save(s), 0 record(s) left out; 0 word(s) left as found
10:09:00.002 randomizer: looks session: Eileen Outfit Random: 1 world visit(s), 1 world draw(s) (all draws: Dress 1, Nurse 0), 0 room draw(s) (0 changed her outfit), 0 back to the set outfit, 0 chosen in the Extra Menu; Spawn Site On: 1 room load(s) with victims, 1 victim(s), 1 moved (1 of them 800 or more, 0 record(s) moved), 0 kept (0 by a pinned or down record), 0 left as found
10:09:00.003 randomizer: spawn site session: On: 2 room load(s) with monsters, 3 monster(s) at a new site, 1 kept, 1 record(s) moved; 2 floor map(s) (4044 cell(s), 5.1 ms in all), 1 room load(s) without a map; 1 ghost(s) at a site in the room's box
"""
# v3.49 RZ349L: the Randomizer's looks (rzlooks.inc), in the formats the dll writes
V349RZL = V333_END + """10:00:00.040 randomizer: [Randomizer] Ghosts "Rooms" is not Off / Spots: Spots (the default)
10:00:00.041 randomizer: looks: [Randomizer] EileenOutfit Random, Ghosts Spots (companion Eileen's outfit once per world visit among the unlocked ones; victim ghosts at another spot of their room: patch-and-restore of their position words, no exe patch)
10:00:04.000 randomizer: outfit: world visit 1 (stage 7, half 1, at her world's file list): Nurse (seed 123456, Change Each Visit On; unlocked: Dress, Nurse; the set outfit Default)
10:00:05.000 randomizer: looks: the first room load (stage 7 room 1): Eileen Outfit Random, the companion only: Playable Eileen dresses the player ([Variant] in SH4PlayableEileen.ini); Ghosts Spots, victim ghosts, never the story ghosts
10:00:20.000 randomizer: outfit: Dress chosen in the Extra Menu: kept until the next world visit
10:01:00.000 randomizer: outfit: back to the set outfit Default (a world without her)
10:02:00.000 randomizer: outfit: world visit 3 (stage 5, half 2, at a room load): only the Dress is unlocked in this save: her outfit stays Default
10:02:05.000 randomizer: ghosts: room 5:13 (#1): 2 of 2 victim(s) moved (seed 123456, Change Each Visit On): FFFF0006 0B v1 -1200 0 -1100 -> -400 0 -600 (12 of 30 fit); FFFF0001 0B v2 -3400 0 1900 -> -2600 0 1500 (9 of 27 fit)
10:02:40.000 randomizer: ghosts: room 5:13 (#2): 1 of 2 victim(s) moved (seed 123456, Change Each Visit On): FFFF0006 0B v1 -1200 0 -1100 -> -700 0 -300 (11 of 30 fit); FFFF0001 0B v2 -3400 0 1900 kept (no spot fits, 0 of 25)
10:02:50.000 ANOMALY: randomizer: ghosts: room 5:16: 1 victim(s) whose position words did not hold the stock value (another mod?): left as found
10:03:00.000 randomizer: Ghosts Off (was Spots; applies at the next room load)
10:03:01.000 randomizer: [Randomizer] EileenOutfit read again: Off (applies at the next room load)
10:03:02.000 randomizer: outfit: back to the set outfit Default (Eileen Outfit Off)
10:09:00.000 randomizer: looks session: Eileen Outfit Off: 3 world visit(s), 1 draw(s) (Dress 0, Nurse 1), 1 with only the Dress unlocked, 2 back to the set outfit, 1 chosen in the Extra Menu; Ghosts Off: 2 room load(s) with victims, 4 victim(s), 3 moved, 1 kept, 1 left as found
"""
V349RZLB = V333_END + """10:00:05.000 randomizer: looks: the first room load (stage 2 room 1): Eileen Outfit Random, NOT available: the outfit engine is off ([EileenOutfit] Enabled 0, or its sites are not stock); Ghosts Spots, the cheat table's Enemy Randomizer is on: ghosts left alone
10:00:05.001 randomizer: ghosts: the cheat table's Enemy Randomizer (0052CAA9 / 0052CB2B) is on: the ghosts start where the game puts them
"""
# v3.50 RL350: the outfit's room draws, the final fight's hold, the ghosts' distance and record (rzlooks.inc's v3.50 formats)
V350RL = V333_END + """10:00:00.041 randomizer: looks: [Randomizer] EileenOutfit Random, Ghosts Spots (companion Eileen's outfit among every outfit, Dress and Nurse: at every room load of her world with Change Each Visit On, else once per world visit; victim ghosts at another spot of their room, 800 + away when it allows, their records in the room moved too: patch-and-restore of their position words, no exe patch)
10:00:04.000 randomizer: outfit: world visit 2 (stage 5, half 2, at her world's file list): Nurse (seed 1211037167, Change Each Visit On; every outfit: Dress, Nurse; the set outfit Nurse)
10:00:06.000 randomizer: outfit: room 5:14 load (world visit 2, room draw 1): Nurse -> Dress (seed 1211037167)
10:00:30.000 randomizer: outfit: room 5:15 load (world visit 2, room draw 2): Dress -> Dress (seed 1211037167)
10:01:00.000 randomizer: outfit: room 9:1 load: no room draw in the final fight (stage 9): her outfit stays Nurse for this visit
10:02:00.000 randomizer: ghosts: room 2:7 (#2): 2 of 2 victim(s) moved (seed 1211037167, Change Each Visit On): FFFF000A 0B v0 -1000 900 -4400 -> 210 900 -3550 (d 1478, 9 of 31 fit, record moved); FFFF0007 0B v3 982 900 -4395 -> 1600 900 -3900 (d 792 near: the room allows no farther, 4 of 30 fit, record none)
10:03:00.000 randomizer: ghosts: room 5:4 (#1): 0 of 1 victim(s) moved (seed 1211037167, Change Each Visit On): FFFF0009 0D v1 2200 -800 -3432 kept (its record: pinned here)
10:09:00.000 randomizer: looks session: Eileen Outfit Random: 2 world visit(s), 1 world draw(s) (all draws: Dress 1, Nurse 2), 2 room draw(s) (1 changed her outfit), 1 back to the set outfit, 0 chosen in the Extra Menu; Ghosts Spots: 2 room load(s) with victims, 3 victim(s), 2 moved (1 of them 800 or more, 1 record(s) moved), 1 kept (1 by a pinned or down record), 0 left as found
"""
RG_WHO_PE = "Playable Eileen's own regeneration (Refined's row grey, Off)"
V347R = V333_END + """10:00:00.050 settings: [Gameplay] Regen was missing, added as "x1" (from Playable Eileen's [Defense] Regen 1 / RegenRate 15, as the v3.46 row showed it)
10:00:00.051 settings: [Gameplay] RegenDelay was missing, added as "10" (from Playable Eileen's [Defense] RegenDelay 10)
10:00:00.100 regeneration: Playable Eileen loaded with SH4PE_RegenActive (v1.23.2+): Refined heals Henry (SH4PE_Enabled 0) and Eileen while her own regeneration is off; while hers is in charge Refined's row is grey Off
10:00:00.101 """ + RG_INSTALL % ('in', 'x1', '15', '10', RG_WHO_PE) + """
10:00:01.000 regeneration: who heals: """ + RG_WHO_PE + """ (Refined's Regen x1, RegenDelay 10 s)
10:01:00.000 regeneration: who heals: SH4 Refined (Henry) (Refined's Regen x1, RegenDelay 10 s)
10:01:00.001 [v] regeneration: heals Henry from 120.0 / 200 HP (x1: 0.500 HP a second)
10:01:20.000 [v] regeneration: stops: hurt (-12.3 HP; 130.0 / 200 HP, +10.0 HP in 20.0 s): no healing for 10 s
10:01:20.500 life steal: heals go to 0052D1D0 directly (Playable Eileen's regeneration is not in charge)
10:01:30.000 [v] regeneration: heals Henry from 117.7 / 200 HP (x1: 0.500 HP a second)
10:01:40.000 [v] regeneration: stops: near a ghost aura (122.7 / 200 HP, +5.0 HP in 10.0 s)
10:01:50.000 [v] regeneration: heals Henry from 122.7 / 200 HP (x1: 0.500 HP a second)
10:04:35.000 [v] regeneration: stops: full (200.0 / 200 HP, +77.3 HP in 164.6 s)
10:05:00.000 regeneration: Regen x2 (was x1; Options)
10:05:10.000 regeneration: [Gameplay] RegenDelay read again: 20 s (was 10 s)
10:05:20.000 regeneration: [Gameplay] Regen read again: Off (was x2)
10:06:00.000 regeneration: who heals: nobody (Regeneration Off) (Refined's Regen Off, RegenDelay 20 s)
10:06:01.000 ANOMALY: regeneration: 0052D1D0 did not raise HP (50.000 -> 50.000 of 200, +0.0083 asked): another mod on PlayerHealAmount?
10:07:00.000 regeneration: who heals: SH4 Refined (Eileen: Playable Eileen's own regeneration is off) (Refined's Regen x1, RegenDelay 20 s)
10:07:00.001 [v] regeneration: heals Eileen from 90.0 / 200 HP (x1: 0.500 HP a second)
"""
V347RN = V333_END + """10:00:00.100 regeneration: 0052D1D0 (PlayerHealAmount) is not the stock code (another mod?): Refined's regeneration does nothing
10:00:00.101 """ + RG_INSTALL % ('OFF', 'x2', '30', '30', "nobody (Refined's regeneration is not installed)") + """
10:00:00.102 regeneration: Playable Eileen loaded without SH4PE_RegenActive (before v1.23.2): the Regeneration row stays its ini front end ([Defense] Regen / RegenRate in SH4PlayableEileen.ini) and Refined does not heal
10:00:05.000 regeneration: faulted (code C0000005): Refined's regeneration is off for this session (0.0 HP healed)
"""

# v3.102.0 PEC: a chosen speed on top of Playable Eileen's own
RG_WHO_TOP = "SH4 Refined on top of Playable Eileen's own (the chosen speed in all)"
V3102RG = V333_END + """10:00:00.100 regeneration: Playable Eileen loaded with SH4PE_RegenActive (v1.23.2+): Refined heals Henry (SH4PE_Enabled 0) and Eileen while her own regeneration is off; while hers is in charge a chosen speed tops it up
10:00:00.101 """ + RG_INSTALL % ('in', 'x1', '15', '30', RG_WHO_TOP) + """
10:01:00.000 [v] regeneration: heals Eileen from 120.0 / 200 HP (x1: 0.500 HP a second)
10:01:20.000 [v] regeneration: stops: Playable Eileen's own is as fast (130.0 / 200 HP, +10.0 HP in 20.0 s)
10:02:00.000 regeneration: who heals: Playable Eileen's own regeneration (Refined's is Off) (Refined's Regen Off, RegenDelay 30 s)
"""


# v3.40 SH340: Shadow Edge's lines (shadows.inc)
V340S = V333_END + """10:00:00.100 shadows: hooks in place (the composite's draw 0055FE43, the device reset 00402E0D); Edge Soft; Soft 3.0 px / Softer 6.0 px at 720 lines, scaled with the height; preview on (the page backdrop 0x526A53)
10:00:05.000 [v] shadows: Soft at 2560x1440: 1 pass(es) down to 1280x720, composite taps 0.85 texels: a 6.0 px edge (asked 6.0; stock's ramp 3.2 px at every size); 3.5 MB of render targets
10:00:05.001 [v] shadows: render target made: half size 1280x720 (3.5 MB; ours now 3.5 MB)
10:02:00.000 [v] shadows: room 1:02: 3600 composites over 3590 frames (at most 2 in a frame), 3600 soft; ours 0.041 ms a composite on average, 0.350 at most; edge Soft; render targets 3.5 MB
10:02:10.000 [v] shadows: the paused scene kept for the Shadows page: 2560x1440 picture + mask (28.1 MB), darkness 4B000000 (frame 7000)
10:02:12.000 [v] shadows: the Shadows page's preview: the paused scene, split Stock | the chosen edge (the paused scene)
10:02:14.000 [v] shadows: Edge Softer
10:02:14.001 [v] shadows: Softer at 2560x1440: 2 pass(es) down to 640x360, composite taps 0.82 texels: a 12.0 px edge (asked 12.0; stock's ramp 3.2 px at every size); 4.4 MB of render targets
10:04:00.000 [v] shadows: room 1:03: 1200 composites over 1200 frames (at most 1 in a frame), 1200 soft; ours 0.060 ms a composite on average, 0.900 at most; edge Softer; render targets 4.4 MB
10:05:00.000 shadows: off for this session: a render target could not be set (hr 80004005, the soft composite): the game's own shadow edge from now on
"""

# v3.49 SH349: the coverage line and the Tremers' wall shadows at the Darkness (hook 0x45F4CA); then the switch off
V349S = V333_END + """10:00:00.100 shadows: Darkness 85 % (of the game's inside darkness, after Playable Eileen's ShadowDarkness; Stock and Soft)
10:00:00.101 shadows: hooks in place (the composite's draw 0055FE43, the device reset 00402E0D); Edge Soft; Soft 12.0 px at 720 lines, scaled with the height (down, blur and up in 2x steps); preview on (the page backdrop 0x526A53)
10:00:00.102 shadows: the edge and the Darkness cover every shadow the game draws: the real-time shadows of every caster in one stencil mask a composite (the player and the weapon in hand, Eileen, Cynthia, enemies, ghosts, Room 302's hauntings, the boss room's spears, event and cut-scene figures), Edge and Darkness; the Tremers' wall shadows: the Darkness (hook 0045F4CA; their edge is their texture's); the shadows baked into the room textures (furniture, doors, items, Room 302) are not drawn as shadows (left as painted)
10:01:00.000 [v] shadows: a Tremer's wall shadow drawn at Darkness 85 %: its alpha 30 -> 29 (85 % of the game's darkening; subtractive ribbon 0x45F1E0, its edge is its texture's)
10:01:05.000 [v] shadows: a Tremer's wall shadow drawn at Darkness 85 %: its alpha 1A -> 16 (85 % of the game's darkening; subtractive ribbon 0x45F1E0, its edge is its texture's)
10:02:00.000 [v] shadows: room 4:0C: 640 Tremer wall shadow draw(s), 600 at the Darkness (85 %; alpha 08..30 asked)
10:02:00.001 [v] shadows: room 4:0C: 1200 composites over 1200 frames (at most 1 in a frame), 1200 soft; ours 0.050 ms a composite on average, 0.300 at most; edge Soft; render targets 4.8 MB; darkness 85 %
"""
# v3.52 SH352: the room line's tail (hard with reasons, no darkness), the once-a-room reason lines; an old 4:1F line
V352S = V333_END + """10:00:00.101 shadows: hooks in place (the composite's draw 0055FE43, the device reset 00402E0D); Edge Soft; Soft 12.0 px at 720 lines, scaled with the height (down, blur and up in 2x steps); preview on (the page backdrop 0x526A53)
10:00:00.102 shadows: the edge and the Darkness cover every shadow the game draws: the real-time shadows of every caster in one stencil mask a composite (the player and the weapon in hand, Eileen, Cynthia, enemies, ghosts, Room 302's hauntings, the boss room's spears, event and cut-scene figures), Edge and Darkness; the Tremers' wall shadows: the Darkness (hook 0045F4CA; their edge is their texture's); the shadows baked into the room textures (furniture, doors, items, Room 302) are not drawn as shadows (left as painted); where the game's darkness is 0 (stage 4 room 0x1F, cut-scene 0x43) no real-time shadow shows, with any edge: nothing to soften there
10:01:00.000 [v] shadows: room 4:22: 591 composites over 591 frames (at most 1 in a frame), 591 soft; ours 0.049 ms a composite on average, 0.086 at most; edge Soft; render targets 47.0 MB; darkness 100 %
10:01:00.010 [v] shadows: room 4:1F: a composite not soft: the game's darkness is 0 here (TEXTUREFACTOR alpha 0: the mask is empty, the game's own draw leaves the picture as it is: no shadow shows, so there is nothing to soften) (darkness 00000000, edge Soft, Darkness 100 %; once a room)
10:02:00.000 [v] shadows: room 4:1F: 2769 composites over 2769 frames (at most 1 in a frame), 0 soft; ours 0.004 ms a composite on average, 0.120 at most; edge Soft; render targets 47.0 MB; darkness 100 %; not soft: 0 hard, 2769 with no darkness (the game's own 0: nothing drawn)
10:02:01.000 shadows: our render targets could not be made (1 in a row): the stock edge this time, tried again
10:02:01.000 shadows: room 4:22: a composite not soft: our render targets could not be made this time: the game's own hard edge, soft again at the next composite (darkness 50000000, edge Soft, Darkness 100 %; once a room)
10:03:00.000 [v] shadows: room 4:22: 1000 composites over 1000 frames (at most 1 in a frame), 997 soft; ours 0.050 ms a composite on average, 0.300 at most; edge Soft; render targets 47.0 MB; darkness 100 %; not soft: 3 hard (render targets 1, failed 2), 0 with no darkness (the game's own 0: nothing drawn)
10:04:00.000 [v] shadows: room 4:1F: 1138 composites over 1138 frames (at most 1 in a frame), 0 soft; ours 0.004 ms a composite on average, 0.098 at most; edge Soft; render targets 47.0 MB; darkness 100 %
10:05:00.000 [v] shadows: room 2:01: 400 composites over 400 frames (at most 1 in a frame), 0 soft; ours 0.000 ms a composite on average, 0.000 at most; edge Stock; render targets 0.0 MB; darkness 85 %; not soft: 400 hard (Stock 400), 0 with no darkness (the game's own 0: nothing drawn)
"""
V349SOFF = V333_END + """10:00:00.101 shadows: hooks in place (the composite's draw 0055FE43, the device reset 00402E0D); Edge Stock; Soft 12.0 px at 720 lines, scaled with the height (down, blur and up in 2x steps); preview on (the page backdrop 0x526A53)
10:00:00.102 shadows: [Shadows] TremerShadows=0: the Tremers' wall shadows stay the game's own (the Darkness does not apply to them)
10:00:00.103 shadows: the edge and the Darkness cover every shadow the game draws: the real-time shadows of every caster in one stencil mask a composite (the player and the weapon in hand, Eileen, Cynthia, enemies, ghosts, Room 302's hauntings, the boss room's spears, event and cut-scene figures), Edge and Darkness; the Tremers' wall shadows: the game's own (no hook); the shadows baked into the room textures (furniture, doors, items, Room 302) are not drawn as shadows (left as painted)
"""



V344G = V333_END + """10:00:00.200 ghost teleport: in (no exe patch; 24 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the nearest standing enemy within 2500 u, else 800 u ahead the way she faces, cooldown 3.0 s; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.000 [v] ghost teleport: Run + Action (Action last: its own use taken back): Richard's fade out (0.5 s), then behind type 03 640 u away
10:01:00.500 [v] ghost teleport: behind type 03 640 u away (enemy 1 of 1 tried, spot 0: 155 u behind its back, floor +0 u of hers): from (100, 200) to (700, 900), facing it; cooldown 3.0 s (warp 1; same room: 2 door line(s), box in)
10:01:01.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 30 body and 30 weapon draw(s))
10:01:02.000 [v] ghost teleport: Run + Action during the cooldown (1.5 s left): no warp
10:01:10.000 [v] ghost teleport: Run + Action (Action first: its press reached the game): Richard's fade out (0.5 s), then 800 u ahead the way she faces
10:01:10.500 [v] ghost teleport: ahead 800 u the way she faces (no standing enemy within 2500 u; try 1 of 7, floor +0 u of hers): from (700, 900) to (700, 1700) (the fade began at (700, 880)); cooldown 3.0 s (warp 2; same room: 2 door line(s), box in)
10:01:11.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 0 body and 0 weapon draw(s))
10:01:20.000 [v] ghost teleport: Run + Action (Action last: its own use taken back): Richard's fade out (0.5 s), then 600 u ahead the way she faces
10:01:20.200 [v] ghost teleport: called off during the fade: she is hit or held (hit phase 1, grab 0) (she fades back in)
10:01:20.400 [v] ghost teleport: Richard's fade ended (drawn see-through on 12 body and 0 weapon draw(s))
10:01:30.000 [v] ghost teleport: not now: no free floor ahead of her in this room (no standing enemy within 2500 u; 7 tries from 800 down to 200 u, 2 door line(s): a wall between 7)
10:01:40.000 [v] ghost teleport: not now: Room 302
"""

# v3.49 GT349: v3.48's chord lines (with "; a later call-off keeps it"), a hold, the room's event zones, a refusal for one
V349G = V333_END + """10:00:00.200 ghost teleport: in (no exe patch; 29 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the nearest standing enemy within 2500 u, else 800 u ahead the way she faces, cooldown 0.0 s; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.000 [v] ghost teleport: room 2:2: 1 walk-in event zone(s) the game would still fire: no warp across or into them (key 00A box at (10, -2147) 1050 x 447) (0 other zone(s) need a press or a look)
10:01:00.001 [v] ghost teleport: Run + Action (Action last: its own use taken back; a later call-off keeps it): Richard's fade out (0.5 s), then 800 u ahead the way she faces
10:01:00.500 [v] ghost teleport: ahead 800 u the way she faces (no standing enemy within 2500 u; try 1 of 7, floor +0 u of hers): from (-31, -6024) to (46, -5228) (the fade began at (-57, -6322)); cooldown 0.0 s (warp 1; same room: 6 door line(s), box in)
10:01:01.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 30 body and 30 weapon draw(s))
10:01:01.020 [v] ghost teleport: Run + Action (held: the next warp; a later call-off keeps it): Richard's fade out (0.5 s), then 800 u ahead the way she faces
10:01:01.520 [v] ghost teleport: ahead 800 u the way she faces (no standing enemy within 2500 u; try 1 of 7, floor +0 u of hers): from (46, -5228) to (46, -4428) (the fade began at (46, -5228)); cooldown 0.0 s (warp 2; same room: 6 door line(s), box in)
10:01:02.020 [v] ghost teleport: Richard's fade ended (drawn see-through on 30 body and 30 weapon draw(s))
10:01:02.040 [v] ghost teleport: not now: no free floor behind the nearest 3 enemy(ies) in this room (type 0A 1366 u first; 63 spots, 6 door line(s): an event's trigger zone on the way 63) (Action left to the game)
10:01:03.000 [v] ghost teleport: Run + Action let go after 2 warp(s) in a row (3 try(ies) refused or called off while held)
10:01:04.000 [v] ghost teleport: not now: a door is in use
10:01:05.000 [v] ghost teleport: not now: the screen is fading (a door or a scene; level 128, to 0)
10:01:05.500 [v] ghost teleport: not now: at the end of the fade-out: inside an event's trigger zone (key 00A, not fired yet): no warp out of it (she fades back in where she is)
10:01:06.000 [v] ghost teleport: room 2:3: 0 walk-in event zone(s) the game would still fire: no warp across or into them (5 other zone(s) need a press or a look)
"""

# v3.50 TP350: through a wall, behind the enemy she faces, the room's floor map, a room visit's counts, the new refusals
V350G = V333_END + """10:00:00.200 ghost teleport: in (no exe patch; 34 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u, else up to 800 u ahead the way she faces, through walls on (onto floor a route of the room reaches), cooldown 0.0 s; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.000 [v] ghost teleport: room 2:4: 0 walk-in event zone(s) the game would still fire: no warp across or into them (18 other zone(s) need a press or a look)
10:01:00.001 [v] ghost teleport: room 2:4: the floor map begins (a grid of 40 x 120 cells of 60 u on the room's box; 7 of 7 door(s) seeded, 0 without a floor there)
10:01:00.004 [v] ghost teleport: Run + Action (Action last: its own use taken back; a later call-off keeps it): Richard's fade out (0.5 s), then 440 u ahead the way she faces, through a wall (the room's floor map is not finished: the warp decides)
10:01:00.300 [v] ghost teleport: room 2:4: the floor map is finished: 4120 cell(s) a route of the room reaches, from 8 seed(s) (0 without a floor); 9.4 ms over 3 run(s)
10:01:00.500 [v] ghost teleport: through 440 u the way she faces (straight ahead; the obstacle from 320 u, 2 spot(s) past it refused first; on the room's floor map, floor -0 u of hers): from (0, 0) to (0, 440) (the fade began at (0, 0)); cooldown 0.0 s (warp 1; same room: 7 door line(s), box in)
10:01:01.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 30 body and 30 weapon draw(s))
10:01:02.000 [v] ghost teleport: Run + Action (Action last: its own use taken back; a later call-off keeps it): Richard's fade out (0.5 s), then behind type 0A 3100 u away (the enemy she faces, 12 degrees off)
10:01:02.500 [v] ghost teleport: behind type 0A 3100 u away (the enemy she faces, 12 degrees off her facing, 1 in the +-35 degree cone; spot 0: 160 u behind its back, floor +0 u of hers): from (0, 440) to (100, 3500), facing it; cooldown 0.0 s (warp 2; same room: 7 door line(s), box in)
10:01:04.000 [v] ghost teleport: not now: no free floor behind the enemy she faces (type 0A 900 u, 20 degrees off her facing; 21 spots, 7 door line(s): a wall between 21) (Action left to the game)
10:01:05.000 [v] ghost teleport: not now: no free floor ahead of her in this room (no standing enemy she faces within 5000 u; 7 tries from 800 down to 200 u, 7 door line(s): a wall between 7; through walls: 5 of 5 ray(s) met an obstacle within 800 u, past it: no route of the room reaches it 25, in a wall 15; the room's floor map 4120 cell(s)) (Action left to the game)
10:01:06.000 [v] ghost teleport: room 2:4 left: 2 warp(s) (1 through walls, 1 behind the enemy she faces, 0 ahead), 2 refused (behind the faced enemy 1, ahead 1); 1 Action / Check press(es) taken back in fade-outs; floor map 4120 cell(s), finished, 9.4 ms over 3 run(s)
10:01:07.000 [v] ghost teleport: room 2:7 left: 0 warp(s) (0 through walls, 0 behind the enemy she faces, 0 ahead), 1 refused (her state 1); 0 Action / Check press(es) taken back in fade-outs; floor map 300 cell(s), not finished, 1.2 ms over 1 run(s)
"""

# v3.51 TP351: the enemy she faces behind collision is skipped (the warp lines say so; the room visit's line counts them)
V351G = V333_END + """10:00:00.200 ghost teleport: in (no exe patch; 34 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u in the open (none past collision), else up to 800 u ahead the way she faces, through walls on (onto floor a route of the room reaches), cooldown 0.0 s; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.500 [v] ghost teleport: through 440 u the way she faces (straight ahead; the obstacle from 320 u, 2 spot(s) past it refused first; on the room's floor map, floor -0 u of hers): from (0, 0) to (0, 440) (the fade began at (0, 0)); cooldown 0.0 s (warp 1; same room: 7 door line(s), box in; 1 enemy(ies) in the cone skipped: behind collision (the first: a wall between (her chest line); type 0B 900 u, 3 degrees off))
10:01:02.500 [v] ghost teleport: behind type 0A 1200 u away (the enemy she faces, 15 degrees off her facing, 1 in the +-35 degree cone; spot 0: 160 u behind its back, floor +0 u of hers): from (0, 440) to (300, 1600), facing it; cooldown 0.0 s (warp 2; same room: 7 door line(s), box in; 2 enemy(ies) in the cone skipped: behind collision (the first: a low barrier between (a turnstile, a counter, a fence); type 03 700 u, 1 degrees off))
10:01:04.000 [v] ghost teleport: not now: no free floor ahead of her in this room (no standing enemy she faces within 5000 u; 1 enemy(ies) in the cone skipped: behind collision (the first: a ghost in its wall (its portal open); type 0B 600 u, 8 degrees off); 7 tries from 800 down to 200 u, 7 door line(s): a wall between 7; through walls: 5 of 5 ray(s) met an obstacle within 800 u, past it: no route of the room reaches it 25; the room's floor map 4120 cell(s)) (Action left to the game)
10:01:06.000 [v] ghost teleport: room 2:4 left: 2 warp(s) (1 through walls, 1 behind the enemy she faces, 0 ahead), 1 refused (ahead 1); 0 Action / Check press(es) taken back in fade-outs; 4 enemy(ies) in the cone skipped behind collision in 3 try(ies); floor map 4120 cell(s), finished, 9.4 ms over 3 run(s)
10:01:07.000 [v] ghost teleport: room 2:7 left: 0 warp(s) (0 through walls, 0 behind the enemy she faces, 0 ahead), 1 refused (her state 1); 0 Action / Check press(es) taken back in fade-outs; 0 enemy(ies) in the cone skipped behind collision in 0 try(ies); floor map not built
"""

# v3.52 TP352: every landing proven; freed from a wall (after a warp, at a warp from inside one, left inside one)
V352G = V333_END + """10:00:00.200 ghost teleport: in (no exe patch; 34 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u in the open (none past collision), else up to 800 u ahead the way she faces, through walls on (onto floor a route of the room reaches), cooldown 0.0 s; every landing proven (her body free, on the room's floor map); inside a wall after a warp: moved to the nearest proven floor; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.000 [v] ghost teleport: room 4:17: the floor map begins (a grid of 69 x 69 cells of 60 u on the room's box; 9 of 9 door(s) seeded, 0 without a floor there, 1 inside collision)
10:01:00.010 [v] ghost teleport: room 4:17: the floor map is finished: 1624 cell(s) a route of the room reaches, from 9 seed(s) (0 without a floor); 12.6 ms over 1 run(s); 1 seed(s) inside collision refused
10:01:00.500 [v] ghost teleport: behind type 09 343 u away (the enemy she faces, 1 degrees off her facing, 2 in the +-35 degree cone; spot 4: 160 u on its far side (no usable facing), floor +0 u of hers, proven: her body free, on the room's floor map): from (-1752, 788) to (-1542, 1181), facing it; cooldown 0.0 s (warp 1; same room: 9 door line(s), box in)
10:01:02.000 [v] ghost teleport: not now: no free floor behind the enemy she faces (type 09 343 u, 1 degrees off her facing; 21 spots, 9 door line(s): a wall between 2, no room for her body 19) (Action left to the game)
10:01:03.500 [v] ghost teleport: ahead 700 u the way she faces (no standing enemy she faces within 5000 u; try 2 of 7, floor +0 u of hers, proven: her body free, on the room's floor map): from (0, 0) to (0, 700) (the fade began at (0, 0)); cooldown 0.0 s (warp 2; same room: 9 door line(s), box in)
10:01:03.700 ghost teleport: freed from a wall: after warp 2 (ahead) her body stood inside collision at (0, 700) for 0.15 s: moved 62 u to the nearest proven floor cell (0, 638), floor +0 u of hers (9 cell(s) tried)
10:01:05.500 ghost teleport: freed from a wall: at the warp she stood inside collision at (-1600, 1320) and no other landing was proven: to the nearest proven floor cell (-1620, 1194), 128 u away, floor +0 u of hers (warp 3)
10:01:07.700 [v] ghost teleport: inside collision after warp 4 at (100, 200): no proven floor cell within 480 u (12 tried; floor map 900 cell(s)): not moved (Ghost Teleport or No Clip moves her)
10:01:08.000 [v] ghost teleport: room 4:17 left: 2 warp(s) (0 through walls, 1 behind the enemy she faces, 1 ahead), 1 refused (behind the faced enemy 1); 0 Action / Check press(es) taken back in fade-outs; 0 enemy(ies) in the cone skipped behind collision in 0 try(ies); 2 time(s) freed from a wall; floor map 1624 cell(s), finished, 12.6 ms over 1 run(s)
"""

# v3.58 GT358: the clean fade's lines (the install's draw mode, the fade line's draw path by filter, a missed late frame)
V358GT = V333_END + """10:00:00.200 ghost teleport: the fade's draw: Clean (after the actor models: depth pre-pass + one blend, pixel shader 5) (the call 004EF905 to ActorDrawModels hooked); Thermal: her heat body fades with her (a depth pre-pass, then the heat x her opacity); Spirit Vision: her soul fire fades with her; her real-time shadow drawn from half opacity
10:00:00.201 ghost teleport: in (no exe patch but the clean fade's call 004EF905; 35 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u in the open (none past collision), else up to 800 u ahead the way she faces, through walls on (onto floor a route of the room reaches), cooldown 0.0 s; every landing proven (her body free, on the room's floor map); inside a wall after a warp: moved to the nearest proven floor; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:01.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 179 body and 179 weapon draw(s)); the draw: late 180 frame(s) (179 with the depth pre-pass), in place 0 (shader 4) / 0 (shader 5), 0 missed; filter None: heat body faded 0, soul fire faded 0; her shadow hidden 90
10:01:01.001 ghost teleport: the first fade under the filter None: clean (after the actor models: her nearest surface on a depth pre-pass, one blend, the game's pixel shader 5); the draw: late 180 frame(s) (179 with the depth pre-pass), in place 0 (shader 4) / 0 (shader 5), 0 missed; filter None: heat body faded 0, soul fire faded 0; her shadow hidden 90
10:01:03.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 178 body and 178 weapon draw(s)); the draw: late 180 frame(s) (178 with the depth pre-pass), in place 0 (shader 4) / 0 (shader 5), 0 missed; filter Thermal: heat body faded 178, soul fire faded 0; her shadow hidden 90
10:01:05.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 170 body and 170 weapon draw(s)); the draw: late 172 frame(s) (170 with the depth pre-pass), in place 6 (shader 4) / 2 (shader 5), 1 missed; filter Spirit Vision: heat body faded 0, soul fire faded 176; her shadow hidden 88
10:01:05.001 ANOMALY: ghost teleport: her pose was built for the clean fade but she was not drawn after the actor models in 1 frame(s)
"""
V358GT_NOTIN = V333_END + """10:00:00.200 ghost teleport: the fade's draw: One pass (pixel shader 5); Thermal: her heat body fades with her (the heat x her opacity, one pass); Spirit Vision: her soul fire fades with her; her real-time shadow drawn from half opacity
10:00:00.200 ghost teleport: the clean fade's draw is not in (004EF900 is not the game's code (another mod?)): one pass in place
10:00:00.201 ghost teleport: in (no exe patch; 34 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u, cooldown 0.0 s; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:01.000 [v] ghost teleport: Richard's fade ended (drawn see-through on 180 body and 180 weapon draw(s)); the draw: late 0 frame(s) (0 with the depth pre-pass), in place 0 (shader 4) / 180 (shader 5), 0 missed; filter None: heat body faded 0, soul fire faded 0; her shadow hidden 90
"""

V343G = V333_END + """10:00:00.200 ghost teleport: in (no exe patch; 13 game functions checked), [Gameplay] GhostTeleport On; hold Run 0.4 s standing still: behind the nearest standing enemy within 2500 u, cooldown 3.0 s, Richard's warp sound 0xEC86 on, Echo Doubles' teleport smoke
10:01:00.000 [v] ghost teleport: behind type 03 640 u away (enemy 1 of 2 tried, spot 0: 155 u behind its back, floor +0 u of hers): from (100, 200) to (700, 900), facing it; cooldown 3.0 s (warp 1)
10:01:01.000 [v] ghost teleport: Run held, waiting for the cooldown (2.0 s left)
10:01:04.000 [v] ghost teleport: behind type 0B 900 u away (enemy 2 of 2 tried, spot 4: 180 u behind its back, floor -10 u of hers): from (700, 900) to (0, 0), facing it; cooldown 3.0 s (warp 2)
10:01:10.000 [v] ghost teleport: not now: no standing enemy within 2500 u (0 enemies in the room)
10:01:20.000 [v] ghost teleport: not now: Room 302
10:01:30.000 [v] ghost teleport: not now: no standing enemy within 2500 u (2 enemies in the room)
"""

# v3.40 LG340: a game folder with logs\ (logrotate.inc): four sessions on three renderers, one a crash, plus the copies
# SH4Refined.prev.log = its rotated twin and a file that is not Refined's
# v3.43 FN343: the HD menu font's lines (font.inc)
V343F = V333_END + r'''10:00:00.100 [v] settings: [Textures] MenuFont EB Garamond: fonts\EBGaramond.sh4font (EB Garamond, 4x; fonts 0 / 1: 212 / 212 glyphs), hook 005567F0
10:00:05.000 font: EB Garamond (fonts\EBGaramond.sh4font): the glyph page is now 2048 x 2048 (4x, MANAGED A8R8G8B8, 16 MB); the stock page 0A1B2C3D stays alive
10:00:05.000 [v] font: font 0 (struct 05F10020) matches EB Garamond's metrics (crc 1A2B3C4D): its Latin glyphs draw from the sheet
10:00:05.000 font: font 1 (struct 05F40380, metrics crc 00000001) is not the font EB Garamond was made for (crc 5E6F7A8B): its glyphs stay the stock ones (upscaled)
'''
V343FS = V333_END + r'''10:00:00.100 font: [Textures] MenuFont Fancy: fonts\Fancy.sh4font not found (error 2): the stock font
'''
# v3.44 FN344: Stock at the start, then the Menu Font row (Options > Option 1) switched live twice
V344FN = V333_END + r'''10:00:00.100 settings: [Textures] MenuFont Stock: the stock font
10:00:00.200 [v] font: Options > Option 1 has a Menu Font row (row 7 of 8, above Exit; 4 values; it switches live): Stock
10:01:00.000 font: Menu Font -> EB Garamond (Options, live): fonts\EBGaramond.sh4font (EB Garamond, 4x; fonts 0 / 1: 212 / 212 glyphs); every glyph is drawn again at the next frame with text (the 2048 x 2048 page is made then)
10:01:00.050 font: EB Garamond (fonts\EBGaramond.sh4font): the glyph page is now 2048 x 2048 (4x, MANAGED A8R8G8B8, 16 MB); the stock page 0A1B2C3D stays alive
10:01:00.050 [v] font: font 0 (struct 05F10020) matches EB Garamond's metrics (crc 1A2B3C4D): its Latin glyphs draw from the sheet
10:01:05.000 font: Menu Font -> Crimson Text (Options, live): fonts\CrimsonText.sh4font (Crimson Text, 4x; fonts 0 / 1: 211 / 211 glyphs); every glyph is drawn again at the next frame with text
'''

# v3.47 SB347: the save list's Bank row: its first draw and mouse clicks on the arrows (savebanks.inc)
V347SB = V333_END + r'''10:00:00.100 [v] save banks: the Bank row draws "Bank 2" in the list's own font (Menu Font EB Garamond), 58 units wide, centred at x 256; arrows at x 158..178 / 334..354 click to the previous / next bank
10:00:01.000 save banks: bank 1
10:00:01.000 [v] save banks: mouse click on the left arrow: bank 2 -> 1
10:00:01.500 [v] save banks: mouse click on the left arrow: bank 1 -> 1
10:00:02.000 save banks: bank 2
10:00:02.000 [v] save banks: mouse click on the right arrow: bank 1 -> 2
'''
# v3.48 SB348: the per-step lines verbose, one normal line per settled change (savebanks.inc)
V348SB = V333_END + r'''10:00:00.050 save banks: load list on bank 3
10:00:00.100 [v] save banks: the Bank row draws "Bank 3" in the list's own font (Menu Font EB Garamond), 55 units wide, centred at x 256; arrows at x 158..178 / 334..354 click to the previous / next bank
10:00:01.100 [v] save banks: bank 13
10:00:01.600 [v] save banks: bank 23
10:00:02.000 [v] save banks: bank 24
10:00:02.000 [v] save banks: mouse click on the right arrow: bank 23 -> 24
10:00:02.500 [v] save banks: bank 25
10:00:03.500 save banks: bank 3 -> 25 in the load list (4 steps: keys 1, pad 1, mouse 2; by 10: 2)
10:00:09.000 save banks: bank 25 -> 24 in the load list (1 step: keys 1, pad 0, mouse 0; by 10: 0)
10:01:00.000 save banks: bank 7
'''
# v3.49 SB349: the lists' highlight bar (savebanks.inc SbListBarInstall)
V349SB = V333_END + r'''10:00:00.010 save banks: list highlight bar: blue (the game's blue menu bar, 56FCC0's colour; 56FDCF)
10:00:00.050 save banks: load list on bank 3
'''
V349SBY = V333_END + r'''10:00:00.010 save banks: list highlight bar: yellow (the game's own list bar; [SaveBanks] ListBar=Yellow)
'''
V349SBX = V333_END + r'''10:00:00.010 save banks: 0056FDCF is not stock: expected 81 CE 00 00 80 FF C1 E6 08 0B F0 
10:00:00.010 save banks: list highlight bar: yellow (56FDCF is not stock: nothing written)
'''


# v3.50 FI350: Fade In (fadein.inc): the install line, verbose starts, a portal drawn, two room lines, a menu change, an
# ini re-read, a type with a draw state of its own
FI_INSTALL = ("fade in: in (no exe patch: the model draw 0052AEB5 and shadow 0052AF95 hooks; the game's see-through enemy draw "
              "0045C880; the portal %s); [Gameplay] FadeIn %s, FadeInSeconds 0.80; never bosses, Wall Men, Walter, event or "
              "cut-scene figures; a fading enemy acts as usual")
V350FI = V333_END + """10:00:00.300 """ + FI_INSTALL % ('from the scene pass 004EFBFD', 'Fade + Portal') + """
10:00:05.000 [v] fade in: room load 02040001 (type 0A) fades in over 0.80 s at -79 -150 -1597 (room 2:4, 0.0 s into the visit)
10:00:09.000 [v] fade in: follower FFFF0007 (type 0B) fades in over 0.80 s from a blood portal at 10 0 -200 (room 2:2, 4.1 s into the visit)
10:00:09.020 fade in: a blood portal drawn (viewport 3D 2560x1440, the exact depth of 012E3ED0)
10:00:20.000 fade in: room 2:2: 4 fade(s) (room load 2, follower 1, wanderer 0, copy 1, revive 0, ghost 0, monster 0), 1 portal(s); 2 not faded (stage 0, cut-scene 0, type 1, boss 0, event 0, dead 1, own draw 0, own portal 0, own fade 0)
10:00:30.000 fade in: FadeIn Fade
10:00:40.000 fade in: room 2:4: 1 fade(s) (room load 0, follower 0, wanderer 0, copy 0, revive 1, ghost 0, monster 0), 0 portal(s); 1 not faded (stage 0, cut-scene 0, type 0, boss 0, event 0, dead 0, own draw 0, own portal 1, own fade 0)
10:00:50.000 fade in: [Gameplay] FadeIn read again: Fade + Portal
10:00:51.000 [v] fade in: type 0A is drawn with a draw state of its own (pre-draw 0045C840): drawn as the game draws it
"""
# v3.50 FI350: an unknown ini value and Fade In off (0x45C880 not stock: a warning too)
V350FI2 = V333_END + """10:00:00.290 fade in: [Gameplay] FadeIn "Dissolve" is not Off / Fade / Fade + Portal: Fade + Portal (the default)
10:00:00.300 fade in: OFF (0045C880, the game's see-through enemy draw, is not the stock code: another mod?); enemies appear as the game makes them
"""
# v3.50 FI350: a portal that was never drawn, a fault, a menu value that could not be saved
V350FI3 = V333_END + """10:00:00.300 """ + FI_INSTALL % ('from the scene pass 004EFBFD', 'Fade + Portal') + """
10:00:40.000 fade in: room 3:1: 2 fade(s) (room load 0, follower 0, wanderer 0, copy 0, revive 0, ghost 1, monster 1), 1 portal(s); 0 not faded (stage 0, cut-scene 0, type 0, boss 0, event 0, dead 0, own draw 0, own portal 0, own fade 0)
10:01:00.000 fade in: a fault in the model draw (code C0000005 at 0045C8F2): Fade In is off for this session (enemies are drawn as the game draws them)
10:01:00.001 ANOMALY: fade in: a fault in the model draw (code C0000005 at 0045C8F2): off for the session
10:01:05.000 fade in: FadeIn Off applies now but could not be saved in SH4Refined.ini (error 5)
"""

# v3.51 MU351: the sound in the Extra Menu's lists (extramenu.inc MuLogSound): the install line, the load list cancelled and
# then used, the save menu, a chest whose music was not paused (+ its ANOMALY line)
MU_S = 'extra menu: sound in the '
V351MU = V333_END + """10:00:00.010 extra menu: sound in the Storage Chest / Save Game / Load Game: paused as in the pause menu ([ExtraMenu] PauseSound=1)
10:00:05.000 extra menu: load list opened
10:00:05.000 """ + MU_S + """load list: opened from the pause: pause mode 2, master 0.00, fade 0: the level music stays paused
10:00:09.000 extra menu: back in the pause menu on the Extra Menu, the world kept frozen (1)
10:00:09.000 extra menu: load list cancelled
10:00:09.000 """ + MU_S + """load list: closed, back in the pause: pause mode 0, master 0.00, fade 4: the level music stays paused
10:00:12.000 """ + MU_S + """load list: opened from the pause: pause mode 2, master 0.00, fade 0: the level music stays paused
10:00:20.000 extra menu: load game: slot read (stage 2 room 1)
10:00:20.000 """ + MU_S + """load list: closed, a save loads (the room change takes the music over): pause mode -1, master 0.00, fade 1: the level music comes back
10:00:30.000 """ + MU_S + """save menu: opened from the pause: pause mode 2, master 0.00, fade 0: the level music stays paused
10:00:35.000 """ + MU_S + """save menu: closed, back in the pause: pause mode 0, master 0.00, fade 4: the level music stays paused
10:00:40.000 """ + MU_S + """storage chest: opened from the pause: pause mode 2, master 0.20, fade 0: the level music PLAYS quietly
10:00:40.001 ANOMALY: extra menu: the level music is not paused in the storage chest (opened from the pause; pause mode 2, master 0.20, fade 0)
"""
# v3.52 SND352: Sound (sound.inc): the install line, the start line, changes on Option 1 and the Sound page, a discard, a save's
# Sound put back, the engine re-applied, two minute lines
SND_IN_OK = ('sound: in: pan law Smooth (004090BD / 0040B617), volume hooks in (Night Mode), Room Reverb in (the sound reads of '
             '00ED4F40), Mono fold in (streams) / in (music); the mode at the first frame (Stereo)')
SND_START = ("sound: Mode %s (the game's Sound %d, engine %d), pan law %s, Stereo Width %d %%, Headphones floor -9 dB, Room Reverb %s "
             "(%s), Night Mode %s, Voice volume not in this build, Mono fold on; speakers stereo (00140004)")
SND_MIN = ('[v] sound: minute: volumes 2D %d, 3D %d, streams %d (Night Mode %s: %d changed); pans 2D %d (one ear only %d; the stock '
           'law %d), streams %d (one ear only %d; the stock law %d); Mono: %d stream block(s) folded, %d music fold(s); Mode %s, engine %d')
V352SND = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:01.000 """ + SND_START % ('Stereo', 1, 1, 'Smooth', 100, 'On', 'probe ok', 'Off') + """
10:00:01.000 [v] sound: reverb probe: 3D buffer hr 0878000A (DS_NO_VIRTUALIZATION: no HRTF, plain 3D), SetFX hr 00000000 result 2, reverb object hr 00000000; 2D buffer hr 00000000, SetFX hr 00000000 result 2, reverb object hr 00000000
10:01:01.000 """ + SND_MIN % (1200, 40, 300, 'Off', 0, 1000, 5, 400, 200, 0, 60, 0, 0, 'Stereo', 1) + """
10:01:30.000 sound: Mode Stereo -> Headphones (Options): the game's Sound 1 (Stereo), the other ear at most 9 dB down
10:01:31.000 sound: Stereo Width 100 -> 80 % (Options)
10:01:32.000 sound: Room Reverb On -> Off (Options): the sound reads of the CPU class see 0
10:01:33.000 sound: Night Mode Off -> Low (Options)
10:01:40.000 sound: Mode Headphones -> Stereo (Options discarded): the game's Sound 1 (Stereo)
10:01:40.000 sound: Options discarded: the engine back to Sound 1 (it kept 0, the last value passed over)
10:01:41.000 sound: the engine was told Sound 0 but the Options say 1 (the game's discard skips Sound): applied
10:01:50.000 sound: the Options block's Sound came in as 2 (a save's or the memory card's copy): 1 for Mode Stereo
10:02:01.000 """ + SND_MIN % (800, 10, 100, 'Low', 700, 500, 0, 100, 100, 0, 40, 0, 0, 'Stereo', 1) + """
"""
# v3.52 SND352: the first start (Mode from the save's byte), PanLaw=Stock, the volume sites not stock, the reverb probe failed
V352SND1 = V333_END + """10:00:00.005 sound: volume (004090A6 / 00409285 / 0040B5E7): 004090A6 is not the GOG v7 code (E8 11 22 33 ...; another mod?): not installed
10:00:00.010 sound: in: pan law Stock ([Sound] PanLaw=Stock: not patched), volume hooks NOT IN (Night Mode), Room Reverb in (the sound reads of 00ED4F40), Mono fold off (MonoFold=0) (streams) / off (music); the mode at the first frame (first start: from the save's Sound)
10:00:01.000 sound: first start: [Sound] Mode=Mono, from the save's Option 1 Sound 0 (Monaural)
10:00:01.000 ANOMALY: sound: Room Reverb: DirectSound would not make a buffer with the Waves Reverb (3D buffer hr 88780078, SetFX hr 80004005 result 0, reverb object hr 80004005; -): no reverb this session
10:00:01.000 """ + SND_START % ('Mono', 0, 0, 'Stock', 100, 'On', 'PROBE FAILED: none', 'Off') + """
"""
# v3.56 SD356: Background, the keep-awake signal, focus changes, the device watch (sound.inc)
SD_BG_IN = ('sound: background: [Sound] Background Mute (the buffer sites 004095FE / 00409B02 / 0040A14C / 0040A723 in); keep-awake on '
            'at the first frame; device watch on at the first frame')
SD_SPK = 'Speakers (Realtek(R) Audio)'
V356SD = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:00.011 """ + SD_BG_IN + """
10:00:01.000 """ + SND_START % ('Stereo', 1, 1, 'Smooth', 100, 'On', 'probe ok', 'Off') + """
10:00:01.000 sound: keep-awake: on: a 45 Hz tone at -72.2 dBFS (level 8 of 32767, far below hearing) loops under the game's sound, also while another window is in front (DirectSound's global focus): the sound device never carries a silent stream, so a wireless headset stays awake
10:00:01.100 sound: device: the game plays on \"""" + SD_SPK + """\" (Windows' default when its sound started); a change of Windows' default device is logged (DirectSound stays on the device it started with: restart the game to use another one)
10:02:01.000 sound: focus: another window is in front (the game was in front 120.5 s): Background Mute: DirectSound mutes the game's sounds; keep-awake plays on (the device stays awake)
10:02:46.200 sound: focus: the game is in front again after 45.2 s behind other windows: its sounds play (the keep-awake signal kept the device awake)
10:02:50.000 sound: Background Mute -> Play (Options): sounds that start from now on go on while another window is in front (DirectSound's global focus); the ones playing keep theirs until they end
10:03:00.000 sound: device: the default sound device changed to "Headset (Arctis 7)"; restart the game to use it (the game keeps playing on \"""" + SD_SPK + """\": DirectSound stays on the device it started with; following it live is not built)
10:03:30.000 sound: device: the game's sound device \"""" + SD_SPK + """\" is unplugged: no game sound until it is back (restart the game to use another device)
10:03:32.000 sound: keep-awake: it had stopped (status 00000002, the buffer was lost): restore hr 00000000, fill hr 00000000, play hr 00000000
"""
# v3.56 SD356: the sites not stock, no keep-awake buffer, no device watch, a bad ini value, the default back on the game's device
V356SD1 = V333_END + """10:00:00.005 sound: [Sound] Background="Loud" is not Mute / Play: Mute
10:00:00.006 sound: Background: 004095FE is not the GOG v7 code (E9 11 22 33 ...; another mod?; Play2D 00409530 (add edx,0C0h)): not installed, the game's own focus (muted while another window is in front)
10:00:00.010 sound: background: [Sound] Background Mute (the buffer sites 004095FE / 00409B02 / 0040A14C / 0040A723 NOT IN: the game's own focus); keep-awake on at the first frame; device watch on at the first frame
10:00:01.000 ANOMALY: sound: keep-awake: DirectSound would not make or play its buffer (create hr 88780078, fill hr 80004005, play hr 80004005): none this session (a wireless headset may still fall asleep behind other windows)
10:00:01.100 sound: device watch: no MMDevice enumerator (hr 80040154): no device watch
10:05:00.000 sound: device: the default sound device changed to "Headset"; restart the game to use it (the game keeps playing on "Speakers": DirectSound stays on the device it started with; following it live is not built)
10:05:10.000 sound: device: the default sound device is the game's "Speakers" again: nothing to do
"""
# v3.58 SD358: Volume 0 = silent; Background Mute by the sound session (mute / unmute, a re-sweep, a session left muted by an
# earlier game, the user's own mute, the window closing behind other windows, the minute line)
SD_ZERO_IN = ("sound: volume 0: silent: the game's own 0 (Music / Effects Volume 0, a pause's master 0) reached DirectSound as -60 dB "
              "(its attenuation's floor; -40 dB with Night Mode High); now DirectSound's silence: 2D sounds and the music in (004090A6), "
              "streams in (0040B5E7) (the fading stream 0x2774 by its set level, 0040B2E7), 3D sounds in")
V358SD = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:00.011 """ + SD_ZERO_IN + """
10:00:00.012 """ + SD_BG_IN + """
10:00:01.000 """ + SND_START % ('Stereo', 1, 1, 'Smooth', 100, 'On', 'probe ok', 'High') + """
10:00:01.000 sound: keep-awake: on: a 45 Hz tone at -72.2 dBFS (level 8 of 32767, far below hearing) loops under the game's sound, also while another window is in front (DirectSound's global focus): the sound device never carries a silent stream, so a wireless headset stays awake
10:00:01.100 sound: device: the game plays on \"""" + SD_SPK + """\" (Windows' default when its sound started); a change of Windows' default device is logged (DirectSound stays on the device it started with: restart the game to use another one)
10:00:01.101 sound: background: 2 sound session(s) of the game were still muted by SH4 Refined (the game ended behind other windows): unmuted
10:00:01.102 sound: background: 1 sound session(s) of the game are muted in Windows (not by SH4 Refined): the game is muted in the Windows Volume Mixer; left as it is (unmute it there)
10:00:01.102 sound: background: SH4Refined.muted names 1 session(s) not found at this start (another output device?): kept for a later start (30 days at most)
10:00:01.102 sound: background: 2 entries of SH4Refined.muted older than 30 days dropped
10:02:20.000 sound: background: a sound session SH4 Refined had muted was unmuted in the Windows Volume Mixer while the game was behind other windows: left as you set it
10:00:01.103 sound: background: Mute by the sound session: 2 session(s) of the game on 2 output device(s) ("Speakers (Realtek(R) Audio)" among them); while another window is in front Refined mutes them (every sound at once, the keep-awake tone included) and unmutes only those it muted
10:00:01.300 sound: background: the buffer sites now Play (Background Mute by the sound session: DirectSound's own focus rule is not needed)
10:01:01.000 [v] sound: minute: volume 0: 120 2D, 4 3D, 1800 stream volume(s) set to silence (the game's own 0; it gives DirectSound -60 dB)
10:02:01.000 sound: focus: another window is in front (the game was in front 120.5 s): Background Mute: Refined mutes the game's sound session (every sound at once); keep-awake muted with it
10:02:01.004 sound: background: muted 2 sound session(s) of the game (2 output device(s); 3 ms; 1 already muted, left alone)
10:02:09.000 sound: background: muted 1 more sound session(s) of the game (2 output device(s); 2 ms; 3 already muted, left alone)
10:02:46.200 sound: focus: the game is in front again after 45.2 s behind other windows: its sounds play
10:02:46.203 sound: background: unmuted 3 sound session(s) of the game
10:03:00.000 sound: focus: another window is in front (the game was in front 13.8 s): Background Mute: Refined mutes the game's sound session (every sound at once); keep-awake muted with it
10:03:00.004 sound: background: muted 3 sound session(s) of the game (2 output device(s); 4 ms; 1 already muted, left alone)
10:03:10.000 sound: background: the window closes behind other windows: the game's sound sessions unmuted first (done)
"""
# v3.58 SD358: no session to mute (the fallback): the sites back to Mute, sounds with the global focus behind other windows, the
# tone stopped and played again, a session lost later (ANOMALY), Volume 0 off
V358SD1 = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:00.011 sound: volume 0: off ([Sound] ZeroSilent=0): the game's own (its 0 plays at -60 dB)
10:00:01.103 sound: background: no sound session of the game to mute (none found): Background Mute by DirectSound's own focus rule (sounds that start from now on)
10:02:01.000 sound: focus: another window is in front (the game was in front 120.5 s): Background Mute: DirectSound mutes the game's sounds; keep-awake stopped (Mute)
10:02:01.001 sound: keep-awake: stopped while another window is in front (Background Mute without a sound session) (hr 00000000)
10:02:01.002 sound: background: 3 of the game's sounds carry the global focus and go on behind other windows until they end (no sound session to mute: DirectSound's focus rule mutes the sounds that start from now on)
10:02:46.200 sound: focus: the game is in front again after 45.2 s behind other windows: its sounds play
10:02:46.201 sound: keep-awake: playing again (hr 00000000)
10:04:00.000 ANOMALY: sound: background: no sound session of the game could be muted (0 found): Background Mute by DirectSound's own focus rule from now on (sounds that start from now on)
10:04:00.001 sound: background: the buffer sites now Mute (Background Mute without a sound session: DirectSound's own focus rule mutes sounds that start from now on)
10:05:00.000 sound: background: SH4Refined.muted could not be written (a write failed, error 112): the old one is kept; a sound session it would newly name is not muted (Background Mute by DirectSound's own focus rule for it)
10:05:00.001 sound: background: SH4Refined.muted could not be written (the replace failed, error 5): the old one is kept; a sound session it would newly name is not muted (Background Mute by DirectSound's own focus rule for it)
10:05:00.002 sound: background: SH4Refined.muted named 2 sound session(s) of the game as pending (a mute not confirmed when the game ended): left as they are, 1 of them muted now (if the game stays silent, unmute it in the Windows Volume Mixer); the entries dropped
"""
# v3.59 SD359: the lost-device guard (the install line with Playable Eileen loaded, the first frame's decision, the headset
# switched off: the device watch's line, the first stand-in, a second try that made it, the count lines) and the fault watch
# (its start, a fault inside dgVoodoo's d3d9.dll caught by the warm-up's guard, one inside Refined, the Direct3D stop, the end)
V359SD = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:00.011 sound: lost-device guard: PlayMusic 0040A1DE in, the streams 0040A797 in; Play2D 00409691 / Play3D 00409BC5 at the first frame (Playable Eileen is loaded: its own guard may take it): a CreateSoundBuffer that fails (the sound device gone, a headset switched off) gives the game a silent stand-in buffer instead of the stock crash
10:00:01.000 sound: lost-device guard: at the first frame: Play2D 00409691 / Play3D 00409BC5 Playable Eileen's own guard (it skips the sound)
10:00:01.100 sound: device: the game plays on "Headphones (S6520)" (Windows' default when its sound started); a change of Windows' default device is logged (DirectSound stays on the device it started with: restart the game to use another one)
10:05:00.000 sound: device: the game's sound device "Headphones (S6520)" is unplugged: no game sound until it is back (restart the game to use another device); the lost-device guard keeps the game running: its new sounds are silent until a restart
10:05:02.000 sound: CreateSoundBuffer failed in the streams' CreateBuffer 0x40A6D0 (hr 88780096): the second try made it
10:05:07.000 sound: the device is gone: CreateSoundBuffer failed in PlayMusic 0x40A080 (hr 88780096 DSERR_BUFFERLOST, again 88780096; flags 000080C0, 524288 bytes, 2 ch 11025 Hz 16-bit): a silent stand-in buffer instead of the stock crash; the game plays on without sound (restart the game to hear it again)
10:06:00.000 sound: the device is gone: 3 sound(s) made silent (2D 0, 3D 0, music 3, streams 0; 3 stand-in(s) held now, 0 shared; the minute)
10:07:30.000 sound: the device is gone: 41 sound(s) made silent (2D 0, 3D 0, music 3, streams 38; 4 stand-in(s) held now, 0 shared; the window closes)
"""
# v3.60 SD360: the Audio Device and the follow (sndfollow.inc), in the formats the dll writes: the start site, the start on a
# chosen device that is not connected, the list, the headset going away and the follow to Windows' default, a failed attempt,
# the headset back, a pick in the row, the marker's entry of a device Windows no longer has, the close
V360SD = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:00.011 sound: audio device: the start's DirectSoundCreate8 0040C10C in: your Audio Device "Headphones (G522 Gaming Headset)" {12345678-9ABC-4DEF-8123-000000000007}; following the device live on ([Sound] FollowDevice=1)
10:00:00.900 sound: audio device: your Audio Device "Headphones (G522 Gaming Headset)" ({12345678-9ABC-4DEF-8123-000000000007}) could not be opened (hr 88780078; not connected?): Windows' default instead; the choice is kept: the sound moves to it when it is connected
10:00:01.090 sound: audio device: 2 output device(s): "S6520" = Headphones (S6520) (Windows' default); "1 XZ320QU S3" = 1 - XZ320QU S3 (AMD High Definition Audio Device)
10:00:01.100 sound: device: the game plays on "Headphones (S6520)" (Windows' default when its sound started); a change of Windows' default device is logged (the game's sound follows the device: Sound > Audio Device)
10:00:01.120 sound: background: SH4Refined.muted named a sound session of the game on {0.0.0.00000000}.{12345678-9abc-4def-8123-456789abcdef}, an output device Windows no longer has (hr 80070490): dropped (it can never be found again)
10:05:00.000 sound: device: the game's sound device "Headphones (S6520)" is not present: the game's sound moves to the next device in a moment (the follow: your Audio Device, else Windows' default); until then the lost-device guard keeps the game running silent
10:05:00.010 sound: device: the default sound device changed to "1 - XZ320QU S3 (AMD High Definition Audio Device)" (the game plays on "Headphones (S6520)"): the game's sound follows it only while your Audio Device is not connected
10:05:02.100 sound: follow: DirectSound could not be made on "1 - XZ320QU S3 (AMD High Definition Audio Device)" (SetCooperativeLevel, hr 88780096; the device was gone; Windows' default): the game's sound stays where it was; again in 3 s (attempt 1 of 5)
10:05:06.200 sound: follow: the game's sound is on "1 - XZ320QU S3 (AMD High Definition Audio Device)" now (Windows' default; the device was gone; Windows' default) after 41 ms: 0 buffer(s) copied, 9 filled again from their place, 1 silent stand-in(s), 31 idle slot(s) cleared, 8 playing again, 2 reverb(s); the listener, the keep-awake tone; the old device released
10:05:06.200 ANOMALY: sound: follow: 1 buffer(s) of the game could not be made on "1 - XZ320QU S3 (AMD High Definition Audio Device)": silent stand-ins (they end as the game's own would)
10:05:06.201 [v] sound: keep-awake: on again on the new sound device
10:09:00.000 sound: audio device: 3 output device(s): "S6520" = Headphones (S6520); "1 XZ320QU S3" = 1 - XZ320QU S3 (AMD High Definition Audio Device) (Windows' default); "G522 Headset" = Headphones (G522 Gaming Headset)
10:09:02.050 sound: follow: the game's sound is on "Headphones (G522 Gaming Headset)" now (your Audio Device; your Audio Device) after 63 ms: 0 buffer(s) copied, 12 filled again from their place, 0 silent stand-in(s), 2 idle slot(s) cleared, 12 playing again, 0 reverb(s); the listener, the keep-awake tone; the old device released
10:20:00.000 sound: audio device: "Headphones (G522 Gaming Headset)" -> "Default" (Options): the sound moves there in a moment
10:20:01.000 sound: follow: the game's sound is on "1 - XZ320QU S3 (AMD High Definition Audio Device)" now (Windows' default; Windows' default changed) after 22 ms: 12 buffer(s) copied, 0 filled again from their place, 0 silent stand-in(s), 0 idle slot(s) cleared, 10 playing again, 0 reverb(s); the listener, the keep-awake tone; the old device released
10:30:00.000 sound: follow: 3 device change(s) followed this session, 1 attempt(s) failed
"""
# v3.61 SD361: the follow's time to the sound back; Background Mute follows the device (the user's 17:05 sequence of 2026-11-28 in
# the v3.61 formats): muted behind, the headset off, the sound bar muted at once, in front (one unmute waits for its device),
# the headset back, the move, the retry that unmutes it; in front again every session; the close in front
V361SD = V333_END + "10:00:00.010 " + SND_IN_OK + """
10:00:01.100 sound: device: the game plays on "Headphones (G522 Gaming Headset)" (Windows' default when its sound started); a change of Windows' default device is logged (the game's sound follows the device: Sound > Audio Device)
10:00:01.110 sound: background: Mute by the sound session: 1 session(s) of the game on 3 output device(s) ("Headphones (G522 Gaming Headset)" among them); while another window is in front Refined mutes them (every sound at once, the keep-awake tone included) and in front again unmutes them on every output device (every muted session of the game: [Sound] FrontUnmuteAll=1)
10:05:54.159 sound: focus: another window is in front (the game was in front 6.1 s): Background Mute: Refined mutes the game's sound session (every sound at once); keep-awake muted with it
10:05:54.182 sound: background: muted 2 sound session(s) of the game (3 output device(s); 31 ms; 0 already muted, left alone)
10:05:56.523 sound: device: the game's sound device "Headphones (G522 Gaming Headset)" is unplugged: the game's sound moves to the next device in a moment (the follow: your Audio Device, else Windows' default); until then the lost-device guard keeps the game running silent
10:05:57.040 sound: follow: the game's sound is on "Headphones (S6520)" now (Windows' default; the device was gone; Windows' default) after 15 ms (the device opened in 380 ms off the game thread): 2 buffer(s) copied, 0 filled again from their place, 0 silent stand-in(s), 6 idle slot(s) cleared, 2 playing again, 0 reverb(s); the listener, the keep-awake tone; the old device released; the sound back 532 ms after Windows' device notification
10:05:57.300 sound: background: muted 1 more sound session(s) of the game (2 output device(s); 16 ms; 2 already muted, left alone)
10:06:00.671 sound: focus: the game is in front again after 6.5 s behind other windows: its sounds play
10:06:00.677 sound: background: unmuted 2 sound session(s) of the game (some could not be: their device is not connected; again after the next device change, at the exit, else at the next start)
10:06:00.678 sound: background: 1 sound session(s) of the game still to unmute: their output device is not connected (hr 88890004): unmuted when it is back (after the next device change), at the exit, else at the next start
10:06:08.796 sound: audio device: 3 output device(s): "G522 Headset" = Headphones (G522 Gaming Headset) (Windows' default); "S6520" = Headphones (S6520); "2 XZ320QU S3" = 2 - XZ320QU S3 (2- AMD High Definition Audio Device)
10:06:09.410 sound: follow: the game's sound is on "Headphones (G522 Gaming Headset)" now (Windows' default; Windows' default changed) after 47 ms (the device opened in 610 ms off the game thread): 1 buffer(s) copied, 0 filled again from their place, 0 silent stand-in(s), 3 idle slot(s) cleared, 1 playing again, 0 reverb(s); the listener, the keep-awake tone; the old device released; the sound back 641 ms after Windows' device notification
10:06:09.420 sound: background: 1 sound session(s) of the game that SH4 Refined had muted unmuted after a device change (an earlier unmute could not reach them: their device was not connected); 0 still to do
10:07:00.000 sound: audio device: "Default" -> "Headphones (S6520)" {12345678-9ABC-4DEF-8123-456789ABCDEF} (Options): the sound moves there in a moment
10:07:00.290 sound: follow: the game's sound is on "Headphones (S6520)" now (your Audio Device; your Audio Device) after 31 ms (the device opened in 12 ms on the game thread): 4 buffer(s) copied, 0 filled again from their place, 0 silent stand-in(s), 4 idle slot(s) cleared, 4 playing again, 0 reverb(s); the listener, the keep-awake tone; the old device released; the sound back 290 ms after your pick
10:08:00.000 sound: focus: another window is in front (the game was in front 50.6 s): Background Mute: Refined mutes the game's sound session (every sound at once); keep-awake muted with it
10:08:00.020 sound: background: muted 1 sound session(s) of the game (3 output device(s); 15 ms; 1 already muted, left alone)
10:08:05.000 sound: focus: the game is in front again after 5.0 s behind other windows: its sounds play
10:08:05.010 sound: background: unmuted 1 sound session(s) of the game
10:08:05.020 sound: background: in front again: 1 more sound session(s) of the game unmuted on 3 output device(s) (0 SH4 Refined's own whose unmute had failed, 1 other(s): every muted session of the game, [Sound] FrontUnmuteAll=1)
10:20:00.000 ANOMALY: sound: follow: opening "Headphones (S6520)" has not returned after 8 s: let go (the thread releases it if it ever returns); the game's sound stays where it was
10:30:00.000 sound: follow: 3 device change(s) followed this session, 0 attempt(s) failed; the sound back 641 ms at the longest
10:30:00.010 sound: background: the window closes: the sound sessions of the game still to unmute tried once more (done; 0 left for the next start)
"""
V359FW = V333_END + """10:00:01.000 session: fault watch in: each fault's code, address and module (3 Direct3D / driver image(s) known); two Direct3D faults within a second stop Refined's own Direct3D work for the session
10:00:05.000 fault watch: C0000005 access violation (read of 00000000) at d3d9.dll+0002F0A1 (1012F0A1), the game thread, 3 ms ago: inside Direct3D or the graphics driver; Refined's warm-up guard caught it
10:00:05.000 warm-up: faulted (code C0000005, C0000005 at d3d9.dll+0002F0A1)
10:00:05.020 fault watch: C0000005 access violation (write of 0000000C) at winmm.dll+0001A2B4 (6E01A2B4), the game thread, 2 ms ago: inside SH4 Refined; Refined's shadows composite guard caught it
10:00:05.020 shadows: off for this session: a fault (hr 80004005, inside the composite hook: C0000005 at winmm.dll+0001A2B4): the game's own shadow edge from now on
10:00:05.021 ANOMALY: direct3d: two faults within a second inside Direct3D / the graphics driver or Refined's Direct3D work (the last C0000005 at winmm.dll+0001A2B4): Refined's own Direct3D work is off for this session (the warm-up, Shadow Edge, Depth of Field, the post effects, Echo Doubles, After Shock, Death Presence, Fade In, the model glow); the game draws on
10:00:06.000 fault watch: C0000005 access violation (read of 0000000C) at d3d9.dll+0007843A (1007843A), thread 4410, 12 ms ago: inside Direct3D or the graphics driver
10:10:00.000 session: faults seen 3 (inside SH4 Refined 1, the game 0, Direct3D / the driver 2, other 0, none 0; 0 not read): d3d9.dll 2, winmm.dll 1; Refined's Direct3D work stopped
"""
# v3.53 OL2: the Options look: the install line, the glyph lines (a page logged twice, the larger kept), a key on a grey
# v3.54 OL34: the Options layout's lines (install, a row left out, two openings)
V354LY = ("10:00:00.030 options layout: R3 + R4 (OL34): the cycle Display, Controls, Interface, Sound, Effects, Gameplay; 19 "
          "pages (folders: Subtitles, Menus, Film Grain, Shadows, Player, Camera, Room 302, Combat, Enemies, Items, Powers, "
          "Randomizer, Steering); 112 rows placed, 15 folder rows, 1 left out: Monitor (not built this session); 75 of 128 texts\n"
          "10:00:00.025 [v] options layout: page 0 (Display): no Monitor row: not built this session\n"
          "10:01:00.000 [v] options layout: open: the cycle Display, Controls, Interface, Sound, Effects, Gameplay; pages: 0 Display 10\n"
          "10:05:00.000 [v] options layout: open: the cycle Display, Controls, Interface, Sound, Effects, Gameplay; pages: 0 Display 10, "
          "1 Controls 10, 21 Camera > Steering 7 (from 11 row 7)\n")
# v3.55 OL56: R5's install line (stock moves on / off), the 0x525672 lines
V355LY = ("10:00:00.029 options layout: the volume bars by record (0x525672, 6 bytes: a call to the stub; BGM / SE Volume's inputs "
          "0x524C00 / 0x524CD0): Music Volume and Effects Volume have the plan's names\n"
          "10:00:00.030 options layout: R5 + R6 (OL56), stock moves on: the cycle Display, Controls, Interface, Sound, Effects, Gameplay; "
          "19 pages (folders: Subtitles, Pause Menu, Film Grain, Shadows, Player, Camera, Room 302, Combat, Enemies, Items, Powers, "
          "Randomizer, Steering); 112 rows placed, 16 folder rows, 0 left out; 80 of 192 texts\n"
          "10:01:00.000 [v] options layout: open: the cycle Display, Controls, Interface, Sound, Effects, Gameplay; pages: 0 Display 9, "
          "7 Interface > Pause Menu 8 (from 2 row 8)\n")
V355LY_OFF = ("10:00:00.030 options layout: R5 + R6 (OL56), stock moves off ([Options] StockMoves=0: v3.54's places): the cycle Display, "
              "Controls, Interface, Sound, Effects, Gameplay; 19 pages (folders: Subtitles, Menus, Film Grain, Shadows, Player, Camera, "
              "Room 302, Combat, Enemies, Items, Powers, Randomizer, Steering); 112 rows placed, 15 folder rows, 0 left out; 75 of 192 texts\n")
V355LY_BYTES = ("10:00:00.029 options layout: 0x525672 is E9 11 22 33 44 90, not the stock 8B 41 14 83 F8 25 (another mod?): the volume "
                "bars stay by label id; Music / Effects Volume keep the names BGM / SE Volume\n"
                "10:00:00.030 options layout: R5 + R6 (OL56), stock moves on: the cycle Display, Controls, Interface, Sound, Effects, "
                "Gameplay; 19 pages (folders: Subtitles, Pause Menu, Film Grain, Shadows, Player, Camera, Room 302, Combat, Enemies, Items, "
                "Powers, Randomizer, Steering); 112 rows placed, 16 folder rows, 0 left out; 78 of 192 texts\n")
V355LY_FAIL = ("10:00:00.029 ANOMALY: options: layout: writing 0x525672 failed (the stock bytes are back): rolled back; Music / Effects "
               "Volume keep the names BGM / SE Volume\n" + V355LY_BYTES.split(chr(10))[1] + chr(10))
# row, one page over the 800
OL_G = ("[v] options: page %d (%s): about %d menu glyphs (title %d, page strip %d, rows %d, description %d, each twice with its "
        "shadow; the cursor's flash %d); measured %d of the 800 the text queue holds")
V353OL = V333_END + """10:00:00.020 options look: in (the page strip under the title, a blue triangle on folder rows, "Parent > Page" titles; grey while their switch is off: Noise Strength / Type / Colour, DoF Strength, Echo Count, Stereo Width, Shadow Edge / Darkness, the pause camera's settings)
10:00:30.000 [v] options look: page 0: 2 folder row(s) with the triangle, 0 row(s) greyed while their switch is off
10:00:31.000 """ + OL_G % (0, 'Option 1 (Video&Sound)', 420, 22, 53, 120, 30, 20, 401) + """
10:00:35.000 """ + OL_G % (7, 'Others > Screen Effects', 610, 23, 53, 190, 40, 24, 598) + """
10:00:36.000 [v] options look: Noise Strength is grey (Needs Film Grain on.): the key did nothing
10:00:37.000 [v] options look: Noise Strength is grey (Needs Film Grain on.): the key did nothing
10:01:35.000 """ + OL_G % (7, 'Others > Screen Effects', 640, 23, 53, 205, 40, 24, 612) + """
10:01:40.000 """ + OL_G % (11, 'Gameplay > Special', 820, 20, 53, 300, 40, 26, 800) + """
10:01:40.000 ANOMALY: options: page 11 (Gameplay > Special): 820 menu glyphs (measured 800): over the 800 the text queue holds, its last rows or description may not draw
"""
# v3.51 MU351: PauseSound=0 (v3.50's sound): quiet music is no fault; and a load list opened from play (Seamless=0)
V351MU0 = V333_END + """10:00:00.010 extra menu: sound in the Storage Chest / Save Game / Load Game: plays quietly as in v3.50 ([ExtraMenu] PauseSound=0)
10:00:05.000 """ + MU_S + """load list: opened from the pause: pause mode 2, master 0.20, fade 0: the level music PLAYS quietly (PauseSound=0: v3.50)
10:00:09.000 """ + MU_S + """load list: closed, back in the pause: pause mode 0, master 0.00, fade 4: the level music stays paused (PauseSound=0: v3.50)
10:00:15.000 """ + MU_S + """load list: opened from play: pause mode 2, master 0.84, fade 2: the level music PLAYS quietly
10:00:19.000 """ + MU_S + """load list: closed, back to play: pause mode -1, master 0.20, fade 1: the level music comes back
"""

# v3.52 QL352: Quick Load's paths (extramenu.inc ql_go / QlSoundTick, quicksave.inc QsLoad): the install line, two quick
# loads inside the pause (one handed to a cut-scene), one by the key, one v3.51 fallback (a message was up), a refusal at
# black, a late black with the music not paused (+ its ANOMALY line), a room never seen running
QL_IN = 'quick load: slot 1 (sequence 25), stage 2 room 4, game time 40974; path: the Extra Menu inside the pause (black in '
V352QL = V333_END + """10:00:00.010 extra menu: Quick Load runs inside the pause (the world frozen and the level music paused until the loaded room starts) ([ExtraMenu] QuickLoadInPause=1)
10:00:05.000 """ + QL_IN + """16 frames; pause mode 2, master 0.00, fade 0: the level music stays paused)
10:00:06.800 quick load: the loaded room runs after 1800 ms (stage 2 room 4): the level music fades in (0x56E960(-1) from pause mode 2)
10:00:20.000 quick load: slot 2 (sequence 26), stage 3 room 1, game time 50000; path: the Quick Load key in play
10:00:30.000 quick load: slot 2 (sequence 26), stage 3 room 1, game time 50000; path: the Extra Menu after the pause closed (v3.51: a message was up)
10:00:40.000 quick load: refused at black: every catalog entry is clear data; back in the pause (path: the Extra Menu inside the pause)
10:00:50.000 """ + QL_IN + """16 frames; pause mode 2, master 0.00, fade 0: the level music stays paused)
10:00:52.400 quick load: the loaded room opened a menu or a cut-scene first (sub-mode 0, pending 0, phase 1) after 2400 ms: its own end gives the level music back
"""
V352QL2 = V333_END + """10:00:00.010 extra menu: Quick Load closes the pause first (v3.51) ([ExtraMenu] QuickLoadInPause=1: 0055A160 is not stock)
10:00:05.000 """ + QL_IN + """90 frames, NOT black: loaded anyway; pause mode 2, master 0.20, fade 0: the level music PLAYS quietly)
10:00:05.001 ANOMALY: extra menu: Quick Load: the level music is not paused at black (pause mode 2, master 0.20, fade 0)
10:00:35.000 quick load: the loaded room runs after 30000 ms (stage 2 room 4): the level music fades in (0x56E960(-1) from pause mode 2): NOT seen running
10:00:35.001 ANOMALY: extra menu: Quick Load: no loaded room seen running within 30000 ms: the sound given back anyway (start mode 1, next stage 2 room 4, fade target 128)
"""


# v3.51 PT351: the tar portal and the hold (fadein.inc): the new install line, tar starts (the game's draw on a wall,
# Refined's in the air for a placeholder), a placeholder turned real, the first tar portal drawn, two let-go lines, a portal
# nobody came out of, a room line with the portal part
FI_INSTALL351 = ("fade in: in (no code patch: the model draw 0052AEB5 and shadow 0052AF95 hooks; the game's see-through enemy draw "
                 "0045C880; the portal from the scene pass 004EFBFD; the tar portal %s); [Gameplay] FadeIn Fade + Portal, "
                 "FadeInSeconds 0.80, FadeInPortalDraw %s, FadeInHold %s; never bosses, Wall Men, Walter, event or cut-scene "
                 "figures; a fading enemy acts as usual; a held ghost cannot grab")
FI_TAR_OK = ("after the game's pass 2 (its step list 0062BC98): the game's own wall-portal draw 004868B0 / 00486E80 (textures "
             "F000F020 / F001F020), else Refined's; strands: the ghost's own 00478440 / 00482CF0, else Refined's; the hold from "
             "the tick 004EF982 (0045CF20 and the action latch)")
V351PT = V333_END + """10:00:00.300 """ + FI_INSTALL351 % (FI_TAR_OK, 'Auto', '1') + """
10:00:09.000 [v] fade in: follower FFFF0007 (type 0B) fades in over 0.80 s from a tar portal (the game's own draw, on a wall 85 u behind; held 2.50 s, 40 % for 1.50 s) at 10 0 -200 (room 2:2, 4.1 s into the visit)
10:00:09.020 fade in: a tar portal drawn (the game's own draw, viewport 3D 2560x1440, after the game's pass 2 004EF900)
10:00:10.000 [v] fade in: follower 1E001C06 (type 0B) fades in over 0.80 s from a tar portal (Refined's draw, in the air 70 u behind; held 2.50 s, the arrival's placeholder) at 40 0 -210 (room 2:2, 5.1 s into the visit)
10:00:10.400 [v] fade in: 1E001C06 (type 0B) is real now, 0.40 s after its tar portal opened: its hold goes on
10:00:11.500 [v] fade in: FFFF0007 (type 0B) let go by its tar portal (the game's own draw) after 2.50 s (held to the end): strands: the ghost's own 32; moved 41 of 96 u; no attack for 2.50 s; portal draw 0.052 ms a frame (max 0.140, 150 frames)
10:00:11.600 [v] fade in: 1E001C06 (type 0B) let go by its tar portal (Refined's draw) after 1.20 s (it is gone): strands: Refined's 12; moved 10 of 25 u; no attack for 1.20 s; portal draw 0.080 ms a frame (max 0.200, 72 frames)
10:00:12.000 [v] fade in: follower 1E001C09 (type 0B) fades in over 0.80 s from a tar portal (Refined's draw, on a wall 120 u behind; held 2.50 s, the arrival's placeholder) at 30 0 -190 (room 2:2, 7.1 s into the visit)
10:00:16.100 [v] fade in: 1E001C09 (type 0B): its tar portal closed after 4.1 s: it never came out (still the arrival's placeholder)
10:00:20.000 fade in: room 2:2: 4 fade(s) (room load 2, follower 2, wanderer 0, copy 0, revive 0, ghost 0, monster 0), 3 portal(s) (the game's own draw 1, Refined's 2, vortex 0; 2 held; portal draw 0.061 ms a frame, max 0.200); 1 not faded (stage 0, cut-scene 0, type 0, boss 0, event 0, dead 0, own draw 0, own portal 1, own fade 0)
"""
# v3.51 PT351: an unknown FadeInPortalDraw, a changed bone trail, a fault in the game's own draw (not Fade In's fault)
V351PT2 = V333_END + """10:00:00.290 fade in: [Gameplay] FadeInPortalDraw "Splash" is not Auto / Refined / Vortex: Auto (the default)
10:00:00.295 fade in: 00478440 (the bone trail's start) is not the stock code (another mod?): the tar portal does without it
10:00:00.300 """ + FI_INSTALL351 % ("after the game's pass 2 (its step list 0062BC98): the game's own wall-portal draw 004868B0 / 00486E80 "
                                   "(textures F000F020 / F001F020), else Refined's; strands: Refined's (the bone trail is not stock); the "
                                   "hold from the tick 004EF982 (0045CF20 and the action latch)", 'Auto', '1') + """
10:01:00.000 fade in: a fault in the game's own portal draw (code C0000005 at 0045E9A1): Refined's own tar portal from now on
10:01:00.001 ANOMALY: fade in: a fault in the game's own portal draw (code C0000005 at 0045E9A1): Refined's own from now on
"""
# v3.51 PT351: FadeInPortalDraw=Vortex (v3.50's look, no hold)
V351PT3 = V333_END + """10:00:00.300 """ + FI_INSTALL351 % ("NOT available (FadeInPortalDraw=Vortex): v3.50's blood vortex", 'Vortex', '1') + """
10:00:09.000 [v] fade in: follower FFFF0007 (type 0B) fades in over 0.80 s from a blood portal at 10 0 -200 (room 2:2, 4.1 s into the visit)
10:00:09.020 fade in: a blood portal drawn (viewport 3D 2560x1440, the exact depth of 012E3ED0)
10:00:20.000 fade in: room 2:2: 1 fade(s) (room load 0, follower 1, wanderer 0, copy 0, revive 0, ghost 0, monster 0), 1 portal(s) (the game's own draw 0, Refined's 0, vortex 1; 0 held; portal draw 0.000 ms a frame, max 0.000); 0 not faded (stage 0, cut-scene 0, type 0, boss 0, event 0, dead 0, own draw 0, own portal 0, own fade 0)
"""


# v3.58 FI358: the bigger, stickier portal: the start line's three new keys and its v3.58 part, two close lines (a victim on
# a wall with the ghost's own strands and Refined's beside them; Jasper in the air on his box), a bad FadeInStrandSeconds
FI_INSTALL358 = ("fade in: in (no code patch: the model draw 0052AEB5 and shadow 0052AF95 hooks; the game's see-through enemy draw "
                 "0045C880; the portal from the scene pass 004EFBFD; the tar portal %s); [Gameplay] FadeIn Fade + Portal, "
                 "FadeInSeconds 0.80, FadeInPortalDraw Auto, FadeInHold 1, FadeInStrandSeconds 3.0, FadeInPortalPieces 9, "
                 "FadeInStrands 16; never bosses, Wall Men, Walter, event or cut-scene figures; a fading enemy acts as usual; a held "
                 "ghost cannot grab; v3.58: the tar portal 1.24 x the arriving body's height (the first portal and up to 9 more of "
                 "the same around it, thinned by the effect budget), its strands on the body 3.0 s after it is in, the portal open "
                 "as long")
V358FI = V333_END + """10:00:00.290 fade in: [Gameplay] FadeInStrandSeconds "long" is not 0 .. 6: 3.0 (the default)
10:00:00.300 """ + FI_INSTALL358 % FI_TAR_OK + """
10:00:09.000 [v] fade in: follower FFFF0002 (type 0C) fades in over 0.80 s from a tar portal (the game's own draw, on a wall 80 u behind; held 2.50 s, 40 % for 1.50 s) at -453 -200 957 (room 5:4, 29.2 s into the visit)
10:00:09.000 [v] fade in: ghost FFFF0009 (type 0D) fades in over 0.80 s from a tar portal (the game's own draw, in the air 70 u behind; held 2.50 s, 40 % for 1.50 s) at -62 -1000 404 (room 5:4, 29.2 s into the visit)
10:00:09.010 fade in: a tar portal drawn (the game's own draw, viewport 3D 2560x1440, after the game's pass 2 004EF900)
10:00:11.510 [v] fade in: FFFF0002 (type 0C) let go by its tar portal (the game's own draw) after 2.51 s (held to the end): strands: the ghost's own 32; moved 282 of 459 u; no attack for 2.51 s; portal draw 0.316 ms a frame (max 0.452, 301 frames)
10:00:11.510 [v] fade in: FFFF0009 (type 0D) let go by its tar portal (the game's own draw) after 2.51 s (held to the end): strands: Refined's 16; moved 125 of 253 u; no attack for 2.51 s; portal draw 0.316 ms a frame (max 0.452, 301 frames)
10:00:14.410 [v] fade in: FFFF0002 (type 0C): its tar portal closed at 5.4 s: 13 piece(s) (grids 10 of 10, blot sets 3, drips 31), 282 x 418 u for a body 337 u tall (1.24 x, its bones); strands: the ghost's own 32, Refined's 8 (its bones), held 3.0 s after it was in (to 3.8 s; 7 snapped, 1 stretched loose); portal draw 0.300 ms a frame (max 0.410, 648 frames)
10:00:14.420 [v] fade in: FFFF0009 (type 0D): its tar portal closed at 5.4 s: 12 piece(s) (grids 10 of 10, blot sets 2, drips 20), 280 x 418 u for a body 340 u tall (1.23 x, its type's box); strands: the ghost's own 0, Refined's 16 (its box), held 3.0 s after it was in (to 3.8 s; 16 snapped, 0 stretched loose); portal draw 0.280 ms a frame (max 0.390, 648 frames)
10:00:30.000 fade in: room 5:4: 2 fade(s) (room load 0, follower 1, wanderer 0, copy 0, revive 0, ghost 1, monster 0), 2 portal(s) (the game's own draw 2, Refined's 0, vortex 0; 2 held; portal draw 0.316 ms a frame, max 0.452); 0 not faded (stage 0, cut-scene 0, type 0, boss 0, event 0, dead 0, own draw 0, own portal 0, own fade 0)
"""

# v3.59 FI359: the start line's v3.59 part, three arrive lines (the Subway restroom victim lifted after its wall exit, a
# story ghost on the floor under a low ceiling, one with no floor), a wait at its cap, Spirit Vision's two looks
FI_INSTALL359 = FI_INSTALL358 + ("; v3.59: on the floor (the floor ray 00459490, a ceiling by 00561CD0); a victim coming out of a "
                                 "wall by itself unseen until it is out (at most 3.0 s), lifted to its own height; "
                                 "FadeInSpiritLook 1 (Spirit Vision: spirit-blue tar)")
V359FI = V333_END + """10:00:00.300 """ + FI_INSTALL359 % FI_TAR_OK + """
10:00:09.000 [v] fade in: follower 02020003 (type 0B) fades in over 0.80 s from a tar portal (the game's own draw, in the air 70 u behind; held 2.50 s, 40 % for 1.50 s) at -142 -119 -472 (room 2:3, 2.7 s into the visit)
10:00:09.020 [v] fade in: 02020003 (type 0B) arrives: its tar portal on the floor (foot 6 u above it, raised 47 u, full size: 100 %); it came out 119 u above the floor (its own height 180 u): lifted 61 u; AI state 2 step 1, animation 3; unseen 1.25 s before (it came out of a wall by itself)
10:00:10.000 [v] fade in: FFFF0002 (type 0C) arrives: its tar portal on the floor (foot 12 u above it, raised 0 u, a low ceiling: 60 %); AI state 1 step 2, animation 3
10:00:11.000 [v] fade in: FFFF0009 (type 0D) arrives: its tar portal: no floor found under it (as laid out); AI state 1 step 0, animation 3
10:00:12.000 [v] fade in: 02050002 (type 0B) still comes out of a wall by itself after 3.0 s: it fades in where it is
10:00:13.000 fade in: Spirit Vision: Reveal Method's tar portal (its pieces, drips and strands) drawn as spirit-blue tar in its pass (FadeInSpiritLook 1)
10:00:13.100 fade in: Spirit Vision: the game's own wall portal drawn as spirit-blue tar in its pass (FadeInSpiritLook 1)
"""

# v3.60 FI360: the start line's v3.60 part, two legs lines (the user's restroom victim lifted 66 u; a copy not lifted), the
# game's portal textures gone at a Quick Load, Spirit Vision's gate
FI_INSTALL360 = FI_INSTALL359.replace("FadeInSpiritLook 1 (Spirit Vision: spirit-blue tar)", "FadeInSpiritLook 1 (Spirit Vision: a "
                                      "spirit gate)") + ("; v3.60: Spirit Vision a gate into the spirit world (a void, a swirl, "
                                                         "falling rings, a lip, wisps, embers, spirit threads); the arriving legs "
                                                         "settle 0.6 s (moved with the lift); the game's portal textures checked "
                                                         "each frame")
V360FI = V333_END + """10:00:00.300 """ + FI_INSTALL360 % FI_TAR_OK + """
10:00:09.000 [v] fade in: follower 02020001 (type 0B) fades in over 0.80 s from a tar portal (the game's own draw, in the air 70 u behind; held 2.50 s, 40 % for 1.50 s) at -156 -132 -451 (room 2:3, 2.6 s into the visit)
10:00:09.020 [v] fade in: 02020001 (type 0B) arrives: its tar portal on the floor (foot 6 u above it, raised 35 u, full size: 100 %); it came out 132 u above the floor (its own height 198 u): lifted 66 u; AI state 1 step 2, animation 3
10:00:09.620 [v] fade in: 02020001 (type 0B): its legs settled over 0.6 s (motion cleared in 5 of 36 tick(s); moved 66 u with the lift)
10:00:10.620 [v] fade in: 1E001C09 (type 0B): its legs settled over 0.6 s (motion cleared in 2 of 36 tick(s); moved 0 u with the lift)
10:00:11.000 fade in: Spirit Vision: Reveal Method's tar portal (a gate over the whole portal, its strands as spirit threads) drawn as a spirit gate in its pass (FadeInSpiritLook 1)
10:00:12.010 [v] fade in: the game's portal textures (F001F020 / F000F020) are not resident this frame (a load or a room change): its tar portal is not drawn this frame (1 frame(s) so far)
10:00:12.030 [v] fade in: the game's portal textures (F001F020 / F000F020) are not resident this frame (a load or a room change): its tar portal is not drawn this frame (2 frame(s) so far)
"""


# v3.56 MN356: the value lines, the folder click and the Extra Menu's text
V356MN = ("10:00:00.020 extra menu: text drawn once, with its glyphs' own shadow (no second dark copy under bright parts of the "
          "picture) ([ExtraMenu] StockShadow=0)\n"
          "10:00:00.030 options: value lines: 90 row(s) carry the plan's 277 value lines (277 in the plan); a value whose row code "
          "answers the row's line shows its own line (text ids V56 + 0 .. 15)\n"
          "10:00:05.000 options: folder rows open on a mouse click anywhere on the row (label, triangle, value column; a combo row "
          "on its label) ([Options] FolderClick=1)\n"
          "10:00:06.000 [v] options: value lines: items / Supply Drops: \"Off: kills leave nothing, as the game.\" (its row code "
          "answered the row's line)\n"
          "10:00:07.000 [v] options: value lines: camera / Field of View value 3 \"65\" has no line in the plan (a number or a "
          "range): the row's line stays\n"
          "10:00:08.000 [v] options: a click on page 1 (Controls) row 4 (a folder-kind row, the cursor moved there): its input runs "
          "as for a click on its value column\n"
          "10:00:09.000 [v] options: a click on page 5 row -1 not taken: a page slide is under way (click again)\n")
V356MN_OFF = ("10:00:00.020 extra menu: text drawn with the stock pause's second shadow string (v3.55) ([ExtraMenu] StockShadow=1)\n"
              "10:00:05.000 options: folder rows open on a mouse click only as in v3.55 (Enter) ([Options] FolderClick=0; no Menus43 "
              "mouse hooks: on the cursor row's value column only)\n")


# v3.58 MN358: the Options value box, the by-design randomizer stage line (v3.57's ANOMALY form and v3.58's plain form)
V358MN = ("10:00:00.040 options: value box on: each page's values centred in one box, both arrows at its edges on every row and "
          "for every value, the mouse rects with them (0052570E, 00525802, 0052587C, 00525CE3; the volume bars' arrows 0x5256B6 / "
          "0x5256E2)\n"
          "10:00:05.000 [v] options: value box: page 1 (Controls): 3 value row(s), 9 value(s), the widest 84 px, the widest label "
          "177 px: the arrows at x 344 and 464 on every row (the stock places)\n"
          "10:00:06.000 [v] options: value box: page 3 (Sound): 5 value row(s), 13 value(s), the widest 118 px, the widest label 152 "
          "px: the arrows at x 344 and 482 on every row (the box grown for the widest value)\n"
          "10:00:07.000 [v] options: value box: page 2 (Interface): 7 value row(s), 20 value(s), the widest 300 px, the widest label "
          "138 px: the arrows at x 196 and 500 on every row (the box grown for the widest value); a value is wider than the room "
          "left by the labels: drawn centred, under the arrows\n"
          "10:00:08.000 [v] options: value box: page 3 row 2: a 130 px value is wider than the page's measure: the arrows at x 344 "
          "and 494 from now on\n"
          "10:26:30.334 ANOMALY: randomizer: stage 11: item_model.bin / wp_model.bin are not both in the world's file list: its "
          "pickups are left alone\n"
          "10:34:19.218 randomizer: stage 10: item_model.bin / wp_model.bin are not both in the world's file list: its pickups are "
          "left alone (by design: this stage loads no pickup models)\n"
          "10:34:20.000 randomizer: stage 10: item_model.bin / wp_model.bin are not both in the world's file list: its pickups are "
          "left alone (by design: this stage loads no pickup models)\n")
V358MN_OFF = "10:00:00.040 options: value box off ([Options] ValueBox=0): v3.57's arrows (each row's own place, long values move the column)\n"
V358MN_NOT = "10:00:00.040 options: value box NOT on: 00525802 not stock (another mod?): v3.57's arrows\n"
# v3.59 TV359: Thermal Vision (screenfx.inc ThGridInstall / ThRoomNote / TpPlayerShape): the start, three room visits (kept,
# no grid, overwritten), the first kept frame, the player's shape at the start and after Playable Eileen's switch
V359TV = """10:00:00.040 screen effects: Thermal Vision: walls hide heat (the light grid 004EFBDC draws with the game's no-depth-write byte 0137F978 while Thermal Vision is on; hidden [ScreenEffects] ThermalTrueDepth=0 turns it off)
10:00:05.000 screen effects: Thermal Vision: first frame with the scene's depth kept under the light grid (stage 2 room 4): walls, doors and furniture hide the heat bodies and the footprints
10:00:06.000 screen effects: Thermal Vision: the player's footprints are Eileen's heels (her / his hip bones 24.1 u apart; model 0A1B2C3D)
10:01:00.000 screen effects: Thermal Vision: stage 2 room 4 left: 3600 heat frame(s); the light grid drew in 3600, keeping the depth in 3600 (walls hid the heat); footprints depth-tested in 3600
10:02:00.000 screen effects: Thermal Vision: stage 5 room 4 left: 1200 heat frame(s); the light grid drew in 0, keeping the depth in 0 (no light grid: the scene's own depth); footprints depth-tested in 1190
10:02:30.000 screen effects: Thermal Vision: the player's footprints are Henry's boots (her / his hip bones 36.0 u apart; model 0A1B9999)
10:03:00.000 screen effects: Thermal Vision: stage 3 room 1 left: 900 heat frame(s); the light grid drew in 900, keeping the depth in 0 (HEAT SEEN THROUGH WALLS); footprints depth-tested in 0
"""
V359TV_OFF = "10:00:00.040 screen effects: Thermal Vision: the light grid's call 004EFBDC is not stock (another mod?): heat may show through walls in rooms with lights\n"
# v3.60 TS360 (screenfx.inc ThGridInstall / TpGaitNote / ThColdArm / SvCountRoom, spiritfire.inc SvBodiesAnchor): the start,
# three types' print rules (bones, the stride rule, a fallback), the Bodies' cold parts and fire, two Spirit Vision rooms
V360TS = """10:00:00.040 screen effects: Thermal Vision: the heat redraw keeps each body's drawn pose (no second skeleton build: Playable Eileen's springs and hair step once, the blink kept); the Conjoined Bodies' ropes, hooks and rings faintly warm; footprints last 12 s (a ring of 256), each monster's of what it walks on (v3.60)
10:01:00.000 screen effects: Thermal Vision: type 07's footprints are bare feet from its bones (2 limb(s) that touch the floor; a print when one comes down)
10:01:30.000 screen effects: Thermal Vision: type 09's footprints are a belly smear by the stride rule (a print every 30 u: it has no feet: it crawls / rolls)
10:02:00.000 screen effects: Thermal Vision: type 0A's footprints are paws from its bones (4 limb(s) that touch the floor; a print when one comes down)
10:02:09.000 screen effects: Thermal Vision: type 0A's footprints are paws by the stride rule (a print every 28 u: it walked with no limb coming down)
10:05:00.000 screen effects: Thermal Vision: the Conjoined Bodies (model 0A1B2C3D, file 0B000000): 11 of 103 parts are its ropes, hooks and rings (texture slot 0, every v below 0.40): drawn faintly warm (heat x 0.30 at 35 %), the flesh hot
10:05:00.100 screen effects: Thermal Vision: the Conjoined Bodies' metal drawn faintly warm (11 cold draw call(s) in the first frame, 1 frame(s) in)
10:06:00.000 screen effects: Spirit Vision: the hanging Conjoined Bodies' soul fire on bone 10 (1342 u from its node, where v3.28 put it; 57 bones)
10:07:00.000 screen effects: Spirit Vision: stage 5 room 5 left: 4200 frame(s); at most 3 ghost(s) glowing, 12 haunting aura(s), 1 portal(s), 0 candle(s), 4 soul flame(s); 6 count line(s) written, 37 held back
10:08:00.000 screen effects: Spirit Vision: stage 9 room 2 left: 900 frame(s); at most 0 ghost(s) glowing, 0 haunting aura(s), 0 portal(s), 0 candle(s), 3 soul flame(s); 2 count line(s) written, 0 held back
"""
# v3.61 TS361: the prints as the body part, anchored; the limb rule's facts in the stride line; the pause's closing frame
V361TS = """10:00:00.041 screen effects: Thermal Vision: footprints drawn as the body part that made them (a heel, sole and toes, a shoe's sole and heel, a paw's pads and claws, a hand's palm and fingers; hot in the middle, the rim cooling first); a stride print lies under the foot or hand that is down (v3.61)
10:00:05.000 screen effects: Thermal Vision: the footprint atlas made (256x512, 4 mip levels, 8 shapes x 4 fade levels; 3.4 ms; device 0ABC1234): each print the body part that made it (v3.61)
10:00:05.100 screen effects: Thermal Vision: the player's footprints lie under the foot that is down at each step (ankle bones 4 / 7; v3.61)
10:00:09.000 screen effects: Thermal Vision: type 07's footprints are bare feet by the stride rule (a print every 40 u: it walked with no limb coming down; each under the limb that is down then; its limbs: 412 frame(s) read, 0 far from the body, their tips -3.1 .. 2.4 u above its root, lifted 0 time(s): a print needs a lift of 7 and back within 3)
10:00:20.000 screen effects: the pause closed in this frame (its frozen picture drawn, then dropped): the filter is not drawn over it a second time (1 such frame(s) so far; v3.61: the heat stays on the bodies)
10:00:40.000 screen effects: the pause closed in this frame (its frozen picture drawn, then dropped): the filter is not drawn over it a second time (2 such frame(s) so far; v3.61: the heat stays on the bodies)
"""
V361TS_OFF = ("10:00:00.041 screen effects: Thermal Vision: footprints as v3.60's shapes ([ScreenEffects] ThermalPrintShapes=0); stride prints on "
              "a line beside the walker ([ScreenEffects] ThermalPrintAnchor=0) (v3.61)\n"
              "10:00:05.000 screen effects: Thermal Vision: the footprint atlas could not be made (try 1 of 3): the v3.60 prints are drawn\n")
# v3.62 TS362: prints behind see-through models (the start, two rooms), the play clock (two holds), the ring cleared twice
V362TS = """10:00:00.042 screen effects: Thermal Vision: see-through models show the footprints behind them (a fence, a railing, glass: collision alone no longer hides a print; the scene's depth does, so solid walls still hide them); the footprints' fade runs only in play (it stands in the pause, the menus, the examine text and loads) (v3.62)
10:01:00.000 screen effects: Thermal Vision: stage 5 room 6: 7 footprint(s) behind collision drawn through a see-through model (no drawn surface in front; solid walls still hide them; 7 print-frame(s) so far; v3.62)
10:01:30.000 screen effects: Thermal Vision: the footprints' clock stood for 22.4 s (phase 2: the pause, a menu or the examine text): 31 footprint(s) fade on from where they were (v3.62)
10:02:00.000 screen effects: Thermal Vision: stage 5 room E: 2 footprint(s) behind collision drawn through a see-through model (no drawn surface in front; solid walls still hide them; 1840 print-frame(s) so far; v3.62)
10:02:30.000 screen effects: Thermal Vision: the footprints' clock stood for 3.0 s (phase 2: the pause, a menu or the examine text): 12 footprint(s) fade on from where they were (v3.62)
10:03:00.000 screen effects: Thermal Vision: 12 fading footprint(s) cleared: a save is being loaded (v3.62)
10:04:00.000 screen effects: Thermal Vision: 5 fading footprint(s) cleared: another stage (v3.62)
"""
V362TS_OFF = ("10:00:00.042 screen effects: Thermal Vision: see-through models hide the footprints as walls ([ScreenEffects] "
              "ThermalPrintSeeThrough=0, v3.61); the footprints' fade runs on the real clock, the pause included ([ScreenEffects] "
              "ThermalPrintPause=0, v3.61) (v3.62)\n")
V360TS_OFF = ("10:00:00.040 screen effects: Thermal Vision: the heat redraw builds the skeleton again ([ScreenEffects] ThermalPoseKeep=0: v3.59); "
              "the Conjoined Bodies' ropes, hooks and rings as hot as its flesh ([ScreenEffects] ThermalBossMetal=0: v3.59); footprints last 12 s "
              "(a ring of 256), each monster's of what it walks on (v3.60)\n"
              "10:05:00.000 screen effects: Thermal Vision: the Conjoined Bodies (model 0A1B2C3D, file 0B000000): 0 of 103 parts are its ropes, "
              "hooks and rings (texture slot 0, every v below 0.40): drawn faintly warm (heat x 0.30 at 35 %), the flesh hot\n"
              "10:05:04.000 screen effects: Thermal Vision: the Conjoined Bodies' metal NOT matched in 120 frames (no draw call's part was a "
              "cold one): it stays as hot as the flesh\n")
# v3.60 FQ360: the filter rules and Item Shine's see-through marks (screenfx.inc, preview.inc, items.inc): the start lines, a
# Game Over and the ending's results, the first marks, two rooms seen through, a failed draw
V360FQ = """10:00:00.040 screen effects: the end of a session (the Game Over screen, the ending's results and its save; game state 6 / 2 / 2): no Filter (it returns with play or the title menu)
10:00:00.041 screen effects: the special filters' floor on: Night Vision, Night Mono, Thermal Vision and Spirit Vision use High; the other filters keep the value (Filter Strength Low)
10:00:00.042 items: see-through models let the shine through (an item behind collision alone, no drawn surface in front: tested against the scene's depth before the light grid, through Depth of Field's frame hook 0x4EFBCA)
10:01:00.000 items: first see-through marks (stage 2 room 1): 3 item(s) whose collision ray is blocked are tested against the scene's own depth before the light grid (0x4EFBCA)
10:01:00.010 items: stage 2 room 1: 2 item(s) whose collision ray is blocked show through a see-through model (no drawn surface in front of them; [Items] ShineSeeThrough=0 hides them as v3.59)
10:02:00.000 items: stage 2 room 3: 1 item(s) whose collision ray is blocked show through a see-through model (no drawn surface in front of them; [Items] ShineSeeThrough=0 hides them as v3.59)
10:03:00.000 items: the see-through marks could not be drawn (1 of 3)
10:04:00.000 screen effects: the Game Over screen (game state 6 / 2 / 2, step 1): no Filter until play or the title menu
10:05:00.000 screen effects: the ending's results (game state 6 / 2 / 2, step 2): no Filter until play or the title menu
"""
V360FQ_OFF = """10:00:00.040 screen effects: the end of a session (the Game Over screen, the ending's results and its save; game state 6 / 2 / 2): the Filter draws there ([ScreenEffects] GameOverFilter=1, v3.59)
10:00:00.041 screen effects: the special filters' floor off: Low / Medium for every filter ([ScreenEffects] FilterStrengthFloor=0, v3.59) (Filter Strength Medium)
10:00:00.042 items: see-through models hide it as walls ([Items] ShineSeeThrough=0, v3.59)
10:04:00.000 screen effects: the Game Over screen (game state 6 / 2 / 2, step 1): the Filter still draws ([ScreenEffects] GameOverFilter=1)
"""
# v3.62 SK362: the Spirit Vision key (spiritkey.inc)
V362SK = """10:00:00.060 spirit key: ready; [Gameplay] SpiritKey On, Duration 30, Cooldown 10; the key G, both strafe buttons (MoveLeft + MoveRight, masks 00001000 / 00004000) within 150 ms on; the flash 0.74 s in, 0.74 s out, the drain from Filter Strength's plain copy
10:01:00.000 spirit key: on (1 this session) from Thermal Vision: the flash in (0.74 s, Spirit Vision at its peak, 0.14 s); Duration 30, Cooldown 10
10:01:20.000 spirit key: off (pressed again): the Filter is Thermal Vision again; the cooldown starts
10:01:22.000 [v] spirit key: a press while cooling down (8.1 s left; 1 refused this session)
10:01:31.000 [v] spirit key: the cooldown is over: ready
10:02:00.000 spirit key: on (2 this session) from None: the flash in (0.74 s, Spirit Vision at its peak, 0.14 s); Duration 30, Cooldown 10
10:02:31.000 spirit key: off (Duration ran out): the Filter is None again; the cooldown starts
10:03:00.000 [v] spirit key: a press in a pause or a menu: nothing (only in play)
10:04:00.000 spirit key: on (3 this session) from None: the flash in (0.74 s, Spirit Vision at its peak, 0.14 s); Duration 30, Cooldown 10
10:04:05.000 spirit key: off (at once, no flash: a cut-scene): the Filter is None again; the cooldown starts
10:05:00.000 spirit key: [Gameplay] SpiritDuration 60 (was 30; Options)
"""
V362SK_BAD = """10:00:00.040 spirit key: 00554230 is not the game's code (another mod?): the key does nothing
10:00:00.060 spirit key: OFF (a read site is not the game's code); [Gameplay] SpiritKey On, Duration 30, Cooldown 10; the key G (taken: not used), both strafe buttons (MoveLeft + MoveRight, masks 00001000 / 00004000) within 150 ms off ([Gameplay] SpiritKeyPad=0); the flash 0.74 s in, 0.74 s out, the drain from Filter Strength's plain copy
"""
# v3.61 WS361: widescreen cut-scenes and Room 302's wide look-out (widescreen.inc)
V361WS = """10:00:00.050 widescreen: cut-scenes: Vanilla Frame ([Window] CutsceneView=Vanilla): at a shape wider than 4:3 a story cut-scene shows the picture vanilla shows between its black bars (the 4:3 width, the bars' rows cropped), as large as the screen allows (black sides when wider), without the bars; a scene without bars: the whole 4:3 frame, black sides; play keeps its own width and FOV, films and Room 302's views are not changed (004EF867 / 004EF7E7 / 0041D111 / 004EFC65 hooked)
10:00:00.051 widescreen: Room 302's window views: full width; the pan is held so the window frame always covers the screen (16:10 +-0.80, 16:9 +-0.66, 21:9 +-0.22, 32:9 0.00: black beyond the frame; stock +-1; 0054BC13 / 0054BB0B hooked)
10:01:00.000 widescreen: cut-scene (stage 2 room 5): the vanilla picture (bars) at 2560x1440: zoom 1.000, shift +0.051, black sides 0 px; it shows rows 48 .. 384 of the 448 and 100 % of the 4:3 width, no bars
10:01:30.000 [v] widescreen: play: the play camera's width again (2560x1440)
10:02:00.000 widescreen: cut-scene (stage 1 room 2): the vanilla picture (bars) at 2560x1440: zoom 1.000, shift +0.051, black sides 0 px; it shows rows 48 .. 384 of the 448 and 100 % of the 4:3 width, no bars
10:02:10.000 widescreen: cut-scene (stage 1 room 2): the vanilla picture (no bars: the whole 4:3 frame) at 2560x1440: zoom 0.750, shift +0.000, black sides 320 px; it shows rows 0 .. 448 of the 448 and 100 % of the 4:3 width, no bars
10:02:30.000 [v] widescreen: Room 302 window view: the game's view (wide, not cropped)
10:02:31.000 widescreen: Room 302's window view at 2560x1440: full width, the pan held to +-0.66 (stock +-1); black beyond the frame 0 | 0 px
10:03:00.000 widescreen: Cut-scene View Wide + Bars (was Vanilla Frame; Options)
"""
# v3.62 MN362: wide menus (menuwide.inc)
V362MW = """10:00:00.060 menus wide: sides beside full-screen pictures: Ambient (the picture's edge, mirrored and darkened) ([Window] MenuSides=Ambient); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.000 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: ambient sides (left and right), the edge band 41 of 512
10:02:00.000 menus wide: a memo / letter (from 0050A2B7) at 5120x1440: ambient sides (left and right), the edge band 41 of 512
10:02:30.000 menus wide: the map (from 0051B416) at 5120x1440: no ambient sides (mirrored or scaled to nothing): black sides stay
10:03:00.000 menus wide: a memo / letter (from 0050A2B7) at 2560x1440: ambient sides (left and right), the edge band 41 of 512
"""
# v3.63 HW363: the HUD box (hudbox.inc, Interface > HUD Width)
V363HW = """10:00:00.070 hud width: 16:9 ([Window] HudWidth=16:9): the HUD's side pieces (the health gauge and charge, Room 302's eye, the curse rings, Playable Eileen's plus) at the edges of a centred 16:9 box; the item belt, the text and the subtitles stay centred; no exe byte (Menus43's sprite / flush hooks and the HUD call 004EFBFD)
10:01:00.000 hud width: Playable Eileen's health plus and curse ring follow the HUD box (its [HUD] Aspect is Auto; SH4WM_Scale2D answers S / B inside the HUD call)
10:01:00.010 hud width: 5120x1440 (S 2.667): 16:9 box (B 1.333): the health gauge moves -85.3 canvas units (-284 px)
10:02:00.000 hud width: HUD Width Full (was 16:9; Options)
10:02:01.000 hud width: 5120x1440 (S 2.667): Full box (B 2.667): the health gauge moves -426.7 canvas units (-1422 px)
10:03:00.000 hud width: HUD Width 4:3 (was Full; Options) applies now but could not be saved in SH4Refined.ini (error 5)
"""
V363HW_NA = """10:00:00.070 hud width: [Window] HudWidth=Wide is not 4:3, 16:9 or Full: 4:3
10:00:00.071 hud width: not available (Menus43's sprite draw 00565840 is not hooked: the HUD is drawn as the game does); [Window] HudWidth=4:3
"""
V363MW = """10:00:00.060 settings: [Window] MenuSides=Ambient (v3.62's default) is now Black: plain black sides until a picture has its Wide Art (Ambient stays a hidden value)
10:00:00.061 menus wide: sides beside full-screen pictures: Black ([Window] MenuSides=Black); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.000 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: black sides (left and right), the edge band 41 of 512
10:01:30.000 menus wide: the Load Game screen (from 00570584) at 2560x1440: ambient sides (right only), the edge band 41 of 512
"""  # v3.63 WS363: Black by default (v3.62's Ambient moved once); a picture with one strip only (v3.62's fault) is named
V363WA = """10:00:00.060 settings: [Window] MenuSides=Ambient (v3.62's default) is now WideArt: each picture's Wide Art beside it, black where it has none (Ambient stays a hidden value)
10:00:00.061 menus wide: sides beside full-screen pictures: Wide Art (each picture's own wider art from the pack; black where it has none) ([Window] MenuSides=WideArt); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.000 wide art: pack D:\\Games\\SH4\\SH4Refined\\widescreen: 2 picture(s) listed, 1 with their file; drawn as one wider picture, black where a picture has none; 4:3 clip on
10:01:00.010 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: no Wide Art (038ac0584929d18d is not in the pack): black
10:01:00.011 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: black sides (left and right), the edge band 41 of 512
10:01:05.000 wide art: a42d8d319a17db0b (option) ready: 1366x512 (the original 512x512 at column 427) as a 2048x512 texture, 4.0 MB, 31 ms after it was first seen
10:01:05.001 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: Wide Art a42d8d319a17db0b (option, 1366x448), both sides
10:01:09.000 menus wide: Wide Sides Black (was WideArt; Options); cut-scenes stay Black
10:01:10.000 menus wide: Wide Sides WideArt (was Black; Options); cut-scenes stay Black
10:02:00.000 menus wide: the save screen (from 004CCD2A) at 5120x1440: no Wide Art (its file is missing): black
10:03:00.000 wide art: dc61497f877c08b4 (save) not used: its centre is not the original picture (wrong key, or the file was changed): black sides for it this session
"""  # v3.63 WA363: Wide Art: the pack line, a picture with and without art, the row, a refused file (a warning)
V363WF = """10:00:00.061 menus wide: sides beside full-screen pictures: Wide Art (each picture's own wider art from the pack; black where it has none) ([Window] MenuSides=WideArt); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.000 wide art: pack D:\\Games\\SH4\\SH4Refined\\widescreen: 38 picture(s) listed, 38 with their file; drawn as one wider picture, black where a picture has none; 4:3 clip on
10:01:00.010 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: no Wide Art (none of the record's 2 parts is the bound texture; header 0F8D1238): black
10:01:00.020 menus wide: the Load Game screen (from 00570584) at 5120x1440: no Wide Art (part 0 of 1 is 512x512, the header 512x448; header 0FA01018): black
10:01:00.030 menus wide: the save screen (from 004CCD2A) at 5120x1440: no Wide Art (the sprite has no bank record (+0x20 is NULL); header 10A00018): black
"""  # v3.63.1 WF363: the no-art lines name the failed check and the picture's header
V363WA_NOPACK = """10:00:00.061 menus wide: sides beside full-screen pictures: Wide Art (each picture's own wider art from the pack; black where it has none) ([Window] MenuSides=WideArt); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.000 wide art: no pack: D:\\Games\\SH4\\SH4Refined\\widescreen is missing: every picture gets black sides
10:01:00.010 menus wide: the title / Options backdrop (from 00553286) at 2560x1440: no Wide Art (the Wide Art folder is missing): black
"""  # v3.63 WA363: no pack folder: black, no warning
V364WS = """10:00:00.061 menus wide: sides beside full-screen pictures: Black ([Window] MenuSides=Black); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.000 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: black sides (left and right), the edge band 41 of 512
10:01:00.001 menus wide: black sides beside the title / Options backdrop (from 00553286) at 5120x1440: the 4:3 clip is on for the rest of each such frame (a page slide is cut at the 4:3 box, as with Wide Art; [Window] BlackSidesClip=0 turns it off)
"""  # v3.64 WS364: the 4:3 clip beside black strips (once a start)
V364WS_OFF = """10:00:00.061 menus wide: sides beside full-screen pictures: Black ([Window] MenuSides=Black); the title / Options backdrop: 4:3 with these sides ([Window] MenuBackdrop=Sides)
10:01:00.001 menus wide: black sides beside the title / Options backdrop (from 00553286) at 2560x1440: no 4:3 clip ([Window] BlackSidesClip=0): a page slide shows over them
"""  # v3.64 WS364: the hidden switch off
V362MW_OFF = """10:00:00.060 menus wide: [Window] MenuPillars=0: no sides beside full-screen pictures; the title / Options backdrop stays stretched
10:00:00.061 menus wide: [Window] MenuSides=Blurry is not Ambient or Black: Ambient
"""
V361WS_BAD = """10:00:00.050 widescreen: unexpected bytes at 004EF867 (E8 00 11 22 ...): cut-scenes keep v3.60's look
10:00:00.051 widescreen: [Window] WindowViewWide=0: Room 302's window views follow WindowView43 (v3.41: 4:3 with black sides)
"""
# v3.62 WS362: the ambient cut-scene sides, Cut-scene Sides, the window look-out at full pan (widescreen.inc)
V362WS = """10:00:00.050 widescreen: cut-scenes: No Bars ([Window] CutsceneView=Vanilla): at a shape wider than 4:3 a story cut-scene shows the picture vanilla shows between its black bars (the 4:3 width, the bars' rows cropped), as large as the screen allows (sides when wider: ambient (the picture's edge, mirrored, blurred, darkened), [Window] CutsceneSides=Ambient), without the bars; a scene without bars: the whole 4:3 frame, sides beside it; play keeps its own width and FOV, films and Room 302's views are not changed (004EF867 / 004EF7E7 / 0041D111 / 004EFC65 hooked)
10:00:00.051 widescreen: Room 302's window views: full width and the stock pan +-1 at every shape ([Window] WindowViewPan=Full); beyond the frame picture its outer post is drawn on (24 canvas units of it, mirrored tile by tile, down to 70 % light 256 units out; black if a draw fails); the yaw clamps 0054BC13 / 0054BB0B are left stock
10:01:00.000 widescreen: cut-scene (stage 2 room 5): the vanilla picture (bars) at 3440x1440: zoom 0.757, shift +0.051, ambient sides 418 px; it shows rows 51 .. 380 of the 448 and 100 % of the 4:3 width, no bars
10:01:20.000 widescreen: cut-scene sides: 600 frame(s) ambient (0.21 ms each, at most 0.90 ms), 0 black
10:02:00.000 widescreen: cut-scene (stage 1 room 2): the vanilla picture (bars) at 3440x1440: zoom 0.757, shift +0.051, black sides 418 px; it shows rows 51 .. 380 of the 448 and 100 % of the 4:3 width, no bars
10:02:05.000 widescreen: the ambient cut-scene sides were not drawn (not drawing to the back buffer): black sides
10:02:20.000 widescreen: cut-scene sides: 400 frame(s) ambient (0.30 ms each, at most 1.10 ms), 2 black: the last because not drawing to the back buffer
10:02:31.000 widescreen: Room 302's window view at 3440x1440: full width, the stock pan +-1; the frame's post drawn on 0 | 0 px beyond the frame
10:02:33.000 widescreen: Room 302's window view reached the left end (yaw -1.000): 560 | 0 px drawn on
10:02:35.000 widescreen: Room 302's window view reached the right end (yaw 1.000): 0 | 561 px drawn on
10:03:00.000 widescreen: Cut-scene View Black Bars (was No Bars; Options)
10:03:05.000 widescreen: Wide Sides Black (was Ambient; Options)
"""

# v3.63 FT363: the cut-scene lens shift for rooms, props and shadows (widescreen.inc WsShiftInstall / WsShiftFrame)
V363FT = V362WS + """10:00:00.052 widescreen: cut-scene lens shift: All ([Window] CutsceneShift=All): No Bars' shift in every projection of the draw camera: bodies, effects, rooms, props and the game's shadows (004229E5 / 00424AF3 hooked)
10:00:00.053 widescreen: the view frustum outside cut-scene crops: widened by 1 / zoom across and down to the drawn view (CameraBuildFrustum 0x41CC30 ignores the zoom; built with fov' = 2 atan(tan(fov / 2) / zoom), the camera's fov put back after it) ([Window] FrustumWide=1; 0041D111)
10:00:05.000 widescreen: the view frustum widened to the drawn view (zoom 0.750: built with fov 0.794 rad for the camera's 0.611)
10:01:21.000 widescreen: cut-scene lens shift +0.000 .. +0.051: 52344 room / prop and 610 shadow projection(s) took the bodies' shift
10:02:21.000 widescreen: cut-scene lens shift +0.051 .. +0.051: 0 room / prop and 0 shadow projection(s) took the bodies' shift
"""
V363FT_BAD = """10:00:00.052 widescreen: unexpected bytes at 004229E5 (E9 11 22 33 ...): the cut-scene lens shift is off (no shift for anything: bodies and rooms alike)
"""
V363FT_OFF = """10:00:00.052 widescreen: cut-scene lens shift: Off ([Window] CutsceneShift=Off): No Bars centres nothing; bodies, rooms and shadows all unshifted (the picture sits as the rooms showed it in v3.62)
"""


def sess(t0, ver, rend, chain, rooms, end=True, started=None, anomalies=0, perf=None, title=None, crash=False, fault=False):
    """a synthetic session log: t0 'HH:MM:SS', rend the Renderer start line's why, chain the display chain, rooms
    [(play s, frames, mean, p99, worst, spikes)] in stage 2; title: one more such room first, the title (stage 0)"""
    h, m, s = (int(x) for x in t0.split(':'))
    t = h * 3600 + m * 60 + s

    def ts(dt):
        x = t + dt
        return '%02d:%02d:%02d.000' % (x // 3600 % 24, x // 60 % 60, x % 60)
    out = ['%s SH4 Refined v%s loading (winmm.dll proxy, game base 00400000)' % (ts(0), ver),
           '%s log: level 2 (verbose; [Log] Level 1 normal, 2 verbose, 3 trace); grep "ANOMALY:" for states a feature should never reach' % ts(0)]
    if started:
        out.append('%s log: started %s (local time)' % (ts(0), started))
    out.append('%s session: SH4 Refined v%s (file version %s.0), winmm.dll md5 0123456789abcdef0123456789abcdef, 1 bytes, built x; log level 2' % (ts(1), ver, ver))
    out.append('%s renderer: %s; row open (offered); manifest read (4 offered, 4 recognised only, 1 d3d9.dll pin(s)); d3d9.dll CAA75C55D9B3121D17433BD3B38C7BB2 (allowed)' % (ts(1), rend))
    out.append('%s display: Borderless, game size 2560x1440, window client 800x627, gameplay rate 60 (FrameMode 0); chain: %s' % (ts(2), chain))
    dt, n, fr, sm, worst, sp = 10, 0, 0, 0.0, 0.0, 0
    p99 = 0.0
    for i, (play, frames, mean, p, w, spk) in enumerate(([title] if title else []) + rooms):
        dt += int(play) + 5
        room = '0:00' if title and i == 0 else '2:%02d' % (i + 1)
        out.append('%s [v] room: %s left after %.1f s (play %.1f, cutscene 0.0, paused 5.0); %d frames: mean %.1f ms, p99 %.1f, '
                   'worst %.1f at +1.0 s (in play; Refined 0.10 ms), spikes %d (over 50 ms), stalls 0; VA 700 of 2047 MB (margin 1347)'
                   % (ts(dt), room, play + 5, play, frames, mean, p, w, spk))
        n, fr, sm, worst, sp, p99 = n + 1, fr + frames, sm + mean * frames, max(worst, w), sp + spk, max(p99, p)
    for i in range(anomalies):
        out.append('%s ANOMALY: frame: a 412 ms freeze in play, stage 2 room %d' % (ts(dt), i))
    if crash:  # v3.71 R02: the crash filter's line (an exception record)
        out.append('%s ANOMALY: crash: exception C0000005 at 0041A2B0 (sh4.exe+1A2B0), thread 4242, stage 2 room 3: the game is going down' % ts(dt))
    if fault:  # v3.71 R02: a fault watch line no guard caught
        out.append('%s fault watch: C0000005 access violation (read of 00000010) at sh4.exe+0001A2B0 (0041A2B0), the game thread, 12 ms ago: '
                   "inside the game's code" % ts(dt))
    if perf:
        out.append('%s [v] perf: the last 5 minutes: 300 s, %d frames, %.1f fps on average, the lowest 1%% low %.1f fps (now 58.1, '
                   'p99 17.2 ms), worst frame 41.0 ms, Refined 1.20 ms a frame (17000 ledger frames), address space 812 of 2048 MB '
                   '(most 840)' % (ts(dt), perf[0] * 300, perf[0], perf[1]))
    if end:
        out.append('%s session: end (process exit) after %s: %d room visit(s) (%d rooms); frames %d: mean %.1f ms, p99 %.1f, worst %.1f '
                   'in 2:01 at +1.0 s (warm-up 37.1 ms; budget level 0, spikes %d, stalls 0; VA peak 805 of 2047 MB (margin 1242); '
                   '%d ANOMALY line(s); 0 feature(s) faulted; ini fine' % (ts(dt + 5), logcheck.hms(dt + 5), n, n, fr, sm / fr, p99 + 0.5,
                                                                             worst, sp, anomalies))
    return '\n'.join(out) + '\n'


CH_D3D9 = 'd3d8.dll (game folder) ori_d3d8.dll (game folder, v1.0.0.0) d3d9.dll (game folder, v4.9.0.904) dxgi.dll (C:\\WINDOWS\\SYSTEM32\\)'
CH_D3D11 = CH_D3D9 + ' d3d11.dll (C:\\WINDOWS\\SYSTEM32\\, v10.0)'
CH_D3D12 = CH_D3D9 + ' d3d12.dll (C:\\WINDOWS\\SYSTEM32\\, v10.0)'
R_STOCK = 'dgVoodoo.conf is Stock (passthru, C500F5C9E089D915288AD20FF89CD68A)'
R_D3D12 = 'dgVoodoo.conf is Direct3D 12 (d3d12, 67FDE0CF1FA6E95EFB53F0F398540F4E)'
R_D3D11 = 'dgVoodoo.conf is Direct3D 11 (d3d11_flipdiscard, 702E9E0AF46385A7B59091D5ACA3C404)'


def put(path, text, mtime):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    os.utime(path, (mtime, mtime))


def test_r02():
    """v3.71 R02 (Codex Sol audit): a log without a trailer is 'running' / 'exit unknown' / 'crash', not always a crash."""
    import shutil
    d = tempfile.mkdtemp(prefix='logcheck_r02_')
    logs = os.path.join(d, 'SH4Refined', 'logs')
    os.makedirs(logs)
    rooms = [(100, 6000, 17.0, 30.0, 90.0, 1)]

    def base(**kw):
        return sess('09:00:00', '3.70.1', R_D3D11, CH_D3D11, rooms, **kw)

    def load(text, name='SH4Refined.log', live=None):
        p = os.path.join(d, 'SH4Refined', name)
        with open(p, 'w', encoding='utf-8', newline='\n') as fh:
            fh.write(text)
        sx = logcheck.Session(p)
        sx.read()
        if live is not None:
            sx.set_live(d, now=live[0], pid_alive=live[1])
        return sx, '\n'.join(sx.report(False, d))
    ini = os.path.join(logs, 'refined_session.ini')
    now = 1800000000
    # 1. a clean end line
    sx, r = load(base())
    check(sx.exit_state()[0] == 'clean' and 'end: end (process exit)' in r and sx.row()['ended'] == 'process exit', 'v3.71 R02: an end line: clean')
    # 2. no trailer, no evidence at all (a copied or cut log): exit unknown, not crash
    sx, r = load(base(end=False), name='copy.log')
    check(sx.exit_state()[0] == 'unknown' and 'end: exit unknown' in r and 'CRASH' not in r and 'MISSING' not in r and
          sx.row()['ended'] == 'unknown', 'v3.71 R02: no trailer, no evidence: exit unknown (%r)' % r[-200:])
    # 3. no trailer, the game folder says it runs (fresh heartbeat, live pid): running
    with open(ini, 'w') as fh:
        fh.write('[Session]\npid=4321\nheartbeat=%d\n' % (now - 3))
    sx, r = load(base(end=False), live=(now, lambda pid: pid == 4321))
    check(sx.exit_state()[0] == 'running' and 'end: still running' in r and sx.row()['ended'] == 'running',
          'v3.71 R02: fresh heartbeat + live pid: running (%r)' % r[-200:])
    # 3b. the same ini, but a copied log (not SH4Refined.log): no claim of running
    sx, r = load(base(end=False), name='SH4Refined copy.log', live=(now, lambda pid: pid == 4321))
    check(sx.exit_state()[0] == 'unknown', 'v3.71 R02: the running evidence is for SH4Refined.log only')
    # 3c. a stale heartbeat with a live pid: not running
    with open(ini, 'w') as fh:
        fh.write('[Session]\npid=4321\nheartbeat=%d\n' % (now - 300))
    sx, r = load(base(end=False), live=(now, lambda pid: True))
    check(sx.exit_state()[0] == 'unknown', 'v3.71 R02: a stale heartbeat is not running')
    # 4. a left-behind ini with a dead pid: unknown (killed), says why, still not a crash
    sx, r = load(base(end=False), live=(now, lambda pid: False))
    check(sx.exit_state()[0] == 'unknown' and 'left behind' in r and 'CRASH' not in r,
          'v3.71 R02: dead pid, no exception line: exit unknown with the reason')
    os.remove(ini)
    # 5. crash evidence: the crash filter's exception line / a fault watch line no guard caught
    sx, r = load(base(end=False, crash=True))
    check(sx.exit_state()[0] == 'crash' and 'end: CRASH' in r and 'exception C0000005' in r and sx.row()['ended'] == 'CRASH',
          'v3.71 R02: an exception record: crash (%r)' % r[-250:])
    sx, r = load(base(end=False, fault=True))
    check(sx.exit_state()[0] == 'crash' and 'fault watch: C0000005' in r, 'v3.71 R02: a fault watch line (no guard caught it): crash')
    # 5b. crash evidence outranks a fresh heartbeat (a new session's file)
    with open(ini, 'w') as fh:
        fh.write('[Session]\npid=4321\nheartbeat=%d\n' % (now - 1))
    sx, r = load(base(end=False, crash=True), live=(now, lambda pid: True))
    check(sx.exit_state()[0] == 'crash', 'v3.71 R02: an exception record outranks the heartbeat')
    # 5c. a fault the Refined guard caught is not a crash
    caught = base(end=False) + ("09:00:50.000 fault watch: C0000005 access violation (read of 00000010) at sh4.exe+0001A2B0 (0041A2B0), the game "
                                "thread, 12 ms ago: inside the game's code; Refined's pad guard caught it\n")
    sx, r = load(caught, name='guarded.log')
    check(len(sx.fw) == 1 and sx.exit_state()[0] == 'unknown', 'v3.71 R02: a guarded fault alone is not crash evidence (fw %r)' % (sx.fw,))
    shutil.rmtree(d, ignore_errors=True)


def test_n02():
    """v3.72 ST372 (Codex N02): a crash dump counts by full date + time and per log folder; the D3D guard stop is its own state."""
    import shutil
    import time
    d1, d2 = tempfile.mkdtemp(prefix='logcheck_n02a_'), tempfile.mkdtemp(prefix='logcheck_n02b_')
    rooms = [(100, 6000, 17.0, 30.0, 90.0, 1)]
    start = '2026-12-03 09:00:00'
    t_start = time.mktime(time.strptime(start, '%Y-%m-%d %H:%M:%S'))

    def log_in(d, text):
        p = os.path.join(d, 'SH4Refined.log')
        put(p, text, t_start + 400)
        sx = logcheck.Session(p)
        sx.read()
        sx.folder = d
        return sx
    text = sess('09:00:00', '3.71.0', R_D3D11, CH_D3D11, rooms, end=False, started=start)
    # 1. a dump of the day before at the same clock time: not this session's
    put(os.path.join(d1, 'SH4Refined.crash.dmp'), 'x', t_start - 86400 + 60)
    sx = log_in(d1, text)
    check(sx.crash_dump() is None and sx.exit_state()[0] == 'unknown' and sx.row()['ended'] == 'unknown',
          'v3.72 N02: another day\'s dump at the same time of day is not attributed (%r)' % (sx.exit_state(),))
    # 2. a dump inside the session: crash, the same in the detailed report and the table row; a second folder without one stays unknown
    put(os.path.join(d1, 'SH4Refined.crash.dmp'), 'x', t_start + 200)
    sx = log_in(d1, text)
    sy = log_in(d2, text)
    r = '\n'.join(sx.report(False, d1))
    check(sx.exit_state()[0] == 'crash' and 'end: CRASH' in r and sx.row()['ended'] == 'CRASH', 'v3.72 N02: a dump in the session: crash in report and row')
    check(sy.exit_state()[0] == 'unknown' and sy.row()['ended'] == 'unknown', 'v3.72 N02: the other folder\'s log does not take the first folder\'s dump')
    # 3. the guarded Direct3D stop is its own state, in both views; a heartbeat-free copy still says so
    stop = text + '09:05:00.000 direct3d: two faults within a second in the render work (the last 0040A2B0 at d3d9.dll+1234): Refined\'s Direct3D work stops now\n'
    sz = log_in(d2, stop)
    rz = '\n'.join(sz.report(False, d2))
    check(sz.fw_stop is not None and sz.exit_state()[0] == 'd3d_stop' and 'Direct3D guard stop' in rz and sz.row()['ended'] == 'D3D stop',
          'v3.72 N02: the guard stop is its own state (%r / %r)' % (sz.exit_state(), sz.fw_stop))
    # 4. a real dump of this session outranks the guard stop
    sw = log_in(d1, stop)
    check(sw.exit_state()[0] == 'crash', 'v3.72 N02: a dump of this session still means crash')
    shutil.rmtree(d1, ignore_errors=True)
    shutil.rmtree(d2, ignore_errors=True)


def test_compare():
    import contextlib
    import io
    import shutil
    import time
    d = tempfile.mkdtemp(prefix='logcheck_cmp_')
    logs = os.path.join(d, 'logs')
    os.makedirs(logs)
    mt = lambda *a: time.mktime(a + (0, 0, -1))  # noqa: E731
    put(os.path.join(logs, 'SH4Refined 2026-11-20 2300 v3.39.0.log'),  # past midnight, no "log: started" line (v3.39)
        sess('23:00:07', '3.39.0', R_STOCK, CH_D3D9, [(400, 24000, 16.9, 25.0, 80.0, 1), (300, 18000, 17.1, 30.0, 120.0, 2)],
             perf=(59.5, 48.0), title=(60, 1800, 33.4, 35.8, 70.6, 0)), mt(2026, 11, 21, 0, 15, 0))
    put(os.path.join(logs, 'SH4Refined 2026-11-21 0900 v3.39.0.log'),  # a crash: no end line, two ANOMALY lines
        sess('09:00:30', '3.39.0', R_D3D12, CH_D3D12, [(200, 12000, 17.0, 40.0, 300.0, 3), (100, 6000, 18.0, 60.0, 412.0, 1)],
             end=False, anomalies=1, crash=True), mt(2026, 11, 21, 9, 6, 0))
    rot3 = os.path.join(logs, 'SH4Refined 2026-11-22 0724 v3.40.0.log')
    put(rot3, sess('07:24:21', '3.40.0', R_D3D11, CH_D3D11, [(500, 30000, 16.7, 18.0, 36.0, 0), (400, 24000, 16.7, 19.0, 40.0, 0)],
                   started='2026-11-22 07:24:21'), mt(2026, 11, 22, 7, 40, 0))
    shutil.copy2(rot3, os.path.join(d, 'SH4Refined.prev.log'))  # the session before: the same file as its rotated copy
    put(os.path.join(logs, 'notes.txt'), 'not a log of Refined\'s', mt(2026, 11, 22, 8, 0, 0))
    put(os.path.join(d, 'SH4Refined.log'), sess('08:00:00', '3.40.0', R_D3D11, CH_D3D11, [(30, 1800, 16.7, 17.5, 20.0, 0)],
                                                started='2026-11-22 08:00:00'), mt(2026, 11, 22, 8, 1, 0))
    files = logcheck.folder_logs(d)
    check([os.path.basename(f) for f in files] == ['SH4Refined.log', 'SH4Refined 2026-11-22 0724 v3.40.0.log',
                                                   'SH4Refined 2026-11-21 0900 v3.39.0.log', 'SH4Refined 2026-11-20 2300 v3.39.0.log'],
          'v3.40: a folder\'s logs: SH4Refined.log, then logs\\ newest first; .prev.log left out as logs\\ holds it; notes.txt not read')
    ss = []
    for p in files:
        s = logcheck.Session(p)
        s.read()
        ss.append(s)
    r0 = ss[3].row()
    check(r0['start'].strftime('%Y-%m-%d %H:%M:%S') == '2026-11-20 23:00:07' and r0['label'] == 'Stock' and r0['variant'] == 'passthru'
          and r0['api'] == 'D3D9', 'v3.40: a v3.39 rotated log: its start from the name (+ the first line\'s seconds), Stock / D3D9 (%r)' % r0)
    check(r0['frames'] == 43800 and r0['spikes'] == 3 and not r0['approx'] and r0['perf'][0] == 1 and r0['ended'] == 'process exit',
          'v3.40: the end line\'s frames and spikes, one perf summary')
    check(r0['wframes'] == 42000 and r0['wplay'] == 700 and abs(r0['wmean'] - (16.9 * 24000 + 17.1 * 18000) / 42000) < 1e-6 and
          abs(r0['wp99'] - (25.0 * 24000 + 30.0 * 18000) / 42000) < 1e-6 and r0['p99'] == 36.3 and r0['mean'] > 17.5,
          'v3.40: the world numbers leave the title (stage 0, 30 fps) out; "all" keeps it (%r)' % r0)
    r1 = ss[2].row()
    check(r1['ended'] == 'CRASH' and r1['approx'] and r1['p99'] == 60.0 and r1['spikes'] == 4 and r1['anomalies'] == 2 and
          r1['api'] == 'D3D12' and abs(r1['mean'] - (17.0 * 12000 + 18.0 * 6000) / 18000) < 1e-6,
          'v3.40: a crash: room lines frame-weighted, p99 the worst room\'s (~), 2 ANOMALY lines, D3D12 (%r)' % r1)
    r2 = ss[0].row()
    check(r2['start'] == logcheck.datetime.datetime(2026, 11, 22, 8, 0, 0) and r2['variant'] == 'd3d11_flipdiscard' and
          r2['label'] == 'Direct3D 11' and r2['api'] == 'D3D11', 'v3.40: the "log: started" line dates the session; Direct3D 11')
    k = logcheck.Session(os.path.join(logs, 'SH4Refined 2026-11-20 2300 v3.39.0.log'))  # its last write 2026-11-21 00:15
    k.t0, k.name = 23 * 3600 + 58 * 60, 'SH4Refined.prev.log'  # an older log's start: the last write's day, a day earlier
    check(k.start_dt() == logcheck.datetime.datetime(2026, 11, 20, 23, 58, 0), 'v3.40: no start line, no rotated name: the last '
          'write\'s date, a day earlier past midnight (%r)' % k.start_dt())
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        logcheck.main([d, '--table'])
    out = buf.getvalue()
    print(out)
    lines = out.splitlines()
    rows = [l for l in lines if re.match(r'^\d+\*? +2026-', l)]
    check(len(rows) == 4 and rows[0].startswith('1  ') and '2026-11-20 23:00' in rows[0] and '2026-11-22 08:00' in rows[3],
          'v3.40: the table: 4 sessions, oldest first')
    check(rows[3].startswith('4* ') and not rows[0].startswith('1*'), 'v3.40: a session under 10 min of play is marked *')
    check('~60.0' in rows[1] and 'CRASH' in rows[1] and rows[1].split()[-2] == '2', 'v3.40: the crash row: ~p99, MISSING, 2 ANOMALY')
    check('1: 59.5 / 48.0' in rows[0], 'v3.40: the perf summary column (count: fps / lowest 1% low)')
    byr = lines[lines.index([l for l in lines if l.startswith('== by renderer')][0]) + 2:]
    d11 = [l for l in byr if 'd3d11_flipdiscard' in l]
    check(len(d11) == 1 and re.search(r'D3D11 +2 ', d11[0]) and ' 55800 ' in d11[0], 'v3.40: by renderer: Direct3D 11\'s two '
          'sessions in one line (%r)' % d11)
    d12 = [l for l in byr if 'd3d12' in l and 'flip' not in l]
    check(len(d12) == 1 and d12[0].rstrip().endswith(' 1') and re.search(r' 2 +1$', d12[0]), 'v3.40: by renderer: D3D12 crashed once, '
          '2 ANOMALY')
    check(not [l for l in lines if 'fewer than two renderers' in l], 'v3.40: two renderers with 10 min of play: no "too short" note')
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):  # a log named twice (prev + its rotated twin): one session
        logcheck.main([os.path.join(d, 'SH4Refined.prev.log'), rot3, os.path.join(d, 'SH4Refined.log')])
    out = buf.getvalue()
    check('== 2 session(s) compared' in out and out.count('\n== SH4Refined') + out.startswith('== SH4Refined') == 2,
          'v3.40: files given: a report each (the twin once) and the table')
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):  # the folder: reports for this session and the one before, then the table
        logcheck.main([d])
    out = buf.getvalue()
    check(out.count('  version: SH4 Refined') == 2 and '== 4 session(s) compared' in out, 'v3.40: a folder: 2 reports + the table')
    shutil.rmtree(d, ignore_errors=True)
    # v3.40 REV340 (Codex LG340-001): two different sessions of the same size written in the same second stay two; the
    # same bytes under two names are one
    d = tempfile.mkdtemp(prefix='logcheck_same_')
    logs = os.path.join(d, 'logs')
    os.makedirs(logs)
    t = mt(2026, 11, 23, 9, 5, 0)
    a = sess('09:00:00', '3.40.0', R_D3D11, CH_D3D11, [(30, 1800, 16.7, 17.5, 20.0, 0)], started='2026-11-23 09:00:00')
    b = a.replace('09:00:00', '09:00:01')  # another session, the same length
    put(os.path.join(d, 'SH4Refined.log'), b, t)
    put(os.path.join(d, 'SH4Refined.prev.log'), a, t)
    put(os.path.join(logs, 'SH4Refined 2026-11-23 0900 v3.40.0.log'), a, t)
    put(os.path.join(logs, 'SH4Refined 2026-11-23 0900 v3.40.0 #2.log'), b.replace('BBBB', 'CCCC').replace('09:00:01', '09:00:02'), t)
    check(len(a) == len(b) and not logcheck.same_file(os.path.join(d, 'SH4Refined.log'), os.path.join(d, 'SH4Refined.prev.log')),
          'v3.40 REV340: same size, same second, different bytes: not the same file')
    check(logcheck.same_file(os.path.join(d, 'SH4Refined.prev.log'), os.path.join(logs, 'SH4Refined 2026-11-23 0900 v3.40.0.log')),
          'v3.40 REV340: the same bytes under two names: the same file')
    names = [os.path.basename(f) for f in logcheck.folder_logs(d)]
    check(names == ['SH4Refined.log', 'SH4Refined 2026-11-23 0900 v3.40.0 #2.log', 'SH4Refined 2026-11-23 0900 v3.40.0.log'],
          'v3.40 REV340: a folder keeps distinct same-size logs, drops only .prev.log\'s byte-equal copy (%r)' % names)
    shutil.rmtree(d, ignore_errors=True)


# v3.50 R302: Room 302's look and walk (room302.inc): the user's game today (Playable Eileen v1.24.4 without the yield
# export: inert) and a game where Refined owns both groups (no Playable Eileen, or one that yields)
R3_OWNERS = ("room 302: owners (%s): look %s, walk %s; Playable Eileen %s; [Room302] LookDownLimit %s, LookUpLimit %s, "
             "LookFeel %s, WalkSpeed %s%s")
R3_PE124 = ("v1.24 loaded without SH4PE_Room302Yield (older than the hand-over): its Room 302 look and walk stay its own (Eileen "
            "only); Refined's Room 302 rows are greyed, nothing hooked")
V350R = V333_END + """10:00:00.100 settings: [Room302] LookDownLimit was missing, added as 85 (from SH4PlayableEileen.ini [Room302])
10:00:00.101 settings: [Room302] LookUpLimit was missing, added as 85 (from SH4PlayableEileen.ini [Room302])
10:00:00.102 settings: [Room302] LookFeel was missing, added as 1 (from SH4PlayableEileen.ini [Room302])
10:00:00.103 settings: [Room302] WalkSpeed was missing, added as 0.65 (from SH4PlayableEileen.ini [Room302])
10:00:00.104 """ + R3_OWNERS % ('at start', 'Playable Eileen', 'Playable Eileen', R3_PE124, '85', '85', '1', '0.65', '') + """
"""
V350RA = V333_END + """10:00:00.100 settings: [Room302] LookDownLimit was missing, added as 85
10:00:00.101 room 302: [Room302] LookFeel=0.8 is not one of the row's values: 1 used
10:00:00.102 room 302: look hooks in (at start): 0052DF74 call, 0052DCC6 / 0052DD14 operands
10:00:00.103 """ + R3_OWNERS % ('at start', 'SH4 Refined', 'SH4 Refined', 'not loaded', '85', '85', '1', '0.65', '') + """
10:03:00.000 [v] room 302: look: the view was rolled or past a limit (pitch 91.2 deg, roll 0.00): rebuilt at pitch 85.0, no roll
10:05:00.000 [v] room 302: visit 120 s (left): look 7200 tick(s) (eased 3000, clamped 40: up 25, down 15; view rebuilt 1), walk x0.65 7100 tick(s)
10:06:00.000 room 302: [Room302] WalkSpeed 0.65 -> 0.8 (Options)
10:09:00.000 [v] room 302: visit 300 s (5 minutes): look 18000 tick(s) (eased 100, clamped 0: up 0, down 0; view rebuilt 0), walk x0.8 17000 tick(s)
10:09:30.000 ANOMALY: room 302: look: nobody (Playable Eileen not loaded, its patch list does not cover the group's sites, the sites another module's): nobody's hook is in
"""
V350RW = V333_END + """10:00:00.104 """ + R3_OWNERS % ('at start', 'waiting for Playable Eileen', 'waiting for Playable Eileen',
                                                        'v1.25 loaded, SH4PE_Room302Yield not decided yet', '85', '85', '1', '0.65',
                                                        '; decided again on the first game tick') + """
10:00:01.000 """ + R3_OWNERS % ('first game tick', 'SH4 Refined', 'Playable Eileen', 'v1.25 yields look (SH4PE_Room302Yield)',
                               '85', '85', '1', '0.65', '') + """
10:00:01.001 room 302: look hooks in (first game tick): 0052DF74 call, 0052DCC6 / 0052DD14 operands
"""
# v3.61 R3361 (Issue 9): the first-person body's head in Refined's redraws (room302.inc R3PeHeadRead / R3HeadFold)
V361R3 = V350RA + """10:10:00.000 room 302: Playable Eileen's [Room302] FirstPersonBody 1, HideHead 1: Refined's redraws of her first-person body (Thermal Vision's heat body, the depth restore) fold her head and hair away as her own draw does
10:10:00.001 room 302: head fold: Thermal Vision's heat body of the first-person body (36 bones): head and hair folded (6 bone(s), Playable Eileen's HideHead)
10:12:00.000 room 302: head fold: Thermal Vision's heat body of the first-person body (36 bones): head and hair folded (6 bone(s), Playable Eileen's HideHead)
10:12:30.000 room 302: Playable Eileen's [Room302] FirstPersonBody 1, HideHead 0: Refined's redraws of her first-person body (Thermal Vision's heat body, the depth restore) keep her head, as her own draw does
"""

# v3.62 HY362: Henry's first-person body (hbody.inc): Playable Eileen 1.26 hosting it, one visit, a release and a destroy
V362HY = V333_END + """10:00:00.200 henry's body: host waiting for Playable Eileen (at start): SH4R_Room302 offers 7 (bit 4 = Henry's body), SH4R_Room302Body 'R3HB' v1 size 52; Playable Eileen loaded (its answer: the next line); [Room302] HenryBody 1, HenryHideHead 1, HenryEyeHeight 332, HenryBodyBack 0, HenryBodyDown 0, HenryNearClip 12
10:00:00.201 henry's body: Playable Eileen v1.26's SH4PE_Room302Yield v2: decided 0, yield 0 (bit 4 clear), henryBody 0 (not decided yet: asked again on the first game tick)
10:00:01.000 henry's body: host Playable Eileen's sites (v1.26+ calls SH4 Refined) (first game tick): SH4R_Room302 offers 7 (bit 4 = Henry's body), SH4R_Room302Body 'R3HB' v1 size 52; Playable Eileen loaded (its answer: the next line); [Room302] HenryBody 1, HenryHideHead 1, HenryEyeHeight 332, HenryBodyBack 0, HenryBodyDown 0, HenryNearClip 12
10:00:01.001 henry's body: Playable Eileen v1.26's SH4PE_Room302Yield v2: decided 1, yield 7 (bit 4 set: its Off Room 302 sites call SH4 Refined), henryBody 1
10:01:00.000 henry's body: built (through Playable Eileen's sites; bank 12340000 serial 3, body 12350000, 30 bones, draw task 0A000000 entry 0B000000, channel 0C000000)
10:01:00.040 henry's body: shown
10:01:30.000 henry's body: hidden: a scene camera (peephole, door viewer, event shot)
10:01:35.000 henry's body: shown
10:02:00.000 henry's body: [Room302] HenryEyeHeight 332 -> 342 (Options)
10:03:00.000 henry's body: Playable Eileen's release(1)
10:03:00.001 henry's body: released (release(1): the switch On in Room 302): draw task freed, channel freed, body freed
10:04:00.000 henry's body: built (through Playable Eileen's sites; bank 12340000 serial 5, body 12350000, 30 bones, draw task 0A000000 entry 0B000000, channel 0C000000)
10:05:00.000 henry's body: released (Room 302's player destroy): draw task left (gone or not ours), channel freed, body freed
10:05:00.001 henry's body: visit 240 s (left): built 2, shown 6000 tick(s), hidden 300, walking 2000, head folds 6100, drawn-camera shifts 12, eye moved ahead by up to 31.5
10:05:01.000 ANOMALY: room 302: henry's body: camPush faulted: the body is off for the session
"""
# v3.94.0: Eileen's first-person body through a Playable Eileen that gives bit 8 (texts as ebody.inc / hbody.inc write them)
V394EB = V333_END + """10:00:01.000 eileen's body: host Playable Eileen's sites (they call SH4 Refined) (first game tick): SH4R_Room302 offers 15 (bit 8 = Eileen's body), SH4R_Room302Eileen 'R3EB' v1 size 72; Playable Eileen v1.42: decided 1, yield 15, SH4PE_Room302Eileen there; Show Body 1, Hide Head 1, Eye Height 322, Camera Ahead 0, Camera Feel 1
10:00:01.001 eileen's body: settings: 3 value(s) taken from SH4PlayableEileen.ini [Room302], once (her file is not changed): EileenBody 1
10:01:00.000 eileen's body: built (through Playable Eileen's sites; bank 12340000 serial 3, body 12350000, 38 bones, draw task 0A000000 entry 0B000000, channel 0C000000)
10:01:00.040 eileen's body: shown
10:01:30.000 eileen's body: hidden: a scene camera (peephole, door viewer, event shot)
10:01:30.100 eileen's body: shown
10:03:00.000 eileen's body: Playable Eileen's release(1)
10:03:00.001 eileen's body: released (release(1): the switch On in Room 302): draw task freed, channel freed, body freed
10:03:00.002 eileen's body: visit 120 s (left): built 1, shown 3500 tick(s), hidden 90, walking 800, head folds 3600, drawn-camera shifts 4; the drawn camera was a push of ours 3490 tick(s), none of ours 100; near-plane changes 2
10:03:01.000 ANOMALY: room 302: eileen's body: camPush faulted: the body is off for the session
"""
# v3.62 HY362: no Playable Eileen: Refined's own sites, the stage list's request, a wait
V362HN = V333_END + """10:00:00.200 henry's body: SH4 Refined's own sites in (at start; no Playable Eileen): 004F34A6 stage list, 0052E098 Room 302 tick, 0052D530 destroy, 0055C794 bone build, 004FFBB3 camera, 00500A29 eye + the bob / eye operands 00500A4D / 00500A53 / 00500A65 / 00500A6B
10:00:00.201 henry's body: host SH4 Refined's own sites (no Playable Eileen) (at start): SH4R_Room302 offers 7 (bit 4 = Henry's body), SH4R_Room302Body 'R3HB' v1 size 52; Playable Eileen not loaded; [Room302] HenryBody 1, HenryHideHead 1, HenryEyeHeight 332, HenryBodyBack 0, HenryBodyDown 0, HenryNearClip 12
10:01:00.000 henry's body: henry01 requested with Room 302's stage list (code 0, 6314 KB of 30000 KB free before)
10:01:01.000 henry's body: not built yet this visit: the file queue is still reading
10:01:01.100 henry's body: built (SH4 Refined's own sites; bank 12350000 serial 0, body 12350000, 30 bones, draw task 0A000000 entry 0B000000, channel 0C000000)
"""
# v3.63 HB363: v3.62's flicker (hidden as a scene camera and shown again within 0.25 s) and v3.63's visit line (the drawn
# camera's push ages and the near-plane calls)
V363HB = V333_END + """10:01:00.000 henry's body: built (SH4 Refined's own sites; bank 12350000 serial 0, body 12350000, 30 bones, draw task 0A000000 entry 0B000000, channel 0C000000)
10:01:00.040 henry's body: shown
10:01:02.000 henry's body: hidden: a scene camera (peephole, door viewer, event shot)
10:01:02.016 henry's body: shown
10:01:02.100 henry's body: hidden: a scene camera (peephole, door viewer, event shot)
10:01:02.400 henry's body: shown
10:01:03.000 henry's body: hidden: a scene camera (peephole, door viewer, event shot)
10:01:03.240 henry's body: shown
10:05:00.001 henry's body: visit 240 s (left): built 1, shown 6000 tick(s), hidden 30, walking 2000, head folds 6000, drawn-camera shifts 0, eye moved ahead by up to 23.7; the drawn camera matched our newest push 4000 tick(s) (the same eye while he stands), the push before 1998, older 0, none of ours 32; near-plane changes 2
"""

# v3.52 HB352: the enemy bars refused (an arriving ghost in an elevator) and a boss's first bar (the lines hudbars.inc writes)
V352HB = V333_END + """10:00:01.000 [v] hud bars: no bar for FFFF0007 (type 0B) in room 5:C: not in the room yet (the game does not draw it: hidden, arriving or a placeholder) (state D, at -1590 -160 1248, 12 from you)
10:00:01.100 [v] hud bars: no bar for FFFF000A (type 0B) in room 5:C: not in the room yet (the game does not draw it: hidden, arriving or a placeholder) (state E, at -1580 -160 1250, 20 from you)
10:00:01.200 [v] hud bars: no bar for 05020003 (type 07) in room 5:C: not at a place in the room (the origin, parked away or not a number) (state 1, at 0 0 0, 1900 from you)
10:00:30.000 [v] hud bars: room 5:C: no bar for 2 enemy(ies) not in the room yet (hidden, arriving or a placeholder), 1 not at a place in the room; this session 2 / 1
10:01:00.000 [v] hud bars: boss Walter 841F0001 (type 10) in room 4:1F: its bar is up 0.2 s after it became active (state 3, 2480 from you, hp 3000 / 3000)
10:02:00.000 [v] hud bars: boss Walter 841F0001 (type 10) in room 4:22: active 5 s and no bar yet: walled off from the camera (state 3, 900 from you, hp 3000 / 3000)
10:03:00.000 [v] hud bars: room 4:22: no bar for 1 enemy(ies) not in the room yet (hidden, arriving or a placeholder), 0 not at a place in the room; this session 3 / 1
"""


# v3.56 FR356: the rate guard (rateguard.inc) and the final room's sites (true60_final.inc): a run at 180 that could not hold
# it (two missed windows, one held while the effect budget shed, the step 180 -> 120), the retry after 10 minutes, the step
# back up at a room change, a second step down (locked), and the Frame Rate row starting it again
V356FR = V333_END + """10:00:00.040 rate guard: on (hidden [Window] RateGuard=0 turns it off): above 60 fps, when the play frames' mean over 3 s is over 1.15 x the frame in 2 windows in a row (the effect budget sheds first: up to 3 windows held), the game steps down 180 -> 120 -> 60 for this run; back up after 10 minutes clean at the next room change, a rate stepped down from 2 times stays down; the ini's FrameRate never changes (top now 180)
10:00:01.000 true 60: 3/3 final-room sites follow the rate (stage 9 room 2: the contraption's swing 0.0785 a tick at 30, the spear spot's step 0.20)
10:00:10.000 [v] rate guard: a 3 s window at 180 missed: 7.10 ms on average against 5.56 (1.28 x); held: the effect budget is still shedding
10:00:13.000 [v] rate guard: a 3 s window at 180 missed: 7.05 ms on average against 5.56 (1.27 x)
10:00:16.000 [v] rate guard: a 3 s window at 180 missed: 7.40 ms on average against 5.56 (1.33 x)
10:00:16.001 rate guard: 180 -> 120: the play frames took 7.40 ms on average against 5.56 (1.33 x) in 2 windows of 3 s in a row (stage 2 room 4; effect budget level 3); [Window] FrameRate stays 180
10:10:20.000 rate guard: 10 minutes clean at 120 (7.10 ms against 8.33): 180 is tried again at the next room change
10:11:00.000 rate guard: 120 -> 180 at the room change to 2:05 (a try after 10 minutes clean at 120)
10:11:09.000 [v] rate guard: a 3 s window at 180 missed: 7.20 ms on average against 5.56 (1.30 x)
10:11:12.000 [v] rate guard: a 3 s window at 180 missed: 7.30 ms on average against 5.56 (1.31 x)
10:11:12.001 rate guard: 180 -> 120: the play frames took 7.30 ms on average against 5.56 (1.31 x) in 2 windows of 3 s in a row (stage 2 room 5; effect budget level 8); stepped down from it twice: not tried again this run; [Window] FrameRate stays 180
10:20:00.000 rate guard: the Frame Rate row chose 120: the guard starts again (it held the game at 120)
"""
# v3.59 FR359: cut-scenes and Room 302's views at the gameplay rate: the start line, a story scene with two held cuts, a
# window view, a scene that ended far off real time, and the off line
V359FR = V333_END + """10:00:01.000 frame rate: cut-scenes at the gameplay rate; Room 302's window view at the gameplay rate, its peephole / door-scope / hole views at the gameplay rate (hidden [Window] CutsceneRate / ViewRate; v3.59: the stream frame follows real time, camera cuts are shown at their stock moment; 48 window view sites and 6 caves)
10:01:00.000 frame rate: 180 in a cut-scene (scene 2A; v3.59 [Window] CutsceneRate=1)
10:01:03.000 [v] frame rate: cut-scene frame 90 -> 91: a camera cut (the camera moved 812 u, turned 64.0 deg, its view angle 0 %; an actor moved 0 u): no in-between pictures across it
10:01:05.000 [v] frame rate: cut-scene frame 150 -> 151: an actor put elsewhere (the camera moved 2 u, turned 0.1 deg, its view angle 0 %; an actor moved 640 u): no in-between pictures across it
10:01:40.000 frame rate: the cut-scene at 180 ended after 40.0 s: 1 camera cut(s) and 1 actor jump(s) shown at their stock moment; the stream +3 ms against real time
10:02:00.000 frame rate: 180 in a Room 302 window view (scene 0; v3.59 [Window] ViewRate=1)
10:02:20.000 frame rate: the Room 302 window view at 180 ended after 20.0 s: 0 camera cut(s) and 0 actor jump(s) shown at their stock moment; the stream +0 ms against real time
10:03:00.000 frame rate: 120 in a cut-scene (scene 32; v3.59 [Window] CutsceneRate=1)
10:03:50.000 frame rate: the cut-scene at 120 ended after 50.0 s: 4 camera cut(s) and 0 actor jump(s) shown at their stock moment; the stream -240 ms against real time
"""
V359FR_OFF = V333_END + """10:00:01.000 frame rate: cut-scenes and Room 302's views at 30 (hidden [Window] CutsceneRate=0, ViewRate=0)
10:00:02.000 frame rate: 005609FB is not stock: cut-scenes stay at 30 (their camera cuts would be blended)
"""
V356FR_OFF = V333_END + """10:00:00.040 rate guard: off (hidden [Window] RateGuard=0): a rate this PC cannot hold runs the game in slow motion
10:00:01.000 true 60: 004E4CCE (the final room's contraption: its parts' swing step a tick (0.0785)) is not stock: none of the 3 final-room sites is used
"""
V356FR_FM1 = V333_END + """10:00:00.040 rate guard: not used (FrameMode 1: the game runs at 30)
"""
# v3.58 GX358: the quick rules (a start step for powers starting together, the refill, a quick step), the rate guard's
# quick 1 s window, the stock Realtime Shadow switch (Shadows On / Off), a room drawn with Shadows Off, the preview's Off
V358GX = V333_END + """10:00:00.040 rate guard: on (hidden [Window] RateGuard=0 turns it off): above 60 fps, when the play frames' mean over 3 s is over 1.15 x the frame in 2 windows in a row (the effect budget sheds first: up to 3 windows held), the game steps down 180 -> 120 -> 60 for this run; back up after 10 minutes clean at the next room change, a rate stepped down from 2 times stays down; the ini's FrameRate never changes; v3.58: while the effect budget has nothing left to shed, its last 1 s decides (top now 180)
10:00:00.050 budget: quick rules on (v3.58: at a high rate two or more powers starting within 1 s of each other take the start step at once, the deepest useful level, then a level back each 0.5 s the frames hold; frames far over step 0.25 s apart; nothing left to shed for 0.5 s lets the frame-rate guard judge its last second; [Graphics] EffectBudgetQuick=1)
10:00:00.060 shadows: Edge Soft
10:00:00.070 shadows: Shadows On (the game's Realtime Shadow, cfg+0x19): real-time shadows wherever the game draws them
10:00:05.000 [v] budget: level 0 -> 11 (powers start together at 180 fps: Echo Doubles, Death Presence: a start step before any late frame; they fill back in a level each 0.5 s the frames hold; stage 2 room 1): Echo: every shadow's body fades into its smoke
10:00:06.700 [v] budget: level 11 -> 10 (the powers fill back in: on time for 0.5 s; 7 % of frames late, the effects 2.1 ms a frame against 2.0; stage 2 room 1): Echo: every shadow's body fades into its smoke comes back
10:00:07.500 [v] budget: level 10 -> 11 (late again as they filled in: the last level back, the refill ends; 40 % of frames late, the effects 3.1 ms a frame against 2.0; stage 2 room 1): Echo: every shadow's body fades into its smoke
10:00:20.000 [v] budget: room 2:01: level 11 now (Echo: every shadow's body fades into its smoke), at most 11 this room; 2 step(s) down, 1 up; 100 % of its play frames thinned; the effects 3.1 ms a frame on average, 6.2 at most (target 2.0); 1.2 % of the frames late; high rate: 5000 frame(s), 0 blind step(s), 0 kept, 0 taken back; the sparks at 35 %; 1 start step(s), 0 quick step(s)
10:01:00.000 [v] budget: level 1 -> 2 (frames run far over: a quick step; 91 % of frames late, the effects 2.9 ms a frame against 2.0; stage 5 room B): high rate: the sparks, arcs and smoke at 35 %
10:01:02.800 rate guard: 180 -> 120: the play frames took 8.10 ms on average against 5.56 (1.46 x) in the last 1 s, the effect budget with nothing left to shed (stage 5 room B; effect budget level 9); [Window] FrameRate stays 180
10:02:00.000 shadows: Shadows Off (the game's Realtime Shadow, cfg+0x19, read by the game every frame: at once): no real-time shadows, as the game's Off, except in the rooms the game keeps them (Room 302's living room, the Water Prison, Hospital rooms 1 / 1F); here (stage 5 room B): none; the Tremers' wall shadows stay (the game never hides them)
10:02:01.000 [v] shadows: the Shadows page's preview: Shadows Off: no real-time shadow here, as the game's Off (the picture without it, no split)
10:03:00.000 [v] shadows: room 4:05: 900 composites over 900 frames (at most 1 in a frame), 900 soft; ours 0.050 ms a composite on average, 0.100 at most; edge Soft; render targets 4.8 MB; darkness 100 %; 600 with Shadows Off (the game keeps this room's)
10:04:00.000 shadows: Shadows On (the game's Realtime Shadow, cfg+0x19): real-time shadows wherever the game draws them
"""

# v3.59 GT359: across heights: a warp up a level, one down, a room where none was proven (the flat warp), the room line's
# up / down counts, the map's levels
V359GT = V333_END + """10:00:00.200 ghost teleport: in (no exe patch but the clean fade's call 004EF905; 35 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u in the open (none past collision), else up to 800 u ahead the way she faces, through walls on (onto floor a route of the room reaches), facing up / down the stairs: up / down a level within 1700 u (onto floor walkable from where she stands), cooldown 0.0 s; every landing proven (her body free, on the room's floor map); inside a wall after a warp: moved to the nearest proven floor; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.000 [v] ghost teleport: room 11:1: the floor map begins (a grid of 222 x 221 cells of 60 u on the room's box; 2 of 2 door(s) seeded, 0 without a floor there, 0 inside collision)
10:01:00.040 [v] ghost teleport: room 11:1: the floor map is finished: 9120 cell(s) a route of the room reaches, from 3 seed(s) (0 without a floor); 38.2 ms over 4 run(s); 0 seed(s) inside collision refused; levels: 6210 cell(s) over another floor's, 1 part(s) walkable apart of 3 seed(s)
10:01:00.004 [v] ghost teleport: Run + Action (Action last: its own use taken back; a later call-off keeps it): Richard's fade out (0.5 s), then up a level: 1680 u up, 520 u off her place
10:01:00.500 [v] ghost teleport: up a level: height (y) from 5120 to 3440 (1680 u up), 520 u off her place; candidates: 212 floor cell(s) 150 .. 1700 u above hers within 800 u, 1 tested (0 refused first); the floor the way she faces rises 160 u in 400 u; proven: her body free, on the room's floor map, walkable from where she stood: from (-1100, 300) to (-900, 780) (the fade began at (-1100, 300)); cooldown 0.0 s (warp 1; same room: 2 door line(s), box in)
10:01:03.500 [v] ghost teleport: down a level: height (y) from 3440 to 4720 (1280 u down), 40 u off her place; candidates: 98 floor cell(s) 150 .. 1700 u below hers within 800 u, 3 tested (2 refused first); the floor the way she faces falls 120 u in 400 u; proven: her body free, on the room's floor map, walkable from where she stood: from (-900, 780) to (-920, 760) (the fade began at (-900, 780)); cooldown 0.0 s (warp 2; same room: 2 door line(s), box in)
10:01:05.000 [v] ghost teleport: room 11:1 left: 0 warp(s) (0 through walls, 0 behind the enemy she faces, 0 ahead), 0 refused; 2 Action / Check press(es) taken back in fade-outs; 0 enemy(ies) in the cone skipped behind collision in 0 try(ies); 0 time(s) freed from a wall; 1 up a level, 1 down a level; floor map 9120 cell(s), finished, 38.2 ms over 4 run(s)
10:01:06.000 [v] ghost teleport: room 5:3: no landing on another level is proven here (up a level (the floor the way she faces rises 120 u in 400 u): 40 floor cell(s) 150 .. 1700 u above hers within 800 u on the room's floor map (310 level cell(s) in it), tested no route of the room reaches it 24): the flat warp
10:01:06.500 [v] ghost teleport: ahead 700 u the way she faces (no standing enemy she faces within 5000 u; try 2 of 7, floor +0 u of hers, proven: her body free, on the room's floor map): from (0, 0) to (0, 700) (the fade began at (0, 0)); cooldown 0.0 s (warp 3; same room: 5 door line(s), box in)
10:01:08.000 [v] ghost teleport: room 5:3 left: 1 warp(s) (0 through walls, 0 behind the enemy she faces, 1 ahead), 0 refused; 1 Action / Check press(es) taken back in fade-outs; 0 enemy(ies) in the cone skipped behind collision in 0 try(ies); 0 time(s) freed from a wall; 0 up a level, 0 down a level; floor map 1400 cell(s), finished, 2.0 ms over 1 run(s)
"""

# v3.60 GT360: Ghost Teleport onto the stairs (a warp onto a step up and one down, a room where the walk met steps but none
# was proven, the room lines' count, and a through-wall warp onto a step)
V360GT = V333_END + """10:00:00.200 ghost teleport: in (no exe patch but the clean fade's call 004EF905; 35 game functions checked), [Gameplay] GhostTeleport On; Run + Action together (within 80 ms): behind the standing enemy she faces (+-35 degrees) within 5000 u in the open (none past collision), else up to 800 u ahead the way she faces, through walls on (onto floor a route of the room reaches), facing up / down the stairs: up / down a level within 1700 u (onto floor walkable from where she stands); onto the stairs on (a step or a ramp along her way, walked by her own rules, or past a wall within 400 u of her floor; room to stand 20 u on a step), cooldown 0.0 s; every landing proven (her body free, on the room's floor map); inside a wall after a warp: moved to the nearest proven floor; held: the next warp once she has faded in; never across or into a walk-in event zone; Richard's transition: his warp sound 0xEC86 on, his see-through fade (0.5 s out, 0.5 s in) on her model in
10:01:00.000 [v] ghost teleport: room 5:6: the floor map begins (a grid of 22 x 43 cells of 60 u on the room's box; 4 of 4 door(s) seeded, 0 without a floor there, 0 inside collision)
10:01:00.004 [v] ghost teleport: Run + Action (Action last: its own use taken back; a later call-off keeps it): Richard's fade out (0.5 s), then 780 u ahead the way she faces, onto the stairs (320 u up)
10:01:00.500 [v] ghost teleport: onto the stairs: 780 u the way she faces (straight ahead), 320 u up (height (y) from 0 to -320); walked by her own rules up to 800 u (the floor rises 320 u at most), 26 step(s) off her level, 1 tested (0 refused first); proven: her body free, on the room's floor map, room to stand on the step (20 u): from (123, 822) to (123, 42) (the fade began at (123, 822)); cooldown 0.0 s (warp 1; same room: 4 door line(s), box in)
10:01:02.500 [v] ghost teleport: onto the stairs: 600 u the way she faces (-10 degrees off), 240 u down (height (y) from -320 to -80); walked by her own rules up to 640 u (the floor falls 280 u at most), 18 step(s) off her level, 3 tested (2 refused first); proven: her body free, on the room's floor map: from (123, 42) to (20, 632) (the fade began at (123, 42)); cooldown 0.0 s (warp 2; same room: 4 door line(s), box in)
10:01:04.000 [v] ghost teleport: through 320 u the way she faces (+20 degrees off; the obstacle from 120 u, 3 spot(s) past it refused first; her body free, on the room's floor map, floor -240 u of hers, onto a step): from (20, 632) to (300, 700) (the fade began at (20, 632)); cooldown 0.0 s (warp 3; same room: 4 door line(s), box in)
10:01:05.000 [v] ghost teleport: room 5:6 left: 1 warp(s) (1 through walls, 0 behind the enemy she faces, 0 ahead), 0 refused; 3 Action / Check press(es) taken back in fade-outs; 0 enemy(ies) in the cone skipped behind collision in 0 try(ies); 0 time(s) freed from a wall; 0 up a level, 0 down a level; 2 onto the stairs; floor map 780 cell(s), finished, 3.4 ms over 1 run(s)
10:01:06.000 [v] ghost teleport: room 5:5: no landing on the stairs is proven here (onto the stairs: 12 step(s) off her level walked within 400 u (the floor rises 160 u at most), tested 12: an event's trigger zone on the way 12): the warps through walls / ahead
10:01:08.000 [v] ghost teleport: room 5:5 left: 0 warp(s) (0 through walls, 0 behind the enemy she faces, 0 ahead), 1 refused (ahead 1); 1 Action / Check press(es) taken back in fade-outs; 0 enemy(ies) in the cone skipped behind collision in 0 try(ies); 0 time(s) freed from a wall; 0 up a level, 0 down a level; 0 onto the stairs; floor map 579 cell(s), finished, 0.9 ms over 1 run(s)
"""
# v3.61 GX361: a warp down over the edge she faces, a room where none was proven over an edge, and a warp up a flight
V361GX = V360GT + """10:02:00.000 [v] ghost teleport: Run + Action (Action last: its own use taken back; a later call-off keeps it): Richard's fade out (0.5 s), then down a level: 1504 u down, 300 u off her place, over the edge she faces
10:02:00.500 [v] ghost teleport: down a level: height (y) from -1600 to -96 (1504 u down), 300 u off her place; candidates: 40 floor cell(s) 150 .. 1700 u below hers within 800 u, 1 tested (0 refused first); over the edge she faces (a void from 220 u ahead, 270 u of it read, over a floor 1504 u below); proven: her body free, on the room's floor map, walkable from where she stood: from (520, -200) to (530, 100) (the fade began at (520, -200)); cooldown 0.0 s (warp 9; same room: 4 door line(s), box in)
10:02:03.000 [v] ghost teleport: up a level: height (y) from -96 to -1600 (1504 u up), 689 u off her place; candidates: 71 floor cell(s) 150 .. 1700 u above hers within 800 u, 1 tested (0 refused first); the floor the way she faces rises 192 u in 400 u; proven: her body free, on the room's floor map, walkable from where she stood: from (794, 432) to (520, -200) (the fade began at (826, 594)); cooldown 0.0 s (warp 10; same room: 4 door line(s), box in)
10:02:05.000 [v] ghost teleport: room 5:17: no landing on another level is proven here (down a level (over the edge she faces (a void from 160 u ahead, 120 u of it read, over a floor 416 u below, her own level again 400 u ahead: a gap, after the flat warps)): 12 floor cell(s) 150 .. 1700 u below hers within 400 u on the room's floor map (318 level cell(s) in it), tested apart 12): the flat warp
"""
FI_INSTALL361 = FI_INSTALL360.replace("(a void, a swirl, falling rings, a lip, wisps, embers, spirit threads)", "(v3.61: a filled dark disc, "
                                      "no hole and no ring, its tendrils and the victims' spirit threads rising out of it)")
FI_INSTALL361B = FI_INSTALL360.replace("(a void, a swirl, falling rings,", "(v3.61: v3.60's open gate: a void, a swirl, falling rings,")


# v3.61 FR361: the lead-in across a cut (the start line's state, a cut that moved on, one that held, the end line's
# counts), the stairs site and its room lines (one past the game's 40 u), the Typewriter's pace (table, voice, estimate)
V361FR = V333_END + """10:00:01.000 frame rate: cut-scenes at the gameplay rate; Room 302's window view at the gameplay rate, its peephole / door-scope / hole views at the gameplay rate (hidden [Window] CutsceneRate / ViewRate; v3.59: the stream frame follows real time, camera cuts are shown at their stock moment; 48 window view sites and 6 caves; v3.61: the old shot moves on up to each cut)
10:00:01.001 true 60: 1/1 stairs site follows the rate (the player's drawn-height smoother 0x530C60: its gain 0.10 a tick at 30, 0.0513 / 0.0260 / 0.0174 at 60 / 120 / 180 with the table's 0.9^s, the stock 30 Hz response; v3.61 FR361)
10:01:00.000 frame rate: 120 in a cut-scene (scene 45; v3.59 [Window] CutsceneRate=1)
10:01:03.000 [v] frame rate: cut-scene frame 209 -> 210: a camera cut (the camera moved 3203 u, turned 14.1 deg, its view angle 0 %; an actor moved 1 u): no in-between pictures across it; v3.61: the old shot moves on up to the cut
10:01:04.000 [v] frame rate: cut-scene frame 273 -> 274: a camera cut (the camera moved 4098 u, turned 47.6 deg, its view angle 11 %; an actor moved 10862 u): no in-between pictures across it; v3.61: the old shot holds (no block before it kept)
10:01:05.000 [v] subtitles: Typewriter: 42 letter(s), on screen 3.0 s (the scene's subtitle table): 42 a second, whole after 1.00 s (v3.61; v3.60: 14, 3.00 s)
10:01:40.000 frame rate: the cut-scene at 120 ended after 40.0 s: 2 camera cut(s) and 0 actor jump(s) shown at their stock moment; the stream +0 ms against real time; v3.61: the old shot moved on up to 1 of them, held before 1
10:02:00.000 [v] subtitles: Typewriter: 30 letter(s), on screen 9.0 s (its voice list): 14 a second, whole after 2.14 s (v3.61; v3.60: 14, 2.14 s)
10:02:10.000 [v] subtitles: Typewriter: 20 letter(s), on screen 0.0 s (estimated from its length): 40 a second, whole after 0.50 s (v3.61; v3.60: 14, 1.43 s)
10:03:00.000 [v] frame rate: stairs: stage 5 room 06: the player's drawn height dipped at most 31 u (220 frame(s) over 8 u) at 180 (the game's limit 40 at every rate; v3.61 FR361: the smoother's gain follows the rate)
10:04:00.000 [v] frame rate: stairs: stage 2 room 03: the player's drawn height dipped at most 172 u (900 frame(s) over 8 u) at 180 (the game's limit 40 at every rate; v3.61 FR361: the smoother's gain NOT in)
"""
V361FR_OFF = V333_END + """10:00:01.000 frame rate: cut-scenes at the gameplay rate; Room 302's window view at the gameplay rate, its peephole / door-scope / hole views at the gameplay rate (hidden [Window] CutsceneRate / ViewRate; v3.59: the stream frame follows real time, camera cuts are shown at their stock moment; 48 window view sites and 6 caves; v3.61: the old shot holds before a cut as v3.59, hidden CutsceneCutLead=0)
10:00:01.001 true 60: the stairs site waits for the table's 00530CA2 row, which is not in: both stay at their 30 Hz values
"""


def test_fr361():
    s, r = run(V361FR)
    cr = [x for x in r.splitlines() if x.startswith('  cut-scene rate: ')]
    fr = [x for x in r.splitlines() if x.startswith('  frame rate v3.61: ')]
    check(s.cr == ('fast', 'fast', 'fast', 48, 6) and s.cr_lead == 'on' and s.cr_leads == [1, 1] and s.cr_cuts == [2, 0] and
          s.cr_cut_holds == {'no block before it kept': 1} and len(s.cr_ends) == 1 and s.cr_ends[0][1:] == ('cut-scene', 120, 40.0, 2, 0, 0),
          'v3.61 FR361: the lead-in lines read (%r %r %r %r %r)' % (s.cr, s.cr_lead, s.cr_leads, s.cr_cut_holds, s.cr_ends))
    check(len(cr) == 1 and 'v3.61 lead-in on: the old shot moved on up to 1 cut(s), held before 1 (no block before it kept 1)' in cr[0],
          'v3.61 FR361: the cut-scene summary (%r)' % cr)
    check(s.t60s == (1, 1) and len(s.t60s_rooms) == 2 and s.t60s_rooms[0][1:] == ('5', '06', 31, 220, 180) and
          [x[2] for x in s.subt] == ["the scene's subtitle table", 'its voice list', 'estimated from its length'],
          'v3.61 FR361: the stairs and Typewriter lines read (%r %r %r)' % (s.t60s, s.t60s_rooms, s.subt))
    check(len(fr) == 1 and 'stairs site 1/1' in fr[0] and 'the deepest dip 172 u in 2:03 at 180' in fr[0] and
          "CHECK: 1 room(s) dipped past the game's 40 u" in fr[0] and 'Typewriter: 3 line(s)' in fr[0] and
          'the slowest 14 a second, whole after 2.14 s at most' in fr[0] and 'whole after more than a third' not in fr[0],
          'v3.61 FR361: the summary line (%r)' % fr)
    check(not [v for v in s.warnings.values() if 'stairs' in v[3] or 'Typewriter' in v[3] or 'old shot' in v[3]],
          'v3.61 FR361: none of the working lines a warning')
    s, r = run(V361FR_OFF)
    fr = [x for x in r.splitlines() if x.startswith('  frame rate v3.61: ')]
    check(s.cr_lead == 'off' and s.t60s == ('NOT', 'the table row 00530CA2') and len(fr) == 1 and 'stairs site NOT in' in fr[0],
          'v3.61 FR361: the lead-in off, the stairs site not in (%r %r %r)' % (s.cr_lead, s.t60s, fr))
    s, r = run(V359FR)
    check(s.cr_lead is None and 'v3.61 lead-in' not in r and 'frame rate v3.61' not in r, 'v3.61 FR361: a v3.60 log reads as before')



# v3.62 FR362: a cut pair judged at its first picture (the start line's states, a cut first drawn before its frame, an actor
# put elsewhere by its own motion, the end line's counts and longest tick), the drawn height's follow while running and the
# stairs line's trailing figures; a v3.61 log reads as before
V362FR = V333_END + """10:00:01.000 frame rate: cut-scenes at the gameplay rate; Room 302's window view at the gameplay rate, its peephole / door-scope / hole views at the gameplay rate (hidden [Window] CutsceneRate / ViewRate; v3.59: the stream frame follows real time, camera cuts are shown at their stock moment; 48 window view sites and 6 caves; v3.61: the old shot moves on up to each cut; v3.62: a pair judged at its first picture, actors put elsewhere also by their own motion)
10:00:01.001 true 60: 1/1 stairs site follows the rate (the player's drawn-height smoother 0x530C60: its gain 0.10 a tick at 30, 0.0513 / 0.0260 / 0.0174 at 60 / 120 / 180 with the table's 0.9^s, the stock 30 Hz response; v3.61 FR361)
10:00:01.002 true 60: the drawn height follows the steps at its 30 Hz speed while running (0x534E78: k = run x forward x rate / 30; up to 560 u/s at every rate, v3.61: 420 / 350 / 327 at 60 / 120 / 180; v3.62 FR362)
10:01:00.000 frame rate: 60 in a cut-scene (scene 45; v3.59 [Window] CutsceneRate=1)
10:01:03.000 [v] frame rate: cut-scene frame 822 -> 823: an actor put elsewhere (by its own motion) (the camera moved 1 u, turned 0.0 deg, its view angle 0 %; an actor moved 212 u): no in-between pictures across it; v3.61: the old shot moves on up to the cut; v3.62: first drawn at t +0.312, the lead carries the camera 0.0 u / 0.00 deg, 0 actor(s) held where they are
10:01:04.000 [v] frame rate: cut-scene frame 1723 -> 1724: a camera cut (the camera moved 5040 u, turned 150.0 deg, its view angle 34 %; an actor moved 37761 u): no in-between pictures across it; v3.61: the old shot moves on up to the cut; v3.62: first drawn at t -0.004, the lead carries the camera 2.3 u / 0.10 deg, 1 actor(s) held where they are
10:02:19.000 frame rate: the cut-scene at 60 ended after 79.0 s: 1 camera cut(s) and 1 actor jump(s) shown at their stock moment; the stream +0 ms against real time; v3.61: the old shot moved on up to 2 of them, held before 0; v3.62: 3 picture(s) of a cut before its frame kept on the old shot, 1 actor jump(s) by their own motion, 1 actor(s) held in a lead; the longest tick 141.3 ms, the stream at most 22 ms behind
10:03:00.000 [v] frame rate: stairs: stage 5 room 06: the player's drawn height dipped at most 3 u (0 frame(s) over 8 u) at 180 (the game's limit 40 at every rate; v3.61 FR361: the smoother's gain follows the rate); v3.62: it trailed the steps by at most 37 u (12 frame(s) over 24 u), 1 snap(s) (its follow while running follows the rate)
"""
V362FR_OFF = V333_END + """10:00:01.000 frame rate: cut-scenes at the gameplay rate; Room 302's window view at the gameplay rate, its peephole / door-scope / hole views at the gameplay rate (hidden [Window] CutsceneRate / ViewRate; v3.59: the stream frame follows real time, camera cuts are shown at their stock moment; 48 window view sites and 6 caves; v3.61: the old shot moves on up to each cut; v3.62: a pair judged from t > 0 as v3.61 (hidden CutsceneCutFirst=0), actors put elsewhere over 250 u only as v3.61 (hidden CutsceneCutRel=0))
10:00:01.002 true 60: the running height follow site is off (hidden [Window] StairsRunRate=0): it follows at 30 / N of its stock speed while running (327 u/s at 180, 560 at 30)
"""


# v3.63.3 RD3633: the radio's stream clock: the install line, two [v] run lines (one in time, one of v3.63.2's kind: the
# clock 6 x ahead), the off line and the not-stock line (a warning)
V3633RD = V333_END + """10:00:01.003 true 60: the stream clock follows real time (0x410937: 30 / rate of a 30 Hz tick a tick, the stock +1 at 30; Room 302's radio broadcasts and their subtitles play their whole length at every rate, v3.63.2: 1 / 2, 1 / 4, 1 / 6 at 60 / 120 / 180; v3.63.3 RD3633)
10:05:00.000 [v] frame rate: stream clock: kind 0 played 28.3 s by its clock, 28.3 s of real time at 180 (v3.63.3 RD3633: the radio's subtitles and its stop follow this clock)
10:06:00.000 [v] frame rate: stream clock: kind 1 played 30.0 s by its clock, 5.0 s of real time at 180 (v3.63.3 RD3633: the radio's subtitles and its stop follow this clock)
"""
V3633RD_OFF = V333_END + """10:00:01.003 true 60: the radio's stream clock is off (hidden [Window] StreamClockRate=0): it counts ticks, so the radio's broadcasts stop after 30 / N of their length (1 / 6 at 180)
"""
V3633RD_BAD = V333_END + """10:00:01.003 true 60: 00410937 (the stream clock's count, SndMgr::FrameUpdate) is not stock: left (the radio's broadcasts stop after 30 / N of their length)
"""


def test_rd3633():
    s, r = run(V3633RD)
    rd = [x for x in r.splitlines() if x.startswith('  frame rate v3.63.3: ')]
    check(s.rdclock == 'in' and s.rd_runs == [('10:05:00', 0, 28.3, 28.3, 180), ('10:06:00', 1, 30.0, 5.0, 180)] and len(rd) == 1 and
          'stream clock in; 2 stream run(s), the longest 28.3 s by its clock / 28.3 s real at 180 [10:05:00]' in rd[0] and
          'CHECK: 1 run(s) whose clock ran ahead of real time (first 30.0 s against 5.0 at 180 [10:06:00]' in rd[0],
          'v3.63.3 RD3633: the clock lines read (%r %r %r)' % (s.rdclock, s.rd_runs, rd))
    check(not [v for v in s.warnings.values() if 'stream clock' in v[3]], 'v3.63.3 RD3633: the working lines are no warning')
    s, r = run(V3633RD_OFF)
    rd = [x for x in r.splitlines() if x.startswith('  frame rate v3.63.3: ')]
    check(s.rdclock == ('NOT', 'StreamClockRate=0') and len(rd) == 1 and 'stream clock NOT in (StreamClockRate=0)' in rd[0],
          'v3.63.3 RD3633: switched off (%r %r)' % (s.rdclock, rd))
    s, r = run(V3633RD_BAD)
    check(s.rdclock == ('NOT', '00410937') and len([v for v in s.warnings.values() if '00410937' in v[3]]) == 1,
          'v3.63.3 RD3633: the site not stock is a warning (%r)' % (s.rdclock,))
    s0, r0 = run(V333_END)
    check(s0.rdclock is None and 'frame rate v3.63.3' not in r0, 'v3.63.3 RD3633: none of its lines, no line')


def test_fr362():
    s, r = run(V362FR)
    cr = [x for x in r.splitlines() if x.startswith('  cut-scene rate: ')]
    fr = [x for x in r.splitlines() if x.startswith('  frame rate v3.62: ')]
    check(s.cr_lead == 'on' and s.cr62 == ('first', 'own motion') and s.cr_leads == [2, 0] and s.cr_cuts == [1, 1] and
          s.cr62_cuts == [1, 1] and abs(s.cr62_lead - 2.3) < 1e-6 and len(s.cr62_ends) == 1 and s.cr62_ends[0][1:] == (3, 1, 1, 141.3, 22),
          'v3.62 FR362: the cut lines read (%r %r %r %r %r %r)' % (s.cr62, s.cr_leads, s.cr_cuts, s.cr62_cuts, s.cr62_lead, s.cr62_ends))
    check(len(cr) == 1 and 'v3.62: pairs judged first, actors own motion, 3 early picture(s) kept on the old shot, 1 own-motion jump(s), '
          '1 actor(s) held in leads, the longest tick 141.3 ms [10:02:19], the stream at most 22 ms behind' in cr[0] and
          'CHECK: a tick over 100 ms in a scene' in cr[0] and '1 cut(s) first drawn before their frame, 1 own-motion line(s), the largest '
          'camera lead 2.3 u' in cr[0], 'v3.62 FR362: the cut-scene summary (%r)' % cr)
    check(s.strrun == 'in' and len(s.str_rooms) == 1 and s.str_rooms[0][1:] == ('5', '06', 37, 12, 1, 180) and len(fr) == 1 and
          'running follow site in; stairs: the drawn height trailed at most 37 u in 5:06 at 180 [10:03:00], 1 snap(s) in 1 room line(s)' in fr[0],
          'v3.62 FR362: the follow site and the stairs line (%r %r %r)' % (s.strrun, s.str_rooms, fr))
    check(not [v for v in s.warnings.values() if 'stairs' in v[3] or 'old shot' in v[3] or 'drawn height' in v[3]],
          'v3.62 FR362: none of the working lines a warning')
    s, r = run(V362FR_OFF)
    fr = [x for x in r.splitlines() if x.startswith('  frame rate v3.62: ')]
    check(s.cr62 == ('v3.61', 'v3.61') and s.strrun == ('NOT', 'StairsRunRate=0') and len(fr) == 1 and 'running follow site NOT in' in fr[0],
          'v3.62 FR362: both switched off (%r %r %r)' % (s.cr62, s.strrun, fr))
    s, r = run(V361FR)
    check(s.cr62 is None and s.strrun is None and not s.cr62_ends and 'v3.62' not in r and s.cr_leads == [1, 1],
          'v3.62 FR362: a v3.61 log reads as before')

# v3.65 RZ365R: W-R's lines in the formats randomizer.inc / wtstore.inc write (the v3.65 start line, the hidden keys, the
# migrations of v3.64's Items / Room302 and the retired Specials, a New Game seed, Roll Now, the new rows' changes, the
# weight store's start / write / Roll Weights / split / session lines, a weights ANOMALY)
V365RZ = """10:00:00.040 randomizer: [Randomizer] Items=Shuffle (v3.64) is Items=Same World now (Shuffle gave this world's items: Same World draws them by the Item Types weights): migrated once
10:00:00.041 randomizer: [Randomizer] Specials=Off is retired (v3.65: Holy Candles, Saint Medallions and Swords of Obedience are Item Types weights now; 0 % keeps one out of the draw): the key removed once
10:00:00.042 randomizer: [Randomizer] Room302=Random (v3.64) is IncludeRoom=On now (Room 302's pickups are drawn with the Items value): migrated once
10:00:00.043 randomizer: [Randomizer] OneWeaponWeapons "maybe" is not Off / On: Off (the default)
10:00:00.044 weights: [RandomizerEnemies] GumHead without GumHead2: split half / half with the Thief Gum Head
10:00:00.045 weights: [RandomizerEnemies] written (the pre-release keys migrated once): GumHead 6.53 -> 3.27, GumHead2 6.53 -> 3.26
10:00:00.046 weights: Item Types [RandomizerItems]: the defaults; legacy draw no: Items is not All Worlds; top: Drink 21.2 %, PistolAmmo 21.2 %
10:00:00.047 weights: Enemy Types [RandomizerEnemies]: your own; legacy draw no: the shares are not all equal (nor L_enemy); top: Hummer 6.6 %
10:00:00.048 weights: Supply Weights [SupplyWeights]: the defaults; legacy draw yes (v3.64's drops); top: Drink 31.8 %
10:00:00.050 randomizer: [Randomizer] Items Same World, IncludeRoom On, Reroll Off, OneWeaponWeapons Off, Seed 123456; self-check: 137 plain pickup(s) and 27 weapon spot(s) in 17 script(s) (stock 137 / 27): the stock scripts; 19 weapons may move; applied at each room load through 004F0AF8 (patch-and-restore of the item and record words, no exe patch)
10:00:00.051 randomizer: hidden keys: RerollSpread 3, WeaponSpotShare 50, Trace 0, NewGameSeed 1 (a New Game rolls a fresh seed at its first room load; a load never does); the game mode is read in a game only (0x13D1AA0 while 0x1236D4C is 6; One Weapon games keep weapons out while OneWeaponWeapons is Off)
10:00:05.000 randomizer: New Game: a fresh seed 777 (was 123456; saved): this game's draws come from it (stage 1 room 2)
10:01:00.000 randomizer: Roll Now: seed 888 (was 777; saved; applies at the next room load)
10:01:01.000 randomizer: IncludeRoom Off (was On; applies at the next room load)
10:01:02.000 randomizer: OneWeaponWeapons On (was Off; applies at the next room load and the next drop; only a One Weapon game reads it)
10:01:03.000 randomizer: Reroll By World (was Off; applies at the next room load)
10:01:04.000 weights: Roll Weights: Item Types rolled over its 28 entries that are on (entropy 0123456789ABCDEF; zeros stay zero): Kit 9.1 %
10:01:04.001 weights: [RandomizerItems] written (Roll Weights): Drink 21.21 -> 3.4 (+27 more)
10:01:05.000 weights: [SupplyWeights] written (an edit settled): Drink 31.81 -> 41.81, PistolAmmo 31.81 -> 26.81
10:01:06.000 ANOMALY: weights: Enemy Types: the menu's eligible test faulted (code C0000005): every row shown live
10:02:00.000 randomizer: [Randomizer] IncludeRoom read again: On (applies at the next room load)
10:09:00.000 weights: session: Item Types: 0 edit(s), 1 Roll Weights, 1 write(s); drawn by weight: 40 draw(s): Drink 9 (22.5 % drawn, 21.2 % expected)
10:09:00.001 weights: session: Supply Weights: 3 edit(s), 1 write(s) (SOME NOT SAVED); drawn by weight: 0 draw(s)
"""


def test_rz365r():  # v3.65 RZ365R
    s, r = run(V333_END + V365RZ)
    check(s.rz and s.rz[0] == 'Same World' and s.rz[1] == 'retired' and s.rz[2] == 'On' and s.rz[8] == 'Off' and s.rz[3] == 123456
          and s.rz[4] == 137 and s.rz_v365 == 'Off', 'v3.65 RZ365R: the v3.65 start line (%r)' % (s.rz,))
    check(s.rz_hidden == (3, 50, 0, 1) and s.rz_newgames == 1, 'v3.65 RZ365R: hidden keys, one New Game seed')
    check([m[1] for m in s.rz_migs] == ['Items', 'Specials', 'Room302'] and s.rz_migs[0][4] == 'Same World' and
          s.rz_migs[1][3] == 'retired' and s.rz_migs[2][3:5] == ('IncludeRoom', 'On'), 'v3.65 RZ365R: the migrations (%r)' % s.rz_migs)
    check([b[0] for b in s.rz_bad] == ['OneWeaponWeapons'], 'v3.65 RZ365R: an unknown OneWeaponWeapons value (%r)' % s.rz_bad)
    check([(k, v, f) for _, k, v, f in s.rz_sets] == [('Seed', '777', 'New Game'), ('Seed', '888', 'Roll Now: seed'),
                                                      ('IncludeRoom', 'Off', 'On'), ('OneWeaponWeapons', 'On', 'Off'),
                                                      ('Reroll', 'By World', 'Off'), ('IncludeRoom', 'On', '[Randomizer] read again')],
          'v3.65 RZ365R: the changes (%r)' % s.rz_sets)
    rl = [x for x in r.splitlines() if x.startswith('  randomizer: ')]
    check(len(rl) == 1 and 'Items Same World (Special Items retired, Include Room On, Reroll Off, seed 123456)' in rl[0] and
          'One Weapon Mode Off' in rl[0] and 'NewGameSeed 1' in rl[0] and '1 New Game seed(s)' in rl[0] and
          'old keys: Items=Shuffle -> Items=Same World' in rl[0], 'v3.65 RZ365R: the randomizer line (%r)' % rl)
    check(s.wt['Item Types'] == ('RandomizerItems', 'the defaults', 'no') and s.wt['Supply Weights'][2] == 'yes' and
          s.wt_splits == ['GumHead'] and len(s.wt_writes) == 3 and len(s.wt_rolls) == 1 and s.wt_rolls[0][2] == 28 and
          s.wt_anom == 1 and len(s.wt_sess) == 2 and s.wt_sess[1][4] and s.wt_sess[0][5] == 40, 'v3.65 RZ365R: the weights lines')
    wl = [x for x in r.splitlines() if x.startswith('  weights: ')]
    check(len(wl) == 1 and 'pre-release keys migrated: GumHead' in wl[0] and '3 write(s)' in wl[0] and '1 Roll Weights' in wl[0]
          and '1 ANOMALY line(s)' in wl[0] and 'Supply Weights 3 edit(s) 0 draw(s) NOT SAVED' in wl[0],
          'v3.65 RZ365R: the weights line (%r)' % wl)
    s0, r0 = run(V333_END)
    check(not s0.wt and '  weights: ' not in r0, 'v3.65 RZ365R: none of its lines, no line')
    s2, r2 = run(V348RZ)
    check(s2.rz and s2.rz_v365 is None and 'Keep Specials Off' in r2, 'v3.65 RZ365R: a v3.48 start line still reads as before')
# v3.65 RZ365B: Item Types' lines (randomizer.inc RzPlanLog / RzBeforeScriptC / RzItemsRoomLine / RzSessionLine)
V365RZB = """10:00:05.000 randomizer: the first room load through 004F0AF8 (stage 2 room 1): Items Same World
10:00:05.001 randomizer: stage 2 visit 0: Same World (weighted), 5 of 12 pickup(s) in the pool (7 weapon spot(s)), 4 changed (seed 123456, Include Room On, Reroll By Room, world visit 1, game mode 1, weapons out); Holy Candle 0 (stock 0), Saint Medallion 1 (stock 1), Sword of Obedience 0 (stock 0), weapons 0 (stock 0)
10:00:05.002 randomizer: stage 2 visit 0: kept out of the pool: 7 of the Subway's one-choice row (game mode 1), 0 weapon spot(s) (One Weapon: OneWeaponWeapons Off)
10:00:05.003 randomizer: room 2:1 (#1): game mode 1: the Subway's one-choice row kept out of the pool (7 pickup(s) keep their items)
10:00:06.000 randomizer: room 2:5 (#1): 1 weapon spot(s) kept stock (One Weapon: OneWeaponWeapons Off)
10:00:06.001 randomizer: room 2:5 (visit 0, #1): 1 of 2 pickup(s) changed, 0 weapon(s) (Items Same World)
10:00:06.002 randomizer: item types: room 2:5 (#1): weighted, weights K 1A2B3C4D rerolled, eligible 7, excluded world 18 / owned 0 / fit 0 / One Weapon 19 / never placeable 0; top: Drink 30.1 %, PistolAmmo 29.0 %, Kit 18.4 %, Candle 9.2 %, Sword 4.4 %
10:00:06.003 [v] randomizer: room 2:5: bit 63 Pistol Bullets -> Holy Candle (9.2 %); bit 4 Nutrition Drink (kept) (30.1 %)
10:00:30.000 randomizer: stage 3 visit 1: All Worlds (legacy), 18 of 18 pickup(s) in the pool (1 weapon spot(s)), 15 changed (seed 123456, Include Room Off, Reroll Off, world visit 0, game mode 0); Holy Candle 2 (stock 3), Saint Medallion 1 (stock 1), Sword of Obedience 0 (stock 1), weapons 2 (stock 1); fewer Swords of Obedience than the stock (no guarantee); SOME SLOTS KEPT THEIR ITEM (nothing eligible fitted)
10:00:31.000 randomizer: room 3:4 (visit 1, #2): 3 of 4 pickup(s) changed, 1 weapon(s) (Items All Worlds)
10:00:31.001 randomizer: item types: room 3:4 (#2): legacy (v3.64's draw), weights K 00000000, eligible 0, excluded world 0 / owned 0 / fit 0 / One Weapon 0 / never placeable 0; top: none (every pooled slot keeps its item)
10:09:00.000 randomizer: session: Items All Worlds (seed 123456, Include Room Off, Reroll Off): 40 room load(s), 2 with pickups in the pool, 4 pickup(s) changed, 1 weapon(s) placed, 2 plan(s), 0 word(s) left as found
10:09:00.001 randomizer: item types session: 6 slot(s) at room loads (4 by the legacy draw), 5 drawn, 1 kept their item (nothing eligible); drawn vs asked: Drink 2 (33.3 %, asked 30.1 %), Kit 1 (16.7 %, asked 18.4 %)
"""

# v3.66 WP366: the Water Prison peep's round hole, the bloom sky guard, the Wide Art census dump / pins / grid key
V366WP = """10:00:01.000 post effects: in place (drawn in the scene pass before the filter; device reset 00402DF4 hooked); Bloom High, Colour Grading Off, Otherworld Lens Off (the lens at 70 % while a ghost or haunting is in the room, full halfway into its aura)
10:00:02.000 wide art: pack D:\\game\\SH4Refined\\widescreen: 48 picture(s) listed, 48 with their file; drawn as one wider picture, black where a picture has none; 4:3 clip on; 3 pinned (the title / Options / Load Game arts: read now, kept loaded); DXT originals read; census dump ON ([Window] WideArtDump=1)
10:00:02.100 wide art: 2fa80955ef5651ca (map) ready: 1366x512 (the original 512x512 DXT3 at column 427) as a 2048x512 texture, 4.0 MB, 35 ms after it was first seen
10:00:02.200 menus wide: the title / Options backdrop (from 00553286) at 5120x1440: black sides (left and right), the edge band 41 of 512 (key 038ac0584929d18d: its art is loading)
10:00:03.000 wide art: dump: 14bcc49e502e3714 (00507CF4) written (1 of this start)
10:00:03.100 wide art: dump: 1695c4b0e19b55e9 (0052718A) written (2 of this start)
10:00:04.000 wide art: 9c4aa3cee7cc87d6 (cordmz) waits: all 5 texture slots hold pinned pictures (black sides for it meanwhile)
10:01:00.000 window views: Water Prison peep: the mask spans x 1427..3693 px of 5120 (y -504..1944 of 1440); black beyond: 1429 | 1429 px (0 | 0)
10:01:30.000 window views: Water Prison peep: the mask spans x -108..2028 px of 1920 (y -378..1458 of 1080); black beyond: 0 | 0 px (0 | 0)
10:02:00.000 [v] post effects: bloom sky guard: room 4:1F fog (240,240,236): bloom High threshold 0.32 -> 1.00, strength 1.20 -> 0.60
10:02:30.000 [v] post effects: bloom sky guard: room 4:1E fog (130,130,130): bloom High threshold 0.32 -> 0.57, strength 1.20 -> 1.11
"""


def test_wp366():
    s, r = run(V333_END + V366WP)
    check([p[1:] for p in s.vw_peeps] == [('5120x1440', '1429 | 1429 (0 | 0)'), ('1920x1080', '0 | 0 (0 | 0)')] and s.vw is None,
          'v3.66 WP366: the peep lines parse and are not taken for the install line (%r %r)' % (s.vw_peeps, s.vw))
    check('2 Water Prison peep(s), black beyond the mask: 0 | 0 (0 | 0) at 1920x1080, 1429 | 1429 (0 | 0) at 5120x1440' in r,
          'v3.66 WP366: the peep summary')
    check([x[1:] for x in s.pp_sky] == [('4:1F', 'High', 0.32, 1.0, 1.2, 0.6), ('4:1E', 'High', 0.32, 0.57, 1.2, 1.11)],
          'v3.66 WP366: the sky guard lines (%r)' % (s.pp_sky,))
    check('bloom sky guard in 2 room(s): 4:1F High th 0.32->1.00 k 1.20->0.60, 4:1E High th 0.32->0.57 k 1.20->1.11' in r,
          'v3.66 WP366: the sky guard summary')
    check([d[1:] for d in s.wart_dumps] == [('14bcc49e502e3714', '00507CF4'), ('1695c4b0e19b55e9', '0052718A')] and
          'census dump: 2 picture(s) written (14bcc49e502e3714, 1695c4b0e19b55e9)' in r,
          'v3.66 WP366: the dump lines (%r)' % (s.wart_dumps,))
    check(len(s.wart_waits) == 1 and '1 WAITED for a slot (every slot pinned): cordmz' in r and
          'waits: all 5 texture slots' in str(s.warnings), 'v3.66 WP366: a wait is a warning')
    check(s.wart_pack and s.wart_pack[1] == 48 and s.wart_ready and s.wart_ready[0][1] == '2fa80955ef5651ca',
          'v3.66 WP366: the pack and DXT ready lines still parse (%r %r)' % (s.wart_pack, s.wart_ready))
    check(s.mw_seen and s.mw_seen[0][1] == 'the title / Options backdrop' and s.mw_seen[0][3] == 'black',
          'v3.66 WP366: the grid line with its key still parses (%r)' % (s.mw_seen,))


def test_rz365b():
    s, r = run(V333_END + V365RZB)
    print(r)
    check(s.rz_first == ('10:00:05', 2, 1, 'Same World'), 'v3.65 RZ365B: the first room load with Items Same World (%r)' % (s.rz_first,))
    check([p[1:4] + (p[4], p[6], p[10], p[11], p[12], p[14], p[15], p[16], p[17]) for p in s.rz_plans] ==
          [(2, 0, 'Same World weighted', 5, 4, 0, 0, 0, 7, 'By Room', 1, False),
           (3, 1, 'All Worlds legacy', 18, 15, 0, 1, 2, 1, 'Off', 0, False)],
          'v3.65 RZ365B: the plan lines parse into the v3.48 tuple (%r)' % (s.rz_plans,))
    r365 = s.rz365
    check(r365['plans_weighted'] == 1 and r365['plans_legacy'] == 1 and r365['mode1'] == 1 and r365['weapons_out'] == 1 and
          r365['kept_plans'] == 1 and r365['row_plan'] == 7 and r365['spots_plan'] == 0 and r365['row_rooms'] == 1 and
          r365['spots_rooms'] == 1 and r365['spots_kept'] == 1 and r365['rooms_weighted'] == 1 and r365['rooms_legacy'] == 1 and
          r365['rooms_rerolled'] == 1 and r365['rooms_none'] == 1, 'v3.65 RZ365B: the counts (%r)' % (r365,))
    check(s.rz_rooms['pooled'] == 2 and s.rz_rooms['changed'] == 4 and s.rz_lists == 1,
          'v3.65 RZ365B: the room lines with "Items Same World" / "All Worlds" parse (%r)' % (s.rz_rooms,))
    check(s.rz_sess is not None and s.rz_sess[2] == 'Off' and s.rz_sess[4:11] == ('Off', '40', '2', '4', '1', '2', '0') and
          s.rz365_sess == ('6', '4', '5', '1', 'Drink 2 (33.3 %, asked 30.1 %), Kit 1 (16.7 %, asked 18.4 %)'),
          'v3.65 RZ365B: the session lines (%r %r)' % (s.rz_sess, s.rz365_sess))
    check('item types: plans 1 legacy / 1 weighted (1 in game mode 1, 1 with weapons out, 1 with slots kept stock), rooms 1 legacy / '
          '1 weighted (1 rerolled, 1 with nothing eligible), kept out at room loads: the Subway row 1 time(s), 1 weapon spot(s) in 1 '
          'room load(s), last top: none (every pooled slot keeps its item); item types session: 6 slot(s) (4 legacy), 5 drawn, 1 kept; '
          'Drink 2 (33.3 %, asked 30.1 %), Kit 1 (16.7 %, asked 18.4 %)' in r and 'session: 40 room load(s), 2 pooled, 4 changed' in r,
          'v3.65 RZ365B: the summary')
    check(not [v for v in s.warnings.values() if 'randomizer' in v[3]], 'v3.65 RZ365B: no randomizer line left unread as a warning')
    # v3.65 FIX1 R4: the saves' seeds (randomizer.inc RzSeedOnSave / RzSeedOnLoad)
    t = V365RZB + ("10:00:10.000 [v] randomizer: a save keeps its seed 123456 (stage 2 room 5, game time 4000, key 0A1B2C3D)\n"
                   "10:00:11.000 randomizer: a load: this save's seed 777 back (was 123456; saved): its draws come from it (stage 2 room 5)\n"
                   "10:00:12.000 [v] randomizer: a load: this save's seed 777 is the seed in force\n"
                   "10:00:13.000 randomizer: a load: no seed kept for this save (stage 3 room 1, key 00000001; a save of v3.64 or older): "
                   "the seed 777 stays\n")
    s, r = run(V333_END + t)
    x = s.rz365
    check(x['seed_saves'] == 1 and x['seed_back'] == 1 and x['seed_same'] == 1 and x['seed_none'] == 1 and not x['seed_unsaved'] and
          "saves' seeds: 1 kept, 1 put back at a load (0 not written to the ini), 1 already in force, 1 load(s) without one" in r and
          not [v for v in s.warnings.values() if 'randomizer' in v[3]], 'v3.65 FIX1 R4: the seed lines parse (%r)' % (x,))
    # v3.65 FIX2 R365P2A-WR-001: the saves' seeds by slot
    t = V365RZB + ("10:00:10.000 [v] randomizer: a save keeps its seed 123456 (stage 2 room 5, game time 4000, key 0A1B2C3D)\n"
                   "10:00:10.001 [v] randomizer: a save to slot 1 of bank 1 keeps its seed 123456 (stage 2 room 5, game time 4000, key 0A1B2C3D)\n"
                   "10:00:10.500 [v] randomizer: a save to quick save 2 keeps its seed 777 (stage 2 room 5, game time 4000, key 0A1B2C3D)\n"
                   "10:00:10.600 [v] randomizer: a save to slot 3 of bank 12: no snapshot of this image seen (stage 2 room 5, game time 4001): "
                   "its seed is kept only under the image\n"
                   "10:00:11.000 randomizer: a load: this save's seed 777 back (was 123456; saved): its draws come from it (stage 2 room 5; "
                   "quick save 2)\n"
                   "10:00:12.000 randomizer: a load: this save's seed 123456 back (was 777; saved): its draws come from it (stage 2 room 5; "
                   "slot 4 of bank 1: none kept for the slot, the image's)\n"
                   "10:00:13.000 randomizer: a load: no seed kept for this save (stage 3 room 1, key 00000001, slot 2 of bank 1; a save of "
                   "v3.64 or older): the seed 123456 stays\n")
    s, r = run(V333_END + t)
    x = s.rz365
    check(x['seed_saves'] == 1 and x['seed_slots'] == 2 and x['seed_nosnap'] == 1 and x['seed_back'] == 2 and x['seed_fell'] == 1 and
          x['seed_none'] == 1 and "2 kept for a save slot (1 slot save(s) without their snapshot), 1 load(s) put back from the image's "
          "entry (none for the slot)" in r and not [v for v in s.warnings.values() if 'randomizer' in v[3]],
          'v3.65 FIX2 R365P2A-WR-001: the slot lines parse (%r)' % (x,))
    # v3.65 FIX4 R365-F23-001: a save whose image was not written keeps no seed for its slot
    t = V365RZB + ("10:00:10.000 randomizer: a save to slot 2 of bank 1 did not write its image (the game's result -2): its seed 777 "
                   "is not kept for the slot (the slot keeps the seed of the save still in it)\n")
    s, r = run(V333_END + t)
    check(s.rz365['seed_failed'] == 1 and '1 save(s) to a slot not written (no seed kept for the slot)' in r and
          not [v for v in s.warnings.values() if 'randomizer' in v[3]], 'v3.65 FIX4 R365-F23-001: the failed-write line (%r)' % (s.rz365,))
    # v3.65 FIX1 R1: All Weapons (game mode 2) keeps the Subway row and Room 302's refills out of the pool
    t = V365RZB.replace("row (game mode 1)", "row (game mode 2)").replace("game mode 1: the Subway's", "game mode 2: the Subway's")
    t += ("10:00:09.000 randomizer: stage 1 visit 0: kept out of the pool: 6 of Room 302's All Weapons refills (game mode 2)\n")
    s, r = run(V333_END + t)
    check(t.count('game mode 2') >= 3 and s.rz365['row_plan'] == 7 and s.rz365['row_rooms'] == 1 and s.rz365['refill_plan'] == 6 and
          not [v for v in s.warnings.values() if 'randomizer' in v[3]], 'v3.65 FIX1 R1: the mode-2 lines parse (%r)' % (s.rz365,))


def test_co366():  # v3.66 CO366: the collision lines
    s, r = run(V366CO)
    check(s.co_shove == 'in' and s.co_carry == 'in (acts, CompanionGate=1)', 'v3.66 CO366: the install lines (%r %r)' % (s.co_shove, s.co_carry))
    check(s.co['rooms'] == 2 and s.co['contact'] == 150 and s.co['shoves'] == 2 and s.co['gentle'] == 4 and s.co['taken'] == 50 and
          s.co['fed'] == 288 and s.co['dropped'] == 4 and s.co_near == 38.0, 'v3.66 CO366: the room lines (%r %r)' % (dict(s.co), s.co_near))
    check('  companions (CO366): shove rate in; push carry in (acts, CompanionGate=1); [verbose] 2 room(s) with contact: 150 contact '
          'frame(s), 2 shove(s), 4 gentle step(s), 0 back-off(s); carry 50 taken, 288 fed, 4 dropped; nearest 38 u between centres' in r,
          'v3.66 CO366: the summary line')
    check(not [v for v in s.warnings.values() if 'CO366' in v[3]], 'v3.66 CO366: a working start has no warning')
    s, r = run(V366CO_OFF)
    check(s.co_shove == 'off (CompanionShoveRate=0)' and s.co_carry == 'in (idle, CompanionGate=0)' and not s.co['rooms'],
          'v3.66 CO366: off / idle (%r %r)' % (s.co_shove, s.co_carry))
    s, r = run(V366CO_BAD)
    check(s.co_shove == 'NOT in (004484C8 not stock)' and s.co_carry == 'off (CompanionPushCarry=0)', 'v3.66 CO366: not stock / off (%r %r)' %
          (s.co_shove, s.co_carry))
    check(len([v for v in s.warnings.values() if 'CO366' in v[3]]) == 1, 'v3.66 CO366: the not-stock line is a warning')
    s, r = run(V333_END)
    check(s.co_line() is None and 'CO366' not in r, 'v3.66 CO366: an older log has no collision line')


def run(text, name='SH4Refined.log'):
    d = tempfile.mkdtemp(prefix='logcheck_')
    p = os.path.join(d, name)
    with open(p, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    s = logcheck.Session(p)
    s.read()
    return s, '\n'.join(s.report(False, None))


# v3.52 FX352: the depth of field with a close camera (a focus, the far side only), Bloom's five levels and the one-time
# migration of a v3.51 value, the Otherworld lens' room lines
V352FX = V333_END + """10:00:00.050 post effects: [ScreenEffects] Bloom=Very High (v3.43 .. v3.51) is v3.52's High (v3.52: Off, Low, Medium, High, Ultra; the old High is the new Medium, the old Very High the new High): written as High (marker BloomV=352)
10:00:00.060 post effects: in place (drawn in the scene pass before the filter; device reset 00402DF4 hooked); Bloom High, Colour Grading Off, Otherworld Lens On (the lens at 70 % while a ghost or haunting is in the room, full halfway into its aura)
10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Medium; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:05.000 depth of field: first frame drawn (Always, Medium): focus 627 (the player), 12 slice(s), 12 blurred band(s), 0.41 ms; render targets 33.6 MB; eased in (a quarter level a step)
10:00:20.000 [v] depth of field: stage 2 room 1: the player is close to the camera (view depth 120): the focus on the player (200), the far side only (v3.51 took this for a first-person view and drew nothing)
10:01:00.000 [v] depth of field: stage 2 room 1: drawn in 17660 of 17668 frames it was asked for (not drawn: the room's depth probe is pending 8; the cut-scene's own focus 0); skipped by design: none; focus 200 .. 873 (the player close to the camera in 7733 frame(s)); ours 0.120 ms a frame on average, 0.300 at most; Always Medium; probe: the scene's depth: on; render targets 33.6 MB
10:01:00.500 [v] post effects: the Otherworld lens in stage 2 room 1: shown 40 of 60 s (67 %), at most 100 % strength (haunting strength up to 2.00, nearness up to 0.62; the base 70 %)
10:01:30.000 screen effects: Bloom Ultra
10:02:00.000 [v] depth of field: stage 2 room 2: drawn in 900 of 900 frames it was asked for (not drawn: none; the cut-scene's own focus 0); skipped by design: none; focus 300 .. 700; ours 0.110 ms a frame on average, 0.200 at most; Always Medium; probe: the scene's depth: on; render targets 33.6 MB
10:02:00.500 [v] post effects: the Otherworld lens in stage 2 room 2: shown 15 of 15 s (100 %), at most 70 % strength (haunting strength up to 1.00, nearness up to 0.00; the base 70 %)
"""
V352FXN = V333_END + """10:00:00.050 post effects: [ScreenEffects] Bloom=High (v3.43 .. v3.51) is v3.52's Medium (v3.52: Off, Low, Medium, High, Ultra; the old High is the new Medium, the old Very High the new High): could not be written to SH4Refined.ini (used for this start; tried again at the next): the value
10:00:00.060 post effects: in place (drawn in the scene pass before the filter; device reset 00402DF4 hooked); Bloom Medium, Colour Grading Off, Otherworld Lens Off (the lens at 70 % while a ghost or haunting is in the room, full halfway into its aura)
"""

# v3.56 ER356: Enemies Return Off / By Room / By World and the world visit: the one-time migration of v3.55's On, the install
# line with the Tremer site, world entries and loads, a By Room room's revive line, a By World entry pass, a load that
# brings nothing back, the Tremer bodies kept, a change in the menu
V356ER = V333_END + """10:00:00.040 gameplay: EnemyRevive On (v3.30 - v3.55) is By Room now (Enemies Return: Off, By Room, By World): written to SH4Refined.ini
10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830, victims 00486199, room change 004F0A5A, save 00465438, Tremer bodies 0048ACE5); EnemyCopies Off, EnemyFollow Monsters + Victims, EnemyRevive By Room, BonePool -1 (-1 Auto = 4096 while Copies or Follow is on), FollowMax 32
10:00:10.000 world visit: entered world 2 at room 1 (from stage 1): world entry 1 of this session
10:00:20.000 enemies: revive: room 2:4: killed monsters stand again (1 body taken away, 2 kill bit(s) cleared, 0 bodies of other rooms' monsters: they stand at home), 3 killed copies come back
10:00:30.000 world visit: room 2:4 after a save load: no room change, no world entry (the save's world visit goes on)
10:00:30.001 enemies: return: room 2:4 after a load: nothing returns (By Room: a load is no room change and no world entry; the save's dead stay dead)
10:00:40.000 gameplay: EnemyRevive By World
10:00:41.000 enemies: return: Enemies Return By World from this room load on (killed monsters stand again when you enter the world again; a load is no entry)
10:00:50.000 [v] world visit: left world 2 for stage 1 room 1
10:01:00.000 world visit: entered world 2 at room 1 (from stage 1): world entry 2 of this session
10:01:00.001 enemies: return: entered world 2 (By World): 21 room(s) walked, 7 killed monster(s) stand again (4 bodies taken away, 3 kill bit(s) cleared), 3 released event dog(s) awake at their room's next load, 0 recorded alive left as they are, 3 story room(s) left as they are; the entry room 1 next
10:01:10.000 [v] enemies: return: room 2:2 (By World): 3 released event dog(s) marked at the world entry are made awake after the room's script
10:01:20.000 [v] enemies: return: 2 killed Tremer(s) kept their body at a room exit this session (By World: dead until you enter the world again)
10:01:30.000 world visit: room 2:3 after a save load: no room change, no world entry (the save's world visit goes on)
10:01:30.001 enemies: return: room 2:3 after a load: nothing returns (By World: a load is no room change and no world entry; the save's dead stay dead)
10:01:40.000 [v] enemies: return: 3 killed Tremer(s) kept their body at a room exit this session (By World: dead until you enter the world again)
"""
V356ER_OLD = V333_END + """10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830); EnemyCopies Off, EnemyFollow Off, EnemyRevive On, BonePool -1
"""
V356ER_NOT = V333_END + """10:00:00.040 gameplay: EnemyRevive On (v3.30 - v3.55) is By Room now (Enemies Return: Off, By Room, By World): could not be written to SH4Refined.ini (used for this start; tried again at the next)
10:00:00.100 enemies: return: 0048ACE0 or 004215D0 differs from the GOG v7 exe (another mod?): By World leaves Tremers the game's own rule
10:00:00.200 enemies: in (room load 004F0AF8, kill count 00450DB0, bone pool 00419830); EnemyCopies Off, EnemyFollow Off, EnemyRevive By Room, BonePool -1
"""


# v3.58 EN358: the ghosts through doors (a randomizer-drawn victim too), what became of them, the undrawn refusals, Walter downed
V358EN = V333_END + """10:00:01.000 enemies: through door 27 from room 4 to 11: 2 follow (0 monster(s), 0 of them copies, 2 ghost(s); 2 from that room, 0 pursuing from other rooms or on their way): FFFF0002 ghost 0C, 05040002 ghost 0B; 0 wait for a later door (0 FollowMax 32 full, 0 files, 0 story rule, 0 down in their room), 0 already here, 0 stopped, 0 in that room had not spotted you
10:00:03.000 [v] enemies: ghost 05040002 (type 0B) that followed you is in room 11 now (class 01, 2.0 s after the door, 1800 units from you) (a victim the randomizer drew)
10:00:04.000 [v] enemies: ghost FFFF0002 (type 0C) that followed you is in room 11 now (class 01, 3.0 s after the door, 2400 units from you)
10:00:30.000 enemies: ghosts that followed you into room 11: 2 of 2 came in (the real ghost in the room; nearest 120 units from you), 0 still arriving through the walls, 0 never in the room (waiting outside: space or the room timer) (you left the room)
10:00:30.000 enemies: through door 27 from room 11 to 4: 1 follow (0 monster(s), 0 of them copies, 1 ghost(s); 1 from that room, 0 pursuing from other rooms or on their way): FFFF0002 ghost 0C; 0 wait for a later door (0 FollowMax 32 full, 0 files, 0 story rule, 0 down in their room), 0 already here, 1 stopped, 0 in that room had not spotted you
10:01:00.000 enemies: ghosts that followed you into room 4: 0 of 1 came in (the real ghost in the room; nearest -1 units from you), 1 still arriving through the walls, 0 never in the room (waiting outside: space or the room timer) (a save load)
10:02:00.000 [v] hud bars: no bar for 02020001 (type 0A) in room 2:2: not in the room yet (the game does not draw it: hidden, arriving or a placeholder) (an event dog before story flag 130: its task returns before its draw) (state 1, at 120 -150 -2200, 900 from you)
10:02:00.100 [v] hud bars: no bar for 841F0001 (type 10) in room 9:2: not in the room yet (the game does not draw it: hidden, arriving or a placeholder) (nothing draws it: no model in its actor record) (state 1, at 0 0 -2000, 900 from you)
10:03:00.000 hud bars: Walter downed keeps his bar (boss rules) with a revive bar from the game's own down timer: the stalker's (004A4A12) read, the final Walter's (004A8760) read
10:03:10.000 [v] hud bars: the stalker Walter 850B0010 stumble (class 9, AI D step 1, hp 0 / 1200, down timer 0.0 s): his bar stays up
10:03:11.000 [v] hud bars: the stalker Walter 850B0010 down (class A, AI E step 1, hp 0 / 1200, down timer 47.3 s): his bar and the revive bar stay up
10:04:00.000 [v] hud bars: the stalker Walter 850B0010 gone (class B, AI E step 4, hp 0 / 1200, down timer 0.0 s): his bar fades out
"""


# v3.59 CT359: the control-direction latch (omnilatch.inc L1) and Lock-On Walk (L2), in the formats the dll writes
LT_INSTALL = ("omni: latch: %s (00502794: the control-direction latch 00502040); [Input] OmniLatch %s (with Omni-Directional "
              "Movement On or the Shoulder camera's view: let go at 15 degrees of the stick, the rig's look rate ignored under the "
              "Shoulder camera)")
LW_INSTALL = ("omni: lock-on walk: %s (00534C23: the ready-stance step 00534620); [Gameplay] LockOnWalk %s (gates another's "
              "(Playable Eileen's rate gate), step operand another's)")
LT_EPISODE = ("[v] omni: latch: %s held the control frame %s s (%s, Omni %s%s%s, rule %s): let go by %s; the stick %d deg / %s from "
              "the latch; the control frame up to %d deg from the camera, %d frame(s) blended")
LT_ROOMSUM = ("[v] omni: latch: stage %d room %d: %d episode(s) (%d room starts / cuts, %d camera jumps, %d rig look rates, 0 found "
              "running); let go by the stick's angle %d, a push 0, the stick let go 0, the game's 0.7 0, its time %d, a new cut 0; %d "
              "rig look-rate trigger(s) ignored under the Shoulder camera; %d line(s) over the room's quota; OmniLatch 1")
V359CT = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'On', '0.30') + """
10:00:00.102 """ + LT_INSTALL % ('in', '1') + """
10:00:00.103 """ + LW_INSTALL % ('in', 'On') + """
10:00:10.000 """ + LT_EPISODE % ('a room start or camera cut', '0.40', "the Shoulder camera's view", 'On', '', '', "Refined's",
                                 "the stick's angle (15 degrees)", 22, '0.31', 35, 0) + """
10:00:20.000 """ + LT_EPISODE % ("the stock rig's look rate (240 deg/s)", '1.80', "the game's camera", 'On', '', '', "the game's",
                                 'its time ran out', 9, '0.13', 52, 60) + """
10:00:30.000 """ + LT_EPISODE % ('a drawn-camera jump (80 deg in a frame)', '1.80', "the Shoulder camera's view", 'On', ', Follow on',
                                 ', a warp of the player in the 2 s before', "the game's", 'its time ran out', 4, '0.05', 80, 60) + """
10:00:31.000 omni: lock-on walk: the first ready-stance step below a full push this session (weapon 0x81, locked on, move amount 0.30 raised to 0.50 at 60 Hz, Playable Eileen's gates, step x1.00)
10:00:40.000 """ + LT_ROOMSUM % (2, 4, 3, 1, 1, 1, 1, 2, 5, 0) + """
10:00:40.001 [v] omni: lock-on walk: stage 2 room 4: 120 frame(s) stepped below a full push (100 of them locked on), weapons 0x81, 0x10
10:01:00.000 omni: LockOnWalk Off (was On; Options)
10:01:10.000 omni: [Input] OmniLatch read again: 0 (was 1)
10:01:20.000 omni: [Gameplay] LockOnWalk read again: On (was Off)
10:01:30.000 omni: [Input] OmniLatch=maybe is not 0 or 1: 1 (Refined's latch rule)
"""
V359CTN = V333_END + "10:00:00.100 " + OM_INSTALL % ('in', 'Off', '0.30') + """
10:00:00.101 omni: latch: 00502794 (call 00502040) is not the stock code (another mod?): the game's control-direction latch
10:00:00.102 """ + LT_INSTALL % ('OFF', '1') + """
10:00:00.103 """ + LW_INSTALL % ('in', 'On') + """
10:00:05.000 omni: lock-on walk: faulted (code C0000005): the game's ready-stance steps for this session
"""


def test_ct359():  # v3.59 CT359
    s, r = run(V359CT)
    print(r)
    check(s.lt == ('in', '1') and s.lw == ('in', 'On'), 'v3.59 CT359: the install lines (%r %r)' % (s.lt, s.lw))
    check(len(s.lt_eps) == 3 and s.lt_eps[1][1] == "the stock rig's look rate (240 deg/s)" and s.lt_eps[2][3] and s.lt_eps[2][5]
          and s.lt_eps[2][6] and s.lt_eps[0][7] and not s.lt_eps[1][7], 'v3.59 CT359: the episodes (%r)' % s.lt_eps)
    check(s.lt_rooms == 1 and s.lt_supp == 5 and s.lw_rooms == [(120, 100, '0x81, 0x10')], 'v3.59 CT359: the room summaries')
    check('  latch / lock-on walk: latch in (OmniLatch 1), OmniLatch read again 0 [10:01:10]; 3 episode(s) (a drawn-camera '
          "jump 1, a room start or camera cut 1, the stock rig's look rate 1): let go by its time ran out 2, the stick's angle 1; "
          'longest 1.80 s, the control frame up to 80 deg from the camera, 120 blended frame(s); 2 held to the end (1 with Omni On '
          "under the Shoulder view: the analog control loss's signature, the game's rule); 1 right after a warp of the player; 1 with "
          "the Shoulder camera's Follow on; 1 room summary line(s), 5 rig look-rate trigger(s) ignored under the Shoulder camera; "
          'lock-on walk in (LockOnWalk On), 2 change(s): Off (Options) [10:01:00], On ([Gameplay] read again) [10:01:20], '
          'first step below a full push [10:00:31] (weapon 0x81, locked on), 120 frame(s) raised in 1 room(s) (100 locked on); '
          'UNKNOWN value(s) maybe' in r, 'v3.59 CT359: the summary line')
    s, r = run(V359CTN)
    check(s.lt == ('OFF', '1') and s.lt_not == ['latch (00502794)'] and s.lt_fault == [('10:00:05', 'lock-on walk')],
          'v3.59 CT359: not installed / faulted (%r %r %r)' % (s.lt, s.lt_not, s.lt_fault))
    check('; NOT INSTALLED: latch (00502794); FAULTED: lock-on walk [10:00:05]' in r, 'v3.59 CT359: the failures in the summary')
    s, r = run(V349L)
    check(not s.lt_eps and 'latch / lock-on walk' not in r, 'v3.59 CT359: a v3.49 log reads as before')


# v3.60 CT360: Lock-On Walk while attacking (omnilatch.inc L3), the formats the dll writes
LA_INSTALL = ("omni: lock-on walk: attacks: %s (00534C2A: the attack's standstill); [Gameplay] LockOnWalkAttacks %s (walk while "
              "swinging / shooting with Lock-On Walk On; charged swings, stomps, dodges and two-clip swings keep their own motion)")
V360CT = V359CT + "10:02:00.000 " + LA_INSTALL % ('in', '1') + """
10:02:10.000 omni: lock-on walk: the first step in an attack this session (weapon 0x12, locked on, clip state 35, legs forward, playback 1.00, 180 Hz, Playable Eileen's gates, step x1.00)
10:02:40.000 [v] omni: lock-on walk: stage 2 room 4: 300 attack frame(s) walked (250 locked on), 6 legs change(s), 1 attack(s) kept their own motion, 40 frame(s) pushed in attacks that stand (clip states 36); weapons 0x12, 0x10
10:03:40.000 [v] omni: lock-on walk: stage 2 room 5: 20 attack frame(s) walked (0 locked on), 2 legs change(s), 0 attack(s) kept their own motion, 5 frame(s) pushed in attacks that stand (clip states 36, 116); weapons 0x81
10:04:00.000 omni: [Gameplay] LockOnWalkAttacks read again: 0 (was 1)
10:04:10.000 omni: [Gameplay] LockOnWalkAttacks=2 is not 0 or 1: 1 (with the attacks)
"""
V360CTN = V359CTN + """10:00:00.104 omni: lock-on walk: attacks: 00534C2A (want = pos) is not the stock code (another mod?): the game's standstill in attacks
10:00:00.105 """ + LA_INSTALL % ('OFF', '1') + """
10:00:09.000 omni: lock-on walk: attacks: faulted (code C0000005): the game's standstill in attacks for this session
"""


def test_lw363():  # v3.63.2 LW363: the first-step lines' step part (v3.63.1's second scale; v3.63.2's operand and speed)
    old = V359CT.replace("60 Hz, Playable Eileen's gates, step x1.00)", "120 Hz, Playable Eileen's gates, step x0.25)")
    s, r = run(old)
    check(s.lw_steps == [('10:00:31', 'stance', 120, "Playable Eileen's", 0.25, None, None)], 'v3.63.2 LW363: v3.63.1 read (%r)' % s.lw_steps)
    check("; first-step speed: stance step x0.25 at 120 Hz with Playable Eileen's gates [10:00:31]: the frame-rate table's step "
          "scaled twice (v3.63.1: Henry's jitter, fixed in v3.63.2 LW363)" in r, 'v3.63.2 LW363: v3.63.1 flagged')
    new = V359CT.replace("60 Hz, Playable Eileen's gates, step x1.00)",
                         "120 Hz, Playable Eileen's gates, step x1.00, the game's step operand 2.275: 273 u/s)")
    new += ("10:02:10.000 omni: lock-on walk: the first step in an attack this session (weapon 0x12, locked on, clip state 35, legs "
            "forward, playback 1.00, 120 Hz, Playable Eileen's gates, step x0.25, the game's step operand: 68 u/s)\n")
    s, r = run(new)
    check(s.lw_steps == [('10:00:31', 'stance', 120, "Playable Eileen's", 1.0, "the game's", 273),
                         ('10:02:10', 'attack', 120, "Playable Eileen's", 0.25, "the game's", 68)], 'v3.63.2 LW363: read (%r)' % s.lw_steps)
    # V3632-001 (Codex LW363-LOG-001): an attack's speed includes its playback scale, so it is reported, not judged
    check("; first-step speed: stance 273 u/s at 120 Hz [10:00:31], attack 68 u/s at 120 Hz [10:02:10]" in r
          and "attack 68 u/s at 120 Hz [10:02:10] (NOT" not in r, 'v3.63.2 LW363: the speeds in the summary')
    check(s.la_first == ('10:02:10', '12', 'locked on', 35, 'forward', 1.0), 'v3.63.2 LW363: the attack line still reads (%r)' % (s.la_first,))
    s, r = run(V359CT)
    check(s.lw_steps == [('10:00:31', 'stance', 60, "Playable Eileen's", 1.0, None, None)] and 'first-step speed' not in r,
          'v3.63.2 LW363: a v3.59 line with step x1.00 says nothing more')


def test_ct360():  # v3.60 CT360
    s, r = run(V360CT)
    print(r)
    check(s.la == ('in', '1') and s.lw == ('in', 'On'), 'v3.60 CT360: the install lines (%r %r)' % (s.la, s.lw))
    check(s.la_first == ('10:02:10', '12', 'locked on', 35, 'forward', 1.0), 'v3.60 CT360: the first walk (%r)' % (s.la_first,))
    check(s.la_rooms == [(300, 250, 6, 1, 40, '36', '0x12, 0x10'), (20, 0, 2, 0, 5, '36, 116', '0x81')],
          'v3.60 CT360: the room lines (%r)' % s.la_rooms)
    check(s.lw_rooms == [(120, 100, '0x81, 0x10')], 'v3.60 CT360: the v3.59 room line still reads apart (%r)' % s.lw_rooms)
    check(s.la_sets == [('10:04:00', '0')] and '2' in s.lt_bad, 'v3.60 CT360: the re-read and the unknown text')
    check('; attacks in (LockOnWalkAttacks 1), LockOnWalkAttacks read again 0 [10:04:00], first step in an attack [10:02:10] '
          '(weapon 0x12, locked on, clip state 35, legs forward, playback 1.00), 320 attack frame(s) walked in 2 room(s) (250 locked '
          'on), 8 legs change(s), 1 attack(s) kept their own motion, 45 pushed frame(s) in attacks that stand (clip states 116, 36)'
          in r, 'v3.60 CT360: the summary part')
    check('UNKNOWN value(s) maybe, 2' in r, 'v3.60 CT360: the unknown values listed with the v3.59 ones')
    s, r = run(V360CTN)
    check(s.la == ('OFF', '1') and s.la_not and s.la_fault == '10:00:09', 'v3.60 CT360: not installed / faulted (%r %r %r)'
          % (s.la, s.la_not, s.la_fault))
    check('; attacks OFF (LockOnWalkAttacks 1), NOT INSTALLED (00534C2A), FAULTED [10:00:09]' in r,
          'v3.60 CT360: the failures in the summary')
    s, r = run(V359CT)
    check(s.la is None and not s.la_rooms and '; attacks' not in r, 'v3.60 CT360: a v3.59 log reads as before')
    s, r = run(V349L)
    check('latch / lock-on walk' not in r, 'v3.60 CT360: a v3.49 log reads as before')


# v3.61 CT361: the dll's formats (omnilatch.inc's room / own-motion lines, padwatch.inc)
V361CT = V360CT + """10:05:00.000 [v] omni: lock-on walk: an attack's own motion (weapon 0x80, clip state 36, a push of 3.3 u a frame for 0.1 s: the game moves the body, e.g. the wall push 00545160 when the weapon goes into a wall): no walk to its end (the next attack walks again)
10:05:30.000 [v] omni: lock-on walk: stage 2 room 1: 2027 attack frame(s) walked (2027 locked on), 51 legs change(s), 17 attack(s) kept their own motion, 0 frame(s) pushed in attacks that stand (clip states none); weapons 0x80
10:05:30.000 [v] omni: lock-on walk: stage 2 room 1: 60 attack(s) begun (41 from the ready stance's step), 25 frame(s) with a push from before the attack (no walk, not its own motion)
"""
V361PW = V333_END + """10:00:00.100 pad watch: in ([Input] PadHotPlug 1): a pad plugged in or switched on while the game runs is opened within about a second, as the game's start opens one (the Raw Input pad list every 0.5 s and at WM_DEVICECHANGE, then DirectInput's list on the game thread after its poll, 005543C0); the pad in use keeps control; keyboard and mouse untouched
10:00:02.000 pad watch: the game's pad at its start: "Virtual Gamepad" (GOG's stand-in while no pad was found) (0 pad(s) in the Raw Input list)
10:12:00.000 [v] pad watch: the Raw Input pad list changed (0 -> 1 pad(s), after WM_DEVICECHANGE): DirectInput's list is read in 0.3, 1.2 and 3.5 s
10:12:00.300 pad watch: "Controller (Xbox One For Windows)" (product 02FF045E, vibration) opened 0.3 s after the change: the game reads it now (the game read GOG's stand-in "Virtual Gamepad"; it read "Virtual Gamepad"; list read and pad opened in 14.2 ms)
10:20:00.000 pad watch: "Controller (Xbox One For Windows)" is gone (unplugged or switched off): no other pad, the game waits for it (keyboard and mouse go on; list read in 3.1 ms)
10:21:00.300 pad watch: "Controller (Xbox One For Windows)" is back 0.3 s after the change: the game reads it again (the same device; list read in 2.0 ms)
10:22:00.300 pad watch: "Wireless Controller" (product 0CE6054C) is connected too: ignored while "Controller (Xbox One For Windows)" is in use (one pad at a time)
10:23:00.300 pad watch: "Wireless Controller" could not be opened (SetDataFormat hr 80070057): the game keeps "Controller (Xbox One For Windows)"
10:23:00.300 ANOMALY: pad watch: "Wireless Controller" could not be opened (SetDataFormat hr 80070057)
10:24:00.000 pad watch: [Input] PadHotPlug read again: 0 (was 1)
10:24:01.000 pad watch: [Input] PadHotPlug=maybe is not 0 or 1: 1 (on)
"""
V361PW_OFF = V333_END + """10:00:00.100 pad watch: OFF (the omni hook 005543C0 is not in): the game's pad from its start only
10:00:09.000 pad watch: faulted (code C0000005): off for this session (the game keeps the pad it has)
"""


def test_ct361():  # v3.61 CT361
    s, r = run(V361CT)
    check(s.la_rooms2 == [(60, 41, 25)] and s.la_own == [('10:05:00', '80', 36, 3.3)],
          'v3.61 CT361: the begun / own-motion lines (%r %r)' % (s.la_rooms2, s.la_own))
    check(len(s.la_rooms) == 3, 'v3.61 CT361: the v3.60 room line still reads (%r)' % s.la_rooms)
    check(', 60 attack(s) begun (41 from the stance step), 25 carried push frame(s), own motion: [10:05:00] clip 36 push 3.3' in r,
          'v3.61 CT361: the attack walk part')
    s, r = run(V361PW)
    pw = [x for x in r.splitlines() if x.startswith('pad watch: ')]
    check(s.pw == ('in', '1') and s.pw_start[1] == 0 and s.pw_start[0] == 'Virtual Gamepad',
          'v3.61 CT361: the install and start lines (%r %r)' % (s.pw, s.pw_start))
    check(s.pw_open == [('10:12:00', 'Controller (Xbox One For Windows)', 'opened', 0.3,
                         'the game read GOG\'s stand-in "Virtual Gamepad"', 'Virtual Gamepad', 14.2)],
          'v3.61 CT361: the opened line (%r)' % s.pw_open)
    check(len(s.pw_gone) == 1 and len(s.pw_back) == 1 and len(s.pw_ign) == 1 and len(s.pw_fail) == 1 and s.pw_raw == 1 and
          s.pw_sets == [('10:24:00', '0')] and s.pw_bad == ['maybe'], 'v3.61 CT361: gone, back, ignored, not opened, re-read')
    check(len(pw) == 1 and pw[0].startswith('pad watch: in (PadHotPlug 1); the pad at the start: Virtual Gamepad (0 in Raw Input); ') and
          '1 pad(s) opened while the game ran: "Controller (Xbox One For Windows)" opened 0.3 s after the change [10:12:00]' in pw[0] and
          '1 gone' in pw[0] and '1 back' in pw[0] and '1 ignored' in pw[0] and '1 NOT OPENED ("Wireless Controller" SetDataFormat 80070057)'
          in pw[0] and 'UNKNOWN value(s) maybe' in pw[0] and 'SLOW' not in pw[0], 'v3.61 CT361: the summary line (%r)' % pw)
    s, r = run(V361PW_OFF)
    pw = [x for x in r.splitlines() if x.startswith('pad watch: ')]
    check(s.pw == ('OFF', 'the omni hook 005543C0 is not in') and s.pw_fault == '10:00:09' and len(pw) == 1 and
          'NOT INSTALLED' in pw[0] and 'FAULTED [10:00:09]' in pw[0], 'v3.61 CT361: not installed / faulted (%r)' % pw)
    s, r = run(V360CT)
    check(s.pw is None and not s.la_rooms2 and 'pad watch' not in r and 'attack(s) begun' not in r,
          'v3.61 CT361: a v3.60 log reads as before')


# v3.62 DS362: the monitor list while the game runs (monwatch.inc), the pause picture's shape (pausepic.inc), the session
# summary at the window's close (loghealth.inc LhSessionEndNow)
V362DS = V333 + """10:00:00.100 pause picture: shape kept ([Window] PauseShapeFix=1): after a size change in a pause the frozen picture is shown in the shape it was taken in, filling the screen (cropped, centred), not stretched
10:00:00.200 monitor: Main chosen, by its name (MonitorName)
10:05:00.000 [v] pause picture: taken at 2560x1440 (back buffer 2560x1440, the game's screen copy 2560x1440; the draw camera's aspect 0.5859, zoom 0.7500, the shape's 0.5859 / 0.7500); of the world
10:05:04.000 pause picture: taken at 2560x1440, shown at 5120x1440: drawn in its own shape, filling the screen (the game would stretch it 2.00x sideways)
10:05:05.000 [v] pause picture: taken at 5120x1440 (back buffer 5120x1440, the game's screen copy 5120x1440; the draw camera's aspect 0.2930, zoom 0.3750, the shape's 0.2930 / 0.3750); inside a pause (the frame began with the frozen picture)
10:06:00.000 [v] pause picture: taken at 3840x1600 (back buffer 3840x1600, the game's screen copy 2560x1440; the draw camera's aspect 0.4069, zoom 0.5208, the shape's 0.4069 / 0.5208); of the world
10:56:00.000 monitor: the list changed (WM_DISPLAYCHANGE): 1 -> 2 monitor(s) (read in 4.1 ms on the game thread)
10:56:00.000 monitor 1: Main \\.\\DISPLAY13, 2560x1440 at 0,0 (primary), "XZ320QU S3", \\?\\DISPLAY#ACR0000#1&12345678&0&UID200#{e6f07b5f}
10:56:00.000 monitor 2: Second \\.\\DISPLAY14, 2560x1440 at 2560,0, "LG", \\?\\DISPLAY#GSM#{e6f07b5f}
10:56:00.000 monitor: Main (\\.\\DISPLAY13) stays chosen
10:56:00.000 monitor: Options > Display > Monitor can be changed: two or more monitors are connected
10:56:30.000 [v] monitor: the list read again (a check: the monitors' names or places changed): no change (2 monitor(s); read in 3.2 ms)
10:58:00.000 monitor: the list changed (WM_DEVICECHANGE): 2 -> 1 monitor(s)
10:58:00.000 monitor 1: Main \\.\\DISPLAY13, 2560x1440 at 0,0 (primary), "XZ320QU S3", \\?\\DISPLAY#ACR0000#1&12345678&0&UID200#{e6f07b5f}
10:58:00.000 monitor: Main (\\.\\DISPLAY13) chosen now, the primary monitor: the remembered one is not attached (the one in force is gone; the ini keeps the remembered one)
10:58:00.000 monitor: Options > Display > Monitor is grey: one monitor is connected
11:00:00.000 session: end (the window closed) after 1:00:00: 3 room visit(s) (3 rooms); frames 7800: mean 16.8 ms, p99 23.0, worst 412.0 in 2:02 at +12.3 s, spikes 6, stalls 1; VA peak 920 of 2048 MB (margin 1128); 0 ANOMALY line(s); 0 feature(s) faulted; ini fine
"""


def test_ds362():  # v3.62 DS362
    s, r = run(V362DS)
    check(s.mw_changes == [('10:56:00', 'WM_DISPLAYCHANGE', 1, 2, 4.1), ('10:58:00', 'WM_DEVICECHANGE', 2, 1, 0.0)] and s.mw_same == 1 and
          s.mw_row == ('grey', '10:58:00') and [c[3] for c in s.mw_chosen] == [True, False],
          'v3.62 DS362: the monitor lines read (%r %r %r %r)' % (s.mw_changes, s.mw_row, s.mw_chosen, s.mw_same))
    mw = [x for x in r.splitlines() if x.startswith('monitor watch: ')]
    check(len(mw) == 1 and mw[0].startswith('monitor watch: 2 change(s) of the monitor list while the game ran: 1 -> 2 [10:56:00] '
          '(WM_DISPLAYCHANGE), 2 -> 1 [10:58:00] (WM_DEVICECHANGE); chosen now: Main \\.\\DISPLAY13 [10:58:00]; the Monitor row grey '
          'since 10:58:00; 1 read(s) without a change'), 'v3.62 DS362: the monitor summary (%r)' % mw)
    check(s.ppic == ('shape kept', '1') and s.ppic_fix == [('10:05:04', 2560, 1440, 5120, 1440)] and len(s.ppic_cap) == 3 and
          s.ppic_cap[1][7] and not s.ppic_cap[0][7], 'v3.62 DS362: the pause picture lines (%r %r %r)' % (s.ppic, s.ppic_fix, s.ppic_cap))
    pp = [x for x in r.splitlines() if x.startswith('pause picture: ')]
    check(len(pp) == 1 and '1 time(s) shown in its own shape: 2560x1440 at 5120x1440 [10:05:04]' in pp[0] and
          '3 capture line(s), 1 inside a pause' in pp[0] and 'SIZES DIFFER at [10:06:00] 3840x1600' in pp[0],
          'v3.62 DS362: the pause picture summary (%r)' % pp)
    check(s.end and s.end.startswith('end (the window closed)') and 'end: end (the window closed)' in r,
          'v3.62 DS362: the end line at the window close reads as an end')
    check(not [v for v in s.warnings.values() if v[3].startswith(('monitor', 'pause picture'))], 'v3.62 DS362: none is a warning')
    s, r = run(V333_END)
    check(not s.mw_changes and s.ppic is None and 'monitor watch' not in r and 'pause picture' not in r,
          'v3.62 DS362: an older log reads as before')


V359EN = V333_END + """10:00:00.500 enemies: pinned ghosts stay (00465123): a ghost pinned by the Sword in a room the game's ghost rule refuses is made pinned there again at the room load ([Gameplay] PinnedGhostsStay=1)
10:00:00.600 hud bars: Walter downed keeps his bar (boss rules) with a revive bar from the game's own down timer: the stalker's (004A4A12) read, the final Walter's (004A8760) read
10:00:00.601 hud bars: Walter's long down (v3.59): a hit at HP 0 lays him down until he heals to full (class 0B): his bars stay, the revive bar counts the heal (004A1CD0 / 00468EE0 read)
10:00:01.000 [v] hud bars: bar anchor for type 08 v0: its top bone (#10 of 37) + 70 units (the model's head rises 64 above it, + 6; v3.58: + 40), 397 above its feet
10:00:01.100 [v] hud bars: bar anchor for type 0A v1: its bones are not this frame's: 179 above its position (the model's height + 6)
10:00:01.200 [v] hud bars: type 08 v0: its head's top is above the 3D view: its bar is held at the view's top edge
10:00:02.000 [v] hud bars: the stalker Walter 841F0001 down (class A, AI E step 4, hp 0 / 750, down timer 125.0 s): his bar and the revive bar stay up (he heals to full, then rises: v3.59)
10:00:10.000 enemies: ghost 02050003 (type 0B v2) lies pinned by its Sword in room 2:5: it is made pinned there again (the game's ghost rule says no to its record in this room: a victim the Randomizer drew or one that followed you here)
10:00:20.000 enemies: follow save: kept for this save (stage 2 room 1, game time 47661, key 691E03EF): 5 pursuer(s) (5 here, 0 away), 0 on their way here, 1 ghost(s) let into this room, 0 cop(ies) that followed you; side file 4 entr(ies); the records of randomized followers the save leaves out are kept with them
10:00:20.001 [v] enemies: follow save: 5 record(s) of followers the Randomizer made as another type kept in the side file (the save holds none of them)
10:00:21.000 enemies: follow load: this save's followers are kept (stage 2 room 1, key 691E03EF): 5 pursuer(s), 0 on their way, 1 ghost(s) let in, 0 cop(ies): they come back at its room load
10:00:22.000 enemies: follow restore: room 2:1 after a load: 5 pursuer(s) back (5 here with you, 0 away), 0 on their way here, 1 ghost(s) let in, 0 cop(ies) in the ledger; left out: 0 without their record (the save filter, or gone), 0 of a kind Enemies Follow Monsters + Victims takes no longer
10:00:22.001 enemies: follow restore: followers restored 5 of 5 (5 of 5 record(s) of randomized followers put back from the side file)
"""


V360EN = V333_END + """10:00:00.500 enemies: pinned ghosts stay (00465123): a ghost pinned by the Sword in a room the game's ghost rule refuses is made pinned there again at the room load ([Gameplay] PinnedGhostsStay=1)
10:00:00.501 enemies: pinned ghosts: their files are loaded at the room load when the room's list lacks their type, and the gate lets one in only with its files resident (v3.60: the 10:40 crash of 2026-11-28)
10:00:00.502 enemies: the pinned ghosts' arm guard is in (00482A38): a hold without an IK handle is let go, never read ([Gameplay] GhostArmGuard=1)
10:00:00.503 textures: lock guard in (0042AB31 / 0042AC84 / 0042AD51 and their unlocks): a bank texture that cannot be locked (a lost display device) is filled into a scratch block, not through a garbage pointer ([Graphics] TextureLockGuard=1)
10:40:31.651 enemies: ghost FFFF0009 (type 0D v1) lies pinned by its Sword in room 5:5: its files were loaded for it (1788 KB; this room's list lacks its type)
10:40:31.651 enemies: ghost FFFF0002 (type 0C v0) lies pinned by its Sword in room 5:5: its files could not be loaded (16 extra files in this room already): it is not made this visit (its record and its Sword stay for a later visit)
10:40:31.652 enemies: copy 1E001009 (type 0C, of room 4) is back in room 5 (it followed you here before)
10:40:31.652 enemies: ghost copy 1E001009 (type 0C v0) lies pinned by its Sword in room 5:5: it is made pinned there again with its Sword (its files are loaded here)
10:40:31.653 enemies: ghost FFFF0009 (type 0D v1) lies pinned by its Sword in room 5:5: it is made pinned there again (the game's ghost room rule says no to its record in this room: a victim the Randomizer drew or one that followed you here)
10:40:31.653 enemies: ghost FFFF0002 (type 0C v0) lies pinned by its Sword in room 5:5, but its files are not in this room: it is not made now (the game lays its record aside this visit; the record and its Sword stay)
10:41:00.000 randomizer: monsters: copies: room 5:3: 2 pinned copies kept the type they were pinned as (its Sword stays with it)
10:41:01.000 ANOMALY: enemies: a pinned ghost's arm hold 011C2E20 was skipped (its IK handle is NULL (a model without bones)): stage 5 room 5 (GhostArmUpdate 004829F0 would have crashed here, as at 10:40 on 2026-11-28)
10:41:02.000 ANOMALY: textures: a bank texture could not be locked (hr 88760868, level 0, 1048576 bytes): the display device may be lost (a monitor unplugged?); its level is copied into a scratch block (the picture stays empty)
"""


def test_en360():  # v3.60 EN360
    s, r = run(V360EN)
    g = s.en360
    check(g['files_in'] == 1 and g['files_bad'] == 1 and g['nofiles'] == 1 and g['copies'] == 1 and g['rz_keep'] == 2
          and g['arm_skip'] == 1 and g['tl_fail'] == 1, 'v3.60 EN360: the counts (%r)' % dict(g))
    check(s.en360_arm == 'in' and s.en360_tl == 'in' and s.en359['pins'] == 1, 'v3.60 EN360: the sites (%r %r %r)' % (
        s.en360_arm, s.en360_tl, dict(s.en359)))
    check("pinned ghosts' files (v3.60): 1 loaded at the room load, 1 could not be, 1 kept out by the gate for files; 1 ledger "
          "cop(ies) made pinned, 2 Randomizer cop(ies) kept their pinned type; arm guard in (1 hold(s) skipped); texture lock guard "
          "in (1 failed lock(s))" in r, 'v3.60 EN360: the summary')
    s, r = run(V359EN)
    check(not s.en360 and s.en360_arm is None and "pinned ghosts' files" not in r, 'v3.60 EN360: a v3.59 log reads as before')


V362EN = V333_END + """10:00:00.500 enemies: pinned copies stay (v3.62): a Sword-pinned ghost copy comes back pinned in its room at every room load, also without its original, across a world change and a save's load (side file D:\\save\\SH4Refined_pins.dat; [Gameplay] PinnedCopiesStay=1)
22:05:43.080 enemies: pinned copies: ghost copy 1E001005 (type 0D v1, of room 4) is made pinned again in room 5:5 from its kept state, with its Sword (its original does not make it here)
22:05:43.081 enemies: pinned copies: ghost copy 1E001006 (type 0D v1, of room 4) is made pinned again in room 5:5 from its kept state, with its Sword (its original does not make it here); its files were loaded for it
22:05:43.082 enemies: pinned copies: ghost copy 1E001007 (type 0D v1) in room 5:5 does not fit now (the bone budget): it is not made this visit (its kept state and its Sword stay for a later visit)
22:05:43.083 enemies: pinned copies: ghost copy 1E001011 (type 0B v0) in room 5:5 is not kept pinned: its Sword's pin is gone (pulled out, or a load of a save without it); it comes back standing in its own room 4
22:05:43.084 enemies: pinned copies: ghost copy 1E001012 (type 0B v0) in room 5:5 is not kept pinned: its Sword's pin is not in the game's table: all 18 pins are in use (the game placed no pin for it); it comes back standing in its own room 4
22:08:39.858 enemies: pinned copies: room 5:4: 2 copies lie pinned by their Swords in other rooms: not made here (made pinned there)
22:09:00.000 enemies: pinned copies: you left the world: 2 pinned ghost copies kept (their Swords stay), 5 other kept state(s) dropped (those copies start afresh)
22:07:27.866 enemies: pinned copies: kept for this save (stage 5 room 5, game time 840766, key 767B08B9): 2 pinned ghost copies; side file 1 entr(ies)
22:07:29.580 enemies: pinned copies: this save keeps 2 pinned ghost copies (stage 5 room 5, key 767B08B9): back at that stage's room load
22:07:30.497 enemies: pinned copies: room 5:5 after a load: 2 pinned copies of this save put back (each comes pinned at its room's load while its Sword's pin is in the save)
22:02:45.480 randomizer: monsters: ghost copies: room 5:4: 2 ghost original(s) (victims / story ghosts: they stay themselves), 4 copies drawn another type, 1 kept their original's type (files), 1 kept the type it was pinned as
22:02:45.481 [v] randomizer: monsters: ghost copies: room 5:4: n2 copy 1 ghost 0C -> Gum Head; n2 copy 2 ghost 0C -> Victim 0B v2
"""


def test_en362():  # v3.62 EN362
    s, r = run(V362EN)
    g = s.en362
    check(g['made'] == 2 and g['later'] == 1 and g['dropped'] == 2 and g['away'] == 2 and g['world'] == 2 and g['saves'] == 1
          and g['s_recs'] == 2 and g['loads'] == 1 and g['l_recs'] == 2 and g['gc_rooms'] == 1 and g['gc_drawn'] == 4
          and g['gc_files'] == 1 and g['gc_pin'] == 1 and g['gc_orig'] == 2, 'v3.62 EN362: the counts (%r)' % dict(g))
    check(s.en362_in == 'in' and s.en362_why['pin gone'] == 1 and s.en362_why['all 18 pins in use'] == 1,
          'v3.62 EN362: the site and the reasons (%r %r)' % (s.en362_in, dict(s.en362_why)))
    check('pinned copies (v3.62) in: 2 made pinned again without their original, 1 kept for a later visit, 2 not kept (all 18 '
          'pins in use 1, pin gone 1), 2 not made at home (pinned elsewhere); world changes kept 2; saves 1 (2 cop(ies) kept, 0 '
          'could not be), loads 1 (2 put back); ghost originals\' copies: 1 room load(s), 2 original(s), 4 drawn another type, 1 '
          'kept for files, 1 kept their pinned type' in r, 'v3.62 EN362: the summary')
    check(s.en360['copies'] == 0 and s.en359['pins'] == 0, 'v3.62 EN362: its lines are not read as v3.60 / v3.59 pins (%r %r)' % (
        dict(s.en360), dict(s.en359)))
    s, r = run(V360EN)
    check(not s.en362 and s.en362_in is None and 'pinned copies (v3.62)' not in r, 'v3.62 EN362: a v3.60 log reads as before')


# v3.64 CP364 (QA 19 / 20): the lines as pincopy.inc / rzmon.inc write them
V364CP = V333_END + """10:00:00.500 enemies: pinned copies (v3.64): a copy that followed you and lay pinned at a save comes back pinned after its load (the save's pinned record on its ledger entry); a pinned copy is not made standing while all 64 enemy records are in use ([Gameplay] PinnedCopiesLoad=1)
08:52:28.721 enemies: pinned copies: copy 1E001006 (type 0D v1, of room 4) that followed you lay pinned by its Sword in room 5:5 at the save: it comes back pinned there (its pinned record from the save's pin store, not the follow ledger's standing one)
08:52:28.722 enemies: pinned copies: copy 1E00100B (type 0C v0, of room 4) that followed you lay pinned by its Sword in room 5:5 at the save: it comes back pinned there (its pinned record from the save's pin store, not the follow ledger's standing one)
08:52:28.723 enemies: pinned copies: copy 1E00100A (type 0C v0) that followed you lay pinned in room 5:5 at the save, but its Sword's pin is gone (pulled out, or a load of a save without it): it comes back standing there
08:52:28.730 enemies: pinned copies: ghost copy 1E00100E (type 0D v1) is not made in room 5:5 now: all 64 enemy records are in use (the game's limit; its pinned restore needs one for a moment): it stays in the ledger with its Sword for a later visit
08:50:02.380 [v] randomizer: monsters: ghost copies: room 5:5: no plan: no ghost placement here whose copies Enemy Copies makes (a victim or story ghost; the story rooms Andrew 4 before flag 2DC and Richard 5:3 excluded) (their copies keep their original's type)
08:50:03.380 [v] randomizer: monsters: ghost copies: room 1:1: no plan: not a monster world (stages 2 to 8) (their copies keep their original's type)
08:50:04.380 [v] randomizer: monsters: ghost copies: room 5:9: no plan: a boss room (their copies keep their original's type)
08:50:02.386 randomizer: monsters: ghost copies: room 5:4: 2 ghost original(s) (victims / story ghosts: they stay themselves), 5 copies drawn another type, 1 kept their original's type (files), 0 kept the type they were pinned as
"""


def test_cp364():  # v3.64 CP364
    s, r = run(V364CP)
    c = s.cp364
    check(c['took'] == 2 and c['nopin'] == 1 and c['norec'] == 1 and s.cp364_in == 'in', 'v3.64 CP364: the counts (%r %r)' % (
        dict(c), s.cp364_in))
    check(s.cp364_gcno['no ghost placement'] == 1 and s.cp364_gcno['not a monster world'] == 1 and s.cp364_gcno['a boss room'] == 1,
          'v3.64 CP364: the no-plan reasons (%r)' % dict(s.cp364_gcno))
    check(s.en362['gc_rooms'] == 1 and s.en362['gc_drawn'] == 5 and s.en362['made'] == 0 and s.en362['later'] == 0
          and s.en362['dropped'] == 0, 'v3.64 CP364: the plan line still reads as EN362 did, the new lines are not its (%r)' % dict(s.en362))
    check('pinned copies (v3.64) in: 2 cop(ies) that followed you came back pinned after a load, 1 left standing (their pin not in '
          'the loaded game), 1 not made (all 64 enemy records in use); ghost-copy plan: 3 no-plan line(s) (a boss room 1, no '
          'ghost placement 1, not a monster world 1)' in r, 'v3.64 CP364: the summary')
    s, r = run(V362EN)
    check(not s.cp364 and s.cp364_in is None and not s.cp364_gcno and 'pinned copies (v3.64)' not in r,
          'v3.64 CP364: a v3.62 log reads as before')
    # v3.64 FIX1 R4: a drawn type left unread for the room's followers (its own line; the plan's room line still EN362's)
    s, r = run(V364CP + "08:50:02.385 randomizer: monsters: ghost copies: room 5:4: Nymph's files are not read: the room's 3 "
               "follower(s) still need 9 file(s) / 4120 KB after the script (16 extra files a room: 6 extra files read here, 61000 KB "
               "free, 30 MB kept): those copies keep their original's type\n")
    check(s.cp364['gcres'] == 1 and s.en362['gc_rooms'] == 1, 'v3.64 FIX1 R4: the reserve line (%r)' % dict(s.cp364))
    check('; 1 room load(s) left a drawn type unread for the followers' in r, 'v3.64 FIX1 R4: the summary')


def test_en359():  # v3.59 EN359
    s, r = run(V359EN)
    print(r)
    g = s.en359
    check(g['loads'] == 1 and g['back'] == 5 and g['saved'] == 5 and g['kr_back'] == 5 and g['kr_all'] == 5 and g['kr_saves'] == 1
          and g['kr_kept'] == 5, 'v3.59 EN359: followers restored (%r)' % dict(g))
    check(g['pins'] == 1 and s.en359_pinsite == 'in' and s.en359_pin_last == ('10:00:10', '02050003', '2:5'),
          'v3.59 EN359: the pinned ghost (%r %r %r)' % (dict(g), s.en359_pinsite, s.en359_pin_last))
    check(g['anchors'] == 2 and g['anchors_fb'] == 1 and g['edges'] == 1 and g['w_heal'] == 1 and s.en359_wlong == 'in',
          'v3.59 EN359: the anchors and Walter (%r %r)' % (dict(g), s.en359_wlong))
    check(s.en358['w_down'] == 1, 'v3.59 EN359: the v3.58 Walter line with its new tail still reads (%r)' % dict(s.en358))
    check('; followers restored 5 of 5 in 1 load(s) (randomized followers\' records: 5 kept at 1 save(s), 5 of 5 put back)' in r
          and '; pinned ghosts stay in: 1 let in pinned by the gate (last 02050003 in room 2:5 [10:00:10])' in r,
          'v3.59 EN359: the follow summary')
    check('; anchors over the heads: 2 type(s) seen (1 by the fallback height), 1 held at the view\'s top edge; Walter\'s long down '
          'in (1 heal countdown(s))' in r, 'v3.59 EN359: the health bars summary')
    check(not [v for v in s.warnings.values() if 'pinned' in v[3] or 'restored' in v[3] or 'anchor' in v[3]],
          'v3.59 EN359: no line lands in the warnings')
    s, r = run(V358EN)
    check(not s.en359 and 'followers restored' not in r and 'anchors over the heads' not in r, 'v3.59 EN359: a v3.58 log reads as before')


# v3.60 EF360: the door chase by distance and the followers kept at their places through a load
V360EC = V333_END + """10:00:00.500 enemies: door chase by distance: sense range 2500 (Relentless 4000, Forgetful 1800; ghosts 3750), height counts x2.0, another floor = beyond the type's vertical rule (400, a Hummer 1100; not ghosts); a follower comes 1.50 s later per 1000 units, at most 9.0 s more (a pursuer away: the edge of its range); a sighting beyond the range or from another floor counts for nothing
10:01:00.000 enemies: through door 36 from room 2 to 3: 3 follow (2 monster(s), 1 of them copies, 1 ghost(s); 3 from that room, 0 pursuing from other rooms or on their way): 02020002 monster 07, 1E00080A copy 0A, FFFF0007 ghost 0B; 0 wait for a later door (0 FollowMax 32 full, 0 files, 0 story rule, 0 down in their room), 0 already here, 1 stopped, 0 in that room had not spotted you
10:01:00.001 enemies: through door 36 from room 2 to 3: door chase: 2 beyond the sense range (2500, ghosts 3750) and 1 on another floor did not follow, 1 pursuer(s) lost track by distance; 3 follower(s) come 0.4..5.6 s later for their distance (Enemy Pursuit Normal)
10:01:00.010 [v] enemies: ghost FFFF0007 waits 5.6 s outside room 3 before it comes in (its distance when you left)
10:02:00.000 enemies: follow save: kept for this save (stage 2 room 3, game time 47661, key 691E03EF): 2 pursuer(s) (2 here, 0 away), 0 on their way here, 1 ghost(s) let into this room, 2 cop(ies) that followed you; side file 4 entr(ies)
10:02:00.001 [v] enemies: follow save: 2 cop(ies) that followed you kept at their places now (1 ghost cop(ies); 2 with their facing)
10:02:10.000 randomizer: spawn site: room 2:3 (#0): 1 of 1 monster(s) at a new site, 0 record(s) moved with them; floor map 1200 cell(s) (2.0 ms)
10:02:10.001 randomizer: spawn site: room 2:3 after a load: 1 standing record(s) stay where the save had them (not moved to their sites)
10:02:10.100 enemies: follow restore: room 2:3 after a load: 2 pursuer(s) back (2 here with you, 0 away), 0 on their way here, 1 ghost(s) let in, 2 cop(ies) in the ledger; left out: 0 without their record (the save filter, or gone), 0 of a kind Enemies Follow Monsters + Victims takes no longer
10:02:10.101 enemies: follow restore: followers restored 2 of 2 (0 of 0 record(s) of randomized followers put back from the side file)
10:02:10.200 enemies: follow restore: room 2:3 after a load: 3 of the 5 being(s) put back were made at their record's spot (where the save had them; the others by the game's own restore or arrival at that spot)
"""


def test_ec360():  # v3.60 EF360
    s, r = run(V360EC)
    print(r)
    c = s.ec360
    check(s.ec360_in == (2500, 4000, 1800, 3750), 'v3.60 EF360: the install line (%r)' % (s.ec360_in,))
    check(c['doors'] == 1 and c['far'] == 2 and c['floor'] == 1 and c['lost'] == 1 and c['delayed'] == 3 and s.ec360_max == 5.6
          and c['holds'] == 1, 'v3.60 EF360: the door chase (%r %r)' % (dict(c), s.ec360_max))
    check(c['cap_saves'] == 1 and c['cap_places'] == 2 and c['cap_ghosts'] == 1 and c['cap_facing'] == 2 and c['rest_loads'] == 1
          and c['rest_kept'] == 3 and c['rest_all'] == 5 and c['ss_kept'] == 1 and c['ss_loads'] == 1,
          'v3.60 EF360: kept places (%r)' % dict(c))
    check(s.fol['doors'] == 1 and s.ef['saves'] == 1 and s.ef['restores'] == 1 and s.en359['loads'] == 1 and s.ss_rooms,
          'v3.60 EF360: the older lines still read (%r %r %r)' % (dict(s.fol), dict(s.ef), dict(s.en359)))
    check('door chase by distance: sense range 2500 (Relentless 4000, Forgetful 1800; ghosts 3750); 1 door(s): 2 beyond the range '
          'and 1 on another floor did not follow, 1 pursuer(s) lost track by distance, 3 follower(s) delayed (at most 5.6 s), 1 ghost '
          'hold(s); kept places: 1 save(s) kept 2 cop(ies) at their places (1 ghost, 2 with facing), 1 load(s) made 3 of 5 restored '
          'being(s) at their record\'s spot, Spawn Site left 1 record(s) where 1 load(s) had them' in r, 'v3.60 EF360: the summary')
    check(not [v for v in s.warnings.values() if 'door chase' in v[3] or 'their places' in v[3]], 'v3.60 EF360: no warnings')
    s, r = run(V359EN)
    check(not s.ec360 and s.ec360_in is None and 'door chase by distance' not in r, 'v3.60 EF360: a v3.59 log reads as before')


# v3.61 EF361: a followed ghost's files after a Quick Load (QA 17) and its down as the game's placeholder (Issue 10)
V361EF = V333_END + """10:00:00.500 enemies: door chase by distance: sense range 2500 (Relentless 4000, Forgetful 1800; ghosts 3750), height counts x2.0, another floor = beyond the type's vertical rule (400, a Hummer 1100; not ghosts); a follower comes 1.50 s later per 1000 units, at most 9.0 s more (a pursuer away: the edge of its range); a sighting beyond the range or from another floor counts for nothing
10:00:00.501 enemies: ghosts that follow you: a ghost lying down gets up to follow you after 20 s in your room (FollowDownWait; the game keeps one knocked to 0 HP down 10 to 20 minutes); a ghost comes into a room only with its files there
10:01:00.000 enemies: follow restore: room 5:5 after a load: 3 pursuer(s) back (3 here with you, 0 away), 0 on their way here, 2 ghost(s) let in, 0 cop(ies) in the ledger; left out: 0 without their record (the save filter, or gone), 0 of a kind Enemies Follow Monsters + Victims takes no longer
10:01:00.001 enemies: follow restore: ghost FFFF0002 (type 0C v0): its files were loaded into room 5:5 for it (1366 KB; the load let go of the ones its door had read)
10:01:00.002 enemies: follow restore: ghost FFFF0009 (type 0D v1): its files were loaded into room 5:5 for it (1788 KB; the load let go of the ones its door had read)
10:01:00.003 enemies: follow restore: room 5:5 after a load: 2 ghost(s) let in with their files here (2 had theirs read now, 3154 KB), 0 left out (their files cannot be loaded here)
10:01:00.004 enemies: follow restore: ghost FFFF000A (type 0B v0) is not let into room 5:5 again: its files cannot be loaded here (16 extra files in this room already); it keeps its record and its pursuit (a later door)
10:02:00.000 enemies: ghost FFFF000B (type 0B v2) may not come into room 5:5: its files are not in this room (it would be made without its model: the 18:02:55 crash of 2026-11-28); it keeps pursuing you and comes through a later door
10:03:00.000 [v] enemies: ghost FFFF0002 (type 0C v0) that followed you waits in room 5 as the game's placeholder: it lies down (its countdown 912 s, HP 0 of 800; the game's own wait 945 s); it gets up to follow you after FollowDownWait
10:03:01.000 [v] enemies: ghost FFFF0009 (type 0D v1) that followed you waits in room 5 as the game's placeholder: it is getting up (its countdown 0 s, HP 120 of 700; the game's own wait 24 s); it gets up to follow you after FollowDownWait
10:03:20.000 enemies: ghost FFFF0002 (type 0C v0) gets up to follow you into room 5 after 20.0 s (it lay down: countdown 892 s, HP 0 of 800; FollowDownWait 20)
10:04:00.000 enemies: ghosts that followed you into room 5, one by one: FFFF0002 0C came in after 21.3 s (it got up: FollowDownWait); FFFF0009 0D lay down the whole 40 s as the game's placeholder (countdown 0 s, HP 700 of 700); FFFF000C 0B was on its way through the walls (class 0D, last at 10 -800 20); FFFF000D never in the room (its delay, space, its files or the room timer kept it outside) (you left the room)
10:04:00.001 [v] enemies: through door 23 from room 5 to 4: ghosts that did not follow for distance: FFFF0007 0B beyond the ghosts' range (6120 units, 40 up / down)
10:04:00.002 ANOMALY: enemies: a ghost's arm hold 011BDA60 was skipped (its IK handle is NULL (a model without bones)): stage 5 room 5 (GhostArmUpdate 004829F0 would have crashed here, as at 10:40 on 2026-11-28; a ghost made without its files in this room)
"""


def test_ef361():  # v3.61 EF361
    s, r = run(V361EF)
    print(r)
    c = s.ef361
    check(s.ef361_in == 20, 'v3.61 EF361: the install line (%r)' % (s.ef361_in,))
    check(c['rest_files'] == 2 and c['rest_kb'] == 3154 and c['rest_none'] == 1 and c['rest_loads'] == 1 and c['refused'] == 1,
          'v3.61 EF361: the files (%r)' % dict(c))
    check(c['down'] == 1 and c['getting_up'] == 1 and c['lifts'] == 1, 'v3.61 EF361: the placeholders (%r)' % dict(c))
    check(c['v_in'] == 1 and c['v_down'] == 1 and c['v_way'] == 1 and c['v_out'] == 1 and c['left'] == 1,
          'v3.61 EF361: one by one (%r)' % dict(c))
    check(s.ef['restores'] == 1 and s.ec360_in == (2500, 4000, 1800, 3750), 'v3.61 EF361: the older lines still read (%r)' % dict(s.ef))
    check(s.en360['arm_skip'] == 1, 'v3.61 EF361: the reworded arm guard line still reads (%r)' % dict(s.en360))
    check('followed ghosts: FollowDownWait 20 s; files: 1 admission(s) refused (not in the room), 2 ghost(s) given their files at a '
          'load (3154 KB), 1 left out; placeholders: 1 lying down, 1 getting up, 1 got up (FollowDownWait); one by one: 1 came in, '
          '1 lay down, 1 on their way, 1 never in; 1 left behind for distance' in r, 'v3.61 EF361: the summary')
    s, r = run(V360EC)
    check(not s.ef361 and s.ef361_in is None and 'followed ghosts:' not in r, 'v3.61 EF361: a v3.60 log reads as before')


# v3.59 FT359: the enemy bars' looks under the special filters, the victims' bars Thermal Vision hides
V359FT = V333_END + """10:00:00.300 hud bars: filter themes on ([ScreenEffects] FilterThemes=1, hidden): the enemy bars take the looks of Thermal Vision (heat scale; no bar for the victims), Spirit Vision (pale flame), Night Vision and Night Mono (phosphor, scan lines, grain), by Filter Strength; Ghost Teleport's soul fire turns spirit blue in its fade
10:01:00.000 hud bars: the enemy bars wear the Thermal Vision look (Filter Strength High: colours 100 %, overlays 100 %; no bar for the victims)
10:01:02.000 hud bars: Thermal Vision: no bar for the victims (their ghosts give no heat); the first: type 0B in room 2:3
10:02:00.000 [v] hud bars: room 2:3: Thermal Vision drew no bar for 2 victim(s) (ghosts give no heat; 2 this session)
10:02:10.000 hud bars: the enemy bars wear the Night Vision look (Filter Strength Ultra: colours 100 %, overlays 135 %)
10:03:00.000 hud bars: the enemy bars wear the stock look (Filter CRT)
10:03:30.000 hud bars: the enemy bars wear the Thermal Vision look (Filter Strength Low: colours 35 %, overlays 35 %; no bar for the victims)
10:04:00.000 [v] hud bars: room 2:4: Thermal Vision drew no bar for 1 victim(s) (ghosts give no heat; 3 this session)
10:04:10.000 [v] hud bars: room 2:5: no bar for 1 enemy(ies) not in the room yet (hidden, arriving or a placeholder), 0 not at a place in the room; this session 1 / 0
"""


# v3.60 HB360: the v3.60 bar look ([ScreenEffects] BarLook) and its look lines
V360HB = V333_END + """10:00:00.300 hud bars: filter themes on ([ScreenEffects] FilterThemes=1, hidden): the enemy bars take the looks of Thermal Vision (heat scale; no bar for the victims), Spirit Vision (pale flame), Night Vision and Night Mono (phosphor, scan lines, grain), by Filter Strength; Ghost Teleport's soul fire turns spirit blue in its fade
10:00:00.301 hud bars: bar look v3.60 ([ScreenEffects] BarLook=1, hidden): taller (x 1.6) and creepier: flesh in a rusted casing, sutures, a heartbeat; Thermal Vision an instrument, Spirit Vision soul fire with glyphs and smoke, the Night Visions an amplifier display; every bar a bit higher (+ 18 units, Walter + 30)
10:01:00.000 hud bars: the enemy bars wear the Spirit Vision look (Filter Strength Low: colours 100 %, overlays 100 %; v3.60)
10:01:30.000 hud bars: the enemy bars wear the Night Mono look (Filter Strength Ultra: colours 100 %, overlays 135 %; v3.60)
10:02:00.000 hud bars: the enemy bars wear the Thermal Vision look (Filter Strength High: colours 100 %, overlays 100 %; no bar for the victims; v3.60)
10:02:01.000 [v] hud bars: bar anchor for type 08 v0: its top bone (#12 of 30) + 88 units (the model's head rises 64 above it, + 24; v3.58: + 40), 412 above its feet
"""


# v3.62 HB362: the enemy bars behind the bodies (bodymask.inc)
V362BM = V333_END + r"""10:00:00.302 hud bars: bars behind bodies on ([ScreenEffects] BarBodies=1, hidden): an enemy's bar is hidden where the player, companion Eileen or Cynthia stands in front of it (marked in the stencil before the light grid, 0x4EFBCA), under every filter and bar look; never behind the enemy's own body
10:01:00.000 hud bars: the depth-stencil is D24S8 (75): bars are hidden behind the bodies (stencil bits 0x40 / 0x20 / 0x10)
10:01:00.010 hud bars: first body marks (stage 2 room 5): 2 body(ies) marked before the light grid (0x4EFBCA); a bar of an enemy behind them is hidden where they stand in front of it
10:01:02.000 hud bars: first bar behind a body (type 08, its view depth 1830; the player's threshold 1212): hidden where the body is in front of it
10:02:00.000 [v] hud bars: room 2:5: body marks in 3400 frame(s); a bar hidden behind the player in 220, companion Eileen in 15, Cynthia in 0; the whole view marked in 40 (the camera inside a body's box); 0 frame(s) drawn in another viewport (no test)
10:02:00.001 [v] hud bars: room 2:5: no bar for 2 enemy(ies) not in the room yet (hidden, arriving or a placeholder), 0 not at a place in the room; this session 2 / 0
10:03:00.000 hud bars: the body marks could not be drawn (1 of 3)
"""


def test_hb362():  # v3.62 HB362
    s, r = run(V362BM)
    bm = [x for x in r.splitlines() if x.startswith('  enemy bars behind bodies (v3.62): ')]
    check(s.bm_set == 'on' and s.bm_ds == ('D24S8', 'ok') and s.bm_first == ('10:01:00', '2:5', 2) and
          s.bm_hid1 == ('10:01:02', '08', 'the player') and s.bm_rooms == [('2:5', 3400, 220, 15, 0, 40, 0)] and
          s.bm_fail == {'could not be drawn': 1}, 'v3.62 HB362: the lines read (%r %r %r %r %r %r)' % (
              s.bm_set, s.bm_ds, s.bm_first, s.bm_hid1, s.bm_rooms, s.bm_fail))
    check(len(bm) == 1 and bm[0] == '  enemy bars behind bodies (v3.62): on; depth-stencil D24S8 ok; first marks 10:01:00 in 2:5 '
          '(2 body(ies)); first bar hidden 10:01:02 (type 08, behind the player); 1 room line(s): hidden behind the player in 220 '
          'frame(s), Eileen 15, Cynthia 0; whole view 40; other viewport 0; MARKS FAILED: could not be drawn x1', 'v3.62 HB362: the '
          'summary line (%r)' % bm)
    check(s.hb_ref['rooms'] if isinstance(s.hb_ref, dict) else True, 'v3.62 HB362: the refusal room line still reads')
    s, r = run(V333_END + '10:00:00.302 hud bars: bars behind bodies off ([ScreenEffects] BarBodies=0, hidden): v3.61: the enemy '
               'bars draw over everything\n10:01:00.000 hud bars: the depth-stencil is D24X8 (77): fewer than 8 stencil bits: the bars '
               'draw over the bodies (as v3.61)\n')
    check(s.bm_set == 'off' and s.bm_ds == ('D24X8', 'NO STENCIL') and 'enemy bars behind bodies (v3.62): off; depth-stencil D24X8 '
          'NO STENCIL' in r, 'v3.62 HB362: off, no stencil (%r %r)' % (s.bm_set, s.bm_ds))
    s0, r0 = run(V333_END)
    check(s0.bm_set is None and 'enemy bars behind bodies' not in r0, 'v3.62 HB362: none of its lines, no line')


def test_hb360():  # v3.60 HB360
    s, r = run(V360HB)
    print(r)
    check(s.hb_look360 == ('10:00:00', 'v3.60'), 'v3.60 HB360: the BarLook line (%r)' % (s.hb_look360,))
    check(s.ft_look['Spirit Vision'] == 1 and s.ft_look['Night Mono'] == 1 and s.ft_look['Thermal Vision'] == 1,
          'v3.60 HB360: the v3.60 look lines still count (%r)' % dict(s.ft_look))
    check('enemy bars under the special filters: FilterThemes on; bar look v3.60; looks worn: Thermal Vision 1, Spirit Vision 1, '
          'Night Mono 1' in r, 'v3.60 HB360: the summary line')
    s, r = run(V333_END + '10:00:00.301 hud bars: bar look v3.59 ([ScreenEffects] BarLook=0, hidden): v3.59\'s bars (shape, place and filter looks)\n')
    check(s.hb_look360 == ('10:00:00', 'v3.59') and 'bar look v3.59' in r, 'v3.60 HB360: BarLook=0 (%r)' % (s.hb_look360,))


def test_ft359():  # v3.59 FT359
    s, r = run(V359FT)
    print(r)
    check(s.ft_set == ('10:00:00', 'on'), 'v3.59 FT359: the FilterThemes line (%r)' % (s.ft_set,))
    check(s.ft_look['Thermal Vision'] == 2 and s.ft_look['Night Vision'] == 1 and s.ft_look['stock'] == 1, 'v3.59 FT359: the looks (%r)'
          % dict(s.ft_look))
    check(s.ft_hid[:3] == [3, 2, 3] and s.ft_hid[3] == ('10:01:02', '0B', '2:3'), 'v3.59 FT359: the hidden victims (%r)' % (s.ft_hid,))
    check(s.hb_ref['rooms'] == 1 and s.hb_ref['hidden'] == 1, 'v3.59 FT359: the refusal room line still reads (%r)' % dict(s.hb_ref))
    check('enemy bars under the special filters: FilterThemes on; looks worn: Thermal Vision 2, Night Vision 1, stock 1; Thermal Vision '
          'hid 3 victim bar(s) (2 room line(s)); first type 0B in room 2:3 [10:01:02]' in r, 'v3.59 FT359: the summary line')
    s, r = run(V333_END)
    check(s.ft_set is None and not s.ft_look and 'special filters' not in r, 'v3.59 FT359: a log without its lines reads as before')
    s, r = run(V333_END + "10:00:00.300 hud bars: filter themes off ([ScreenEffects] FilterThemes=0, hidden): v3.58's looks: the stock "
               "bars under every filter, the victims' bars under Thermal Vision" + chr(10))
    check(s.ft_set == ('10:00:00', 'off') and 'FilterThemes off' in r, 'v3.59 FT359: FilterThemes=0 is reported')


def test_rz365c():  # v3.65 RZ365C: Enemy Types
    s, r = run(V365RZC)
    x = s.rzm365
    check(x['types'] == 1 and x['wheelsub'] == 0 and x['legacy'] == 1 and x['weighted'] == 1 and x['none'] == 1 and x['kept'] == 1 and
          x['walter'] == 1 and x['stay'] == 1 and s.rzm365_new == {'Walter': 1} and x['s_legacy'] == 1 and x['s_weighted'] == 1 and
          x['s_none'] == 1, 'v3.65 RZ365C: the Enemy Types lines parse (%r %r)' % (x, s.rzm365_new))
    check(s.rzm365_sess == ('Wheelchair 0, Cynthia 0, Jasper 0, Andrew 0, Richard 0, Walter 1',
                            'G-CY flag 130 / 13E clear 1; G-WH no path table 1', 1, 1, False, 0),
          'v3.65 RZ365C: the session line parses (%r)' % (s.rzm365_sess,))
    check(s.rzm_lists == 4, 'v3.65 RZ365C: a "made" line is not a placement list (%d)' % s.rzm_lists)
    check('; Enemy Types: 1 legacy / 1 weighted / 1 no-share room draw(s), new targets made: Walter 1, 1 room(s) with a new target '
          'kept out by a guard, 1 Walter room(s) (copies stood down), 1 random story ghost(s) kept in their room (G-S4), 1 story '
          'ghost(s) kept out of a room holding one of their kind (G-S7); session: new '
          'Wheelchair 0, Cynthia 0, Jasper 0, Andrew 0, Richard 0, Walter 1' in r, 'v3.65 RZ365C: the summary shows them')
    check(x['twin'] == 1, 'v3.65 FIX1 R3: the G-S7 line parses (%r)' % (x,))
    check(not [v for v in s.warnings.values() if 'enemy types' in v[3].lower() or 'story ghost' in v[3].lower() or
               'monsters' in v[3].lower()], 'v3.65 RZ365C: no Enemy Types line lands in the warnings (%r)' % (list(s.warnings.values()),))
    s, r = run(V365RZC.replace(
        'drew a Walter (copies stood down, G-W5); WheelchairSubway 0',
        'drew a Walter (copies stood down, G-W5); the point-file table was NOT the stock one (no Walter); WheelchairSubway 0'))
    check(s.rzm365_sess and s.rzm365_sess[4] and 'the point-file table NOT stock (no Walter)' in r,
          'v3.65 RZ365C: a point-file table that is not the stock one is a warning (%r)' % (s.rzm365_sess,))


def test_en358():  # v3.58 EN358
    s, r = run(V358EN)
    print(r)
    g = s.en358
    check(g['g_doors'] == 2 and g['g_door'] == 3 and g['g_rooms'] == 2 and g['g_tag'] == 3 and g['g_in'] == 2 and
          g['g_arr'] == 1 and g['g_out'] == 0 and g['g_first'] == 2 and g['g_drawn'] == 1 and s.en358_near == 120,
          'v3.58 EN358: the ghosts through doors (%r %r)' % (dict(g), s.en358_near))
    check(g['hb_dog'] == 1 and g['hb_undrawn'] == 1 and s.hb_ref_lines['hidden'] == 2, 'v3.58 EN358: the undrawn refusals (%r %r)'
          % (dict(g), dict(s.hb_ref_lines)))
    check(g['w_down'] == 1 and g['w_stumble'] == 1 and g['w_gone'] == 1 and g['w_most'] == 47 and s.en358_wsite == ('read', 'read'),
          'v3.58 EN358: Walter downed (%r %r)' % (dict(g), s.en358_wsite))
    check('; ghosts: 3 at 2 door(s); in their rooms 2 of 3 came in (2 seen arriving: 1 of them drawn by the randomizer; nearest 120 '
          'units), 1 still arriving, 0 never in the room (2 room line(s))' in r, 'v3.58 EN358: the follow summary names the ghosts')
    check('; 2 of them nothing draws yet (1 event dog(s) before story flag 130); Walter downed: 1 down with the revive bar (at most '
          '47 s), 1 down without a countdown, 1 gone, 0 other (timers: the stalker read, the final read)' in r,
          'v3.58 EN358: the enemy health bars summary')
    s, r = run(V352HB)
    check(not s.en358 and 'nothing draws yet' not in r and 'Walter downed' not in r, 'v3.58 EN358: a v3.52 log reads as before')


def test_er356():  # v3.56 ER356
    s, r = run(V356ER)
    print(r)
    e = s.er
    check(s.er_mode == 'By Room' and s.er_tsite == 'in' and s.er_modes == [('10:00:40', 'By World')],
          'v3.56 ER356: the start, the Tremer site, the change (%r %r %r)' % (s.er_mode, s.er_tsite, s.er_modes))
    check(e['migr'] == 1 and e['migr_fail'] == 0 and e['entries'] == 2 and e['loads'] == 2 and e['rooms'] == 1 and
          e['r_bodies'] == 1 and e['r_bits'] == 2 and e['r_copies'] == 3 and e['worlds'] == 1 and e['w_back'] == 7 and
          e['w_dogs'] == 3 and e['w_story'] == 3 and e['loadnone'] == 2 and e['tremer'] == 3, 'v3.56 ER356: the counts (%r)' % dict(e))
    check('  enemies return: By Room at the start; EnemyRevive On migrated to By Room; 1 change(s): By World [10:00:40]; world '
          'visits: 2 entr(ies), 2 load(s) (no room change); By Room: 1 room(s) brought back their dead (1 bod(ies), 2 kill bit(s), 0 '
          'of other rooms, 3 cop(ies)); By World: 1 world entr(ies) brought back 7 killed monster(s) (3 event dog(s) marked, 3 story '
          'room(s) left); 2 load(s) brought nothing back; Tremer site in, 3 Tremer bod(ies) kept' in r.splitlines(),
          'v3.56 ER356: the summary line')
    check('enemies follow setting: Monsters + Victims at the start' in r, 'v3.56 ER356: the install line still reads for Follow')
    check(not [v for v in s.warnings.values() if 'return' in v[3] or 'world visit' in v[3]], 'v3.56 ER356: no line lands in the warnings')
    s, r = run(V356ER_OLD)
    check(s.er_mode == 'On' and "enemies return: On at the start (v3.55's On: read as By Room)" in r and 'Tremer site not in' in r,
          'v3.56 ER356: a v3.55 log (%r)' % s.er_mode)
    s, r = run(V356ER_NOT)
    check(s.er_tsite == 'off' and s.er['migr_fail'] == 1 and 'NOT written: tried again at the next start' in r and
          'Tremer site off' in r, 'v3.56 ER356: the write failed, the site differs (%r %r)' % (s.er_tsite, dict(s.er)))
    s, r = run(V333_END)
    check(s.er_mode is None and 'enemies return:' not in r, 'v3.56 ER356: no lines, no summary')
    # v3.56 MERGE: the one world-visit rule writes RI356's visits lines; Enemies Return's summary counts them (worlds 2..8)
    m = (V356ER.replace('10:00:10.000 world visit: entered world 2 at room 1 (from stage 1): world entry 1 of this session',
                        '10:00:05.000 visits: world visit 1A2B3C4D begins: stage 1 entered (room 3; world entry 1 of this session)\n'
                        '10:00:10.000 visits: world visit 0F0E0D0C begins: stage 2 entered (room 1; world entry 2 of this session)')
         .replace("10:00:30.000 world visit: room 2:4 after a save load: no room change, no world entry (the save's world visit goes on)",
                  "10:00:30.000 visits: room 2:4 after a load (a save applied: the enemy manager's stage -2): no room or world entry; "
                  'world visit 0F0E0D0C goes on (room entries 1)')
         .replace('10:01:00.000 world visit: entered world 2 at room 1 (from stage 1): world entry 2 of this session',
                  '10:01:00.000 visits: world visit 22334455 begins: stage 2 entered (room 1; world entry 4 of this session)')
         .replace("10:01:30.000 world visit: room 2:3 after a save load: no room change, no world entry (the save's world visit goes on)",
                  "10:01:30.000 visits: room 2:3 after a load (a save applied: the enemy manager's stage -2): no room or world entry; "
                  'world visit 22334455 goes on (room entries 2)'))
    check(m.count('visits: ') == 5 and 'world visit: entered' not in m and 'after a save load' not in m, 'v3.56 MERGE: the merged log made')
    s, r = run(m)
    check(s.er['entries'] == 2 and s.er['loads'] == 2 and 'world visits: 2 entr(ies), 2 load(s) (no room change)' in r,
          'v3.56 MERGE: Enemies Return counts the visits lines (worlds only) (%r)' % dict(s.er))
    vl = [x for x in r.splitlines() if x.startswith('  visits: ')]
    check(len(vl) == 1 and '3 world visit(s) begun' in vl[0] and "marked by a save applied: the enemy manager's stage -2 2" in vl[0],
          'v3.56 MERGE: the visits summary (%r)' % vl)
    s, r = run(V333_END + '10:00:10.000 visits: world visit 0F0E0D0C begins: stage 2 entered (room 1; world entry 2 of this session)\n')
    check('enemies return:' not in r, 'v3.56 MERGE: visit counts alone do not make the Enemies Return line speak')


# v3.56 PV356: the Effects page's preview (preview.inc): the install line, two pauses' look layers, one not kept, the page
# over a pause (Thermal with its heat layer, Spirit Vision with its spirit layer), the title scene, a failure, an ANOMALY
V356PV = """10:00:00.050 screen effects: the Effects page's preview: with no paused game SH4 Refined's own scene (PreviewScene=Scene); a pause keeps Thermal's heat and Spirit Vision's ghosts and soul fires for it: on (PreviewLayers=1)
10:00:10.000 [v] screen effects: the preview scene laid out for 2560x1440: 1932 room, 180 light, 126 figure, 105 ghost, 114 cabinet vertices
10:00:11.000 screen effects: the Effects page's preview: Thermal over SH4 Refined's preview scene with the scene's heat (figure, footprints)
10:00:12.000 screen effects: the Effects page's preview: Spirit Vision over SH4 Refined's preview scene with the scene's spirit (ghost glow, soul fire)
10:00:13.000 screen effects: the Effects page's preview: CRT over SH4 Refined's preview scene
10:01:00.000 [v] screen effects: the pause's look layers kept for the Effects page: heat on (3 bodies, 2 footprint(s)), spirit on (1 ghost(s), 3 soul fire(s), 40 aura sprite(s)); 2560x1440, targets made (the preview's 28.1 MB), 1.84 ms
10:01:05.000 screen effects: the Effects page's preview: Thermal over the paused scene with the pause's heat layer (3 bodies, 2 footprint(s))
10:01:06.000 screen effects: the Effects page's preview: Spirit Vision over the paused scene with the pause's spirit layer (1 ghost(s), 3 soul fire(s), 40 aura sprite(s))
10:02:00.000 [v] screen effects: the pause's look layers kept for the Effects page: heat on (1 body, 0 footprint(s)), spirit off (0 ghost(s), 0 soul fire(s), 0 aura sprite(s)); 2560x1440, targets kept from an earlier pause (the preview's 28.1 MB), 0.92 ms
10:03:00.000 [v] screen effects: the pause's look layers not kept: the pause picture is not on the GPU this time (Thermal / Spirit Vision show their palette / edges on the Effects page from this pause)
10:04:00.000 screen effects: the pause's look layers could not be copied (00000000 at 00000000; 1 of 3 before they are off); the clean picture was drawn back
10:05:00.000 ANOMALY: screen effects: the preview scene's draw faulted: off for this session (PreviewImage / the hallway instead)
"""

# v3.58 PV358: Preview Off / Stock / Live, Filter Strength, the migrations, the stock picture
V358PV = """10:00:00.040 screen effects: [ScreenEffects] PreviewScene=Scene (v3.56, hidden) is now Preview=Live (v3.58: the Effects row Preview; written, the old key removed)
10:00:00.041 screen effects: [ScreenEffects] FilterStrength=Medium is v3.15's (unread since v3.16): now High, the strength of v3.16 - v3.57 (written with the marker FilterStrengthV=358)
10:00:00.050 screen effects: the Effects page's preview: Preview=Live (the title menu: the stock picture, else PreviewImage; a pause: its scene); the stock picture D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.dds: present; a pause keeps Thermal's heat and Spirit Vision's ghosts and soul fires for it: on (PreviewLayers=1); Filter Strength High
10:00:11.000 screen effects: the Effects page's preview: Thermal over the stock picture (SH4Refined_preview_stock.dds)
10:00:12.000 screen effects: the Effects page's preview: CRT over the stock picture (SH4Refined_preview_stock.dds) (Filter Strength Low)
10:00:13.000 screen effects: the Effects page's preview: off (Preview Off) over the game's own menu background (page 4)
10:00:14.000 screen effects: the stock picture D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.dds is missing: Preview Stock shows SH4 Refined's own scene instead
10:00:15.000 screen effects: Filter Strength Low: the plain picture could not be copied (1 of 3): this frame shows the filter at High
10:01:05.000 screen effects: the Effects page's preview: Thermal over the paused scene with the pause's heat layer (3 bodies, 2 footprint(s)) (Filter Strength Medium)
"""


# v3.86 PV: the depth layer's lines (used, no file, damaged) and an Environment page's plain picture
V386PV = """10:00:00.050 screen effects: the Effects page's preview: Preview=Live (the title menu: the stock picture, else PreviewImage; a pause: its scene); the stock picture D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.dds: present (with its layer files, the depth included); a pause keeps Thermal's heat and Spirit Vision's ghosts and soul fires for it: on (PreviewLayers=1); Filter Strength High
10:00:05.000 screen effects: the picture's depth layer D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.depth: used (1280x360, her view depth 590)
10:00:05.001 screen effects: the Effects page's preview: plain (Environment: the filter Thermal left out) over the stock picture (SH4Refined_preview_stock.dds)
10:00:06.000 screen effects: the picture's depth layer D:\\GOGGalaxy\\Games\\Silent Hill 4\\preview.depth: no file (the Fog rows do not show on this picture)
10:00:07.000 screen effects: the picture's depth layer D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_mine.depth: not used: not this picture's (another F7 shot) (the Fog rows do not show on this picture)
"""


V359PV = """10:00:00.050 screen effects: the Effects page's preview: Preview=Live (the title menu: the stock picture, else PreviewImage; a pause: its scene); the stock picture D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.dds: present (with its heat and spirit layer files); a pause keeps Thermal's heat and Spirit Vision's ghosts and soul fires for it: on (PreviewLayers=1); Filter Strength High
10:00:05.000 screen effects: the picture's heat layer D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.heat: used (1280x720, 160 KB)
10:00:05.001 screen effects: the Effects page's preview: Thermal over the stock picture (SH4Refined_preview_stock.dds) with the picture's heat layer (SH4Refined_preview_stock.heat)
10:00:06.000 screen effects: the picture's spirit layer D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_stock.spirit: not used: not this picture's (another F7 shot) (Spirit Vision shows its look over the picture only)
10:00:06.001 screen effects: the Effects page's preview: Spirit Vision over the stock picture (SH4Refined_preview_stock.dds)
10:00:07.000 screen effects: the Shadows page's preview: Preview Stock: the still picture alone: the stock picture (SH4Refined_preview_stock.dds) (the split shadows only over a paused game, Live)
10:00:08.000 screen effects: the Shadows page's preview: Preview Live: the still picture alone: the stock picture (SH4Refined_preview_stock.dds) (the split shadows only over a paused game, Live)
10:01:00.000 screen effects: F7's look layers for preview.dds: heat saved preview.heat (2 bodies, 0 footprint(s); 4.3 % of the picture, 160 KB); spirit saved preview.spirit (0 ghost(s), 2 soul fire(s), 17 aura sprite(s); 9.8 % of the picture, 360 KB); 61.2 ms
10:01:10.000 screen effects: F7's look layers for preview.dds: heat saved preview.heat (1 body, 3 footprint(s); 2.0 % of the picture, 80 KB); spirit none (not a frame of play); 40.0 ms
10:01:20.000 screen effects: F7's look layers for preview.dds: heat none ([ScreenEffects] PreviewLayers=0); spirit none ([ScreenEffects] PreviewLayers=0); the older layer file(s) of that name removed; 0.4 ms
10:01:30.000 screen effects: F7: no picture taken: the game left play before the frame after the press (press F7 again)
10:01:40.000 ANOMALY: screen effects: loading the picture's heat layer faulted: the picture layers are off for this session
"""


# v3.60 PV360: F7 makes the user's own set: the start line with yours, the migration, a page over yours, F7 let go, the
# 2 s hold, the choice changes, a damaged picture, leftovers, a failure, the Shadows page over yours
V360PV = """10:00:00.040 screen effects: your F7 picture preview.dds (stamp FA26AE47, with its heat and spirit layer files) is now your own preview set SH4Refined_preview_mine.dds (copied once, v3.60; preview.dds stays PreviewImage)
10:00:00.050 screen effects: the Effects page's preview: Preview=Stock (the stock picture on the title menu and in a pause); the stock picture D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_mine.dds (yours, from F7): present (with its heat and spirit layer files); a pause keeps Thermal's heat and Spirit Vision's ghosts and soul fires for it: on (PreviewLayers=1); Filter Strength High
10:00:05.000 screen effects: the picture's heat layer D:\\GOGGalaxy\\Games\\Silent Hill 4\\SH4Refined_preview_mine.heat: used (1280x720, 167 KB)
10:00:05.001 screen effects: the Effects page's preview: Thermal over your picture (SH4Refined_preview_mine.dds) with the picture's heat layer (SH4Refined_preview_mine.heat)
10:00:06.000 screen effects: the Shadows page's preview: Preview Stock: the still picture alone: your picture (SH4Refined_preview_mine.dds) (the split shadows only over a paused game, Live)
10:01:00.000 screen effects: F7's look layers for SH4Refined_preview_mine.dds: heat saved SH4Refined_preview_mine.heat (2 bodies, 0 footprint(s); 4.5 % of the picture, 167 KB); spirit saved SH4Refined_preview_mine.spirit (0 ghost(s), 2 soul fire(s), 0 aura sprite(s); 1.3 % of the picture, 50 KB); 136.6 ms
10:01:00.200 screen effects: F7: your preview picture is in place: SH4Refined_preview_mine.dds (1280x720, with its heat and spirit layer files); Preview Stock and Live's title menu show it
10:02:00.000 screen effects: F7 held 2 s: your preview picture set moved aside to SH4Refined_preview_mine_old.dds (3 of 3 file(s); the shot just taken dropped): the shipped picture shows
10:02:00.001 screen effects: the stock picture is now the shipped one: SH4Refined_preview_stock.dds (F7 held)
10:02:10.000 screen effects: F7 held 2 s: you have no preview picture of your own (the shot just taken dropped): the shipped picture shows
10:02:20.000 screen effects: the Effects page's preview: Spirit Vision over the stock picture (SH4Refined_preview_stock.dds)
10:03:00.000 screen effects: F7: your preview picture is in place: SH4Refined_preview_mine.dds (1280x720, with its heat layer file); Preview Stock and Live's title menu show it
10:03:00.001 screen effects: the stock picture is now yours: SH4Refined_preview_mine.dds (F7)
10:04:00.000 screen effects: your preview picture SH4Refined_preview_mine.dds is not used: cut short (not the size its header says): the shipped picture instead
10:04:00.001 screen effects: the stock picture is now the shipped one: SH4Refined_preview_stock.dds (a page opened)
10:05:00.000 screen effects: F7: 2 file(s) of an unfinished shot or copy removed (SH4Refined_preview_mine_new.dds, temp files): the game closed before it was in place
10:06:00.000 screen effects: F7: the shot could not be put in place as SH4Refined_preview_mine.dds (error 5): your set stays as it was
"""


def test_pv360():  # v3.60 PV360
    s, r = run(V333_END + V360PV)
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv_mine['start'] == 1 and s.pv_mine['copied'] == 1 and s.pv_minemig == ('preview.dds', 'FA26AE47', 'with its heat and spirit layer files') and
          s.pv_mine['saved'] == 2 and s.pv_mine['held'] == 1 and s.pv_mine['heldnone'] == 1 and s.pv_mine['left'] == 2 and
          s.pv_mine['savefail'] == 1 and s.pv_minebad['cut short (not the size its header says)'] == 1 and
          s.pv_minenow == {'the shipped one': 2, 'yours': 1},
          'v3.60 PV360: the user\'s set lines read (%r %r %r %r)' % (s.pv_mine, s.pv_minemig, s.pv_minebad, s.pv_minenow))
    check(s.pv_page[('Thermal', 'your picture + its heat file')] == 1 and s.pv_page[('Spirit Vision', 'the stock picture')] == 1 and
          s.pv_shstock['Stock: your picture (SH4Refined_preview_mine.dds)'] == 1 and s.pv_f7['both'] == 1 and
          s.pv_lay[('heat', 'used')] == 1,
          'v3.60 PV360: the page over your picture, the Shadows page, F7\'s layers (%r %r %r)' % (s.pv_page, s.pv_shstock, s.pv_f7))
    check(len(pv) == 1 and '(heat and spirit layer files) (yours, from F7)' in pv[0] and
          'your picture: copied once from preview.dds x1, saved by F7 x2, F7 failed x1, moved aside by a hold x1, a hold with no set x1, '
          'unfinished file(s) removed x2 [not used: cut short (not the size its header says) x1] (the stock picture became the shipped one x2, '
          'yours x1)' in pv[0] and 'Thermal over your picture + its heat file x1' in pv[0], 'v3.60 PV360: the summary line (%r)' % pv)
    check(not [v for v in s.warnings.values() if v[3].startswith(('screen effects: your F7 picture', 'screen effects: F7: your preview',
                                                                   'screen effects: F7 held', 'screen effects: the stock picture is now'))],
          'v3.60 PV360: no ordinary line of the user\'s set lands in the warnings')


V361DF = """10:00:00.100 depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to 10012340); DepthOfField Always, Strength Ultra; probe on (once per room); preview on (the Screen Effects page, 0x526A53)
10:00:01.000 depth of field: the device's surfaces: back buffer 3840x2160 X8R8G8B8 (22), multisample 0; depth-stencil 3840x2160 D24S8 (75), multisample 0: ok
10:00:02.000 depth of field: the depth probe's read back gave wrong pixels (3840x2160 via the lockable render target): test patches drawn as codes 5 1 7 3 read back as 0 0 0 0: the read back is not trusted on this backend: every room is drawn unprobed from now on
10:00:02.000 [v] depth of field: stage 7 room 6: depth probe (3840x2160, 0 samples, 0.46 ms, read back ok via the lockable render target): codes 0 0 0 0 0 0 0 0 0 (the largest 0 %); her figure 0 sample(s), nearest code -1 (her depth 643 = code 2): not probed: the read back gave wrong pixels: on
10:00:03.000 depth of field: stage 7 room 4: off in this room: the depth probe found flat (one depth almost everywhere: cleared or overwritten): off in this room (its line above has the codes; [ScreenEffects] DofProbe=0 draws every room unprobed)
10:00:04.000 depth of field: not drawn yet this session: stage 7 room 4 asked for it in 109 frame(s), drawn in none (the room's depth probe turned it off 100, the room's depth probe is pending 9); probe: flat (one depth almost everywhere: cleared or overwritten): off in this room
10:00:05.000 depth of field: the preview's depth for D:\\game\\SH4Refined_preview_stock.dds: the heat layer's bodies (1 body; the subject 589..692 x 317..694, her feet at 96 % of the height): she stays sharp, the background blurs; 1280x720, 9.1 ms
10:00:06.000 depth of field: the preview's depth for SH4 Refined's scene: the scene's figure (1 body; the subject 10..20 x 10..90, her feet at 70 % of the height): she stays sharp, the background blurs; 1280x720, 4.0 ms
10:00:07.000 depth of field: the preview's depth for D:\\game\\preview.dds could not be made (1280x720): the sample depth instead
"""


def test_df361():  # v3.61 DF361
    s, r = run(V333_END + V361DF)
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(s.dof_badread == ('10:00:02', 'the lockable render target', '5 1 7 3', '0 0 0 0') and s.dof_probe['bad read back'] == 1 and
          s.dof_surf == [('3840', '2160', 'X8R8G8B8', '0', 'D24S8', '0', 'ok')] and s.dof_roomoff == 1 and
          s.dof_noneyet and s.dof_noneyet[0][:2] == ('7:4', 109) and
          s.dof_pvdepth == {"the heat layer's bodies": 1, "the scene's figure": 1, 'could not be made': 1},
          'v3.61 DF361: the lines read (%r %r %r %r %r %r)' % (s.dof_badread, dict(s.dof_probe), s.dof_surf, s.dof_roomoff, s.dof_noneyet,
                                                               dict(s.dof_pvdepth)))
    check(line and 'READ BACK GAVE WRONG PIXELS from 10:00:02 (the lockable render target: drawn 5 1 7 3, read 0 0 0 0)' in line[0] and
          'surfaces: back buffer 3840x2160 X8R8G8B8 (ms 0), depth-stencil D24S8 (ms 0): ok' in line[0] and
          'NOT DRAWN YET in 1 room line(s) (first 7:4, 109 frames' in line[0] and 'probes: bad read back 1' in line[0] and
          "preview depth: could not be made 1, the heat layer's bodies 1, the scene's figure 1" in line[0],
          'v3.61 DF361: the summary line (%r)' % line)
    s0, r0 = run(V333_END)
    check(s0.dof_badread is None and not s0.dof_surf and not s0.dof_pvdepth and 'READ BACK GAVE' not in r0, 'v3.61 DF361: none of its lines, nothing said')


# v3.61 PV361: the cold layer (Thermal without the picture's ghosts) and F7's real-time shadows, as preview.inc writes them
V361PV = """10:00:00.050 screen effects: the Effects page's preview: Preview=Stock (the stock picture on the title menu and in a pause); the stock picture D:\\\\GOGGalaxy\\\\Games\\\\Silent Hill 4\\\\SH4Refined_preview_mine.dds (yours, from F7): present (with its heat and spirit layer files); a pause keeps Thermal's heat and Spirit Vision's ghosts and soul fires for it: on (PreviewLayers=1); Filter Strength High
10:00:05.000 screen effects: the picture's cold layer D:\\\\GOGGalaxy\\\\Games\\\\Silent Hill 4\\\\SH4Refined_preview_stock.cold: used (1280x720, 15 KB) (the shipped set's: your picture is the same shot)
10:00:05.001 screen effects: the picture's heat layer D:\\\\GOGGalaxy\\\\Games\\\\Silent Hill 4\\\\SH4Refined_preview_mine.heat: used (1280x720, 94 KB)
10:00:05.002 screen effects: the Effects page's preview: Thermal over your picture (SH4Refined_preview_mine.dds) with the picture's heat layer (SH4Refined_preview_mine.heat), its ghosts hidden (SH4Refined_preview_stock.cold)
10:00:06.000 screen effects: the picture's cold layer D:\\\\GOGGalaxy\\\\Games\\\\Silent Hill 4\\\\preview.cold: no file (Thermal shows the picture's ghosts)
10:00:06.001 screen effects: the Effects page's preview: Thermal over the preview picture (PreviewImage) with its ghosts hidden (preview.cold)
10:01:00.000 screen effects: F7's look layers for SH4Refined_preview_mine.dds: heat saved SH4Refined_preview_mine.heat (4 bodies, 0 footprint(s); 2.5 % of the picture, 94 KB); spirit saved SH4Refined_preview_mine.spirit (3 ghost(s), 4 soul fire(s), 74 aura sprite(s); 2.8 % of the picture, 105 KB); cold saved SH4Refined_preview_mine.cold (3 ghost(s) filled in; 0.4 % of the picture, 15 KB); 52.1 ms
10:01:00.001 screen effects: F7: real-time shadows in this picture: none: the game's Shadows are Off (Effects > Shadows > Shadows On, then F7 again for a picture with them)
10:02:00.000 screen effects: F7's look layers for SH4Refined_preview_mine.dds: heat saved SH4Refined_preview_mine.heat (1 body, 0 footprint(s); 2.0 % of the picture, 80 KB); spirit saved SH4Refined_preview_mine.spirit (0 ghost(s), 1 soul fire(s), 0 aura sprite(s); 0.3 % of the picture, 12 KB); cold none (no ghost in that frame); the older layer file(s) of that name removed; 40.0 ms
10:02:00.001 screen effects: F7: real-time shadows in this picture: yes (the game drew them in that frame)
10:03:00.000 screen effects: the pause's look layers kept for the Effects page: heat on (2 bodies, 0 footprint(s)), spirit on (1 ghost(s), 2 soul fire(s), 40 aura sprite(s); the ghosts alone kept for Thermal's preview); 2560x1440, targets made (the preview's 42.2 MB), 41.20 ms
10:03:05.000 screen effects: the pause's ghosts filled in for Thermal's preview: 2133 pixel(s) of 1280x720 (0.2 %), 38.4 ms
10:03:05.001 screen effects: the Effects page's preview: Thermal over the paused scene with the pause's heat layer (2 bodies, 0 footprint(s)), its ghosts hidden (the pause's ghosts filled in)
10:04:00.000 screen effects: the pause's ghosts not filled in for Thermal's preview: no ghost pixel in the picture (12.5 ms)
"""


def test_pv361():  # v3.61 PV361
    s, r = run(V333_END + V361PV)
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv_cold == {'f7saved': 1, 'f7none': 1, 'kept': 1, 'pausefilled': 1, 'pausenot': 1} and s.pv_f7sh == {'off': 1, 'yes': 1},
          'v3.61 PV361: the cold layer and F7 shadow lines read (%r %r)' % (s.pv_cold, s.pv_f7sh))
    check(s.pv_f7['both'] == 2 and not s.pv_f7why and s.pv['kept'] == 1, 'v3.61 PV361: F7\'s line with its cold part still reads (%r %r)' % (s.pv_f7, s.pv_f7why))
    check(s.pv_lay[('cold', 'used')] == 1 and s.pv_lay[('cold', 'no file')] == 1 and s.pv_lay[('heat', 'used')] == 1, 'v3.61 PV361: the cold file (%r)' % s.pv_lay)
    check(s.pv_page[('Thermal', 'your picture + its heat file (ghosts hidden)')] == 1 and
          s.pv_page[('Thermal', 'the picture (ghosts hidden)')] == 1 and s.pv_page[('Thermal', "a pause + its heat layer (ghosts hidden)")] == 1,
          'v3.61 PV361: the page with its ghosts hidden (%r)' % s.pv_page)
    check(len(pv) == 1 and 'Thermal without ghosts: F7 cold layer saved x1, F7 without one (no ghost) x1, pause ghosts kept x1, '
          'pause ghosts filled in x1, pause ghosts NOT filled in x1, F7 shadows: ' in pv[0], 'v3.61 PV361: the summary line (%r)' % pv)
    check(not [v for v in s.warnings.values() if 'cold' in v[3] or 'ghosts filled' in v[3] or 'real-time shadows' in v[3]],
          'v3.61 PV361: no ordinary line of the cold layer lands in the warnings')


# v3.61 MERGE: the read back's test patches came back wrong (the RTX 5080 tester's zeros): one line, not trusted
V361RB = V333_END + """10:00:01.000 read back: GPU -> CPU through a lockable render target on this backend (CopyRects, then LockRect; first used by a pixel check's test patches, 32x4): the pixel checks and the depth probe read back this way
10:00:01.010 read back: the GPU -> CPU read back gave wrong pixels (found by a pixel check: a pixel check's test patches, 32x4 via lockable render target: cleared to C03070B0 80C02050 4010E090 E0A05010, read back as 00000000 00000000 00000000 00000000): not trusted for this session: the pixel checks are not run (read-back unreliable) and the depth probe does not probe (depth of field drawn unprobed)
10:00:05.000 depth of field: the read back is not trusted on this backend (a pixel check's test patches came back wrong): every room is drawn unprobed from now on
"""


# v3.63 WP363: Stretch Panes, Room 302's window look-out (widescreen.inc / winpanes.inc)
V363WP = """10:00:00.051 widescreen: Room 302's window views: full width and the stock pan +-1 at every shape ([Window] WindowViewPan=Stretch): stretch panes, the window frame wider so one post sits at each screen edge at the pan ends (16:10 1130, 16:9 1199, 21:9 1438, 32:9 1881 canvas units, stock 1024; only the glass's plain middle, texels 56 .. 184, widened; the posts moved out); the flush 00564210 rewrites the frame's batches by return address (0054C897 the glass; 0054C9A3 / 0054CA77 / 0054CB3D / 0054CBF3 the posts), the textures checked (tw_cars.bin:4 keys 77401db8a348ce0c / 297390163c2652bc); any check fails: Full's look (the post drawn on); the yaw clamps 0054BC13 / 0054BB0B are left stock
10:02:30.000 [v] widescreen: Room 302 window view: the game's view (wide, not cropped)
10:02:31.000 widescreen: Room 302's window view at 3440x1440: full width, the stock pan +-1; stretch panes: the window 1433 canvas units wide (stock 1024), its plain glass middle x1.80, one post at each screen edge at the pan ends
10:02:33.000 widescreen: Room 302's window view reached the left end (yaw -1.000): stretch panes, the post's outer edge 9.4 px beyond the screen edge
10:02:35.000 widescreen: Room 302's window view reached the right end (yaw 1.000): stretch panes, the post's outer edge 5.6 px beyond the screen edge
10:04:00.000 widescreen: Room 302's window view at 5120x1440: full width, the stock pan +-1; stretch panes: the window 1881 canvas units wide (stock 1024), its plain glass middle x2.67, one post at each screen edge at the pan ends
"""
V363WP_NO = """10:00:00.051 widescreen: Room 302's window views: full width and the stock pan +-1 at every shape ([Window] WindowViewPan=Stretch): stretch panes, the window frame wider so one post sits at each screen edge at the pan ends (16:10 1130, 16:9 1199, 21:9 1438, 32:9 1881 canvas units, stock 1024; only the glass's plain middle, texels 56 .. 184, widened; the posts moved out); the flush 00564210 rewrites the frame's batches by return address (0054C897 the glass; 0054C9A3 / 0054CA77 / 0054CB3D / 0054CBF3 the posts), the textures checked (tw_cars.bin:4 keys 77401db8a348ce0c / 297390163c2652bc); any check fails: Full's look (the post drawn on); the yaw clamps 0054BC13 / 0054BB0B are left stock
10:01:00.000 widescreen: stretch panes: the window frame's texture clip 0BADF00D is not the stock one (a frame texture is not the stock picture (its key differs)): the frame's post is drawn on instead (WindowViewPan=Full's look)
10:01:00.001 widescreen: Room 302's window view: stretch panes not drawn (a frame texture is not the stock picture (its key differs)): the frame's post drawn on (WindowViewPan=Full's look)
10:01:00.002 widescreen: Room 302's window view at 2560x1440: full width, the stock pan +-1; the frame's post drawn on 0 | 0 px beyond the frame
10:01:02.000 widescreen: Room 302's window view reached the left end (yaw -1.000): 318 | 0 px drawn on
10:01:03.000 widescreen: Room 302's window view reached the right end (yaw 0.400): stretch panes, the post's outer edge 0.0 px beyond the screen edge
"""


# v3.63.3 WP3633: the street's reach behind Room 302's window (winreach.inc): the start line, a view, a story look held
V3633WR = V363WP + """10:00:00.052 widescreen: Room 302's window views: the street's reach matched to 4:3's ([Window] WindowViewReach=Match): at the pan ends the street shows no farther than 4:3 shows (69.51 | 69.42 deg off the window's axis, left | right, to the post's opaque edge); it turns +-42.7 deg at 16:10, +-39.8 16:9, +-31.1 21:9, +-18.5 32:9 (stock 47.5), the frame's pan unchanged; a story look held inside it only if it would show more (0054BDAA hooked)
10:04:00.001 widescreen: Room 302's window view at 5120x1440: the street's reach matched to 4:3's ([Window] WindowViewReach=Match): it turns +-18.47 deg at the pan ends (k 0.3889, stock 47.50), the frame's pan unchanged; the farthest street shown 69.46 | 69.42 deg off the window's axis (left | right; 4:3 69.51 | 69.42; the stock turn here 97.50 | 97.46)
10:05:00.000 widescreen: Room 302's window view at 5120x1440: a story look (yaw 1.000, pitch 1.000, fov 40 deg): held so the street shows no farther than 4:3 shows (the farthest street shown 24.26 | 69.42 deg; 4:3's free look 69.51 | 69.42)
10:05:00.001 widescreen: Room 302's window view: the story look turns the street 22.51 deg (its own 47.50)
"""
V3633WR_NO = V363WP + """10:00:00.040 widescreen: [Window] WindowViewReach=Wide is not Match or Full: Match
10:00:00.052 widescreen: unexpected bytes at 0054BDAA (E8 11 22 33 ...): the window view's street turns the stock +-47.5 deg (its reach is not matched to 4:3's)
10:06:00.000 widescreen: Room 302's window view at 5120x1440: the street's reach matched to 4:3's ([Window] WindowViewReach=Match): it turns +-18.47 deg at the pan ends (k 0.3889, stock 47.50), the frame's pan unchanged; the farthest street shown 75.10 | 69.42 deg off the window's axis (left | right; 4:3 69.51 | 69.42; the stock turn here 97.50 | 97.46)
10:07:00.000 widescreen: Room 302's window view: the street's reach not matched (the camera's zoom is not 1 / S): the stock turn for this frame
"""
V3633WR_FULL = V363WP + """10:00:00.052 widescreen: Room 302's window views: the street turns the stock +-47.5 deg at every shape ([Window] WindowViewReach=Full: v3.63.2; with Stretch panes the street shows farther than 4:3 at the pan ends); 0054BDAA left stock
"""


def test_wr3633():  # v3.63.3 WP3633
    s, r = run(V333_END + V3633WR)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.wr_in == 'Match (+-42.7 16:10, +-39.8 16:9, +-31.1 21:9, +-18.5 32:9 deg)' and
          s.wr_views == [('10:04:00', '5120x1440', 0.3889, 18.47, 69.46, 69.42, 69.51, 69.42, 97.5, 97.46)] and
          s.wr_story == [('10:05:00', '5120x1440', 40, True)] and not s.wr_no and not s.ws_other and
          s.ws_look == 'in (stretch panes)' and len(s.ws_views) == 2,
          'v3.63.3 WP3633: the reach lines read (%r %r %r %r %r)' % (s.wr_in, s.wr_views, s.wr_story, s.wr_no, s.ws_other))
    check(len(ws) == 1 and "; the street's reach Match (+-42.7 16:10" in ws[0] and
          'k 0.389 (+-18.5 deg) at 5120x1440; the farthest street shown 69.46 deg, 4:3 69.51' in ws[0] and
          '1 story look(s), 1 held' in ws[0] and 'NOT matched' not in ws[0], 'v3.63.3 WP3633: the summary (%r)' % ws)
    check(not [v for v in s.warnings.values() if 'widescreen' in v[3]], 'v3.63.3 WP3633: no line of a working start is a warning')
    s, r = run(V333_END + V3633WR_NO)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    warn = [v for v in s.warnings.values() if 'widescreen' in v[3]]
    check(s.wr_in == 'NOT IN (bytes not stock at 0054BDAA)' and s.ws_look == 'in (stretch panes)' and len(s.wr_no) == 1 and
          len(s.ws_other) == 1 and 'WindowViewReach=Wide' in s.ws_other[0][1],
          'v3.63.3 WP3633: not in, a refusal, an unknown word (%r %r %r)' % (s.wr_in, s.wr_no, s.ws_other))
    check(len(warn) == 3 and len(ws) == 1 and "the street's reach NOT IN (bytes not stock at 0054BDAA)" in ws[0] and
          'NOT matched in 1 frame line(s) (the camera\'s zoom is not 1 / S)' in ws[0],
          'v3.63.3 WP3633: the bytes, the street shown too far and the refusal are warnings (%r %r)' % (warn, ws))
    s, r = run(V333_END + V3633WR_FULL)
    check(s.wr_in == 'Full (v3.63.2: the stock turn)' and not s.ws_other, 'v3.63.3 WP3633: Full read (%r)' % s.wr_in)
    s, r = run(V333_END + V363WP)  # v3.63's lines alone: no reach part
    check(s.wr_in is None and "the street's reach" not in r, "v3.63.3 WP3633: none of its lines, no reach part")


def test_wp363():  # v3.63 WP363
    s, r = run(V333_END + V363WP)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_look == 'in (stretch panes)' and
          s.ws_views == [('10:02:31', '3440x1440', '1 (stretch)', 'window 1433 wide'),
                         ('10:04:00', '5120x1440', '1 (stretch)', 'window 1881 wide')] and
          s.ws_ends == Counter({'left': 1, 'right': 1}) and
          s.ws_st_edges == [('10:02:33', 'left', 9.4), ('10:02:35', 'right', 5.6)] and not s.ws_st_fail and not s.ws_other,
          'v3.63 WP363: the Stretch Panes lines read (%r %r %r %r %r)' % (s.ws_look, s.ws_views, s.ws_st_edges, s.ws_st_fail, s.ws_other))
    check(len(ws) == 1 and "Room 302's window views in (stretch panes) (2 view(s), ends left 1 / right 1: " in ws[0] and
          "stretch panes: the posts' outer edges 5.6 .. 9.4 px beyond the screen edge" in ws[0] and 'fell back' not in ws[0],
          'v3.63 WP363: the summary line (%r)' % ws)
    check(not [v for v in s.warnings.values() if 'widescreen' in v[3]], 'v3.63 WP363: no line of a working start is a warning')
    s, r = run(V333_END + V363WP_NO)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_look == 'in (stretch panes)' and len(s.ws_st_fail) == 2 and
          s.ws_views == [('10:01:00.002'[:8], '2560x1440', '1 (full)', 'post 0 | 0')] and s.ws_ends == Counter({'left': 1, 'right': 1}) and
          s.ws_st_edges == [('10:01:03', 'right', 0.0)] and not s.ws_other,
          'v3.63 WP363: a fallback read (%r %r %r %r)' % (s.ws_st_fail, s.ws_views, s.ws_st_edges, s.ws_other))
    check(len(ws) == 1 and 'stretch panes fell back to the drawn-on post 2 time(s) (a frame texture is not the stock picture (its key differs))' in ws[0],
          'v3.63 WP363: the fallback in the summary (%r)' % ws)
    warn = [v for v in s.warnings.values() if 'stretch panes' in v[3]]
    check(len(warn) == 3, 'v3.63 WP363: the refused clip, the fallback and the short post are warnings (%r)' % warn)
    s, r = run(V333_END + V362WS)  # v3.62's Full start line still reads as Full
    check(s.ws_look == 'in (full pan, the post drawn on)' and not s.ws_st_edges and not s.ws_st_fail,
          'v3.63 WP363: v3.62 Full lines unchanged (%r)' % s.ws_look)


def test_rb361():
    s, r = run(V361RB)
    rb = [x for x in r.splitlines() if x.startswith('  read back: ')]
    check(s.rb_bad == ('10:00:01', 'a pixel check') and s.rb and s.rb[1] == 'ok', 'v3.61 MERGE: the read back not trusted (%r)' % (s.rb_bad,))
    check(len(rb) == 1 and '; NOT TRUSTED from [10:00:01] (found by a pixel check: its test patches came back wrong): the pixel checks '
          'not run' in rb[0], 'v3.61 MERGE: the read back summary: %r' % rb)
    check(not [v for v in s.warnings.values() if v[3].startswith('read back: ')] and 'ANOMALY' not in ''.join(rb),
          'v3.61 MERGE: not a warning, no ANOMALY')
    s, r = run(V345R)
    check(s.rb_bad is None and 'NOT TRUSTED' not in r, 'v3.61 MERGE: a working read back: no such words')


# v3.62 PV362: the shadows drawn on a still picture (built, drawn or why not, given up) and DoF Cut-scenes in the preview
V362PV = """10:00:01.000 screen effects: the preview's drawn shadows for SH4Refined_preview_mine.dds (1280x720): record none (taken before v3.62); heat layer used; 1 body, 1 casting (the tallest 377 tall, feet at row 693); shadow 3075 texels at 491..672 x 637..694; 6.1 ms
10:00:01.001 screen effects: the preview's drawn shadows over your picture (SH4Refined_preview_mine.dds): drawn from its heat layer (Effects > Shadows: Edge and Darkness as in play, live; the light above and behind the camera)
10:00:02.000 screen effects: the preview's drawn shadows over your picture (SH4Refined_preview_mine.dds): none: the game's Shadows are Off (Effects > Shadows > Shadows), as in play
10:00:03.000 screen effects: the preview's drawn shadows for preview.dds (1280x720): record yes (the game drew them in that frame); heat layer not read; 0 bodies, 0 casting (the tallest 0 tall, feet at row -1); shadow 0 texels at 0..0 x 0..0; 0.2 ms
10:00:03.001 screen effects: the preview's drawn shadows over the preview picture (PreviewImage): none drawn: the picture has the game's own real-time shadows (taken with Shadows On)
10:00:04.000 screen effects: the preview's drawn shadows could not be drawn 3 times in a row: off for this session
10:00:05.000 [v] depth of field: the Screen Effects preview: no blur here (Depth of Field Cut-scenes: none in play, so none over the gameplay picture; the Depth of Field page shows it)
"""


def test_pv362():  # v3.62 PV362
    s, r = run(V333_END + V362PV)
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv_sd == {'built': 1, 'built0': 1, 'drawn': 1, 'Shadows Off': 1, 'has its own': 1, 'gaveup': 1, 'dofcut': 1},
          'v3.62 PV362: the drawn shadows lines read (%r)' % s.pv_sd)
    check(len(pv) == 1 and '; drawn shadows: ' in pv[0] and 'GAVE UP (3 failed draws) x1' in pv[0] and
          'DoF Cut-scenes: no blur in the preview x1' in pv[0], 'v3.62 PV362: the summary line (%r)' % pv)  # v3.64 DP364: the words
    check(not [v for v in s.warnings.values() if 'drawn shadows' in v[3] or 'no blur here' in v[3]],
          'v3.62 PV362: no line of the drawn shadows lands in the warnings')


# v3.64 DP364: DoF Cut-scenes blurs no preview, the Depth of Field page included (its own line names the page)
V364DP = """10:00:05.000 [v] depth of field: the Screen Effects preview: no blur here (Depth of Field Cut-scenes: none in play, so none in the preview, on page 4)
10:00:06.000 [v] depth of field: the Screen Effects preview: no blur here (Depth of Field Cut-scenes: none in play, so none in the preview, on page 14, Effects > Depth of Field)
10:00:07.000 depth of field: [ScreenEffects] DofCutDemo=1: Cut-scenes blurs the preview on Effects > Depth of Field (v3.62's demonstration; the default shows no blur for Cut-scenes in any preview)
"""


def test_dp364():  # v3.64 DP364
    s, r = run(V333_END + V364DP)
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv_sd == {'dofcut': 1, 'dofcutpage': 1}, 'v3.64 DP364: both pages read (%r)' % s.pv_sd)
    check(len(pv) == 1 and 'DoF Cut-scenes: no blur in the preview x1' in pv[0] and
          'DoF Cut-scenes: no blur on the Depth of Field page x1' in pv[0], 'v3.64 DP364: the summary line (%r)' % pv)
    check(not [v for v in s.warnings.values() if 'no blur here' in v[3] or 'DofCutDemo' in v[3]],
          'v3.64 DP364: neither line lands in the warnings')


# v3.66 CS366: Full Width, the window story looks, the peep lead-ins, the memory flashes (widescreen.inc)
V366CS = """10:00:00.050 widescreen: cut-scenes: Full Width ([Window] CutsceneView=FullWidth): at a shape wider than 4:3 a story cut-scene shows the picture vanilla shows between its black bars (the 4:3 width, the bars' rows cropped), as large as the screen allows (sides when wider: black, [Window] CutsceneSides=Black), without the bars; a scene without bars: the whole 4:3 frame, sides beside it; play keeps its own width and FOV, films and Room 302's views are not changed (004EF867 / 004EF7E7 / 0041D111 / 004EFC65 hooked)
10:00:00.051 widescreen: cut-scene framing (v3.66): Full Width: the 4:3 width over the whole screen in every scene, top and bottom cut (no sides); Room 302's window story looks: no bars at a wide shape (not with Black Bars) ([Window] CutsceneWindowBars=Off); the peep lead-ins d_050 / d_055 (scenes 32 / 37): framed as story cut-scenes ([Window] CutscenePeepLeadIn=1); the memory flashes (scenes 16 / 17 / 18, 00507CF4): drawn at the picture's own scale ([Window] CutsceneFlash=Zoom)
10:01:00.000 widescreen: cut-scene (stage 2 room 5): the vanilla picture (bars) at 5120x1440: zoom 1.000, shift +0.101, black sides 0 px; it shows rows 131 .. 300 of the 448 and 100 % of the 4:3 width, no bars; Cut-scene View Full Width
10:01:02.000 widescreen: cut-scene 16 flash picture fitted to the picture (x2.667, rows 140 .. 308; Full Width)
10:02:00.000 widescreen: peep lead-in scene 32 (record 0061B6B8): framed as a story cut-scene (Cut-scene View Full Width), not a view
10:02:00.001 widescreen: cut-scene (stage 1 room 2): the vanilla picture (bars) at 5120x1440: zoom 1.000, shift +0.101, black sides 0 px; it shows rows 131 .. 300 of the 448 and 100 % of the 4:3 width, no bars; Cut-scene View Full Width (a peep record's lead-in scene)
10:03:00.000 widescreen: Room 302 window story look (key 47, record 0069843C): no bars (the look-out's framing)
10:03:30.000 widescreen: a full-canvas textured sprite from 004F0000 is drawn 4:3 over a cropped cut-scene (scene 16; flags 00000146)
10:04:00.000 widescreen: Cut-scene View No Bars (was Full Width; Options)
"""


def test_cs366():  # v3.66 CS366: the v3.66 framing lines read and land in the widescreen summary
    s, r = run(V333_END + V366CS)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_cut == ('Full Width', 'FullWidth') and s.ws66 == ('Full Width', 'Off', 1, 'Zoom') and s.ws_crop_fill == 2 and
          len(s.ws_crops) == 2 and s.ws66_story == [('10:03:00', '47', 'no bars')] and
          s.ws66_lead == [('10:02:00', '32', '0061B6B8')] and s.ws66_flash == [('10:01:02', '16', 2.667, 140, 308)] and
          s.ws66_census == [('10:03:30', '004F0000')] and s.ws_sets[-1][1:3] == ('No Bars', 'Full Width') and not s.ws_other,
          'v3.66 CS366: the lines read (%r %r %r %r %r %r)' % (s.ws_cut, s.ws66, s.ws66_story, s.ws66_lead, s.ws66_flash, s.ws_other))
    check(len(ws) == 1 and 'cut-scenes Full Width ([Window] CutsceneView=FullWidth)' in ws[0] and
          '; v3.66 framing (window story looks: bars Off, peep lead-ins as scenes, flashes Zoom), 2 Full Width crop(s), 1 window '
          'story look(s) (1 without bars), lead-in(s) 32, flash scene(s) 16 (x2.667 .. x2.667), other full-canvas sprites over a '
          'crop from 004F0000' in ws[0], 'v3.66 CS366: the summary (%r)' % ws)
    check(not [v for v in s.warnings.values() if 'widescreen' in v[3]], 'v3.66 CS366: none of its lines is a warning')
    s, r = run(V333_END + V362WS)
    check(s.ws66 is None and 'v3.66 framing' not in r and not s.ws_crop_fill, 'v3.66 CS366: a v3.62 log has no v3.66 part')


def test_ft363():  # v3.63 FT363: the lens shift lines read; a crop without a room projection shifted is named
    s, r = run(V333_END + V363FT)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_shift == 'All' and s.ws_shifts == [('10:01:21', 0.0, 0.051, 52344, 610), ('10:02:21', 0.051, 0.051, 0, 0)] and
          len(s.ws_crops) == 2 and not s.ws_other, 'v3.63 FT363: the lines read (%r %r %r)' % (s.ws_shift, s.ws_shifts, s.ws_other))
    check(s.ws_frustum == 'widened' and s.ws_frustum_first == ('10:00:05', 0.75, 0.794) and len(ws) == 1 and
          '; frustum outside crops widened (first at 10:00:05, zoom 0.750)' in ws[0], 'v3.63 FT363 1c: the frustum lines (%r %r)' % (
              s.ws_frustum, s.ws_frustum_first))
    check(len(ws) == 1 and '; lens shift All (2 cut-scene(s) with a shift, 52344 room / prop and 610 shadow projection(s) shifted '
          'with the bodies; 1 with NO room projection shifted (first 10:02:21): the feet may sink)' in ws[0],
          'v3.63 FT363: the summary line (%r)' % ws)
    check(not [v for v in s.warnings.values() if 'widescreen' in v[3]], 'v3.63 FT363: a working start is no warning')
    s, r = run(V333_END + V362WS + V363FT_BAD)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_shift == 'NOT IN (bytes not stock at 004229E5)' and len(ws) == 1 and
          '; lens shift NOT IN (bytes not stock at 004229E5)' in ws[0] and
          [v for v in s.warnings.values() if 'lens shift' in v[3]], 'v3.63 FT363: unexpected bytes (%r %r)' % (s.ws_shift, ws))
    s, r = run(V333_END + V362WS + V363FT_OFF)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_shift == 'Off' and len(ws) == 1 and '; lens shift Off' in ws[0] and not s.ws_other, 'v3.63 FT363: Off (%r)' % ws)
    s, r = run(V333_END + V362WS)
    check(s.ws_shift is None and 'lens shift' not in r, 'v3.63 FT363: a v3.62 log has no lens shift part')



# v3.63.3 GF3633: the game's own ghost arrival lets a ghost in only with its type's files (the tester's 0045D6F6 crash)
V3633GF = V333_END + """10:00:00.400 enemies: ghost arrival: every ghost the game's own arrival brings into your room (00486199) comes only with its type's files resident there ([Gameplay] GhostArriveFiles=1, hidden; v3.63.3)
10:01:00.000 enemies: ghost arrival: ghost 040B0017 (type 0D v1) from room 11 may not come into room 4:16: its type's files are not in this room (it would be made without its model: the 0045D6F6 crash); its record stays where it is (said once a type and room visit)
10:01:00.001 [v] enemies: ghost arrival: ghost 040B0015 (type 08 v1) from room 11 may come into room 4:16: its type's files are here (said once a type and room visit)
10:02:00.000 enemies: ghost arrival: ghost 040B001C (type 0C v1) from room 11 may not come into room 4:12: its type's files are not in this room (it would be made without its model: the 0045D6F6 crash); its record stays where it is (said once a type and room visit)
10:02:30.000 enemies: ghost FFFF000B (type 0B v2) may not come into room 5:5: its files are not in this room (it would be made without its model: the 18:02:55 crash of 2026-11-28); it keeps pursuing you and comes through a later door
"""


def test_gf3633():  # v3.63.3 GF3633
    s, r = run(V3633GF)
    c = s.gf3633
    check(c['on'] == 1 and c['refused'] == 2 and c['let_in'] == 1, 'v3.63.3 GF3633: the counts (%r)' % dict(c))
    check(s.ef361['refused'] == 1, 'v3.63.3 GF3633: EF361\'s refusal still reads as its own (%r)' % dict(s.ef361))
    check('ghost arrival (files gate): on; 2 type / room visit(s) refused for files (0D v1 in room 4:16, 0C v1 in room 4:12), '
          '1 let in with their files' in r, 'v3.63.3 GF3633: the summary')
    s, r = run(V333_END + "10:00:00.400 enemies: ghost arrival: a ghost that does not follow you keeps the game's own answer, its "
               "files unchecked ([Gameplay] GhostArriveFiles=0)\n")
    check(s.gf3633['off'] == 1 and 'ghost arrival (files gate): off (GhostArriveFiles=0); 0 type' in r, 'v3.63.3 GF3633: off')
    s, r = run(V361EF)
    check(not s.gf3633 and 'ghost arrival (files gate)' not in r, 'v3.63.3 GF3633: a v3.61 log reads as before')


# v3.66 PK366: the mod's own folder SH4Refined\: the start lines (layout, the first start's moves) and a game folder's logs
# found in SH4Refined\ (+ logs\moved-from-root\, never pruned)
PK366_OWN = r"""00:00:00.000 SH4 Refined v3.66.0 loading (winmm.dll proxy, game base 00400000)
00:00:00.001 log: level 3 (trace: every decision; [Log] Level 1 normal, 2 verbose, 3 trace = every decision, 4 deep = + per-second samples): verbose cap 128 MB, quotas x10, the Randomizer's per-draw lines on; grep "ANOMALY:" for states a feature should never reach
00:00:00.002 credits: SH4 Refined v3.66.0 by Gear2ndGandalf; QA testers: Perfect End Strange, Lexzeyfer, Prime and EliParker28
00:00:00.003 files: the mod's folder SH4Refined\: settings D:\Game\SH4Refined\SH4Refined.ini, log D:\Game\SH4Refined\SH4Refined.log
00:00:00.004 files: first start in SH4Refined\: SH4Refined\ made; SH4Refined.log -> SH4Refined\SH4Refined.log; SH4Refined.ini copied into SH4Refined\ (checked byte for byte; the game folder's copy is kept for v3.65 and older, no longer read)
"""
PK366_ROOT = r"""00:00:00.000 SH4 Refined v3.66.0 loading (winmm.dll proxy, game base 00400000)
00:00:00.001 log: level 2 (verbose; [Log] Level 1 normal, 2 verbose, 3 trace = every decision, 4 deep = + per-second samples); grep "ANOMALY:" for states a feature should never reach
00:00:00.003 files: the root layout (the game folder): settings D:\Game\SH4Refined.ini, log D:\Game\SH4Refined.log
00:00:00.004 ANOMALY: files: SH4Refined\ cannot be written (make the probe file, error 5; a read-only game folder, Controlled Folder Access or file rights?): the root layout this session
"""


def test_pk366():
    import shutil
    s, r = run(PK366_OWN)
    check(s.level == 3 and s.files_layout == 'SH4Refined\\' and s.files_first.startswith('SH4Refined\\ made;'),
          'v3.66 PK366: level 3, the own layout, the first start read (%r %r %r)' % (s.level, s.files_layout, s.files_first))
    check('log level 3, files in SH4Refined\\' in r and '  files: first start in SH4Refined\\: SH4Refined\\ made;' in r,
          'v3.66 PK366: the report names the layout and the first start')
    s, r = run(PK366_ROOT)
    check(s.files_layout == 'root' and s.files_first is None and 'ROOT LAYOUT (SH4Refined\\ not writable)' in r,
          'v3.66 PK366: the root layout is said (%r)' % s.files_layout)
    s, r = run(V333_END)
    check(s.files_layout is None and 'files in SH4Refined' not in r and 'ROOT LAYOUT' not in r, 'v3.66 PK366: an older log: nothing said')
    d = tempfile.mkdtemp(prefix='logcheck_pk366_')
    try:
        sub = os.path.join(d, 'SH4Refined')
        old = os.path.join(sub, 'logs', 'moved-from-root')
        os.makedirs(old)
        with open(os.path.join(sub, 'SH4Refined.log'), 'w', encoding='ascii', newline='\n') as f:
            f.write(PK366_OWN)
        with open(os.path.join(sub, 'logs', 'SH4Refined 2026-12-02 0900 v3.66.0.log'), 'w', encoding='ascii', newline='\n') as f:
            f.write(PK366_OWN.replace('00:00:00.000', '09:00:00.000'))
        with open(os.path.join(old, 'SH4Refined 2026-11-20 0800 v3.64.0.log'), 'w', encoding='ascii', newline='\n') as f:
            f.write(V333_END)
        with open(os.path.join(d, 'SH4Refined.log'), 'w', encoding='ascii', newline='\n') as f:
            f.write('a stale root log of v3.65 (not read once SH4Refined\\ has logs)\n')
        names = [os.path.relpath(f, d) for f in logcheck.folder_logs(d)]
        check(names == [os.path.join('SH4Refined', 'SH4Refined.log'), os.path.join('SH4Refined', 'logs', 'SH4Refined 2026-12-02 0900 v3.66.0.log'),
                        os.path.join('SH4Refined', 'logs', 'moved-from-root', 'SH4Refined 2026-11-20 0800 v3.64.0.log')],
              'v3.66 PK366: a game folder: SH4Refined\\\'s log, its logs\\, then logs\\moved-from-root\\ (%r)' % names)
        shutil.rmtree(sub)
        names = [os.path.relpath(f, d) for f in logcheck.folder_logs(d)]
        check(names == ['SH4Refined.log'], 'v3.66 PK366: no SH4Refined\\ (the root layout, an older version): the game folder (%r)' % names)
    finally:
        shutil.rmtree(d, ignore_errors=True)


def test_gh370():  # v3.70 Codex GH370-002: the Story Ghosts start / session lines are anchored
    st = ("randomizer: monsters: Story Ghosts appear: Story (the default) ([Randomizer] StoryGhosts 0); Any Time lifts only G-CY flag 130, "
          "G-JA 236, G-RI 38F and G-CY 13E through Cynthia's create wrapper (wrapper installed: private row at 01234567; byte-checked "
          "00615408 / 004B58C0 / 004B59B1, no exe byte written); every crash, event, stock, Richard 5:3 / stage-5 3BF, 0B / 0D v1 guard stays")
    se = ("randomizer: monsters session: Story Ghosts appear Any Time; 3 room plan(s) in Any Time; made past a guard only Any Time lifts: "
          "Cynthia 1, Jasper 0, Richard 2; Cynthia's wrapper in: 4 create(s), flag 13E set for 4, story byte not as before after 0, "
          "0 faulted; 0 Cynthia placement(s) put back (a script word was not stock)")
    check(logcheck.RZM370_SG.match(st) is not None, 'GH370: the real start line matches')
    check(logcheck.RZM370_SG.match(st.replace('Story (the default)', 'Any Time').replace('StoryGhosts 0', 'StoryGhosts 1')) is not None,
          'GH370: the start line in Any Time matches')
    check(logcheck.RZM370_SG.match(se) is not None, 'GH370: the real session line matches')
    check(logcheck.RZM370_SG.match('randomizer: monsters: Story Ghosts appear: BROKEN') is None, 'GH370: a malformed start line fails')
    check(logcheck.RZM370_SG.match(st.replace('Story (the default)', 'Sometimes')) is None, 'GH370: a start line with a wrong mode fails')
    check(logcheck.RZM370_SG.match(st.replace('00615408', '00615409')) is None, 'GH370: a start line with wrong byte-checks fails')
    check(logcheck.RZM370_SG.match(se.replace('Cynthia 1', 'Cynthia x')) is None, 'GH370: a session line with a bad count fails')
    check(logcheck.RZM370_SG.match(se.replace('wrapper in:', 'wrapper maybe:')) is None, 'GH370: a session line with a bad wrapper state fails')
    check(logcheck.RZM370_SG.match(se + ' trailing junk') is None, 'GH370: a session line with trailing junk fails')


def test_r2_375():  # v3.75 R2: EventDogs 1's start line and room tail (rzmon.inc), EventDogs 0 = v3.74's
    ev0 = SN351_EVIN % (3, 'On')
    ev1 = ev0.replace("rolled once story flag 130 is set (their cut-scene is over), else as placed",
                      "rolled at every room load, before their cut-scene too ([Randomizer] EventDogs 1: a Sniffer Dog drawn sleeps "
                      "until story flag 130 as placed, another type is awake)")
    check(ev1 != ev0 and logcheck.RZM_EVIN.match(ev0) is not None and logcheck.RZM_EVIN.match(ev1) is not None,
          'R2 375: the event dogs start line, EventDogs 0 and 1')
    room = (SN351_ROOM % (2, 1, 3, 3, 'Whitestool 1, Sniffer Dog 2', 0, 0, 0, 0, 0, 0, 0, 0) +
            '; event dogs: 3, story flag 130 clear (rolled before their cut-scene: EventDogs 1)')
    m = logcheck.RZM_ROOM.match(room)
    check(m is not None and 'clear' in m.groups(), 'R2 375: the room line of EventDogs 1 before the cut-scene')
    check(logcheck.RZM_ROOM.match(room.replace('EventDogs 1)', 'EventDogs 2)')) is None, 'R2 375: a wrong tail fails')


# v3.80 E5: the lens follows the nearest ghost: the fade and room lines name its distance (old v3.43 / v3.52 lines still read)
V380L = V333_END + """10:00:00.500 post effects: in place (drawn in the scene pass before the filter; device reset 00402DF4 hooked); Bloom Low, Colour Grading Off, Otherworld Lens On (v3.80: a bulge at the nearest ghost from 1500 units, full at 300)
10:00:03.000 [v] post effects: the Otherworld lens fades in (stage 3 room 5; nearest ghost 820 units, type 0B: 61 %)
10:00:09.000 [v] post effects: the Otherworld lens fades out (stage 3 room 5; nearest ghost -1 units, type 00: 0 %)
10:00:10.000 [v] post effects: the Otherworld lens fades out (stage 3 room 5; nearest ghost -1 units, type 00: 0 %; not in play)
10:00:11.000 [v] post effects: the Otherworld lens fades in (stage 1 room 2; nearest ghost 300 units, type 0C: 100 %)
10:01:00.500 [v] post effects: the Otherworld lens in stage 2 room 1: shown 40 of 60 s (67 %), at most 100 % strength (nearest ghost 250 units, a ghost drawn 45 s; full at 300, none beyond 1500)
10:02:00.500 [v] post effects: the Otherworld lens in stage 2 room 2: shown 15 of 15 s (100 %), at most 70 % strength (nearest ghost 480 units, a ghost drawn 15 s; full at 300, none beyond 1500)
"""


def test_lens380():  # v3.80 E5: both the new and the old lens lines
    s, r = run(V380L)
    check(s.pp_lens['in'] == 2 and s.pp_lens['out'] == 2 and s.pp_lens_max == [100, '1:2'] and
          s.pp_lens_rooms == [('2:1', 40, 60, 100), ('2:2', 15, 15, 70)],
          'v3.80 E5: the new lens lines read (%r %r %r)' % (dict(s.pp_lens), s.pp_lens_max, s.pp_lens_rooms))
    s, r = run(V343P)
    check(s.pp_lens['in'] == 2 and s.pp_lens['out'] == 1 and s.pp_lens_max == [100, '3:5'], 'v3.80 E5: the v3.43 lens lines still read')
    s, r = run(V352FX)
    check(s.pp_lens_rooms == [('2:1', 40, 60, 100), ('2:2', 15, 15, 70)], 'v3.80 E5: the v3.52 room lines still read')


def test_cheats3115():  # v3.115.0 X1: an old log's "cheats:" lines are no problem, a new log has none and may name a cheats.ini once
    first, rest = PK366_OWN.lstrip('\n').split('\n', 1)
    stamp = first.split(' ', 1)[0] + ' '
    _, r0 = run(PK366_OWN)
    for x in ('cheats: 1 cheats.ini file(s), 2 cheat(s): 2 usable (1 with on=1), 0 refused; Your Cheats On; writable data of the exe: 3 range(s)',
              'cheats: [Cheat.A] freeze u8 at 0x005D5248 = 1 (My Trainer) on: written at every game tick',
              'custom: SH4Refined\\custom\\My Trainer\\cheats\\cheats.ini: cheats.ini is not read any more since v3.115.0: use the editor in the game'):
        _, r = run(first + '\n' + stamp + x + '\n' + rest)
        drop = lambda t: [l for l in t.split('\n') if 'line' not in l.lower()]
        check(drop(r) == drop(r0), 'v3.115.0 X1: the line changes nothing in the report: %s' % x[:40])


def main():
    test_cheats3115()  # v3.115.0 X1
    test_r2_375()  # v3.75 R2
    test_pv362()  # v3.62 PV362
    test_gf3633()  # v3.63.3 GF3633
    test_ef361()  # v3.61 EF361
    test_df361()  # v3.61 DF361
    test_pv361()  # v3.61 PV361
    test_ec360()  # v3.60 EF360
    test_pv360()  # v3.60 PV360
    test_ct359()  # v3.59 CT359
    test_ct360()  # v3.60 CT360
    test_lw363()  # v3.63.2 LW363
    test_ct361()  # v3.61 CT361
    test_ds362()  # v3.62 DS362
    test_ft359()  # v3.59 FT359
    test_hb360()  # v3.60 HB360
    test_en358()  # v3.58 EN358
    test_en359()  # v3.59 EN359
    test_en360()  # v3.60 EN360
    test_en362()  # v3.62 EN362
    test_cp364()  # v3.64 CP364
    test_er356()  # v3.56 ER356
    s, r = run(V333)
    print(r)
    check(s.version == '3.33.0' and s.level == 2, 'version and log level read')
    check('15a85581' in r and 'Playable Eileen loaded' in r, 'the header lines are shown')
    check('FilterStrength=Medium (hidden key)' in r, 'the settings that are not default are shown')
    check('end: exit unknown' in r and 'MISSING' not in r, 'a v3.33 log without its end line: exit unknown (v3.71 R02: no crash evidence)')
    check('rooms: 3 visits, 3 rooms' in r, 'rooms counted from the room lines')
    check('loads: 1: 23:59:09 2:04 (game time 35272, drops 1/15, pickup free 9/32)' in r, 'the load line: the save\'s drops ledger and pickup pool')
    check('ANOMALY: 5 line(s), 4 kind(s)' in r, 'anomalies counted and grouped by kind (numbers ignored)')
    check('  2x extra menu' in r, 'the two Quick Save row anomalies are one group of 2')
    check('faults: 1' in r, 'the faulted line is listed')
    check('2:02 412.0 ms at +12.3 s' in r, 'the worst room first, with its frame')
    check('After Shock     NEVER acted in 0 of 2 room(s)' in r, 'After Shock never acted while on')
    check('Echo            acted in 2 of 2 room(s), total 7000' in r, 'Echo acted in both rooms, its total')
    check('Supply Drops    acted in 1 of 2 room(s)' in r, 'Supply Drops acted in one room')
    check('never acted while on: After Shock' in r, 'the never-acted summary line')
    check(s.span > 300 and s.span < 400, 'the session spans midnight correctly (%.0f s)' % s.span)
    check(len(r.splitlines()) <= 40, 'the report stays short (%d lines)' % len(r.splitlines()))
    s, r = run(V333_END)
    check('end: end (process exit)' in r and 'MISSING' not in r, 'the end line is shown, no MISSING')
    s, r = run(V356PW)  # v3.56 PW356
    print(r)
    check('effect budget: in; 4 step(s) down, 2 up, deepest level 6; thinned in 2 of 3 room line(s)' in r,
          'v3.56 PW356: the effect budget summary counts the blind steps and the take-back as steps')
    check('effect budget high rate: in; 1 room line(s) at a high rate; 2 blind step(s): 1 kept, 1 taken back; nothing left to shed 1 time(s); '
          'rates: 180 fps high-rate rules [10:03:02]; the last go-ahead 180 fps at level 1 [10:03:10]' in r, 'v3.56 PW356: the high-rate summary')
    check('    2:06: 10800 high-rate frame(s), 2 blind step(s), 1 kept, 1 taken back; the sparks at 60 %' in r, 'v3.56 PW356: the high-rate room')
    check('after shock over-the-shoulder: a copy over her keeps 45 %, her box 92 x 341 u; camera on 1 / off 1 time(s); 1 visit line(s) with the '
          'fade: 21000 copy draw(s) dimmed, the least light 45 %; [Gameplay] AfterImageOtsFade=45' in r, 'v3.56 PW356: the over-the-shoulder summary')
    check(len(s.budget_rooms) == 3 and s.budget_rooms[2][2]['now'] == 1 and s.budget_rooms[2][2]['late'] == 33.0,
          'v3.56 PW356: the room line with its high-rate part still parses as a budget room line')
    s, r = run(V335)
    check('effect budget high rate' not in r and 'after shock over-the-shoulder' not in r, 'v3.56 PW356: a v3.35 log has neither new line')
    s, r = run(V335)  # v3.35 FX335
    print(r)
    check(len(s.rooms) == 2 and s.rooms[0][2]['why'].startswith('after a load; Refined 259.68 ms; after shock 259.2 ms'),
          'v3.35: the room line still parses, its worst frame named from the ledger (%r)' % (s.rooms[0][2].get('why') if s.rooms else None))
    check('2:05 34.7 ms at +30.0 s (in play; Refined 34.71 ms; echo 21.3 ms, after shock 8.1, death presence 3.2; budget level 5)' in r,
          'v3.35: a slow frame in play names its top costs and the budget level')
    check('effect budget: in; 2 step(s) down, 1 up, deepest level 6; thinned in 1 of 2 room line(s)' in r, 'v3.35: the effect budget summary')
    check('2:04 at most level 6, 52 % of the frames thinned, effects 7.2 ms mean / 21.4 max (target 6.0), 6.3 % late' in r, 'v3.35: the thinned room')
    check('warm-up: 1 time(s), 153.9 ms in all; the longest 153.9 ms in 2:04 (screen effects 12.3, death presence 41.0, echo 97.1, after shock 3.2)' in r,
          'v3.35: the warm-up line and its parts')
    s, r = run(V336)  # v3.36 TP336
    print(r)
    check(s.pool_n == [400, 512] and len(s.pool_rooms) == 3, 'v3.36: the pools\' install lines and 3 room lines read')
    check('pools: tasks 400, IK 512; tasks at most 312 of 400 in use (2:05, fewest free 88  [11:02:00]); slots 300+ used in 1 of 3 '
          'room line(s); IK at most 90 of 512 (2:05); actor records fewest free 201; heap at most 9400 units' in r,
          'v3.36: the pools summary line')
    s, r = run(V336H)  # v3.36 HE336 (MERGE: V336H)
    print(r)
    check(len(s.hits) == 2 and len(s.recs) == 2, 'v3.36: the hit-shape and enemy-record room lines parse')
    check('hit shapes: 2 room line(s); lowest free 0 of 100 in 2:4; refusals 7, stomp guard 1' in r, 'v3.36: the hit-shape summary')
    check("enemy records: 2 room line(s); most in use 64 of 64 (2:5); evictions: 20 copies' record(s), 1 real (1 for a copy's write); "
          "40 copies' record(s) purged" in r, 'v3.36: the enemy-record summary')
    s, r = run(V337)  # v3.37 MN337
    print(r)
    check(s.drop_caps == (64, 10, 16), 'v3.37: the caps read from the install line (%r)' % (s.drop_caps,))
    check('supply drops (caps 64 anywhere / 10 a room, 16 records kept free): 3 given, 1 faded, 1 made way at the lying cap; '
          'refused: 1 room cap, 1 lying cap, 0 too few records (most lying named 64); numbers renumbered 1 time(s)' in r,
          'v3.37: the Supply Drops summary line')
    check('supply drops level: Generous (= Abundant since v3.38); given by group: common Drink 1 / Pistol 0 / Revolver 0, '
          'uncommon Kit 0 / Candle 1, rare Medallion 0 / Ampoule 1 / Silver 0 / Sword 0' in r,
          'v3.38 DR338: a v3.37 log: its Generous named as Abundant, the drops per group')
    s, r = run(V338)  # v3.38 DR338
    print(r)
    check(s.drop_level == 'Abundant' and s.drop_alias == 1 and s.drop_equal and
          s.drop_chances == ({'Rare': 0.5, 'Normal': 1.0, 'Abundant': 2.0}, [('weak', 11.45, 0.5, 0.05), ('strong', 9.9, 2.0, 0.1),
                                                                              ('ghost', 7.75, 4.0, 0.25), ('named ghost', 5.0, 4.0, 3.0),
                                                                              ('Walter', 7.0, 4.0, 1.0)], 12.0) and
          s.drop_equal == 'common 1:1:1, uncommon 2:1, rare 1:1:1:1',  # v3.38 DR338c
          'v3.38 DR338: the level, the alias, the levels line and the shares line read (%r)' % (s.drop_chances,))
    check(s.drop_changes == [('12:02:00', 'Rare'), ('12:03:00', 'Normal')], 'v3.38 DR338: the menu change and the ini re-read (%r)' % (s.drop_changes,))
    check('supply drops level: Abundant (x2 of Normal: any item 24 % a roll; common / uncommon / rare: weak 22.9 / 1 / 0.1 %, strong 19.8 / 4 / '
          '0.2 %, ghost 15.5 / 8 / 0.5 %, named ghost 10 / 8 / 6 %, Walter 14 / 8 / 2 %); shares common 1:1:1, uncommon 2:1, rare 1:1:1:1; the ini\'s '
          'old "Generous" read as Abundant; changed: Rare at 12:02:00, Normal at 12:03:00; given by group: common Drink 1 / Pistol 1 / '
          'Revolver 2, uncommon Kit 0 / Candle 0, rare Medallion 0 / Ampoule 0 / Silver 1 / Sword 1' in r,
          'v3.38 DR338: the Supply Drops level line')
    check('supply drops (caps 64 anywhere / 10 a room, 16 records kept free): 6 given' in r, 'v3.38 DR338: the caps line still reads the v3.38 install line')
    s, r = run(V365D)  # v3.65 RZ365D
    check(s.drops['given'] == 4 and s.drop_items['3-Iron'] == 1 and s.drop_items['Paper-Cutting Knife'] == 1 and
          s.drop_items['Aluminium Bat'] == 1 and s.drops['made way'] == 0,
          'v3.65 RZ365D: weapon drops are given lines (digits, hyphens); the owned clear is no made-way line (%r)' % (dict(s.drop_items),))
    check('given by group: common Drink 1 / Pistol 0 / Revolver 0, uncommon Kit 0 / Candle 0, rare Medallion 0 / Ampoule 0 / Silver 0 / '
          'Sword 0, weapons 3 (3-Iron 1, Aluminium Bat 1, Paper-Cutting Knife 1)' in r, 'v3.65 RZ365D: the weapons counted apart')
    s, r = run(V337P)  # v3.37 CP337
    print(r)
    check(len(s.perf) == 2 and s.backend == 'Direct3D: GOG -> dgVoodoo2 D3D12', 'v3.37: the perf summary lines and the Direct3D line parse')
    check('perf overlay: 2 summary line(s), 0:07:00; 51.4 fps on average; the lowest 1% low 29.0 fps  [10:12:00]; worst frame 60.5 ms  '
          '[10:12:00]; Refined at most 2.05 ms a frame; address space at most 910 of 2048 MB' in r, 'v3.37: the perf overlay summary')
    check('pause Camera page: opened 1 time(s); last closed with camera OTS, distance 600 side 25' in r, 'v3.37: the pause Camera page line')
    s, r = run(V338H)  # v3.38 HB338
    print(r)
    check(len(s.hb_hide) == 1 and s.hb_ring['faded out'] == 2 and len(s.perf_place) == 2, 'v3.38: the Hide Gauge and readout lines parse')
    check('perf readout place: 2048x1536 under the PE HUD; 1920x1080 corner the stock gauge' in r, 'v3.38: the readout place summary')
    check('curse meter Hide Gauge: on (since 10:00:01); faded out 2 time(s), shown again 2 (own wake 1, the health gauge 1)' in r,
          'v3.38: the Hide Gauge summary')
    s, r = run(V352HB)  # v3.52 HB352
    print(r)
    check(s.hb_ref_lines == {'hidden': 2, 'place': 1} and s.hb_ref['rooms'] == 2 and s.hb_ref['hidden'] == 3 and s.hb_ref['place'] == 1 and
          s.hb_ref_tot == (3, 1) and len(s.hb_boss) == 2 and s.hb_boss[0][3] == 0.2 and s.hb_boss[1][4] == 'walled off from the camera',
          'v3.52: the refused-bar and boss lines parse (%r %r %r %r)' % (dict(s.hb_ref_lines), dict(s.hb_ref), s.hb_ref_tot, s.hb_boss))
    check('enemy health bars: no bar for 3 enemy(ies) the game does not draw yet (hidden, arriving or a placeholder) and 1 with no place '
          'in the room (2 room line(s), 3 verbose line(s); first FFFF0007 type 0B in room 5:C [10:00:01]); bosses: bar up 1 time(s) (at '
          'most 0.2 s after it became active; first Walter in room 4:1F [10:01:00]), no bar 5 s after it became active 1 time(s) (last: '
          'walled off from the camera, Walter in room 4:22 [10:02:00])' in r, 'v3.52: the enemy health bars summary')
    s, r = run(V333_END)
    check(not s.hb_ref_lines and not s.hb_boss and 'enemy health bars:' not in r, 'v3.52: no refused-bar lines, no summary line')
    s, r = run(V341C)  # v3.41 CM341
    print(r)
    check(s.hb_pe_ring and s.hb_pe_ring[1] == 'pe', 'v3.41: the player curse ring owner line parses')
    check("player curse ring: drawn by Playable Eileen (SH4PE_DrawsPlayerCurse); Refined draws companion Eileen's ring only  "
          "[10:00:01]" in r, 'v3.41: the player curse ring summary (Playable Eileen)')
    s, r = run(V341R)
    check(s.hb_pe_ring and s.hb_pe_ring[1] == 'refined' and
          'player curse ring: drawn by Refined (SH4PE_DrawsPlayerCurse not exported: Playable Eileen up to v1.23.0)  [10:00:02]' in r,
          'v3.41: the player curse ring summary (Refined, old Playable Eileen)')
    s, r = run(V333_END)
    check(s.hb_pe_ring is None and 'player curse ring' not in r, 'v3.41: no owner line, no summary line')
    s, r = run(V342S)  # v3.42 SM342
    print(r)
    check(s.hb_cm42 and s.hb_cm42_old == ('Both', 'On') and s.r302 == 'off' and s.r302_n == 1 and s.vg['echo'] == 2 and
          s.vg['after shock'] == 1 and s.vg_shown[0] == 2 and len(s.sh_dark) == 2 and len(s.sh_dark_use) == 2,
          'v3.42: the Curse Meter, Room 302, view gate and Darkness lines parse')
    check("player curse ring: never drawn by Refined (v3.42 Curse Meter Off / On: companion Eileen's ring only); Playable Eileen "
          "draws it (SH4PE_DrawsPlayerCurse); the ini's old CurseMeter=Both read as On  [10:00:01]" in r, 'v3.42: the curse ring summary (PE)')
    check('death presence in Room 302: off (the hauntings as stock); 1 entry' in r, 'v3.42: the Room 302 summary')
    check('effects hidden in views: after shock 1, echo 2 (the room is not drawn (a view, a load or a menu) x2, the Room 302 peeping '
          'flag x1); shown again 2 time(s), the longest hide 1.5 s [10:00:04]' in r, 'v3.42: the view gate summary')
    check('Darkness 85 % [10:00:00], then 70 % [10:00:07] (Soft 4B000000 85 %: inside 0.426 of 0.502, Stock 32000000 70 %: inside '
          '0.247 of 0.354)' in r, 'v3.42: the Darkness in the shadows summary')
    s, r = run(V342R)
    check("player curse ring: never drawn by Refined (v3.42 Curse Meter Off / On: companion Eileen's ring only); nobody draws it "
          "(SH4PE_DrawsPlayerCurse not exported: Playable Eileen up to v1.23.0)  [10:00:02]" in r and
          'death presence in Room 302: on ([ScreenEffects] DeathPresenceRoom302=1)' in r and 'effects hidden in views' not in r,
          'v3.42: the curse ring summary (old PE), Room 302 on, no view line')
    s, r = run(V342S.replace('reads as On:', 'reads as Always:').replace('Off / On (v3.42): On =', 'Off / On (v3.42), now Off / Always / With Curse (v3.86): On ='))
    check(s.hb_cm42 and s.hb_cm42_old == ('Both', 'Always') and "the ini's old CurseMeter=Both read as Always" in r,
          'v3.86: an old CurseMeter that reads as Always is recognised')
    s, r = run(V343S)  # v3.43 SH343
    print(r)
    check(len(s.sh_c1) == 5 and s.sh_c1[('play', '4B000000 55 %')] == (0.276, 72, True, '10:00:10') and
          s.sh_c1[('play', '44070707 55 %')][2] is False and s.sh_c1[('page', '4B000000 55 %')][0] == 0.276,
          'v3.43: the c1 read-back lines parse (play, page, not read back)')
    check('; c1.a drawn: page 4B000000 55 %: 0.276, 72 % light [10:00:09], in play 4B000000 55 %: 0.276, 72 % light [10:00:10], '
          'in play 44070707 55 %: 0.254 (not read back), 75 % light [10:00:11], page 32000000 70 %: 0.248, 75 % light [10:00:12] '
          'MISMATCH with the play 0.354, in play 32000000 70 %: 0.354, 65 % light [10:00:13] MISMATCH with the page 0.248' in r,
          'v3.43: the c1 summary (side by side, a mismatch named)')
    check('the in-play composite: c1.a read back' in r, 'v3.43: the read-back anomaly is listed')
    s, r = run(V342S)
    check(not s.sh_c1 and 'c1.a drawn' not in r, 'v3.43: no c1 lines, no c1 summary')
    s, r = run(V343G)  # v3.43 GT343
    print(r)
    check(s.gt == ('in', 'On') and s.gt_warps['03'] == 1 and s.gt_warps['0B'] == 1 and s.gt_cool == 1 and
          s.gt_no['no standing enemy within 2500 u'] == 2 and s.gt_no['Room 302'] == 1, 'v3.43: the ghost teleport lines read')
    check('ghost teleport: in at the start (On); 2 warp(s) (types 03 x1, 0B x1); refused 3: no standing enemy within 2500 u x2, '
          'Room 302 x1; 1 press(es) waited for the cooldown' in r, 'v3.43: the ghost teleport summary line')
    s, r = run(V344G)  # v3.44 GT344
    print(r)
    check(s.gt == ('in', 'On') and s.gt_warps['03'] == 1 and s.gt_warps['ahead'] == 1 and s.gt_cool == 1 and
          s.gt_chord['taken back'] == 2 and s.gt_chord['Action first'] == 1 and s.gt_fades == [3, 1] and
          s.gt_off['she is hit or held'] == 1 and s.gt_no['no free floor ahead of her in this room'] == 1 and
          s.gt_no['Room 302'] == 1, 'v3.44: the ghost teleport v3.44 lines read')
    check('ghost teleport: in at the start (On); 2 warp(s) (types 03 x1, ahead x1); refused 2: no free floor ahead of her in this '
          'room x1, Room 302 x1; 1 press(es) waited for the cooldown; 3 chord(s): Action last 2 (taken back 2), Action first 1; '
          "Richard's fade 3 time(s), 1 NEVER DRAWN on her body; called off 1: she is hit or held x1" in r,
          'v3.44: the ghost teleport summary line (chords, fades, called off)')
    s, r = run(V349G)  # v3.49 GT349
    print(r)
    check(s.gt == ('in', 'On') and s.gt_warps['ahead'] == 2 and s.gt_chord['taken back'] == 1 and s.gt_chord['held'] == 1 and
          s.gt_holds == [(2, 3)] and s.gt_zones == {'2:2': 1, '2:3': 0} and s.gt_zone_no == 2 and
          s.gt_no['a door is in use'] == 1 and s.gt_no['the screen is fading'] == 1 and
          s.gt_no['no free floor behind the nearest 3 enemy(ies) in this room'] == 1, 'v3.49: the ghost teleport v3.49 lines read')
    check('1 chord(s): Action last 1 (taken back 1), Action first 0, 1 held warp start(s)' in r and
          '1 hold(s) of Run + Action: 2 warp(s), the longest 2 in a row, 3 try(ies) refused while held' in r and
          'walk-in event zones kept out of: room 2:2 x1 (2 refusal(s) had spots inside or past one)' in r,
          'v3.49: the ghost teleport summary (v3.48 chord lines counted, the hold, the zones)')
    s, r = run(V350G)  # v3.50 TP350
    print(r)
    check(s.gt == ('in', 'On') and s.gt_warps['through'] == 1 and s.gt_warps['0A'] == 1 and s.gt_faced == 1 and
          s.gt_no['no free floor behind the enemy she faces'] == 1 and s.gt_no['no free floor ahead of her in this room'] == 1 and
          s.gt_rooms == [('2:4', 2, 1, 1, 0, 2, 1), ('2:7', 0, 0, 0, 0, 1, 0)] and
          dict(s.gt_room_no) == {'behind the faced enemy': 1, 'ahead': 1, 'her state': 1} and
          s.gt_maps == [('2:4', 4120, 8, 0, 9.4)] and s.gt_map_open == 1, 'v3.50: the ghost teleport v3.50 lines read')
    check('2 warp(s) (types 0A x1, through x1)' in r and '; 1 behind the enemy she faces' in r and
          '2 room visit(s) with tries: 2 warp(s) (1 through walls, 1 behind the faced enemy, 0 ahead), 3 refused (behind the faced '
          'enemy x1, ahead x1, her state x1), 1 Action / Check press(es) taken back in fade-outs' in r and
          'floor maps: 1 finished (4120 cells at most, 9.4 ms at most), 1 room visit(s) left with it NOT finished' in r,
          'v3.50: the ghost teleport summary (through walls, the faced enemy, room visits, floor maps)')
    s, r = run(V349G)  # (v3.50 TP350: a v3.49 log reads as before: no room / map parts)
    check('room visit(s) with tries' not in r and 'floor maps:' not in r and s.gt_faced == 0, 'v3.50: a v3.49 log: no v3.50 parts')
    s, r = run(V350G)  # v3.51 TP351: a v3.50 log reads as before (no skip part)
    check(s.gt_skip == 0 and s.gt_skip_tries == 0 and 'skipped behind collision' not in r and
          s.gt_rooms == [('2:4', 2, 1, 1, 0, 2, 1), ('2:7', 0, 0, 0, 0, 1, 0)] and s.gt_map_open == 1,
          'v3.51: a v3.50 log: the room lines read as before, no skips')
    s, r = run(V351G)
    print(r)
    check(s.gt == ('in', 'On') and s.gt_warps['through'] == 1 and s.gt_warps['0A'] == 1 and s.gt_faced == 1 and
          s.gt_no['no free floor ahead of her in this room'] == 1 and s.gt_skip == 4 and s.gt_skip_tries == 3 and
          s.gt_rooms == [('2:4', 2, 1, 1, 0, 1, 0), ('2:7', 0, 0, 0, 0, 1, 0)] and
          dict(s.gt_room_no) == {'ahead': 1, 'her state': 1} and s.gt_map_open == 0,
          'v3.51: the skips behind collision read (%r %r %r)' % (s.gt_skip, s.gt_skip_tries, s.gt_rooms))
    check('2 room visit(s) with tries: 2 warp(s) (1 through walls, 1 behind the faced enemy, 0 ahead), 2 refused (ahead x1, her '
          'state x1), 0 Action / Check press(es) taken back in fade-outs; 4 enemy(ies) in the cone skipped behind collision (in 3 '
          'try(ies))' in r, 'v3.51: the ghost teleport summary counts the skips behind collision')
    s, r = run(V352G)  # v3.52 TP352
    print(r)
    check(s.gt == ('in', 'On') and s.gt_warps['09'] == 1 and s.gt_warps['ahead'] == 1 and s.gt_faced == 1 and
          dict(s.gt_free) == {'after warp': 1, 'at the warp': 1} and s.gt_free_no == 1 and s.gt_room_freed == 2 and
          s.gt_rooms == [('4:17', 2, 0, 1, 1, 1, 0)] and s.gt_maps == [('4:17', 1624, 9, 0, 12.6)] and s.gt_map_open == 0 and
          s.gt_no['no free floor behind the enemy she faces'] == 1,
          'v3.52: the landing proof and freed-from-a-wall lines read (%r %r %r)' % (dict(s.gt_free), s.gt_free_no, s.gt_rooms))
    check('; 2 time(s) freed from a wall' in r and 'freed from a wall: 1 after a warp, 1 at a warp from inside one, 1 time(s) LEFT '
          'inside collision (not moved)' in r, 'v3.52: the ghost teleport summary counts the frees')
    s, r = run(V351G)  # v3.52 TP352: a v3.51 log reads as before (no freed part)
    check(s.gt_room_freed == 0 and not s.gt_free and s.gt_free_no == 0 and 'freed from a wall' not in r and s.gt_skip == 4 and
          s.gt_rooms == [('2:4', 2, 1, 1, 0, 1, 0), ('2:7', 0, 0, 0, 0, 1, 0)], 'v3.52: a v3.51 log: the room lines read as before')
    s, r = run(V337I)  # v3.37 INV337
    print(r)
    check(s.inv == ('on', 'off', 'in') and s.inv_sw['extended toolbelt stays on'] == 1 and s.inv_sw['extended toolbelt off'] == 1,
          'v3.37: the inventory install line and the switches read')
    check('inventory: at the start toolbelt on, stackable off, stack guards in; switches: extended toolbelt off x1, extended toolbelt '
          'stays on x1, stackable items on x1; last counters: flips 12, overflows 3, rounds from page 2 40, cross-page reloads 4, '
          're-equips 2; stacks: merges 9, take-outs 2, stacked breaks 1, dropped 0' in r, 'v3.37: the inventory summary line')
    s, r = run(V338F)  # v3.38 EN338
    print(r)
    check(s.fol['doors'] == 2 and s.fol['follow'] == 8 and s.fol['most'] == 5 and s.fol['came'] == 2 and s.fol['wait'] == 1 and
          s.fol['stopped'] == 1 and s.fol['stops'] == 1 and s.fol['spotted'] == 2 and s.fol['story'] == 1 and s.fol['wheelchairs'] == 1,
          'v3.38: the Enemies Follow lines read (%r)' % (dict(s.fol),))
    check('enemies follow: 2 door(s), 8 follower(s) in all (at most 5 at one door), 2 came through the door, 1 waited for a later '
          'door, 1 pursuit(s) ended at doors + 1 elsewhere; 2 spotted-you mark(s); 1 story-rule refusal(s); waits for space: hit '
          'shapes (24 kept free) x1, the room\'s enemy list is full (40) x1; 1 v3.37 Wheelchair stray(s) sent home' in r,
          'v3.38: the Enemies Follow summary line')
    s, r = run(V341G)  # v3.41 EN341
    print(r)
    check(s.fol['doors'] == 1 and s.fol['came'] == 1 and s.fol['fresh'] == 2, 'v3.41: the ghost copies made without their record read (%r)'
          % (dict(s.fol),))
    check('enemies follow: 1 door(s), 2 follower(s) in all (at most 2 at one door), 1 came through the door, 0 waited for a later '
          'door, 0 pursuit(s) ended at doors + 0 elsewhere; 0 spotted-you mark(s); 0 story-rule refusal(s); 2 ghost copy(ies) made in '
          'another room without their record (the ghosts\' way)' in r, 'v3.41: the Enemies Follow summary names them')
    s, r = run(V339R)  # v3.39 PR339
    print(r)
    check(s.rend == ('dgVoodoo.conf is Direct3D 11 (16-bit) (d3d11fd_rt16, C7E9253A95A07A1466306F417978204A)', 'open', 'offered') and
          s.rend_sw == [('10:02:00', 'Direct3D 11 (16-bit)', 'Direct3D 12')] and len(s.rend_fail) == 1,
          'v3.39: the renderer start, replace and refusal lines read (%r %r %r)' % (s.rend, s.rend_sw, s.rend_fail))
    check('renderer: at the start dgVoodoo.conf is Direct3D 11 (16-bit) (d3d11fd_rt16, C7E9253A95A07A1466306F417978204A) (row open, '
          'offered); replaced: Direct3D 11 (16-bit) -> Direct3D 12 [10:02:00]; NOT replaced 1 time(s): dgVoodoo.conf could not be '
          'replaced (error 5) [10:01:00]' in r, 'v3.39: the renderer summary line')
    check('opening: Skip Logos; the boot screens skipped 0.9 s after the start; saved for the next start: Fast [10:02:00]' in r,
          'v3.39: the opening summary line')
    check(s.backend == 'Direct3D: GOG -> dgVoodoo2, Direct3D 11 (16-bit)' and len(s.perf) == 1,
          'v3.39: the Direct3D line names the variant; a summary with the readout off still parses')
    s, r = run(V343D)  # v3.43 DF343
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1, 'v3.43 DF343: one depth-of-field line')
    if line:
        L = line[0]
        check('Always Low [10:00:00], then Cut-scenes Low [10:01:30], then Cut-scenes High [10:01:31]' in L, 'v3.43 DF343: the settings in order: ' + L)
        check('drawn in 3500 of 3820 asked frame(s) over 2 room line(s)' in L, 'v3.43 DF343: frames and rooms: ' + L)
        check('1.250 ms at most (room 2:1, 0.420 on average)' in L, 'v3.43 DF343: the slowest room: ' + L)
        check('probes: flat 1, ok 1 (off in 2:2 (flat))' in L, 'v3.43 DF343: the probes: ' + L)
        check('1 pause copy(ies)' in L and 'OFF from 10:03:00: the scene could not be copied (CopyRects)' in L, 'v3.43 DF343: copies, off: ' + L)
    s, r = run(V344D)  # v3.44 DF344
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1, 'v3.44 DF344: one depth-of-field line')
    if line:
        L = line[0]
        check('drawn in 3000 of 4092 asked frame(s) over 3 room line(s)' in L, 'v3.44 DF344: frames and rooms: ' + L)
        check("not drawn: the player's position could not be projected 946, the player is behind the camera or too far 136, "
              "the room's depth probe is pending 10" in L, 'v3.44 DF344: the reasons, most first: ' + L)
        check("skipped by design: Room 302's first-person view 900, paused or an overlay 450" in L, 'v3.44 DF344: the skips: ' + L)
        check('1 pause copy(ies)' in L, 'v3.44 DF344: the Screen Effects preview copy counts: ' + L)
    s, r = run(V345D)  # v3.45 QS345
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1, 'v3.45 QS345: one depth-of-field line')
    if line:
        L = line[0]
        check('Always Medium [10:00:00], then Always Low [10:01:30], then Cut-scenes Low [10:01:31], then Cut-scenes High [10:01:32]' in L,
              'v3.45 QS345: Medium and the new Low read: ' + L)
        check("the ini's v3.44 DofStrength=Low read as Medium (rewritten)" in L, 'v3.45 QS345: the migration: ' + L)
    s, r = run(V347D)  # v3.47 DF347
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1 and 'eased in (Low 4+4, Medium 8+4, High 12+8 slices)' in line[0] and 'NOT eased' not in line[0],
          'v3.47 DF347: eased in, the ramps read: %r' % line)
    s, r = run(V347DN)
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1 and 'NOT eased in (no blend shader 1 time(s): whole levels)' in line[0],
          'v3.47 DF347: the fallback without the blend shader is named: %r' % line)
    check(s.dof_first == 'whole levels' and s.dof_noblend == 1, 'v3.47 DF347: the fallback lines parse (%r %r)' % (s.dof_first, s.dof_noblend))
    s, r = run(V359D)  # v3.59 DF359
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1 and 'Always High [10:00:00], then Always Ultra [10:00:30]' in line[0] and
          'eased in (Low 4+4, Medium 6+4, High 11+7, Ultra 12+8 slices)' in line[0],
          'v3.59 DF359: Ultra and the four ramps read: %r' % line)
    check(line and "the ini's DofStrength=High kept (v3.59's High is a bit gentler; Ultra = v3.58's High)" in line[0] and
          s.dof_note59 == ('High', 'High'), 'v3.59 DF359: the stored High noted once: %r' % line)
    check(line and 'kept out of Spirit Vision from 10:00:20 (its world sharp)' in line[0] and
          'skipped by design: Spirit Vision (its world stays sharp) 1200' in line[0] and
          s.dof_design['Spirit Vision (its world stays sharp)'] == 1200 and not s.dof_spirit_keep,
          'v3.59 DF359: Spirit Vision kept sharp, counted by design: %r' % line)
    check(s.dof_first == 'eased in', 'v3.59 DF359: the first frame at High reads (%r)' % s.dof_first)
    s, r = run(V359DK)
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(len(line) == 1 and 'Cut-scenes Ultra [10:00:00]' in line[0] and "DofSpirit=1: blurred under Spirit Vision too (v3.58's order)" in line[0]
          and s.dof_spirit is None, 'v3.59 DF359: the hidden DofSpirit=1 named: %r' % line)
    s, r = run(V347D)
    check(s.dof_note59 is None and s.dof_spirit is None and 'Spirit Vision' not in [x for x in r.splitlines() if x.startswith('  depth of field: ')][0],
          'v3.59 DF359: a v3.47 log: no note, no Spirit Vision words')
    s, r = run(V344D)  # v3.45 QS345: no migration line, none in the summary
    check('DofStrength=' not in r, 'v3.45 QS345: no migration note without the line')
    s, r = run(V345R)  # v3.45 RB345
    rb = [x for x in r.splitlines() if x.startswith('  read back: ')]
    check(s.rb == ('10:00:01', 'ok', 'a lockable render target', 'a pixel check, 8x2') and len(s.rb_sw) == 2,
          'v3.45 RB345: the read back path and the switch read (%r %r)' % (s.rb, s.rb_sw))
    check(len(rb) == 1 and rb[0].startswith('  read back: through a lockable render target [10:00:01] (first: a pixel check, 8x2); '
                                            '2 switch(es) / failure(s) of a path that worked: lost a lockable render target [10:00:03], '
                                            'switch a system-memory image surface [10:00:03]'), 'v3.45 RB345: the read back summary: %r' % rb)
    check(s.dof_probe == {'ok': 1} and s.sh_px and s.sh_px[0][3] == 'ok', 'v3.45 RB345: the probe via the new path reads as before (%r)'
          % (dict(s.dof_probe),))
    s, r = run(V345N)  # v3.45 RB345: none on this backend
    rb = [x for x in r.splitlines() if x.startswith('  read back: ')]
    check(s.rb and s.rb[1] == 'none' and rb and rb[0].startswith('  read back: NONE on this backend [10:00:03]: pixel checks off, depth '
                                                                 'probe off (a lockable render target: the copy (CopyRects) failed'),
          'v3.45 RB345: none on this backend: %r' % rb)
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(line and 'probes: no read back 1' in line[0] and 'not probed (no read back) in 2 room(s)' in line[0],
          'v3.45 RB345: the probe counted honestly: %r' % line)
    s, r = run(V343D)  # v3.44 DF344: v3.43's room lines (no reasons) still read
    line = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    check(line and 'not drawn:' not in line[0] and 'drawn in 3500 of 3820' in line[0], 'v3.44 DF344: an old log reads as before')
    s, r = run(V340S)  # v3.40 SH340
    print(r)
    check(s.sh['composites'] == 4800 and s.sh['soft'] == 4800 and s.sh['rooms'] == 2 and s.sh_worst[:2] == [2, 0.9] and
          s.sh['kept'] == 1 and s.sh['scene'] == 1 and [e for _, e in s.sh_edge] == ['Soft', 'Softer'],
          'v3.40: the Shadow Edge lines read (%r %r %r)' % (dict(s.sh), s.sh_worst, s.sh_edge))
    check('shadows: Edge Soft [10:00:00], then Softer [10:02:14]; plans: Soft 2560x1440 1 pass(es) to 1280x720, taps 0.85: 6.0 px, '
          'Softer 2560x1440 2 pass(es) to 640x360, taps 0.82: 12.0 px; 4800 composite(s) in 2 room line(s), 4800 soft, at most 2 in a '
          'frame; ours 0.900 ms at most (room 1:03, 0.060 on average); render targets at most 3.5 MB; preview: 1 pause copy(ies), page '
          'shown the scene 1 / the figure 0 time(s); OFF from 10:05:00: a render target could not be set (the soft composite)' in r,
          'v3.40: the Shadow Edge summary line')
    s, r = run(V341S)  # v3.41 SH341
    print(r)
    check(s.sh_old == 'Softer' and s.sh_copy == [1, 1, 0.31] and s.fx_pic == [1, 1, 0.42, 1, 31.5] and s.sh['kept'] == 2 and
          s.sh['keep'] == 1 and [e for _, e in s.sh_edge] == ['Soft'], 'v3.41: the new Soft lines read (%r %r %r)' % (s.sh_copy, s.fx_pic, dict(s.sh)))
    check('shadows: Edge Soft [10:00:00] (the ini\'s v3.40 Edge=Softer read as Soft); plans: Soft 2560x1440 to 320x180 (3 level(s), '
          '1 blur pass(es), 7 draws, at most 2x): 24.0 px (asked 24.0); 1200 composite(s) in 1 room line(s), 1200 soft, at most 1 in a '
          'frame; ours 0.300 ms at most (room 1:02, 0.050 on average); render targets at most 33.0 MB; preview: 2 pause copy(ies), page '
          'shown the scene 1 / the figure 0 time(s) (targets made 1 time(s), kept 1; the slowest copy 0.31 ms); pause picture: 2 on the '
          'GPU (target made 1, kept 1; at most 0.42 ms), 1 read back from the GPU (worst 31.5 ms)' in r, 'v3.41: the Shadow Edge summary line')
    s, r = run(V349S)  # v3.49 SH349
    print(r)
    check(s.sh_rib_state == 'the Darkness' and s.sh['rib'] == 640 and s.sh['rib_dark'] == 600 and s.sh['rib_rooms'] == 1 and
          s.sh['composites'] == 1200 and s.sh['rooms'] == 1 and list(s.sh_rib_vals) == ['30 -> 29 at 85 %', '1A -> 16 at 85 %'],
          'v3.49 SH349: the coverage and Tremer lines read (%r %r %r)' % (s.sh_rib_state, dict(s.sh), s.sh_rib_vals))
    check('; Tremer wall shadows: the Darkness, 640 draw(s) in 1 room line(s), 600 at the Darkness (alpha 30 -> 29 at 85 %: 85 %, '
          '1A -> 16 at 85 %: 85 %)' in r, 'v3.49 SH349: the Tremer part of the shadows summary')
    s, r = run(V349SOFF)
    print(r)
    check(s.sh_rib_state == "the game's own (TremerShadows=0)" and not s.sh['rib'] and
          "; Tremer wall shadows: the game's own (TremerShadows=0)" in r, 'v3.49 SH349: TremerShadows=0 (%r)' % s.sh_rib_state)
    check(not s.sh_rooms and not s.sh_ns and 'HARD share' not in r and 'no darkness' not in r, 'v3.52 SH352: no room lines: no share parts')
    s, r = run(V352S)  # v3.52 SH352: why composites were not soft, the rooms with a hard share
    print(r)
    check(s.sh_rib_state == 'the Darkness' and s.sh['composites'] == 5898 and s.sh['soft'] == 1588 and s.sh['hard'] == 403 and
          s.sh['nodark'] == 2769 and s.sh['unexpl'] == 1138 and s.sh_rooms['4:1F'] == [3907, 0, 0, 2769, 1138, {}] and
          s.sh_rooms['4:22'][:5] == [1591, 1588, 3, 0, 0] and dict(s.sh_rooms['4:22'][5]) == {'render targets': 1, 'failed': 2} and
          dict(s.sh_rooms['2:01'][5]) == {'Stock': 400} and [(x[1], x[2].split(' (')[0]) for x in s.sh_ns] ==
          [('4:1F', "the game's darkness is 0 here"), ('4:22', 'our render targets could not be made this time: the game\'s own hard edge, soft again at the next composite')],
          'v3.52 SH352: the tails and the reason lines read (%r %r %r)' % (dict(s.sh), s.sh_rooms, s.sh_ns))
    check('; HARD share: 403 composite(s) in 2 room(s): 2:01 400 of 400 (100 %: Stock 400), 4:22 3 of 1591 (0 %: failed 2, render '
          'targets 1)' in r and "; 2769 with no darkness (the game's own 0: no shadow shows, nothing to soften) in room(s) 4:1F" in r and
          "; 1138 not soft with no reason given (a log before v3.52) in room(s) 4:1F 1138 of 3907 (the game's own darkness is 0 there: "
          "no shadow shows)" in r and '; 2 not-soft reason line(s) (4:1F [10:01:00]: the game\'s darkness is 0 here, 4:22 [10:02:01]: our '
          'render targets could not be made this time)' in r, 'v3.52 SH352: the shadows summary names the hard rooms and why')
    s, r = run(V349S)
    check(not s.sh['hard'] and not s.sh['nodark'] and not s.sh['unexpl'] and 'HARD share' not in r and 'not soft' not in r,
          'v3.52 SH352: an all-soft log has no share parts (%r)' % dict(s.sh))
    s, r = run(V341W)  # v3.41 VW341
    print(r)
    check(s.vw.startswith("Room 302's window views keep the 4:3 view") and len(s.vw_views) == 2 and len(s.edges) == 2 and
          s.edges_free == 1, 'v3.41: the window-view and edge-cover lines read (%r %r %r)' % (s.vw, s.vw_views, s.edges))
    check("window views: Room 302's window views keep the 4:3 view with black sides in wide shapes (0054CC10 hooked); "
          "2 view(s) with black sides (321 | 320 at 2560x1440)" in r, 'v3.41: the window views summary line')
    check('borderless edges covered 2 time(s) by windows above the game (not the game\'s picture): right edge 2x1374 at 2558,15 '
          '(class Chrome_WidgetWin_1, its invisible border) [10:03:00, game not in front] | bottom edge 2560x2 at 0,1438 (class '
          'Shell_SecondaryTrayWnd, its frame) [10:05:00, game in front]; free again 1 time(s)' in r,
          'v3.41: the Borderless edges summary line')
    s, r = run(V342E)  # v3.42 EG342
    print(r)
    check(s.e2d == [('1024x768', 'aligned'), ('2560x1440', 'aligned')] and s.e2d_sides == {'2560x1440': '321 | 321'},
          'v3.42: the 2D edge lines read (%r %r)' % (s.e2d, s.e2d_sides))
    check('2D edges: canvases on pixel edges (column 0 / row 0 covered) at 1024x768, 2560x1440 (black sides 321 | 321)' in r,
          'v3.42: the 2D edges summary line')
    s, r = run(V3631PX)  # v3.63.1 PX363
    print(r)
    check(s.e2d_pic == [('the title / Options backdrop', '00553286', '5120x1440', 'bottom'),
                        ('the Load Game screen', '00570584', '5120x1440', 'bottom')] and not s.e2d_pic_off,
          'v3.63.1: the picture-edge lines read (%r)' % (s.e2d_pic,))
    check('picture edges: half a texel in (no light bottom row): the title / Options backdrop bottom at 5120x1440, '
          'the Load Game screen bottom at 5120x1440' in r, 'v3.63.1: the picture-edges summary line')
    check(s.e2d == [('1024x768', 'aligned'), ('2560x1440', 'aligned')], 'v3.63.1: the picture-edge lines are not size lines')
    s, r = run(V3631PX_OFF)
    check(s.e2d_pic_off and 'picture edges: [Window] PictureEdgeFix=0' in r, 'v3.63.1: the switch-off line read and summarised')
    s, r = run(V332)
    print(r)
    check('no session header' in r, 'a v3.32 log: says there is no header')
    check('gameplay: MoveSpeed x2' in r, 'a v3.32 log: the gameplay settings line instead')
    check('install / write warnings: 1' in r, 'a v3.32 log: the "is not the stock" line is a warning')
    check('rooms seen' in r and '2:04' in r, 'a v3.32 log: rooms from the features\' own room lines')
    check('200x screen effects: Spirit Vision: a downed ghost' in r, 'a v3.32 log: the noisy repeated line is named')
    s, r = run(V341D)  # v3.41 DP341
    print(r)
    check(s.dpg == {'the room is not drawn (a view, a load or a menu)': 1, 'the Room 302 peeping flag': 1, 'a room change': 1} and
          s.dpg_shown[:3] == [4, 70.25, '1:01'] and len(s.dpg_long) == 1 and s.dpg_warp == 1,
          'v3.41: the Death Presence gate lines read (%r %r %r)' % (dict(s.dpg), s.dpg_shown, s.dpg_long))
    check('death presence hidden: 3 time(s) (' in r and 'shown again 4 time(s), the longest hold 70.2 s in 1:01 [10:01:40]; past '
          '20 s 1 time(s) (the last: the room is not drawn (a view, a load or a menu) in 1:01 [10:00:52]); 1 pending move(s) no '
          'longer waited for' in r, 'v3.41: the Death Presence gate summary line')
    check('2:01' in s.old_rooms, 'v3.41: the fog\'s room line still names its room')
    s, r = run(V343P)  # v3.43 PP343
    print(r)
    check(s.pp == ('hooked', 'Low', 'Off', 'On') and s.pp_set == [('10:00:01', 'Grading', 'Apartment')] and
          s.pp_lens['in'] == 2 and s.pp_lens['out'] == 1 and s.pp_lens_max == [100, '3:5'] and s.pp_chain == {'2560x1440': 4.7} and
          len(s.pp_fail) == 1 and s.pp_notf['colour grading under Thermal'] == 1 and s.pp_drawn['bloom Low'] == 1,
          'v3.43: the post effects lines parse (%r %r %r %r)' % (s.pp, s.pp_set, s.pp_lens_max, s.pp_fail))
    check('post effects: at the start Bloom Low, Colour Grading Off, Otherworld Lens On (device reset hook hooked); changes: Grading '
          'Apartment [10:00:01]; drawn: bloom Low; bloom targets 2560x1440 4.7 MB; lens faded in 2 / out 1 time(s), at most 100 % (3:5); '
          'not under a filter: colour grading under Thermal x1; OFF this session: bloom (its render targets could not be made 3 times '
          'in a row) [10:00:11]' in r, 'v3.43: the post effects summary line')
    s, r = run(V344C)  # v3.44 CS344
    print(r)
    check(s.pp == ('hooked', 'Very High', 'PS2', 'Off') and s.pp_set == [('10:00:01', 'Bloom', 'Very High')] and
          s.pp_drawn['bloom Very High'] == 1 and s.ps_lint, 'v3.44: Very High parses (%r %r %r)' % (s.pp, s.pp_set, dict(s.pp_drawn)))
    check(s.pp_px == [('10:00:01', 'PS2', 'ok', 1, 7.4, 7.5, 'the grade reaches the pixels'),
                      ('10:00:02', 'Bleach', 'FAILED', 22, 0.0, 14.0, 'the input came through unchanged: the grading shader did not reach the pixels'),
                      ('10:00:03', 'Otherworld', 'not run', 0, 0.0, 0.0, 'a test target could not be made')],
          'v3.44: the grade pixel checks parse (%r)' % (s.pp_px,))
    check(len(s.sh_px) == 3 and s.sh_px[0] == ('10:00:04', 'page', '4B000000 55 %', 'ok', 0.278, 0.276, 'the Darkness reaches the pixels') and
          s.sh_px[1][1:6] == ('play', '4B000000 25 %', 'FAILED', 1.0, 0.125) and s.sh_px[2][3] == 'not run',
          'v3.44: the shadow pixel checks parse (%r)' % (s.sh_px,))
    check('; grading pixel check 1 ok of 3 (Bleach FAILED: the input came through unchanged: the grading shader did not reach the pixels '
          '[10:00:02], Otherworld not run: a test target could not be made [10:00:03], PS2 ok, 1 off, 7.4 changed [10:00:01]); '
          'shaders: proven forms only' in r, 'v3.44: the grade pixel check summary')
    check('shadows: (no Edge line); pixel check 1 ok of 3 (play 4B000000 25 %: FAILED: the coverage itself came through: the composite shader did not run '
          '(no Darkness) [10:00:05], play 32000000 85 %: not run: the read back (CopyRects) failed [10:00:06], page 4B000000 55 %: '
          '0.278 of 0.276 [10:00:04])' in r, 'v3.44: the shadow pixel check summary')
    s, r = run(V343P)
    check(not s.pp_px and not s.sh_px and 'pixel check' not in r, 'v3.44: no pixel check lines, no pixel check summary')
    s, r = run(V347PX)  # v3.47 PX347
    print(r)
    check(s.px_align == [('10:00:01', 'shadows in play', -0.5, 3), ('10:00:02', 'colour grading PS2', -0.5, 6),
                         ('10:00:03', 'shadows in play', None, 0)], 'v3.47 PX347: the offset lines parse (%r)' % (s.px_align,))
    check(dict(s.px_src) == {'as asked': 2, 'lost': 1} and s.px_lost == [('10:00:03', 'pixel check (in play, Darkness 70 %)', 1)],
          'v3.47 PX347: the source lines parse (%r %r)' % (dict(s.px_src), s.px_lost))
    check(len(s.sh_px) == 2 and s.sh_px[0][3] == 'ok' and s.sh_px[1][3] == 'ok' and len(s.pp_px) == 1 and s.pp_px[0][2] == 'ok' and
          s.rb[3] == 'a pixel check, 32x4', 'v3.47 PX347: the check lines read as before (%r %r)' % (s.sh_px, s.pp_px))
    check('  pixel check pattern: the test draw samples 0.50 texel(s) left of the texel centres in 2 check(s) (shadows in play -0.50 '
          '[10:00:01], colour grading PS2 -0.50 [10:00:02]); 1 not measurable; the source: 2 as asked, 1 with a Clear that did not '
          'land, 0 not read back (pixel check (in play, Darkness 70 %): 1 cell(s) [10:00:03])' in r, 'v3.47 PX347: the pattern summary')
    check('ANOMALY' not in r.split('pixel check pattern')[1].split('\n')[0], 'v3.47 PX347: no anomaly from the new lines')
    s, r = run(V343O)
    check(s.pp_ini_off and 'post effects: off ([ScreenEffects] PostEffects=0)' in r, 'v3.43: PostEffects=0 summarised')
    s, r = run(V333_END)
    check(s.pp is None and 'post effects' not in r, 'v3.43: no post effects lines, no summary line')
    s, r = run(V343F)  # v3.43 FN343
    print(r)
    check(s.fn['set'] == ('EB Garamond', 'EBGaramond', 212, 212) and s.fn['live'] and s.fn['match'] == {0} and
          s.fn['nomatch'] == {1}, 'v3.43: the menu font lines read (%r)' % (s.fn,))
    check('menu font: EB Garamond (fonts\\EBGaramond.sh4font, 212 / 212 glyphs); HD glyph page live; fonts matching the '
          'sheet: 0; NOT matching (stock glyphs): 1' in r, 'v3.43: the menu font summary line')
    s, r = run(V343FS)
    check('menu font: STOCK ([Textures] MenuFont Fancy: fonts\\Fancy.sh4font not found (error 2))' in r,
          'v3.43: a missing sheet is shown as STOCK with its reason')
    s, r = run(V333_END)
    check('menu font' not in r, 'v3.43: no menu font line when MenuFont = Stock')
    check('Cyrillic' not in r, 'v4.2.0: no line about Cyrillic letters without a translation that has them')
    s, r = run(V343F + '10:02:00.000 font: the Cyrillic letters are ready (EBGaramond, CormorantGaramond; hooks 00556BC0, 00556960)\n')
    check('Cyrillic letters: in (EBGaramond, CormorantGaramond)' in r, 'v4.2.0: the Cyrillic letters are in')
    for no in ('00556BC0 / 00556960 (the glyph decoder, the font lookup) are not stock (another mod?): no Cyrillic letters', 'no Cyrillic letters this session'):
        s, r = run(V343F + '10:02:00.000 font: %s\n' % no)
        check('Cyrillic letters: NOT drawn (' + no.split(': no Cyr')[0] + ')' in r, 'v4.2.0: no Cyrillic letters, why')
    s, r = run(V344FN)  # v3.44 FN344
    check(s.fn['row'] and s.fn['switches'] == ['EB Garamond', 'Crimson Text'] and s.fn['live'] and s.fn['set'] is None,
          'v3.44: the Menu Font row and its live switches read (%r)' % (s.fn,))
    check('menu font: Stock at the start; HD glyph page live; switched live in Options 2 time(s), last: Crimson Text' in r,
          'v3.44: the live switches summarised')
    s, r = run(V343F + '10:02:00.000 font: Menu Font -> Stock (Options, live): the stock glyph page is back (the HD page, 16 MB, '
                       'stays for a later switch)\n')
    check(s.fn['stock'] is None and 'switched live in Options 1 time(s), last: Stock' in r,
          'v3.44: a switch back to Stock is a switch, not a failure')
    s, r = run(V346O)  # v3.46 OM346
    print(r)
    check(s.om == ('in', 'Off', 0.30) and [x[1:] for x in s.om_sets] == [('Direction', 'Off', 'Options'), ('Analog', 'Direction', 'Options'),
          ('Off', 'Analog', '[Input] read again')], 'v3.46: the Stick Movement install and mode lines parse (%r %r)' % (s.om, s.om_sets))
    check(s.om_bind == [('10:00:05', 'the left stick (stock)', '0003 0001 0401 0403')] and
          s.om_checks == [('10:00:09', 1, 40, 40, 40, 40, 'GetDeviceState'), ('10:02:02', 2, 0, 0, 40, 40, 'call sites')],
          'v3.46: the bindings and self-check lines parse (%r %r)' % (s.om_bind, s.om_checks))
    check(s.om_counts == [5000, 1500, 12] and s.om_rechecks == [('10:02:00', 'GetDeviceState', 500, 600)] and s.om_anom == 1 and
          s.om_gate == ['6 / 2, overlay 2, phase 2'] and s.om_dz == [('10:02:30', 0.25)],
          'v3.46: the counts, the re-check, the gate states parse (%r %r %r)' % (s.om_counts, s.om_rechecks, s.om_gate))
    check('omni-directional movement: in at the start (Off, dead zone 0.30); 3 change(s): Direction (Options) [10:00:05], Analog (Options) '  # v3.48 OM348: the summary's name
          '[10:01:00], Off ([Input] read again) [10:03:00]; dead zone read again 0.25 [10:02:30]; bindings the left stick (stock) '
          '(0003 0001 0401 0403) [10:00:05]; self-check 2: source call sites (GetDeviceState 0/0, call sites 40/40) [10:02:02]; 1 '
          're-check(s) (last: GetDeviceState 500/600 [10:02:00]); written 5000 frame(s) (1500 from the call sites), 12 stopped '
          'inside the dead zone; pushed outside gameplay in 1 state(s): 6 / 2, overlay 2, phase 2; 1 ANOMALY line(s)' in r,
          'v3.46: the Stick Movement summary line')
    s, r = run(V346N)
    check(s.om == ('OFF', 'Direction', 0.30) and s.om_not == '005543C0 (call 00553D20)' and
          any('is not the stock code' in g[3] for g in s.warnings.values()),
          'v3.46: a refused site: parsed and kept in the warnings (%r %r)' % (s.om, s.om_not))
    check('omni-directional movement: OFF at the start (Direction, dead zone 0.30); no self-check yet (the stick not used in gameplay?); '  # v3.48 OM348
          '1 ANOMALY line(s)' in r, 'v3.46: the refused install summarised')
    s, r = run(V346B)
    print(r)
    check(s.om_bind[-1][1] == 'not a stick' and s.om_checks[-1][6] == 'none' and s.om_swap and
          any('omni: faulted' in g[3] for g in s.faults.values()), 'v3.46: other bindings, source none, swap, fault parse')
    check('bindings NOT A STICK (3580 3480 2001 2003) [10:00:01]; self-check 1: source NONE (GetDeviceState 3/40, call sites 2/40) '
          '[10:00:02]; swapped sticks without GetDeviceState: 8-way; 1 ANOMALY line(s)' in r, 'v3.46: the failure cases summarised')
    s, r = run(V347O)  # v3.47 CT347
    print(r)
    check(s.om_row == 'on Option 2, row 7 of 8' and s.om_pe == 'follows the push' and s.om_bg == [2, 304] and
          s.om_again == [1, 120] and s.om_anom == 1,
          'v3.47: the row, Playable Eileen, the focus-loss and recovery lines parse (%r %r %r %r)' % (s.om_row, s.om_pe, s.om_bg, s.om_again))
    check('; the row on Option 2, row 7 of 8; Playable Eileen follows the push; 2 focus loss(es) (GetDeviceState failed while the '
          'game was not in front, 304 frame(s): not a defect); the pad failed with the game in front 1 time(s) (120 frame(s)), then '
          'read again; 1 ANOMALY line(s)' in r, 'v3.47: the Stick Movement summary names the row, Playable Eileen and the focus losses')
    check(not any('focus lost' in g[3] for g in s.anomalies.values()), 'v3.47: a focus loss is not an anomaly')
    s, r = run(V347N)
    check(s.om_row == 'NONE (no Options pages)' and 'the row NONE (no Options pages)' in r and s.om_pe is None,
          'v3.47: no Options pages: no row, summarised (%r)' % (s.om_row,))
    s, r = run(V333_END)
    check(s.om is None and 'stick movement' not in r and 'omni-directional movement' not in r,
          'v3.46: no Stick Movement lines, no summary line')  # v3.48 OM348: + the new name
    s, r = run(V348O)  # v3.48 OM348
    print(r)
    check(s.om == ('in', 'On', 0.30) and [x[1:] for x in s.om_sets] == [('Off', 'On', 'Options'), ('On', 'Off', 'Options'),
          ('Off', 'On', '[Input] read again')] and s.om_row == 'on Option 2, row 7 of 8' and s.om_pe == 'follows the push',
          'v3.48: Off / On install, mode, row and Playable Eileen lines parse (%r %r %r %r)' % (s.om, s.om_sets, s.om_row, s.om_pe))
    check(s.om_old == [('10:00:00', 'Analog', 'written as On'), ('10:01:00', 'Direction', 'read as On')] and
          s.om_counts == [900, 0, 3] and s.om_checks[-1][6] == 'GetDeviceState',
          'v3.48: the old values (written back / read again) and the counts parse (%r %r)' % (s.om_old, s.om_counts))
    check('omni-directional movement: in at the start (On, dead zone 0.30); old value(s): Analog written as On [10:00:00], Direction read as On [10:01:00]; '
          '3 change(s): Off (Options) [10:00:06], On (Options) [10:00:07], Off ([Input] read again) [10:02:00]' in r and
          '; the row on Option 2, row 7 of 8; Playable Eileen follows the push' in r and 'stick movement:' not in r,
          'v3.48: the summary line says omni-directional movement, On / Off and the old values')
    check(any('is not Off or On' in k for k in s.kinds), 'v3.48: the unknown value is kept as its own line kind')
    s, r = run(V348F)
    print(r)
    check(s.om_old == [('10:00:00', '2', 'NOT WRITTEN (ini error)')] and s.om_row == 'NONE (no Options pages)' and
          s.om_bind[-1][1] == 'not a stick' and any('omni: faulted' in g[3] for g in s.faults.values()) and s.om_anom == 1,
          'v3.48: a failed write-back, no row, other bindings, the fault parse (%r %r)' % (s.om_old, s.om_row))
    check('old value(s): 2 NOT WRITTEN (ini error) [10:00:00]' in r and 'the row NONE (no Options pages)' in r and
          'bindings NOT A STICK' in r, 'v3.48: a failed write-back is summarised')
    s, r = run(V348W)
    check(s.om_old == [('10:00:00', 'Direction', 'NOT written (no ini)')] and
          s.om_row == "NONE (Option 2's table is not the stock one)" and 'old value(s): Direction NOT written (no ini) [10:00:00]' in r,
          'v3.48: the ini fallback (nothing written) and a non-stock Option 2 table (%r %r)' % (s.om_old, s.om_row))
    s, r = run(V349L)  # v3.49 LK349
    print(r)
    check(s.ol == 'Room302' and s.ol_sets == [('10:06:00', 'All', 'Room302')] and s.ol_bad == ['Sometimes'] and
          s.ol_bind == ('10:00:05', 'the right stick (stock)', '1403 1401 0801 0803') and s.ol_check == ('10:00:06', 40, 40, 'on'),
          'v3.49: the look start, read again, unknown value, bindings and self-check lines parse (%r %r %r %r %r)' % (
              s.ol, s.ol_sets, s.ol_bad, s.ol_bind, s.ol_check))
    check(s.ol_places == 2 and s.ol_n == [5300, 4900, 400, 300, 60, 30, 10, 0, 125, 85, 40, 720, 2000] and s.ol_room == [1, 120],
          'v3.49: the per-place count lines are summed (%r %r)' % (s.ol_n, s.ol_room))
    check("; look: OmniLook Room302, read again All [10:06:00], UNKNOWN value(s) Sometimes, self-check on (40/40) [10:00:06], 2 "
          "place line(s): pushed 5300 frame(s), 4900 analog, 400 the game's own (not here 300, key 60, no read 30, check 10, not a "
          "stick 0); reversal latch 125 frame(s) (x 85, y 40; Room 302 120); 8-way misses 720; turn kept 2000" in r,
          'v3.49: the look is summarised on the omni-directional movement line')
    check(any('is not Off, Room302 or All' in k for k in s.kinds), 'v3.49: the unknown OmniLook value is kept as its own line kind')
    s, r = run(V349LN)
    check(s.ol_bind[1] == 'not a stick' and s.ol_check[3] == 'none' and s.om_anom == 1 and
          ', bindings NOT A STICK (3180 3280 3380 3480), self-check NONE (3/40) [10:00:06]' in r,
          'v3.49: the look not on a stick, a rejected look self-check and its anomaly (%r %r)' % (s.ol_bind, s.ol_check))
    s, r = run(V346O)
    check(s.ol is None and '; look:' not in r, 'v3.49: a log without the look lines has no look part')
    s, r = run(V347SB)  # v3.47 SB347
    check(s.sb_row == ('Bank 2', 'EB Garamond', 58) and s.sb_clicks == {'left arrow': 2, 'right arrow': 1} and s.sb_stuck == 1,
          'v3.47: the Bank row draw and mouse click lines parse (%r %r)' % (s.sb_row, s.sb_clicks))
    check('bank row: "Bank 2" in Menu Font EB Garamond, 58 units wide; 3 mouse click(s): left arrow x2, right arrow x1 (1 at the '
          'first / last bank: no change)' in r, 'v3.47: the Bank row summary line')
    s, r = run(V333_END)
    check(s.sb_row is None and 'bank row' not in r, 'v3.47: no Bank row lines, no summary line')
    s, r = run(V347SB)  # v3.48 SB348: a v3.47 log's per-step lines (normal level) are still counted
    check(s.sb_steps == {'n': 2} and not s.sb_changes and
          '; 2 "save banks: bank N" line(s) at the normal level (Option 6, or a v3.47 or older list: one a step)' in r,
          'v3.48: the old normal per-step lines are read and named (%r)' % (s.sb_steps,))
    s, r = run(V348SB)  # v3.48 SB348
    check(s.sb_steps == {'v': 4, 'n': 1} and s.sb_clicks == {'right arrow': 1} and
          s.sb_changes == [('10:00:03', 3, 25, 'load', 4, 1, 1, 2, 2), ('10:00:09', 25, 24, 'load', 1, 1, 0, 0, 0)],
          'v3.48: the verbose steps and the settled changes parse (%r %r)' % (s.sb_steps, s.sb_changes))
    check('bank row: "Bank 3" in Menu Font EB Garamond, 55 units wide; 1 mouse click(s): right arrow x1; 2 bank change(s) in the '
          'lists: 3 -> 25 [10:00:03], 25 -> 24 [10:00:09] (5 step(s): keys 2, pad 1, mouse 2; by 10: 2); 1 "save banks: bank N" '
          'line(s) at the normal level (Option 6, or a v3.47 or older list: one a step); 4 verbose per-step line(s)' in r and
          'pad (' not in r.split('bank row:')[1].split('\n')[0], 'v3.48: the Bank row summary line')
    check(not any('save banks' in g[3] for g in s.warnings.values()), 'v3.48: no save banks line lands among the warnings')
    check(s.sb_bar is None and 'list bar' not in r, 'v3.49: a v3.48 log has no list bar line')
    s, r = run(V349SB)  # v3.49 SB349
    check(s.sb_bar == ('blue', "the game's blue menu bar, 56FCC0's colour; 56FDCF") and
          "bank row: (no draw line); list bar blue (the game's blue menu bar, 56FCC0's colour; 56FDCF)" in r,
          'v3.49: the blue list bar parses and is summarised (%r)' % (s.sb_bar,))
    s, r = run(V349SBY)
    check(s.sb_bar == ('yellow', "the game's own list bar; [SaveBanks] ListBar=Yellow") and
          'list bar yellow (the game' in r and 'NOT PATCHED' not in r, 'v3.49: ListBar=Yellow is no failure (%r)' % (s.sb_bar,))
    s, r = run(V349SBX)
    check(s.sb_bar == ('yellow', '56FDCF is not stock: nothing written') and
          'list bar YELLOW: NOT PATCHED (56FDCF is not stock: nothing written)' in r,
          'v3.49: a refused bar patch is summarised in capitals (%r)' % (s.sb_bar,))
    s, r = run(V347R)  # v3.47 RG347
    print(r)
    check(s.rg == ('in', 'x1', 15.0, 10, RG_WHO_PE) and s.rg_pe == 'with' and [w[1] for w in s.rg_who] ==
          [RG_WHO_PE, 'SH4 Refined (Henry)', 'nobody (Regeneration Off)', "SH4 Refined (Eileen: Playable Eileen's own regeneration is off)"],
          'v3.47: the Regeneration install, PE and who-heals lines parse (%r %r)' % (s.rg, s.rg_who))
    check(s.rg_seed == [('Regen', 'x1', "from Playable Eileen's [Defense] Regen 1 / RegenRate 15, as the v3.46 row showed it"),
                        ('RegenDelay', '10', "from Playable Eileen's [Defense] RegenDelay 10")], 'v3.47: the first start seed parses (%r)' % (s.rg_seed,))
    check(s.rg_runs == {'Henry': 3, 'Eileen': 1} and s.rg_stops == {'hurt': 1, 'near a ghost aura': 1, 'full': 1} and
          abs(s.rg_gain - 92.3) < 1e-6 and abs(s.rg_hurt - 12.3) < 1e-6 and s.rg_open == 1,
          'v3.47: the runs and their stops add up (%r %r %r %r %r)' % (s.rg_runs, s.rg_stops, s.rg_gain, s.rg_hurt, s.rg_open))
    check([x[1:] for x in s.rg_sets] == [('x2', 'x1', 'Options'), ('Off', 'x2', '[Gameplay] read again')] and
          s.rg_delay == [('10:05:10', 20)] and s.ls_route == [('10:01:20', 'direct')] and s.rg_anom == 1,
          'v3.47: the changes, the delay, the Life Steal route and the anomaly parse (%r %r %r)' % (s.rg_sets, s.rg_delay, s.ls_route))
    check("regeneration: in at the start (Regen x1 = 15 % a minute, RegenDelay 10 s; who: " + RG_WHO_PE + "); first start: "
          "Regen = x1 (from Playable Eileen's [Defense] Regen 1 / RegenRate 15, as the v3.46 row showed it), RegenDelay = 10 (from "
          "Playable Eileen's [Defense] RegenDelay 10); Playable Eileen with SH4PE_RegenActive; who heals changed 4 time(s), last: "
          "SH4 Refined (Eileen: Playable Eileen's own regeneration is off) [10:07:00]; 2 change(s): x2 (Options) [10:05:00], Off "
          "([Gameplay] read again) [10:05:20]; RegenDelay read again 20 s [10:05:10]; 4 healing run(s) (Eileen 1, Henry 3), +92.3 HP "
          "in the ended ones; stopped by: hurt 1, near a ghost aura 1, full 1 (hits 12.3 HP); 1 still running at the end of the log; "
          "Life Steal heals directly [10:01:20]; 1 ANOMALY line(s)" in r, 'v3.47: the Regeneration summary line')
    s, r = run(V3102RG)  # v3.102.0 PEC
    check(s.rg == ('in', 'x1', 15.0, 30, RG_WHO_TOP) and s.rg_pe == 'with' and [w[1] for w in s.rg_who] == ["Playable Eileen's own regeneration (Refined's is Off)"] and
          s.rg_runs == {'Eileen': 1} and s.rg_stops == {"Playable Eileen's own is as fast": 1},
          'v3.102.0: Regeneration on top of Playable Eileen (%r %r %r %r)' % (s.rg, s.rg_who, s.rg_runs, s.rg_stops))
    s, r = run(V347RN)  # v3.47 MERGE: w4 RG347's V347N renamed (w1 CT347 has a V347N)
    check(s.rg == ('OFF', 'x2', 30.0, 30, "nobody (Refined's regeneration is not installed)") and s.rg_pe == 'without' and
          s.rg_not == ['0052D1D0 (PlayerHealAmount) is not the stock code'] and
          any('is not the stock code' in g[3] for g in s.warnings.values()) and
          any('regeneration: faulted' in g[3] for g in s.faults.values()),
          'v3.47: a refused install, an older PE and a fault parse (%r %r)' % (s.rg, s.rg_not))
    check("regeneration: OFF at the start (Regen x2 = 30 % a minute, RegenDelay 30 s; who: nobody (Refined's regeneration is not "
          "installed)); NOT working: 0052D1D0 (PlayerHealAmount) is not the stock code; Playable Eileen without SH4PE_RegenActive "
          "(v3.46 front end)" in r, 'v3.47: the refused install summarised')
    s, r = run(V333_END)
    check(s.rg is None and 'regeneration:' not in r, 'v3.47: no Regeneration lines, no summary line')
    s, r = run(V348RZ)  # v3.48 RZ348 (round 2: PerVisit, weapons)
    print(r)
    check(s.rz == ('Random', 'Off', 'In', 123456, 137, 17, 137, 'the stock scripts', 'On', 27, 27, 19) and
          s.rz_roll == ('0', 123456, True) and s.rz_first == ('10:00:05', 2, 1, 'Random'),
          'v3.48: the Randomizer start, seed roll and first room load parse (%r %r %r)' % (s.rz, s.rz_roll, s.rz_first))
    check([p[1:4] + (p[6], p[10], p[11], p[12], p[14], p[15], p[16], p[17]) for p in s.rz_plans] ==
          [(2, 0, 'Random', 10, 0, 0, 4, 7, 'On', 1, False), (2, 1, 'Shuffle', 20, 1, 1, 7, 7, 'Off', 0, False),
           (3, 1, 'Random', 9, 0, 1, 1, 1, 'Off', 0, False)],
          'v3.48: the plans parse (%r)' % (s.rz_plans,))
    check(s.rz_rooms == {'pooled': 3, 'changed': 4, 'slots': 5, 'weapons': 2, 'revisits': 1, 'other': 1} and s.rz_lists == 1 and
          s.rz_anom == 1, 'v3.48: the room loads, the verbose list and the anomaly parse (%r %r %r)' % (s.rz_rooms, s.rz_lists, s.rz_anom))
    check([x[1:] for x in s.rz_sets] == [('Items', 'Shuffle', 'Random'), ('Seed', '777', 'New Seed'), ('PerVisit', 'Off', 'On'),
                                         ('KeepSpecials', 'On', '[Randomizer] read again')] and
          s.rz_sess[4:11] == ('Off', '40', '3', '4', '2', '3', '1'),
          'v3.48: the changes and the session line parse (%r %r)' % (s.rz_sets, s.rz_sess))
    check('randomizer: Items Random (Keep Specials Off, Room 302 In, Change Each Visit On, seed 123456) at the start; self-check 137 '
          'of 137 plain pickups and 27 of 27 weapon spots in 17 scripts (the stock scripts); 19 weapons may move; seed rolled 123456 '
          '(written); first room load 2:1 with Items Random [10:00:05]; 3 plan(s): 2/0 Random 10 of 12 changed, 4 weapon(s), 2/1 '
          'Shuffle 20 of 25 changed, 7 weapon(s), 3/1 Random 9 of 12 changed, 1 weapon(s); fewer Swords than the stock in 1 plan(s); '
          '3 room load(s) with pickups in the pool (1 of them a room visited again), 4 of 5 pickup(s) changed, 2 weapon(s), 1 room(s) '
          'with words NOT the stock item (1 verbose list(s)); 4 change(s): Items Shuffle (Random) [10:01:00], Seed 777 (New Seed) '
          '[10:01:01], PerVisit Off (On) [10:01:02], KeepSpecials On ([Randomizer] read again) [10:02:00]; session: 40 room load(s), '
          '3 pooled, 4 changed, 2 weapon(s), 3 plan(s), 1 left as found; 1 ANOMALY line(s)' in r, 'v3.48: the Randomizer summary line')
    s, r = run(V348RZB)
    check(s.rz_bad == [('Items', 'Randomize', 'Random')] and s.rz[4] == 136 and s.rz_anom == 1 and
          'unknown ini values: Items "Randomize" -> Random' in r and 'self-check 136 of 137' in r and 'NOT the stock' not in r and
          '1 plan(s) COULD NOT PLACE every item' in r and s.rz_plans[0][17],
          'v3.48: an unknown ini value, a script that is not the stock one, an unplaced plan (%r %r)' % (s.rz_bad, s.rz))
    s, r = run(V356RZ)  # v3.56 RI356
    print(r)
    check(s.rz == ('Random', 'On', 'Random', 123456, 137, 17, 137, 'the stock scripts', 'By World', 27, 27, 19) and s.rz_v356,
          'v3.56: the new start line parses into the v3.48 tuple (%r)' % (s.rz,))
    check([m[1:] for m in s.rz_migs] == [('KeepSpecials', 'Off', 'Specials', 'On', 'migrated once'),
                                         ('Room302', 'In', 'Room302', 'Random', 'migrated once'),
                                         ('PerVisit', 'Off', 'Reroll', 'By World', 'NOT written')],
          'v3.56: the three migrations parse (%r)' % (s.rz_migs,))
    check(s.rz_bad == [('Reroll', 'Sometimes', 'By Room')], 'v3.56: an unknown Reroll value (%r)' % (s.rz_bad,))
    check([p[1:4] + (p[15], p[16]) for p in s.rz_plans] == [(2, 0, 'Random', 'By World', 195948557)],
          'v3.56: the plan line with the new words parses (%r)' % (s.rz_plans,))
    check([x[1:] for x in s.rz_sets] == [('Reroll', 'By Room', 'By World'), ('Room302', 'Shuffle', 'Random'), ('Specials', 'Off', 'On'),
                                         ('Reroll', 'By World', '[Randomizer] read again')],
          'v3.56: the changes parse (%r)' % (s.rz_sets,))
    check(s.rz_sess is not None and s.rz_sess[2:5] == ('Off', 'Shuffle', 'By World') and s.rz_seedline == (123456, 64, 386, 24, 'the smaller size'),
          'v3.56: the session line and the seed line parse (%r %r)' % (s.rz_sess, s.rz_seedline))
    check(len(s.wv_worlds) == 2 and s.wv_worlds[0][5] and not s.wv_worlds[1][5] and
          [l[5] for l in s.wv_loads] == ['goes on', "= the seed's own"] and s.wv_sess == (12, 2, 2, 0, 1, 1, 3),
          'v3.56: the world-visit lines parse (%r %r %r)' % (s.wv_worlds, s.wv_loads, s.wv_sess))
    check('randomizer: Items Random (Specials On, Room 302 Items Random, Reroll By World, seed 123456) at the start' in r and
          'v3.55 keys: KeepSpecials=Off -> Specials=On (migrated once), Room302=In -> Room302=Random (migrated once), PerVisit=Off -> '
          'Reroll=By World (NOT written)' in r and 'seed line 24 glyph(s) at y 386 (small)' in r,
          'v3.56: the Randomizer summary names the new rows, the migrations and the seed line')
    check("visits: 2 world visit(s) begun (stages 1, 2), 1 after a New Game / title load; 2 load(s), never a room or world entry "
          "(1 = the seed's own, 1 goes on; marked by the room of the save image 1, the save's apply 1); session: 12 room entries, "
          "2 world visit(s), 2 load(s) (0 resumed, 1 the seed's own), 1 reset(s), 3 room 0" in r, 'v3.56: the visits summary line')
    s, r = run(V349RZL)  # v3.49 RZ349L
    check(s.rzl == ('Random', 'Spots') and s.rzl_bad == [('Ghosts', 'Rooms', 'Spots')] and s.rzl_first[1:4] == (7, 1, 'Random') and
          s.rz is None and not s.rz_sets and s.rz_anom == 0 and s.rzl_anom == 1,  # v3.49 MERGE: rz_anom 0 (the looks' ANOMALY counted apart)
          'v3.49: the looks start, the unknown value, the first room load parse, not as Items lines (%r %r %r)' % (
              s.rzl, s.rzl_bad, s.rzl_first))
    check([k for _, k, _ in s.rzl_out] == ['draw', 'takeover', 'back', 'single', 'back'] and
          s.rzl_gh == {'rooms': 2, 'moved': 3, 'victims': 4, 'revisits': 1} and
          [x[1:] for x in s.rzl_sets] == [('Ghosts', 'Off', 'Spots'), ('EileenOutfit', 'Off', '[Randomizer] read again')] and
          s.rzl_sess[1:9] == ('3', '1', '0', '1', '1', '2', '1', '') and s.rzl_sess[13:15] == ('1', '1'),
          'v3.49: the outfit events, the ghost rooms, the changes and the session parse (%r %r %r %r)' % (
              s.rzl_out, s.rzl_gh, s.rzl_sets, s.rzl_sess))
    check('randomizer looks: Eileen Outfit Random, Ghosts Spots at the start; unknown ini values: Ghosts "Rooms" -> Spots; first '
          'room load 7:1: outfit Random (the companion only: Playable Eileen dresses the player ([Variant] in '
          'SH4PlayableEileen.ini)), ghosts Spots (victim ghosts, never the story ghosts) [10:00:05]' in r and
          '; outfit: 1 draw(s), 1 with one outfit, 2 back to the set one, 1 Extra Menu choice(s); last: Default back (a world without '
          'her) [10:01:00], only the Dress unlocked (visit 3, stage 5) [10:02:00], Default back (Eileen Outfit Off) [10:03:02]' in r and
          '; ghosts: 2 room load(s) with victims (1 of them a room visited again), 3 of 4 victim(s) moved' in r and
          '; 2 change(s): Ghosts Off (Spots) [10:03:00], EileenOutfit Off ([Randomizer] read again) [10:03:01]' in r and
          '; session: outfit 3 world visit(s), 1 draw(s) (Dress 0, Nurse 1), 2 back, 1 chosen; ghosts 2 room load(s), 4 victim(s), 3 '
          'moved, 1 kept, 1 left as found; 1 ANOMALY line(s)' in r, 'v3.49: the looks summary line')
    s, r = run(V349RZLB)
    check(s.rzl_gh['ct'] == 1 and 'NOT available' in s.rzl_first[4] and
          "ghosts left alone: the cheat table's Enemy Randomizer is on" in r and 'randomizer looks: (no start line)' in r,
          'v3.49: the outfit engine off, the cheat table\'s Enemy Randomizer on (%r)' % (s.rzl_first,))
    s, r = run(V350RL)  # v3.50 RL350
    check(s.rzl == ('Random', 'Spots') and [k for _, k, _ in s.rzl_out] == ['draw'] and
          s.rzl_room == {'draws': 2, 'changed': 1, 'held': 1} and s.rzl_gh == {'rooms': 2, 'moved': 2, 'victims': 3, 'revisits': 1} and
          s.rzl_gv['far'] == 1 and s.rzl_gv['near'] == 1 and s.rzl_gv['recmoved'] == 1 and s.rzl_gv['reckept'] == 1 and
          s.rzl_gv['dmax'] == 1478 and s.rzl_sess is None and s.rzl_sess2 and s.rzl_sess2[5:7] == ('2', '1') and
          s.rzl_sess2[14:18] == ('1', '1', '1', '1') and s.rzl_anom == 0 and s.rz is None,
          'v3.50: the room draws, the final fight, the ghosts distance / record and the v3.50 session parse (%r %r %r %r)' % (
              s.rzl_room, s.rzl_gh, s.rzl_gv, s.rzl_sess2))
    check('; outfit: 1 draw(s), 0 with one outfit, 0 back to the set one, 0 Extra Menu choice(s); last: Nurse (visit 2, stage 5) '
          '[10:00:04]; outfit room draws: 2 (1 changed her outfit), 1 held in the final fight' in r and
          '; ghosts: 2 room load(s) with victims (1 of them a room visited again), 2 of 3 victim(s) moved (1 800 or more away, 1 '
          'nearer: the room allowed no farther; mean 1135, most 1478; 1 record(s) moved), 1 kept by a pinned or down record' in r and
          '; session: outfit 2 world visit(s), 1 world draw(s), 2 room draw(s) (1 changed), Dress 1 / Nurse 2, 1 back, 0 chosen; '
          'ghosts 2 room load(s), 3 victim(s), 2 moved (1 at 800 +, 1 record(s) moved), 1 kept (1 by a record), 0 left as found' in r,
          'v3.50: the looks summary line with the room draws and the ghosts distances (%r)' % r[r.find('randomizer looks'):][:900])
    s, r = run(V349RZL)  # v3.50 RL350: a v3.49 log: no distances counted, no room draws
    check(not s.rzl_gv['far'] and not s.rzl_gv['near'] and not s.rzl_room and s.rzl_sess2 is None and s.rzl_sess and
          'outfit room draws' not in r and '800 or more away' not in r, 'v3.50: a v3.49 looks log reads as before')
    s, r = run(V333_END)
    check(s.rz is None and 'randomizer:' not in r, 'v3.48: no Randomizer lines, no summary line')
    s, r = run(V349F)  # v3.49 EF349
    print(r)
    check(s.fol_mode == 'Monsters + Victims' and s.fol_modes == [('10:00:05', 'Victims Only'), ('10:01:00', 'Monsters + Victims')] and
          s.fol_home == [2, 1] and s.fol['stops'] == 1 and s.fol['doors'] == 1,
          'v3.49: the Enemies Follow value lines read (%r %r %r %r)' % (s.fol_mode, s.fol_modes, s.fol_home, dict(s.fol)))
    check('enemies follow setting: Monsters + Victims at the start; 2 change(s): Victims Only [10:00:05], Monsters + Victims '
          '[10:01:00]; with no monsters following (Off / Victims): 2 monster(s) sent home from other rooms, 1 cop(ies) made in '
          'their own rooms again' in r, 'v3.49: the Enemies Follow setting line')
    check('enemies follow: 1 door(s), 1 follower(s) in all' in r, 'v3.49: the Enemies Follow summary line still reads')
    s, r = run(V349F2)
    print(r)
    check(s.fol_mode == 'Victims Only' and s.fol_modes == [('10:00:30', 'Off')] and s.fol_home == [0, 3],
          'v3.49: Victims Only at the start, an unsaved change, Off clearing the ledger (%r %r %r)' % (s.fol_mode, s.fol_modes, s.fol_home))
    check('enemies follow setting: Victims Only at the start; 1 change(s): Off [10:00:30]; with no monsters following (Off / Victims'
          '): 0 monster(s) sent home from other rooms, 3 cop(ies) made in their own rooms again' in r,
          'v3.49: the setting line for Victims Only at the start')
    s, r = run(V350EF)  # v3.50 EF350
    print(r)
    check(s.fol_mode == 'Victims' and s.fol_modes == [('10:00:03', 'Monsters + Victims')] and s.fol_home == [1, 2],
          'v3.50: Victims (renamed) reads (%r %r %r)' % (s.fol_mode, s.fol_modes, s.fol_home))
    e = s.ef
    check(s.ef_mode == 'Normal' and s.ef_site == 'in' and s.ef_modes == [('10:00:30', 'Forgetful'), ('10:01:05', 'Relentless')],
          'v3.50: Enemy Pursuit start and changes (%r %r %r)' % (s.ef_mode, s.ef_site, s.ef_modes))
    check(e['lost'] == 3 and e['lost_doors'] == 2 and e['sight'] == 1 and e['down'] == 1 and e['behind'] == 1 and e['forgot'] == 4,
          'v3.50: lost-track counts by reason (%r)' % dict(e))
    check(e['saves'] == 2 and e['saves_unwritten'] == 1 and e['s_pur'] == 4 and e['s_here'] == 3 and e['s_q'] == 1 and
          e['s_tag'] == 2 and e['s_cw'] == 2 and e['found'] == 1 and e['none'] == 1 and e['restores'] == 1 and e['r_pur'] == 3 and
          e['r_here'] == 2 and e['r_q'] == 1 and e['r_tag'] == 2 and e['r_no'] == 1, 'v3.50: follow save / load / restore counts (%r)' % dict(e))
    check('enemy pursuit: Normal at the start; 2 change(s): Forgetful [10:00:30], Relentless [10:01:05]; 3 lost track of you at 2 '
          'door(s) (1 out of their senses, 1 down when you left, 1 did not catch up), 4 forgot before a door; followers across saves '
          'in: 2 save(s) kept followers (4 pursuer(s), 3 of them with you, 1 on their way, 2 ghost tag(s), 2 cop(ies)), 1 NOT WRITTEN '
          'to the side file; 1 load(s) found theirs, 1 had none; 1 restore(s): 3 pursuer(s) back (2 with you), 1 on their way, 2 '
          'ghost(s) let in, 0 cop(ies); left out 0 without a record, 0 of a kind not followed now; 1 found but not restored' in r,
          'v3.50: the enemy pursuit summary line')
    check('enemies follow setting: Victims at the start' in r and 'with no monsters following (Off / Victims): 1 monster(s)' in r,
          'v3.50: the setting line with Victims')
    check('inside rooms' not in r and not s.ep and s.ep_site is None, 'v3.50 log: no in-room part')  # v3.51 EP351
    s, r = run(V362AI)  # v3.62 AI362: the wander watch
    w = s.wa
    check(s.wa_site == ('on', 1, 1, 'on', 1) and s.wa_rate == '5 follow the rate', 'v3.62: the install lines (%r %r)' % (s.wa_site, s.wa_rate))
    check(w['rooms'] == 1 and w['watched'] == 3 and w['orbit'] == 1 and w['path'] == 1 and w['gum'] == 1 and w['twin'] == 1 and
          w['unstuck'] == 1, 'v3.62: the room line (%r)' % dict(w))
    check(w['v_ep'] == 2 and w['v_orbit'] == 1 and w['v_path'] == 1 and w['v_sent'] == 1 and w['v_trace'] == 1 and w['v_face'] == 1,
          'v3.62: the verbose lines (%r)' % dict(w))
    check('  wander watch: on (WanderUnstick 1, WanderTrace 1), followers face you on; per-tick rolls (AI362): 5 follow the rate; 1 '
          'room visit(s), 3 wanderer(s) watched: 1 circling, 0 into the world, 0 no headway, 1 path fails (Gum Head 1, Twin Victim 1); '
          '1 Gum Head(s) sent on [verbose: 2 episode line(s) (1 sent on), 1 trace line(s), 1 follower(s) turned to you]' in r,
          'v3.62: the summary line')
    s, r = run(V333_END)
    check(s.wa_line() is None and 'wander watch' not in r, 'v3.62: an older log has no wander line')
    s, r = run(V364SN)  # v3.64 SN364: the dog watch, the Sniffer Dog's rate rows
    check(s.sn_site == ('on', 'on') and s.sn_rate == 'follows the rate', 'v3.64: the install lines (%r %r)' % (s.sn_site, s.sn_rate))
    check(s.sn['rooms'] == 2 and s.sn['watched'] == 12 and s.sn['spins'] == 1 and s.sn['v_ep'] == 1, 'v3.64: the counts (%r)' % dict(s.sn))
    check(s.sn_eps == [('10:00:08', '1E001005', '2:4', 1350, 12, '02 04', '04')], 'v3.64: the episode (%r)' % s.sn_eps)
    check("  dog watch (SN364): on, a dog follower's own yaw on; the Sniffer Dog's blocked test / turn / circling: follows the rate "
          "(and its bark / growl rolls); "
          "2 room visit(s), 12 dog(s) watched, 1 spin episode(s) [verbose: 1 episode line(s); the first 10:00:08 1E001005 in 2:4: "
          "1350 deg, 12 u, states 02 04]" in r, 'v3.64: the summary line')  # v3.64 FIX1 R1: + the rolls
    check(s.sn_roll, 'v3.64 FIX1: the rolls line read')
    s, r = run(V364SN_OFF)
    check(s.sn_rate == 'off (DogRate=0)' and s.sn_site is None and not s.sn_roll, 'v3.64: DogRate=0 (%r)' % s.sn_rate)
    s, r = run(V364SN_BAD)
    check(s.sn_rate == 'NOT in (0048DA6D not stock)', 'v3.64: a site not stock (%r)' % s.sn_rate)
    s, r = run(V364SN_OFF1)  # v3.64 FIX1 R1
    check(s.sn_rate == 'off (DogRate=0)' and not s.sn_roll, 'v3.64 FIX1: DogRate=0 with the rolls (%r)' % s.sn_rate)
    s, r = run(V364SN_BAD1)
    check(s.sn_rate == 'NOT in (0048FE31 not stock)' and not s.sn_roll, 'v3.64 FIX1: a roll site not stock (%r)' % s.sn_rate)
    s, r = run(V333_END)
    check(s.sn_line() is None and 'dog watch' not in r, 'v3.64: an older log has no dog watch line')
    test_co366()  # v3.66 CO366
    s, r = run(V351EP)  # v3.51 EP351: Enemy Pursuit inside the room
    print(r)
    p = s.ep
    check(s.ep_site == 'in' and s.ef_mode == 'Forgetful', 'v3.51: in-room install line (%r %r)' % (s.ep_site, s.ef_mode))
    check(p['rooms'] == 2 and p['give'] == 5 and p['mon'] == 3 and p['ghost'] == 2 and p['again'] == 1 and p['down'] == 1 and
          p['held'] == 3 and p['stock'] == 1, 'v3.51: the rooms\' lines (%r)' % dict(p))
    check(p['v_give'] == 5 and p['v_unsensed'] == 2 and p['v_downed'] == 1 and p['v_far'] == 1 and p['v_untouched'] == 1 and
          p['f_Hummer'] == 1 and p["f_victim's ghost"] == 2 and p['f_Sniffer Dog'] == 1 and p['f_Gum Head'] == 1,
          'v3.51: the verbose give-ups by reason and family (%r)' % dict(p))
    check("; inside rooms in: 5 gave up the chase in 2 room(s) (3 monster(s), 2 ghost(s); 1 again, 1 down when you walked off), 3 "
          "set back in their rest, 1 left to the game [verbose: 5 lines: 2 unsensed, 1 downed, 1 far, 1 untouched; Gum Head 1, "
          "Hummer 1, Sniffer Dog 1, victim's ghost 2]" in r, 'v3.51: the enemy pursuit summary has the in-room give-ups')
    check(s.ef['lost'] == 2 and s.ef['sight'] == 2, 'v3.51: the door line still reads (%r)' % dict(s.ef))
    check('calm' not in r and not s.ep['undive'] and not s.ep['sensed'] and 'out of sight' not in r,
          'v3.51 log: no v3.52 calm part')  # v3.52 EP352
    s, r = run(V352EP)  # v3.52 EP352: Forgetful's ghosts
    print(r)
    p = s.ep
    check(s.ep_site == 'in' and p['rooms'] == 2 and p['give'] == 4 and p['ghost'] == 4 and p['again'] == 1 and p['held'] == 4 and
          p['stock'] == 0, "v3.52: the rooms' lines still read (%r)" % dict(p))
    check(p['undive'] == 3 and p['sensed'] == 1, 'v3.52: the calm parts (%r)' % dict(p))
    check(p['v_give'] == 3 and p['v_far'] == 1 and p['v_sight'] == 1 and p['v_untouched'] == 1, 'v3.52: out of sight (%r)' % dict(p))
    check("1 left to the game" not in r and "0 left to the game; ghosts' calm: 3 ghost dive(s) into a wall stopped, 1 ghost(s) "
          "sensed you again [verbose: 3 lines: 0 unsensed, 0 downed, 1 far, 1 untouched, 1 out of sight; victim's ghost 3]" in r,
          'v3.52: the enemy pursuit summary has the calm and the out-of-sight give-ups')
    s, r = run(V349F)
    check('enemy pursuit:' not in r and s.ef_mode is None, 'v3.49 log: no enemy pursuit line')
    s, r = run(V349F3)
    check(s.fol_mode == 'Off' and not s.fol_modes and 'enemies follow setting' not in r, 'v3.49: Off all along: no setting line')
    s, r = run(V333_END)
    check(s.fol_mode is None and 'enemies follow setting' not in r, 'v3.49: no enemies lines: no setting line')
    s, r = run(V349RZM)  # v3.49 RZ349: the Monsters
    print(r)
    check(s.rzm == ('This World', 235, 783, 17, 235, 783, 'the stock scripts', 'Whitestool, Hummer, Gum Head, Gum Head (v1), Twin '
                    'Victim, Twin Victim (v1), Tremer, Sniffer Dog, Sniffer Dog (v1)', 'in') and s.rzm_gum == 'may be rolled' and
          s.rzm_first == ('10:00:05', 2, 4, 'This World'), 'v3.49: the Monsters start, Gum Heads, first room parse (%r %r)' % (s.rzm, s.rzm_first))
    check(s.rzm_rooms == {'rooms': 2, 'revisits': 1, 'changed': 2, 'slots': 4, 'sticky': 1, 'drops': 1, 'bones': 1, 'files': 0,
                          'floor': 0, 'other': 1, 'types': 1, 'kb': 612} and s.rzm_by == {'Tremer': 1, 'Gum Head': 1, 'Sniffer Dog': 2}
          and s.rzm_lists == 1, 'v3.49: the Monsters room loads parse (%r %r)' % (s.rzm_rooms, s.rzm_by))
    check(s.rzm_anom == 1 and s.rz_anom == 0, 'v3.49: a Monsters ANOMALY counts as the Monsters\' (%d / %d)' % (s.rzm_anom, s.rz_anom))
    check([x[1:] for x in s.rzm_sets] == [('This Room', 'This World'), ('Off', 'This Room'), ('This World', '[Randomizer] read again')]
          and [c[1] for c in s.rzm_ct] == ['on', 'off again'] and s.rzm_silent == [('Twin Victim', 2)] and
          s.rzm_misc['files'] == 1 and s.rzm_misc['offdrop'] == 1 and s.rzm_misc['save'] == 1 and s.rzm_misc['saved_out'] == 1 and
          s.rzm_misc['savev'] == 1, 'v3.49: the Monsters changes, the cheat table, silent types, files, saves parse (%r %r %r)' % (
              s.rzm_sets, s.rzm_ct, s.rzm_misc))
    check(s.rzm_sess and s.rzm_sess[:6] == ('This World', '123456', 'On', '40', '2', '2') and s.rzm_sess[14:18] == ('1', '1', '1', '1'),
          'v3.49: the Monsters session line parses (%r)' % (s.rzm_sess,))
    check("randomizer monsters: This World at the start; self-check 235 of 235 source placements (783 enemy placements) in 17 scripts "
          "(the stock scripts); save filter in; Gum Heads may be rolled; the cheat table's Enemy Randomizer: on [10:01:20], off again "
          "[10:01:40]; first room 2:4 with Monsters This World [10:00:05]; 2 room load(s) randomized (1 of them a room visited again), "
          "2 of 4 placement(s) changed (made as: Sniffer Dog 2, Tremer 1, Gum Head 1), 1 kept their record's type, 1 record(s) "
          "deleted; kept as placed: 1 bones, 0 files, 0 no floor; files loaded for 1 type(s) (612 KB), 1 room(s) with words NOT the "
          "stock value (1 verbose list(s)); 1 file load(s) refused; 1 room(s) with records of earlier randomized monsters deleted; "
          "may be silent: Twin Victim in stage 2; 1 save(s) left 1 randomized record(s) out; 3 change(s): Monsters This Room (This "
          "World) [10:01:00], Monsters Off (This Room) [10:02:00], Monsters This World ([Randomizer] read again) [10:02:20]; session: "
          "40 room load(s), 2 randomized, 2 changed, 1 by record, 1 record(s) deleted (+2 off), kept 1 / 1 / 0, 1 save(s) 1 out, 1 "
          "left as found; 1 ANOMALY line(s)" in r, 'v3.49: the Monsters summary line')
    check('randomizer: Items Random' in r and '; 1 ANOMALY' not in r.split('randomizer monsters:')[0].split('randomizer: Items')[1],
          'v3.49: the Items line keeps its own ANOMALY count')
    s, r = run(V349RZMB)
    check(s.rzm_bad == ('Everywhere', 'This World') and s.rzm[1] == 230 and s.rzm[8].startswith('NOT in') and s.rzm_gum ==
          'are never rolled' and s.rzm_misc['hit'] == 1 and s.rzm_anom == 1 and 'unknown ini value: Monsters "Everywhere" -> This World'
          in r and 'self-check 230 of 235' in r and 'save filter NOT in' in r and 'the STOCK hit-shape pool' in r,
          'v3.49: an unknown Monsters value, scripts not the stock ones, no save filter, no Gum Heads, the stock hit pool (%r)' % (s.rzm,))
    check(not [v for v in s.warnings.values() if 'monsters' in v[3].lower() and 'Everywhere' not in v[3] and 'NOT in' not in v[3]],
          'v3.49: no other Monsters line lands in the warnings (%r)' % (list(s.warnings.values()),))
    s, r = run(V390GUM)  # v3.90 GUM
    check(s.rzm_gum == 'may be rolled' and not [v for v in s.warnings.values() if 'gum head' in v[3].lower()],
          "v3.90 GUM: Refined's own Gum Head guard is read, its lines are no warnings (%r, %r)" % (s.rzm_gum, list(s.warnings.values())))
    s, r = run(V31001PARK)  # v3.100.1 PARK
    s0, r0 = run(V333_END)
    check(list(s.warnings) == list(s0.warnings), "v3.100.1 PARK: the kept-file guard's lines are no warnings (%r)" % (list(s.warnings.values()),))
    s, r = run(V3114SIX)  # v3.114.0 SIX
    check(list(s.warnings) == list(s0.warnings), "v3.114.0 SIX: the event list's lines are no warnings (%r)" % (list(s.warnings.values()),))
    s, r = run(V333_END)
    check(s.rzm is None and 'randomizer monsters:' not in r, 'v3.49: no Monsters lines, no summary line')
    s, r = run(V349RZM + '''10:09:10.000 randomizer: monsters: room 5:3: 2 record(s) of another type that Refined did not make (another writer): those placements stay as placed, the records are kept
10:09:10.001 randomizer: monsters session: 2 placement(s) left as placed for a record Refined did not make (another writer); 40 placement(s) of Refined's (0 full)
''')  # v3.49 fix2 RZ349-SAVE-001
    check(s.rzm_misc['other'] == 1 and s.rzm_misc['other_n'] == 2 and s.rzm_misc['sess_other'] == 2 and
          '; 1 room(s) with 2 record(s) another writer retyped, left alone' in r and 'FULL' not in r,
          'v3.49 fix2: records of another writer parse and are summarised (%r)' % (s.rzm_misc,))
    check(s.rzl is None and 'randomizer looks:' not in r, 'v3.49: no looks lines, no looks summary line')
    s, r = run(V350RZM)  # v3.50 RM350: a save-based game, All Worlds, the reasons
    print(r)
    check(s.rzm and s.rzm[0] == 'All Worlds' and s.rzm_first == ('10:00:05', 5, 11, 'All Worlds') and
          [x[1:] for x in s.rzm_sets] == [('All Worlds', 'This World'), ('All Worlds', '[Randomizer] read again')],
          'v3.50: All Worlds at the start, in the first room line and in the changes (%r %r)' % (s.rzm, s.rzm_sets))
    check(s.rzm_rooms['rooms'] == 3 and s.rzm_rooms['changed'] == 7 and s.rzm_rooms['why_lines'] == 2 and s.rzm_rooms['adopted'] == 8
          and s.rzm_rooms['adopt_changed'] == 7 and s.rzm_rooms['roll_stock'] == 1 and s.rzm_rooms['same'] == 1 and
          s.rzm_rooms['away'] == 1 and s.rzm_rooms['other_rec'] == 0 and s.rzm_rooms['none'] == 0 and s.rzm_by['Twin Victim'] == 3,
          'v3.50: the room lines with the reasons parse, a v3.49 room line too (%r)' % (s.rzm_rooms,))
    check(s.rzm_sess and s.rzm_sess[0] == 'All Worlds' and s.rzm_sess3 == (8, 7, 1, 1, 1, 0), 'v3.50: both session lines parse (%r %r)'
          % (s.rzm_sess, s.rzm_sess3))
    check("3 room load(s) randomized (2 of them a room visited again), 7 of 11 placement(s) changed" in r and
          "; the game's own records: 8 adopted (7 changed, 1 kept); stock type kept: 1 rolled it, 1 by a stock record, 1 recorded "
          "elsewhere, 0 for another writer's record, 0 with no target" in r and '; session records: 8 adopted (7 changed)' in r and
          'may be silent: Twin Victim in stage 5' in r, 'v3.50: the summary shows adopted / kept / changed')
    check(not [v for v in s.warnings.values() if 'monsters' in v[3].lower()], 'v3.50: no Monsters line lands in the warnings (%r)' % (
        list(s.warnings.values()),))
    s, r = run(V349RZM)
    check("the game's own records" not in r and 'session records' not in r and s.rzm_rooms['why_lines'] == 0,
          'v3.50: a v3.49 log has no reasons part')
    s, r = run(V350RZMB)
    check(s.rzm_bad == ('Everywhere', 'This World'), 'v3.50: the unknown-value line with All Worlds in its list parses (%r)' % (s.rzm_bad,))
    s, r = run(V356RE)  # v3.56 RE356: Enemies and Spawn Site
    ss = [x for x in r.splitlines() if x.startswith('  randomizer spawn site: ')]
    check(s.rzm and s.rzm[0] == 'Same World' and s.rzm[1] == 238 and 'Victim 0D v1' in s.rzm[7] and s.rzm[8] == 'in',
          'v3.56 RE356: the Enemies start line parses (%r)' % (s.rzm,))
    check(s.rz_mig == [('Monsters', 'This World', 'Enemies', 'Same World', True), ('Ghosts', 'Spots', 'SpawnSite', 'On', True)],
          'v3.56 RE356: the two renamed keys (%r)' % (s.rz_mig,))
    check(s.rzm_story == [(2, "no old man's ghost (0D v1) before story flag 23B")] and s.rzm_first and s.rzm_first[3] == 'Same World',
          'v3.56 RE356: the story rule and the first room (%r %r)' % (s.rzm_story, s.rzm_first))
    check(s.rzm_rooms['rooms'] == 1 and s.rzm_rooms['changed'] == 1 and s.rzm_by.get('victim ghost') == 1,
          'v3.56 RE356: a room line with Same World and a victim ghost (%r %r)' % (s.rzm_rooms, dict(s.rzm_by)))
    check(s.ss_rooms['rooms'] == 2 and s.ss_rooms['moved'] == 3 and s.ss_rooms['n'] == 4 and s.ss_rooms['recs'] == 1 and
          s.ss_rooms['cells'] == 4044 and s.ss_kept['near where you arrive'] == 12 and s.ss_kept['asleep for its event'] == 1 and
          s.ss_nomap == [(2, 9, 'no solid map')] and s.ss_sess and s.ss_sess[0] == 'On' and s.ss_anom == 1,
          'v3.56 RE356: the spawn site lines parse (%r %r %r %r)' % (s.ss_rooms, s.ss_kept, s.ss_nomap, s.ss_sess))
    check(len(ss) == 1 and 'ini migrated: Monsters "This World" -> Enemies Same World, Ghosts "Spots" -> SpawnSite On' in ss[0] and
          '2 room load(s) with monsters (1 of them a room visited again), 3 of 4 monster(s) at a new site, 1 record(s) moved' in ss[0] and
          'NO floor map: 2:9 (no solid map)' in ss[0] and '1 ANOMALY line(s)' in ss[0], 'v3.56 RE356: the spawn site summary (%r)' % ss)
    check(s.rzl and s.rzl_first and [x for x in s.rzm_sets if x[1] == 'All Worlds'] and s.rzl_sess2 and s.rzl_sess2[10] == 'On',
          'v3.56 RE356: the looks lines with SpawnSite / Spawn Site and the Enemies change parse (%r %r)' % (s.rzl_sess2, s.rzm_sets))
    check(not [v for v in s.warnings.values() if 'spawn site' in v[3].lower() and 'floor map' not in v[3].lower()] and
          not [v for v in s.warnings.values() if 'monsters' in v[3].lower()],
          'v3.56 RE356: only the no-map line lands in the warnings (%r)' % (list(s.warnings.values()),))
    s, r = run(V349RZM)
    check(not s.rz_mig and not s.ss_rooms and 'randomizer spawn site' not in r, 'v3.56 RE356: a v3.49 log has no spawn site line')
    s, r = run(V351SN)  # v3.51 SN351: the event dogs and the second roll
    print(r)
    check(s.rzm and s.rzm[1] == 238 and s.rzm[4] == 238 and s.rzm_ev == (3, 3, 'On') and s.rzm_sess4 == (2, 'On', 3, 3),
          'v3.51: the start line (238), the event dogs line and the session line parse (%r %r %r)' % (s.rzm, s.rzm_ev, s.rzm_sess4))
    check(s.rzm_rooms['rooms'] == 3 and s.rzm_rooms['changed'] == 3 and s.rzm_rooms['again'] == 2 and s.rzm_rooms['ev_rooms'] == 2 and
          s.rzm_rooms['ev_set'] == 3 and s.rzm_rooms['ev_clear'] == 3 and s.rzm_rooms['why_lines'] == 3 and s.rzm_lists == 3,
          'v3.51: the room lines with the second roll and the event dogs parse (%r)' % (s.rzm_rooms,))
    check('; event dogs 3 of 3 stock (rolled once story flag 130 is set), roll again On' in r and
          '; 2 rolled again for their own type; event dogs in 2 room load(s): 3 rolled (story flag 130 set), 3 kept as placed '
          '(flag clear)' in r and '; session: 2 rolled again (roll again On), event dogs 3 planned / 3 kept asleep' in r,
          'v3.51: the summary shows the event dogs and the second roll')
    check(not [v for v in s.warnings.values() if 'monsters' in v[3].lower()], 'v3.51: no Monsters line lands in the warnings (%r)' % (
        list(s.warnings.values()),))
    s, r = run(V358RZ)  # v3.58 RZ358
    check(s.rzm_rooms['rooms'] == 4 and s.rzm_dead['rooms'] == 1 and s.rzm_dead['dead'] == 2 and s.rzm_dead['hid'] == 1 and
          s.rzm_dead['killed'] == 1 and s.rzm_dead['v_hid'] == 1 and s.rzm_dead['saves'] == 1 and s.rzm_dead['save_dead'] == 2 and
          s.rzm_lists == 4, 'v3.58 RZ358: the room line with the dead, the verbose body line, the save line parse (%r %r %d)' % (
              s.rzm_rooms, s.rzm_dead, s.rzm_lists))
    check(s.rzm_cp['rooms'] == 1 and s.rzm_cp['made'] == 2 and s.rzm_cp['drawn'] == 3 and s.rzm_cp['sited'] == 1 and
          s.rzm_cp['files'] == 1 and s.rzm_cp['not'] == 1 and s.rzm_cp['files_lines'] == 1 and s.rzm_cp_by['Hummer'] == 1 and
          s.rzm_sess5 == (2, 1, 1, 0, 2, 0) and s.rzm_sess6 == (1, 3, 1, 2, 1, 3) and s.cp_recs['rooms'] == 1 and
          s.cp_recs['not'] == 1 and s.cp_recs['v'] == 1, "v3.58 RZ358: the copies' lines and the session lines parse (%r %r %r %r %r)" % (
              s.rzm_cp, s.rzm_cp_by, s.rzm_sess5, s.rzm_sess6, s.cp_recs))
    check('; the dead stayed dead in 1 room load(s): 2 bod(ies) as they died (1 with the placement empty), 1 by a kill bit; 1 save(s) '
          'kept 2 randomized bod(ies) dead as kill bits' in r and '; copies drawn in 1 room load(s): 2 made (as Hummer 1, Twin Victim 1), '
          "3 drawn (1 at a site of their own), 1 kept their original's type (files), 1 not made" in r and
          '  enemy records for copies: 1 cop(ies) not made in 1 room load(s)' in r, 'v3.58 RZ358: the summary shows them')
    check(not [v for v in s.warnings.values() if 'monsters' in v[3].lower() or 'copies' in v[3].lower()],
          'v3.58 RZ358: none of them lands in the warnings (%r)' % (list(s.warnings.values()),))
    s, r = run(V358RZ_LOST)
    check(s.rzm_dead['v_lost'] == 1 and '1 BACK (no kill index)' in r, 'v3.58 RZ358: a body that stood again is said in the summary')
    s, r = run(V351SN)
    check(not s.rzm_dead and not s.rzm_cp and 'the dead stayed dead' not in r and 'copies drawn' not in r,
          'v3.58 RZ358: a v3.57 log has none of them')
    s, r = run(V351SN.replace(SN351_EVIN % (3, 'On'), SN351_EVIN % (5, 'Off')))
    check(s.rzm_ev == (5, 3, 'Off') and '; event dogs 5 of 3 stock (NOT the stock count) (rolled once story flag 130 is set), roll '
          'again Off' in r, 'v3.51: event dogs not the stock 3: said in the summary (%r)' % (s.rzm_ev,))
    s, r = run(V350RZM)
    check(s.rzm_ev is None and s.rzm_sess4 is None and 'event dogs' not in r and 'rolled again' not in r and
          s.rzm_rooms['again'] == 0 and s.rzm_rooms['ev_rooms'] == 0, 'v3.51: a v3.50 log has no event dogs / second roll parts')
    s, r = run(V350R)  # v3.50 R302: the user's game today
    check(len(s.r3_own) == 1 and s.r3_own[0][2:4] == ('Playable Eileen', 'Playable Eileen') and s.r3_hook is None and
          len(s.r3_seed) == 4 and s.r3_anom == 0 and
          "room 302: look Playable Eileen, walk Playable Eileen (at start) [10:00:00]; Playable Eileen v1.24 loaded without "
          "SH4PE_Room302Yield (older than the hand-over); LookDownLimit 85, LookUpLimit 85, LookFeel 1, WalkSpeed 0.65; first start: "
          "4 key(s) seeded (LookDownLimit 85, LookUpLimit 85, LookFeel 1, WalkSpeed 0.65) from Playable Eileen's ini" in r and
          'look hooks in' not in r, 'v3.50: Room 302 with Playable Eileen v1.24.4: its owners line, the seed, no hook (%r)' % (s.r3_own,))
    s, r = run(V350RA)
    check(s.r3_hook == ('10:00:00', 'at start') and s.r3_visits == 2 and s.r3_n == [420, 25200, 3100, 40, 25, 15, 1, 24100] and
          s.r3_sets == [('10:06:00', 'WalkSpeed', '0.65', '0.8', 'Options')] and s.r3_bad == [('LookFeel', '0.8', '1')] and
          s.r3_rebuilt == 1 and s.r3_anom == 1 and s.r3_seed == [('LookDownLimit', '85', 'the default')],
          'v3.50: Room 302 owned by Refined: hooks, visits summed, a change, an off-row value, a rebuild, an anomaly (%r %r)' % (
              s.r3_n, s.r3_bad))
    check("room 302: look SH4 Refined, walk SH4 Refined (at start) [10:00:00]; Playable Eileen not loaded; " in r and
          '; look hooks in [10:00:00]; ini value(s) off the rows: LookFeel=0.8 -> 1; 2 visit line(s), 420 s: look 25200 tick(s) '
          '(eased 3100, clamped 40: up 25, down 15; view rebuilt 1), walk 24100 tick(s); 1 change(s): WalkSpeed 0.65 -> 0.8 '
          '(Options) [10:06:00]; 1 ANOMALY line(s)' in r and "from Playable Eileen's ini" not in r,
          'v3.50: the Room 302 summary line (Refined)')
    s, r = run(V350RW)
    check(len(s.r3_own) == 2 and s.r3_own[0][9] and not s.r3_own[1][9] and s.r3_own[1][2:4] == ('SH4 Refined', 'Playable Eileen') and
          'room 302: look SH4 Refined, walk Playable Eileen (first game tick) [10:00:01]; Playable Eileen v1.25 yields look '
          '(SH4PE_Room302Yield)' in r and 'STILL WAITING' not in r and s.r3_hook == ('10:00:01', 'first game tick'),
          'v3.50: a yielding Playable Eileen decided on the first tick (%r)' % (s.r3_own,))
    s, r = run(V333_END)
    check(not s.r3_own and 'room 302:' not in r, 'v3.50: no Room 302 lines, no summary line')
    s, r = run(V361R3)  # v3.61 R3361
    check(s.r3_pehead == ('10:12:30', 1, 0) and s.r3_fold == {"Thermal Vision's heat body": 2} and s.r3_anom == 1 and
          "; Playable Eileen's FirstPersonBody 1, HideHead 0 [10:12:30]; head folded in Thermal Vision's heat body (2 visit(s)); "
          "1 ANOMALY line(s)" in r, 'v3.61 R3361: the head fold lines read and summed (%r %r)' % (s.r3_pehead, s.r3_fold))
    s, r = run(V350RA)
    check(s.r3_pehead is None and not s.r3_fold and 'head folded' not in r and "FirstPersonBody" not in r,
          'v3.61 R3361: a v3.60 log has no head fold parts')
    s, r = run(V362HY)  # v3.62 HY362
    h = s.hy
    check(h['host'][1] == "Playable Eileen's sites (v1.26+ calls SH4 Refined)" and h['host'][3] == 7 and h['pe'][1:] == (2, 1, 7, 'set') and
          h['built'] == 2 and h['bones'] == 30 and h['rel'] == {'1': 1} and h['shown'] == 2 and len(h['hidden']) == 1 and
          h['visits'] == 1 and h['vt'][1] == 2 and h['push'] == 31.5 and len(h['sets']) == 1 and h['anom'] == 1 and
          h['ends'] == {'release(1): the switch On in Room 302': 1, "Room 302's player destroy": 1} and "henry's body: host Playable Eileen's sites (v1.26+ calls SH4 Refined) (first game tick) [10:00:01]; offer 7;"
          in r and 'PE v1.26 yield v2 decided 1 yield 7 (bit 4 set)' in r and 'built 2 (through Playable Eileen' in r and
          'PE releases: release(1) 1' in r and '1 ANOMALY line(s)' in r, 'v3.62 HY362: the PE-hosted lines read and summed (%r)' % (h,))
    s, r = run(V394EB)  # v3.94.0
    e = s.eb
    check(e['host'][1] == "Playable Eileen's sites (they call SH4 Refined)" and e['host'][2:4] == ('first game tick', '15') and e['host'][4] == '1.42' and
          e['built'] == 1 and e['bones'] == 38 and e['shown'] == 2 and e['quick'] == 1 and e['anom'] == 1 and
          e['vt'] == [120, 1, 3500, 90, 800, 3600, 3490, 100] and s.hy['host'] is None and s.hy['built'] == 0 and
          'decided 1 yield 15 (bit 8 set), its struct there; Show Body 1' in r and 'drawn camera ours 3490, not ours 100' in r and
          'FLICKER: 1 hide(s)' in r and "henry's body" not in r, "v3.94.0: Eileen's body lines read and summed, Henry's untouched (%r)" % (e,))
    s, r = run(V394EB.replace('yield 15', 'yield 7'))
    check('yield 7 (bit 8 clear)' in r, 'v3.94.0: a Playable Eileen that keeps her says so')
    on = "10:00:02.000 eileen's settings: Playable Eileen's table (version 1, 56 rows) is shown in SH4 Refined's menus\n"  # v3.97.0 ROWS
    off = "10:00:03.000 eileen's settings: Playable Eileen's own menu shows them (from v1.58.0 on: only her ini): the floating menu is off\n"
    again = "10:00:04.000 eileen's settings: shown in SH4 Refined's menus again\n"
    s, r = run(V333_END + on + off + again)
    check(s.prw['on'][1:] == (1, 56) and len(s.prw['back']) == 1 and s.prw['again'] == 1 and "eileen's settings: 56 rows in SH4 Refined's menus since 10:00:02" in r and
          'given back 1 time(s): the floating menu is off' in r and 'FAIL: Play' not in r, "v3.97.0: her settings in our menus (%r)" % (s.prw,))
    s, r = run(V333_END + on + "10:00:05.000 ANOMALY: eileen's settings: Playable Eileen's why faulted (code C0000005): her own menu shows them again for this session\n")
    check("FAIL: Playable Eileen's why faulted (code C0000005)" in r and any("eileen's settings" in str(a) for a in s.anomalies), "v3.97.0: a fault in her dll is a FAIL and an anomaly (%r)" % (s.prw,))
    s, r = run(V333_END + "10:00:02.000 eileen's settings: Playable Eileen's table is not used (an id twice, row 101): her own menu shows them (from v1.58.0 on: only her ini)\n")
    check('her table was refused (an id twice, row 101)' in r, "v3.97.0: a refused table (%r)" % (s.prw,))
    s, r = run(V333_END)
    check("eileen's settings" not in r, 'v3.97.0: no line of hers, no line')
    check('hud pieces' not in r and not s.hud_who, 'v3.115.0 X2: no line of the HUD, no line')
    s, r = run(V333_END + "10:00:33.000 eileen's settings: the pause menu has no row Eileen's Settings ([Menu] Enabled=0): she is not ready\n")  # v3.115.0 X2
    check("never shown by SH4 Refined; no row in the pause menu with the floating menu off: she is not ready [10:00:33" in r, 'v3.115.0 X2: no row, and why (%r)' % (s.prw,))
    who = "10:00:03.000 hud: Playable Eileen On: health %s (HUD Style Stock, or our HUD is off), player's curse ring SH4 Refined's, belt colours SH4 Refined's, examine icon Playable Eileen's\n"
    s, r = run(V333_END + on + who % "Playable Eileen's")
    check("hud pieces: Playable Eileen On: health Playable Eileen's (HUD Style Stock, or our HUD is off), curse ring SH4 Refined's" in r and "it was the game's gauge" not in r, 'v3.115.0 X2: her v1.57.0 draws it (%r)' % (s.hud_who,))
    s, r = run(V333_END + on.replace('56 rows', '46 rows') + who % "the game's gauge")
    check("health the game's gauge (HUD Style Stock, or our HUD is off)" in r and "it was the game's gauge" not in r, 'v3.115.0 X2: her v1.58.0 draws none (%r)' % (s.hud_who,))
    s, r = run(V333_END + on.replace('56 rows', '46 rows') + who % "Playable Eileen's")
    check("her table has 46 rows: from v1.58.0 on she has no health of her own, it was the game's gauge" in r, 'v3.115.0 X2: the wrong words of v3.114.0 (%r)' % (s.hud_who,))
    s, r = run(V333_END + "10:00:03.000 hud: no Playable Eileen: health SH4 Refined's, player's curse ring none, belt colours SH4 Refined's, examine icon SH4 Refined's\n")
    check("hud pieces: no Playable Eileen: health SH4 Refined's, curse ring none" in r, 'v3.115.0 X2: without her (%r)' % (s.hud_who,))
    # v3.116.0 STICK: the lines of stickfix.inc
    stick = "10:00:01.000 stick: a quick flick from one side to the other no longer freezes the stick (00406F50, at start; both sticks, Henry and Eileen); hidden [Fixes] StickFlick=0 turns it off\n"
    s, r = run(V333_END + stick + "10:09:01.000 stick session: quick flicks mended: left stick 12 sideways, 3 up and down; right stick 0 and 1\n")
    check("stick, the repair of a quick flick: SH4 Refined's; mended: left 12 sideways, 3 up and down, right 0 and 1" in r, 'v3.116.0: ours, counted (%r)' % (s.stick,))
    s, r = run(V333_END + "10:00:01.000 stick: the repair of a quick flick is Playable Eileen's (v1.58)\n")
    check("a quick flick: Playable Eileen's" in r and 'mended' not in r, 'v3.116.0: hers (%r)' % (s.stick,))
    s, r = run(V333_END + "10:00:01.000 stick: the repair of a quick flick is off ([Fixes] StickFlick=0): the game's own code\n")
    check("a quick flick: off ([Fixes] StickFlick=0)" in r, 'v3.116.0: off (%r)' % (s.stick,))
    s, r = run(V333_END + "10:00:01.000 stick: 00406F50 is not the GOG v7 code (another mod?): the repair of a quick flick is not in\n")
    check("NOT in: other bytes at 00406F50" in r and any('GOG v7 code' in str(w) for w in s.warnings), 'v3.116.0: not in, a warning (%r)' % (s.stick,))
    s, r = run(V333_END)
    check('quick flick' not in r, 'v3.116.0: no line of the stick, no line')
    # v3.98.0 JOIN: her reaching hand and her movement (earm.inc, emove.inc), and the HUD's one new line
    h = ("10:00:01.000 eileen's hand: SH4 Refined's (first game tick): 004F7452, 004F745B, 004F72D0, 004FFF21\n"
         "10:00:01.001 eileen's movement: SH4 Refined's (first game tick): hook in at 0052DF2C; walk speed in the game's own factor\n"
         "10:00:01.002 eileen's body: settings: 4 value(s) taken from SH4PlayableEileen.ini [Room302], once (her file is not changed): EileenBody 1, ArmReach 1\n")
    h2 = ("10:00:05.000 eileen's hand: out to the thing pressed at (120, 300, -40) in room 1\n"
          "10:00:06.000 eileen's hand: door 03 pressed: it waits for her hand\n"
          "10:00:06.300 eileen's hand: drawn at full reach: wrist 0.4 from its goal, elbow 95 deg, hand turned 12 deg, goal 20 from the point\n"
          "10:00:06.400 eileen's hand: the door is handed to the game after 0.40 s (the hand is out, hand 1.00)\n"
          "10:00:08.000 eileen's hand: door 04 pressed: no wait\n"
          "10:00:09.000 eileen's movement: the left stick (raw 20000, -15000): ahead 0.40, aside 0.60\n")
    s, r = run(V333_END + h + h2)
    s0, _ = run(V333_END)
    check(s.eh['ours'][1] == 'first game tick' and s.eh['doors'] == {'it waits for her hand': 1, 'no wait': 1} and s.eh['go'] == {'the hand is out': 1} and
          s.eh['out'] == 1 and "eileen's hand and movement: hand SH4 Refined's (first game tick) [10:00:01]; doors pressed: it waits for her hand 1, no wait 1; "
          "waits ended: the hand is out 1; longest wait 0.40 s; reached for 1 thing(s); movement SH4 Refined's (first game tick) [10:00:01], walk speed "
          "in the game's own factor, the left stick walked her" in r and len(s.warnings) == len(s0.warnings) and
          len(s.anomalies) == len(s0.anomalies), 'v3.98.0: a normal visit: every line known, no warning (%r %r)' % (s.eh, list(s.warnings)[:3]))
    s, r = run(V333_END + h + h2.replace('after 0.40 s', 'after 3.10 s'))
    check('LONGER than Arm Reach Delay can be' in r, 'v3.98.0: a wait that did not end in time is told')
    s, r = run(V333_END + (h + h2.split('\n10:00:09')[0] + '\n').replace("eileen's hand", "henry's hand").replace('her hand', 'his hand'))  # v3.100.0 HENRY
    check(s.eh['doors'] == {'it waits for his hand': 1, 'no wait': 1} and s.eh['go'] == {'the hand is out': 1} and s.eh['out'] == 1 and
          "henry's and eileen's hand, her movement: hand SH4 Refined's (first game tick)" in r and len(s.warnings) == len(s0.warnings) and
          len(s.anomalies) == len(s0.anomalies), "v3.100.0: Henry's hand: every line known (%r %r)" % (s.eh, list(s.warnings)[:3]))
    s, r = run(V333_END + "10:00:02.000 henry's hand: Playable Eileen v1.44 keeps the four sites of the reaching hand (she gives them from v1.45 on, unless [Room302] HandOver=0): "
               "his hand stays off this session, the game's own doors\n")
    check(len(s.warnings) == len(s0.warnings) and len(s.anomalies) == len(s0.anomalies), "v3.100.0: Playable Eileen keeps the sites: no warning")
    for a in ("room 302: eileen's hand: the tick faulted: no reaching hand and no waiting door this session",
              "room 302: eileen's hand: Playable Eileen leaves it to SH4 Refined but a site does not hold the game's bytes: nobody's hand this session, the game's own doors",
              "room 302: eileen's movement faulted (before the move): the game's own movement for this session",
              "room 302: eileen's movement: Playable Eileen gives it, but 0052DF2C is another module's: the game's own movement this session"):
        s, r = run(V333_END + '10:00:02.000 ANOMALY: %s\n' % a)
        check(len(s.anomalies) == len(s0.anomalies) + 1 and len(s.eh['anom']) == 1 and '; FAIL: ' + a[10:] in r, 'v3.98.0: an anomaly is told: %s' % a)
    s, r = run(V333_END + "10:00:01.000 eileen's movement: not offered to Playable Eileen (0052DF2C is not the stock call): it stays hers\n"
                          "10:00:09.000 eileen's hand: this body has no right arm chain 12 to 16: no reach\n")
    check(len(s.warnings) == len(s0.warnings) + 2 and "hand not SH4 Refined's; NO ARM" in r and 'NOT offered: 0052DF2C is not the stock call' in r,
          'v3.98.0: not offered, no arm: told, and warnings (%r)' % (s.eh,))
    s, r = run(V333_END + "10:00:00.900 hud belt: the item box's colour mixtures are not hooked: Playable Eileen keeps her selection colours\n")
    check(len(s.warnings) == len(s0.warnings) + 1, "v3.98.0: the selection colours' hooks not in: a warning")
    check(s0.eh_line() is None, 'v3.98.0: none of its lines, no line')
    # v3.99.0 JOIN: the new lines, normal and wrong
    j = ("10:00:01.000 shadows: on a floor marked as shade a figure keeps its shadow (at the call 0052AF95, if the Thermal hooks are in)\n"
         "10:00:01.010 darkness: Playable Eileen can ask for daylight (SH4PE_Daylight)\n"
         "10:00:02.000 [v] shadows: room 2:02: at 0 0 -6500 the floor is marked as shade (the game drops the shadow there): it is kept\n"
         "10:00:03.000 lens: the glass bends the picture (frame copy 2560x1440, 8 samples a pixel)\n"
         "10:00:03.100 lens: Breath, strength Strong: its first frame (4 draw calls, 2 frame copies)\n"
         "10:00:04.000 [v] enemies: ghost copy 8A000012 in room 5:4: source 00050012 type 0C v0, asked as type 0D v1 (the Randomizer's draw), stands as type 0D\n"
         "10:00:04.500 [v] enemies: ghost 00020031 waits outside room 2:15: no wall there it could come out of (it keeps pursuing you)\n"
         "10:00:05.000 extra menu: load game: slot read, world restart to stage 2 room 4; the music stays paused until the room runs\n"
         "10:00:06.500 load game: the loaded room runs after 1500 ms (stage 2 room 4): the level music fades in (0x56E960(-1) from pause mode 2)\n"
         "10:00:07.000 darkness: Playable Eileen asks for daylight: the game's own light\n"
         "10:00:09.000 darkness: the daylight is over: back at once\n")
    s, r = run(V333_END + j)
    check('new in v3.99.0: Load Game: 1 silent, 1 room(s) running (at most 1500 ms), 0 into a menu / cut-scene; the lens bends the picture (2560x1440, 8 '
          'sample(s) a pixel); shadow kept on shaded floor in 2:02; ghost copies 1, 1 drawn; ghosts waited outside 2:15 (1); daylight: Playable Eileen can '
          'ask, asked 1, over 1\n' in r + '\n' and len(s.warnings) == len(s0.warnings) and len(s.anomalies) == len(s0.anomalies),
          'v3.99.0: normal lines known, no warning (%r %r)' % (s.j9_line(), list(s.warnings)[:3]))
    for a, b, told in ((', stands as type 0D', ', stands as type 0C', 'WRONG TYPE: 8A000012 in 5:4 asked 0D, stands 0C'),
                       ('pause mode 2)\n', 'pause mode 2): NOT seen running\n', 'NOT seen running 1 time(s)'),
                       ('lens: the glass bends the picture (frame copy 2560x1440, 8 samples a pixel)',
                        'lens: no frame copy (CopyRects failed): the glass does not bend the picture (logged once per change)', 'did NOT bend the picture (CopyRects failed)')):
        assert a in j
        s, r = run(V333_END + j.replace(a, b))
        check(told in r and len(s.warnings) == len(s0.warnings) + 1, 'v3.99.0: told, and a warning: %s (%r)' % (told, s.j9_line()))
    s, r = run(V333_END + "10:00:02.000 ANOMALY: darkness: a fault in Playable Eileen's SH4PE_Daylight: not asked again in this session, the darkness is drawn as chosen\n")
    check(len(s.anomalies) == len(s0.anomalies) + 1 and "FAIL: a fault in Playable Eileen's SH4PE_Daylight" in r, 'v3.99.0: the fault is told (%r)' % s.j9_line())
    check(s0.j9_line() is None, 'v3.99.0: none of its lines, no line')
    s, r = run(V362HY)
    check(s.eb['lines'] == 0 and "eileen's body" not in r, "v3.94.0: a log without her lines has no Eileen's body line")
    s, r = run(V362HN)
    h = s.hy
    check(h['native'] and h['host'][1] == "SH4 Refined's own sites (no Playable Eileen)" and h['stage'] == 1 and len(h['waits']) == 1 and
          h['built'] == 1 and 'own sites in [10:00:00]' in r and 'stage-list lines 1 (arena full 0)' in r,
          'v3.62 HY362: the native lines read (%r)' % (h,))
    s, r = run(V350RA)
    check(s.hy['host'] is None and "henry's body" not in r, 'v3.62 HY362: a v3.61 log has no Henry body line')
    s, r = run(V362HY)  # v3.63 HB363
    check(s.hy['quick'] == 0 and s.hy['agesN'] == 0 and 'FLICKER' not in r and 'drawn camera:' not in r,
          'v3.63 HB363: a v3.62 visit line (no ages) and a hide 5 s long: no flicker, no camera part')
    s, r = run(V363HB)
    h = s.hy
    check(h['quick'] == 2 and h['agesN'] == 1 and h['ages'] == [4000, 1998, 0, 32, 2] and h['visits'] == 1 and h['vt'][2] == 6000 and
          'FLICKER: 2 hide(s) shown again within 0.25 s' in r and
          'drawn camera: our newest push 4000, the push before 1998, older 0, none of ours 32; near-plane changes 2' in r,
          'v3.63 HB363: the quick hides counted, the visit line\'s camera ages read (%r)' % (h,))
    s, r = run(V350FI)  # v3.50 FI350: Fade In
    print(r)
    check(s.fi == ('in', 'scene pass', 'Fade + Portal', '0.80') and s.fi_rooms == 2 and s.fi_portals == 1 and
          s.fi_src == {'room load': 2, 'follower': 1, 'copy': 1, 'revive': 1} and
          s.fi_skip == {'type': 1, 'dead': 1, 'own portal': 1} and s.fi_starts == {'room load': 1, 'follower': 1},
          'v3.50: the Fade In lines read (%r %r %r %r)' % (s.fi, dict(s.fi_src), dict(s.fi_skip), dict(s.fi_starts)))
    check("fade in: Fade + Portal at the start (0.80 s; portal scene pass); 5 fade(s) in 2 room visit(s) (room load 2, follower 1, "
          "copy 1, revive 1); 1 blood portal(s), first drawn [10:00:09] (3D viewport); not faded 3 (type 1, dead 1, own portal 1); "
          "verbose: 2 start line(s); own draw states: type 0A (pre-draw 0045C840); 2 change(s): Fade (menu) [10:00:30], Fade + "
          "Portal ([Gameplay] read again) [10:00:50]" in r, 'v3.50: the Fade In summary line')
    s, r = run(V350FI2)
    print(r)
    check(s.fi and s.fi[0] == 'OFF' and s.fi_bad == ('Dissolve', 'Fade + Portal') and
          'fade in: OFF (0045C880, the game\'s see-through enemy draw, is not the stock code: another mod?); 0 fade(s) in 0 room '
          'visit(s); unknown ini value: FadeIn "Dissolve" -> Fade + Portal' in r,
          'v3.50: Fade In off and an unknown ini value (%r %r)' % (s.fi, s.fi_bad))
    check([v for v in s.warnings.values() if 'fade in: OFF' in v[3]], 'v3.50: Fade In OFF (not the stock code) is in the warnings too')
    s, r = run(V350FI3)
    print(r)
    check(s.fi == ('in', 'scene pass', 'Fade + Portal', '0.80') and s.fi_fault == ('10:01:00', 'the model draw', 'C0000005') and
          s.fi_sets == [('10:01:05', 'Off', 'NOT saved')] and
          'fade in: Fade + Portal at the start (0.80 s; portal scene pass); 2 fade(s) in 1 room visit(s) (ghost 1, monster 1); 1 blood '
          'portal(s), NEVER DRAWN; 1 change(s): Off (NOT saved) [10:01:05]; FAULT in the model draw (code C0000005) [10:01:00]: '
          'off for the session' in r, 'v3.50: a portal never drawn, a fault, an unsaved change (%r %r %r)' % (s.fi, s.fi_fault, s.fi_sets))
    s, r = run(V333_END + '10:00:00.300 ' + FI_INSTALL % ('NOT available (no scene pass)', 'Fade') + '\n')
    check(s.fi == ('in', 'NOT available', 'Fade', '0.80') and 'fade in: Fade at the start (0.80 s; portal NOT available); 0 fade(s) in 0 '
          'room visit(s)' in r, 'v3.50: no scene pass: the portal is not available (%r)' % (s.fi,))
    s, r = run(V333_END)
    check(s.fi is None and 'fade in:' not in r, 'v3.50: no Fade In lines, no summary line')
    s, r = run(V351MU)  # v3.51 MU351: the sound in the Extra Menu's lists
    print(r)
    check(s.mu_set == ('10:00:00', 'paused', '1') and s.mu[('load list', 'from the pause')] == 2 and s.mu[('load list', 'paused')] == 2
          and s.mu[('load list', 'back in the pause')] == 1 and s.mu[('load list', 'a save loads')] == 1 and
          s.mu[('save menu', 'paused')] == 1 and s.mu[('storage chest', 'loud')] == 1 and s.mu_anom == 1 and
          s.mu_loud == [('10:00:40', 'storage chest', 'from the pause', 'PLAYS quietly')],
          'v3.51: the Extra Menu sound lines read (%r %r %r)' % (s.mu_set, dict(s.mu), s.mu_loud))
    check('extra menu sound: paused in the three lists as in the pause menu at the start (PauseSound=1); load list: opened 2 (2 from '
          'the pause, music paused in 2), closed 2 (1 back in the pause, 1 a save loads); save menu: opened 1 (1 from the pause, music '
          'paused in 1), closed 1 (1 back in the pause); storage chest: opened 1 (1 from the pause, music paused in 0), closed 0; the '
          'music NOT paused 1 time(s): storage chest from the pause (PLAYS quietly) [10:00:40]; 1 ANOMALY line(s)' in r,
          'v3.51: the Extra Menu sound summary line')
    check(not [v for v in s.warnings.values() if 'sound in the' in v[3]], 'v3.51: no Extra Menu sound line lands in the warnings')
    s, r = run(V351MU0)
    print(r)
    check(s.mu_set == ('10:00:00', 'v3.50', '0') and not s.mu_loud and s.mu[('load list', 'from play')] == 1 and
          s.mu[('load list', 'back to play')] == 1 and
          'extra menu sound: v3.50 (the music plays quietly in the three lists) at the start (PauseSound=0); load list: opened 2 (1 '
          'from the pause, music paused in 0, 1 from play), closed 2 (1 back in the pause, 1 back to play)' in r and 'NOT paused' not in r,
          'v3.51: PauseSound=0 and a list from play: counted, no fault (%r %r)' % (dict(s.mu), s.mu_loud))
    s, r = run(V333_END)
    check(s.mu_set is None and not s.mu and 'extra menu sound' not in r, 'v3.51: no Extra Menu sound lines, no summary line')
    s, r = run(V352QL)  # v3.52 QL352: Quick Load's paths
    print(r)
    check(s.ql_set == ('10:00:00', 'pause', '1', None) and s.ql['pause'] == 2 and s.ql['key'] == 1 and s.ql['closed'] == 1 and
          s.ql['back'] == 1 and s.ql['drop'] == 1 and s.ql['refused'] == 1 and s.ql_black == [16, 16] and s.ql_ms == [1800] and
          dict(s.ql_closed) == {'a message was up': 1} and not s.ql['loud'] and not s.ql['late'] and s.ql_anom == 0,
          'v3.52: the Quick Load lines read (%r %r %r %r)' % (s.ql_set, dict(s.ql), s.ql_black, dict(s.ql_closed)))
    check('quick load: inside the pause at the start (QuickLoadInPause=1); 4 quick load(s) (2 inside the pause, 1 by the key in '
          'play, 1 after the pause closed (v3.51)); v3.51 path because: a message was up x1; black in 16 frame(s) (worst 16); the '
          'music held until the loaded room ran: 1800 ms on average (worst 1800); 1 handed to a menu / cut-scene of the loaded room; '
          '1 refused at black' in r, 'v3.52: the Quick Load summary line')
    check(not [v for v in s.warnings.values() if 'quick load' in v[3]], 'v3.52: no Quick Load line lands in the warnings')
    s, r = run(V352QL2)
    print(r)
    check(s.ql_set == ('10:00:00', 'v3.51', '1', '0055A160 is not stock') and s.ql['late'] == 1 and s.ql['loud'] == 1 and
          s.ql['notrun'] == 1 and s.ql_anom == 2 and
          'quick load: the pause closes first (v3.51) at the start (QuickLoadInPause=1: 0055A160 is not stock); 1 quick load(s) (1 '
          'inside the pause); black in 90 frame(s) (worst 90); the music held until the loaded room ran: 30000 ms on average (worst '
          '30000); 1 NOT black in time; the music NOT paused at black 1 time(s); the loaded room NOT seen running 1 time(s); 2 '
          'ANOMALY line(s)' in r, 'v3.52: the Quick Load faults counted (%r %r)' % (s.ql_set, dict(s.ql)))
    s, r = run(V333_END + '10:00:05.000 quick load: slot 1 (sequence 25), stage 2 room 4, game time 40974\n')
    check(s.ql['unknown'] == 1 and 'quick load: (no start line); 1 quick load(s) (1 path not logged)' in r,
          'v3.52: a v3.51 quick load line (no path) is counted')
    s, r = run(V333_END)
    check(s.ql_set is None and not s.ql and 'quick load:' not in r, 'v3.52: no Quick Load lines, no summary line')
    s, r = run(V352SND)  # v3.52 SND352: Sound
    print(r)
    check(s.snd_in == ('Smooth', 'in', 'in', 'in', 'in') and s.snd_start and s.snd_start[1][:5] == ('Stereo', '1', '1', 'Smooth', '100')
          and len(s.snd_changes) == 5 and s.snd_changes[0][1:] == ('Mode', 'Stereo', 'Headphones', 'Options') and
          s.snd_changes[1][1:] == ('Stereo Width', '100', '80', 'Options') and s.snd_changes[4][1:] == ('Mode', 'Headphones', 'Stereo',
          'Options discarded') and len(s.snd_min) == 2 and dict(s.snd_fix) == {'byte': 1, 'engine': 1, 'discard': 1} and not s.snd_anom,
          'v3.52: the Sound lines read (%r %r %r %r)' % (s.snd_in, s.snd_start, s.snd_changes, dict(s.snd_fix)))
    check("sound: at the start Mode Stereo (the game's Sound 1, engine 1), pan law Smooth, Stereo Width 100 %, Room Reverb On (probe "
          "ok), Night Mode Off, Mono fold on; speakers stereo (00140004)  [10:00:01]; sites all in; 5 change(s): Mode Stereo -> "
          "Headphones (Options) [10:01:30], Stereo Width 100 -> 80 (Options) [10:01:31], Room Reverb On -> Off (Options) [10:01:32], "
          "Night Mode Off -> Low (Options) [10:01:33], Mode Headphones -> Stereo (Options discarded) [10:01:40]; 2 minute line(s): pans "
          "2D 1500 (one ear only 0.3 %; the stock law 33.3 %), streams 300 (one ear only 0.0 %; the stock law 33.3 %); volumes 2D 2000, "
          "3D 50, streams 400 (Night Mode changed 700); Mono: 0 stream block(s), 0 music fold(s); the Sound byte put back 1 time(s), the "
          "engine re-applied 2 time(s) (1 at an Options discard)" in r, 'v3.52: the Sound summary line')
    check(not [v for v in s.warnings.values() if v[3].startswith('sound: ')], 'v3.52: no Sound line lands in the warnings')
    s, r = run(V352SND1)
    print(r)
    check(s.snd_in[0] == 'Stock' and s.snd_in[1] == 'NOT IN' and s.snd_first == ('10:00:01', 'Mono', '0') and s.snd_anom == 1 and
          s.snd_notin == [('volume (004090A6 / 00409285 / 0040B5E7)', '004090A6')] and
          "sound: at the start Mode Mono (the game's Sound 0, engine 0), pan law Stock, Stereo Width 100 %, Room Reverb On (PROBE "
          "FAILED: none), Night Mode Off, Mono fold on; speakers stereo (00140004)  [10:00:01]; sites NOT IN: volume (PanLaw=Stock); "
          "first start: Mode Mono from the save's Sound 0  [10:00:01]; NOT the GOG code: volume (004090A6 / 00409285 / 0040B5E7) "
          "004090A6; 1 ANOMALY line(s)" in r, 'v3.52: the first start, PanLaw=Stock, a site not stock, the probe failed (%r %r)' % (
              s.snd_in, s.snd_first))
    s, r = run(V356SD)  # v3.56 SD356: Background, keep-awake, focus, the device watch
    print(r)
    check(s.sd_bg == ('Mute', 'in', 'on', 'on') and s.sd_keep == ('10:00:01', '-72.2', '8') and s.sd_keep_re == 1 and
          [x[1] for x in s.sd_focus] == ['away', 'back'] and s.sd_dev == ('10:00:01', SD_SPK, "Windows' default when its sound started") and
          [x[1] for x in s.sd_dev_ev] == ['new', 'unplugged'] and s.snd_changes[-1][1:] == ('Background', 'Mute', 'Play', 'Options') and
          not s.snd_anom, 'v3.56: the SD356 lines read (%r %r %r %r %r)' % (s.sd_bg, s.sd_keep, s.sd_focus, s.sd_dev, s.sd_dev_ev))
    check('sound background: Background Mute (buffer sites in); keep-awake on at -72.2 dBFS (level 8)  [10:00:01]; keep-awake '
          'restarted / not readable 1 time(s); 1 time(s) behind other windows (longest 45.2 s); the game plays on "Speakers (Realtek(R) '
          'Audio)" (Windows\' default when its sound started)  [10:00:01]; 2 device event(s): a new default "Headset (Arctis 7)" '
          '[10:03:00], the game\'s device unplugged "Speakers (Realtek(R) Audio)" [10:03:30]; at the end another default device: a '
          'restart takes it' in r, 'v3.56: the SD356 summary line')
    check('Background Mute -> Play (Options) [10:02:50]' in r, 'v3.56: the Background change in the Sound line')
    check(not [v for v in s.warnings.values() if v[3].startswith('sound: ')], 'v3.56: no SD356 line lands in the warnings')
    s, r = run(V356SD1)
    print(r)
    check(s.sd_bg == ('Mute', 'NOT IN', 'on', 'on') and s.sd_keep == 'FAILED' and s.snd_anom == 1 and
          s.sd_dev_off == ('10:00:01', 'no MMDevice enumerator (hr 80040154): no device watch') and
          [x[1] for x in s.sd_dev_ev] == ['new', 'back'] and dict(s.sd_cfg) == {'Background': 1} and
          s.snd_notin == [('Background', '004095FE')], 'v3.56: sites not stock, no keep-awake, no watch (%r %r %r %r)' % (
              s.sd_bg, s.sd_keep, s.sd_dev_off, s.snd_notin))
    check('keep-awake FAILED (ANOMALY)' in r and 'no device watch: no MMDevice enumerator' in r and 'ini read as the default: Background' in r
          and 'at the end another default' not in r, 'v3.56: the SD356 failure summary')
    s, r = run(V358SD)  # v3.58 SD358: Volume 0 = silent, Mute by the sound session
    print(r)
    check(s.sd_zero == ('silent', 'in', 'in', 'by its set level') and s.sd_zero_n == [120, 4, 1800] and
          s.sd_sess == ('session', 2, 2) and s.sd_mutes['mute'] == 2 and s.sd_mutes['more'] == 1 and s.sd_mutes['unmute'] == 1 and
          s.sd_mutes['sessions'] == 6 and s.sd_mutes['fixed'] == 2 and s.sd_mutes['user'] == 1 and s.sd_sites == [('10:00:01', 'Play')] and
          s.sd_exit == ('10:03:10', 'done') and [x[1] for x in s.sd_focus] == ['away', 'back', 'away'] and not s.snd_anom and
          not s.sd_sess_lost, 'v3.58: the SD358 lines read (%r %r %r %r %r)' % (s.sd_zero, s.sd_zero_n, s.sd_sess, dict(s.sd_mutes), s.sd_sites))
    check('volume 0 silent (all in): 120 2D, 4 3D, 1800 stream volume(s) silenced' in r, 'v3.58: the Volume 0 part of the Sound line')
    check('Mute by the sound session (2 session(s) on 2 device(s)); muted 2 time(s) (6 session(s), 1 re-sweep(s) found more), unmuted 1 '
          'time(s); 2 session(s) left muted by an earlier game unmuted at the start; 1 session(s) muted in Windows by the user (left: the '
          'game is muted in the Volume Mixer); SH4Refined.muted: 1 entr(y/ies) kept for a later start, 2 dropped (30 days); 1 held '
          'session(s) changed by the user in the Volume Mixer (left as set); '
          'buffer sites now Play [10:00:01]; closed behind other windows: sessions unmuted first (done) [10:03:10]' in r,
          'v3.58: the SD358 summary')
    check(not [v for v in s.warnings.values() if v[3].startswith('sound: ')], 'v3.58: no SD358 line lands in the warnings')
    s, r = run(V358SD1)
    print(r)
    check(s.sd_zero == ('off',) and s.sd_sess == ('none', 'none found') and s.sd_keep_hold == 1 and s.sd_stale == [('10:02:01', 3)] and
          s.sd_sites == [('10:04:00', 'Mute')] and len(s.sd_sess_lost) == 1 and s.snd_anom == 1,
          'v3.58: the fallback lines read (%r %r %r %r %r)' % (s.sd_zero, s.sd_sess, s.sd_stale, s.sd_sites, s.sd_sess_lost))
    check("Mute by DirectSound's focus rule (no sound session: none found); 1 session problem(s) (ANOMALY): no sound session of the "
          "game could be muted [10:04:00]; buffer sites now Mute [10:04:00]; 1 time(s) sounds with the global focus played on behind "
          "other windows (most 3); keep-awake stopped behind other windows 1 time(s)" in r and "volume 0 the game's own (off)" in r and
          "SH4Refined.muted could not be written 2 time(s) (a write, the replace): the old one kept, sessions it could not name not "
          "muted" in r,
          'v3.58: the fallback summary')
    check(s.sd_mutes['pending'] == 2 and s.sd_mutes['pending muted'] == 1 and
          'SH4Refined.muted: 2 pending entr(y/ies) at the start (a mute not confirmed; left as they are, 1 muted: unmute in the '
          'Volume Mixer if silent), dropped' in r and not [v for v in s.warnings.values() if v[3].startswith('sound: background: SH4Refined.muted named')],
          'v3.58 SD358-003: the pending line read, in the summary, not a warning (%r)' % dict(s.sd_mutes))
    s, r = run(V356SD)
    check(s.sd_zero is None and s.sd_sess is None and not s.sd_mutes and 'volume 0' not in r and 'Mute by' not in r,
          'v3.58: a v3.56 log has no SD358 part')
    check(s.sd_guard is None and s.sd_gone is None and 'lost-device guard' not in r and s.fw_line() is None and '  faults: fault watch' not in r,
          'v3.59: a v3.56 log has no SD359 part')
    s, r = run(V359SD)  # v3.59 SD359: the lost-device guard
    print(r)
    check(s.sd_guard == ('in', 'in', 'Play2D 00409691 / Play3D 00409BC5 at the first frame (Playable Eileen is loaded: its own guard may take it)') and
          s.sd_guard_first.startswith("Play2D 00409691 / Play3D 00409BC5 Playable Eileen's own guard") and
          s.sd_gone == ('10:05:07', 'failed', 'PlayMusic 0x40A080', '88780096') and s.sd_gone_n == ('10:07:30', 41, 0, 0, 3, 38) and
          s.sd_retry == 1 and [x[1] for x in s.sd_dev_ev] == ['unplugged'] and not s.snd_anom,
          'v3.59: the SD359 lines read (%r %r %r %r)' % (s.sd_guard, s.sd_guard_first, s.sd_gone, s.sd_gone_n))
    check('lost-device guard: music in, streams in, Play2D 00409691 / Play3D 00409BC5 at the first frame' in r and
          "at the first frame: Play2D 00409691 / Play3D 00409BC5 Playable Eileen's own guard (it skips the sound)" in r and
          'THE SOUND DEVICE WENT AWAY: the first stand-in buffer in PlayMusic 0x40A080 (hr 88780096) [10:05:07]; 41 sound(s) made '
          'silent (2D 0, 3D 0, music 3, streams 38) [10:07:30]; 1 failed create(s) made by the second try' in r,
          'v3.59: the SD359 summary')
    check(not [v for v in s.warnings.values() if v[3].startswith('sound: ')] and
          not [v for v in s.faults.values() if v[3].startswith('sound: ')], 'v3.59: no SD359 line lands in the warnings or faults')
    s, r = run(V360SD)  # v3.60 SD360: the Audio Device and the follow
    print(r)
    check(s.sdv_site == ('your Audio Device "Headphones (G522 Gaming Headset)" {12345678-9ABC-4DEF-8123-000000000007}', 'on') and
          s.sdv_start == ('10:00:00', 'NOT OPENED hr 88780078', 'Headphones (G522 Gaming Headset)') and len(s.sdv_list) == 2 and
          s.sdv_list[-1][1] == 3 and len(s.sdf_done) == 3 and s.sdf_done[0][1:5] == ('1 - XZ320QU S3 (AMD High Definition Audio Device)',
          "Windows' default", "the device was gone; Windows' default", 41) and s.sdf_done[0][5:] == (0, 9, 1, 31, 8, 2) and
          s.sdf_done[1][2] == 'your Audio Device' and len(s.sdf_fail) == 1 and s.sdf_fail[0][2:] == ('SetCooperativeLevel', '88780096', 'again') and
          s.sdf_standin == 1 and s.sdf_exit == (3, 1) and s.sdf_mark_absent == 1 and s.sdf_keep_again == 1 and
          s.sdv_picks == [('10:20:00', 'Headphones (G522 Gaming Headset)', 'Default', 'Options')] and
          [x[1] for x in s.sd_dev_ev] == ['not present', 'new'] and s.snd_anom == 1,
          'v3.60: the SD360 lines read (%r %r %r %r %r)' % (s.sdv_site, s.sdv_start, s.sdf_done, s.sdf_fail, s.sd_dev_ev))
    check('Audio Device your Audio Device "Headphones (G522 Gaming Headset)" {12345678-9ABC-4DEF-8123-000000000007}, follow on' in r and
          'the start on "Headphones (G522 Gaming Headset)": NOT OPENED hr 88780078 [10:00:00]' in r and
          '2 device list(s) (the last: 3 device(s) [10:09:00])' in r and
          'FOLLOWED 3 device change(s): "1 - XZ320QU S3 (AMD High Definition Audio Device)" (default) [10:05:06], "Headphones (G522 '
          'Gaming Headset)" (yours) [10:09:02], "1 - XZ320QU S3 (AMD High Definition Audio Device)" (default) [10:20:01]; longest 63 ms; '
          '1 stand-in(s)' in r and '1 failed re-make(s) (the last "1 - XZ320QU S3 (AMD High Definition Audio Device)": SetCooperativeLevel '
          'hr 88780096 [10:05:02])' in r and '1 buffer(s) made silent by a re-make (ANOMALY)' in r and 'at the close 3 followed, 1 failed' in r and
          "1 SH4Refined.muted entry of a device Windows no longer has dropped" in r and 'a restart takes it' not in r and
          '1 Audio Device change(s) (the last "Headphones (G522 Gaming Headset)" -> "Default" [10:20:00])' in r,
          'v3.60: the SD360 summary')
    check(not [v for v in s.warnings.values() if v[3].startswith('sound: ')] and
          not [v for v in s.faults.values() if v[3].startswith('sound: ')], 'v3.60: no SD360 line lands in the warnings or faults')
    s, r = run(V359SD)
    check(s.sdv_site is None and not s.sdf_done and 'Audio Device' not in r and 'FOLLOWED' not in r, 'v3.60: a v3.59 log has no SD360 part')
    s, r = run(V333_END + "10:00:00.011 sound: audio device: off ([Sound] AudioDevice=0): the game's own Windows' default at the start; "
               "no Audio Device row values\n10:00:02.000 sound: follow: DirectSound could not be made on \"Speakers (Realtek(R) Audio)\" "
               "(DirectSoundCreate8, hr 88780078; Windows' default changed): the game's sound stays where it was; given up after 5 "
               "attempts until the next device change\n")
    check(s.sdv_site == ('off ([Sound] AudioDevice=0)', 'off') and 'Audio Device off ([Sound] AudioDevice=0), follow off' in r and
          s.sdf_fail and s.sdf_fail[0][4] == 'given up' and ', GIVEN UP' in r, 'v3.60: AudioDevice=0, a give-up')
    s, r = run(V333_END + "10:00:00.011 sound: lost-device guard: off ([Sound] LostDeviceGuard=0): a sound device that goes away "
               "crashes the game, as the stock game does\n")
    check(s.sd_guard == 'off' and 'lost-device guard off (LostDeviceGuard=0)' in r, 'v3.59: the guard off')
    s, r = run(V359FW)  # v3.59 SD359: the fault watch
    print(r)
    check(s.fw_in == 'in' and len(s.fw) == 3 and s.fw[0][1:] == ('C0000005', 'access violation', 'd3d9.dll', '0002F0A1', 'the game thread',
                                                              'inside Direct3D or the graphics driver', 'warm-up') and
          s.fw[1][3] == 'winmm.dll' and s.fw[1][6] == 'inside SH4 Refined' and s.fw[1][7] == 'shadows composite' and
          s.fw[2][5] == 'thread 4410' and s.fw[2][7] is None and s.fw_stop == ('10:00:05', 'C0000005 at winmm.dll+0001A2B4', 'stopped') and
          s.fw_end == (3, 1, 0, 2, 0, 0, 0, 'd3d9.dll 2, winmm.dll 1', 'stopped'),
          'v3.59: the fault watch lines read (%r %r %r)' % (s.fw, s.fw_stop, s.fw_end))
    check("faults: fault watch in; 3 fault(s) logged (2 inside Direct3D or the graphics driver, 1 inside SH4 Refined); first: C0000005 "
          "access violation at d3d9.dll+0002F0A1, the game thread, Refined's warm-up guard [10:00:05]; Refined's Direct3D work STOPPED "
          "after two faults in a second (the last C0000005 at winmm.dll+0001A2B4) [10:00:05]; at the end 3 seen (Refined 1, the game 0, "
          "Direct3D / driver 2, other 0, none 0; 0 not read): d3d9.dll 2, winmm.dll 1" in r, 'v3.59: the fault watch summary')
    check(not [v for v in s.warnings.values() if v[3].startswith(('fault watch', 'session: fault'))] and
          not [h for h in s.header if h.startswith(('fault watch', 'faults seen'))], 'v3.59: the fault watch lines are not warnings or header')
    s, r = run(V352SND)
    check(s.sd_line() is None and 'sound background:' not in r, 'v3.56: a v3.52 log has no SD356 line')
    s, r = run(V333_END + '10:00:00.010 sound: [Sound] Enabled=0: the game\'s own sound and Sound row (no Refined sound site)\n')
    check(s.snd_in == 'off' and "sound: off ([Sound] Enabled=0: the game's own)" in r, 'v3.52: Enabled=0')
    s, r = run(V333_END)
    check(s.snd_in is None and not s.snd_changes and '\n  sound:' not in r, 'v3.52: no Sound lines, no summary line')
    s, r = run(V351PT)  # v3.51 PT351: the tar portal and the hold
    print(r)
    check(s.fi == ('in', 'scene pass', 'Fade + Portal', '0.80') and s.fi_tar and s.fi_tar[1:] == ('Auto', '1') and s.fi_rooms == 1 and
          s.fi_portals == 3 and s.fi_by == {'game': 1, 'Refined': 2} and s.fi_held == 2 and s.fi_real == 1 and s.fi_never == 1 and
          len(s.fi_letgo) == 2 and s.fi_letgo[0][:6] == ('FFFF0007', "the game's own draw", 2.5, 'held to the end', "the ghost's own", 32) and
          s.fi_letgo[1][3:8] == ('it is gone', "Refined's", 12, 10, 25) and s.fi_starts == {'follower': 3} and
          s.fi_tar_starts == {'game, on a wall': 1, 'Refined, in the air': 1, 'Refined, on a wall': 1} and
          s.fi_tar_drawn == ('10:00:09', "the game's own draw") and s.fi_cost == [1, 0.061, 0.2],
          'v3.51: the tar portal lines read (%r %r %r %r %r)' % (s.fi_tar, dict(s.fi_by), s.fi_letgo, dict(s.fi_tar_starts), s.fi_cost))
    check("fade in: Fade + Portal at the start (0.80 s; portal scene pass); 4 fade(s) in 1 room visit(s) (room load 2, follower 2); 3 "
          "tar / blood portal(s), first drawn [10:00:09] (3D viewport); tar portal: the game's own draw, else Refined's (Auto), held; by "
          "draw: game 1, Refined 2; 2 held; first tar portal drawn [10:00:09] (the game's own draw); portal draw at most 0.061 ms a "
          "frame on average in a room (worst frame 0.200 ms); 2 let go (strands: Refined's 1, the ghost's own 1; moved 51 of 121 u; "
          "early: it is gone 1); tar starts: Refined, in the air 1, Refined, on a wall 1, game, on a wall 1; 1 placeholder(s) turned real; 1 "
          "portal(s) closed with nobody" in r, 'v3.51: the tar portal summary')
    check(s.fi_fault is None and s.fi_gfault is None, 'v3.51: no fault read from a clean log')
    s, r = run(V351PT2)
    print(r)
    check(s.fi_gfault == ('10:01:00', 'C0000005') and s.fi_fault is None and s.fi_tdm_bad == 'Splash' and
          s.fi_notstock == ["00478440 (the bone trail's start)"] and
          "NOT stock: 00478440 (the bone trail's start); unknown ini value: FadeInPortalDraw \"Splash\" -> Auto; FAULT in the game's own "
          "portal draw (code C0000005) [10:01:00]: Refined's draw after" in r and 'off for the session' not in r,
          'v3.51: a fault in the game\'s own draw is not Fade In\'s fault (%r %r %r)' % (s.fi_gfault, s.fi_fault, s.fi_notstock))
    s, r = run(V351PT3)
    print(r)
    check(s.fi_tar and s.fi_tar[1] == 'Vortex' and s.fi_by == {'vortex': 1} and s.fi_held == 0 and s.fi_cost == [0, 0.0, 0.0] and
          "tar portal NOT available (FadeInPortalDraw=Vortex): v3.50's blood vortex; by draw: vortex 1; 0 held" in r and
          'NEVER DRAWN' not in r, 'v3.51: Vortex: v3.50\'s portal, no hold (%r %r)' % (s.fi_tar, dict(s.fi_by)))
    s, r = run(V358FI)  # v3.58 FI358: the bigger, stickier portal
    print(r)
    check(s.fi_big == ('3.0', '9', '16') and s.fi_tar and s.fi_tar[1:] == ('Auto', '1') and s.fi_stick_bad == 'long' and
          len(s.fi_close) == 2 and s.fi_close[0][:5] == ('FFFF0002', 5.4, 10, 10, 3) and s.fi_close[0][5:13] == (282, 418, 337, 1.24, 'its bones', 32, 8, 'its bones') and
          s.fi_close[0][13:17] == (3.0, 3.8, 7, 1) and s.fi_close[1][9:13] == ("its type's box", 0, 16, 'its box') and len(s.fi_letgo) == 2,
          'v3.58: the start line\'s keys and the close lines read (%r %r)' % (s.fi_big, s.fi_close))
    check("; v3.58 portal: strands 3.0 s, pieces up to 9, sticky strands 16; unknown ini value: FadeInStrandSeconds \"long\" -> 3.0; 2 "
          "closed (grids at most 10, 10.0 a portal; portal / body 1.23 .. 1.24 x (1 by bones, 1 by type); strands held 3.0 .. 3.0 s after "
          "it was in, Refined's 24 (16 on its box), 1 stretched loose; closed at 5.4 .. 5.4 s; draw at most 0.300 ms a frame a portal, "
          "worst 0.410)" in r and 'SMALLER than its body' not in r, 'v3.58: the portal summary')
    s, r = run(V351PT)
    check(s.fi_big is None and not s.fi_close and 'v3.58 portal' not in r and ' closed (grids' not in r, 'v3.58: a v3.57 log reads as before')
    check(s.fi59 is None and not s.fi_arrive and 'v3.59' not in r and 'arrival(s)' not in r, 'v3.59: a v3.57 log reads as before')
    s, r = run(V358FI)
    check(s.fi59 is None and not s.fi_arrive and s.fi_big == ('3.0', '9', '16'), 'v3.59: a v3.58 log reads as before')
    s, r = run(V359FI)  # v3.59 FI359: the portal on the floor, the arrivals, Spirit Vision
    print(r)
    check(s.fi59 == ('on the floor', '1') and s.fi_big == ('3.0', '9', '16') and len(s.fi_arrive) == 3 and
          s.fi_arrive[0] == ('02020003', '0B', 6, 47, 100, 119, 180, 61, '2', 1, 3, 1.25) and
          s.fi_arrive[1][2:7] == (12, 0, 60, None, None) and s.fi_arrive[2][2] is None and s.fi_waitcap == 1 and
          s.fi_spirit == {'wall portal', 'tar portal'}, 'v3.59: the arrive lines read (%r %r)' % (s.fi59, s.fi_arrive))
    check("; v3.59: on the floor, Spirit Vision spirit tar; 3 arrival(s): 2 on the floor (foot 6 .. 12 u above it, raised up to 47 u, "
          "1 under a low ceiling), 1 with no floor found; victims came out 119 .. 119 u above the floor (own height 180 .. 180 u), 1 "
          "lifted (up to 61 u); as seen: AI 1 step 0 anim 3 x1, AI 1 step 2 anim 3 x1, AI 2 step 1 anim 3 x1; 1 kept unseen while out "
          "of a wall by itself (1.25 .. 1.25 s); 1 at the wait's cap; Spirit Vision drew: tar portal, wall portal" in r and
          'UNDER THE FLOOR' not in r, 'v3.59: the floor summary')
    s, r = run(V359FI)  # v3.60 FI360: a v3.59 log reads as before (no v3.60 part)
    check(s.fi60 is None and not s.fi_legs and s.fi_texgone == 0 and 'v3.60' not in r and 'legs settled' not in r,
          'v3.60: a v3.59 log reads as before')
    s, r = run(V360FI.replace(FI_INSTALL360 % FI_TAR_OK, FI_INSTALL361 % FI_TAR_OK))  # v3.61 GX361: the filled gate
    check(s.fi61 == 'filled' and s.fi60 == ('gate', 0.6) and '; v3.61: the gate a filled dark disc' in r,
          'v3.61 GX361: the filled gate read (%r)' % (s.fi61,))
    s, r = run(V360FI.replace(FI_INSTALL360 % FI_TAR_OK, FI_INSTALL361B % FI_TAR_OK))
    check(s.fi61 == 'open' and "; v3.61: the gate v3.60's open gate (FadeInSpiritLook 2)" in r, 'v3.61 GX361: look 2 read (%r)' % (s.fi61,))
    s, r = run(V333_END + "10:00:00.400 screen effects: Spirit Vision hauntings' hearts: filled (dark red / black matter, mottled, "
               "a beating glow, no rim ring) ([ScreenEffects] SpiritHeartFill 1)\n")  # v3.61 GX361: the hearts line
    check(s.gx_heart == ('filled', 1) and "  Spirit Vision hauntings' hearts (v3.61): filled dark red / black (SpiritHeartFill 1)" in r,
          'v3.61 GX361: the hearts line read (%r)' % (s.gx_heart,))
    s, r = run(V333_END + "10:00:00.400 screen effects: Spirit Vision hauntings' hearts: v3.60's (a black disc, a crimson rim "
               "ring) ([ScreenEffects] SpiritHeartFill 0)\n")
    check(s.gx_heart == ("v3.60's", 0) and "black disc and rim ring (SpiritHeartFill 0)" in r, 'v3.61 GX361: SpiritHeartFill 0 read')
    s, r = run(V333_END)
    check(s.gx_heart is None and "hauntings' hearts" not in r, 'v3.61 GX361: an older log has no hearts line')
    s, r = run(V333_END + HL362_LINES)  # v3.62 HL362: the holy light's start, room and heat lines
    hl = [x for x in r.splitlines() if x.startswith('  holy light (v3.62): ')]
    check(s.hl_start == ("v3.62's", 1, 1) and len(s.hl_rooms) == 2 and s.hl_rooms[0] == ('2:4', 'full', 1106, False, 2, 1520, 2, 0, 0,
          63, 2626, 4000, 0) and s.hl_rooms[1][1] == 'low' and s.hl_rooms[1][3] and s.hl_heat == ('10:02:00', 1, 31) and
          s.hl_nodepth == 1, 'v3.62 HL362: the holy lines read (%r %r %r %r)' % (s.hl_start, s.hl_rooms, s.hl_heat, s.hl_nodepth))
    check(len(hl) == 1 and "HolyLook 1 (v3.62's), HolyHeat 1; Spirit Vision: 2 room visit(s) (the ward in 2, Room 302 floor seal "
          "only in 1; candles at most 2, 1 of them below full detail); at most 2626 of 4000 triangles, 0 over the budget; Thermal "
          "Vision: candles hot from 10:02:00 (1 flame(s), 31 triangle(s)); Thermal Vision: candle heat held back without the "
          "scene's depth" in hl[0], 'v3.62 HL362: the holy summary (%r)' % (hl,))
    s, r = run(V333_END + "10:00:00.500 screen effects: Spirit Vision holy light: v3.61's (a gold "
               "glow, halos, a thin ring and orbs) ([ScreenEffects] HolyLook 0); Thermal Vision: no candle heat ([ScreenEffects] "
               "HolyHeat 0)\n")
    check(s.hl_start == ("v3.61's", 0, 0) and "HolyLook 0 (v3.61's), HolyHeat 0" in r, 'v3.62 HL362: HolyLook 0 / HolyHeat 0 read')
    s, r = run(V333_END)
    check(s.hl_start is None and not s.hl_rooms and 'holy light (v3.62)' not in r, 'v3.62 HL362: an older log has no holy line')
    s, r = run(V360FI)  # v3.60 FI360: the gate, the legs, the textures gone
    check(s.fi61 is None and '; v3.61: the gate' not in r, 'v3.61 GX361: a v3.60 log has no v3.61 gate part')
    print(r)
    check(s.fi59 == ('on the floor', '1') and s.fi60 == ('gate', 0.6) and
          s.fi_legs == [('02020001', '0B', 5, 36, 66), ('1E001C09', '0B', 2, 36, 0)] and s.fi_texgone == 2 and
          s.fi_spirit == {'tar portal'} and len(s.fi_arrive) == 1, 'v3.60: the legs lines read (%r %r %r)' % (s.fi60, s.fi_legs,
                                                                                                         s.fi_texgone))
    check("; v3.60: Spirit Vision gate, legs settle 0.6 s; 2 arrival(s)' legs settled (motion cleared in 7 of 72 tick(s), 1 moved "
          "with the lift, up to 66 u); the game's portal textures gone for 2 frame(s) (a load): not drawn there" in r,
          'v3.60: the legs summary')
    s, r = run(V352FX)  # v3.52 FX352
    print(r)
    dof = [x for x in r.splitlines() if x.startswith('  depth of field: ')]
    pp = [x for x in r.splitlines() if x.startswith('  post effects: ')]
    check(s.dof_close == 7733 and s.dof_close_rooms == ['2:1'] and len(dof) == 1 and
          'the player close to the camera: drawn in 7733 frame(s), first in 1 room(s)' in dof[0] and 'nearer than 150' not in dof[0],
          'v3.52 FX352: the close camera reads (%r %r %r)' % (s.dof_close, s.dof_close_rooms, dof))
    check(s.dof['drawn'] == 18560 and s.dof['asked'] == 18568 and s.dof_why == {"the room's depth probe is pending": 8},
          'v3.52 FX352: the room line with the close count still reads (%r %r)' % (dict(s.dof), dict(s.dof_why)))
    check(s.pp_mig == ('Very High', 'High', True) and s.pp == ('hooked', 'High', 'Off', 'On') and s.pp_set == [('10:01:30', 'Bloom', 'Ultra')],
          'v3.52 FX352: the Bloom migration and the five levels read (%r %r %r)' % (s.pp_mig, s.pp, s.pp_set))
    check(s.pp_lens_rooms == [('2:1', 40, 60, 100), ('2:2', 15, 15, 70)] and len(pp) == 1 and
          'lens shown 55 of 75 s in 2 room line(s), at most 100 % strength' in pp[0] and
          "the ini's v3.51 Bloom=Very High read as High (rewritten)" in pp[0],
          'v3.52 FX352: the lens room lines and the summary (%r %r)' % (s.pp_lens_rooms, pp))
    s, r = run(V352FXN)
    pp = [x for x in r.splitlines() if x.startswith('  post effects: ')]
    check(s.pp_mig == ('High', 'Medium', False) and len(pp) == 1 and "Bloom=High read as Medium (NOT rewritten)" in pp[0] and
          'lens shown' not in pp[0], 'v3.52 FX352: a migration that could not be written (%r %r)' % (s.pp_mig, pp))
    s, r = run(V347D)
    check(s.dof_close == 0 and not s.dof_close_rooms and 'close to the camera' not in r and s.pp_mig is None and not s.pp_lens_rooms,
          'v3.52 FX352: an older log: no close camera, no migration, no lens rooms')
    s, r = run(V353OL)  # v3.53 OL2: the Options look
    print(r)
    ol = [x for x in r.splitlines() if x.startswith('  options look: ')]
    check(s.ol_set == 'in' and list(s.ol_pages) == [0, 7, 11] and s.ol_pages[7][1:3] == [640, 612] and s.ol_pages[7][4] == 2 and
          s.ol_inert == {'Noise Strength': 2} and s.ol_over == 1, 'v3.53 OL2: the Options look lines read (%r %r %r)' % (
              s.ol_set, s.ol_pages, dict(s.ol_inert)))
    check(len(ol) == 1 and 'options look: in; menu glyphs on 3 page(s): the busiest page 11 (Gameplay > Special) about 820, measured '
          '800 of the 800 [10:01:40], the most measured 800 (0 Option 1 (Video&Sound) 420, 7 Others > Screen Effects 640, 11 Gameplay > '
          'Special 820); keys on grey rows ignored: Noise Strength 2; 1 page(s) OVER the 800 glyphs (ANOMALY)' in ol[0],
          'v3.53 OL2: the Options look summary line (%r)' % ol)
    check(not [v for v in s.warnings.values() if v[3].startswith('options')], 'v3.53 OL2: no Options look line lands in the warnings')
    s, r = run(V333_END + '10:00:00.020 options look: off ([Options] Look=0): no page strip, folder triangles, Parent > Page titles or new grey rows' + chr(10))
    check(s.ol_set == 'off' and 'options look: off ([Options] Look=0)' in r and 'menu glyphs' not in r, 'v3.53 OL2: Look=0')
    s, r = run(V333_END)
    check(s.ol_set is None and not s.ol_pages and 'options look:' not in r, 'v3.53 OL2: no Options look lines, no summary line')
    # v3.54 OL34: the Options layout lines
    s, r = run(V333_END + V354LY)
    ly = [x for x in r.splitlines() if x.startswith('  options layout: ')]
    check(s.ly_in and s.ly_in[1:8] == ('Display, Controls, Interface, Sound, Effects, Gameplay', 19, 112, 15, 1, 75, 128) and
          not s.ly_in[8] and s.ly_miss == [(0, 'Display', 'Monitor', 'not built this session')] and len(s.ly_open) == 2,
          'v3.54 OL34: the Options layout lines read (%r %r %r)' % (s.ly_in, s.ly_miss, s.ly_open))
    check(len(ly) == 1 and 'options layout: the cycle Display, Controls, Interface, Sound, Effects, Gameplay; 19 pages, 112 rows '
          'placed (15 folder rows), 1 left out; 75 of 128 texts [10:00:00]; left out: Monitor on 0 Display (not built '
          'this session); Options opened 2 time(s), the last [10:05:00]: 3 pages (0 Display 10, 1 Controls 10, '
          '21 Camera > Steering 7 (from 11 row 7))' in ly[0], 'v3.54 OL34: the Options layout summary line (%r)' % ly)
    check(not [v for v in s.warnings.values() if v[3].startswith('options layout')], 'v3.54 OL34: no layout line lands in the warnings')
    check(s.ly_moves is None and 'stock moves' not in ly[0], 'v3.55 OL56: a v3.54 line has no layout mode')
    # v3.55 OL56: R5's lines
    s, r = run(V333_END + V355LY)
    ly = [x for x in r.splitlines() if x.startswith('  options layout: ')]
    check(s.ly_moves == 'on' and s.ly_vb == 'in' and s.ly_in and s.ly_in[1:8] == ('Display, Controls, Interface, Sound, Effects, Gameplay', 19,
          112, 16, 0, 80, 192), 'v3.55 OL56: the R5 install line read (%r %r %r)' % (s.ly_moves, s.ly_vb, s.ly_in))
    check(len(ly) == 1 and ly[0].startswith('  options layout: stock moves on; the cycle Display') and
          '; volume bars by record (0x525672)' in ly[0] and
          '7 Interface > Pause Menu 8 (from 2 row 8)' in ly[0], 'v3.55 OL56: the summary names the layout and the bars (%r)' % ly)
    check(not [v for v in s.warnings.values() if v[3].startswith('options layout')], 'v3.55 OL56: no layout line lands in the warnings')
    s, r = run(V333_END + V355LY_OFF)
    ly = [x for x in r.splitlines() if x.startswith('  options layout: ')]
    check(s.ly_moves == 'off' and s.ly_moves_why == "[Options] StockMoves=0: v3.54's places" and s.ly_in[5] == 0 and s.ly_in[6] == 75 and
          len(ly) == 1 and "stock moves off ([Options] StockMoves=0: v3.54's places); the cycle" in ly[0] and 'volume bars' not in ly[0],
          'v3.55 OL56: StockMoves=0 (%r %r)' % (s.ly_moves_why, ly))
    s, r = run(V333_END + V355LY_BYTES)
    ly = [x for x in r.splitlines() if x.startswith('  options layout: ')]
    check(s.ly_vb == 'bytes E9 11 22 33 44 90' and len(ly) == 1 and
          'volume bars by label: 0x525672 is E9 11 22 33 44 90 (another mod?)' in ly[0], 'v3.55 OL56: the site differs (%r %r)' % (s.ly_vb, ly))
    s, r = run(V333_END + V355LY_FAIL)
    ly = [x for x in r.splitlines() if x.startswith('  options layout: ')]
    check(s.ly_vb == 'failed' and len(ly) == 1 and 'volume bars by label: writing 0x525672 FAILED' in ly[0],
          'v3.55 OL56: a failed write (%r %r)' % (s.ly_vb, ly))
    s, r = run(V333_END + '10:00:00.030 options layout: no Options pages (see above): the game\'s own three pages' + chr(10))
    check(s.ly_off and 'options layout: off' in r, 'v3.54 OL34: no Options pages')
    s, r = run(V333_END)
    check(s.ly_in is None and not s.ly_open and 'options layout:' not in r, 'v3.54 OL34: no layout lines, no summary line')
    # v3.56 FR356: the rate guard and the final room's sites
    s, r = run(V356FR)
    fr = [x for x in r.splitlines() if x.startswith('  rate guard: ')]
    check(s.frg == ('on', 180, '10:00:00') and s.t60f == (3, 3), 'v3.56 FR356: the start line and the final-room sites read (%r %r)' % (s.frg, s.t60f))
    check(len(s.frg_downs) == 2 and s.frg_downs[0][1:3] == (180, 120) and s.frg_downs[0][8] == 3 and not s.frg_downs[0][9] and
          s.frg_downs[1][9] and s.frg_downs[1][6:8] == ('2', '5'), 'v3.56 FR356: both steps down read, the second locked (%r)' % (s.frg_downs,))
    check(len(s.frg_ups) == 1 and s.frg_ups[0][1:] == (120, 180, '2', '05') and len(s.frg_retry) == 1 and s.frg_retry[0][1:] == (10, 120, 180),
          'v3.56 FR356: the retry and the step back up (%r %r)' % (s.frg_ups, s.frg_retry))
    check(s.frg_miss == [4, 1] and s.frg_worst[0] == 1.33 and s.frg_worst[1] == 180, 'v3.56 FR356: missed windows 4 counted, 1 held (%r %r)' % (s.frg_miss, s.frg_worst))
    check(s.frg_resets == [('10:20:00', 120, 120)], 'v3.56 FR356: the row reset read (%r)' % (s.frg_resets,))
    check(len(fr) == 1 and 'on at the start (top 180)' in fr[0] and '2 step(s) down: 180 -> 120 (7.40 ms against 5.56, 1.33 x, stage 2 room 4, budget level 3)' in fr[0] and
          ', locked)' in fr[0] and '1 step(s) back up: 120 -> 180 at 2:05' in fr[0] and '4 counted, 1 held' in fr[0] and
          'the Frame Rate row chose 120' in fr[0] and 'final-room sites 3/3' in fr[0], 'v3.56 FR356: the summary line (%r)' % fr)
    check(not [v for v in s.warnings.values() if 'rate guard' in v[3] or 'final-room' in v[3]], 'v3.56 FR356: no guard line among the warnings')
    s, r = run(V356FR_OFF)
    fr = [x for x in r.splitlines() if x.startswith('  rate guard: ')]
    check(s.frg[0] == 'off' and s.t60f == ('NOT', '004E4CCE') and len(fr) == 1 and 'off at the start' in fr[0] and 'no step down' in fr[0] and
          'final-room sites NOT in (004E4CCE)' in fr[0], 'v3.56 FR356: guard off, a site not stock (%r)' % fr)
    check([v for v in s.warnings.values() if 'final-room sites is used' in v[3]], 'v3.56 FR356: the site not stock is also a warning')
    # v3.59 FR359: cut-scenes and Room 302's views at the gameplay rate
    s, r = run(V359FR)
    cr = [x for x in r.splitlines() if x.startswith('  cut-scene rate: ')]
    check(s.cr == ('fast', 'fast', 'fast', 48, 6) and s.cr_starts == {'cut-scene': 2, 'Room 302 window view': 1} and len(s.cr_ends) == 3 and
          s.cr_ends[2][1:] == ('cut-scene', 120, 50.0, 4, 0, -240) and s.cr_cuts == [1, 1],
          'v3.59 FR359: the lines read (%r %r %r %r)' % (s.cr, s.cr_starts, s.cr_ends, s.cr_cuts))
    check(len(cr) == 1 and 'cut-scenes fast, window view fast, peephole / hole views fast (window view sites 48, caves 6)' in cr[0] and
          'Room 302 window view 1, cut-scene 2' in cr[0] and '3 ended, 5 camera cut(s) and 1 actor jump(s) held' in cr[0] and
          'at most -240 ms from real time (cut-scene at 120, 50.0 s)' in cr[0] and 'CHECK: 1 stretch(es) over 100 ms' in cr[0] and
          '[v] 1 camera cut / 1 actor line(s)' in cr[0], 'v3.59 FR359: the summary line (%r)' % cr)
    check(not [v for v in s.warnings.values() if 'frame rate' in v[3]], 'v3.59 FR359: none of them a warning')
    s, r = run(V359FR_OFF)
    cr = [x for x in r.splitlines() if x.startswith('  cut-scene rate: ')]
    check(s.cr == 'off' and len(cr) == 1 and 'at 30 (CutsceneRate=0, ViewRate=0)' in cr[0], 'v3.59 FR359: off (%r)' % cr)
    check([v for v in s.warnings.values() if '005609FB is not stock' in v[3]], 'v3.59 FR359: a site not stock is a warning')
    s, r = run(V333_END)
    check(s.cr is None and 'cut-scene rate:' not in r, 'v3.59 FR359: no lines, no summary line')
    s, r = run(V356FR_FM1)
    check(s.frg[0] == 'not used' and 'rate guard: not used at the start' in r, 'v3.56 FR356: FrameMode 1')
    # v3.58 GX358: the quick rules, the quick window, Shadows On / Off
    s, r = run(V358GX)
    fr = [x for x in r.splitlines() if x.startswith('  rate guard: ')]
    bq = [x for x in r.splitlines() if x.startswith('  effect budget quick rules: ')]
    sh = [x for x in r.splitlines() if x.startswith('  shadows: ')]
    check(s.frg == ('on', 180, '10:00:00') and len(s.frg_downs) == 1 and s.frg_downs[0][1:3] == (180, 120) and s.frg_downs[0][10] and
          s.frg_downs[0][6:9] == ('5', 'B', 9) and len(fr) == 1 and 'the quick 1 s window' in fr[0],
          'v3.58 GX358: the quick window step read (%r %r)' % (s.frg_downs, fr))
    check(s.bq == 'on' and len(s.bq_pre) == 1 and s.bq_pre[0][1:4] == (0, 11, 180) and s.bq_pre[0][4] == 'Echo Doubles, Death Presence' and
          s.bq_refill == [1, 1] and s.bq_quick == 1 and s.bq_rooms == [('2:01', 1, 0)], 'v3.58 GX358: the quick rules read (%r %r %r %r)' % (
              s.bq_pre, s.bq_refill, s.bq_quick, s.bq_rooms))
    check(len(bq) == 1 and 'on; 1 start step(s)' in bq[0] and '0 -> 11 at 180 fps (Echo Doubles, Death Presence)' in bq[0] and
          '1 level(s) back, 1 take-back(s); 1 quick step(s)' in bq[0], 'v3.58 GX358: the quick rules line (%r)' % bq)
    check(s.budget_steps[0] == 3 and s.budget_steps[1] == 1, 'v3.58 GX358: the start step, the take-back and the quick step count as steps down (%r)' % (s.budget_steps,))
    check([x[1] for x in s.sh_sw] == ['On', 'Off', 'On'] and s.sh_sw[1][2] == '5:0B none' and s.sh_off_rooms == {'4:05': 600} and s.sh_pv_off == 1,
          'v3.58 GX358: Shadows On / Off, the kept room, the preview (%r %r %r)' % (s.sh_sw, s.sh_off_rooms, s.sh_pv_off))
    check(len(sh) == 1 and 'Shadows (Realtime Shadow): 3 line(s), On at the end, Off 1 time(s) (5:0B none' in sh[0] and
          "drawn with Shadows Off (the game's own Off list): 4:05 600" in sh[0] and "preview showed the game's Off 1 time(s)" in sh[0],
          'v3.58 GX358: the shadows line (%r)' % sh)
    check(not [v for v in s.warnings.values() if 'Shadows Off' in v[3] or 'quick' in v[3]], 'v3.58 GX358: none of them a warning')
    s, r = run(V333_END)
    check(s.frg is None and s.t60f is None and 'rate guard:' not in r, 'v3.56 FR356: no guard lines, no summary line')
    s, r = run(V333_END + V356PV)  # v3.56 PV356
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv_set and s.pv_set[1:] == ('scene', '1') and s.pv['kept'] == 2 and s.pv['heat'] == 2 and s.pv['spirit'] == 1 and
          s.pv['made'] == 1 and s.pv['kept_t'] == 1 and s.pv_max == [3, 1, 3, 1.84] and s.pv['notkept'] == 1 and s.pv['fail'] == 1 and
          s.pv['laid'] == 1 and s.pv_anom == 1, 'v3.56 PV356: the preview lines read (%r %r %r %r)' % (s.pv_set, s.pv, s.pv_max, s.pv_anom))
    check(s.pv_page[('Thermal', "a pause + its heat layer")] == 1 and s.pv_page[('Spirit Vision', "a pause + its spirit layer")] == 1 and
          s.pv_page[('Thermal', "the scene + the scene's heat")] == 1 and s.pv_page[('CRT', 'the scene')] == 1,
          'v3.56 PV356: the page lines by filter and backdrop (%r)' % s.pv_page)
    check(len(pv) == 1 and "with no paused game SH4 Refined's scene; the pause layers on at the start" in pv[0] and
          '2 pause(s) kept layers (heat in 2, at most 3 bodies; spirit in 1, at most 1 ghost(s), 3 soul fire(s); targets made 1, kept 1; '
          'the slowest 1.84 ms), 1 not: the pause picture is not on the GPU this time x1' in pv[0] and
          'Thermal over a pause + its heat layer x1' in pv[0] and '1 failure(s)' in pv[0] and '1 ANOMALY line(s)' in pv[0],
          'v3.56 PV356: the summary line (%r)' % pv)
    check(not [v for v in s.warnings.values() if v[3].startswith(('screen effects: the pause', "screen effects: the Effects page"))],
          'v3.56 PV356: no preview line lands in the warnings')
    s, r = run(V333_END)
    check(s.pv_set is None and 'effects preview:' not in r, 'v3.56 PV356: no preview lines, no summary line')
    s, r = run(V333_END + V358PV)  # v3.58 PV358
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv358 and s.pv358[1:] == ('Live', 'present', '1', 'High') and s.pv_off == 1 and s.pv_fsfail == 1 and
          s.pv_stockbad['missing'] == 1 and len(s.pv_mig) == 2, 'v3.58 PV358: the install line, the Off opening, the failed copy, '
          'the missing stock picture and both migrations read (%r %r %r %r %r)' % (s.pv358, s.pv_off, s.pv_fsfail, s.pv_stockbad, s.pv_mig))
    check(s.pv_page[('Thermal', 'the stock picture')] == 1 and s.pv_page[('CRT', 'the stock picture at Low')] == 1 and
          s.pv_page[('Thermal', 'a pause + its heat layer at Medium')] == 1 and s.pv_page[('(off)', 'Preview Off')] == 1,
          'v3.58 PV358: the page lines by backdrop and strength (%r)' % s.pv_page)
    check(len(pv) == 1 and 'effects preview: Preview Live (the stock picture present), Filter Strength High; the pause layers on' in pv[0] and
          "migrated: PreviewScene=Scene -> Preview=Live, FilterStrength=Medium (v3.15's) -> High" in pv[0] and
          'the stock picture missing x1' in pv[0] and '1 plain cop(y/ies) failed' in pv[0], 'v3.58 PV358: the summary line (%r)' % pv)
    check(not [v for v in s.warnings.values() if v[3].startswith(('screen effects: the Effects page', 'screen effects: [ScreenEffects] Preview',
                                                                   'screen effects: Filter Strength'))],
          'v3.58 PV358: no preview line lands in the warnings')
    s, r = run(V333_END + V386PV)  # v3.86 PV
    check(s.pv_stocklay == 'layer files, the depth included' and s.pv_lay[('depth', 'used')] == 1 and s.pv_lay[('depth', 'no file')] == 1 and
          s.pv_lay[('depth', "not this picture's (another F7 shot)")] == 1 and
          s.pv_page[('plain (Environment: the filter Thermal left out)', 'the stock picture')] == 1,
          'v3.86 PV: the start line, the depth layer lines and the plain Environment page line (%r %r %r)' % (s.pv_stocklay, s.pv_lay, s.pv_page))
    s, r = run(V333_END + V359PV)  # v3.59 PV359
    pv = [x for x in r.splitlines() if x.startswith('  effects preview: ')]
    check(s.pv_stocklay == 'heat and spirit layer files' and s.pv_f7['both'] == 1 and s.pv_f7['heat'] == 1 and s.pv_f7['none'] == 1 and
          s.pv_f7['late'] == 1 and s.pv_f7why['[ScreenEffects] PreviewLayers=0'] == 2 and s.pv_f7why['not a frame of play'] == 1,
          'v3.59 PV359: the start line\'s layer files and the F7 lines read (%r %r %r)' % (s.pv_stocklay, s.pv_f7, s.pv_f7why))
    check(s.pv_lay[('heat', 'used')] == 1 and s.pv_lay[('spirit', "not this picture's (another F7 shot)")] == 1 and
          s.pv_shstock['Stock: the stock picture (SH4Refined_preview_stock.dds)'] == 1 and
          s.pv_shstock['Live: the stock picture (SH4Refined_preview_stock.dds)'] == 1 and s.pv_page[('Thermal', 'the stock picture + its heat file')] == 1 and
          s.pv_page[('Spirit Vision', 'the stock picture')] == 1 and s.pv_anom == 1,
          'v3.59 PV359: the picture layers, the page lines, the Shadows page still picture, the anomaly (%r %r %r %r)' % (
              s.pv_lay, s.pv_shstock, s.pv_page, s.pv_anom))
    check(len(pv) == 1 and '(heat and spirit layer files)' in pv[0] and
          'F7: 3 picture(s) (layers: both 1, heat only 1, spirit only 0, none 1) [not saved: [ScreenEffects] PreviewLayers=0 x2, '
          'not a frame of play x1], 1 press(es) dropped (left play)' in pv[0] and 'picture layers: ' in pv[0] and
          "spirit not this picture's (another F7 shot) x1" in pv[0] and 'Shadows page, a still picture alone: Stock: the stock picture (SH4Refined_preview_stock.dds) x1, Live: ' in pv[0] and
          'Thermal over the stock picture + its heat file x1' in pv[0], 'v3.59 PV359: the summary line (%r)' % pv)
    check(not [v for v in s.warnings.values() if v[3].startswith(('screen effects: F7', "screen effects: the picture's",
                                                                   "screen effects: the Shadows page"))],
          'v3.59 PV359: no preview line lands in the warnings')
    # v3.56 MN356: the value lines, the folder click and the Extra Menu's text
    s, r = run(V333_END + V356MN)
    mn = [x for x in r.splitlines() if x.startswith('  options menu (v3.56): ')]
    check(s.mn_vl == (90, 277, 277, False) and s.mn_vl_ans == [('10:00:06', 'items', 'Supply Drops', 'Off: kills leave nothing, as the game.')]
          and s.mn_vl_miss == [('camera', 'Field of View', 3, '65')] and s.mn_fc == ('row', 1, '') and
          [a[1:4] for a in s.mn_fc_open] == [(1, 'Controls', 4)] and s.mn_fc_refuse == [('10:00:09', 5, -1, 'a page slide is under way')]
          and s.mn_em_text == ('once', 0), 'v3.56 MN356: the lines read (%r %r %r %r %r %r %r)' % (
              s.mn_vl, s.mn_vl_ans, s.mn_vl_miss, s.mn_fc, s.mn_fc_open, s.mn_fc_refuse, s.mn_em_text))
    check(len(mn) == 1 and 'value lines in 90 row(s) (277 lines of the plan\'s 277)' in mn[0] and
          'Supply Drops: "Off: kills leave nothing, as the game."' in mn[0] and 'Field of View 65' in mn[0] and
          '1 click(s) opened a row (1 moved the cursor there), the last Controls row 4 [10:00:08]; 1 click(s) not taken '
          '(a page slide is under way [10:00:09])' in mn[0] and 'Extra Menu text drawn once (StockShadow=0)' in mn[0],
          'v3.56 MN356: the summary line (%r)' % mn)
    check(not [v for v in s.warnings.values() if v[3].startswith(('options', 'extra menu'))], 'v3.56 MN356: no line lands in the warnings')
    s, r = run(V333_END + V356MN_OFF)
    mn = [x for x in r.splitlines() if x.startswith('  options menu (v3.56): ')]
    check(s.mn_fc == ('v3.55', 0, "no Menus43 mouse hooks: on the cursor row's value column only") and s.mn_em_text == ('stock', 1)
          and len(mn) == 1 and 'value lines: no build line' in mn[0] and 'as v3.55 (Enter) (FolderClick=0;' in mn[0] and
          'with the stock second shadow (StockShadow=1)' in mn[0], 'v3.56 MN356: the switches off (%r %r)' % (s.mn_fc, mn))
    s, r = run(V333_END)
    check(s.mn_vl is None and not s.mn_fc_open and 'options menu (v3.56)' not in r, 'v3.56 MN356: none of its lines, no summary line')
    # v3.58 GT358: the clean fade's draw path
    s, r = run(V358GT)
    gt = [x for x in r.splitlines() if x.startswith('  ghost teleport: ')]
    check(s.gt == ('in', 'On') and s.gt_fdraw == 'Clean' and s.gt_fnotin is None and s.gt_fades == [3, 0] and
          s.gt_fpath == {'None': [1, 180, 179, 0, 0, 0, 0, 0, 90], 'Thermal': [1, 180, 178, 0, 0, 0, 178, 0, 90],
                         'Spirit Vision': [1, 172, 170, 6, 2, 1, 0, 176, 88]},
          'v3.58 GT358: the fade lines read by filter (%r %r %r)' % (s.gt, s.gt_fdraw, s.gt_fpath))
    check(len(gt) == 1 and "Richard's fade 3 time(s), drawn each time; the fade's draw Clean: late 532 frame(s) (527 with the depth "
          "pre-pass), in place 8 (shader 4 6), 1 frame(s) MISSED after the actor models; by filter None x1, Spirit Vision x1, soul faded "
          "176, Thermal x1, heat faded 178, her shadow hidden 268 frame(s)" in gt[0], 'v3.58 GT358: the summary part (%r)' % gt)
    check(not [v for v in s.warnings.values() if 'ghost teleport' in v[3]], 'v3.58 GT358: no fade line lands in the warnings')
    s, r = run(V358GT_NOTIN)
    gt = [x for x in r.splitlines() if x.startswith('  ghost teleport: ')]
    check(s.gt == ('in', 'On') and s.gt_fdraw == 'One pass' and s.gt_fnotin == "004EF900 is not the game's code (another mod?)" and
          len(gt) == 1 and "the fade's draw One pass (Clean NOT in: 004EF900 is not the game's code (another mod?)): late 0 frame(s) (0 "
          "with the depth pre-pass), in place 180 (shader 4 0), none missed; by filter None x1, her shadow hidden 90 frame(s)" in gt[0],
          'v3.58 GT358: one pass, Clean not in (%r %r)' % (s.gt_fnotin, gt))
    s, r = run(V352G)
    check(s.gt_fdraw is None and not s.gt_fpath and "the fade's draw" not in r, 'v3.58 GT358: a v3.52 log reads as before (no draw part)')
    # v3.59 GT359: across heights
    check(s.gt_lv == [] and s.gt_room_lv == [0, 0] and not s.gt_lv_flat and 'across heights' not in r,
          'v3.59 GT359: a v3.52 log reads as before (no level part)')
    s, r = run(V359GT)
    gt = [x for x in r.splitlines() if x.startswith('  ghost teleport: ')]
    check(s.gt == ('in', 'On') and s.gt_warps['up a level'] == 1 and s.gt_warps['down a level'] == 1 and s.gt_warps['ahead'] == 1 and
          s.gt_lv == [('up', 1680, 212), ('down', 1280, 98)] and s.gt_lv_flat == {'5:3': 'up'} and s.gt_room_lv == [1, 1] and
          s.gt_rooms == [('11:1', 0, 0, 0, 0, 0, 2), ('5:3', 1, 0, 0, 1, 0, 1)] and s.gt_maps[0][:2] == ('11:1', 9120) and
          s.gt_map_open == 0, 'v3.59 GT359: the level lines read (%r %r %r %r)' % (s.gt_lv, s.gt_lv_flat, s.gt_room_lv, s.gt_rooms))
    check(len(gt) == 1 and '; across heights: 1 up (at most 1680 u), 1 down (at most 1280 u); no landing on another level proven in '
          'room(s) 5:3 (up) (the flat warp)' in gt[0] and '; 1 up a level, 1 down a level (room lines)' in gt[0] and
          'down a level x1' in gt[0] and 'up a level x1' in gt[0], 'v3.59 GT359: the summary part (%r)' % gt)
    check(not [v for v in s.warnings.values() if 'ghost teleport' in v[3]], 'v3.59 GT359: no level line lands in the warnings')
    # v3.60 GT360: onto the stairs
    s, r = run(V360GT)
    gt = [x for x in r.splitlines() if x.startswith('  ghost teleport: ')]
    check(s.gt == ('in', 'On') and s.gt_warps['onto the stairs'] == 2 and s.gt_warps['through'] == 1 and
          s.gt_st == [('up', 320, 780), ('down', 240, 600)] and s.gt_st_flat == {'5:5': 12} and s.gt_room_st == 2 and
          s.gt_rooms == [('5:6', 1, 1, 0, 0, 0, 3), ('5:5', 0, 0, 0, 0, 1, 1)] and s.gt_map_open == 0 and s.gt_room_lv == [0, 0] and
          s.gt_chord['taken back'] == 1, 'v3.60 GT360: the stairs lines read (%r %r %r %r)' % (s.gt_st, s.gt_st_flat, s.gt_room_st,
                                                                                               s.gt_rooms))
    check(len(gt) == 1 and '; onto the stairs: 1 up (at most 320 u), 1 down (at most 240 u); no step proven in room(s) 5:5 (12 '
          'walked)' in gt[0] and '; 2 onto the stairs (room lines)' in gt[0] and 'onto the stairs x2' in gt[0],
          'v3.60 GT360: the summary part (%r)' % gt)
    check(not [v for v in s.warnings.values() if 'ghost teleport' in v[3]], 'v3.60 GT360: no stairs line lands in the warnings')
    s, r = run(V359GT)
    check(s.gt_st == [] and s.gt_room_st == 0 and not s.gt_st_flat and 'onto the stairs' not in r and s.gt_room_lv == [1, 1],
          'v3.60 GT360: a v3.59 log reads as before (no stairs part)')
    # v3.61 GX361: down over the edge she faces
    check(s.gt_lv_edge == 0 and 'over the edge' not in r, 'v3.61 GX361: a v3.59 log has no edge warp')
    s, r = run(V361GX)
    gt = [x for x in r.splitlines() if x.startswith('  ghost teleport: ')]
    check(s.gt_lv == [('down', 1504, 40), ('up', 1504, 71)] and s.gt_lv_edge == 1 and s.gt_warps['down a level'] == 1 and
          s.gt_lv_flat.get('5:17') == 'down', 'v3.61 GX361: the edge lines read (%r %r %r)' % (s.gt_lv, s.gt_lv_edge, s.gt_lv_flat))
    check(len(gt) == 1 and '; across heights: 1 up (at most 1504 u), 1 down (at most 1504 u, 1 over the edge she faced)' in gt[0],
          'v3.61 GX361: the summary part (%r)' % gt)
    check(not [v for v in s.warnings.values() if 'ghost teleport' in v[3]], 'v3.61 GX361: no edge line lands in the warnings')
    # v3.58 MN358: the value box and the by-design randomizer stage line
    s0, r0 = run(V333_END)
    s, r = run(V333_END + V358MN)
    vb = [x for x in r.splitlines() if x.startswith('  options value box (v3.58): ')]
    rz = [x for x in r.splitlines() if x.startswith('  randomizer: ')]
    check(s.vbx == ('on', True, '') and list(s.vbx_pages) == [1, 3, 2] and s.vbx_pages[3][5:8] == (344, 482, 'the box grown for the widest value')
          and s.vbx_pages[2][8] and not s.vbx_pages[1][8] and s.vbx_grow == [('10:00:08', 3, 2, 130, 344, 494)],
          'v3.58 MN358: the value box lines read (%r %r %r)' % (s.vbx, dict(s.vbx_pages), s.vbx_grow))
    check(len(vb) == 1 and vb[0].startswith('  options value box (v3.58): on; 3 page(s) measured, 1 at the stock arrows, 2 grown: '
          'Sound 344 / 482, Interface 196 / 500') and 'a value wider than the room on Interface' in vb[0] and
          '1 page(s) grew for a wider value' in vb[0], 'v3.58 MN358: the value box line (%r)' % vb)
    check(s.rz_nomodels == [11, 10] and s.rz_nomodels_anom == 1 and len(rz) == 1 and
          'stage(s) 11, 10 left alone by design (no pickup model files in the world; written as 1 ANOMALY line(s) before v3.58, '
          'not counted)' in rz[0], 'v3.58 MN358: the by-design stage line under the randomizer (%r %r)' % (s.rz_nomodels, rz))
    check(sum(g[0] for g in s.anomalies.values()) == sum(g[0] for g in s0.anomalies.values()) and
          not [k for k in s.anomalies if 'wp_model.bin' in k] and s.rz_anom == s0.rz_anom,
          'v3.58 MN358: the by-design line is not an ANOMALY (%r)' % list(s.anomalies))
    check(not [v for v in s.warnings.values() if 'value box' in v[3] or 'wp_model.bin' in v[3]],
          'v3.58 MN358: no value box / stage line lands in the warnings')
    s, r = run(V333_END + V358MN_OFF)
    vb = [x for x in r.splitlines() if x.startswith('  options value box (v3.58): ')]
    check(s.vbx == ('off', 'off (ValueBox=0)') and vb == ['  options value box (v3.58): off (ValueBox=0)'], 'v3.58 MN358: the switch off (%r)' % vb)
    s, r = run(V333_END + V358MN_NOT)
    vb = [x for x in r.splitlines() if x.startswith('  options value box (v3.58): ')]
    check(s.vbx == ('off', 'NOT on (00525802 not stock)') and len(vb) == 1 and 'NOT on (00525802 not stock)' in vb[0],
          'v3.58 MN358: not on (%r)' % vb)
    check(s0.vbx is None and not s0.rz_nomodels and 'options value box' not in r0, 'v3.58 MN358: none of its lines, no line')
    # v3.59 TV359: Thermal Vision's lines
    s0, r0 = run(V333_END)
    s, r = run(V333_END + V359TV)
    tv = [x for x in r.splitlines() if x.startswith('  Thermal Vision (v3.59): ')]
    check(s.tv == ('in', '') and len(s.tv_rooms) == 3 and s.tv_rooms[1] == ('5:4', 1200, 0, 0, "no light grid: the scene's own depth", 1190)
          and s.tv_first == ('10:00:05', '2:4') and [x[1] for x in s.tv_shapes] == ["Eileen's heels", "Henry's boots"],
          'v3.59 TV359: the Thermal Vision lines read (%r %r %r %r)' % (s.tv, s.tv_rooms, s.tv_first, s.tv_shapes))
    check(len(tv) == 1 and tv[0].startswith('  Thermal Vision (v3.59): walls hide heat in; 3 room visit(s), 5700 heat frame(s): the '
          'light grid drew in 4500, the depth kept in 3600; footprints depth-tested in 4790') and
          'HEAT SEEN THROUGH WALLS in 1 room visit(s): 3:1' in tv[0] and 'first kept frame 10:00:05 in 2:4' in tv[0] and
          "the player's footprints: Eileen's heels x1, Henry's boots x1 (last: Henry's boots, her / his hip bones 36.0 u apart" in tv[0],
          'v3.59 TV359: the Thermal Vision summary line (%r)' % tv)
    check(not [v for v in s.warnings.values() if 'Thermal Vision' in v[3]], 'v3.59 TV359: no Thermal Vision line of a working start is a warning')
    s, r = run(V333_END + V359TV_OFF)
    tv = [x for x in r.splitlines() if x.startswith('  Thermal Vision (v3.59): ')]
    check(s.tv == ('OFF', '004EFBDC not stock') and tv == ['  Thermal Vision (v3.59): walls hide heat OFF (004EFBDC not stock)'] and
          [v for v in s.warnings.values() if '004EFBDC is not stock' in v[3]], 'v3.59 TV359: the site not stock: OFF, and a warning (%r)' % tv)
    check(s0.tv is None and not s0.tv_rooms and 'Thermal Vision (v3.59)' not in r0, 'v3.59 TV359: none of its lines, no line')
    # v3.60 TS360: the drawn pose, each type's prints, the Conjoined Bodies, Spirit Vision's per-room count summary
    s, r = run(V333_END + V360TS)
    ts = [x for x in r.splitlines() if x.startswith('  Thermal / Spirit Vision (v3.60): ')]
    check(s.ts == (True, True, 12, 256) and s.ts_gaits == {'07': ('bare feet', 'bones', '2 limb(s) that touch the floor; a print when one comes down'),
          '09': ('a belly smear', 'stride', 'a print every 30 u: it has no feet: it crawls / rolls'),
          '0A': ('paws', 'stride', 'a print every 28 u: it walked with no limb coming down')} and s.ts_cold == (11, 103) and
          s.ts_fire == ('bone 10', 1342) and s.sv_rooms == [('5:5', 4200, 6, 37), ('9:2', 900, 2, 0)],
          'v3.60 TS360: the lines read (%r %r %r %r %r)' % (s.ts, s.ts_gaits, s.ts_cold, s.ts_fire, s.sv_rooms))
    check(len(ts) == 1 and ts[0] == "  Thermal / Spirit Vision (v3.60): heat redraw on the drawn pose; the Bodies' metal faintly warm; prints 12 s, "
          "ring 256; prints by type: 07 bare feet (bones), 09 a belly smear (stride), 0A paws (stride); the Conjoined Bodies: 11 of 103 parts "
          "metal / rope; its metal drawn faintly warm; its soul fire on bone 10 (1342 u from the node); Spirit Vision count lines: 2 room visit(s), 8 written, 37 held back",
          'v3.60 TS360: the summary line (%r)' % ts)
    check(not [v for v in s.warnings.values() if 'Spirit Vision' in v[3] or 'Thermal Vision' in v[3]], 'v3.60 TS360: no warning from its lines')
    s, r = run(V333_END + V360TS_OFF)
    ts = [x for x in r.splitlines() if x.startswith('  Thermal / Spirit Vision (v3.60): ')]
    check(s.ts == (False, False, 12, 256) and len(ts) == 1 and 'pose built again (ThermalPoseKeep=0)' in ts[0] and 'hot (ThermalBossMetal=0)' in ts[0]
          and '0 of 103 parts metal / rope (NONE FOUND' in ts[0] and 'its metal NOT MATCHED (hot)' in ts[0] and
          [v for v in s.warnings.values() if 'NOT matched' in v[3]], 'v3.60 TS360: the keys off, no cold part found, not matched: a warning (%r)' % ts)
    check(s0.ts is None and not s0.ts_gaits and not s0.sv_rooms and 'Thermal / Spirit Vision (v3.60)' not in r0, 'v3.60 TS360: none of its lines, no line')
    # v3.61 TS361: the prints as the body part, anchored, the limb rule's facts, the pause's closing frame
    s, r = run(V333_END + V361TS)
    t3 = [x for x in r.splitlines() if x.startswith('  Thermal prints (v3.61): ')]
    check(s.ts361 == (True, True) and s.ts361_atlas == ('made', 256, 512, 3.4) and s.ts361_feet and
          s.ts361_facts == {'07': (True, 412, 0, -3.1, 2.4, 0)} and s.ts361_close == 2 and s.ts_gaits.get('07', ('',))[0] == 'bare feet',
          'v3.61 TS361: the lines read, the stride line also by v3.60 (%r %r %r %r)' % (s.ts361, s.ts361_atlas, s.ts361_facts, s.ts_gaits))
    check(t3 == ["  Thermal prints (v3.61): the body part that made them; stride prints under the limb that is down; atlas 256x512 made in "
                 "3.4 ms; the player's prints under her / his feet; the limb rule (no limb came down): 07 412 frame(s), 0 far, tips "
                 "-3.1..2.4 u, 0 lift(s); 2 pause-closing frame(s) not filtered twice"], 'v3.61 TS361: the summary line (%r)' % t3)
    check(not [v for v in s.warnings.values() if 'Thermal Vision' in v[3]], 'v3.61 TS361: no warning from a working start')
    s, r = run(V333_END + V361TS_OFF)
    t3 = [x for x in r.splitlines() if x.startswith('  Thermal prints (v3.61): ')]
    check(s.ts361 == (False, False) and s.ts361_atlas == ('failed', 1) and len(t3) == 1 and "v3.60's shapes (ThermalPrintShapes=0)" in t3[0]
          and 'on a line (ThermalPrintAnchor=0)' in t3[0] and 'atlas FAILED (try 1 of 3' in t3[0] and
          [v for v in s.warnings.values() if 'footprint atlas could not be made' in v[3]], 'v3.61 TS361: the keys off, the atlas failed: a warning (%r)' % t3)
    check(s0.ts361 is None and not s0.ts361_facts and 'Thermal prints (v3.61)' not in r0, 'v3.61 TS361: none of its lines, no line')
    # v3.62 TS362: prints behind see-through models, the play clock, the ring cleared
    s, r = run(V333_END + V361TS + V362TS)
    t4 = [x for x in r.splitlines() if x.startswith('  Thermal prints (v3.62): ')]
    check(s.ts362 == (True, True) and s.ts362_see == [('5:6', 7, 7), ('5:E', 2, 1840)] and
          s.ts362_hold == [(22.4, 2, 31), (3.0, 2, 12)] and dict(s.ts362_forget) == {'a save is being loaded': 12, 'another stage': 5},
          'v3.62 TS362: the lines read (%r %r %r %r)' % (s.ts362, s.ts362_see, s.ts362_hold, s.ts362_forget))
    check(t4 == ["  Thermal prints (v3.62): see-through models show them; fade in play only; seen through in 2 room(s) (5:6, 5:E), "
                 "1840 print-frame(s); the clock stood 2 time(s) (longest 22.4 s, 31 print(s) kept); cleared: 12 (a save is being "
                 "loaded), 5 (another stage)"], 'v3.62 TS362: the summary line (%r)' % t4)
    check(s.ts361 == (True, True) and s.ts361_feet and not s.tv_rooms and not s.tv_shapes,
          'v3.62 TS362: its lines leave v3.61 / v3.59 parsing as it was (%r %r)' % (s.ts361, s.tv_rooms))
    check(not [v for v in s.warnings.values() if 'Thermal Vision' in v[3]], 'v3.62 TS362: no warning from its lines')
    s, r = run(V333_END + V362TS_OFF)
    t4 = [x for x in r.splitlines() if x.startswith('  Thermal prints (v3.62): ')]
    check(s.ts362 == (False, False) and t4 == ["  Thermal prints (v3.62): see-through models hide them (ThermalPrintSeeThrough=0); "
                                               "fade on the real clock (ThermalPrintPause=0)"], 'v3.62 TS362: the keys off (%r)' % t4)
    check(s0.ts362 is None and not s0.ts362_see and 'Thermal prints (v3.62)' not in r0, 'v3.62 TS362: none of its lines, no line')
    # v3.60 FQ360: the filter rules and Item Shine's see-through marks
    s, r = run(V333_END + V360FQ)
    fq = [x for x in r.splitlines() if x.startswith('  filter rules (v3.60): ')]
    check(s.fq_end_set == 'no Filter' and s.fq_ends == {'the Game Over screen': 1, "the ending's results": 1} and not s.fq_end_drew and
          s.fq_floor == ('on', 'Low') and s.fq_see == 'on' and s.fq_see_first == ('10:01:00', '2:1', 3) and
          s.fq_see_rooms == [('2:1', 2), ('2:3', 1)] and s.fq_see_fail == {'could not be drawn': 1},
          'v3.60 FQ360: the lines read (%r %r %r %r %r %r %r)' % (s.fq_end_set, s.fq_ends, s.fq_floor, s.fq_see, s.fq_see_first,
                                                                  s.fq_see_rooms, s.fq_see_fail))
    check(len(fq) == 1 and fq[0].startswith('  filter rules (v3.60): end of a session no Filter (met: ') and
          "special filters' floor on (Filter Strength Low)" in fq[0] and 'Item Shine see-through on, first marks 10:01:00 in 2:1 (3 item(s))'
          in fq[0] and 'seen through in 2 room(s) (2:1 x2, 2:3 x1)' in fq[0] and 'MARKS FAILED: could not be drawn x1' in fq[0],
          'v3.60 FQ360: the summary line (%r)' % fq)
    check(not [v for v in s.warnings.values() if 'see-through' in v[3] or 'Game Over' in v[3] or "special filters' floor" in v[3]],
          'v3.60 FQ360: no line of a working start is a warning')
    s, r = run(V333_END + V360FQ_OFF)
    fq = [x for x in r.splitlines() if x.startswith('  filter rules (v3.60): ')]
    check(s.fq_end_set == 'the Filter draws there' and s.fq_end_drew == 1 and s.fq_floor == ('off', 'Medium') and s.fq_see == 'off' and
          len(fq) == 1 and 'FILTERED (GameOverFilter=1)' in fq[0] and 'a filter drew in 1' in fq[0] and 'Item Shine see-through off' in fq[0],
          'v3.60 FQ360: the hidden keys (%r)' % fq)
    check(s0.fq_end_set is None and not s0.fq_ends and 'filter rules (v3.60)' not in r0, 'v3.60 FQ360: none of its lines, no line')
    s, r = run(V361SD)  # v3.61 SD361: the time to the sound back; Background Mute follows the device
    print(r)
    mu = s.sd_mutes
    check([x[1:] for x in s.sdf_back] == [(532, 'notification'), (641, 'notification'), (290, 'pick')] and s.sdf_back_max == 641 and
          len(s.sdf_done) == 3 and s.sdf_exit == (3, 0) and mu['front'] == 1 and mu['front own'] == 0 and mu['front other'] == 1 and
          mu['todo'] == 1 and mu['retried'] == 1 and mu['retried after a device change'] == 1 and
          s.sd_exit_retry == ('10:30:00', 'done', 0) and not s.sd_sess_lost and
          [x[1:] for x in s.sdf_open] == [(380, 'off'), (610, 'off'), (12, 'on')] and s.sdf_hung == 1 and
          [x[5:] for x in s.sdf_done] == [(2, 0, 0, 6, 2, 0), (1, 0, 0, 3, 1, 0), (4, 0, 0, 4, 4, 0)] and s.sdf_done[0][4] == 15,
          'v3.61: the SD361 lines read (%r %r %r)' % (s.sdf_back, dict(mu), s.sd_exit_retry))
    check('sound back after a device notification: median 641 ms, longest 641 ms (2)' in r and
          'sound back after a pick: median 290 ms, longest 290 ms (1)' in r and
          "in front again 1 more session(s) unmuted on every device (0 Refined's own whose unmute had failed, 1 other)" in r and
          '1 unmute(s) waited for their device (1 time(s))' in r and '1 of them done later (after a device change 1)' in r and
          'closed in front with unmutes still to do: tried once more (done; 0 left for the next start) [10:30:00]' in r and
          'device opens: 2 off the game thread (longest 610 ms); 1 ON the game thread (longest 12 ms)' in r and
          '1 device open(s) never returned (ANOMALY)' in r,
          'v3.61: the SD361 summary')
    check(not [v for v in s.warnings.values() if v[3].startswith('sound: ')] and
          not [v for v in s.faults.values() if v[3].startswith('sound: ')], 'v3.61: no SD361 line lands in the warnings or faults')
    test_fr361()  # v3.61 FR361
    test_fr362()  # v3.62 FR362
    # v3.61 WS361: widescreen cut-scenes and Room 302's wide look-out
    s, r = run(V333_END + V361WS)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_cut == ('Vanilla Frame', 'Vanilla') and s.ws_look == 'in' and s.ws_crops == [
          ('10:01:00', '2:5', '2560x1440', 'bars', '1.000', 0), ('10:02:00', '1:2', '2560x1440', 'bars', '1.000', 0),
          ('10:02:10', '1:2', '2560x1440', 'no bars', '0.750', 320)] and s.ws_views == [('10:02:31', '2560x1440', '0.66', 'black 0 | 0')]  # v3.62 WS362: 'black L | R' (a full-pan view says 'post L | R')
           and
          s.ws_sets == [('10:03:00', 'Wide + Bars', 'Vanilla Frame', 'Options')] and not s.ws_other,
          'v3.61 WS361: the lines read (%r %r %r %r %r %r)' % (s.ws_cut, s.ws_look, s.ws_crops, s.ws_views, s.ws_sets, s.ws_other))
    check(len(ws) == 1 and ws[0] == "  widescreen (v3.61): cut-scenes Vanilla Frame ([Window] CutsceneView=Vanilla); 3 cut-scene(s) in the "
          "vanilla frame (2560x1440 bars zoom 1.000 sides 0 px x2, 2560x1440 no bars zoom 0.750 sides 320 px x1; first 10:01:00 in 2:5); "
          "Cut-scene View changed 1 time(s) (last 10:03:00: Wide + Bars, Options); "
          "Room 302's window views in (1 view(s): pan +-0.66, black 0 | 0 at 2560x1440)", 'v3.61 WS361: the summary line (%r)' % ws)
    check(not [v for v in s.warnings.values() if 'widescreen' in v[3]], 'v3.61 WS361: no line of a working start is a warning')
    s, r = run(V333_END + V361WS_BAD)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_cut == 'NOT IN (bytes not stock)' and s.ws_look == 'off (WindowViewWide=0)' and len(ws) == 1 and
          'cut-scenes NOT IN (bytes not stock)' in ws[0] and "Room 302's window views off (WindowViewWide=0)" in ws[0] and
          [v for v in s.warnings.values() if 'widescreen: unexpected bytes' in v[3]], 'v3.61 WS361: bad bytes and the switch off (%r)' % ws)
    s0, r0 = run(V333_END)
    check(s0.ws_cut is None and not s0.ws_crops and 'widescreen (v3.61)' not in r0, 'v3.61 WS361: none of its lines, no line')
    # v3.62 SK362: the Spirit Vision key
    s, r = run(V333_END + V362SK)
    sk = [x for x in r.splitlines() if x.startswith('  spirit key (v3.62): ')]
    check(s.sk_say == ('ready', 'On', '30', '10', 'G', False, 'on') and s.sk_ons == [('10:01:00', 'Thermal Vision'), ('10:02:00', 'None'),
          ('10:04:00', 'None')] and s.sk_offs == [('10:01:20', 'pressed again', False, 'Thermal Vision', 'cooldown'),
          ('10:02:31', 'Duration ran out', False, 'None', 'cooldown'), ('10:04:05', 'a cut-scene', True, 'None', 'cooldown')] and
          dict(s.sk_refused) == {'cooling down': 1, 'not in play': 1} and
          s.sk_sets == [('10:05:00', 'SpiritDuration', '60', '30', 'Options', True)] and not s.sk_other,
          'v3.62 SK362: the lines read (%r %r %r %r %r %r)' % (s.sk_say, s.sk_ons, s.sk_offs, s.sk_refused, s.sk_sets, s.sk_other))
    check(len(sk) == 1 and sk[0] == '  spirit key (v3.62): ready (SpiritKey On, Duration 30, Cooldown 10; key G, strafes on); 3 on, 3 off '
          '(pressed again x1, Duration ran out x1, at once: a cut-scene x1); from None x2, Thermal Vision x1; refused presses: cooling '
          'down x1, not in play x1; rows changed 1 time(s) (last 10:05:00: SpiritDuration 60, Options)', 'v3.62 SK362: the summary (%r)' % sk)
    check(not [v for v in s.warnings.values() if 'spirit key' in v[3]], 'v3.62 SK362: no line of a working start is a warning')
    s, r = run(V333_END + V362SK_BAD)
    sk = [x for x in r.splitlines() if x.startswith('  spirit key (v3.62): ')]
    check(s.sk_say and s.sk_say[0] == 'OFF (a read site is not the game\'s code)' and s.sk_say[5] and s.sk_say[6] == 'off' and len(sk) == 1 and
          'key G TAKEN, strafes off' in sk[0] and len([v for v in s.warnings.values() if 'spirit key' in v[3]]) == 2,
          'v3.62 SK362: a read site not stock, the key taken (%r)' % sk)
    s0, r0 = run(V333_END)
    check(s0.sk_say is None and not s0.sk_ons and 'spirit key (v3.62)' not in r0, 'v3.62 SK362: none of its lines, no line')
    # v3.62 MN362: wide menus
    s, r = run(V333_END + V362MW)
    mw = [x for x in r.splitlines() if x.startswith('  menus wide (v3.62): ')]
    check(s.mw_in == ('Ambient', 'Ambient', 'Sides') and len(s.mw_seen) == 3 and s.mw_seen[0] == (
          '10:01:00', 'the title / Options backdrop', '5120x1440', 'ambient', 'left and right') and
          s.mw_refused == [('10:02:30', 'the map', '5120x1440', 'mirrored or scaled to nothing')] and not s.mw_other,
          'v3.62 MN362: the lines read (%r %r %r %r)' % (s.mw_in, s.mw_seen, s.mw_refused, s.mw_other))
    check(len(mw) == 1 and mw[0] == "  menus wide (v3.62): sides Ambient ([Window] MenuSides=Ambient), the title / Options backdrop "
          "4:3 with sides; 3 picture / size pair(s) with sides: a memo / letter (ambient) x2, the title / Options backdrop (ambient) x1; "
          "at 2560x1440, 5120x1440; 1 refused (black stays): the map: mirrored or scaled to nothing", 'v3.62 MN362: the summary (%r)' % mw)
    check(not [v for v in s.warnings.values() if 'menus wide' in v[3]], 'v3.62 MN362: no line of a working start is a warning')
    s, r = run(V333_END + V362MW_OFF)
    mw = [x for x in r.splitlines() if x.startswith('  menus wide (v3.62): ')]
    check(s.mw_in == 'off (MenuPillars=0)' and len(mw) == 1 and 'menus wide (v3.62): off (MenuPillars=0)' in mw[0] and
          'other: [Window] MenuSides=Blurry is not Ambient or Black: Ambient' in mw[0], 'v3.62 MN362: off and an unknown word (%r)' % mw)
    s0, r0 = run(V333_END)
    check(s0.mw_in is None and 'menus wide (v3.62)' not in r0, 'v3.62 MN362: none of its lines, no line')
    # v3.63 WS363: Black by default; a picture with one strip only (v3.62's batch fault) is named
    s, r = run(V333_END + V363MW)
    mw = [x for x in r.splitlines() if x.startswith('  menus wide (v3.62): ')]
    check(s.mw_in == ('Black', 'Black', 'Sides') and len(s.mw_seen) == 2 and s.mw_seen[0] == (
          '10:01:00', 'the title / Options backdrop', '5120x1440', 'black', 'left and right') and not s.mw_refused and
          not s.mw_other and len(mw) == 1 and '; 1 with one side only: the Load Game screen 2560x1440 (right only)' in mw[0] and
          not [v for v in s.warnings.values() if 'Wide Art' in v[3]],
          'v3.63 WS363: Black, the grid on both sides, one-sided named (%r %r)' % (s.mw_seen, mw))
    # v3.63 WA363: Wide Art
    s, r = run(V333_END + V363WA)
    mw = [x for x in r.splitlines() if x.startswith('  menus wide (v3.62): ')]
    wa = [x for x in r.splitlines() if x.startswith('  wide art (v3.63): ')]
    check(s.mw_in == ('Wide Art', 'WideArt', 'Sides') and s.mw_art == [('10:01:05', 'the title / Options backdrop', '5120x1440',
          'a42d8d319a17db0b', 'option', 'both sides')] and len(s.mw_noart) == 2 and s.mw_noart[1][3] == 'its file is missing' and
          [x[1] for x in s.mw_rows] == ['Black', 'WideArt'] and not s.mw_other,
          'v3.63 WA363: the menus wide lines read (%r %r %r %r)' % (s.mw_in, s.mw_art, s.mw_noart, s.mw_other))
    check(len(mw) == 1 and '; Wide Art: 1 picture / size pair(s): the title / Options backdrop (option) x1; at 5120x1440' in mw[0] and
          '; no Wide Art (black): 2 pair(s): not in the pack x1, its file is missing x1' in mw[0] and
          '; the row changed 2 time(s) (last: WideArt, was Black)' in mw[0], 'v3.63 WA363: the menus wide summary (%r)' % mw)
    check(s.wart_pack == ('D:\\Games\\SH4\\SH4Refined\\widescreen', 2, 1, 'on') and s.wart_ready == [
          ('10:01:05', 'a42d8d319a17db0b', 'option', 4.0, 31)] and len(s.wart_bad) == 1 and not s.wart_other and len(wa) == 1 and
          wa[0] == '  wide art (v3.63): pack D:\\Games\\SH4\\SH4Refined\\widescreen: 2 listed, 1 with their file, 4:3 clip on; 1 '
          'texture(s) made: option (4.0 MB, 31 ms); 1 REFUSED: save: its centre is not the original picture (wrong key, or the file '
          'was changed)', 'v3.63 WA363: the wide art line (%r %r)' % (s.wart_pack, wa))
    check(len([v for v in s.warnings.values() if 'not used' in v[3]]) == 1, 'v3.63 WA363: a refused pack file is a warning')
    s, r = run(V333_END + V363WA_NOPACK)
    wa = [x for x in r.splitlines() if x.startswith('  wide art (v3.63): ')]
    check(s.wart_pack == 'none: D:\\Games\\SH4\\SH4Refined\\widescreen is missing' and len(wa) == 1 and
          'no pack (D:\\Games\\SH4\\SH4Refined\\widescreen is missing)' in wa[0] and s.mw_noart and
          not [v for v in s.warnings.values() if 'wide art' in v[3] or 'Wide Art' in v[3]],
          'v3.63 WA363: no pack: black, no warning (%r %r)' % (s.wart_pack, wa))
    s0, r0 = run(V333_END)
    check(s0.wart_pack is None and 'wide art (v3.63)' not in r0, 'v3.63 WA363: none of its lines, no line')
    # v3.64 WS364: the 4:3 clip beside black strips
    s, r = run(V333_END + V364WS)
    mw = [x for x in r.splitlines() if x.startswith('  menus wide (v3.62): ')]
    check(s.mw_bclip == ('10:01:00', 'the title / Options backdrop', '5120x1440', True, False) and not s.mw_other and
          len(s.mw_seen) == 1 and len(mw) == 1 and '; the 4:3 clip beside black sides on (first at 5120x1440)' in mw[0],
          'v3.64 WS364: the clip beside black sides read (%r %r %r)' % (s.mw_bclip, s.mw_other, mw))
    s, r = run(V333_END + V364WS_OFF)
    mw = [x for x in r.splitlines() if x.startswith('  menus wide (v3.62): ')]
    check(s.mw_bclip == ('10:01:00', 'the title / Options backdrop', '2560x1440', False, False) and not s.mw_other and
          len(mw) == 1 and '; the 4:3 clip beside black sides off ([Window] BlackSidesClip=0) (first at 2560x1440)' in mw[0],
          'v3.64 WS364: BlackSidesClip=0 read (%r %r)' % (s.mw_bclip, mw))
    check(s0.mw_bclip is None, 'v3.64 WS364: none of its lines, nothing')
    s, r = run(V333_END + V363WF)  # v3.63.1 WF363: the reason read without the header
    check([x[3] for x in s.mw_noart] == ["none of the record's 2 parts is the bound texture",
                                        'part 0 of 1 is 512x512, the header 512x448',
                                        'the sprite has no bank record (+0x20 is NULL)'] and not s.mw_other,
          'v3.63.1 WF363: the no-art reasons without the header (%r %r)' % (s.mw_noart, s.mw_other))
    # v3.62 WS362: the ambient sides, Cut-scene Sides, the window look-out at full pan
    s, r = run(V333_END + V362WS)
    ws = [x for x in r.splitlines() if x.startswith('  widescreen (v3.61): ')]
    check(s.ws_cut == ('No Bars', 'Vanilla') and s.ws_look == 'in (full pan, the post drawn on)' and len(s.ws_crops) == 2 and
          s.ws_crops[0][5] == 418 and s.ws_amb_crops == 1 and len(s.ws_amb) == 2 and s.ws_amb[1][4] == 2 and
          s.ws_amb_fail == [('10:02:05', 'not drawing to the back buffer')] and
          s.ws_views == [('10:02:31', '3440x1440', '1 (full)', 'post 0 | 0')] and s.ws_ends == Counter({'left': 1, 'right': 1}) and
          s.ws_sets == [('10:03:00', 'Black Bars', 'No Bars', 'Options')] and
          s.ws_side_sets == [('10:03:05', 'Black', 'Ambient', 'Options')] and not s.ws_other,
          'v3.62 WS362: the lines read (%r %r %r %r %r %r %r %r)' % (s.ws_cut, s.ws_look, s.ws_crops, s.ws_amb, s.ws_amb_fail,
                                                                     s.ws_views, s.ws_side_sets, s.ws_other))
    check(len(ws) == 1 and 'ambient sides in 1 cut-scene line(s), 1000 frame(s) (0.25 ms each, at most 1.10 ms), 2 black' in ws[0] and
          '(fell back to black: not drawing to the back buffer)' in ws[0] and
          'Wide Sides changed 1 time(s) (last 10:03:05: Black, Options)' in ws[0] and  # v3.62 MERGE: the row is Wide Sides
          "Room 302's window views in (full pan, the post drawn on) (1 view(s), ends left 1 / right 1: pan +-1 (full), post 0 | 0 at 3440x1440)" in ws[0],
          'v3.62 WS362: the summary line (%r)' % ws)
    check(not [v for v in s.warnings.values() if 'widescreen' in v[3]], 'v3.62 WS362: no line of a working start is a warning')
    test_ft363()  # v3.63 FT363
    test_dp364()  # v3.64 DP364
    # v3.63 HW363: the HUD box
    s, r = run(V333_END + V363HW)
    hw = [x for x in r.splitlines() if x.startswith('  hud width (v3.63): ')]
    check(s.hw_in == ('16:9', '16:9') and s.hw_pe == 'follows' and len(s.hw_sizes) == 2 and
          s.hw_sizes[0] == ('10:01:00', '5120x1440', '16:9', 1.333, 'the health gauge', -85.3, -284) and
          s.hw_sets == [('10:02:00', 'Full', '16:9', 'Options', True), ('10:03:00', '4:3', 'Full', 'Options', False)] and not s.hw_other,
          'v3.63 HW363: the lines read (%r %r %r %r %r)' % (s.hw_in, s.hw_pe, s.hw_sizes, s.hw_sets, s.hw_other))
    check(len(hw) == 1 and hw[0] == "  hud width (v3.63): 16:9 ([Window] HudWidth=16:9); moved at 5120x1440 16:9 (B 1.333): the health "
          "gauge -85.3, 5120x1440 Full (B 2.667): the health gauge -426.7; Playable Eileen's plus follows; changed 2 time(s) (last "
          "10:03:00: 4:3, Options, NOT SAVED)", 'v3.63 HW363: the summary (%r)' % hw)
    check(len([v for v in s.warnings.values() if 'hud width' in v[3]]) == 1, 'v3.63 HW363: only the unsaved change is a warning')
    s, r = run(V333_END + V363HW_NA)
    hw = [x for x in r.splitlines() if x.startswith('  hud width (v3.63): ')]
    check(s.hw_in == 'NOT AVAILABLE' and len(hw) == 1 and 'hud width (v3.63): NOT AVAILABLE' in hw[0] and
          'other: [Window] HudWidth=Wide is not 4:3, 16:9 or Full: 4:3' in hw[0] and
          len([v for v in s.warnings.values() if 'hud width' in v[3]]) == 1, 'v3.63 HW363: not available, an unknown word (%r)' % hw)
    s0, r0 = run(V333_END)
    check(s0.hw_in is None and 'hud width (v3.63)' not in r0, 'v3.63 HW363: none of its lines, no line')
    test_rb361()  # v3.61 MERGE
    test_hb362()  # v3.62 HB362
    test_wp363()  # v3.63 WP363
    test_rd3633()  # v3.63.3 RD3633
    test_wr3633()  # v3.63.3 WP3633
    test_rz365r()  # v3.65 RZ365R
    test_rz365b()  # v3.65 RZ365B
    test_wp366()  # v3.66 WP366
    test_compare()  # v3.40 LG340
    test_r02()  # v3.71 R02
    test_n02()  # v3.72 ST372
    test_rz365c()  # v3.65 RZ365C
    test_cs366()  # v3.66 CS366
    test_pk366()  # v3.66 PK366
    test_gh370()  # v3.70 Codex GH370-002
    test_lens380()  # v3.80 E5
    test_foggrid386()  # v3.86 LT
    print('%d failure(s)' % len(FAILS))
    return 1 if FAILS else 0


def test_foggrid386():  # v3.86 LT: the fog drew while its light grid hook refused itself = FAIL (v3.84.0 .. v3.85.0, every session)
    first = '10:00:03.000 fog: first frame drawn (Fog Thick, Density Closest, Colour Black, Complex): 32 quad(s) from view depth 60 to 4000\n'
    old = "10:00:02.900 fog: the light grid (the render frame's call 004EFBDC) is not stock (another mod?): not hooked; lamp glow is not " \
          'dimmed by the fog and Scatter stays flat\n'
    grid = "10:00:02.900 fog: light grid hooked (00433F2E, the tail of 00433F00 before its draw 00433C70; its call 004EFBDC is Thermal " \
           "Vision's hook): its glow is dimmed wherever the fog draws\n"
    lamps = "10:00:02.901 fog: the light grid's lamps hooked (00433C50): each lamp's glow fades with the fog at its own depth\n"
    whole = "10:00:02.901 fog: the light grid's lamps (00433C50) are not the game's code (another mod): the glow is dimmed as a whole, " \
            'not lamp by lamp\n'

    def line(log):
        s, r = run(V333_END + log)
        got = [x.strip() for x in r.splitlines() if 'fog and the light grid (v3.86)' in x]
        return got[0] if len(got) == 1 else repr(got), len([v for v in s.warnings.values() if 'fog: ' in v[3]])
    for order in (old + first, first + old):
        got, _ = line(order)
        check(got.startswith('FAIL: ') and '004EFBDC' in got, 'v3.86 LT: refused while the fog drew is a FAIL (%s)' % got)
    got, warn = line(old)
    check('NOT hooked' in got and not got.startswith('FAIL') and warn == 1, 'v3.86 LT: refused, no fog drawn: said, no FAIL (%s)' % got)
    got, warn = line(grid + lamps + first)
    check(got.endswith('hooked; the lamps one by one') and not warn, 'v3.86 LT: both hooks in (%s)' % got)
    got, warn = line(grid + whole + first)
    check('as a whole' in got and warn == 1, 'v3.86 LT: the lamp hook refused: a warning (%s)' % got)
    got, _ = line('')
    check(got == '[]', 'v3.86 LT: none of its lines, no line (%s)' % got)


if __name__ == '__main__':
    sys.exit(main())
