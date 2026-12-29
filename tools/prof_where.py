# prof_where.py <pasta com prof.bin e sym.txt> <início> <fim> <thread> [linhas]: onde cada thread gasta o tempo (sym.txt: nm uncharted-nx.elf)
import sys,struct,collections,bisect
D,lo,hi,S=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
sy=[]
for l in open(D+'/sym.txt',encoding='latin1'):
    p=l.rstrip('\n').split(' ',2)
    if len(p)==3 and p[1] in 'tTwW': sy.append((int(p[0],16),p[2]))
sy.sort(); ad=[x[0] for x in sy]
f=lambda a: sy[bisect.bisect_right(ad,a)-1][1][:40]
b=open(D+'/prof.bin','rb').read()[4:]; c=collections.Counter(); inc=collections.Counter(); n=0; pc=collections.Counter()
for i in range(0,len(b)-39,40):
    s,k,dt,r=struct.unpack('<BBHI',b[i:i+8])
    if s!=S or k==255 or not lo<=r<hi: continue
    at=struct.unpack('<8I',b[i+8:i+40])[:k]; fs=[f(a) for a in at]; n+=1; c[(' < '.join(fs[:7]))]+=1
    for g in set(fs): inc[g]+=1
    if fs[0]=='gfx_gpu_draw': pc[at[0]]+=1
    elif 'gfx_gpu_draw' in fs[1:2] and fs[0] in('memmove','memcmp','memset'): pc[(fs[0],at[1])]+=1
print('amostras',n,'de',hi-lo)
for k,v in c.most_common(int(sys.argv[5]) if len(sys.argv)>5 else 14): print('%5.1f%% %s'%(100*v/n,k))
print('--inclusivo'); print('  '.join('%s %.1f%%'%(k,100*v/n) for k,v in inc.most_common(75)))
print('--pc'); print([(k if isinstance(k,tuple) else hex(k),v) for k,v in pc.most_common(30)])
