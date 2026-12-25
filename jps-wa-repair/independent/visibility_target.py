# the grids G'_L with the target in the freed cell, with and without the visibility test
from theorem_fail import *
def GP(L):
    R,_,_=GN(L); R=[list(r) for r in R]; R[4][L+3]='.'; return [''.join(r) for r in R],(0,5),(L+3,4)
class SearchTC(Search):   # with the target check of warthog: if t lies in a successor direction and is seen (diagonal, then straight), only t is generated
    def vis(s,x,y,d):
        a,b=s.t[0]-x,s.t[1]-y; sg=lambda v:(v>0)-(v<0); m=(sg(a),sg(b))
        if m==(0,0) or (d is not None and m not in s.succ(x,y,d)) : return None
        k=min(abs(a),abs(b)); p=(x,y); c=C(0,0)
        for i in range(k):
            if not s.g.legal(p[0],p[1],m): return None
            p=(p[0]+m[0],p[1]+m[1]); c=c+C(0,1)
        o=(sg(s.t[0]-p[0]),sg(s.t[1]-p[1]))
        while p!=s.t:
            if not s.g.legal(p[0],p[1],o): return None
            p=(p[0]+o[0],p[1]+o[1]); c=c+C(1,0)
        return c,(o if o!=(0,0) else m)
def runs(R,s,t,w,TP,tc,tie=0):
    S=SearchTC(Grid(R),s,t,w,turning_nodes=TP,tie=tie); INF=C(10**9,0); g={s:C(0,0)}; d={s:None}; ex=set(); O={s}; n=0
    fw=lambda z:C(g[z].a+S.w*S.h(z).a,g[z].b+S.w*S.h(z).b)
    while O:
        v=sorted(O,key=lambda z:fw(z).f()); x=v[0]; O.remove(x); ex.add(x); n+=1
        if x==t: return g[x],n
        r=S.vis(x[0],x[1],d[x]) if tc else None
        succ=[(t,r[1],r[0])] if r else [(q,o,k) for m in S.succ(x[0],x[1],d[x]) for q,o,k in S.jumps(x[0],x[1],m)]
        for q,o,k in succ:
            ng=g[x]+k
            if q in ex: continue
            if ng<g.get(q,INF): g[q]=ng; d[q]=o; O.add(q)
    return None,n
if __name__=='__main__':
    for w in(F(6,5),2,4,8,100):
        for L in((113,114,115,116,120) if w==F(6,5) else (23,24,25,28,30) if w==2 else (10,11,12,13,14) if w==4 else (6,7,8,9,10)):
            R,s,t=GP(L); s6=(0,6); print('w',float(w),'L',L,'opt',dijkstra(Grid(R),s,t),'IP no check',runs(R,s,t,w,False,False),'IP check',runs(R,s,t,w,False,True),'| TP from (0,6): no check',runs(R,s6,t,w,True,False),'check',runs(R,s6,t,w,True,True))
