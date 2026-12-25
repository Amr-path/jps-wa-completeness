# Theorem 4.2: runs IP on the grids with the detour and checks the cost 2D+L+15+sqrt2
from theorem_fail import *
if __name__=='__main__':
    n=bad=0
    for w in(F(26,25),F(11,10),F(23,20),F(6,5),F(3,2),2,3,5,10,100,10**6):
        L0=(18+5*F(w))/(F(w)-1); L0=max(6,-(-L0.numerator//L0.denominator))
        for L in(L0,L0+3):
            for D in(L+1,L+2,2*L+5):
                for tie in range(4):
                    (tr,ties),R,s,t=run(L,w,False,5,D,tie); n+=1; ok=tr[-1][0]==t and (tr[-1][2].a,tr[-1][2].b)==(2*D+L+15,1) and ties==0 and dijkstra(Grid(R),s,t)==C(L+3,0); bad+=not ok
                    if not ok: print('BAD',w,L,D,tie,tr[-1][2],2*D+L+15,ties)
    print(n,'runs, bad',bad)
    for w,L,D in((2,28,29),(F(23,20),159,160)):
        (tr,ties),R,s,t=run(L,w,False,5,D); G=L+2*D+10; print('w',float(w),'G',G)
        if L==28: print('\n'.join(R[D-4:]))
        for i,(x,dd,g,h,row) in enumerate(tr): print(i,(x[0],x[1]-D) if x[0]<L else [x[0]-L,x[1]-D],dd,'g',g,'g-G',(g.a-G,g.b),'h',h,'|','; '.join(f'{(r[0][0],r[0][1]-D) if r[0][0]<L else [r[0][0]-L,r[0][1]-D]} {r[1]} {(r[2].a-G,r[2].b)} {r[3]}' for r in row))
