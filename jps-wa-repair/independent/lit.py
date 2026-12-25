"""Literal implementation of the search of Carlson, Harabor & Stuckey (SoCS 2024), written from the text of the paper only.
Pruning is NOT coded as the usual forced-neighbour rule: it enumerates alternative paths inside the 3x3 neighbourhood and compares
tie-broken costs (cost, magnitude of the last move), as the section 'Pruning rules' says. Exact arithmetic a+b*sqrt2, rational weight."""
import heapq, itertools
from fractions import Fraction as Fr
from functools import lru_cache
def sgn(a,b):
    if a==0 and b==0: return 0
    if a>=0 and b>=0: return 1
    if a<=0 and b<=0: return -1
    d=a*a-2*b*b
    return (1 if d>0 else -1) if a>0 else (-1 if d>0 else 1)
class C:                                   # a+b*sqrt2
    __slots__=('a','b')
    def __init__(s,a,b=0): s.a=a; s.b=b
    def __add__(s,o): return C(s.a+o.a,s.b+o.b)
    def __lt__(s,o): return sgn(s.a-o.a,s.b-o.b)<0
    def __eq__(s,o): return s.a==o.a and s.b==o.b
    def __le__(s,o): return sgn(s.a-o.a,s.b-o.b)<=0
    def __repr__(s): return f'{s.a}+{s.b}r2'
    def f(s): return float(s.a)+float(s.b)*2**.5
    def __hash__(s): return hash((s.a,s.b))
ORTH=[(1,0),(-1,0),(0,1),(0,-1)]; DIAG=[(1,1),(1,-1),(-1,1),(-1,-1)]; ALL=ORTH+DIAG
def mc(m): return C(0,1) if m[0] and m[1] else C(1,0)
class Grid:
    def __init__(s,rows,cc=False): s.r=rows; s.H=len(rows); s.W=len(rows[0]); s.cc=cc
    def free(s,x,y): return 0<=x<s.W and 0<=y<s.H and s.r[y][x]!='#'
    def legal(s,x,y,m):
        if not (s.free(x,y) and s.free(x+m[0],y+m[1])): return False
        return s.cc or not (m[0] and m[1]) or (s.free(x+m[0],y) and s.free(x,y+m[1]))
def neighbourhood_successors(free,parent_dir,cc):
    """free(dx,dy): cell of the 3x3 neighbourhood of n=(0,0) is traversable. parent p=-parent_dir. returns the moves not pruned."""
    def legal(p,m):
        q=(p[0]+m[0],p[1]+m[1])
        if max(abs(q[0]),abs(q[1]))>1 or not free(*q) or not free(*p): return None
        if m[0] and m[1] and not cc and not(free(p[0]+m[0],p[1]) and free(p[0],p[1]+m[1])): return None
        return q
    p=(-parent_dir[0],-parent_dir[1]); out=[]
    for m in ALL:
        if legal((0,0),m) is None: continue
        tgt=m; base=mc(parent_dir)+mc(m); key=(base,mc(m)); pruned=(tgt==p)      # going back to the parent: the empty path is cheaper
        # all simple paths from p to tgt inside the neighbourhood with cost <= base
        stack=[(p,C(0,0),None,(p,))]
        while stack and not pruned:
            q,c,last,path=stack.pop()
            if q==tgt and last is not None:
                if c<key[0] or (c==key[0] and last<key[1]): pruned=True
                continue
            for k in ALL:
                nq=legal(q,k)
                if nq is None or nq in path: continue
                nc=c+mc(k)
                if nc<=key[0]: stack.append((nq,nc,mc(k),path+(nq,)))
        if not pruned: out.append(m)
    return out
class Search:
    def __init__(s,grid,start,target,w,bound=None,turning_nodes=False,tie=0):
        s.g=grid; s.s=start; s.t=target; s.w=Fr(w); s.bound=bound; s.TP=turning_nodes; s.tie=tie; s.memo={}
        s.nat={d:set(neighbourhood_successors(lambda x,y:True,d,grid.cc)) for d in ALL}
    def succ(s,x,y,d):
        k=(x,y,d)
        if k not in s.memo:
            s.memo[k]=[m for m in ALL if s.g.legal(x,y,m)] if d is None else neighbourhood_successors(lambda a,b:s.g.free(x+a,y+b),d,s.g.cc)
        return s.memo[k]
    def stop2(s,x,y,d): return not set(s.succ(x,y,d))<=s.nat[d]
    def orth(s,x,y,o):                       # orthogonal jump; returns (cell,steps) or None
        n=0
        while s.g.legal(x,y,o):
            x+=o[0]; y+=o[1]; n+=1
            if (x,y)==s.t or s.stop2(x,y,o) or (s.bound and n==s.bound): return (x,y),n
        return None
    def jumps(s,x,y,m):                      # yields (cell, arrival direction, cost)
        if not(m[0] and m[1]):
            r=s.orth(x,y,m)
            if r: yield r[0],m,C(r[1],0)
            return
        k=0
        while True:
            if k:                            # orthogonal jumps "before each diagonal step"; at k=0 they are successors of n anyway
                hit=[]
                for o in((m[0],0),(0,m[1])):
                    r=s.orth(x,y,o)
                    if r: hit.append((r[0],o,C(r[1],k)))
                if s.TP:
                    if hit: yield (x,y),m,C(0,k); return
                else: yield from hit
            if not s.g.legal(x,y,m): return
            x+=m[0]; y+=m[1]; k+=1
            if (x,y)==s.t or s.stop2(x,y,m) or (s.bound and k==s.bound): yield (x,y),m,C(0,k); return
    def h(s,p):
        a,b=abs(p[0]-s.t[0]),abs(p[1]-s.t[1]); return C(max(a,b)-min(a,b),min(a,b))
    def run(s,trace=None,unique=None):
        INF=C(10**9,0); g={s.s:C(0,0)}; d={s.s:None}; par={}; expanded=set(); OPEN={s.s}; seq={s.s:0}; c=0
        fw=lambda n:C(g[n].a+s.w*s.h(n).a,g[n].b+s.w*s.h(n).b)
        while OPEN:
            best=None; ties=[]
            for n in OPEN:
                f=fw(n)
                if best is None or f<best: best=f; ties=[n]
                elif f==best: ties.append(n)
            if unique is not None and len(ties)>1: unique.append(ties)
            n=[lambda:max(ties,key=lambda n:g[n].f()),lambda:min(ties,key=lambda n:g[n].f()),lambda:min(ties,key=lambda n:seq[n]),lambda:max(ties,key=lambda n:seq[n])][s.tie]()
            OPEN.remove(n); expanded.add(n)
            if trace is not None: trace.append((n,d[n],g[n]))
            if n==s.t:
                path=[n]
                while n in par: n=par[n]; path.append(n)
                return g[s.t],path[::-1],len(expanded)
            for m in s.succ(n[0],n[1],d[n]):
                for q,o,k in s.jumps(n[0],n[1],m):
                    ng=g[n]+k
                    if q in expanded: continue          # never re-added once expanded
                    if unique is not None and q in g and ng==g[q] and d[q]!=o: unique.append(('equal g',q))
                    if ng<g.get(q,INF): g[q]=ng; d[q]=o; par[q]=n; OPEN.add(q); c+=1; seq[q]=c
        return None,None,len(expanded)
def dijkstra(grid,s,t):
    D={s:C(0,0)}; H=[(0.0,s)]; done=set()
    while H:
        _,p=heapq.heappop(H)
        if p in done: continue
        done.add(p)
        if p==t: return D[p]
        for m in ALL:
            if grid.legal(p[0],p[1],m):
                q=(p[0]+m[0],p[1]+m[1]); n=D[p]+mc(m)
                if q not in D or n<D[q]: D[q]=n; heapq.heappush(H,(n.f(),q))
