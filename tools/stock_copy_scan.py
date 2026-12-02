r"""v3.64 HS364: find copies of the stock exe's bytes in the source, the tests and the tools (and any binary file).

usage: python -I tools\stock_copy_scan.py [--exe <stock sh4.exe>] [--min N] <folder or file> [...]
Reads every file and turns its text into byte streams five ways, each in file order: 0xNN / \xNN byte tokens, runs of
hex pairs ("D94424.." or "D9 44 24 .."), 0xNNNN words and 0xNNNNNNNN dwords (little-endian, as the compiler stores
them), and decimal numbers (as int8 / int16 / int32 / float32); the raw file bytes too. Any run of N (default 63) or
more bytes that equals the stock exe somewhere is printed as HIT with its file offset and exe offset; exit 1 on a hit.
Runs of 40 .. N-1 bytes are printed as "near" (not an error). A stock-byte check written as a length + hash (as
src\stockhash_sim.h) holds no exe bytes and is not found. Byte checks by address (Site { 0xVA, { bytes }, n }) are
also put together: neighbouring checks of one file that spell N+ stock bytes in a row are a HIT. A file the public tree
leaves out (LOCAL_ONLY) is printed as "local". The release check (staging\github_release leak check) covers the dll.
"""
import os, re, struct, sys

EXE = os.environ.get('SH4_EXE', 'sh4.exe')  # a copy of your stock GOG v7 exe
args, paths, MIN = sys.argv[1:], [], 63
i = 0
while i < len(args):
    if args[i] == '--exe':
        EXE = args[i + 1]; i += 2
    elif args[i] == '--min':
        MIN = int(args[i + 1]); i += 2
    else:
        paths.append(args[i]); i += 1
exe = open(EXE, 'rb').read()
W = 24                       # window: every copy of 40+ bytes holds a 16-aligned exe window of 24 bytes
chunks = {}
for o in range(0, len(exe) - W + 1, 16):
    c = exe[o:o + W]
    if len(set(c)) >= 8:     # skip padding / tables of one value (they are no code or data worth hiding)
        chunks.setdefault(c, o)

RX_BYTE = re.compile(rb'(?:0x|\\x)([0-9A-Fa-f]{2})(?![0-9A-Fa-f])')
RX_PAIRS = re.compile(rb'(?<![0-9A-Za-z])(?:[0-9A-Fa-f]{2} ?){20,}(?![0-9A-Za-z])')
RX_WORD = re.compile(rb'0x([0-9A-Fa-f]{4})(?![0-9A-Fa-f])')
RX_DWORD = re.compile(rb'0x([0-9A-Fa-f]{8})(?![0-9A-Fa-f])')
RX_NUM = re.compile(rb'(?<![0-9A-Za-z_.])-?(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?f?(?![0-9A-Za-z_.])')


def streams(data):
    """(name, bytes) pairs: each a byte stream with no file offsets kept (the hit is found again by its bytes)."""
    yield 'raw', data
    yield '0xNN', bytes(int(m.group(1), 16) for m in RX_BYTE.finditer(data))
    yield 'hexpairs', b''.join(bytes.fromhex(m.group(0).replace(b' ', b'').decode()) for m in RX_PAIRS.finditer(data))
    yield '0xNNNN', b''.join(struct.pack('<H', int(m.group(1), 16)) for m in RX_WORD.finditer(data))
    yield '0xNNNNNNNN', b''.join(struct.pack('<I', int(m.group(1), 16)) for m in RX_DWORD.finditer(data))
    nums = [m.group(0).rstrip(b'fF') for m in RX_NUM.finditer(data)]
    ints = [int(n) for n in nums if re.fullmatch(rb'-?\d+', n)]
    yield 'int8', bytes(v & 255 for v in ints if -128 <= v <= 255)
    yield 'int16', b''.join(struct.pack('<H', v & 0xFFFF) for v in ints if -32768 <= v <= 65535)
    yield 'int32', b''.join(struct.pack('<I', v & 0xFFFFFFFF) for v in ints if -2 ** 31 <= v < 2 ** 32)
    fl = []
    for n in nums:
        try:
            fl.append(struct.pack('<f', float(n)))
        except (ValueError, OverflowError):
            pass
    yield 'float32', b''.join(fl)


def copies(s):
    """every maximal run of s that equals the exe and holds a window (start in s, length, exe offset)"""
    out, off, n = [], 0, len(s)
    while off <= n - W:
        e = chunks.get(s[off:off + W])
        if e is None:
            off += 1
            continue
        a = 0
        while off - a > 0 and e - a > 0 and s[off - a - 1] == exe[e - a - 1]:
            a += 1
        b = W
        while off + b < n and e + b < len(exe) and s[off + b] == exe[e + b]:
            b += 1
        out.append((off - a, a + b, e - a))
        off += b
    return out


def files():
    for p in paths:
        if os.path.isfile(p):
            yield p
        for d, dirs, fs in os.walk(p):
            dirs[:] = [x for x in dirs if x not in ('.git', '__pycache__') and not x.startswith('out')]
            for f in fs:
                yield os.path.join(d, f)


# ---------------------------------------------------------------- byte checks by address (Site { va, { bytes }, n } ...)
# Short checks of neighbouring addresses spell the stock code too when put together: every `0xVA ... { 0xNN, .. }` /
# `(0xVA ...) "\xNN.."` pair whose bytes are the exe's at VA marks those bytes; a run of MIN+ marked bytes in one file
# is a HIT (in all files together: printed as "joined", not an error: no one file holds them).
pe = struct.unpack_from('<I', exe, 0x3C)[0]
SECS = []
for k in range(struct.unpack_from('<H', exe, pe + 6)[0]):
    s = pe + 24 + struct.unpack_from('<H', exe, pe + 20)[0] + 40 * k
    vs, va, rs, rp = struct.unpack_from('<IIII', exe, s + 8)
    SECS.append((0x400000 + va, max(vs, rs), rp, rs))


def at_va(va, n):
    for base, size, rp, rs in SECS:
        if base <= va and va + n <= base + min(size, rs):
            return exe[rp + va - base:rp + va - base + n]
    return None


RX_SITE = re.compile(rb'0x([0-9A-Fa-f]{6,8})[uUlL]*\s*,\s*\{((?:\s*0x[0-9A-Fa-f]{2}\s*,?)+)\s*\}')
RX_SITE_STR = re.compile(rb'0x([0-9A-Fa-f]{6,8})[uUlL]*[^;"\n]{0,80}?"((?:\\x[0-9A-Fa-f]{2})+)"')


def marked(data):
    out = set()
    for rx in (RX_SITE, RX_SITE_STR):
        for m in rx.finditer(data):
            va = int(m.group(1), 16)
            b = bytes(int(h, 16) for h in re.findall(rb'(?:0x|\\x)([0-9A-Fa-f]{2})', m.group(2)))
            if b and at_va(va, len(b)) == b:
                out.update(range(va, va + len(b)))
    return out


def runs(vas):
    out, v = [], sorted(vas)
    k = 0
    while k < len(v):
        j = k
        while j + 1 < len(v) and v[j + 1] == v[j] + 1:
            j += 1
        out.append((v[k], v[j] - v[k] + 1))
        k = j + 1
    return out


# files the public tree leaves out (staging\github_release assemble's SKIP_FILES): printed as "local", not a hit
LOCAL_ONLY = {os.path.normcase(os.path.join('test', 'inventory_rdata.h'))}  # the exe's item tables, made by inv337_gen.py


def local_only(f):
    return any(os.path.normcase(f).endswith(x) for x in LOCAL_ONLY)


hits = near = n = 0
every = set()
for f in files():
    if f.lower().endswith(('.c', '.h', '.inc', '.py', '.cea', '.txt', '.md')):
        m = marked(open(f, 'rb').read())
        every |= m
        for va, ln in runs(m):
            if ln >= 40:
                hits += ln >= MIN
                near += ln < MIN
                print('%s %s [sites] %08X..%08X: %d checked bytes in a row' % ('HIT ' if ln >= MIN else 'near', f, va, va + ln - 1, ln))
for va, ln in runs(every):
    if ln >= MIN:
        print('joined (all files) %08X..%08X: %d checked bytes in a row' % (va, va + ln - 1, ln))
for f in files():
    data = open(f, 'rb').read()
    n += 1
    for kind, s in streams(data):
        if kind == 'raw' and f.lower().endswith(('.exe', '.dll', '.obj', '.lib', '.pdb', '.res', '.ilk', '.exp')):
            continue  # build products: check them with the release leak check (it knows the CRT the dll links)
        for at, ln, e in copies(s):
            run = s[at:at + ln]
            if ln < 40 or all(run[k + 1] == (run[k] + 1) & 255 for k in range(ln - 1)):
                continue  # short, or a count 01 02 03 .. (export ordinals, tables): no copy of anything
            tag = 'near' if ln < MIN else 'local (not public)' if local_only(f) else 'HIT '
            hits += tag == 'HIT '
            near += ln < MIN
            print('%s %s [%s] at %d: %d bytes = exe file 0x%X: %s' % (tag, f, kind, at, ln, e, s[at:at + 24].hex()))
print('files: %d, hits (%d+ bytes): %d, near (40..%d): %d' % (n, MIN, hits, MIN - 1, near))
sys.exit(1 if hits else 0)
