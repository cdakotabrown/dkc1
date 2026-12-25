# prints decoded lines of src/bank<BANK>.s: tools/show.py BANK FROM TO (hexadecimal, FROM and TO with the CPU bank)
import os,sys,re
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
b=sys.argv[1]; a=int(sys.argv[2],16); e=int(sys.argv[3],16); on=False; buf=[]
for l in open(os.path.join(ROOT,'src/bank%s.s'%b)):
    m=re.search(r'; ([0-9A-F]{6})',l)
    if not m:
        buf.append(l.rstrip()); continue
    ad=int(m.group(1),16)
    if a<=ad<=e:
        for x in buf:
            if x and not x.startswith(('    .a','    .i')): print(x)
        print(re.sub(r'\s+;',' ;',l.rstrip()).strip())
    buf=[]
