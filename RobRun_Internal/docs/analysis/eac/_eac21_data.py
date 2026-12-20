import os, struct, math, re, hashlib
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
pe_off = 0x109c00  # .data raw start
data_off = 0x10b000
data = dec[pe_off:pe_off + 0x215f200]
def ent(b):
    if not b: return 0
    c=[0]*256
    for x in b: c[x]+=1
    n=len(b); return -sum((k/n)*math.log2(k/n) for k in c if k)

print('=== .data 4K-block entropy profile around data+0x17c3000 ===')
for off in range(0x17c0000, 0x17c6000, 0x100):
    print('  data+%#09x RVA %#09x ent %.3f head %s' % (off, data_off + off, ent(data[off:off+0x100]), data[off:off+16].hex()))

print('\n=== .data tail (data+0x215ee00..end) ===')
for off in range(0x215ee00, len(data), 16):
    chunk = data[off:off+16]
    print('  %06x %s %s' % (off, chunk.hex(' '), ''.join(chr(c) if 32 <= c < 127 else '.' for c in chunk)))

print('\n=== .reloc/.pdata/_RDATA content summary ===')
import pefile
pe = pefile.PE(data=dec, fast_load=False)
for s in pe.sections:
    nm = s.Name.rstrip(b'\0').decode('latin1') or '<unnamed>'
    if nm in ('.pdata', '_RDATA', '.reloc'):
        d = s.get_data()
        print(nm, 'size', len(d), 'head', d[:64].hex(), 'tail', d[-32:].hex())
        asc = re.findall(rb'[\x20-\x7e]{4,}', d)
        print('  strings:', [a[:60] for a in asc[:20]])

print('\n=== Look for compression/library markers in decoded ===')
for pat in [b'oodle', b'Oodle', b'RAD ', b'Kraken', b'Leviathan', b'Mermaid', b'Selkie', b'Hydra', b'LZ4', b'zstd', b'ZSTD', b'\x28\xb5\x2f\xfd', b'\x5d\x00\x00', b'7z\xbc\xaf', b'UPX', b'VMProtect', b'Themida', b'Enigma', b'PECompact', b'ASPack']:
    idx = [m.start() for m in re.finditer(re.escape(pat), dec)]
    if idx:
        print('  %-14r %d hits at %s' % (pat, len(idx), [hex(i) for i in idx[:8]]))

print('\n=== .rdata all strings, sorted with offsets (write to file) ===')
rd = [s for s in pe.sections if s.Name.startswith(b'.rdata')][0]
d = rd.get_data()
base = rd.PointerToRawData
lines = []
for m in re.finditer(rb'[\x20-\x7e]{4,}', d):
    lines.append('%08x %s' % (base + m.start(), m.group().decode('latin1')))
open(os.path.join(OUT, 'strings_rdata.txt'), 'w', encoding='utf-8').write('\n'.join(lines))
print('rdata ascii strings:', len(lines))
for m in re.finditer(rb'(?:[\x20-\x7e]\x00){4,}', d):
    print('  U16 %08x %s' % (base + m.start(), m.group().decode('utf-16le')))

print('\n=== .data 4K hole at data+0x215f000 region check (is it zero? pointers?) ===')
print(data[0x215f000:0x215f200].hex())
