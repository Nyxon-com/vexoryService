import os, struct, hashlib, sys, json
import numpy as np
from kraken_decompressor import decompress as kraken

OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
DEC = os.path.join(OUT, 'decoded.bin')
dec = open(DEC, 'rb').read()

e_lfanew = struct.unpack_from('<I', dec, 0x3c)[0]
nsec = struct.unpack_from('<H', dec, e_lfanew + 6)[0]
opt = struct.unpack_from('<H', dec, e_lfanew + 20)[0]
sec_off = e_lfanew + 24 + opt
for i in range(nsec):
    o = sec_off + i * 40
    name = dec[o:o+8].rstrip(b'\0')
    vsize, va, rsize, rptr = struct.unpack_from('<IIII', dec, o + 8)
    if name == b'.data':
        data_off, data_size = rptr, rsize

size = data_size
b = np.frombuffer(dec, np.uint8, count=size, offset=data_off).astype(np.uint32)
v = b[0:size-3] | (b[1:size-2] << 8) | (b[2:size-1] << 16) | (b[3:size] << 24)
p = np.arange(size - 3, dtype=np.uint32)
start = 0
num = 0
blobs = []
while start < size - 4:
    lo = start + (0x100000 if num == 0 else 0x1000)
    if lo >= size - 3:
        break
    hit = np.nonzero(v[lo:] == (p[lo:] - start))[0]
    if not len(hit):
        break
    n = int(p[lo + hit[0]] - start)
    num += 1
    blob = dec[data_off + start:data_off + start + n]
    marker = dec[data_off + start + n:data_off + start + n + 0x30]
    blobs.append((num, start, n, blob, marker))
    start = ((start + n + 0x13) & ~0xF) + 0x10

print('trailer offset in .data: %#x (abs file %#x), trailer len %#x' % (start, data_off + start, size - start))
open(os.path.join(OUT, 'trailer.bin'), 'wb').write(dec[data_off + start:data_off + size])

def decrypt_chain(c: bytes) -> bytes:
    b = bytearray(c); n = len(b)
    v = (b[n - 1] - 3 * (n - 1)) & 0xFF; b[n - 1] = v
    for i in range(n - 2, 0, -1):
        v = (b[i] - v - 3 * i) & 0xFF; b[i] = v
    b[0] = (b[0] - b[1]) & 0xFF
    return bytes(b)

def oodle(blob):
    sz = struct.unpack_from('<I', blob, 0)[0]
    out = bytes(kraken(blob[4:], sz))
    return sz, out

manifest = []
for num, at, n, blob, marker in blobs:
    print('\n=== blob %d ===' % num)
    print('  .data+%#x len %#x (%d)' % (at, n, n))
    print('  marker bytes:', marker[:20].hex(), 'u32@len:', struct.unpack_from('<I', dec, data_off + at + n)[0])
    pre = blob
    if num <= 2:
        pre = decrypt_chain(blob)
        print('  after chain decrypt: head', pre[:24].hex(), 'u32@0=%#x' % struct.unpack_from('<I', pre, 0)[0])
    else:
        print('  blob3 raw head', pre[:24].hex(), 'u32@0=%#x' % struct.unpack_from('<I', pre, 0)[0])
    try:
        sz, out = oodle(pre)
        print('  oodle declared size %#x (%d), got %d' % (sz, sz, len(out)))
        print('  out head:', out[:32].hex())
        print('  sha256:', hashlib.sha256(out).hexdigest())
        fn = os.path.join(OUT, 'blob%d_mod.bin' % num)
        open(fn, 'wb').write(out)
        manifest.append({'num': num, 'at': hex(at), 'blob_len': n, 'out_len': len(out), 'sha256': hashlib.sha256(out).hexdigest(), 'head': out[:4].hex(), 'file': fn})
    except Exception as e:
        print('  EXCEPTION:', type(e).__name__, e)
        # try without chain decrypt for blob1/2
        try:
            sz, out = oodle(blob)
            print('  raw oodle worked: size', sz, 'got', len(out), 'head', out[:16].hex())
        except Exception as e2:
            print('  raw oodle also failed:', type(e2).__name__, e2)
print('\nmanifest:', json.dumps(manifest, indent=1))
