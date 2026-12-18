#!/usr/bin/env python3
"""v3.78 GR378: draws the text dump of test\\graph_dump.c (the geometry of src\\graph_sim.h) to PNG files.

No Pillow needed (it is not installed on this rig): a scanline triangle filler and a PNG writer made of zlib + struct.
It draws what the game would draw: untextured triangles (pixel centres, no anti-aliasing) and labels in perfhud_sim.h's
5 x 7 font (the FONT lines of the dump), over a dark stand-in for the menu backdrop.

  py -3 -I tools\\render_graph.py dump.txt OUTDIR [--parts PARTSDIR] [--zoom 3]

v3.78 S2b: `out\\graph_dump.exe 1 snap > snap.txt` then the same command writes snap_drops_walter.png: the five styles of the
wide panel (440 x 176 units) drawn as the game does at 1080p (factor 2.41, GrToPixels: font pixels as rectangles snapped to
whole pixels), one picture pixel = one screen pixel.

v3.80 G3, table mode: `out\\graph_dump.exe 1 table > table.txt` then the same command draws the preset overview (graph_sim.h GR_TABLE) in
its states (g3_before, g3_armed, g3_after, g3_classic, g3_brutal, g3_generous, g3_old_keys): one picture each (472 x 182 units at the zoom),
and g3_all.png with all of them one under the other, each with its caption.

OUTDIR gets one contact sheet per table (drops_hummer.png, drops_walter.png, item_spawns.png, enemy_spawns.png,
compact_hummer.png: the five styles, each panel at zoom x its size) and tiles_matrix.png. --parts also writes every
panel alone (<sheet>_<style>.png), for looking at one style closely.
"""
import os
import struct
import sys
import zlib

BG = (46, 42, 54)       # stand-in for the menu backdrop under the panel
SHEET_BG = (20, 20, 26)
ORDER = ["bars", "pie", "strip", "tiles", "odds", "table"]


class Canvas:
    def __init__(self, w, h, bg):
        self.w, self.h = w, h
        self.rows = [bytearray(bytes(bg) * w) for _ in range(h)]

    def tri(self, pts, argb):
        a = argb >> 24 & 255
        rgb = bytes((argb >> 16 & 255, argb >> 8 & 255, argb & 255))
        ys = [p[1] for p in pts]
        y0 = max(0, int(-(-(min(ys) - 0.5) // 1)))
        y1 = min(self.h - 1, int((max(ys) - 0.5) // 1))
        edges = []
        for i in range(3):
            (xa, ya), (xb, yb) = pts[i], pts[(i + 1) % 3]
            if ya != yb:
                edges.append((xa, ya, xb, yb) if ya < yb else (xb, yb, xa, ya))
        for y in range(y0, y1 + 1):
            yc = y + 0.5
            xs = [xa + (yc - ya) * (xb - xa) / (yb - ya) for xa, ya, xb, yb in edges if ya <= yc < yb]
            if len(xs) < 2:
                continue
            xl, xr = min(xs), max(xs)
            xs0 = max(0, int(-(-(xl - 0.5) // 1)))
            xs1 = min(self.w, int(-(-(xr - 0.5) // 1)))
            if xs1 <= xs0:
                continue
            row = self.rows[y]
            if a == 255:
                row[xs0 * 3:xs1 * 3] = rgb * (xs1 - xs0)
            else:
                k = a / 255.0
                for x in range(xs0, xs1):
                    j = x * 3
                    row[j] = int(row[j] + (rgb[0] - row[j]) * k + 0.5)
                    row[j + 1] = int(row[j + 1] + (rgb[1] - row[j + 1]) * k + 0.5)
                    row[j + 2] = int(row[j + 2] + (rgb[2] - row[j + 2]) * k + 0.5)

    def rect(self, x0, y0, x1, y1, rgb):
        x0, y0, x1, y1 = max(0, int(x0)), max(0, int(y0)), min(self.w, int(x1)), min(self.h, int(y1))
        if x1 <= x0:
            return
        for y in range(y0, y1):
            self.rows[y][x0 * 3:x1 * 3] = bytes(rgb) * (x1 - x0)

    def text(self, font, s, x, y, px, rgb):
        """s with its top-left at (x, y), px device pixels per font pixel"""
        for ch in s:
            g = font.get(ord(ch.upper()))
            if g:
                for r in range(7):
                    bits = g[r]
                    c = 0
                    while c < 5:
                        if bits & (0x10 >> c):
                            c1 = c
                            while c1 < 5 and bits & (0x10 >> c1):
                                c1 += 1
                            self.rect(x + c * px, y + r * px, x + c1 * px, y + (r + 1) * px, rgb)
                            c = c1
                        else:
                            c += 1
            x += 6 * px

    def blit(self, other, ox, oy):
        for y in range(other.h):
            if 0 <= oy + y < self.h:
                self.rows[oy + y][ox * 3:(ox + other.w) * 3] = other.rows[y]

    def png(self, path):
        raw = b"".join(b"\x00" + bytes(r) for r in self.rows)

        def chunk(t, d):
            c = struct.pack(">I", len(d)) + t + d
            return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)

        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 2, 0, 0, 0)) +
                    chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def parse(path):
    font, cases, cur = {}, [], None
    for line in open(path, encoding="ascii", errors="replace"):
        line = line.rstrip("\n")
        if line.startswith("FONT "):
            p = line.split()
            font[int(p[1])] = [int(v) for v in p[2:9]]
        elif line.startswith("CASE "):
            p = line.split()
            cur = {"sheet": p[1], "style": p[2], "w": int(p[3]), "h": int(p[4]), "tri": [], "lab": [], "end": "", "snap": 0.0}
            cases.append(cur)
        elif line.startswith("SNAP ") and cur:   # v3.78 S2b: the triangles are already pixels at this factor (graph_dump 1 snap)
            cur["snap"] = float(line.split()[1])
        elif line.startswith("T ") and cur:
            p = line.split()
            v = [float(x) for x in p[1:7]]
            cur["tri"].append(([(v[0], v[1]), (v[2], v[3]), (v[4], v[5])], int(p[7], 16)))
        elif line.startswith("L ") and cur:
            p = line.split(" ", 5)
            cur["lab"].append((float(p[1]), float(p[2]), int(p[3]), int(p[4], 16), p[5]))
        elif line.startswith("END") and cur:
            cur["end"] = line
    font.setdefault(39, [0x04, 0x04, 0x08, 0, 0, 0, 0])   # the apostrophe: not in perfhud's font yet; drawn so the pictures are right
    return font, cases


def render(font, case, zoom):
    if case["snap"]:   # the game's draw at the factor: no extra zoom, the triangles (text rectangles included) are in pixels
        cv = Canvas(int(case["w"] * case["snap"] + 0.999), int(case["h"] * case["snap"] + 0.999), BG)
        for pts, c in case["tri"]:
            cv.tri(pts, c)
        return cv
    cv = Canvas(int(case["w"] * zoom), int(case["h"] * zoom), BG)
    for pts, c in case["tri"]:
        cv.tri([(x * zoom, y * zoom) for x, y in pts], c)
    for x, y, u, c, s in case["lab"]:
        cv.text(font, s, x * zoom, y * zoom, u * zoom, (c >> 16 & 255, c >> 8 & 255, c & 255))
    return cv


def main():
    a = sys.argv[1:]
    zoom, parts = 3, None
    if "--zoom" in a:
        i = a.index("--zoom")
        zoom = int(a[i + 1])
        del a[i:i + 2]
    if "--parts" in a:
        i = a.index("--parts")
        parts = a[i + 1]
        del a[i:i + 2]
        os.makedirs(parts, exist_ok=True)
    if len(a) != 2:
        print(__doc__)
        return 2
    font, cases = parse(a[0])
    os.makedirs(a[1], exist_ok=True)
    sheets = {}
    for c in cases:
        sheets.setdefault(c["sheet"], []).append(c)
    for name, cs in sheets.items():
        cs.sort(key=lambda c: ORDER.index(c["style"]) if c["style"] in ORDER else 9)
        imgs = [render(font, c, zoom) for c in cs]
        if parts:
            for c, im in zip(cs, imgs):
                im.png(os.path.join(parts, "%s_%s.png" % (name, c["style"])))
        if len(imgs) == 1:
            sheet = imgs[0]
        else:   # 3 panels a row (compact ones: all in one row), a caption over each
            per = 5 if cs[0]["w"] < 200 else 1 if cs[0]["w"] == 440 or cs[0]["style"] == "table" else 3
            if cs[0]["snap"]:
                per = 2   # v3.78 S2b: the snapped panels are 1061 x 425 px: two columns   # compact: a row; wide (440 x 176): stacked
            m, cap = 14, 22
            pw, ph = imgs[0].w, imgs[0].h
            nr = (len(imgs) + per - 1) // per
            sheet = Canvas(m + per * (pw + m), m + nr * (ph + cap + m), SHEET_BG)
            for i, (c, im) in enumerate(zip(cs, imgs)):
                ox, oy = m + (i % per) * (pw + m), m + (i // per) * (ph + cap + m)
                sheet.text(font, "%s: %s" % (name.replace("_", " "), c["style"]), ox, oy, 3, (200, 200, 120))
                sheet.blit(im, ox, oy + cap)
        sheet.png(os.path.join(a[1], name + ".png"))
        print("%s.png %dx%d (%s)" % (name, sheet.w, sheet.h, ", ".join(c["end"] for c in cs)[:120]))
    tbl = [c for c in cases if c["style"] == "table"]   # v3.80 G3: every table state on one sheet
    if len(tbl) > 1:
        m, cap = 14, 22
        pw, ph = int(tbl[0]["w"] * zoom), int(tbl[0]["h"] * zoom)
        sheet = Canvas(m * 2 + pw, m + len(tbl) * (ph + cap + m), SHEET_BG)
        for i, c in enumerate(tbl):
            oy = m + i * (ph + cap + m)
            sheet.text(font, c["sheet"].replace("_", " "), m, oy, 3, (200, 200, 120))
            sheet.blit(render(font, c, zoom), m, oy + cap)
        sheet.png(os.path.join(a[1], "g3_all.png"))
        print("g3_all.png %dx%d" % (sheet.w, sheet.h))
    return 0


if __name__ == "__main__":
    sys.exit(main())
