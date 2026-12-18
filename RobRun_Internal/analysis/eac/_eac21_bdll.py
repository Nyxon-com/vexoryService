import os, struct, math, re, hashlib, datetime, sys
import pefile
sys.stdout.reconfigure(encoding='utf-8', errors='replace')

OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')

def ent(b):
    if not b: return 0.0
    c=[0]*256
    for x in b: c[x]+=1
    n=len(b); return -sum((k/n)*math.log2(k/n) for k in c if k)

for fn, label in (('blob3_mod.bin', 'b.dll'), ('blob2_mod.bin', 'exe(blob2)'), ('blob1_mod.bin', 'sys(blob1)')):
    p = os.path.join(OUT, fn)
    d = open(p, 'rb').read()
    print('\n' + '='*70)
    print(label, 'size', len(d), 'sha256', hashlib.sha256(d).hexdigest())
    print('sha1', hashlib.sha1(d).hexdigest(), 'md5', hashlib.md5(d).hexdigest(), 'entropy', round(ent(d),4))
    e = struct.unpack_from('<I', d, 0x3c)[0]
    mach = struct.unpack_from('<H', d, e+4)[0]
    nsec = struct.unpack_from('<H', d, e+6)[0]
    td = struct.unpack_from('<I', d, e+8)[0]
    chars = struct.unpack_from('<H', d, e+22)[0]
    optm = struct.unpack_from('<H', d, e+24)[0]
    print('e_lfanew %#x machine %#x nsec %d TDS %#x (%s UTC) chars %#x optmagic %#x' % (e, mach, nsec, td, datetime.datetime.fromtimestamp(td, datetime.timezone.utc).isoformat(), chars, optm))
    o = e + 24
    ep = struct.unpack_from('<I', d, o+16)[0]
    ib = struct.unpack_from('<Q', d, o+24)[0] if optm == 0x20b else struct.unpack_from('<I', d, o+28)[0]
    print('ImageBase %#x EntryPoint %#x' % (ib, ep))
    so = e + 24 + optm
    for i in range(nsec):
        s = so + i * 40
        nm = d[s:s+8].rstrip(b'\0').decode('latin1', 'replace')
        nm = ''.join(ch if 32 <= ord(ch) < 127 else '.' for ch in nm)
        vs, va, rs, rp = struct.unpack_from('<IIII', d, s+8)
        sc = struct.unpack_from('<I', d, s+36)[0]
        print('  %-10s VA %#010x VSize %#010x raw %#010x+%#010x ent %.4f char %#x' % (nm or '<unnamed>', va, vs, rp, rs, ent(d[rp:rp+rs]), sc))
    # overlay/dirs
    if optm == 0x20b:
        ndd = struct.unpack_from('<I', d, o+108)[0]
        dd = o + 112
        for i in range(min(ndd, 16)):
            rva, sz = struct.unpack_from('<II', d, dd + i*8)
            if rva or sz:
                print('  dir[%d] rva %#x size %#x' % (i, rva, sz))
    # strings count and keyword scan
    asc = [(m.start(), m.group().decode('latin1')) for m in re.finditer(rb'[\x20-\x7e]{5,}', d)]
    u16 = [(m.start(), m.group().decode('utf-16le')) for m in re.finditer(rb'(?:[\x20-\x7e]\x00){5,}', d)]
    print('ascii strings>=5:', len(asc), 'utf16:', len(u16))
    with open(os.path.join(OUT, 'strings_%s_ascii.txt' % fn.split('_')[0]), 'w', encoding='utf-8') as f:
        for off, s in asc: f.write('%08x %s\n' % (off, s))
    with open(os.path.join(OUT, 'strings_%s_u16.txt' % fn.split('_')[0]), 'w', encoding='utf-8') as f:
        for off, s in u16: f.write('%08x %s\n' % (off, s))
    for name, lst in (('ascii', asc), ('utf16', u16)):
        for kw in ('EasyAntiCheat', 'eac', 'EAC', 'b.dll', 'a.dll', 'usermode', 'driver', 'Driver', 'detect', 'Detect', 'scan', 'Scan', 'rule', 'Rule',
                   'violation', 'Violation', 'http', 'kick', 'Kick', 'ban', 'Ban', 'suspend', 'Tamper', 'tamper', 'hash', 'Hash', 'integrity', 'Integrity',
                   'Forbidden', 'forbidden', 'Inside', 'Suspicious', 'overlay', 'Overlay', 'Virtual', 'Debugger', 'debugger', 'VM', 'syscall', 'Syscall'):
            hits = [s for _, s in lst if kw in s]
            if hits:
                print('  [%s/%s] %d hits; ex: %s' % (name, kw, len(hits), ' | '.join(h[:90] for h in hits[:4])))

print('\n\n=== trailer.bin analysis ===')
tr = open(os.path.join(OUT, 'trailer.bin'), 'rb').read()
print('len', len(tr), hex(len(tr)), 'entropy', ent(tr), 'sha256', hashlib.sha256(tr).hexdigest())
for off in range(0, min(len(tr), 0x200), 16):
    chunk = tr[off:off+16]
    print('  %04x %s %s' % (off, chunk.hex(' '), ''.join(chr(c) if 32 <= c < 127 else '.' for c in chunk)))
print('...')
for off in range(max(0, len(tr)-0x200), len(tr), 16):
    chunk = tr[off:off+16]
    print('  %04x %s %s' % (off, chunk.hex(' '), ''.join(chr(c) if 32 <= c < 127 else '.' for c in chunk)))
