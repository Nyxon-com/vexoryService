import os, sys, struct, math, hashlib, re, json, zlib, lzma

EAC = os.path.join(os.environ['APPDATA'], r'EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\easyanticheat_x64.eac')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
os.makedirs(OUT, exist_ok=True)


def deobfuscate(c: bytes) -> bytes:
    b = bytearray(c); n = len(b)
    v = (b[n - 1] - 3 * (n - 1)) & 0xFF; b[n - 1] = v
    for i in range(n - 2, 0, -1):
        v = (b[i] - v - 3 * i) & 0xFF; b[i] = v
    b[0] = (b[0] - b[1]) & 0xFF
    return bytes(b)


def entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = [0] * 256
    for x in data:
        counts[x] += 1
    n = len(data)
    e = 0.0
    for c in counts:
        if c:
            p = c / n
            e -= p * math.log2(p)
    return e


def shannon_blocks(data: bytes, bs: int = 0x10000):
    out = []
    for off in range(0, len(data), bs):
        out.append((off, entropy(data[off:off + bs])))
    return out


def main():
    raw = open(EAC, 'rb').read()
    print('raw size', len(raw), hex(len(raw)))
    print('raw sha1', hashlib.sha1(raw).hexdigest())
    print('raw sha256', hashlib.sha256(raw).hexdigest())
    print('raw md5', hashlib.md5(raw).hexdigest())
    print('raw entropy', round(entropy(raw), 4))
    print('raw first 64', raw[:64].hex())
    print('raw last 64', raw[-64:].hex())
    print('raw head ascii', repr(raw[:32]))

    dec = deobfuscate(raw)
    print('\ndec size', len(dec), hex(len(dec)))
    print('dec sha256', hashlib.sha256(dec).hexdigest())
    print('dec sha1', hashlib.sha1(dec).hexdigest())
    print('dec md5', hashlib.md5(dec).hexdigest())
    print('dec entropy', round(entropy(dec), 4))
    print('dec first 96', dec[:96].hex())
    print('dec head ascii', repr(dec[:64]))
    open(os.path.join(OUT, 'decoded.bin'), 'wb').write(dec)

    # check codec roundtrip / for MZ at offset 0
    if dec[:2] != b'MZ':
        print('no MZ at offset 0 after codec')
        return

    import pefile
    pe = pefile.PE(data=dec, fast_load=False)
    print('\n=== PE headers ===')
    print('Signature', hex(pe.NT_HEADERS.Signature))
    fh = pe.FILE_HEADER
    print('Machine', hex(fh.Machine), 'NumberOfSections', fh.NumberOfSections,
          'TimeDateStamp', fh.TimeDateStamp, 'Characteristics', hex(fh.Characteristics))
    import datetime
    print('TimeDateStamp UTC', datetime.datetime.utcfromtimestamp(fh.TimeDateStamp).isoformat() + 'Z')
    oh = pe.OPTIONAL_HEADER
    print('Magic', hex(oh.Magic), 'Linker', oh.MajorLinkerVersion, oh.MinorLinkerVersion,
          'OSVer', oh.MajorOperatingSystemVersion, oh.MinorOperatingSystemVersion,
          'SubsysVer', oh.MajorSubsystemVersion, oh.MinorSubsystemVersion)
    print('ImageBase', hex(oh.ImageBase), 'AddressOfEntryPoint', hex(oh.AddressOfEntryPoint),
          'SizeOfImage', hex(oh.SizeOfImage), 'SizeOfHeaders', hex(oh.SizeOfHeaders),
          'Subsystem', oh.Subsystem, 'DllCharacteristics', hex(oh.DllCharacteristics),
          'CheckSum', hex(oh.CheckSum), 'SectionAlignment', hex(oh.SectionAlignment),
          'FileAlignment', hex(oh.FileAlignment))
    print('NumberOfRvaAndSizes', oh.NumberOfRvaAndSizes)
    print('\nData directories:')
    ddnames = pefile.DIRECTORY_ENTRY.keys()
    for i, d in enumerate(oh.DATA_DIRECTORY):
        if d.VirtualAddress or d.Size:
            nm = pefile.DIRECTORY_ENTRY.get(i, str(i)) if hasattr(pefile, 'DIRECTORY_ENTRY') else str(i)
            print('  [%d] %-28s RVA=%#x Size=%#x' % (i, nm if isinstance(nm, str) else str(nm), d.VirtualAddress, d.Size))
    print('\nSections:')
    for s in pe.sections:
        d = s.get_data()
        print('  %-8s VA=%#010x VSize=%#010x RawPtr=%#010x RawSize=%#010x Entropy=%.4f MD5=%s Char=%#x' % (
            s.Name.rstrip(b'\0').decode('latin1'), s.VirtualAddress, s.Misc_VirtualSize,
            s.PointerToRawData, s.SizeOfRawData, entropy(d), hashlib.md5(d).hexdigest()[:12], s.Characteristics))
    print('overlay offset', pe.get_overlay_data_start_offset(), 'total len', len(dec))
    if pe.get_overlay_data_start_offset():
        ov = dec[pe.get_overlay_data_start_offset():]
        print('overlay len', len(ov), 'entropy', entropy(ov), 'head', ov[:64].hex(), 'tail', ov[-64:].hex())

    # directories details
    if hasattr(pe, 'DIRECTORY_ENTRY_IMPORT'):
        print('\nImports:')
        for entry in pe.DIRECTORY_ENTRY_IMPORT:
            print(' ', entry.dll.decode('latin1', 'replace'), len(entry.imports), 'symbols')
            for imp in entry.imports[:40]:
                print('    %#x %s' % (imp.address, imp.name))
    else:
        print('\nNo import directory parsed')
    if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
        print('\nExports:', pe.DIRECTORY_ENTRY_EXPORT.name)
        for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols[:60]:
            print('   ', sym.ordinal, sym.name, hex(sym.address))
    if hasattr(pe, 'DIRECTORY_ENTRY_TLS'):
        print('\nTLS directory present')
    if hasattr(pe, 'DIRECTORY_ENTRY_RESOURCE'):
        print('\nResources present')
    if hasattr(pe, 'DIRECTORY_ENTRY_DEBUG'):
        print('\nDebug dirs:', len(pe.DIRECTORY_ENTRY_DEBUG))
        for dbg in pe.DIRECTORY_ENTRY_DEBUG[:5]:
            print('   type', dbg.struct.Type, 'size', dbg.struct.SizeOfData, 'addr', hex(dbg.struct.AddressOfRawData), 'ptr', hex(dbg.struct.PointerToRawData))
            try:
                print('   data', dec[dbg.struct.PointerToRawData:dbg.struct.PointerToRawData + dbg.struct.SizeOfData][:120])
            except Exception as e:
                print('   err', e)

    # security directory / certificate table
    sec_idx = 4
    sec = oh.DATA_DIRECTORY[sec_idx]
    print('\nSecurity dir: file offset %#x size %#x (win cert table)' % (sec.VirtualAddress, sec.Size))
    if sec.Size:
        certblob = dec[sec.VirtualAddress:sec.VirtualAddress + sec.Size]
        print('cert blob head', certblob[:32].hex())
        off = sec.VirtualAddress
        end = sec.VirtualAddress + sec.Size
        n = 0
        while off < end and n < 10:
            length, rev, ctype = struct.unpack_from('<IHH', dec, off)
            print('  WIN_CERTIFICATE len=%d rev=%#x type=%#x at %#x' % (length, rev, ctype, off))
            if length == 0:
                break
            body = dec[off + 8:off + length]
            open(os.path.join(OUT, 'cert_%d.der' % n), 'wb').write(body)
            off += (length + 7) & ~7
            n += 1

    # scan decoded for embedded MZ/PE
    print('\n=== Embedded PE scan (decoded) ===')
    for m in re.finditer(b'MZ', dec):
        off = m.start()
        try:
            e_lfanew = struct.unpack_from('<I', dec, off + 0x3c)[0]
            if 0x40 <= e_lfanew < 0x400 and off + e_lfanew + 24 <= len(dec) and dec[off + e_lfanew:off + e_lfanew + 4] == b'PE\0\0':
                mach = struct.unpack_from('<H', dec, off + e_lfanew + 4)[0]
                nsec = struct.unpack_from('<H', dec, off + e_lfanew + 6)[0]
                if mach in (0x14c, 0x8664, 0xaa64, 0x1c0, 0x1c4):
                    print('  candidate MZ at %#x e_lfanew=%#x machine=%#x nsec=%d' % (off, e_lfanew, mach, nsec))
        except Exception:
            pass

    # same scan raw
    print('\n=== Embedded PE scan (raw .eac) ===')
    cnt = 0
    for m in re.finditer(b'MZ', raw):
        off = m.start()
        try:
            e_lfanew = struct.unpack_from('<I', raw, off + 0x3c)[0]
            if 0x40 <= e_lfanew < 0x400 and off + e_lfanew + 24 <= len(raw) and raw[off + e_lfanew:off + e_lfanew + 4] == b'PE\0\0':
                mach = struct.unpack_from('<H', raw, off + e_lfanew + 4)[0]
                nsec = struct.unpack_from('<H', raw, off + e_lfanew + 6)[0]
                if mach in (0x14c, 0x8664, 0xaa64, 0x1c0, 0x1c4):
                    cnt += 1
                    print('  candidate MZ at %#x e_lfanew=%#x machine=%#x nsec=%d' % (off, e_lfanew, mach, nsec))
        except Exception:
            pass
    print('raw candidates', cnt)

    print('\n=== Entropy map (decoded, 1 MiB blocks) ===')
    for off, e in shannon_blocks(dec, 0x100000):
        print('  %#010x  %.4f' % (off, e))

    print('\n=== Entropy map (decoded, 64 KiB blocks; only <7.0 shown) ===')
    for off, e in shannon_blocks(dec, 0x10000):
        if e < 7.0:
            print('  %#010x  %.4f' % (off, e))


if __name__ == '__main__':
    main()
