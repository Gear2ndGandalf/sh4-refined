r"""make_playas_standin.py: v3.92 PASA: turns test\out\playas_standin.dll (test\playas_standin.c) into stand-in playas.dat files, interface 1.
usage: py -3 -I make_playas_standin.py <standin.dll> <stock sh4.exe, read only> <out folder>
Writes standin.dat (four beings) and standin0.dat (no being: count 0). The stock bytes of the places are read from the exe, none stand here."""
import hashlib, os, struct, sys, zlib

dll, exe, out = sys.argv[1:4]
d, e = open(dll, 'rb').read(), open(exe, 'rb').read()
u32 = lambda b, o: struct.unpack_from('<I', b, o)[0]
u16 = lambda b, o: struct.unpack_from('<H', b, o)[0]


def sections(b):
    pe = u32(b, 0x3C)
    at = pe + 24 + u16(b, pe + 20)
    return [(b[at + 40 * i:at + 40 * i + 8].rstrip(b'\0'),) + struct.unpack_from('<4I', b, at + 40 * i + 8) for i in range(u16(b, pe + 6))]


# ---- the block: the dll's sections as they lie in memory, from the first one on
pe = u32(d, 0x3C)
base, secs = u32(d, pe + 24 + 28), sections(d)
LOW = secs[0][2]
keep = [s for s in secs if s[0] not in (b'.reloc', b'.edata')]
mem = max(s[2] + s[1] for s in keep) - LOW
img = bytearray(max(s[2] + s[3] for s in secs))
for nm, vs, va, rs, rp in secs:
    img[va:va + rs] = d[rp:rp + rs]
fix = []
o, end = u32(d, pe + 24 + 96 + 8 * 5), u32(d, pe + 24 + 96 + 8 * 5 + 4)
end += o
while o < end:                                   # its own addresses: the linker's list
    page, size = u32(img, o), u32(img, o + 4)
    for k in range(8, size, 2):
        w = u16(img, o + k)
        if w >> 12 == 3 and page + (w & 0xFFF) - LOW < mem:
            p = page + (w & 0xFFF)
            struct.pack_into('<I', img, p, u32(img, p) - base - LOW)
            fix.append(p - LOW)
    o += size
MARK, p, dist = b'DIST\x1a\x2b\x3c\x4d', 0, 0
while (p := img.find(MARK, p + 1)) >= 0:         # its ways into the game: made distances for load address 0
    q = p - 4
    struct.pack_into('<I', img, q, (u32(img, q) - (q - LOW + 4)) & 0xFFFFFFFF)
    fix.append(q - LOW | 0x80000000)
    dist += 1
assert dist == 2 and len(fix) > 20, (dist, len(fix))
code = bytes(img[LOW:LOW + mem]).rstrip(b'\0')
code += b'\0' * (-len(code) % 4)
mem = (mem + 3 & ~3) + 64                        # a rest that is not in the file

x = u32(d, pe + 24 + 96)                         # names -> block offsets
names = {}
for i in range(u32(img, x + 24)):
    n = u32(img, u32(img, x + 32) + 4 * i)
    nm = bytes(img[n:img.index(b'\0', n)]).decode().lstrip('_')
    names[nm] = u32(img, u32(img, x + 28) + 4 * u16(img, u32(img, x + 36) + 2 * i)) - LOW

texts = bytearray(b'\0')


def text(s):
    at = texts.find(b'\0' + s.encode() + b'\0')
    if at >= 0:
        return at + 1
    texts.extend(s.encode() + b'\0')
    return len(texts) - len(s) - 1


ENT = [('play', 0x120), ('PlayFrame', 0), ('RideInput', 0), ('WallPlace', 0), ('SpawnAndrew', 0), ('SpawnGone', 0), ('FilesLetGo', 0), ('SpawnWallMan', 0),
       ('SpawnStool', 0), ('SpawnWheelchair', 0), ('gPartyWeapon', 4), ('gPartyCurse', 4), ('gPartyLift', 4), ('gFade', 64), ('gPadButtons', 56), ('gPadCells', 52),
       ('PlayAbort', 0), ('PlayIdle', 0)]
entries = b''.join(struct.pack('<4I', i + 1, names[n], size, text(n)) for i, (n, size) in enumerate(ENT))

ex = sections(e)[0]                              # .text; the others by their own section
PLACES = {0: [(0x43ED75, 1, 5), (0x44F5AE, 0, 7), (0x4509E0, 1, 6), (0x450A70, 1, 5), (0x462895, 1, 6), (0x462963, 0, 5), (0x4BFD4F, 0, 7), (0x4DEA93, 0, 5),
              (0x4DF398, 0, 5), (0x4F079D, 0, 5), (0x52C466, 0, 5), (0x530214, 0, 5), (0x534B2E, 0, 5), (0x5352E0, 0, 5), (0x535760, 1, 6), (0x53E9F0, 1, 6),
              (0x53ED20, 1, 6), (0x542474, 0, 5), (0x554417, 1, 5), (0x56C9B0, 1, 5)],
          3: [(0x615574, 2, 4), (0x615578, 2, 4)], 12: [(0x4B7A46, 0, 7)], 20: [(0x44AE35, 0, 5), (0x44AF8C, 0, 5)],
          30: [(0x478758, 0, 7), (0x47A3F1, 0, 7), (0x47AB09, 0, 7), (0x47AB39, 0, 7), (0x47AFF5, 0, 7), (0x47B124, 0, 7), (0x47DBA0, 1, 7), (0x56B240, 1, 5)],
          31: [(0x616944, 2, 4)], 32: [(0x5437A0, 1, 5)]}  # v3.92 MAKE: the helpers for making Andrew and a second Gum Head


def stock(va, n):
    for nm, vs, sva, rs, rp in sections(e):
        if sva <= va - 0x400000 < sva + rs:
            return e[rp + va - 0x400000 - sva:][:n]
    raise SystemExit('%X is not in the exe file' % va)


def places(groups):
    out_ = b''
    for g, va, how, n in [(g, *x) for g, l in PLACES.items() if g in groups for x in l]:
        ride = va == 0x534B2E
        out_ += struct.pack('<IHBBI8sIII', va, g, how, n, names['RideInput' if ride else 'HookAny'], stock(va, n).ljust(8, b'\0'), names['gInput'] if ride else 0,
                             text('%X' % va), 0)
    return out_


hooks = places((0, 3, 12, 20))


MAKE = {14: [30, 32], 7: [31]}  # v3.92 MAKE: kind -> the groups it is made with
CAM = {}  # v3.92 PASB: kind -> its two camera factors


def build(kinds, path, maker=0):
    hooks = places(PLACES) if maker else globals()['hooks']
    body, at = bytearray(), {}

    def put(key, b):
        body.extend(b'\0' * (-len(body) % 4))
        at[key] = 0x80 + len(body)
        body.extend(b)
    put('code', code)
    put('fix', b''.join(struct.pack('<I', f) for f in sorted(fix, key=lambda v: v & 0x7FFFFFFF)))
    put('ent', entries)
    put('hook', hooks)
    recs = b''
    for i, (kind, flags, groups, looks, attacks, ways) in enumerate(kinds):
        put('l%d' % i, b''.join(struct.pack('<I', text(t)) for t in looks))
        put('a%d' % i, b''.join(struct.pack('<IBBH', text(t), r, r2, 0) for t, r, r2 in attacks))
        put('w%d' % i, b''.join(struct.pack('<I', text(t)) for t in ways))
        recs += struct.pack('<HHI4s4sHHffIBBHIII16x', kind, len(looks), flags, bytes(groups).ljust(4, b'\xff'), bytes(MAKE.get(kind, []) if maker else []).ljust(4, b'\xff'), 100, 2500, *CAM.get(kind, (0.8, 0.56)), at['l%d' % i], len(attacks),
                            len(ways), 0, at['a%d' % i], at['w%d' % i], 0x1FC)
    put('kind', recs)
    put('text', bytes(texts))
    body.extend(b'\0' * (-len(body) % 4))
    head = struct.pack('<5I', 0x41504853, 1, 0x80, 0x80 + len(body), zlib.crc32(body)) + struct.pack('<I', 2026010101) + hashlib.md5(e).digest()
    head += struct.pack('<4I', zlib.crc32(e[ex[4]:ex[4] + ex[3]]), at['code'], len(code), mem)
    head += struct.pack('<10I', at['fix'], len(fix), at['ent'], len(ENT), at['hook'], len(hooks) // 32, at['kind'], len(kinds), at['text'], len(texts))
    head += struct.pack('<I', 0x120)
    head += struct.pack('<I', zlib.crc32(head))  # v3.92 MAKE (F1): the header's own
    open(path, 'wb').write(head.ljust(0x80, b'\0') + body)
    print('%s: %d bytes, block %d in memory, %d own addresses, %d ways into the game, %d places, %d beings' % (
        os.path.basename(path), 0x80 + len(body), mem, len(fix) - dist, dist, len(hooks) // 32, len(kinds)))


KINDS = [(10, 0, [], ['Test Dog', 'Test Dog Two'], [('Leap', 0, 255), ('Bite', 1, 255), ('Charge', 2, 3)], ['walk', 'trot']),
         (12, 3, [12], ['Test Victim'], [('Lunge', 0, 255)], ['float']),
         (3, 1, [3], ['Test Hummer'], [], []),
         (20, 0x40, [20], ['Companion Eileen'], [('Strike', 0, 255)], [])]
build(KINDS, os.path.join(out, 'standin.dat'))
build([], os.path.join(out, 'standin0.dat'))
build([(k, f, [], ['Made %d%s' % (k, c) for c in 'AB'[:n]], [('Blow (near)', 0, 255), ('Second blow', 1, 3)], ['walk']) for k, f, n in
       ((10, 0, 2), (14, 3, 1), (7, 0, 2), (5, 8, 1), (2, 0x20, 2), (6, 0x10, 1))] + [KINDS[3]], os.path.join(out, 'standinM.dat'), 1)  # v3.92 MAKE
# v3.92 PASB: a table of 17 kinds for the page (test\\playas_page_test.c): every flag, 1 to 5 looks, 0 to 9 attacks, 0 to 6 ways, long names
CAM = {1: (1.0, 1.0), 3: (0.84, 0.04), 7: (0.76, 0.04), 10: (0.8, 0.56), 12: (1.24, 1.26)}
FLAGS = [0, 2, 1, 4, 8, 0x10, 5, 0x20, 0x80, 0, 0x0A, 3, 0x30, 0x81, 0x3F]
WAYS = ['walk', 'trot', 'run', 'crawl on all fours', 'swim', 'creep along the wall']
K17 = [(k, FLAGS[k - 1], [g for g in (3, 12) if g == k], ['Stand-in %d%s' % (k, 'ABCDE'[j]) for j in range(1 + k % 5)],
        [('Attack %d' % a, a, 255) for a in range(0 if k == 9 else (k * 3) % 10)], WAYS[:k % 7]) for k in range(1, 16)]
K17[4] = K17[4][:3] + (['', '', '', 'Stand-in 5D'],) + K17[4][4:]              # an empty name = there is no such look
K17[8] = K17[8][:3] + (['Stand-in 9A', '', '', 'Stand-in 9D'],) + K17[8][4:]
K17[6] = K17[6][:5] + (['Fly', 'Way of moving 2', 'Hang down'],)        # names that say nothing are left out
K17 += [(20, 0x40, [20], ['Companion Eileen'], [('Strike', 0, 255)], ['walk']), (21, 0x40, [], ['A being with a name of forty letters...'], [], [])]
build(K17, os.path.join(out, 'standin17.dat'))
