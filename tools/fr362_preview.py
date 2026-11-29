"""v3.62 FR362: the preview sheet of the round's two frame-rate fixes, from the numbers the code uses.

A. A camera cut at 120 (shot 0's camera dollies 12 u a frame, the cut moves it 5000 u; Henry walks 10 u a frame across
   the cut), the pictures as the game picks them (DemoTrackPlayerUpdate 0x560860: the pair by floor(frame + 0.01)):
   v3.61 (a pair judged from t > 0; a record over 128 channels left at cur in the lead) against v3.62.
B. A run up a flight (treads of 40 u, 26 u of travel a 30 Hz tick, src/stairsrun_sim.h): the collision height, the drawn
   height at 30, and at 180 with v3.61's k (30 / N of the stock) and v3.62's.
Usage: python -I tools/fr362_preview.py <out.png>
"""
import math
import sys

from PIL import Image, ImageDraw

STR_SPEED, STR_SNAP = 280.0, 100.0  # stairsrun_sim.h


def game_index(frame):
    """CrGameIndex: fld frame; fsub 0.49f; fistp (round to nearest, even on a tie)."""
    x = frame - 0.49000000953674316
    r = math.floor(x + 0.5)
    if abs(x + 0.5 - r) < 1e-12 and r % 2:  # a tie goes to the even neighbour
        r -= 1
    return int(r)


def cam_x(f):  # shot 0 up to frame 210, shot 1 from 211
    return 12.0 * f + (5000.0 if f >= 211 else 0.0)


def henry_x(f):
    return 10.0 * f


def cut_pictures(rate, ver, phase, jitter):
    """(time, camera x, Henry x) of each picture from frame 207.6 to 211.4; ver 0 = v3.61, 1 = v3.62."""
    out = []
    ideal = 207.6 + phase
    pic = 0
    while ideal < 211.4:
        frame = ideal + jitter * (((pic * 7919) % 13) / 6.0 - 1.0)
        i = game_index(frame)
        t = frame - i
        cur_c, nxt_c, cur_h, nxt_h = cam_x(i), cam_x(i + 1), henry_x(i), henry_x(i + 1)
        if i == 210:  # the cut pair
            if ver == 1 or t > 0.0:
                nxt_c = cur_c + (cur_c - cam_x(i - 1))              # the lead block: the old shot's own motion
                nxt_h = cur_h + (cur_h - henry_x(i - 1)) if ver == 1 else cur_h  # v3.61: a 154-channel record stays cur's
        out.append((frame, cur_c + (nxt_c - cur_c) * t, cur_h + (nxt_h - cur_h) * t))
        ideal += 30.0 / rate
        pic += 1
    return out


def flight(rate, fixed, tread=40.0, secs=1.2):
    dt, fwd = 1.0 / rate, 30.0 / rate
    k = fwd * (rate / 30.0 if fixed else 1.0)
    x = draw = 0.0
    ts, pos_l, draw_l = [], [], []
    for i in range(int(secs * rate + 0.5)):
        x += 26.0 * fwd
        pos = 32.0 * math.floor(x / tread)
        pos = min(pos, 32.0 * 14)
        step = dt * (k + 1.0) * STR_SPEED
        gap = pos - draw
        if not abs(gap) < step and not abs(gap) > STR_SNAP:
            draw = draw + step if draw < pos else draw - step
        else:
            draw = pos
        ts.append((i + 1) * dt)
        pos_l.append(pos)
        draw_l.append(draw)
    return ts, pos_l, draw_l


class Panel:
    """A small line chart drawn with PIL: data coordinates mapped into a box."""

    def __init__(self, draw, box, xr, yr, title, xlabel, ylabel):
        self.d, self.box, self.xr, self.yr = draw, box, xr, yr
        x0, y0, x1, y1 = box
        draw.rectangle(box, outline=(90, 90, 90))
        for i, line in enumerate(title.split('|')):  # '|' starts the title's next line
            draw.text((x0, y0 - 34 + 14 * i), line, fill=(20, 20, 20))
        draw.text(((x0 + x1) // 2 - 60, y1 + 18), xlabel, fill=(60, 60, 60))
        draw.text((x0 + 4, y0 + 4), ylabel, fill=(60, 60, 60))
        for k in range(5):  # ticks
            xv = xr[0] + (xr[1] - xr[0]) * k / 4.0
            yv = yr[0] + (yr[1] - yr[0]) * k / 4.0
            draw.text((self.px(xv) - 12, y1 + 4), '%.4g' % xv, fill=(80, 80, 80))
            draw.text((x0 - 44, self.py(yv) - 6), '%.4g' % yv, fill=(80, 80, 80))
        self.legend_y = y0 + 20

    def px(self, x):
        x0, _, x1, _ = self.box
        return x0 + (x - self.xr[0]) / (self.xr[1] - self.xr[0]) * (x1 - x0)

    def py(self, y):
        _, y0, _, y1 = self.box
        return y1 - (y - self.yr[0]) / (self.yr[1] - self.yr[0]) * (y1 - y0)

    def line(self, xs, ys, col, label=None, dots=False, width=2, stepped=False):
        pts = []
        for i, (x, y) in enumerate(zip(xs, ys)):
            if stepped and i:
                pts.append((self.px(x), self.py(ys[i - 1])))
            pts.append((self.px(x), self.py(y)))
        if not dots and len(pts) > 1:
            self.d.line(pts, fill=col, width=width)
        if dots:
            for (x, y) in pts:
                self.d.ellipse((x - 3, y - 3, x + 3, y + 3), fill=col)
        if label:
            x1 = self.box[2]
            self.d.line((x1 - 250, self.legend_y + 6, x1 - 225, self.legend_y + 6), fill=col, width=3)
            self.d.text((x1 - 220, self.legend_y), label, fill=(20, 20, 20))
            self.legend_y += 15

    def hline(self, y, col, text=None):
        self.d.line((self.box[0], self.py(y), self.box[2], self.py(y)), fill=col, width=1)
        if text:
            self.d.text((self.box[0] + 6, self.py(y) - 14), text, fill=(80, 80, 80))

    def vline(self, x, col):
        self.d.line((self.px(x), self.box[1], self.px(x), self.box[3]), fill=col, width=1)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else 'fr362_sheet.png'
    img = Image.new('RGB', (1400, 900), (250, 250, 248))
    d = ImageDraw.Draw(img)
    d.text((20, 10), "SH4 Refined v3.62 FR362: camera cuts and stairs at a high frame rate (drawn from the code's own numbers; "
           "tools/fr362_preview.py)", fill=(0, 0, 0))
    red, blue, green, grey, orange, violet = (192, 57, 43), (36, 113, 163), (30, 132, 73), (110, 110, 110), (230, 126, 34), (125, 60, 152)
    # A1: the old shot's camera off its own path, a phase that puts one picture 0.005 below frame 210
    a1 = Panel(d, (80, 90, 660, 380), (209.4, 211.0), (-60.0, 10.0),
               "A1. The old shot's camera off its own dolly (u) at 120, one picture landing 0.005 below frame 210:|"
               "v3.61 drew the cut pair there at t = -0.005, 1 % of the cut away from the new shot (50 u for a 5000 u cut)",
               'stream frame (the cut at 210 -> 211)', 'u')
    a1.vline(210.0, grey)
    for ver, col, lab in ((0, red, 'v3.61'), (1, blue, 'v3.62')):
        p = [q for q in cut_pictures(120, ver, 0.395, 0.0) if 209.4 <= q[0] and game_index(q[0]) <= 210]  # shot 0's pictures
        a1.line([q[0] for q in p], [q[1] - 12.0 * q[0] for q in p], col, lab)
        a1.line([q[0] for q in p], [q[1] - 12.0 * q[0] for q in p], col, dots=True)
    # A2: Henry (a 154-channel record) walking into the cut
    a2 = Panel(d, (780, 90, 1360, 380), (207.6, 211.0), (2076.0, 2110.0),
               "A2. Henry walking into a cut at 120 (10 u a frame, his record 154 channels):|"
               "v3.61 left records over 128 channels at cur in the lead: he stops for the last 1/30 s",
               'stream frame', 'Henry x (u)')
    for ver, col, lab in ((0, red, 'v3.61: stops'), (1, blue, 'v3.62: led like the rest')):
        p = [q for q in cut_pictures(120, ver, 0.1, 0.0) if q[0] < 211.0]
        a2.line([q[0] for q in p], [q[2] for q in p], col, lab)
        a2.line([q[0] for q in p], [q[2] for q in p], col, dots=True)
    # B1: the drawn height on a run up a flight
    t30, p30, d30 = flight(30, 1)
    b1 = Panel(d, (80, 500, 660, 840), (0.0, 1.2), (0.0, 460.0),
               "B1. A full run up a flight (40 u treads, 624 u/s up): the drawn height (draw_pos.y)|"
               "grey: the collision height; green dots: the 30 Hz game", 'seconds', 'height up (u)')
    b1.line(t30, p30, grey, 'collision height (pos.y)', width=1, stepped=True)
    for col, fixed, lab in ((red, 0, '180, v3.61'), (blue, 1, '180, v3.62')):
        t, p, dd = flight(180, fixed)
        b1.line(t, dd, col, lab)
    b1.line(t30, d30, green, '30 Hz game', dots=True)
    # B2: how far the body trails
    b2 = Panel(d, (780, 500, 1360, 840), (0.0, 1.2), (0.0, 120.0),
               "B2. How far the drawn body trails the steps (u): over 100 u the game snaps it (the pop);|"
               "v3.61 follows at 30 / N of the stock speed while running (420 / 350 / 327 u/s at 60 / 120 / 180)",
               'seconds', 'u')
    b2.hline(STR_SNAP, grey, 'over 100 u: a snap')
    for col, rate, fixed, lab in ((violet, 60, 0, '60, v3.61'), (orange, 120, 0, '120, v3.61'), (red, 180, 0, '180, v3.61'),
                                  (blue, 180, 1, '180, v3.62')):
        t, p, dd = flight(rate, fixed)
        b2.line(t, [a - b for a, b in zip(p, dd)], col, lab, width=1)
    b2.line(t30, [a - b for a, b in zip(p30, d30)], green, '30 Hz game', dots=True)
    img.save(out)
    print('wrote', out)


if __name__ == '__main__':
    main()
