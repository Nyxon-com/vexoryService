import os, re, sys
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')

def metrics(name, path, off, size, label):
    d = open(path, 'rb').read()
    s = d[off:off+size]
    print('=== %s [%s] off %#x size %#x ===' % (label, name, off, size))
    pats = {
        'lea rsp,[rsp-0x1c0] (VMP frame)': bytes.fromhex('488da42440feffff'),
        'mov rsp,r12': bytes.fromhex('4c89e4'),
        'mov [r12],rax': bytes.fromhex('49890424'),
        'call qword ptr [rsp+8]': bytes.fromhex('ff542408'),
        'syscall 0f05': bytes.fromhex('0f05'),
        'int 2e cd2e': bytes.fromhex('cd2e'),
        'jmp rel32 e9': bytes.fromhex('e9'),
        'movabs 48b8': bytes.fromhex('48b8'),
        'movabs 49ba': bytes.fromhex('49ba'),
        'imul r64,r64 4c0faf/490faf': None,
    }
    for k, p in pats.items():
        if p is None:
            cnt = sum(1 for m in re.finditer(rb'[\x48-\x4d]\x0f\xaf', s))
        else:
            cnt = s.count(p)
        print('  %-34s %d' % (k, cnt))

dec = os.path.join(OUT, 'decoded.bin')
metrics('a.dll', dec, 0x226ce00, 0xf0400, 'unnamed RX')
metrics('a.dll', dec, 0x400, 0xef800, '.text')
metrics('a.dll', dec, 0x109c00, 0x215f200, '.data')
b = os.path.join(OUT, 'blob3_mod.bin')
metrics('b.dll', b, 0x2fce00, 0x13ac000, 'unnamed RX (VM)')
metrics('b.dll', b, 0x400, 0x279600, '.text')
metrics('b.dll', b, 0x109c00 if False else 0x2f0c00, 0x200, '.data(raw)')

# check directories in EAC cache folder
c = os.path.join(os.environ['APPDATA'], r'EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9')
print('\ncache dir listing:')
for e in os.scandir(c):
    print('  %s dir=%s size=%s' % (e.name, e.is_dir(), e.stat().st_size if e.is_file() else '-'))
