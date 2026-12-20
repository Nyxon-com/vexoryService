import os, re, struct, math
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
pe_off = 0x109c00; data_off = 0x10b000

def rva2off(rva):
    return pe_off + (rva - data_off)

lo = rva2off(0x18c0000); hi = rva2off(0x18d2000)
seg = dec[lo:hi]
print('region file %#x..%#x (RVA %#x..%#x) len %#x' % (lo, hi, 0x18c0000, 0x18d2000, len(seg)))
print('ASCII strings >=4:')
for m in re.finditer(rb'[\x20-\x7e]{4,}', seg):
    print('  %08x %s' % (lo + m.start(), m.group().decode('latin1')[:160]))
print('UTF16 strings >=4:')
for m in re.finditer(rb'(?:[\x20-\x7e]\x00){4,}', seg):
    print('  %08x %s' % (lo + m.start(), m.group().decode('utf-16le')[:160]))

print('\n=== Search for PE signatures / RSDS / MZ variants across decoded .data ===')
for pat in [b'PE\0\0', b'RSDS', b'MZ\x90\x00', b'MZ\x90', b'This program', b'Rich']:
    hits = [m.start() for m in re.finditer(re.escape(pat), dec)]
    print('%-14r %d hits: %s' % (pat, len(hits), [hex(h) for h in hits[:20]]))

print('\n=== Check whether the whole .rdata strings region is duplicated inside .data (search a unique string) ===')
s = b'Maximum simultaneous game instances reached!'
print('ascii copy offsets:', [hex(m.start()) for m in re.finditer(re.escape(s), dec)])
u = 'Maximum simultaneous game instances reached!'.encode('utf-16le')
print('utf16 copy offsets:', [hex(m.start()) for m in re.finditer(re.escape(u), dec)])
# find its RVA in .rdata
for m in re.finditer(re.escape(s), dec):
    print('  at %#x' % m.start())
