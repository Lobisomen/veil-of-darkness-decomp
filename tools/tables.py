"""Writes the larger start values (tables, long texts) from the installed game, so that they are not part of the source.

In a C file:   place_t gates_places[11] = {
               #include "0cc8.tab" /* 11 x ii */
               };
0cc8 is the address in the data segment, then the number of entries and the kind of each value in an entry:
b = byte, i = int, l = long, t = pointer to a text."""
import re,struct,os,glob
def tables(src):
    for p in sorted(glob.glob(os.path.join(src,'*.c'))):
        t=open(p,encoding='ascii').read(); prog='CODE.1' if '/* CODE.1 ' in t else 'CODE.2'
        for m in re.finditer(r'^#include "([0-9a-f]{4})\.tab" /\* (\d+) x ([bilt]+) \*/',t,re.M): yield prog,m[1],int(m[2]),m[3]
def write(src,folder,images,ds):
    seen={}
    for prog,a,n,f in tables(src):
        if seen.setdefault(a,(prog,n,f))!=(prog,n,f): raise SystemExit(f'table {a} is there twice, in different ways')
        img=images[prog][0]; b=ds[prog]*16; at=b+int(a,16); out=[]
        for _ in range(n):
            row=[]
            for c in f:
                if c=='b': row.append(str(img[at])); at+=1
                elif c=='i': row.append(str(struct.unpack_from('<h',img,at)[0])); at+=2
                elif c=='l': row.append(str(struct.unpack_from('<l',img,at)[0])+'L'); at+=4
                else:
                    v,=struct.unpack_from('<H',img,at); at+=2; s=bytes(img[b+v:img.index(b'\0',b+v)])
                    row.append('0' if not v else '"'+''.join(chr(x) if 32<=x<127 and x not in b'"\\' else '\\%03o'%x for x in s)+'"')
            out+=[x+',' for x in row] if 't' in f else [','.join(row)+',']
        # Turbo C reads no line longer than 512 characters, a long text goes over several
        open(os.path.join(folder,a+'.tab'),'w',newline='\r\n').write('\n'.join(out)+'\n')
