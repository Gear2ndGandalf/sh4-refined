# v3.110.0 EDITOR E2: the editor's names -> src\ednames_table.inc. Run: py -3 -B tools\gen_ednames.py
# Sources: src\items_table.inc (items) and src\rooms_table.inc (rooms, for "Door to ..."), both Refined's own.
# Optional: a further names file, tools\ednames_extra.json (absent = nothing is added):
#   { "items": { "<item number>": "name" }, "objects": { "<key>": "name" } }
#   key = stage * 1000000 + room * 1000 + 500 in a second half's own list + object number (EdThing.key)
# Only names we may release belong in it. An item of items_table.inc keeps its name.
# Enemy names are not here: they are in src\edlist_sim.h, spelled as the randomizer pages spell them.
import json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'src')
EXTRA = os.path.join(HERE, 'ednames_extra.json')
extra = json.load(open(EXTRA, encoding='utf-8')) if os.path.exists(EXTRA) else {}

# ---- items
items = {}
for m in re.finditer(r'\{ (0x[0-9A-Fa-f]+), "[^"]*", \d, "([^"]*)" \}', open(os.path.join(SRC, 'items_table.inc'), encoding='latin1').read()):
    items[int(m[1], 16)] = m[2]
ours = len(items)
for k, name in extra.get('items', {}).items():
    if 0 < int(k) < 256:
        items.setdefault(int(k), name)

# ---- rooms: the words behind "Door to "
PROPER = ('Wish', 'Toluca', 'Mother', 'Jasper', 'Eileen', 'Walter', 'Henry')
def phrase(n):
    low = n[0].lower() + n[1:]
    if re.match(r"^[A-Z][a-z]+'s ", n) or n.startswith('Mother Stone') or ':' in n:
        return n                                          # a name of its own, no article
    if n.startswith('Behind the door '):
        return 'the room behind door ' + n.split()[-1]
    if re.match(r'^(Generator room|Stairs|Passage) \d+$', n):
        return low                                        # a number behind it, no article
    if n.startswith('Inside '):
        return low
    if n.startswith('Wish') or n.startswith('Toluca'):
        return 'the ' + n
    if re.match(r'^(Platform [AB]|Room \d+|Forest path \d+|Train car \d+)', n):
        return low                                        # a label, no article
    if n.startswith(PROPER):
        return n
    if re.match(r'^Under ', n):
        return low
    return 'the ' + low
rooms = {}
for m in re.finditer(r'\{ (\d+), (\d+), 0x[0-9A-F]+, \d, \{[^}]*\}, [^,]*, "((?:[^"\\]|\\.)*)" \}',
                     open(os.path.join(SRC, 'rooms_table.inc'), encoding='latin1').read()):
    rooms[int(m[1]), int(m[2])] = phrase(m[3].replace('\\"', '"'))

# ---- names of single things, only from the further names file
objs = {int(k): v for k, v in extra.get('objects', {}).items()}

def cstr(s):
    s.encode('ascii')
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
with open(os.path.join(SRC, 'ednames_table.inc'), 'w', encoding='ascii', newline='\n') as f:
    f.write('// v3.110.0 EDITOR E2: made by tools\\gen_ednames.py: do not edit by hand\n')
    f.write('typedef struct { unsigned char id; const char *name; } EdItemName;\n')
    f.write('static const EdItemName kEdItemNames[] = {\n')
    for k in sorted(items):
        f.write('    { 0x%02X, %s },\n' % (k, cstr(items[k])))
    f.write('};\ntypedef struct { unsigned char stage, room; const char *to; } EdRoomName;\n')
    f.write('static const EdRoomName kEdRoomNames[] = {\n')
    for k in sorted(rooms):
        f.write('    { %d, %d, %s },\n' % (k[0], k[1], cstr(rooms[k])))
    f.write('};\ntypedef struct { unsigned key; const char *name; } EdObjName;\n')
    f.write('static const EdObjName kEdObjNames[] = {  // ascending keys; the last one ends the list\n')
    for k in sorted(objs):
        f.write('    { %du, %s },\n' % (k, cstr(objs[k])))
    f.write('    { 0xFFFFFFFFu, 0 },\n};\n')
print('items', len(items), '(items_table.inc', ours, ', further names file', len(items) - ours, ') rooms', len(rooms), 'single things', len(objs))
print('longest door name', 8 + max(len(v) for v in rooms.values()))
if '-v' in sys.argv:
    print(' | '.join(rooms[k] for k in sorted(rooms)))
