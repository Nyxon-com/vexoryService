import os, re, struct, sys, hashlib
import pefile, capstone
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
d = open(os.path.join(OUT, 'blob3_mod.bin'), 'rb').read()
pe = pefile.PE(data=d, fast_load=False)
ib = pe.OPTIONAL_HEADER.ImageBase

def r2o(rva):
    for s in pe.sections:
        if s.VirtualAddress <= rva < s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData):
            return s.PointerToRawData + (rva - s.VirtualAddress)
    return None

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
def dis(rva, n=10):
    o = r2o(rva)
    out = []
    for i in md.disasm(d[o:o+0x60], ib + rva):
        out.append('    %X: %-20s %s %s' % (i.address, i.bytes.hex(), i.mnemonic, i.op_str))
        n -= 1
        if n <= 0: break
    return '\n'.join(out)

print('=== b.dll exports (ordinals unnamed) ===')
for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
    print('ord %d RVA %#x' % (sym.ordinal, sym.address))
    print(dis(sym.address, 12))
print('\n=== b.dll entry point %#x ===' % pe.OPTIONAL_HEADER.AddressOfEntryPoint)
print(dis(pe.OPTIONAL_HEADER.AddressOfEntryPoint, 16))

print('\n=== search magic / markers in b.dll ===')
for pat in [b'EAC\0', b'EAC', b'base.bin', b'base.cer', b'runtime.conf', b'Spec ID Event03', b'BEGIN CERT', b'\x30\x82', b'Microsoft', b'kernel32', b'ntdll', b'vk', b'VirtualProtect', b'LoadLibrary']:
    hits = [m.start() for m in re.finditer(re.escape(pat), d)]
    print('  %-18r %d hits %s' % (pat, len(hits), [hex(h) for h in hits[:8]]))

# Count DER-like cert blobs: find 30 82 len len 30 82 in .rdata
rd = d[0x279a00:0x279a00+0x77200]
cands = [m.start() + 0x279a00 for m in re.finditer(rb'\x30\x82[\x01-\x0f][\x00-\xff]\x30\x82', rd)]
print('\nDER cert-like sequences in .rdata:', len(cands), [hex(c) for c in cands[:20]])
for c in cands[:8]:
    ln = struct.unpack_from('>H', d, c+2)[0]
    print('  cert-like at %#x len %d head %s' % (c, ln + 4, d[c:c+24].hex()))

# Check .rdata structure entropy by 4k and string ranges
import math
def ent(b):
    c=[0]*256
    for x in b: c[x]+=1
    n=len(b); return -sum((k/n)*math.log2(k/n) for k in c if k)
print('\n.rdata 8K-block entropy profile:')
for off in range(0, len(rd), 0x2000):
    print('  %08x ent %.3f' % (0x279a00 + off, ent(rd[off:off+0x2000])))
