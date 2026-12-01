import sys, struct, random
import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from stars_decrypt import StarsCipher
from unicorn import *
from unicorn.x86_const import *
code=open(sys.argv[1] if len(sys.argv)>1 else 'seg1038.bin','rb').read()
CS,DS=0x1000,0x3000
mu=Uc(UC_ARCH_X86,UC_MODE_16)
mu.mem_map(0,0x100000)
mu.mem_write(CS*16+0x8554,code)
STOP=0x0100   # retf target: CS:STOP holds HLT
mu.mem_write(CS*16+STOP,b'\xf4')
def farcall(off,args):
    sp=0xF000
    stk=b''.join(struct.pack('<H',a&0xffff) for a in args)
    stk=struct.pack('<HH',STOP,CS)+stk
    sp-=len(stk); mu.mem_write(DS*16+sp,stk)
    for r,v in ((UC_X86_REG_CS,CS),(UC_X86_REG_DS,DS),(UC_X86_REG_SS,DS),(UC_X86_REG_ES,DS),(UC_X86_REG_SP,sp)):
        mu.reg_write(r,v)
    mu.emu_start(CS*16+off,CS*16+STOP,count=10_000_000)
def st(): return struct.unpack('<ii',bytes(mu.mem_read(DS*16+0x24e8,8)))
rnd=random.Random(1)
bad=0
for trial in range(300):
    gid=rnd.getrandbits(32); salt=rnd.randrange(-1024,1024); turn=rnd.randrange(0,3000)
    player=rnd.randrange(-16,16); sw=rnd.randrange(2)
    farcall(0x89aa,[gid&0xffff,gid>>16,salt,turn,player,sw])
    c=StarsCipher(); c.init(gid,salt,turn,player,sw)
    if st()!=(c.s1,c.s2): bad+=1; print('init mismatch',trial,st(),(c.s1,c.s2)); continue
    n=rnd.randrange(0,1024)
    buf=bytearray(rnd.getrandbits(8) for _ in range(n))
    mu.mem_write(DS*16+0x4db2,bytes(buf))
    farcall(0x8ae6,[0x4db2,n])
    c.crypt(buf)
    if bytes(mu.mem_read(DS*16+0x4db2,n))!=bytes(buf) or st()!=(c.s1,c.s2):
        bad+=1; print('crypt mismatch',trial,n)
print('trials 300, mismatches',bad)
