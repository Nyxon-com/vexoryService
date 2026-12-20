import os, struct, re, sys
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
d = open(os.path.join(OUT, 'blob3_mod.bin'), 'rb').read()

# section bounds from pefile earlier
R = 0x279a00; RS = 0x77200
rdata = d[R:R+RS]
T = 0x400; TS = 0x279600
text = d[T:T+TS]
U = 0x2fce00; US = 0x13ac000
vm = d[U:U+US]

print('=== b.dll .rdata ASCII strings >=4 (total) ===')
asc = [(R + m.start(), m.group().decode('latin1')) for m in re.finditer(rb'[\x20-\x7e]{4,}', rdata)]
print('count', len(asc))
open(os.path.join(OUT, 'bdll_rdata_ascii.txt'), 'w', encoding='utf-8').write('\n'.join('%08x %s' % x for x in asc))
u16 = [(R + m.start(), m.group().decode('utf-16le')) for m in re.finditer(rb'(?:[\x20-\x7e]\x00){4,}', rdata)]
print('utf16 count', len(u16))
open(os.path.join(OUT, 'bdll_rdata_u16.txt'), 'w', encoding='utf-8').write('\n'.join('%08x %s' % x for x in u16))

print('\n--- .rdata UTF-16 strings ---')
for off, s in u16:
    print('  %08x %s' % (off, s[:200]))

print('\n--- .rdata ASCII strings with length>=12 (first 400) ---')
n = 0
for off, s in asc:
    if len(s) >= 12:
        print('  %08x %s' % (off, s[:180]))
        n += 1
        if n >= 400: break
print('shown', n)
