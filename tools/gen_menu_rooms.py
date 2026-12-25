# v3.86 M3: the floating menu's travel list as data -> src\rooms_table.inc. Run: python tools\gen_menu_rooms.py
# Source of the rooms: the game's own exit tables in the clean exe (0x62FFFC + 4*stage: +0 number of rooms, +0x10 one pointer per
# room; the first byte there = its number of exits). A room without exits is left out (no floor known, or no player in it).
# Source of the names: the cheat table's English list (game words where the game names the room, else our description).
# Fixed places (stages 9 and 11 have no exits): numbers the game's own jumps use.
import os,re,struct
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','')
_b=open('sh4.exe','rb').read()  # the clean exe, read only
_o=struct.unpack_from('<I',_b,0x3c)[0]; _n=struct.unpack_from('<H',_b,_o+6)[0]; _s=_o+24+struct.unpack_from('<H',_b,_o+20)[0]
def rd(va,n):
    for i in range(_n):
        vs,v,rs,p=struct.unpack_from('<IIII',_b,_s+40*i+8)
        if v<=va-0x400000<v+rs: return _b[p+va-0x400000-v:][:n]
    raise ValueError(hex(va))
def u32(va): return struct.unpack('<I',rd(va,4))[0]
WORLD={1:'Room 302',2:'Subway World',3:'Forest World',4:'Water Prison World',5:'Building World',6:'Apartment World',
       7:'Hospital World',8:'Apartments, later',9:'Final Battle',11:'Spiral Stairs'}
FIXED=[(9,1,-245.039,-16.561,579.325,2.845)]+[(11,r,-55,-1.052,0,0) for r in (1,2,3,4)]+\
      [(11,5,-52,-8.219,0,0),(11,6,-326,0,8,1.57),(11,7,79,0,-755,0)]
en={}
for l in open(os.environ.get('SH4_CHEAT_TABLE','cheat_table')+'/lang/en.txt',encoding='utf-8'):
    m=re.match(r'room\.(\d+)\.(\d+) = (.*)',l)
    if m: en[int(m[1]),int(m[2])]=m[3].strip()
def rooms():
    out=[];left=[]
    for st in range(1,9):
        t=u32(0x62FFFC+4*st)
        for r in range(1,u32(t)+1):
            p=u32(t+0x10+4*(r-1)); n=rd(p,1)[0] if p else 0
            if not n: left.append((st,r)); continue
            # 0xFF: a door number that is not in the table, the game then takes the first exit; 4:13 needs its own door 0x29
            out.append(dict(stage=st,room=r,door=0x29 if (st,r)==(4,13) else 0xFF,fixed=0,x=0,y=0,z=0,yaw=0,exits=n,
                            world=WORLD[st],name=en[st,r],note=''))
    for st,r,x,y,z,yaw in FIXED:
        out.append(dict(stage=st,room=r,door=0,fixed=1,x=x,y=y,z=z,yaw=yaw,exits=0,world=WORLD[st],name=en.get((st,r),'?'),
                        note='plays a scene, end of the story' if st==9 else ''))
    return out,left
if __name__=='__main__':
    R,left=rooms()
    assert not [x for x in R if x['name'] in('?','')], [x for x in R if x['name'] in('?','')]
    with open(OUT+'rooms_table.inc','w',encoding='ascii',newline='\n') as f:
        f.write('// made by tools\\gen_menu_rooms.py from the exe\'s exit tables: do not edit by hand\n')
        for x in R:
            f.write('    { %d, %d, 0x%02X, %d, { %sf, %sf, %sf }, %sf, "%s" },\n'%(x['stage'],x['room'],x['door'],x['fixed'],
                *[repr(float(x[k])) for k in('x','y','z','yaw')],x['name'].replace('"','\\"')))
    from collections import Counter
    print('rooms',len(R),'left out (no exits)',left)
    print('per world',dict(Counter(x['stage'] for x in R)))
    print('name length: max',max(len(x['name']) for x in R),' >18:',sum(len(x['name'])>18 for x in R),' >28:',sum(len(x['name'])>28 for x in R),' >36:',sum(len(x['name'])>36 for x in R))
    d=[k for k,v in Counter((x['stage'],x['name']) for x in R).items() if v>1]; print('same name twice in a world:',len(d),d[:12])
    print('not ascii:',[x['name'] for x in R if not x['name'].isascii()])
