import os, struct, re, hashlib
import pefile, capstone

OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
pe = pefile.PE(data=dec, fast_load=False)
IB = pe.OPTIONAL_HEADER.ImageBase

def r2o(rva):
    for s in pe.sections:
        if s.VirtualAddress <= rva < s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData):
            return s.PointerToRawData + (rva - s.VirtualAddress)
    return None

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
md.detail = True

def dis(rva, n=16):
    o = r2o(rva)
    if o is None:
        return '  <unmapped>'
    out = []
    for i in md.disasm(dec[o:o + 0x100], IB + rva):
        out.append('  %X: %-22s %s %s' % (i.address, i.bytes.hex(), i.mnemonic, i.op_str))
        n -= 1
        if n <= 0:
            break
    return '\n'.join(out)

print('Entry point %#x:' % pe.OPTIONAL_HEADER.AddressOfEntryPoint)
print(dis(pe.OPTIONAL_HEADER.AddressOfEntryPoint, 50))

print('\nExports:')
for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
    print('%s ordinal %d RVA %#x' % (sym.name.decode(), sym.ordinal, sym.address))
    print(dis(sym.address, 16))

# Count call/jmp into .data (RVA 0x10b000..0x22ab3c0) and into unnamed section
sec_ranges = [(s.Name.rstrip(b'\0').decode('latin1') or '<unnamed>', s.VirtualAddress, s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData)) for s in pe.sections]
print('\nsection ranges:', [(n, hex(a), hex(b)) for n, a, b in sec_ranges])

# scan .text for RIP-relative refs to IAT and to .data / unnamed
text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
code = dec[text.PointerToRawData:text.PointerToRawData + text.SizeOfRawData]
refs_data = 0
samples = []
for i in md.disasm(code, IB + text.VirtualAddress):
    for op in i.operands:
        if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP:
            tgt = (i.address + i.size + op.mem.disp) - IB
            if 0x10b000 <= tgt < 0x22ab3c0:
                refs_data += 1
                if len(samples) < 40:
                    samples.append('%X: %s %s -> .data+%#x' % (i.address - IB, i.mnemonic, i.op_str, tgt - 0x10b000))
print('\nRIP-relative refs from .text into .data:', refs_data)
print('\n'.join(samples[:40]))

# scan whole image for RIP-relative refs into .data from outside .data
print('\nStrings of interest in .text (subset):')
asc = [(m.start(), m.group().decode('latin1')) for m in re.finditer(rb'[\x20-\x7e]{5,}', dec)]
def sec_of(off):
    for s in pe.sections:
        if s.PointerToRawData <= off < s.PointerToRawData + s.SizeOfRawData:
            return s.Name.rstrip(b'\0').decode('latin1') or '<unnamed>'
    return 'header' if off < 0x400 else 'overlay'
pat = re.compile(r'(?i)(vmp|vmprotect|\.exe|\.dll|\.sys|\.tmp|temp|pipe|mutex|event|inject|debug|hook|driver|service|eac|anticheat|easyanti|ban|cheat|hack|tool|scan|module|thread|token|priv|admin|\\\\)')
hits = [(o, s) for o, s in asc if sec_of(o) == '.text' and pat.search(s) and 6 <= len(s) <= 80]
print('text hits', len(hits))
# de-dup
seen = set()
for o, s in hits:
    if s in seen:
        continue
    seen.add(s)
    print('  %08x %s' % (o, s))
    if len(seen) >= 200:
        break
# unnamed section strings
print('\nStrings in <unnamed> section (ASCII>=6):')
for m in re.finditer(rb'[\x20-\x7e]{6,}', dec[0x226ce00:0x226ce00 + 0xf0400]):
    print('  %08x %s' % (0x226ce00 + m.start(), m.group().decode('latin1')[:120]))
