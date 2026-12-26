"""Find functions in CODE.1 / CODE.2: call targets (near, relocated far), relocated far pointers in data and
Turbo C prologues, with recursive descent. Writes work/funcs_<n>.csv and prints a summary per code segment."""
import struct,sys,collections,csv,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import settings
from capstone import *
G=settings.get('game'); OUT=os.path.join(settings.ROOT,'work'); os.makedirs(OUT,exist_ok=True)
md=Cs(CS_ARCH_X86,CS_MODE_16)
JCC=set("jo jno jb jae je jne jbe ja js jns jp jnp jl jge jle jg jcxz loop loope loopne".split())
PATCH={('CODE.2',0x50,0x0fcb):(0x0a,0x0b),('CODE.2',0x50,0x1003):(0xeb,0x74),('CODE.2',0x50,0x2b32):(0xeb,0x74)}   # (now, was): changed in the copy from GOG; read as on the disks of 1993
def load(n):
    d=open(os.path.join(G,n),'rb').read(); h=struct.unpack('<14H',d[:28]); hs=h[4]*16
    img=d[hs:h[2]*512-(512-h[1] if h[1] else 0)]
    for (p,s,o),(now,was) in PATCH.items():
        if p==n and img[s*16+o]==now: img=img[:s*16+o]+bytes([was])+img[s*16+o+1:]
    rel=set()
    for i in range(h[3]):
        o,s=struct.unpack_from('<HH',d,h[12]+4*i); rel.add(s*16+o)
    return img,rel,h
def scan(n):
    img,rel,h=load(n)
    segs=sorted({struct.unpack_from('<H',img,r)[0] for r in rel})
    ds=struct.unpack_from('<H',img,1)[0]              # c0: mov dx,DGROUP / mov cs:[..],dx
    code=[s for s in segs if s<ds]
    def segend(s):
        i=code.index(s); return (code[i+1] if i+1<len(code) else ds)*16
    starts={}; work=[]; owner={}
    def add(seg,off,why):
        l=seg*16+off
        if seg in code and l<ds*16 and off<0x10000:
            if l not in starts: starts[l]=(seg,off,why); work.append((seg,off))
    add(h[11],h[10],'entry')
    far=[r for r in rel if r>=2 and struct.unpack_from('<H',img,r)[0] in code]
    for r in far:
        s=struct.unpack_from('<H',img,r)[0]; o=struct.unpack_from('<H',img,r-2)[0]
        if img[r-3]==0x9a: add(s,o,'farcall')
        if img[r-1]==0xb8 and img[r+2:r+4]==b'\x50\xb8' and img[r+6]==0x50: add(s,struct.unpack_from('<H',img,r+4)[0],'pointer')   # push segment, push offset: the address of a function
    funcs={}
    if img[0x500+0xd59:0x500+0xd5c]==b'\xcb\xcb\x8b': add(0x50,0xd5a,'by hand')      # an empty function of CODE.2 that nothing calls
    if img[0x530:0x539]==b'\x5d\xca\x08\0\x9a\x0f\0\xc2\x07': add(0x53,4,'by hand')                         # CODE.1: only its address is given to the engine (push cs, offset 4)
    for q in (0x192f,0xedc): add(q,0x14e,'table') if q in code and img[q*16+0x14e:q*16+0x150]==b'\xf7\xd0' else None   # a handler for the timer interrupt that no call shows
    def descend(seg,off):
        base=seg*16; todo=[off]; seen={}; calls=set(); ints=set(); ports=False
        while todo:
            o=todo.pop()
            while o not in seen and base+o<ds*16:
                try: ins=next(md.disasm(img[base+o:base+o+15],o))
                except StopIteration: seen[o]=1; break
                seen[o]=ins.size; m=ins.mnemonic
                nx=o+ins.size; op=ins.op_str
                if m=='call' and op.startswith('0x'): t=int(op,16)&0xffff; calls.add(base+t); add(seg,t,'nearcall')
                elif m=='lcall' and ins.bytes[0]==0x9a:
                    a,b=struct.unpack('<HH',ins.bytes[1:5]); calls.add(b*16+a)
                elif m=='int': ints.add(op)
                elif m in('in','out','outsb','insb'): ports=True
                if m in JCC: todo.append(int(op,16)&0xffff)
                elif m=='jmp':
                    if op.startswith('0x'): o=int(op,16)&0xffff; continue
                    if img[base+o:base+o+3] == b'\x2e\xff\xa7':     # jmp cs:[bx+table]
                        t=struct.unpack_from('<H',img,base+o+3)[0]; k=t; lim=0xffff
                        while k<lim and k<t+512:
                            v=struct.unpack_from('<H',img,base+k)[0]
                            if not(off<=v<off+0x4000) : break
                            if v>=t: lim=min(lim,v)
                            todo.append(v); k+=2
                    if img[base+o:base+o+3] == b'\x2e\xff\x67':     # switch by value: table of values, then of targets
                        at=img.rfind(b'\xbb',base+o-24,base+o); cnt=struct.unpack_from('<H',img,at-2)[0]; t=struct.unpack_from('<H',img,at+1)[0]
                        if img[at-3]==0xb9 and cnt*2==img[base+o+3]: todo+=[struct.unpack_from('<H',img,base+t+cnt*2+2*k)[0] for k in range(cnt)]
                    break
                if m in('ret','retf','iret','ljmp','hlt'): break
                o=nx
        return seen,calls,ints,ports
    def drain():
        while work:
            s,o=work.pop()
            seen,c,i,p=descend(s,o); funcs[s*16+o]=(s,o,seen,c,i,p)
            for k,z in seen.items():
                for q in range(z): owner.setdefault(s*16+k+q,s*16+o)
    drain()
    # uncovered prologues (functions reached only through pointers or never)
    for i in range(len(code)):
        s=code[i]; a=s*16
        while a<segend(s)-3:
            if a not in owner and img[a]==0x55 and img[a+1:a+3] in(b'\x8b\xec',b'\x89\xe5'):
                add(s,a-s*16,'prologue'); drain()
            a+=1
    # pushes si/di without frame, right after a ret
    for s in code:
        for a in range(s*16+1,segend(s)-2):
            if a not in owner and img[a-1] in(0xc3,0xcb,0xcf) and (a-1) in owner and img[a]!=0 and any(b in img[a:a+700] for b in(0xcb,0xc3,0xcf)):
                add(s,a-s*16,'after-ret'); drain()
    rows=[]
    for l,(s,o,seen,c,i,p) in sorted(funcs.items()):
        size=sum(seen.values()); end=max(k+z for k,z in seen.items())
        pro=img[l:l+3]==b'\x55\x8b\xec'; f=img[l:l+1]
        rows.append(dict(seg=f"{s:04x}",off=f"{o:04x}",size=size,why=starts[l][2],frame=int(pro),ret=''.join(sorted({ {0xc3:'n',0xcb:'f',0xcf:'i',0xc2:'N',0xca:'F'}.get(img[s*16+k],'') for k in seen})),
             ints=' '.join(sorted(i)),ports=int(p),callees=len(c),insns=len(seen)))
    with open(os.path.join(OUT,f"funcs_{n[-1]}.csv"),'w',newline='') as fh:
        w=csv.DictWriter(fh,rows[0].keys()); w.writeheader(); w.writerows(rows)
    print(n,'DGROUP',hex(ds),'functions',len(rows),'code bytes',ds*16,'covered',len(owner))
    for s in code:
        r=[x for x in rows if x['seg']==f"{s:04x}"]; cov=sum(1 for a in range(s*16,segend(s)) if a in owner)
        print(f"  {s:04x} len {segend(s)-s*16:6d} cov {cov:6d} funcs {len(r):4d} framed {sum(x['frame'] for x in r):4d} rets {collections.Counter(x['ret'] for x in r)}  ports {sum(x['ports'] for x in r)} ints {sorted(set(' '.join(x['ints'] for x in r).split()))}")
    return img,rel,funcs,starts,owner,code,ds
if __name__=='__main__':
    for n in('CODE.1','CODE.2'): scan(n)
