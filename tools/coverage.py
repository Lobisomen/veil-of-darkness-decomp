"""Are all bytes of the game's own code segments covered by functions that compile to the same bytes?
Takes the real length of every compiled function, jump tables included. Needs config/functions.csv for the assembly parts."""
import sys,os,csv,io,contextlib; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import check as K
seen={}; old=K.compare
def compare(mod,n,w,*a):
    r=old(mod,n,w,*a); seen[w]=(n,len(r[1]),not r[0]); return r
K.compare=compare; REST='--rest' in sys.argv; sys.argv=['check.py','--folder=build_cover']
with contextlib.redirect_stdout(io.StringIO()): K.main()
rows=list(csv.DictReader(open(K.TABLE,encoding='utf8')))
for prog in('CODE.1','CODE.2'):
    img=K.IMG[prog][0]; segs=sorted({int(r['address'][:4],16) for r in rows if r['program']==prog and r['difficulty']!='library'}|{K.DS[prog]}|{int(r['address'][:4],16) for r in rows if r['program']==prog})
    own=bytearray(len(img))
    for r in rows:
        if r['program']==prog and r['difficulty'] in('assembly','library'):
            a=int(r['address'][:4],16)*16+int(r['address'][5:],16); own[a:a+int(r['size'])]=b'\2'*int(r['size'])
    for (p,s,o),(n,z,ok) in seen.items():
        if p==prog and ok: a=s*16+o; own[a:a+z]=b'\1'*z
    game={int(r['address'][:4],16) for r in rows if r['program']==prog and r['difficulty'] in('easy','medium','hard','very hard')}
    for s in sorted(game):
        e=min([x for x in segs if x>s]+[K.DS[prog]])*16; part=own[s*16:e]; a=0; print(prog,f'{s:04x}','bytes',len(part),'mine',part.count(1),'assembly/library',part.count(2),'open',part.count(0))
        while a<len(part):
            if part[a]: a+=1; continue
            b=a
            while b<len(part) and not part[b]: b+=1
            if b-a>1 or img[s*16+a]: print(f'   {s:04x}:{a:04x} {b-a:5d} {img[s*16+a:s*16+min(b,a+16)].hex()}')
            a=b
    if REST:
        for r in rows:
            if r['program']!=prog or r['difficulty'] not in('assembly','library') or int(r['address'][:4],16) not in game: continue
            a=int(r['address'][:4],16)*16+int(r['address'][5:],16)
            if 2 in own[a:a+int(r['size'])]: print('   not mine:',r['address'],r['size'],r['part'],r['name'],r['status'],img[a:a+int(r['size'])].hex()[:60])
