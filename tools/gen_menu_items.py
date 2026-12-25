# v3.86 M3: the floating menu's give list as data -> src\items_table.inc. Run: python tools\gen_menu_items.py
# Source: the cheat table's data/items.txt (group, "n" = never given), its English names (the game's own item names); names that Refined
# already shows (DropItemName, drops.inc) win.
import os,re
from collections import Counter
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','')
T=os.environ.get('SH4_CHEAT_TABLE','cheat_table')+'/'  # the author's cheat table sources (not in this repository; src/items_table.inc is the result)
en={}
for l in open(T+'lang/en.txt',encoding='utf-8'):
    m=re.match(r'item\.([0-9A-Fa-f]{2}) = (.*)',l)
    if m: en[int(m[1],16)]=m[2].strip()
s=open(OUT+'drops.inc',encoding='latin-1').read()
b=s[s.index('static const char *DropItemName'):]; b=b[:b.index('return "?"')]
own={0x10+i:n for i,n in enumerate(re.findall(r'"([^"]+)"',b[b.index('{ "'):b.index('};')]))}
own.update({int(a,16):n for a,n in re.findall(r'case 0x([0-9A-F]+): return "([^"]+)"',b)})
G={'w':'Weapons','a':'Ammunition','h':'Healing','k':'Story items','o':'Other'}
R=[];never=[]
for l in open(T+'data/items.txt',encoding='utf-8'):
    l=l.strip()
    if not l or l[0]=='#': continue
    p=l.split('|'); i=int(p[0],16); g=p[1]
    if len(p)>2 and p[2].strip(): never.append(i); continue
    g2='Eileen' if g=='w' and i>=0x80 else G[g]
    # stack: ids 01..0B keep their pickups even when "obtained", so the game's own give call is harmless there
    R.append(dict(id='0x%02X'%i,group=g2,ask=int(g=='k'),call='516D20' if i<=0x0B else '4F5900',name=own.get(i,en.get(i,'?')),
                  same_as_table=int(own.get(i,en.get(i))==en.get(i))))
if __name__=='__main__':
    assert not [r for r in R if r['name']=='?']
    with open(OUT+'items_table.inc','w',encoding='utf-8',newline='\n') as f:
        f.write('// made by tools\\gen_menu_items.py: do not edit by hand. id, group, ask first, name\n')
        for r in R: f.write('    { %s, "%s", %d, "%s" },\n'%(r['id'],r['group'],r['ask'],r['name'].replace('"','\\"')))
    print('items',len(R),dict(Counter(r['group'] for r in R)),'never',[hex(i) for i in never])
    print('name length max',max(len(r['name']) for r in R),'>18:',sum(len(r['name'])>18 for r in R),'>28:',[r['name'] for r in R if len(r['name'])>28])
    print('names that differ from the table:',[(r['id'],r['name'],en.get(int(r['id'],16))) for r in R if not r['same_as_table']])
    print('not ascii:',[r['name'] for r in R if not r['name'].isascii()]); print('twice:',[k for k,v in Counter(r['name'] for r in R).items() if v>1])
