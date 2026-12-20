import os, sys, struct, re, hashlib, json
import pefile

OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
pe = pefile.PE(data=dec, fast_load=False)

print('=== DOS header ===')
print('e_magic', dec[:2], 'e_cblp', hex(struct.unpack_from('<H', dec, 2)[0]), 'e_cp', hex(struct.unpack_from('<H', dec, 4)[0]),
      'e_cparhdr', hex(struct.unpack_from('<H', dec, 8)[0]), 'e_lfarlc', hex(struct.unpack_from('<H', dec, 0x18)[0]),
      'e_lfanew', hex(struct.unpack_from('<I', dec, 0x3c)[0]))
print('DOS stub:', repr(dec[0x40:0x78]))

print('\n=== Rich header search ===')
i = dec.find(b'Rich')
print('Rich at', hex(i) if i >= 0 else None)
if i >= 0:
    print(dec[max(0, i - 48):i + 16].hex())

print('\n=== Last section (unnamed) head ===')
s = pe.sections[-1]
d = s.get_data()
print('VA %#x rawptr %#x len %#x' % (s.VirtualAddress, s.PointerToRawData, len(d)))
for off in range(0, min(len(d), 0x200), 16):
    chunk = d[off:off + 16]
    print('  %06x  %-48s %s' % (off, chunk.hex(' '), ''.join(chr(c) if 32 <= c < 127 else '.' for c in chunk)))
print('tail 0x100:')
for off in range(len(d) - 0x100, len(d), 16):
    chunk = d[off:off + 16]
    print('  %06x  %-48s %s' % (off, chunk.hex(' '), ''.join(chr(c) if 32 <= c < 127 else '.' for c in chunk)))

print('\n=== .data section head ===')
s2 = [x for x in pe.sections if x.Name.startswith(b'.data')][0]
d2 = s2.get_data()
print('VA %#x rawptr %#x len %#x vmlen %#x' % (s2.VirtualAddress, s2.PointerToRawData, len(d2), s2.Misc_VirtualSize))
for off in range(0, 0x100, 16):
    chunk = d2[off:off + 16]
    print('  %06x  %-48s %s' % (off, chunk.hex(' '), ''.join(chr(c) if 32 <= c < 127 else '.' for c in chunk)))
# entropy profile of .data in 1MiB steps and sample blocks
import math
def ent(b):
    if not b: return 0
    c=[0]*256
    for x in b: c[x]+=1
    n=len(b); return -sum((k/n)*math.log2(k/n) for k in c if k)
print('data sub-block entropy (1MiB):')
for off in range(0, len(d2), 0x100000):
    print('  data+%#09x %.4f' % (off, ent(d2[off:off+0x100000])))
# look for low-entropy holes in .data (4KB blocks < 7.0)
holes = [(off, round(ent(d2[off:off+0x1000]),3)) for off in range(0, len(d2), 0x1000) if ent(d2[off:off+0x1000]) < 7.0]
print('4K holes <7.0 in .data:', len(holes), holes[:40])
# count all-zero blocks / repeated 16-byte blocks
z = sum(1 for off in range(0, len(d2), 0x1000) if d2[off:off+0x1000] == b'\0' * 0x1000)
print('zero 4K blocks in .data:', z)

print('\n=== Strings: ASCII >=5 in decoded ===')
def strings_ascii(data, mn=5):
    for m in re.finditer(rb'[\x20-\x7e]{%d,}' % mn, data):
        yield m.start(), m.group().decode('latin1')
def strings_utf16(data, mn=5):
    for m in re.finditer(rb'(?:[\x20-\x7e]\x00){%d,}' % mn, data):
        yield m.start(), m.group().decode('utf-16le')

asc = list(strings_ascii(dec, 5))
u16 = list(strings_utf16(dec, 5))
print('ascii strings:', len(asc), 'utf16 strings:', len(u16))
# Per-section counts
def sec_of(off):
    for s in pe.sections:
        if s.PointerToRawData <= off < s.PointerToRawData + s.SizeOfRawData:
            return s.Name.rstrip(b'\0').decode('latin1') or '<unnamed>'
    return 'header' if off < 0x400 else 'overlay'
from collections import Counter
print('ascii by section:', Counter(sec_of(o) for o, _ in asc))
print('utf16 by section:', Counter(sec_of(o) for o, _ in u16))

with open(os.path.join(OUT, 'strings_ascii.txt'), 'w', encoding='utf-8') as f:
    for o, s in asc:
        f.write('%08x %s %s\n' % (o, sec_of(o), s))
with open(os.path.join(OUT, 'strings_utf16.txt'), 'w', encoding='utf-8') as f:
    for o, s in u16:
        f.write('%08x %s %s\n' % (o, sec_of(o), s))

kw = ['EasyAntiCheat', 'easyanticheat', 'EAC', 'eac', 'b.dll', 'a.dll', 'usermode', 'eac_usermode', 'EOS', 'violation',
      'Violation', 'detect', 'Detect', 'scan', 'Scan', 'rule', 'Rule', 'http', 'modules', 'cdn', 'epicgames', 'product',
      'deployment', 'sandbox', '7bac88', 'ad3b9e', 'kernel', 'service', '.sys', 'driver', 'Driver', 'VMProtect', 'vmp', 'VMP',
      'debug', 'Debug', 'error', 'Error', 'fail', 'Fail', 'license', 'License', 'signature', 'certificate', 'trust', 'ban', 'Ban',
      'cheat', 'Cheat', 'process', 'Process', 'module', 'Module', 'hash', 'Hash', 'heartbeat', 'Heartbeat', 'report', 'Report']
for name, lst in (('ascii', asc), ('utf16', u16)):
    print('\n--- keyword hits in %s strings ---' % name)
    for k in kw:
        hits = [(o, s) for o, s in lst if k in s]
        if hits:
            print('  [%s] %d hits' % (k, len(hits)))
            for o, s in hits[:12]:
                print('     %08x %s: %s' % (o, sec_of(o), s[:200]))
