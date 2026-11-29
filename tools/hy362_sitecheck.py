"""v3.62 HY362: byte check of Henry's body sites against the stock exe (SH4Decomp orig/sh4.exe, md5 15a85581).
  python tools/hy362_sitecheck.py [exe]   -> prints each site, its bytes, OK / MISMATCH; exit 1 on a mismatch."""
import hashlib, struct, sys

EXE = sys.argv[1] if len(sys.argv) > 1 else 'sh4.exe'  # a copy of your stock GOG v7 exe
SITES = [  # (va, stock bytes, what) -- the same list as src/hbody.inc kHyNativeSites
    (0x4F34A6, 'e8b5900100', 'stage list loader 0x4F3460: call 0x50C560 (edi = stage)'),
    (0x52E098, 'e8f3480000', 'Room 302 player update: call 0x532990'),
    (0x52D530, 'e99b880000', 'Room 302 player destroy: jmp 0x535DD0'),
    (0x55C794, 'e8a7bcebff', 'ModelDraw 0x55C650: call 0x418440 (bone build)'),
    (0x500A29, 'c744241400009' '6c3', 'eye: mov dword [esp+14h], -300.0'),
    (0x500A4D, 'd80de4795b00', 'bob: fmul [0x5B79E4]'),
    (0x500A53, 'd82564805b00', 'eye: fsub [0x5B8064]'),
    (0x500A65, 'd80de4795b00', 'bob: fmul [0x5B79E4]'),
    (0x500A6B, 'd82564805b00', 'eye: fsub [0x5B8064]'),
    (0x4FFBB3, 'e8c874ffff', 'camera push: call 0x4F7080'),
    (0x5B8064, '00009643', 'constant 300.0 (read, not patched)'),
    (0x5B79E4, '00004040', 'constant 3.0 (read, not patched)'),
]


def main():
    d = open(EXE, 'rb').read()
    print('exe %s md5 %s' % (EXE, hashlib.md5(d).hexdigest()))
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    secs = []
    for i in range(n):
        o = pe + 24 + opt + 40 * i
        vsz, va, rsz, rp = struct.unpack_from('<IIII', d, o + 8)
        secs.append((va, vsz, rp, rsz))

    def rd(a, k):
        a -= 0x400000
        for va, vsz, rp, rsz in secs:
            if va <= a < va + vsz:
                return d[rp + a - va:rp + a - va + k]
        return b''
    bad = 0
    for va, hx, what in SITES:
        want = bytes.fromhex(hx)
        got = rd(va, len(want))
        ok = got == want
        bad += not ok
        print('%08X %-14s %-9s %s' % (va, got.hex(), 'OK' if ok else 'MISMATCH', what))
    # the call targets
    for va, tgt in ((0x4F34A6, 0x50C560), (0x52E098, 0x532990), (0x55C794, 0x418440), (0x4FFBB3, 0x4F7080), (0x52D530, 0x535DD0)):
        b = rd(va, 5)
        t = va + 5 + struct.unpack_from('<i', b, 1)[0]
        print('%08X -> %08X %s' % (va, t, 'OK' if t == tgt else 'MISMATCH'))
        bad += t != tgt
    print('%d mismatch(es)' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
