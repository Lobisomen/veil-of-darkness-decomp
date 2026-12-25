"""Finds the modules of Turbo C's library in the game: settles the compiler version and names the library functions."""
import os,sys,re
sys.path.insert(0,os.path.dirname(__file__)); import omf,funcscan as F
R=os.path.join(os.path.dirname(__file__),'..','work','compilers')
def find(img,data,mask,step=1):
    rx=b''.join(re.escape(data[i:i+1]) if mask[i] else b'.' for i in range(len(data)))
    return [m.start() for m in re.finditer(b'(?='+rx+b')',img,re.S)]
def run(v,libs=('C0M.OBJ','CM.LIB')):
    res={}
    for n in('CODE.1','CODE.2'):
        img=F.load(n)[0]
        for lib in libs:
            for m in omf.library(os.path.join(R,v,lib)):
                for s in m.segs[1:]:
                    if s['cls']=='CODE' and s['len']>=6 and sum(omf.masked(s)[1])>=5: res[n,lib,m.name,s['name'],s['len']]=(find(img,*omf.masked(s)),m,s)
    return res
if __name__=='__main__':
    A,B=run('TC20'),run('TC201')
    ha,hb=({k for k in X if X[k][0]} for X in(A,B))
    for n in('CODE.1','CODE.2'): print(n,'2.0:',sum(k[0]==n for k in ha),'2.01:',sum(k[0]==n for k in hb))
    print('only 2.0'); [print('  ',k,[hex(x) for x in A[k][0]][:4]) for k in sorted(ha-hb)]
    print('only 2.01'); [print('  ',k,[hex(x) for x in B[k][0]][:4]) for k in sorted(hb-ha)]
    print('both'); [print('  ',k[0],k[2],k[4],[hex(x) for x in A[k][0]][:3],' '.join(A[k][1].publics)[:70]) for k in sorted(ha&hb)]
