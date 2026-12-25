# Theorem 4.1: runs IP and TP on G_L for many weights and the smallest L of the theorem, four tie rules, exact arithmetic; compares the runs with Table 1
from table_runs import *
import math
def run(L,w,TP,sy,D=0,tie=0):
    R,s,t=GN(L,D); s=(0,sy+D); return trace(R,s,t,w,TP,tie),R,s,t
if __name__=='__main__':
    L=30; (tr,ties),R,s,t=run(L,2,False,5); p=[x for x in tr if x[0]==(L,6)][0][2]; print('g(p)',p,'opt',dijkstra(Grid(R),s,t),'ties',ties)
    rel=lambda q:f'[{q[0]-L},{q[1]}]' if q[0]>=L else f'({q[0]},{q[1]})'
    for i,(n,dd,g,h,row) in enumerate(tr): print(i,rel(n),dd,'gamma',tex(g.a-p.a,g.b-p.b),'h',tex(h.a,h.b),'|','; '.join(f'{rel(r[0])} {r[1]} {tex(r[2].a-p.a,r[2].b-p.b)} {r[3]}' for r in row))
    bad=n=0
    ws=[F(1001,1000),F(101,100),F(26,25),F(11,10),F(6,5),F(3,2),2,3,4,5,8,10,20,23,24,30,100,10**6]
    base=[(rel(x[0]),x[1]) for x in tr]
    for w in ws:
        L0=(18+5*F(w))/(F(w)-1); L0=max(6,-(-L0.numerator//L0.denominator))
        for L in ([L0,L0+1,L0+5] if L0<3000 else [L0]):
            for sy,TP in((5,False),(6,True),(6,False)):
                for tie in((0,1,2,3) if L0<500 else (0,)):
                    (tr2,ties),R,s,t=run(L,w,TP,sy,0,tie); n+=1; ok=tr2[-1][0]!=t and ties==0
                    if sy==5: ok=ok and [(f'[{x[0][0]-L},{x[0][1]}]' if x[0][0]>=L else f'({x[0][0]},{x[0][1]})',x[1]) for x in tr2]==base
                    bad+=not ok
                    if not ok: print('BAD',w,L,sy,TP)
    print(n,'runs in the range of the theorem, bad',bad)
    for w in (F(11,10),F(6,5),F(3,2),2,3,4,5,8,10,100):
        res={}
        for sy,TP in((5,False),(6,False),(6,True)):
            L0=(18+5*F(w))/(F(w)-1); L0=max(6,-(-L0.numerator//L0.denominator)); last=5
            for L in range(6,L0+3):
                (tr2,ties),R,s,t=run(L,w,TP,sy)
                if tr2[-1][0]==t: last=L
            res[('TP' if TP else 'IP')+f' s=(0,{sy})']=last+1
        print('w',float(w),'smallest L from which on it fails',res,'theorem',L0)
