"""Compiles src/, links the five programs of the game with TLINK and compares them with the installed game, byte for byte.

    python tools/build.py [--diff] [--as-installed]

The result is in build/: CODE.1, CODE.2, VEIL.COM (launcher), V (graphics driver) and SETUP.COM. They load their pictures, sounds and rooms from the installed game.
build/ holds what the linker made, unchanged. In the installed CODE.2 of GOG three bytes are not as the compiler wrote them (the copy protection is
switched off); they are reported as different. --as-installed also writes a copy with these three bytes changed to build/as-installed/. That copy is patched, not built.
The order of the files below is that of the original: the relocation table and the texts in the data show it."""
import sys,os,struct,shutil,re,time
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
import check as K,funcscan as F
SOUND='music timer.asm beeper midi adlib samples'
GAME='stencil.asm main objects rooms creature pointer talk panels use movie text gates protect save '\
     'scale scale_a.asm scale2 stencil_a.asm memory video clock resource mouse ems moviefil sprites palette unpack_a.asm dosio '+SOUND
INTRO='title intro screen clock1 film film_a.asm memory video resource mouse ems moviefil sprites palette unpack_a.asm dosio exit1 '+SOUND+\
      ' scale scale_a.asm scale2 stencil_a.asm'
LINKS={'CODE.1':INTRO,'CODE.2':GAME}
WORK=os.path.join(K.ROOT,'work','build'); OUT=os.path.join(K.ROOT,'build')
def source(n): return os.path.join(K.ROOT,'src',n if '.' in n else n+'.c')
def original(n): return open(os.path.join(F.G,n),'rb').read()
def link(objects):
    d=os.path.join(WORK,'link'); shutil.rmtree(d,ignore_errors=True); os.makedirs(d); bat=['@echo off','set PATH=c:\\tc20']
    for p,o in objects.items(): shutil.copy(o,os.path.join(d,short(p)+'.obj'))
    for i,(prog,files) in enumerate(LINKS.items(),1):
        names=['c:\\tc20\\c0m']+[short(source(f)) for f in files.split()]
        rows=['+'.join(names[k:k+6]) for k in range(0,len(names),6)]
        open(os.path.join(d,f'l{i}.rsp'),'w',newline='\r\n').write('+\n'.join(rows)+f'\ncode{i}.exe\ncode{i}.map\nc:\\tc20\\cm.lib\n')
        bat+=[f'tlink /c /s @l{i}.rsp > l{i}.txt']
    open(os.path.join(d,'run.bat'),'w',newline='\r\n').write('\n'.join(bat)+'\n'); K.dosbox(d)
    out={}
    for i,prog in enumerate(LINKS,1):
        t=open(os.path.join(d,f'l{i}.txt'),encoding='cp437').read(); print(prog,re.sub(r'\s*\n\s*',' | ',t.strip())[:3000])
        x=os.path.join(d,f'CODE{i}.EXE'); out[prog]=open(x,'rb').read() if os.path.exists(x) else None
    return out
SMALL={'VEIL.COM':('launcher/veil.asm',0x100),'V':('driver/v.asm',0),'SETUP.COM':('setup/setup.c',0)}   # source, bytes to leave out at the start
def link_small():
    """The launcher and the driver are assembled with Turbo Assembler 1.0, the setup program is compiled with Turbo C++ 3.0."""
    d=os.path.join(WORK,'small'); shutil.rmtree(d,ignore_errors=True); os.makedirs(d); out={}
    for p,_ in SMALL.values(): open(os.path.join(d,os.path.basename(p)),'w',newline='\r\n').write(open(os.path.join(K.ROOT,'src',p),encoding='ascii').read())
    bat=['@echo off','set PATH=c:\\tc30;c:\\tasm10']
    for n in('veil','v'): bat+=[f'tasm /ml {n}.asm,{n}.obj,nul,nul; > {n}.txt',f'tlink /c /x {n}.obj,{n}.exe >> {n}.txt']
    bat+=['tcc -c -mt -Ic:\\tc30 setup.c > setup.txt','tlink /t /c /x c:\\tc30\\c0t setup.obj,setup.com,,c:\\tc30\\cs.lib >> setup.txt']
    open(os.path.join(d,'run.bat'),'w',newline='\r\n').write('\n'.join(bat)+'\n'); K.dosbox(d)
    for prog,(p,skip) in SMALL.items():
        n=os.path.splitext(os.path.basename(p))[0]; x=next((q for e in('.COM','.EXE') for q in [os.path.join(d,n.upper()+e)] if os.path.exists(q)),None)
        if not x: print(prog,open(os.path.join(d,n.upper()+'.TXT'),encoding='cp437').read()[-1500:]); out[prog]=None; continue
        b=open(x,'rb').read()
        if x.endswith('.EXE'):   # what EXE2BIN does: only the code, without the header
            h=struct.unpack_from('<14H',b); assert h[3]==0,'the program has relocations'; b=b[h[4]*16+skip:]
        out[prog]=b
    return out
def short(p):
    n,e=os.path.splitext(os.path.basename(p)); return n if len(n)<=8 else n[:7]+n[-1]
def patch(prog,b):
    """A copy with the three bytes that were changed in the installed game (see docs/matching.md)."""
    if prog not in LINKS: return b
    b=bytearray(b); hs=struct.unpack_from('<H',b,8)[0]*16
    for (p,s,o),(now,was) in F.PATCH.items():
        a=hs+s*16+o
        if p==prog and a<len(b) and b[a]==was and original(prog)[a]==now: b[a]=now
    return bytes(b)
def main():
    t0=time.time(); files=[source(f) for f in dict.fromkeys((GAME+' '+INTRO).split())]
    left=set(K.sources())-{os.path.normpath(f) for f in files}
    if left: raise SystemExit('not in a program: '+', '.join(left))
    parts=os.path.join(WORK,'parts'); mods=K.compile_files(files,folder=parts); n=min(4,(len(files)+3)//4); objects={}
    for p,(m,msg) in mods.items():
        if not m: raise SystemExit(f'{os.path.basename(p)} does not compile:\n{msg}')
    for k in range(n):
        for i,p in enumerate(files[k::n]): objects[p]=os.path.join(parts,str(k),f'f{i}.obj')
    out=dict(link(objects),**link_small()); os.makedirs(OUT,exist_ok=True); same=known=0; problems=addresses()
    for prog,b in out.items():
        if not b: print(prog,'was not linked'); continue
        o=original(prog); mine=b; open(os.path.join(OUT,prog),'wb').write(mine); like=patch(prog,b)
        if '--as-installed' in sys.argv: os.makedirs(os.path.join(OUT,'as-installed'),exist_ok=True); open(os.path.join(OUT,'as-installed',prog),'wb').write(like)
        if mine==o: same+=1; print(f'{prog}: the same, all {len(o)} bytes'); continue
        if like==o:
            known+=1; d=[i for i in range(len(o)) if o[i]!=mine[i]]; print(f'{prog}: {len(o)-len(d)} of {len(o)} bytes are the same. {len(d)} differ, at {", ".join("%x"%i for i in d)}: only those that were changed in the installed copy'); continue
        d=[i for i in range(min(len(o),len(mine))) if o[i]!=mine[i]]; print(f'{prog}: {len(mine)} bytes, the game has {len(o)}; {len(d)} differ, the first at {d[0] if d else min(len(o),len(mine)):x}')
        if '--diff' in sys.argv: (explain if prog in LINKS else plain)(o,mine)
    print(f'{same} of {len(out)} programs are the same as the installed ones'+(f', {known} but for the bytes changed there' if known else '')+f' ({time.time()-t0:.0f} seconds)')
    n=len(set(re.findall(r'^#include "(\w+)\.tab"','\n'.join(open(f,encoding='ascii').read() for f in files),re.M))); print(f'taken from the installed game while building: {n} tables (texts, sounds, colors, levels)'); return same+known==len(out) and not problems
def addresses():
    """Every address in the headers and in front of the functions, against the maps of the linker."""
    problems=0
    for i,prog in enumerate(LINKS,1):
        m={}; right=0
        for s,o,n in re.findall(r'([0-9A-F]{4}):([0-9A-F]{4})\s+(?:Abs\s+)?(\S+)',open(os.path.join(WORK,'link',f'CODE{i}.MAP'),encoding='cp437').read().split('Publics by Value')[-1]): m.setdefault(n,set()).add((int(s,16),int(o,16)))
        want=[(n,(K.DS[prog],w[1]) if w[0]=='data' else w[1:]) for n,w in K.known(prog).items() if n not in('interrupt','void')]+[(n,w[1:]) for p in K.sources() for n,w in K.addresses(p).items() if w[0]==prog]
        for n,w in want:
            if w in m.get('_'+n,m.get(n.upper(),())): right+=1
            else: problems+=1; print(f'{prog} {n}: should be at {w[0]:04x}:{w[1]:04x}, the linker put it at',', '.join(f'{a:04x}:{b:04x}' for a,b in m.get('_'+n,m.get(n.upper(),()))) or 'no place')
        print(f'{prog}: {right} of {len(want)} addresses of variables and functions are right')
    return problems
def plain(o,m):
    for i in [i for i in range(min(len(o),len(m))) if o[i]!=m[i]][:20]: print(f'   {i:04x} {o[i]:02x} / {m[i]:02x}')
def explain(o,m):
    h=[struct.unpack_from('<14H',x) for x in(o,m)]; print('  header game',[hex(x) for x in h[0]]); print('  header mine',[hex(x) for x in h[1]])
    r=[[struct.unpack_from('<HH',x,y[12]+4*i) for i in range(y[3])] for x,y in zip((o,m),h)]
    a=next((i for i,(x,y) in enumerate(zip(*r)) if x!=y),None)
    if a is not None: print('  relocations from',a,[f'{s:x}:{q:x}' for q,s in r[0][a-3:a+9]],[f'{s:x}:{q:x}' for q,s in r[1][a-3:a+9]])
    print('  relocations only in the game',len(set(r[0])-set(r[1])),'only in mine',len(set(r[1])-set(r[0])))
    x,y=[z[g[4]*16:] for z,g in zip((o,m),h)]; runs=[]
    for i in range(min(len(x),len(y))):
        if x[i]!=y[i]:
            if runs and i-runs[-1][1]<8: runs[-1][1]=i
            else: runs.append([i,i])
    print('  differences in the image',len(runs)); [print(f'   {a:05x}-{b:05x}',x[a:min(b+1,a+16)].hex(' '),'/',y[a:min(b+1,a+16)].hex(' ')) for a,b in runs[:40]]
if __name__=='__main__': sys.exit(0 if main() else 1)
