r"""sndrand_table.py: v3.106.0 SFX: what the decompilation's cheat table does with the list of sounds, for test\sndrand_test.c.
Runs the table's own lua (dice, shuffle and sounds, cut from cheat_table\lua\random.lua, read only) over the exe's list and writes sndrand_table.txt:
  K row set 0      the set (its first row) in which the table shuffles that row
  D row from seed  three of its deals, "everything" and "enemies and world" in turn
Usage: py sndrand_table.py [SH4Decomp folder]      needs lupa (any lua from 5.3 on)"""
import os, re, struct, sys
try: from lupa import lua54 as lupa
except ImportError: import lupa
R = sys.argv[1] if len(sys.argv) > 1 else 'SH4Decomp'
d = open(os.path.join(R, 'orig', 'sh4.exe'), 'rb').read(); pe = struct.unpack_from('<I', d, 0x3C)[0]; sec = []
for i in range(struct.unpack_from('<H', d, pe + 6)[0]): sec.append(struct.unpack_from('<IIII', d, pe + 24 + struct.unpack_from('<H', d, pe + 20)[0] + 40 * i + 8))
def u32(a):
    for vs, va, rs, ro in sec:
        if va <= a - 0x400000 < va + rs: return struct.unpack_from('<I', d, ro + a - 0x400000 - va)[0]
t = open(os.path.join(R, 'cheat_table', 'lua', 'random.lua'), encoding='utf-8').read()
def cut(name): m = re.search(r'^local function %s\(.*?^end\n' % name, t, re.S | re.M); return m.group(0)
head = re.search(r'^local SOUNDS, ROW, ROWS, GROUPS = .*$', t, re.M).group(0)
lua = lupa.LuaRuntime(); lua.globals().readInteger = u32
f = lua.execute('local seed\n%s\n%s%slocal real, note = shuffle, {}\nshuffle = function(l, r) note[#note + 1] = {table.unpack(l)}; return real(l, r) end\n%s'
                'return function(s, all) seed = s; note = {}; return sounds(all), note end' % (head, cut('dice'), cut('shuffle'), cut('sounds')))
o = []; _, sets = f(1, True)
for l in sets.values(): o += ['K %d %d 0' % (r, l[1]) for r in l.values()]
assert len(o) == 369, len(o)
for seed, every in ((1, True), (4711, False), (123456, True), (99, False)):
    out, _ = f(seed, every); o += ['D %d %d %d' % (r, out[r], seed) for r in range(369)]
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sndrand_table.txt'), 'w', newline='\n').write('\n'.join(o) + '\n'); print(len(sets), 'sets,', len(o), 'lines')
