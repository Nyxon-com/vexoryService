import os, struct, re, sys
import numpy as np
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
# locate .data via PE parsing
e_lfanew = struct.unpack_from('<I', dec, 0x3c)[0]
nsec = struct.unpack_from('<H', dec, e_lfanew + 6)[0]
opt = struct.unpack_from('<H', dec, e_lfanew + 20)[0]
sec_off = e_lfanew + 24 + opt
for i in range(nsec):
    o = sec_off + i * 40
    name = dec[o:o+8].rstrip(b'\0')
    vsize, va, rsize, rptr = struct.unpack_from('<IIII', dec, o + 8)
    print(name, 'VA %#x VSize %#x rawptr %#x rawsize %#x' % (va, vsize, rptr, rsize))
    if name == b'.data':
        data_off, data_size = rptr, rsize

pe_off = data_off
size = data_size
b = np.frombuffer(dec, np.uint8, count=size, offset=pe_off).astype(np.uint32)
v = b[0:size-3] | (b[1:size-2] << 8) | (b[2:size-1] << 16) | (b[3:size] << 24)
p = np.arange(size - 3, dtype=np.uint32)
start = 0
num = 0
while start < size - 4:
    lo = start + (0x100000 if num == 0 else 0x1000)
    if lo >= size - 3:
        print('end: lo beyond'); break
    hit = np.nonzero(v[lo:] == (p[lo:] - start))[0]
    if not len(hit):
        print('no more markers; stop at start', hex(start), 'num', num); break
    n = int(p[lo + hit[0]] - start)
    num += 1
    print('blob %d at .data+%#x (len %#x / %d) head: %s' % (num, start, n, n, dec[pe_off+start:pe_off+start+16].hex()))
    start = ((start + n + 0x13) & ~0xF) + 0x10

# also brute force: count self-referencing u32 little endian across .data
d = dec[pe_off:pe_off+size]
cnt = 0
hits = []
for pos in range(0, size - 4, 1):
    if pos % 1: continue
for pos in range(0, size - 4):
    val = struct.unpack_from('<I', d, pos)[0]
    if val == pos and val >= 0x100000:
        hits.append(pos)
print('self-ref u32 (val==pos>=1MB) count:', len(hits), [hex(h) for h in hits[:20]])
