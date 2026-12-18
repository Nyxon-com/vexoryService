import os, struct, sys, hashlib
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
data_off = 0x109c00; data_size = 0x215f200
data = dec[data_off:data_off+data_size]

def hx(b, base=0, w=16):
    for i in range(0, len(b), w):
        c = b[i:i+w]
        print('  %06x %s %s' % (base + i, c.hex(' '), ''.join(chr(x) if 32 <= x < 127 else '.' for x in c)))

lens = [0x160c734, 0x69215, 0xae9249]
starts = [0x0, 0x160c750, 0x1675980]
ends = [s + l for s, l in zip(starts, lens)]
for i in range(3):
    print('\n=== gap after blob %d (offset %#x..%#x, %d bytes) ===' % (i+1, ends[i], (starts[i+1] if i < 2 else 0x215ebe0), (starts[i+1] if i < 2 else 0x215ebe0) - ends[i]))
    hx(data[ends[i]: (starts[i+1] if i < 2 else 0x215ebe0)], ends[i], 16)

print('\n=== trailer (0x215ebe0..0x215f200, 0x620 bytes) structured view ===')
tr = data[0x215ebe0:0x215f200]
print('first 64 bytes (candidate sig):', tr[:64].hex())
print('sha256 of first 64:', hashlib.sha256(tr[:64]).hexdigest())
# dump as qwords
print('qwords:')
for off in range(0, len(tr), 8):
    q = struct.unpack_from('<Q', tr, off)[0]
    if q != 0:
        print('  %04x: %#018x' % (off, q))
