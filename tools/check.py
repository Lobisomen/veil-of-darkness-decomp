"""Compiles src/ with Turbo C 2.0 and compares every function with the game, byte for byte.

    python tools/check.py [FILE ...] [--show] [--record] [--options="-mm -O"]
                                                             [--folder=NAME]

--folder: another place in work/ for the compiler's files, needed when several checks run at the same time.

In a C file every function has its address in a comment in front: /* CODE.2 122e:0a00 */
Variables and functions that are used but not defined need an address in a header: "extern int x; /* 9437 */" is offset
9437 of the data segment, "/* 122e:1777 */" a function. Library functions are found by libmatch.py.
A function counts as the same only if all bytes agree AND every address in it is the address of the thing it names.
A function marked "stub" is not written yet: it stands in the file so that calls to it are near, and is not counted.
Texts are compared by content. A file with inline assembly goes through TCC -S and Turbo Assembler.
In an .asm file the comment is "; CODE.2 192f:001d name"."""
import sys,os,re,glob,struct,subprocess,shutil,csv
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.dirname(HERE); sys.path.insert(0,HERE)
import omf,libmatch,tables,settings,funcscan as F
COMPILERS=os.path.join(ROOT,'work','compilers'); TABLE=os.path.join(ROOT,'config','functions.csv'); OPTIONS='-mm -O'   # -d is off: the game's data repeats texts
CONF='[sdl]\noutput=surface\n[dosbox]\nmemsize=16\n[cpu]\ncore=dynamic\ncycles=max\n[mixer]\nnosound=true\n[autoexec]\n@echo off\nmount c "%s"\nmount d "%s"\nd:\ncall run.bat\nexit\n'
def dosbox(folder):
    """Runs run.bat of a folder in DOSBox, without a window. C: has the compilers, D: is the folder."""
    conf=os.path.join(folder,'dosbox.conf'); open(conf,'w',newline='\r\n').write(CONF%(COMPILERS,folder))
    subprocess.run([os.path.join(settings.get('dosbox'),'DOSBox.exe'),'-noconsole','-conf',conf],cwd=folder,timeout=100,env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy'))
def compile_files(paths,options=OPTIONS,folder=None):
    """Returns {path: (Module or None, messages)}. Several DOSBoxes at a time, each with its own folder; 4 at most."""
    from concurrent.futures import ThreadPoolExecutor
    folder=folder or os.path.join(ROOT,'work','build'); n=min(4,(len(paths)+3)//4) or 1; out={}
    with ThreadPoolExecutor(n) as e:
        for d in e.map(lambda i: compile_part(paths[i::n],options,os.path.join(folder,str(i))),range(n)): out.update(d)
    return {p:out[p] for p in paths}
def compile_part(paths,options,folder):
    shutil.rmtree(folder,ignore_errors=True); os.makedirs(folder)
    for h in glob.glob(os.path.join(ROOT,'src','*.h')): open(os.path.join(folder,os.path.basename(h)),'w',newline='\r\n').write(open(h,encoding='ascii').read())   # Turbo C wants DOS line ends
    tables.write(os.path.join(ROOT,'src'),folder,IMG,DS)
    bat=['@echo off','set PATH=c:\\tc20;c:\\tasm10']
    for i,p in enumerate(paths):
        t=open(p,encoding='ascii').read(); m=re.search(r'/\* options: (.*?) \*/',t); o=m[1] if m else options
        if p.endswith('.asm'):
            open(os.path.join(folder,f'f{i}.asm'),'w',newline='\r\n').write(t); bat+=[f'tasm /ml f{i}.asm,f{i}.obj,nul,nul; > f{i}.txt']; continue
        open(os.path.join(folder,f'f{i}.c'),'w',newline='\r\n').write(t)
        if re.search(r'^\s*asm\b',t,re.M): bat+=[f'tcc -S {o} -Ic:\\tc20 f{i}.c > f{i}.txt',f'tasm /ml f{i}.asm,f{i}.obj,nul,nul; >> f{i}.txt']
        else: bat+=[f'tcc -c {o} -Ic:\\tc20 f{i}.c > f{i}.txt']
    open(os.path.join(folder,'run.bat'),'w',newline='\r\n').write('\n'.join(bat)+'\n')
    dosbox(folder)
    out={}
    for i,p in enumerate(paths):
        o=os.path.join(folder,f'f{i}.obj'); x=os.path.join(folder,f'f{i}.txt'); msg=open(x,encoding='cp437').read() if os.path.exists(x) else 'nothing came back'
        out[p]=(omf.Module(open(o,'rb').read()) if os.path.exists(o) else None,msg)
        if out[p][0]: out[p][0].rigid=p.endswith('.asm')
    return out
def sources(): return sorted(glob.glob(os.path.join(ROOT,'src','*.c'))+glob.glob(os.path.join(ROOT,'src','*.asm')))
def addresses(path):
    """{(program,name): address} of functions defined in a file, in order; address is linear."""
    t=open(path,encoding='ascii').read(); d={}
    if path.endswith('.asm'): return {m[4]:(m[1],int(m[2],16),int(m[3],16)) for m in re.finditer(r'(?m)^; (CODE\.[12]) ([0-9a-f]{4}):([0-9a-f]{4}) (\w+)',t)}
    for m in re.finditer(r'/\* (CODE\.[12]) ([0-9a-f]{4}):([0-9a-f]{4})(?: [^*]*)?\*/\s*(?:[\w*]+\s+)*?[\w* ]*?\**(\w+)\s*\(',t): d[m[4]]=(m[1],int(m[2],16),int(m[3],16))
    return d
def known(prog='CODE.2'):
    """{name: ('data', offset) or ('code', seg, off)} from the headers. A header that starts with "/* CODE.1" is about CODE.1;
    there, "/* also ticks 299c */" gives the address of something that another header declares."""
    d={}
    for h in glob.glob(os.path.join(ROOT,'src','*.h')):
        t=open(h,encoding='ascii').read()
        if t.startswith('/* CODE.1')!=(prog=='CODE.1'): continue
        for m in re.finditer(r'/\* also (\w+) (?:([0-9a-f]{4}):)?([0-9a-f]{4}) \*/',t): d[m[1]]=('code',int(m[2],16),int(m[3],16)) if m[2] else ('data',int(m[3],16))
        for m in re.finditer(r'^extern [^;]*?\((?:far )?\*(\w+)(?:\[\w*\])?\)\([^;]*\);\s*/\* ([0-9a-f]{4}) \*/',open(h,encoding='ascii').read(),re.M): d[m[1]]=('data',int(m[2],16))
        for m in re.finditer(r'^(?:extern )?[^/\n#]*?\b(\w+)\s*(?:\[[^\]]*\]|\([^;]*\))*\)?\s*(?:\([^;]*\))?;\s*/\* (?:([0-9a-f]{4}):)?([0-9a-f]{4})\b',open(h,encoding='ascii').read(),re.M):
            d[m[1]]=('code',int(m[2],16),int(m[3],16)) if m[2] else ('data',int(m[3],16))
    return d
_lib={}
def library(prog):
    if not _lib:
        for (n,l,mod,seg,ln),(hits,m,s) in libmatch.run('TC20').items():
            if len(hits)==1:
                for a,(g,o) in m.publics.items():
                    if m.segs[g] is s: _lib[n,a]=hits[0]+o
    return {a:v for (n,a),v in _lib.items() if n==prog}
IMG={n:F.load(n) for n in('CODE.1','CODE.2')}
DS={n:struct.unpack_from('<H',IMG[n][0],1)[0] for n in IMG}
def compare(mod,name,where,defs,kn):
    """Returns (list of problems, my bytes with addresses filled in, original bytes)."""
    prog,seg,off=where; img=IMG[prog][0]; ds=DS[prog]*16; lib=library(prog); bad=[]
    pub='_'+name if '_'+name in mod.publics else name.upper()
    if pub not in mod.publics: return ['not in the object file'],b'',b''
    g,start=mod.publics[pub]; s=mod.segs[g]; ends=[o for a,(h,o) in mod.publics.items() if h==g and o>start]; end=min(ends+[s['len']])
    mine=bytearray(s['data'][start:end]); orig=img[seg*16+off:seg*16+off+len(mine)]
    where_is={('_'+k if '_'+k in mod.publics else k.upper()):v for k,v in defs.items()}
    fixed=set()
    def target(t,extra,inplace):
        """linear address of a fixup's target, or a problem"""
        if t[0]=='ext':
            n=t[1]; k=kn.get(n[1:]) or kn.get(n.lower())
            if k: return (ds+k[1] if k[0]=='data' else k[1]*16+k[2]),k
            if n[1:] in defs: k=defs[n[1:]]; return k[1]*16+k[2],('code',k[1],k[2])
            if n in lib: return lib[n],None
            raise LookupError('no address known for '+n)
        raise LookupError('?')
    for o,k,rel,t,e in s['fix']:
        if not start<=o<end: continue
        a=o-start; w=omf.WIDTH[k]; fixed.update(range(a,a+w)); inplace=struct.unpack_from('<H',mine,a)[0]
        have=orig[a:a+w]
        if t[0] in('seg','group'):
            tseg=mod.segs[t[1]] if t[0]=='seg' else None
            if tseg is s:                                                        # own code: table or call
                v=inplace+e; n=[x for x,(h,q) in mod.publics.items() if h==g and q==v and x in where_is]
                if start<v<end and k in(1,5) and not rel: mine[a:a+2]=struct.pack('<H',(off+v-start)&0xffff); continue
                if start<v<end and rel or not n and mod.rigid:                       # a long jump inside the function, or data in an assembly file
                    n=off+v-start&0xffff; mine[a:a+w]=struct.pack('<H',n-(off+a+2)&0xffff) if rel else struct.pack('<HH',n,seg) if k==3 else struct.pack('<H',seg if k==2 else n); continue
                if not n: bad.append(f'{a:x}: points into the file at {v:x}'); continue
                _,ts,to=where_is[n[0]]
                if ts!=seg and k!=3: bad.append(f'{a:x}: {n[0]} is in another segment'); continue
                if rel: mine[a:a+2]=struct.pack('<H',(to-(off+a+2))&0xffff)
                elif k==3: mine[a:a+4]=struct.pack('<HH',to,ts)
                elif k==2: mine[a:a+2]=struct.pack('<H',ts)
                else: mine[a:a+2]=struct.pack('<H',to)
                continue
            if k==2: mine[a:a+2]=struct.pack('<H',DS[prog]); continue
            d=tseg['data'] if tseg else None                                        # a text
            if d is None: bad.append(f'{a:x}: data by group'); continue
            v=inplace+e; there=struct.unpack('<H',have)[0]
            if any(h==t[1] and n[1:] in kn and kn[n[1:]][1]+v-o&0xffff==there for n,(h,o) in mod.publics.items()): mine[a:a+2]=have; continue   # a variable of this file
            z=d.find(b'\0',v); text=bytes(d[v:z+1])
            if tseg['cls']=='DATA' and img[ds+there:ds+there+len(text)]==text: mine[a:a+2]=have
            else: bad.append(f'{a:x}: text {text!r} is not at {there:04x}')
            continue
        try: addr,k2=target(t,e,inplace)
        except LookupError as x: bad.append(f'{a:x}: {x}'); mine[a:a+w]=have; continue
        if rel: v=(addr-(seg*16+off+a+2)+(inplace+e if inplace not in(0,) else 0))&0xffff; mine[a:a+2]=struct.pack('<H',v)
        elif k==3:
            o2,s2=struct.unpack('<HH',have); mine[a:a+4]=have if s2*16+o2==addr and a+seg*16+off+2 in IMG[prog][1] else struct.pack('<HH',addr&15,addr>>4)
        elif k in(1,5):
            b=k2[1] if k2 and k2[0]=='data' else k2[2] if k2 else addr&15; mine[a:a+2]=struct.pack('<H',(b+inplace+e)&0xffff)
        elif k==2: mine[a:a+2]=struct.pack('<H',DS[prog] if k2 and k2[0]=='data' else k2[1])
        else: bad.append(f'{a:x}: fixup kind {k}')
    a=0                                                                             # calls inside the file have no fixup
    for i in F.md.disasm(bytes(mine),0):
        if i.mnemonic=='call' and i.bytes[0]==0xe8 and i.address+1 not in fixed:
            v=start+int(i.op_str,16)&0xffff; n=[x for x,(h,o) in mod.publics.items() if h==g and o==v]
            if n and n[0] in where_is: mine[i.address+1:i.address+3]=struct.pack('<H',(where_is[n[0]][2]-(off+i.address+3))&0xffff)
            else: bad.append(f'{i.address:x}: call to something unknown in the file')
    if bytes(mine)!=orig: bad.insert(0,'%d of %d bytes differ'%(sum(x!=y for x,y in zip(mine,orig)),len(mine)))
    return bad,bytes(mine),orig
def dis(b,base):
    return ['%04x %-14s %s %s'%(i.address,bytes(i.bytes).hex(),i.mnemonic,i.op_str) for i in F.md.disasm(b,base)]
def learn(mod,name,where,kn,twin,seen,own,at2):
    """The same function in CODE.1: takes the addresses of variables and functions from its bytes. Each name must have
    the same address everywhere; a function whose place in CODE.1 is known must be called there."""
    prog,seg,off=where; img=IMG[prog][0]; bad=[]; pub='_'+name if '_'+name in mod.publics else name.upper()
    g,start=mod.publics[pub]; s=mod.segs[g]; end=min([o for a,(h,o) in mod.publics.items() if h==g and o>start]+[s['len']]); lib=library(prog)
    for o,k,rel,t,e in s['fix']:
        if start<=o<end and t[0]=='seg' and k in(1,5) and mod.segs[t[1]] is not s:      # a variable that this file defines: CODE.2 shows which one
            v=struct.unpack_from('<H',s['data'],o)[0]+e; there=struct.unpack_from('<H',IMG['CODE.2'][0],at2+o-start)[0]
            for n,(h,q) in mod.publics.items():
                if h==t[1] and n[1:] in kn and kn[n[1:]][1]+v-q&0xffff==there:
                    w=('data',struct.unpack_from('<H',img,seg*16+off+o-start)[0]-(v-q)&0xffff)
                    if seen.setdefault(n[1:],[w,0])[0]!=w: bad.append(f'{n[1:]} has two addresses in CODE.1: {seen[n[1:]][0]} and {w}')
                    seen[n[1:]][1]+=1
            continue
        if not start<=o<end or t[0]!='ext' or t[1] in lib and t[1][1:] not in kn: continue
        n=t[1][1:] if t[1][1:] in kn else t[1].lower(); a=seg*16+off+o-start; add=struct.unpack_from('<H',s['data'],o)[0]+e
        if n not in kn: continue
        want=twin.get(kn[n][1:]) if kn[n][0]=='code' else None
        if n in own: want=own[n][1:]                                                 # CODE.1 has a version of its own
        if kn[n][0]=='data':
            if k not in(1,5): continue
            v=('data',struct.unpack_from('<H',img,a)[0]-add&0xffff)
        elif rel: v=('code',seg,struct.unpack_from('<H',img,a)[0]+off+o-start+2&0xffff)
        elif k==3: v=('code',struct.unpack_from('<H',img,a+2)[0],struct.unpack_from('<H',img,a)[0])
        elif want: v=('code',*want)                                                  # address taken in halves: compare() checks it
        else: continue
        if want and want!=v[1:]: bad.append(f'{n} is at {want[0]:04x}:{want[1]:04x} in CODE.1, called at {v[1]:04x}:{v[2]:04x}')
        if seen.setdefault(n,[v,0])[0]!=v: bad.append(f'{n} has two addresses in CODE.1: {seen[n][0]} and {v}')
        seen[n][1]+=1
    return bad
def twins(paths,objs,kn,alldefs,state,own):
    """Compares the functions that CODE.1 has too with CODE.1 itself."""
    rows=[r for r in csv.DictReader(open(TABLE,encoding='utf8')) if r['program']=='CODE.1' and r['same_as_code2']]
    ad=lambda x:tuple(int(v,16) for v in x.split(':')); twin={ad(r['same_as_code2'].split()[0]):ad(r['address']) for r in rows}
    defs={n:('CODE.1',*twin[w[1:]]) for n,w in alldefs.items() if w[0]=='CODE.2' and w[1:] in twin}; kn2={**kn,**{n:('code',*w[1:]) for n,w in alldefs.items() if n not in kn}}
    seen={}; todo=[]; good=0
    for p in paths:
        for n,w in addresses(p).items():
            if w[0]=='CODE.2' and own.get(n,(0,))[1:]==twin.get(w[1:],1): continue                                                        # CODE.1 has a version of its own, checked as such
            if w[0]=='CODE.2' and w[1:] in twin and state.get(w,(0,0))[1]=='matched': todo.append((p,n,w,('CODE.1',*twin[w[1:]]),learn(objs[p][0],n,('CODE.1',*twin[w[1:]]),kn2,twin,seen,own,w[1]*16+w[2])))
    kn1={n:v[0] for n,v in seen.items()}
    for p,n,w,v,bad in todo:
        b,_,_=compare(objs[p][0],n,v,defs,kn1); bad+=b; state[v]=(n,'drafted' if bad else 'matched'); good+=not bad
        if bad: print(f'CODE.1 {n} {v[1]:04x}:{v[2]:04x}:','; '.join(bad[:4]))
    print(f'{good} of {len(todo)} functions are the same in CODE.1 too; {len(kn1)} names have an address there, {sum(v[1]==1 for v in seen.values())} of them used once only')
    return kn1,defs
def main():
    names=[a for a in sys.argv[1:] if a[0]!='-']; options=next((a[10:] for a in sys.argv if a.startswith('--options=')),OPTIONS)
    paths=[os.path.join(ROOT,'src',n if '.' in n else n+'.c') for n in names] or sources()
    kn=known(); d1={};d2={}
    for p in sources():
        for n,w in addresses(p).items(): (d1 if w[0]=='CODE.1' else d2)[n]=w
    every=sources(); one=any(w[0]=='CODE.1' for p in paths for w in addresses(p).values())   # CODE.1 needs the addresses learned from all files
    objs=compile_files(every if one else paths,options,next((os.path.join(ROOT,'work',a[9:]) for a in sys.argv if a.startswith('--folder=')),None)); good=[];tot=0
    sizes={(r['program'],r['address']):int(r['size']) for r in csv.DictReader(open(TABLE,encoding='utf8'))}
    state={}
    for p in paths:
        warn=[l for l in objs[p][1].splitlines() if re.search('Error|Warning|error|warning',l) and 'is never used' not in l and 'should return a value' not in l and not re.search(r'\b0 (Warning|Severe)',l)]
        if warn: print(os.path.basename(p),*warn[:12],sep='\n   ')
    def check(p,prog,defs,kn):
        nonlocal tot
        mod=objs[p][0]; stubs=set(re.findall(r'/\* CODE\.\d ([0-9a-f:]+) stub \*/',open(p,encoding='ascii').read()))
        for n,w in addresses(p).items():
            ad=f'{w[1]:04x}:{w[2]:04x}'
            if w[0]!=prog or ad in stubs: continue                                    # a stub is only there so that calls to it are near
            tot+=1
            if not mod: state[w]=(n,'todo'); continue
            bad,a,b=compare(mod,n,w,defs,kn)
            z=sizes.get((w[0],ad))
            if z is None: bad.append('no such function in functions.csv')
            elif z>len(a): bad.append(f'the original is longer: {z}, mine {len(a)}')
            state[w]=(n,'drafted' if bad else 'matched')
            if not bad: good.append(n); continue
            print(f'{os.path.basename(p)} {n} {ad}:','; '.join(bad[:4]))
            if '--show' in sys.argv:
                img=IMG[w[0]][0]; b=img[w[1]*16+w[2]:w[1]*16+w[2]+max(z or 0,len(a))]
                import difflib
                x,y=[[l.split(' ',1)[1] for l in dis(q,w[2])] for q in(a,b)]
                for l in difflib.unified_diff(x,y,'mine','game',lineterm='',n=1): print('     ',l)
    for p in paths: check(p,'CODE.2',d2,kn)
    n2=tot; asked=list(good)
    if one:
        for p in every:
            if p not in paths: check(p,'CODE.2',d2,kn)
        good=asked; tot=n2                              # not asked for: only their addresses count
    learned,twin_defs=twins(every if one else paths,objs,kn,d2,state,d1) if one or not names else ({},{})
    own1=known('CODE.1')
    for n,v in own1.items():
        if learned.get(n,v)!=v: print(f'{n}: the header says {v}, the code {learned[n]}')
    for p in paths: check(p,'CODE.1',{**twin_defs,**d1},{**learned,**own1})
    if tot>n2: print(f'{tot-n2} of them are only in CODE.1')
    print(f'{len(good)} of {tot} functions are the same')
    if not names: report(state)
    if '--record' in sys.argv:
        q=TABLE; rows=list(csv.DictReader(open(q,encoding='utf8')))
        for r in rows:
            k=(r['program'],*[int(v,16) for v in r['address'].split(':')])
            if k in state:
                n,s=state[k]; r['name'],r['status']=n,s
        with open(q,'w',newline='',encoding='utf8') as f: w=csv.DictWriter(f,rows[0]); w.writeheader(); w.writerows(rows)
def report(state):
    """What the comparison did not cover: functions without source, gaps and overlaps in the code of the game."""
    rows=list(csv.DictReader(open(TABLE,encoding='utf8'))); key=lambda r:(r['program'],*[int(v,16) for v in r['address'].split(':')])
    lost=[r for r in rows if r['status']!='library' and key(r) not in state]; bad=[r for r in rows if key(r) in state and state[key(r)][1]!='matched']
    print(f"not compared: {sum(r['status']=='library' for r in rows)} functions of the C library (they come from cm.lib), {len(lost)} without source",*[r['program']+' '+r['address']+' '+r['name'] for r in lost[:9]])
    for prog in IMG:
        last=(0,''); over=0
        for r in sorted((r for r in rows if r['program']==prog and r['status']!='library'),key=lambda r:key(r)):
            a=key(r)[1]*16+key(r)[2]
            if a<last[0]: over+=1; print(f"{prog}: {r['address']} {r['name']} overlaps {last[1]}")
            last=(a+int(r['size']),r['name'])
        if not over: print(f'{prog}: no overlaps between the functions of the game')
    print('gaps: tools/coverage.py; the whole files, with data and layout: tools/build.py; planted errors: tools/selftest.py')
if __name__=='__main__': main()
