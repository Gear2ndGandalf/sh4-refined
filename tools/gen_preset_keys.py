r"""v3.73.0 U3 (CONTRACT_P3P4 4.2): writes src\preset_keys.h and src\preset_keys.txt, the whitelist of the ini keys a preset
may carry, from the `ini=` of every row of staging\options_layout\tools\layout_data.py (read, never edited).

Usage: py -3 tools\gen_preset_keys.py            write both files
       py -3 tools\gen_preset_keys.py --check    build in memory, check every rule of 4.2 step 7, check that the files on
                                                 disk are what the build gives; exit 1 on any broken rule
       py -3 tools\gen_preset_keys.py --layout DIR   read DIR\layout_data.py (as gen_ol_words.py)

An `ini=` text this script cannot parse stops it with the row named (never skipped). The forms it knows:
  "[Sect] Key"                        one key
  "[Sect] Key / Key2 / Key3"          several keys of one section (each takes the row's values)
  "[Sect] Key (note)"                 the parenthesis is dropped (hidden keys, notes); it may carry a numeric range
                                      ("0-1000 step 25", "0.02-0.3", "0..100, ...") and "also ..." words
  "A; B", "A + B"                     two pieces, each parsed on its own
  "cfg+0x.." / "cfg ..."              the game's own config byte: no key
  "dgVoodoo.conf ..."                 another file: no key
  "Word" (a bare name after a key)    a key of the previous piece's section (e.g. "+ DeviceName")
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT_H = os.path.join(ROOT, 'src', 'preset_keys.h')
OUT_TXT = os.path.join(ROOT, 'src', 'preset_keys.txt')
# v3.74 PACKS374 (PACKS374_SPEC.md Amendment A3): the package's whitelist for Content Manager: the same lines with # notes on top
OUT_TOOLS = os.path.join(ROOT, 'tools', 'preset_keys.txt')
TOOLS_HEAD = ('# SH4 Refined: the Options settings a pack\'s settings.ini (and a preset file) may carry, one "[Section] Key" per line.\r\n'
              '# Generated from the game\'s own key table (tools\\gen_preset_keys.py; test\\preset_sim_test.c checks they agree).\r\n'
              '# Any other key in settings.ini is skipped (window size / monitor, key binds, save banks and the log are never applied).\r\n')
SRC = os.path.join(ROOT, 'src')

sys.dont_write_bytecode = True


def find_layout():
    if '--layout' in sys.argv[1:]:
        i = sys.argv.index('--layout')
        p = os.path.abspath(sys.argv[i + 1]) if i + 1 < len(sys.argv) else ''
        if not os.path.isfile(os.path.join(p, 'layout_data.py')):
            raise SystemExit('--layout: no layout_data.py in %r' % p)
        return p
    d = ROOT
    for _ in range(6):
        p = os.path.join(d, 'staging', 'options_layout', 'tools')
        if os.path.isfile(os.path.join(p, 'layout_data.py')):
            return p
        d = os.path.dirname(d)
    raise SystemExit('layout_data.py not found above ' + ROOT)


sys.path.insert(0, find_layout())
import layout_data as LD  # noqa: E402

WEIGHT_SECTIONS = {'randomizeritems', 'randomizerenemies', 'supplyweights'}
DENY_SECTIONS = {'custom', 'savebanks'}  # v3.75 B1-02: save banks (kept equal to preset_sim.h PsDenied)
DENY_KEYS = {('log', 'level'), ('textures', 'folder'), ('window', 'monitor'), ('window', 'monitorname'), ('window', 'monitorpath'),
             ('sound', 'device'), ('sound', 'devicename'),
             ('options', 'menuwords'),  # v3.95.0 LOAD: Menu Words, the player's language
             ('interface', 'titlemenu'),  # v3.112.0: Title Menu
             ('gameplay', 'eileenregen')}  # v3.117.0 REGEN: Eileen's Regen (Auto = Playable Eileen's own ini)
# v3.80 L0: the four graph-style keys are the player's own view: a preset or pack never carries them (LAYOUT_380 section 4; v3.79's list
# had none), so the rows that own them (Enemy Drops, Item Rarity, Item Spawns, Enemy Spawns) do not whitelist them
SKIP_KEYS = {('randomizer', 'graphdrops'), ('randomizer', 'graphrarity'), ('randomizer', 'graphitems'), ('randomizer', 'graphenemies')}
# v3.86 U6: [HUD] is read again when the ini changes (hudset.inc HudSetIniReread), so a preset's HUD shows at once
LIVE_SECTIONS = {'hud', 'hdpictures', 'items', 'randomizer', 'randomizeritems', 'randomizerenemies', 'supplyweights', 'droptable', 'droprarity'}
LIVE_GAMEPLAY_EXCEPT = {'unbreakable', 'discardbroken', 'obscurevictims'}  # v3.83 FIX1 A1-1: obscure.inc reads it once
LIVE_KEYS = {('input', 'omnimove'), ('input', 'mapshortcut')}
PLACEHOLDER = '...'  # a value label that stands for "the steps between", not a value
# v3.80 L0: words an older ini, preset or pack may still carry; they stay readable although the menu no longer shows them
# (v3.79 renamed Ammo Saver Normal -> Off and Grab Escape Stock -> Normal; v3.80 Toggle Vision reads the old On / 1 as Spirit Vision)
KEEP_WORDS = {('gameplay', 'ammosaver'): ['Normal'], ('gameplay', 'grabbreaker'): ['Stock'], ('gameplay', 'spiritkey'): ['On', '1'],
              ('screeneffects', 'noisetype'): ['Rain'],  # v3.93 LENS: Rain is a Lens Effect now; fogpreset_sim.h PsLensOld translates it
              ('screeneffects', 'lantern'): ['Short', 'Long'],  # v4.7.0 BARS: fogpreset_sim.h PsLanOld translates them
              ('screeneffects', 'lensstrength'): ['Normal'],  # v3.93.1 NAMES: it is Medium now; PsLensOld translates it
              ('gameplay', 'cursemeter'): ['Companion', 'On']}  # v3.86 U6: Curse Meter is Off / Always / With Curse; both old names read as Always
# v3.89 FB: keys no row stores any more, with the words they had: a preset, a pack or an undo record of an older version still brings them
# (preset_sim.h PsFogOld turns the fog's two into today's keys, so neither is ever written); + the hidden FogCeiling those two can ask for
# v4.7.0 BARS: a bar whose ini holds words and percents (dark_sim.h kDsName); the percents that have a word may be written by hand
FIXED_RULES = {('screeneffects', 'darklevel'): ('PKV_ENUM', '|Off|Low|Medium|High|Ultra|Pitch Black|' + ''.join('%d%%|' % p for p in range(0, 101, 5)), 0.0, 0.0),
               ('screeneffects', 'lanternrange'): ('PKV_DEC', None, 2.0, 12.0)}  # (steps of 0.5)
LEGACY_KEYS = [('ScreenEffects', 'Fog', '|Off|Low|Medium|High|Ultra|Thick|'), ('ScreenEffects', 'FogDensity', '|Low|Medium|High|Very High|Closest|'),
               ('ScreenEffects', 'FogCeiling', '|0|25|50|75|'),
               ('ScreenEffects', 'Darkness', '|Off|Low|High|Pitch Black|'),  # v3.91 DROW: fogpreset_sim.h PsDarkOld
               ('ScreenEffects', 'FogColour', '|World|Grey|White|Black|Brown|Green|Blue|Red|')]  # (Custom's colour: the row Fog Colour names FogTint)
# v3.80 L0: [DropRarity] <Item> (LAYOUT_380 3.4): one line per item, sparse; a weapon may also say Weapon (the By Share value)
DROPRARITY_WORDS = '|Common|Uncommon|Rare|Legendary|Mythic|Weapon|'

KEY_RE = re.compile(r'^\[(\w+)\]\s+(\w+)((?:\s*/\s*\w+)*)')
RANGE_RE = re.compile(r'^\s*(-?\d+(?:\.\d+)?)\s*(?:-|\.\.)\s*(\d+(?:\.\d+)?)')
ALSO_RE = re.compile(r'\balso\b\s*(?:the words\s*)?([^;]*)')
BARE_RE = re.compile(r'^\w+$')
# v3.80 L0: a piece that names a section and no key ("[SupplyWeights] <Item>", "[DropFine] <Enemy>.<Item>", or "[S]" with the
# keys in a note): the keys of such a section come from the tables (list_keys), not from the row text
PLACE_RE = re.compile(r'^\[(\w+)\](?:\s+<[^<>]*>(?:\.<[^<>]*>)?)?$')
ALIAS_RE = re.compile(r'^\s*(\w+)\s*=\s*(\w+)\s*$')  # v3.75 D5-02
# v3.75 B1-03: kIniKeys (sh4windowmod.c) is the dll's own table of the ini's keys; its help text holds the range the dll reads
INIKEY_RE = re.compile(r'^\s*\{\s*"(\w+)",\s*"(\w+)",\s*"[^"]*",\s*"((?:[^"\\]|\\.)*)"', re.M)
INIRANGE_RE = re.compile(r'(-?\d+(?:\.\d+)?) to (-?\d+(?:\.\d+)?)')
NUMLIST_KEYS = {('room302', 'walkspeed')}  # an ENUM row whose ini takes every step of a list the help text names


def ini_help():
    """{(section.lower, key.lower): help text} of kIniKeys; {} when the source is not found"""
    try:
        with open(os.path.join(ROOT, 'src', 'sh4windowmod.c'), 'r', encoding='utf-8', errors='replace') as f:
            text = f.read()
    except OSError:
        return {}
    i = text.find('kIniKeys[] = {')
    return {(m.group(1).lower(), m.group(2).lower()): m.group(3) for m in INIKEY_RE.finditer(text, max(i, 0))}


def ini_rule(sect, key, rec, helps, where):
    """v3.75 B1-03: the rule of the ini's own table (range / word list) in place of the menu's narrower one"""
    h = helps.get((sect.lower(), key.lower()))
    if h is None:
        return rec
    rule, words, lo, hi = rec
    if rule in ('PKV_INT', 'PKV_DEC'):
        m = INIRANGE_RE.search(h)
        if m:
            lo, hi = float(m.group(1)), float(m.group(2))
            if lo > hi:
                raise GenError('%s: ini range %s > %s in %r' % (where, lo, hi, h))
        return (rule, words, lo, hi)
    if (sect.lower(), key.lower()) in NUMLIST_KEYS and rule == 'PKV_ENUM':
        seg = h.split(':', 1)[-1].split('. First start')[0]
        nums = re.findall(r'\d+(?:\.\d+)?', seg)
        if len(nums) < 4:
            raise GenError('%s: no number list in the ini help %r' % (where, h))
        have = set(w.lower() for w in words.strip('|').split('|'))
        words = words + ''.join(n + '|' for n in nums if n.lower() not in have)
        return (rule, words, lo, hi)
    return rec


class GenError(Exception):
    pass


def split_parens(text, where):
    """(text outside every parenthesis, [the contents of each top-level parenthesis])"""
    out, inner, depth = [], [], 0
    cur = []
    for ch in text:
        if ch == '(':
            if depth == 0:
                cur = []
            else:
                cur.append(ch)
            depth += 1
        elif ch == ')':
            if depth == 0:
                raise GenError('%s: unbalanced ")" in ini=%r' % (where, text))
            depth -= 1
            if depth == 0:
                inner.append(''.join(cur))
            else:
                cur.append(ch)
        elif depth == 0:
            out.append(ch)
        else:
            cur.append(ch)
    if depth:
        raise GenError('%s: unbalanced "(" in ini=%r' % (where, text))
    return ''.join(out), inner


def parse_ini(text, where):
    """-> (keys [(section, key)], parens). Raises GenError on a piece it does not know."""
    if text.strip().startswith('(not stored)'):  # v3.80 L0: a picker row (Enemy, Item, Rarity, Preset): nothing in the ini
        return [], []
    outside, parens = split_parens(text, where)
    pieces = [p.strip() for p in re.split(r';| \+ ', outside)]
    keys, last_sect = [], None
    for p in pieces:
        if not p:
            continue
        m = KEY_RE.match(p)
        if not m and PLACE_RE.match(p):
            last_sect = PLACE_RE.match(p).group(1)
            keys.append((last_sect, None))  # v3.80 L0: placeholder, skipped by build()
            continue
        if m:
            sect = m.group(1)
            last_sect = sect
            names = [m.group(2)] + [k.strip() for k in m.group(3).split('/') if k.strip()]
            for k in names:
                keys.append((sect, k))
        elif re.match(r'^cfg\b', p) or re.match(r'^dgVoodoo\.conf', p):
            continue  # the game's own config byte / another file: never in a preset
        elif BARE_RE.match(p) and last_sect:
            keys.append((last_sect, p))
        else:
            raise GenError('%s: cannot parse the piece %r of ini=%r' % (where, p, text))
    return keys, parens


def row_rule(row, parens, where):
    """(rule, words, lo, hi) of one row's values (4.2 step 5)"""
    for par in parens:
        m = RANGE_RE.match(par)
        if m:
            lo, hi = float(m.group(1)), float(m.group(2))
            if lo > hi:
                raise GenError('%s: range %s > %s in %r' % (where, lo, hi, par))
            dec = '.' in m.group(1) or '.' in m.group(2)  # a decimal bound (the ".." separator is not in a group)
            return ('PKV_DEC' if dec else 'PKV_INT', None, lo, hi)
    words = []
    for v in row['values']:
        w = (v.get('ini') or v['label']).strip()
        if w and w != PLACEHOLDER:
            words.append(w)
    for par in parens:
        m = ALSO_RE.search(par)
        if m:
            for t in re.split(r'[/,]', m.group(1)):
                t = t.strip()
                if t:
                    words.append(t)
    for par in parens:  # v3.75 D5-02: "(On = Companion)": the row's word On is written to the ini as Companion
        m = ALIAS_RE.match(par)
        if m:
            words = [m.group(2) if w.lower() == m.group(1).lower() else w for w in words]
    seen, uniq = set(), []
    for w in words:
        if '|' in w or any(ord(c) < 0x20 or ord(c) > 0x7E for c in w):
            raise GenError('%s: the word %r cannot be a preset word (| or non-ASCII)' % (where, w))
        if w.lower() not in seen:
            seen.add(w.lower())
            uniq.append(w)
    return ('PKV_ENUM', '|' + '|'.join(uniq) + '|' if uniq else '', 0.0, 0.0)


def build():
    """-> (rows dict (sect.lower, key.lower) -> record, denied set, notes). Raises GenError."""
    table, denied, forms = {}, set(), set()
    helps = ini_help()
    for p in LD.PAGES:
        for r in p['rows']:
            ini = r.get('ini')
            if not ini:
                continue
            where = 'page %r row %r' % (p['id'], r['name'])
            keys, parens = parse_ini(ini, where)
            forms.add(re.sub(r'\[\w+\] \w+', '[S] K', re.sub(r'\([^()]*\)', '(..)', ini))[:70])
            for (sect, key) in keys:
                if key is None:
                    continue  # v3.80 L0: "[Sect] <Item>": the section's keys come from list_keys()
                sl, kl = sect.lower(), key.lower()
                if (sl, kl) in SKIP_KEYS:
                    continue
                if sl in DENY_SECTIONS or (sl, kl) in DENY_KEYS:
                    denied.add((sect, key))
                    continue
                if sl in WEIGHT_SECTIONS:
                    rec = ('PKV_WEIGHT', None, 0.0, 0.0)
                else:
                    rec = FIXED_RULES[(sl, kl)] if (sl, kl) in FIXED_RULES else \
                        ini_rule(sect, key, row_rule(r, parens, where), helps, where)
                    if rec[0] == 'PKV_ENUM' and not rec[1]:
                        raise GenError('%s: [%s] %s is an ENUM with no word' % (where, sect, key))
                    for kw in KEEP_WORDS.get((sl, kl), []):  # v3.80 L0: an older word stays readable
                        if rec[0] == 'PKV_ENUM' and ('|' + kw.lower() + '|') not in rec[1].lower():
                            rec = (rec[0], rec[1] + kw + '|', rec[2], rec[3])
                k = (sl, kl)
                if k in table:
                    if table[k]['rule'] != rec:
                        raise GenError('%s: [%s] %s listed twice with different rules: %r vs %r'
                                       % (where, sect, key, table[k]['rule'], rec))
                    continue
                table[k] = {'sect': sect, 'key': key, 'rule': rec, 'where': where}
    # v3.80 L0: the three weight sections have no key text in the rows any more (Item Spawns / Enemy Spawns / Item Rarity edit
    # records through a picker): their keys are the tables' own, as before (21 + 39 + 39; v3.105.0: Eileen's five weapons at the end)
    for sect, key in list_keys():
        table.setdefault((sect.lower(), key.lower()), {'sect': sect, 'key': key, 'rule': ('PKV_WEIGHT', None, 0.0, 0.0), 'where': 'weights_sim.h'})
    for key in item_keys():  # v3.80 L0: [DropRarity] <Item>, 39 keys, sparse
        table.setdefault(('droprarity', key.lower()), {'sect': 'DropRarity', 'key': key, 'rule': ('PKV_ENUM', DROPRARITY_WORDS, 0.0, 0.0), 'where': 'weights_sim.h'})
    # v3.78 DT378: the 26 [DropTable] keys (no Options row yet: stage 3 adds the pages, whose rows then list the same keys)
    for key in drop_keys():
        table.setdefault(('droptable', key.lower()), {'sect': 'DropTable', 'key': key, 'rule': ('PKV_DROPROW', None, 0.0, 0.0), 'where': 'droptable_sim.h'})
    for sect, key, words in LEGACY_KEYS:  # v3.89 FB
        table.setdefault((sect.lower(), key.lower()), {'sect': sect, 'key': key, 'rule': ('PKV_ENUM', words, 0.0, 0.0), 'where': 'an older version'})
    return table, denied, forms


def weights_text():
    with open(os.path.join(SRC, 'weights_sim.h'), 'r', encoding='utf-8', errors='replace') as f:
        return f.read()


def item_keys():
    """the 39 item keys of kWtItems (Item Spawns, Item Rarity)"""
    w = weights_text()
    a = w[w.index('kWtItems[WT_N_ITEMS] = {'):]
    keys = re.findall(r'\{\s*"(\w+)"\s*,\s*0x', a[:a.index('};')])
    if len(keys) != 39:
        raise GenError('the item keys: %d found, 39 expected' % len(keys))
    return keys


def enemy_keys():
    w = weights_text()
    a = w[w.index('kWtEnemies[WT_N_ENEMIES] = {'):]
    keys = re.findall(r'\{\s*"(\w+)"\s*,\s*WTEG_', a[:a.index('};')])
    if len(keys) != 21:
        raise GenError('the enemy keys: %d found, 21 expected' % len(keys))
    return keys


def list_keys():
    """[(section, key)] of the three weight sections: 39 [RandomizerItems], 21 [RandomizerEnemies], 39 [SupplyWeights]"""
    return ([('RandomizerItems', k) for k in item_keys()] + [('RandomizerEnemies', k) for k in enemy_keys()] +
            [('SupplyWeights', k) for k in item_keys()])


def drop_keys():
    """the 26 enemy keys of the drop table: the 21 Enemy Types keys (weights_sim.h kWtEnemies) + kDtExtra (droptable_sim.h)"""
    with open(os.path.join(SRC, 'weights_sim.h'), 'r', encoding='utf-8', errors='replace') as f:
        w = f.read()
    with open(os.path.join(SRC, 'droptable_sim.h'), 'r', encoding='utf-8', errors='replace') as f:
        d = f.read()
    a = w[w.index('kWtEnemies[WT_N_ENEMIES] = {'):]
    keys = re.findall(r'\{\s*"(\w+)"\s*,\s*WTEG_', a[:a.index('};')])
    b = d[d.index('kDtExtra['):]
    keys += re.findall(r'\{\s*"(\w+)"\s*,\s*\d', b[:b.index('};')])
    if len(keys) != 26:
        raise GenError('the drop table keys: %d found, 26 expected' % len(keys))
    return keys


def chain_text():
    """the source of GpIniReread's chain: gameplay.inc, items.inc and each file that defines a *IniReread"""
    names = {'gameplay.inc', 'items.inc'}
    texts = {}
    for fn in sorted(os.listdir(SRC)):
        if fn.endswith('.inc'):
            with open(os.path.join(SRC, fn), 'r', encoding='utf-8', errors='replace') as f:
                texts[fn] = f.read()
            if re.search(r'static\s+void\s+\w+IniReread\s*\(', texts[fn]):
                names.add(fn)
    chain = ''.join(texts.get(n, '') for n in sorted(names))
    wt = os.path.join(SRC, 'weights_sim.h')
    if os.path.isfile(wt):
        with open(wt, 'r', encoding='utf-8', errors='replace') as f:
            chain += f.read()
    return chain, sorted(names)


def is_live(sect, key, chain, moved):
    sl, kl = sect.lower(), key.lower()
    live = (sl in LIVE_SECTIONS or (sl == 'gameplay' and kl not in LIVE_GAMEPLAY_EXCEPT) or (sl, kl) in LIVE_KEYS)
    if not live:
        return 0
    probe = '"%s"' % (sect if sl not in WEIGHT_SECTIONS else key)
    if probe.lower() not in chain.lower():
        moved.append('[%s] %s (no "%s" in the re-read chain)' % (sect, key, probe.strip('"')))
        return 0
    return 1


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def num(x):
    s = '%.10g' % x
    return s


def render(table, chain):
    moved = []
    ents = sorted(table.values(), key=lambda e: (e['sect'].lower(), e['key'].lower()))
    lines = []
    stats = {'live': 0, 'next': 0, 'PKV_ENUM': 0, 'PKV_INT': 0, 'PKV_DEC': 0, 'PKV_WEIGHT': 0, 'PKV_DROPROW': 0}
    for e in ents:
        rule, words, lo, hi = e['rule']
        live = is_live(e['sect'], e['key'], chain, moved)
        e['live'] = live
        stats['live' if live else 'next'] += 1
        stats[rule] += 1
        lines.append('    { %s, %s, %s, %s, %s, %s, %s },' % (
            cstr(e['sect']), cstr(e['key']), rule, 'PK_LIVE' if live else 'PK_NEXT_START',
            cstr(words) if words is not None else '0', num(lo), num(hi)))
    h = ['// src\\preset_keys.h (generated by tools\\gen_preset_keys.py from staging\\options_layout\\tools\\layout_data.py; do not edit)',
         '// v3.73.0 U3: the ini keys a preset may carry (CONTRACT_P3P4 4.2). Sorted by section, then key, case ignored.',
         '#ifndef PRESET_KEYS_H', '#define PRESET_KEYS_H',
         'typedef struct { const char *sect, *key; unsigned char rule, live; const char *words; double lo, hi; } PkKey;',
         'enum { PKV_ENUM, PKV_INT, PKV_DEC, PKV_WEIGHT, PKV_DROPROW };',
         'enum { PK_NEXT_START, PK_LIVE };',
         '#define PK_N %d' % len(ents),
         'static const PkKey kPkKeys[PK_N] = {'] + lines + ['};', '#endif', '']
    txt = ['[%s] %s' % (e['sect'], e['key']) for e in ents]
    return '\r\n'.join(h), '\r\n'.join(txt) + '\r\n', stats, moved, ents


def read_bytes(path):
    try:
        with open(path, 'rb') as f:
            return f.read()
    except OSError:
        return None


def tools_text(txt):  # v3.74 PACKS374 (A3): tools\preset_keys.txt (CRLF, as the package's text files)
    lines = [l for l in txt.replace('\r\n', '\n').split('\n') if l]
    return (TOOLS_HEAD + ''.join(l + '\r\n' for l in lines)).encode('ascii')


def main():
    check = '--check' in sys.argv[1:]
    try:
        table, denied, forms = build()
        chain, chain_files = chain_text()
        h, txt, st, moved, ents = render(table, chain)
        problems = []
        for e in ents:  # step 7: the rules, checked on what is emitted
            if (e['sect'].lower() in DENY_SECTIONS) or ((e['sect'].lower(), e['key'].lower()) in DENY_KEYS):
                problems.append('a denied key is emitted: [%s] %s' % (e['sect'], e['key']))
            rule, words, lo, hi = e['rule']
            if rule == 'PKV_ENUM' and not words:
                problems.append('ENUM with no word: [%s] %s' % (e['sect'], e['key']))
            if rule in ('PKV_INT', 'PKV_DEC') and lo > hi:
                problems.append('bad range: [%s] %s' % (e['sect'], e['key']))
        if len({(e['sect'].lower(), e['key'].lower()) for e in ents}) != len(ents):
            problems.append('a key is emitted twice')
        if not ents:
            problems.append('no key at all')
    except GenError as ex:
        print('gen_preset_keys: ' + str(ex))
        return 1
    print('keys: %d (live %d, next start %d), denied: %d, enum %d, int %d, dec %d, weight %d, droprow %d' % (
        len(ents), st['live'], st['next'], len(denied), st['PKV_ENUM'], st['PKV_INT'], st['PKV_DEC'], st['PKV_WEIGHT'], st['PKV_DROPROW']))
    print('denied: ' + ', '.join('[%s] %s' % d for d in sorted(denied, key=lambda d: (d[0].lower(), d[1].lower()))))
    if moved:
        print('LIVE moved to next start: ' + '; '.join(moved))
    if check:
        if problems:
            for p in problems:
                print('FAIL: ' + p)
            return 1
        want_h = h.encode('ascii')
        want_t = txt.encode('ascii')
        if read_bytes(OUT_H) != want_h or read_bytes(OUT_TXT) != want_t or read_bytes(OUT_TOOLS) != tools_text(txt):
            print('FAIL: src\\preset_keys.h / .txt are not what the layout gives; run tools\\gen_preset_keys.py')
            return 1
        print('check: ok')
        return 0
    if problems:
        for p in problems:
            print('FAIL: ' + p)
        return 1
    with open(OUT_H, 'wb') as f:
        f.write(h.encode('ascii'))
    with open(OUT_TXT, 'wb') as f:
        f.write(txt.encode('ascii'))
    with open(OUT_TOOLS, 'wb') as f:  # v3.74 PACKS374 (A3)
        f.write(tools_text(txt))
    print('wrote %s and %s' % (OUT_H, OUT_TXT))
    return 0


if __name__ == '__main__':
    sys.exit(main())
