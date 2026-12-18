import os, struct, math, re, hashlib, datetime, sys
import pefile
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')

def ent(b):
    if not b: return 0.0
    c=[0]*256
    for x in b: c[x]+=1
    n=len(b); return -sum((k/n)*math.log2(k/n) for k in c if k)

p = os.path.join(OUT, 'blob3_mod.bin')
d = open(p, 'rb').read()
pe = pefile.PE(data=d, fast_load=False)
ib = pe.OPTIONAL_HEADER.ImageBase
print('=== b.dll PE ===')
print('size', len(d), 'sha256', hashlib.sha256(d).hexdigest())
print('Machine', hex(pe.FILE_HEADER.Machine), 'Sections', pe.FILE_HEADER.NumberOfSections, 'TDS', pe.FILE_HEADER.TimeDateStamp, datetime.datetime.fromtimestamp(pe.FILE_HEADER.TimeDateStamp, datetime.timezone.utc).isoformat(), 'Chars', hex(pe.FILE_HEADER.Characteristics))
oh = pe.OPTIONAL_HEADER
print('Magic', hex(oh.Magic), 'Linker', oh.MajorLinkerVersion, oh.MinorLinkerVersion, 'ImageBase', hex(oh.ImageBase), 'EP', hex(oh.AddressOfEntryPoint), 'SizeOfImage', hex(oh.SizeOfImage), 'SizeOfHeaders', hex(oh.SizeOfHeaders), 'Subsystem', oh.Subsystem, 'DllChars', hex(oh.DllCharacteristics), 'Checksum', hex(oh.CheckSum))
print('SectionAlignment', hex(oh.SectionAlignment), 'FileAlignment', hex(oh.FileAlignment), 'NumRva', oh.NumberOfRvaAndSizes)
print('Data dirs:')
for i, dd in enumerate(oh.DATA_DIRECTORY):
    if dd.VirtualAddress or dd.Size:
        print('  [%d] rva %#x size %#x' % (i, dd.VirtualAddress, dd.Size))
print('Sections:')
for s in pe.sections:
    sec = s.get_data()
    nm = s.Name.rstrip(b'\0').decode('latin1', 'replace')
    nm = ''.join(ch if 32 <= ord(ch) < 127 else '.' for ch in nm)
    print('  %-10s VA %#010x VSize %#010x raw %#010x+%#010x ent %.4f char %#x' % (nm or '<unnamed>', s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData, ent(sec), s.Characteristics))
ov = pe.get_overlay_data_start_offset()
print('overlay start:', hex(ov) if ov else None, 'overlay len:', (len(d) - ov) if ov else 0)
if ov:
    o = d[ov:]
    print('overlay head', o[:32].hex(), 'tail', o[-32:].hex(), 'ent', ent(o))
print('has import dir:', hasattr(pe, 'DIRECTORY_ENTRY_IMPORT'))
print('has export dir:', hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'))
if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
    print('Export DLL name:', pe.DIRECTORY_ENTRY_EXPORT.name)
    for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        print('  ord', sym.ordinal, 'rva', hex(sym.address), 'name', sym.name)
if hasattr(pe, 'DIRECTORY_ENTRY_IMPORT'):
    for e in pe.DIRECTORY_ENTRY_IMPORT:
        print(' imp', e.dll, [i.name for i in e.imports[:20]])
if hasattr(pe, 'DIRECTORY_ENTRY_DEBUG'):
    print('debug dirs', len(pe.DIRECTORY_ENTRY_DEBUG))
    for dbg in pe.DIRECTORY_ENTRY_DEBUG:
        print('  type', dbg.struct.Type, 'size', dbg.struct.SizeOfData, 'ptr', hex(dbg.struct.PointerToRawData), d[dbg.struct.PointerToRawData:dbg.struct.PointerToRawData+dbg.struct.SizeOfData][:100])
# TLS
dd_tls = oh.DATA_DIRECTORY[9]
if dd_tls.VirtualAddress:
    print('TLS dir present at', hex(dd_tls.VirtualAddress), 'size', hex(dd_tls.Size))
    try:
        tls = pe.DIRECTORY_ENTRY_TLS.struct
        print('  AddressOfCallbacks', hex(tls.AddressOfCallBacks))
    except Exception as e:
        print('  tls parse err', e)
# exception dir count
dd_exc = oh.DATA_DIRECTORY[3]
if dd_exc.VirtualAddress:
    print('exception dir entries (12B each):', dd_exc.Size // 12, 'raw range approx', hex(dd_exc.VirtualAddress))
# check signature
cert_dir = oh.DATA_DIRECTORY[4]
print('security dir rva %#x size %#x (within file? %s)' % (cert_dir.VirtualAddress, cert_dir.Size, cert_dir.VirtualAddress + cert_dir.Size <= len(d)))
if cert_dir.VirtualAddress and cert_dir.VirtualAddress + cert_dir.Size <= len(d):
    print('  cert blob head', d[cert_dir.VirtualAddress:cert_dir.VirtualAddress+32].hex())
    open(os.path.join(OUT, 'bdll_cert.der'), 'wb').write(d[cert_dir.VirtualAddress+8:cert_dir.VirtualAddress+struct.unpack_from('<I', d, cert_dir.VirtualAddress)[0]])
# scan for embedded MZ + PE, signatures, compression markers
print('\n=== embedded PE/MZ in b.dll ===')
cnt = 0
for m in re.finditer(b'MZ', d):
    off = m.start()
    try:
        if off + 0x40 > len(d): continue
        e = struct.unpack_from('<I', d, off + 0x3c)[0]
        if 0x40 <= e < 0x400 and off + e + 24 <= len(d) and d[off+e:off+e+4] == b'PE\0\0':
            mach = struct.unpack_from('<H', d, off+e+4)[0]
            if mach in (0x14c, 0x8664, 0xaa64):
                cnt += 1
                print('  MZ/PE at %#x e=%#x mach=%#x' % (off, e, mach))
    except Exception:
        pass
print('total embedded PE candidates:', cnt)
for pat in (b'b.dll', b'a.dll', b'eac_usermode', b'usermode', b'rules.bin', b'https://', b'http://', b'certificate', b'base.bin', b'base.cer', b'runtime.conf', b'7bac88ee', b'ad3b9ef1', b'6e439349', b'RobRun', b'ROB RUN', b'GameAssembly', b'\\\\.\\', b'\\Device\\', b'Global\\', b'pipe\\'):
    idx = [m.start() for m in re.finditer(re.escape(pat), d)]
    print('  %-18r %d hits %s' % (pat, len(idx), [hex(i) for i in idx[:6]]))
