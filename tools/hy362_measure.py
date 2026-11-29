"""v3.62 HY362: Henry's own first-person body numbers, measured on the vanilla bank (henry01.bin, 173 entries, md5
bdf537ca; PlayableEileen_Uninstall\\vanilla\\data\\henry01.bin or data\\henry01_vanilla.bin, the same bytes).

Playable Eileen's Room 302 body code (SH4EileenWeapons.cpp FpPivot / FpEyeClear / FpWalk, FP_BODY_DATA.md section 9)
uses Eileen's measurements. SH4 Refined v3.62 draws Henry's body (src/hbody.inc, src/hbody_sim.h); this tool gives the
numbers that header holds for him:
  * bones, the bind head joint (11), head tip (23) and neck (10) above the floor;
  * the neck rest: the head joint ahead of the root on his idle (slot 0) and walk (slot 1) poses;
  * the strides: ground units per walk-clip frame of the walk 1 + run 4 mix at weight 0, .25, .5, .75, 1 (the implied
    travel of the planted feet, sh4animcheck.skate);
  * slot 2 (walk start): a one-shot or a loop, its length;
  * the toe heights (bones 22 / 24) over the walk: lowest and highest above the floor;
  * the front profile for the eye clearance: per 2-unit band from 230 above the floor, the farthest any torso / neck /
    leg vertex (head-weighted and arm vertices left out, |x| < 26) reaches ahead of the root over idle, walk, walk start
    and the walk / run mix at 0.5, plus the head joint + 3 (the folded head gathers there), as body_profile.py does for her;
  * the stump: the head joint's largest lean ahead of the root over those poses, + 3.

Run with the Python that has numpy (py -3.10). Read only: the bank and Playable Eileen's asset tools
(the author's AssetTools\\sh4animcheck, not in this repository; folder in SH4_ASSET_TOOLS). Writes hy362_measure.json and prints a report and the C table.
  py -3.10 tools\\hy362_measure.py [--bin <bank>] [--out <dir>]
"""
import argparse
import hashlib
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.environ.get('SH4_ASSET_TOOLS', 'AssetTools'))  # sh4animcheck (not in this repository)
from sh4animcheck import paths  # noqa: E402
paths.setup()
from sh4animcheck import bank as B, pose as P, skate as SK  # noqa: E402
import skin  # noqa: E402
import lib  # noqa: E402

DEF_BIN = os.environ.get('SH4_STOCK_BANK', 'henry01.bin')  # the game's own data\henry01.bin from your install
HEAD = {11, 23, 32, 33, 34, 35}
ARM = {13, 14, 15, 16, 18, 19, 20, 21}
H0, STEP, NB = 230, 2, 56  # the C table's bands (FP_CLEAR_H0, FP_CLEAR_STEP, 56 bands)
XLIM = 26.0
MIX_W = (0.0, 0.25, 0.5, 0.75, 1.0)


def anim(p):
    out = []
    for b in range(len(p.R)):
        R = p.R[b]
        out.append([R[0][0], R[1][0], R[2][0], 0, R[0][1], R[1][1], R[2][1], 0, R[0][2], R[1][2], R[2][2], 0,
                    p.P[b][0], p.P[b][1], p.P[b][2], 1])
    return out


def verts(model, an):
    pts = []
    for part in model.parts:
        slots = part.slots()
        cache = {}
        for bt in part.batches:
            for k in range(bt.nv):
                v = bt.vertex(model.d, k)
                acc = np.zeros(3)
                wh = wa = 0.0
                for s, w in bt.vertex_slots(v):
                    t, bb = slots[s]
                    if s not in cache:
                        m = an[bb] if t == 'b' else skin.mat_mul(model.pairmats[part.pairidx[s - len(part.bones)]], an[bb[1]])
                        cache[s] = np.array(m).reshape(4, 4)
                    acc += w * (np.array([v[0], v[1], v[2], 1.0]) @ cache[s])[:3]
                    eb = bb if t == 'b' else bb[1]
                    wh += w if eb in HEAD else 0.0
                    wa += w if eb in ARM else 0.0
                if wh < 0.3 and wa < 0.5:
                    pts.append(acc)
    return np.array(pts)


def head_low(model, an):
    """the lowest height above the floor of a vertex with head weight (11 / 23) >= 0.3: where the folded neck ends"""
    low = 1e9
    for part in model.parts:
        slots = part.slots()
        cache = {}
        for bt in part.batches:
            for k in range(bt.nv):
                v = bt.vertex(model.d, k)
                acc = np.zeros(3)
                wh = 0.0
                for s, w in bt.vertex_slots(v):
                    t, bb = slots[s]
                    if s not in cache:
                        m = an[bb] if t == 'b' else skin.mat_mul(model.pairmats[part.pairidx[s - len(part.bones)]], an[bb[1]])
                        cache[s] = np.array(m).reshape(4, 4)
                    acc += w * (np.array([v[0], v[1], v[2], 1.0]) @ cache[s])[:3]
                    eb = bb if t == 'b' else bb[1]
                    wh += w if eb in (11, 23) else 0.0
                if wh >= 0.3:
                    low = min(low, -acc[1])
    return low


def poses(bk):
    out = [((0,), f) for f in range(0, max(1, bk.clip(0).frames), max(1, bk.clip(0).frames // 4))]
    n1 = bk.clip(1).frames
    out += [((1,), f) for f in range(0, n1, 2)]
    out += [((2,), f) for f in range(0, bk.clip(2).frames, 4)]  # the walk start
    out += [(((1, 4, 0.5),), f) for f in range(0, n1, 4)]  # Walk Speed up to 1.2 mixes the run in up to ~0.5 (FpMixFor)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--bin', default=DEF_BIN)
    ap.add_argument('--out', default=os.path.dirname(os.path.abspath(__file__)))
    a = ap.parse_args()
    raw = open(a.bin, 'rb').read()
    md5 = hashlib.md5(raw).hexdigest()
    bk = B.load(a.bin)
    m = bk.model
    nb = len(m.bind)
    Rb, Tb = lib.bind(m)
    rep = {'bin': a.bin.replace('\\', '/'), 'md5': md5, 'entries': bk.n, 'bones': nb}
    rep['bind'] = {'head_joint_11': -Tb[11][1], 'head_tip_23': -Tb[23][1], 'neck_10': -Tb[10][1],
                   'head_joint_ahead': Tb[11][2]}
    # neck rest: head joint z on idle / walk
    idle = [P.pose_at(bk, (0,), f).P[11][2] for f in range(0, max(1, bk.clip(0).frames))]
    walk = [P.pose_at(bk, (1,), f).P[11][2] for f in range(0, bk.clip(1).frames)]
    idle_h = [-P.pose_at(bk, (0,), f).P[11][1] for f in range(0, max(1, bk.clip(0).frames))]
    rep['neck_rest'] = {'idle_min': min(idle), 'idle_max': max(idle), 'idle_mean': sum(idle) / len(idle),
                        'walk_min': min(walk), 'walk_max': max(walk), 'idle_head_h_mean': sum(idle_h) / len(idle_h)}
    # clips
    rep['clips'] = {}
    for s in (0, 1, 2, 4, 5):
        c = bk.clip(s)
        rep['clips'][s] = {'frames': c.frames, 'loop': c.loop}
    # strides
    st = []
    for w in MIX_W:
        res = SK.analyse(bk, '1~4@%g' % w)
        im = res['implied_speed']
        st.append(im['speed'] if im else None)
    rep['strides'] = st
    # toes over the walk (floor 0, y down; above the floor = -y)
    toes = {22: [], 24: []}
    for f in range(bk.clip(1).frames):
        p = P.pose_at(bk, (1,), f)
        for b in toes:
            toes[b].append(-p.P[b][1])
    rep['toes'] = {str(b): {'min': min(v), 'max': max(v)} for b, v in toes.items()}
    # front profile and stump
    prof = np.full(NB, -999.0)
    lean = -1e9
    for spec, f in poses(bk):
        p = P.pose_at(bk, spec, f)
        pts = verts(m, anim(p))
        hj = np.array(p.P[11], float)
        lean = max(lean, hj[2])
        pts = np.vstack([pts, hj + np.array([0.0, 0.0, 3.0]), hj + np.array([0.0, 4.0, 3.0]), hj + np.array([0.0, -4.0, 3.0])])
        pts = pts[np.abs(pts[:, 0]) < XLIM]
        h = -pts[:, 1]
        idx = ((h - H0) // STEP).astype(int)
        ok = (idx >= 0) & (idx < NB)
        for i, zz in zip(idx[ok], pts[ok][:, 2]):
            if zz > prof[i]:
                prof[i] = zz
    for i in range(1, NB):  # a band with no vertex takes the one below (body_profile.py's rule)
        if prof[i] < -900:
            prof[i] = prof[i - 1]
    top = None
    for i in range(NB):  # above the head joint + 4 nothing of the body (the folded head): -20, as her table
        hb = H0 + (i + 0.5) * STEP
        if hb > rep['bind']['head_joint_11'] + 6.0:
            prof[i] = -20.0
            top = i if top is None else top
    rep['clear'] = [round(float(x), 1) for x in prof]
    rep['stump'] = round(float(lean) + 3.0, 1)
    # the head joint's lean by the walk's run-mix weight (the stump follows it: Room 302's walk mixes the run in only
    # at a high Walk Speed, and Henry leans far more into it than she does: idle -6, walk 7, mix 0.5 26)
    rep['lean'] = {'idle': round(max(idle), 1)}
    rep['lean_w'] = []
    for w in (0.0, 0.25, 0.5):
        rep['lean_w'].append(round(max(P.pose_at(bk, ((1, 4, w),), f).P[11][2] for f in range(bk.clip(1).frames)), 1))
    rep['stump_h'] = round(float(min(head_low(m, anim(P.pose_at(bk, (0,), 0))), head_low(m, anim(P.pose_at(bk, (1,), 0))))), 1)
    json.dump(rep, open(os.path.join(a.out, 'hy362_measure.json'), 'w'), indent=1)
    print('bank %s (md5 %s, %d entries, %d bones)' % (rep['bin'], md5, bk.n, nb))
    b = rep['bind']
    print('bind: head joint %.1f above the floor (%.1f ahead of the root), head tip %.1f, neck %.1f' % (
        b['head_joint_11'], b['head_joint_ahead'], b['head_tip_23'], b['neck_10']))
    n = rep['neck_rest']
    print('neck rest (head joint ahead of the root): idle %.1f .. %.1f (mean %.1f), walk %.1f .. %.1f; idle head joint %.1f high' % (
        n['idle_min'], n['idle_max'], n['idle_mean'], n['walk_min'], n['walk_max'], n['idle_head_h_mean']))
    for s, c in rep['clips'].items():
        print('slot %d: %d frames, %s' % (s, c['frames'], 'loop' if c['loop'] else 'one-shot'))
    print('strides (walk 1 + run 4 at w %s): %s units / walk frame' % (', '.join('%g' % w for w in MIX_W),
          ', '.join('%.2f' % x if x is not None else '-' for x in st)))
    for bn, v in rep['toes'].items():
        print('toe %s over the walk: %.1f .. %.1f above the floor' % (bn, v['min'], v['max']))
    print('stump (head joint lean max + 3): %.1f; head-weighted vertices reach down to %.1f above the floor' % (
        rep['stump'], rep['stump_h']))
    print('head joint lean max (ahead of the root): idle %.1f; walk / run mix at w 0, 0.25, 0.5: %s' % (
        rep['lean']['idle'], ', '.join('%.1f' % x for x in rep['lean_w'])))
    print('static const float kHyClear[56] = {')
    for i in range(0, NB, 14):
        print('    ' + ' '.join('%.1ff,' % x for x in rep['clear'][i:i + 14]))
    print('};')


if __name__ == '__main__':
    main()
