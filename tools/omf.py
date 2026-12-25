"""Reads Borland object files and libraries (OMF)."""
import struct

class Module:
    """name; segs [{name, cls, data, len, fix}]; publics {name: (segment number, offset)}; externs.
    fix is a list of (offset, kind, self_relative, target, extra); kind 1 = offset, 2 = segment, 3 = both."""
    def __init__(s,raw,at=0):
        s.names=[None]; s.segs=[None]; s.groups=[None]; s.ext=[None]; s.publics={}; s.name=''; th={}; last=None; s.comments=[]; s.communal={}
        while True:
            k=raw[at]; n,=struct.unpack_from('<H',raw,at+1); r=raw[at+3:at+2+n]; at+=3+n; p=0
            def idx(p): return (r[p],p+1) if r[p]<128 else ((r[p]&127)<<8|r[p+1],p+2)
            def st(p): return r[p+1:p+1+r[p]].decode('cp437'),p+1+r[p]
            if k==0x80: s.name=st(0)[0]
            elif k==0x88: s.comments.append(bytes(r))
            elif k==0x96:
                while p<len(r): a,p=st(p); s.names.append(a)
            elif k==0x98:
                p=1 if r[0]>>5 else 4; ln,=struct.unpack_from('<H',r,p); a,p=idx(p+2); c,p=idx(p)
                s.segs.append(dict(name=s.names[a],cls=s.names[c],len=ln,data=bytearray(ln),has=bytearray(ln),fix=[],align=r[0]>>5))
            elif k==0x9A: a,p=idx(0); s.groups.append(s.names[a])
            elif k in(0x8C,0xB4):
                while p<len(r): a,p=st(p); s.ext.append(a); _,p=idx(p)
            elif k==0xB0:
                while p<len(r):
                    a,p=st(p); s.ext.append(a); _,p=idx(p); t=r[p]; p+=1; v=[]
                    for _ in range(2 if t==0x61 else 1):
                        b=r[p]; w={0x81:2,0x84:3,0x88:4}.get(b,0); v.append(int.from_bytes(r[p+1:p+1+w],'little') if w else b); p+=1+w
                    s.communal[a]=v[0]*(v[1] if len(v)>1 else 1)
            elif k in(0x90,0xB6):
                _,p=idx(0); g,p=idx(p); p+=0 if g else 2
                while p<len(r):
                    a,p=st(p); o,=struct.unpack_from('<H',r,p); _,p=idx(p+2)
                    if k==0x90: s.publics[a]=(g,o)
            elif k==0xA0:
                g,p=idx(0); o,=struct.unpack_from('<H',r,p); d=r[p+2:]; s.segs[g]['data'][o:o+len(d)]=d; s.segs[g]['has'][o:o+len(d)]=b'\1'*len(d); last=g,o
            elif k==0xA2:
                g,p=idx(0); o,=struct.unpack_from('<H',r,p); p+=2
                def it(p):
                    c,b=struct.unpack_from('<HH',r,p); p+=4
                    if not b: ln=r[p]; return bytes(r[p+1:p+1+ln])*c,p+1+ln
                    o=b''
                    for _ in range(b): x,p=it(p); o+=x
                    return o*c,p
                d=b''
                while p<len(r): x,p=it(p); d+=x
                s.segs[g]['data'][o:o+len(d)]=d; last=g,o
            elif k==0x9C:
                while p<len(r):
                    f=r[p]; p+=1
                    if not f&0x80:
                        m=f>>2&7; v=None
                        if not f&0x40 or m<3: v,p=idx(p)
                        th[f>>6&1,f&3]=m&3,v; continue
                    o=(f&3)<<8|r[p]; w=r[p+1]; p+=2
                    if not w&0x80 and (w>>4&7)<3: _,p=idx(p)
                    if w&8: m,v=th[0,w&3]
                    else: m=w&3; v,p=idx(p)
                    e=0
                    if not w&4: e,=struct.unpack_from('<H',r,p); p+=2
                    t=(('seg',v),('group',s.groups[v] if m==1 else 0),('ext',s.ext[v] if m==2 else 0))[m]
                    s.segs[last[0]]['fix'].append((last[1]+o,f>>2&15,not f&0x40,t,e))
            elif k==0x8A: s.end=at; return
def library(path):
    raw=open(path,'rb').read()
    if raw[0]!=0xF0: return [Module(raw)]
    page=struct.unpack_from('<H',raw,1)[0]+3; at=page; out=[]
    while raw[at]==0x80:
        m=Module(raw,at); out.append(m); at=(m.end+page-1)//page*page
    return out
WIDTH={0:1,1:2,2:2,3:4,4:1,5:2}
def masked(seg):
    """The bytes of a segment, and a mask: 0 where the linker fills in an address."""
    m=bytearray(b'\1'*seg['len'])
    for o,k,*_ in seg['fix']:
        for i in range(WIDTH[k]): m[o+i]=0
    return bytes(seg['data']),bytes(m)
