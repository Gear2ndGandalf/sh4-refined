# v3.113.0 NEW THINGS: the rooms of worlds 2 to 8 and those closed for new enemies -> src\newrooms_table.inc, and the stock
# things' "taken" bits -> test\newthings_stock.h (a check table for the test only). Run: py -3 -B tools\gen_newrooms.py
# --check: write nothing, end with code 1 when a file differs. The exe: SH4_EXE, else the decompilation's copy (read only).
# Only room numbers, bit numbers and counts go into the files: no bytes of the exe.
import collections, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = os.environ.get('SH4_EXE') or 'sh4.exe'  # a copy of your stock GOG v7 exe
b = open(EXE, 'rb').read()
pe = struct.unpack_from('<I', b, 0x3C)[0]
count = struct.unpack_from('<H', b, pe + 6)[0]
first = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
SECTIONS = [struct.unpack_from('<4I', b, first + 40 * i + 8) for i in range(count)]


def u(va):
    for _, rva, size, pos in SECTIONS:
        rva += 0x400000
        if rva <= va < rva + size:
            return struct.unpack_from('<I', b, pos + va - rva)[0]
    sys.exit('gen_newrooms: address %08X is outside the exe' % va)


# the room scripts: 0x6553A4[13] first half, 0x6553D8[13] second half. A word: tag | arguments << 16; F0F0F0F0 ends
rooms = collections.defaultdict(set)   # (world, half) -> rooms
things = []                            # world, room, kind, {command: arguments}
for s in range(26):
    va, world, half, cur, room = u(0x6553A4 + 4 * s), s % 13, s // 13, None, None
    while True:
        w = u(va)
        if w == 0xF0F0F0F0:
            break
        tag, num = w & 0xFFFF, w >> 16
        args = [u(va + 4 + 4 * k) for k in range(num)]
        if tag == 0:
            room, cur = args[0] & 0x7FFF, None
            rooms[world, half].add(room)
        elif tag == 1:
            cur = (world, room, args[0], {})
            things.append(cur)
        elif cur is not None:
            cur[3][tag] = args
        va += 4 + 4 * num


def mode(c):
    for t in (11, 13, 36, 10):
        if t in c:
            return c[t][0]
    return 0


KINDS = {1: 'the Flyer', 0x10: 'Walter', 0x12: 'the helper'}
why = collections.defaultdict(set)
for world, room, kind, c in things:
    if kind != 2 or not 2 <= world <= 8:
        continue
    etype = c.get(7, [-1])[0]
    m = mode(c) & 15
    if etype in KINDS:
        why[world, room].add(KINDS[etype])
    if m == 8:
        why[world, room].add('boss fight')
    elif m:
        why[world, room].add('event enemies (mode %d)' % m)

total = sum(len(rooms[w, 0] | rooms[w, 1]) for w in range(2, 9))
top = max(max(rooms[w, h]) for w in range(2, 9) for h in (0, 1))
if total != 203 or len(why) != 33 or top >= 50:
    sys.exit('gen_newrooms: %d rooms, %d closed, highest room %d: not the exe the plan was made for (203, 33, below 50)' % (total, len(why), top))


def mask(numbers):
    return '0x%013XULL' % sum(1 << n for n in set(numbers))


table = ['// made by tools\\gen_newrooms.py from the stock exe: do not edit by hand',
         '// worlds 2 to 8; bit n = room n. first / second = the room is there on that visit; closed = no new enemies',
         'typedef struct { unsigned long long first, second, closed; } NthRoomRow;',
         '#define NTH_ROOM_COUNT %d' % total,
         '#define NTH_CLOSED_COUNT %d' % len(why)]
for w in range(2, 9):
    for r in sorted(r for s, r in why if s == w):
        table.append('// closed %d:%02d  %s' % (w, r, ', '.join(sorted(why[w, r]))))
table.append('static const NthRoomRow kNthRooms[7] = {')
for w in range(2, 9):
    table.append('    { %s, %s, %s },  // world %d' % (mask(rooms[w, 0]), mask(rooms[w, 1]), mask(r for s, r in why if s == w), w))
table.append('};')

used = set()
for world, room, kind, c in things:
    for t in (27, 37):
        if t in c:
            used.add((world, room, c[t][0] & 0x7FFF))
ours = [x for x in used if 2 <= x[0] <= 8 and (31 <= x[2] <= 38 or 42 <= x[2] <= 49)]
if ours:
    sys.exit('gen_newrooms: stock things use our bits: %s' % sorted(ours))
if any(x[0] == 12 and x[1] == 49 for x in used):
    sys.exit('gen_newrooms: a stock thing lies where the mark is (world 12, room 49)')
stock = ['// made by tools\\gen_newrooms.py from the stock exe: do not edit by hand (for newthings_test.c only)',
         '// every "taken" bit a stock thing of any world names: world, room, bit',
         'static const unsigned char kStockBits[][3] = {']
line = []
for x in sorted(x for x in used if x[0] < 13 and x[1] < 50 and x[2] < 64):
    line.append('{ %d, %d, %d },' % x)
    if len(line) == 8:
        stock.append('    ' + ' '.join(line))
        line = []
if line:
    stock.append('    ' + ' '.join(line))
stock.append('};')

check = '--check' in sys.argv
differ = 0
for path, lines in ((os.path.join(HERE, '..', 'src', 'newrooms_table.inc'), table),
                    (os.path.join(HERE, '..', 'test', 'newthings_stock.h'), stock)):
    text = ('\n'.join(lines) + '\n').encode('ascii')
    if check:
        same = os.path.exists(path) and open(path, 'rb').read() == text
        differ += not same
        print(os.path.basename(path), 'ok' if same else 'DIFFERS')
    else:
        open(path, 'wb').write(text)
print('rooms', total, 'closed', len(why), 'stock bits', len(used))
sys.exit(1 if differ else 0)
