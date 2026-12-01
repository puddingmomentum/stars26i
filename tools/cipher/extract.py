import re,sys
mem={}
cur=None
for l in open(sys.argv[1]):
    m=re.match(r'^\s+1038:([0-9a-f]{4}) ((?:[0-9a-f]{2} )+)',l)
    if m:
        cur=int(m.group(1),16)
        for b in m.group(2).split(): mem[cur]=int(b,16); cur+=1
        continue
    m=re.match(r'^\s{15,}((?:[0-9a-f]{2} ?)+)\s*$',l)
    if m and cur is not None:
        for b in m.group(1).split(): mem[cur]=int(b,16); cur+=1
lo,hi=0x8554,0x8b46
miss=[hex(a) for a in range(lo,hi) if a not in mem]
print('missing',len(miss),miss[:10])
open('seg1038.bin','wb').write(bytes(mem.get(a,0x90) for a in range(lo,hi)))
