# the example of Figure 2 of Carlson, Harabor and Stuckey (SoCS 2024): the expansions printed there are reproduced
from lit import *
rows=['......#.....','..........#.','............','............','..#.#.#.....']
A,T=(0,3),(11,3); name={(0,3):'A',(9,2):'B',(11,2):'C',(11,0):'D',(9,0):'E',(5,3):'F',(3,3):'G',(11,3):'T'}
def show(title,**k):
    cc=k.pop('cc',False); g=Grid(k.pop('rows',rows),cc); S=Search(g,A,T,k.pop('w',10),**k); tr=[]; r=S.run(tr)
    print(f'{title:34s}','cost',None if r[0] is None else round(r[0].f(),2),'path',None if r[1] is None else [name.get(p,p) for p in r[1]]); print('     expansions:',' '.join(f"{name.get(p,p)}(g={x.f():.1f},fw={x.f()+10*S.h(p).f():.1f})" for p,d,x in tr))
print('optimum',dijkstra(Grid(rows),A,T).f())
show('canonical JPS'); show('BJPS bound 8',bound=8); show('BJPS bound 2',bound=2); show('JPS, turning cells as nodes',turning_nodes=True)
# corner-cutting variant described in the paper: B +1 right, C 1 up, D 1 left, E 1 down, G and F 1 right
show('JPScc on the same map',cc=True)
