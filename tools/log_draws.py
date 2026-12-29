# log_draws.py <log.txt>: tempo de GPU de cada desenho, por programa de shader (linhas "gpu draws:" do log)
import re,sys,collections
L=open(sys.argv[1],encoding='latin1').read().split('\n'); t=0; cur=None; C=[]
for l in L:
    m=re.match(r'nx: (\d+) s',l); 
    if m: t=int(m[1])
    m=re.search(r'gpu draws: (\d+) marks, (\d+) program pairs, ([\d.]+) ms',l)
    if m: cur=[t,float(m[3]),[]]; C.append(cur); continue
    m=re.search(r'gpu draws: (\d+x\d+) v (\w+) f (\w+): (\d+) draws, (\d+) indices, (\d+) us',l)
    if m and cur: cur[2].append((m[1],m[2],m[3],int(m[4]),int(m[5]),int(m[6])))
tot=collections.defaultdict(lambda:[0]*len(C))
for i,c in enumerate(C):
    # one frame's worth: divide by how many times the 1024x1024 fullscreen pass ran
    k=max([d[3] for d in c[2] if d[2]=='1f1a68c8'] or [1]); c.append(k)
    for d in c[2]: tot[d[0]+' v'+d[1]+' f'+d[2]][i]=(d[5]/k/1000,d[3]//k)
print('t   ',[c[0] for c in C]); print('frames',[c[3] for c in C]); print('ms/fr',[round(c[1]/c[3],1) for c in C])
for k,v in sorted(tot.items(),key=lambda x:-sum(a[0] if a else 0 for a in x[1]))[:34]: print('%-38s'%k,' '.join('%5.2f/%-3d'%a if a else '    -    ' for a in v))
