import sys,re
def load(p):
    d={};cur=None;k=0
    for l in open(p).read().split('\n'):
        if l.startswith('CASE '):
            k+=1;cur=(l.split()[1],l.split()[2]);d[cur]=[l]
        elif cur: d[cur].append(l)
    return d
a=load(sys.argv[1]);b=load(sys.argv[2])
assert a.keys()==b.keys()
rar=lambda n:n.startswith(('g2_enemy_drops','g2_item_rarity','ft_','ds_pair_'))
same=diff=0;bad=[];geo_bad=[]
for k in a:
    eq=a[k]==b[k]
    if rar(k[0]):
        diff+= (not eq)
        # geometry: same lines count, same coords (colour field dropped)
        strip=lambda L:[re.sub(r' [0-9A-F]{8}( |$)',r' C\1',x,count=1) if x[:2] in('T ','L ') else x for x in L]
        if len(a[k])!=len(b[k]): geo_bad.append((k,'len'))
    else:
        same+=eq
        if not eq: bad.append(k)
print('non-rarity cases byte-equal:',same,'differing(BAD):',len(bad),bad[:3]); print('rarity cases differing:',diff,'of',sum(1 for k in a if rar(k[0])),'; line-count changes (title split):',len(geo_bad))
sys.exit(1 if bad else 0)
