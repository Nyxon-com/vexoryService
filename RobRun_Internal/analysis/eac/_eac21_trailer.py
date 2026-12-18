import os, struct, hashlib, sys
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
tr = open(os.path.join(OUT, 'trailer.bin'), 'rb').read()

def r2o(rva):
    # a.dll sections
    secs = [(0x1000, 0x400, 0xef800), (0xf1000, 0xefc00, 0x1a000), (0x10b000, 0x109c00, 0x215f200), (0x22ac000, 0x2268e00, 0x2600), (0x22af000, 0x226b400, 0x200), (0x22b0000, 0x226b600, 0x1800), (0x22b2000, 0x226ce00, 0xf0400)]
    for va, rp, rs in secs:
        if va <= rva < va + rs: return rp + (rva - va)
    return None

for rva in (0x108e80, 0x109078, 0xd1d00, 0xd1e60):
    o = r2o(rva)
    print('\n=== a.dll RVA %#x (file %#x) ===' % (rva, o or 0))
    if o is not None:
        b = dec[o:o+0x80]
        for i in range(0, len(b), 16):
            c = b[i:i+16]
            print('  %06x %s %s' % (rva + i, c.hex(' '), ''.join(chr(x) if 32 <= x < 127 else '.' for x in c)))

sig = tr[:64]
print('\n=== candidate signature/hash match tests for trailer[0:64] ===')
cands = {
    'decoded_a_dll': dec, 'blob1_raw_after_codec': None, 'sha512 of decoded': hashlib.sha512(dec).digest(),
    'raw_eac': None,
}
print('sig hex:', sig.hex())
print('sha512(decoded):', hashlib.sha512(dec).hexdigest())
print('sha512(trailer):', hashlib.sha512(tr).hexdigest())
print('sha512(dec[0x109c00:0x109c00+0x215ebe0]):', hashlib.sha512(dec[0x109c00:0x109c00+0x215ebe0]).hexdigest())
print('sig in sha512(decoded)?', sig in hashlib.sha512(dec).digest())
print('blake2b(decoded,64):', hashlib.blake2b(dec, digest_size=64).hexdigest())
# Check if trailer[64:0x60+...] equals CRT/init tables by searching references in code? skip
# bytes 0x60 onward as u32
print('\n=== trailer u32 view 0x60..0xc0 ===')
print([hex(x) for x in struct.unpack_from('<24I', tr, 0x60)])
# count pointers
print('\n=== trailer 0x80..0x1a0 as qwords (RVA) ===')
qs = struct.unpack_from('<36Q', tr, 0x80)
print([hex(q) for q in qs])
# maybe these are RVAs to .rdata 0x108e..; dump what's there: strings?
for rva in sorted(set(q - 0x180000000 for q in qs if q > 0x180000000)):
    o = r2o(rva)
    if o is not None:
        print('  RVA %#x: %s' % (rva, dec[o:o+16].hex()))
