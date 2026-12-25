# grids G_L of Section 4 (typed from the text of the paper) and traces of the runs in Tables 1 and 4. usage: python3 table_runs.py
from lit import *
from fractions import Fraction as F
NM={(1,0):'E',(-1,0):'W',(0,1):'S',(0,-1):'N',(1,1):'SE',(1,-1):'NE',(-1,1):'SW',(-1,-1):'NW',None:'--'}
CORE={0:[(1,5)],1:[(1,2),(4,6)],2:[(1,7)],3:[(1,7)],4:[(1,2),(4,5),(7,7)],5:[(0,7)],6:[(0,7)],7:[(0,2),(4,6)],8:[(1,5)]}   # typed from the text of the paper
def GN(L,D=0,niche=True):
    fr={(x,y) for x in range(L) for y in(5,6)}|{(L+X,y) for y,rs in CORE.items() for a,b in rs for X in range(a,b+1)}
    if niche: fr|={(2,4)}
    if D: fr|={(0,y) for y in range(-2,5)}|{(x,-2) for x in range(L+4)}|{(L+3,y) for y in range(-D,-1)}|{(L+4,-D)}|{(L+5,y) for y in range(-D,0)}
    return [''.join('.' if (x,y) in fr else '#' for x in range(L+8)) for y in range(-D,9)],(0,6+D),(L+3,5+D)
def trace(R,s,t,w,TP,tie=0):
    S=Search(Grid(R),s,t,w,turning_nodes=TP,tie=tie); INF=C(10**9,0); g={s:C(0,0)}; d={s:None}; ex=set(); O={s}; out=[]; ties=0
    fw=lambda n:C(g[n].a+S.w*S.h(n).a,g[n].b+S.w*S.h(n).b)
    while O:
        v=sorted(O,key=lambda n:fw(n).f()); n=v[0]; ties+=len(v)>1 and fw(v[0])==fw(v[1]); O.remove(n); ex.add(n); row=[]
        if n==t: out.append((n,NM[d[n]],g[n],S.h(n),[])); return out,ties
        for m in S.succ(n[0],n[1],d[n]):
            for q,o,k in S.jumps(n[0],n[1],m):
                ng=g[n]+k
                if q in ex: row.append((q,NM[o],ng,'late' if ng<g[q] else 'closed')); continue
                if ng<g.get(q,INF): st='improves' if q in g else 'new'; g[q]=ng; d[q]=o; O.add(q); row.append((q,NM[o],ng,st))
                else: row.append((q,NM[o],ng,'worse'))
        out.append((n,NM[d[n]],g[n],S.h(n),row))
    return out,ties
def tex(a,b):
    if b==0: return str(a)
    r=('' if b==1 else str(b))+r'\sqrt2'
    return r if a==0 else f'{a}+{r}'
if __name__=='__main__':
    for TP in(False,True):
        L=30; R,s,t=GN(L); tr,ties=trace(R,s,t,2,TP); print('TP' if TP else 'IP',len(tr),'ties',ties)
        rel=lambda p:f'[{p[0]-L},{p[1]}]' if p[0]>=L else f'({p[0]},{p[1]})'
        for i,(n,dd,g,h,row) in enumerate(tr): print(f'{i} & ${rel(n)}$ & {dd} & ${tex(g.a-L,g.b)}$ & ${tex(h.a,h.b)}$ & '+'; '.join(f'${rel(r[0])}$ {r[1]}, ${tex(r[2].a-L,r[2].b)}$ ({r[3]})' for r in row)+r'\\')
