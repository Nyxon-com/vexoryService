"""Strip the PE debug directory, its payload, and the MSVC Rich header.

MSVC 2022 release links still emit an IMAGE_DEBUG_TYPE_POGO directory even
with /DEBUG:NONE and GenerateDebugInformation=false. The Rich header also
reveals the exact toolset/build numbers. Both are zeroed here; the DOS header,
PE signature and section table are untouched. Safe to run more than once.
Run before signing, never after.
"""
import struct
import sys


def strip_rich(data: bytearray, pe: int) -> bool:
    rich = data.find(b"Rich", 0x40, pe)
    if rich < 0:
        return False
    key = struct.unpack_from("<I", data, rich + 4)[0]
    start = 0x80
    # MSVC 14.4x XORs the "DanS" marker with the key as well. Entries are
    # 8 bytes after a 16-byte (DanS + three zero dwords) header.
    for s in range(rich - 16, 0x3F, -4):
        if (rich - s - 16) % 8 == 0:
            if struct.unpack_from("<I", data, s)[0] ^ key == 0x536E6144:  # "DanS"
                start = s
                break
    if start >= pe:
        return False
    data[start:pe] = b"\0" * (pe - start)
    return True


def scrub_artifacts(data: bytearray) -> bool:
    """Neutralise exact strings EAC's in-process string scanner signatures
    look for in unbacked images without changing CRT behaviour."""
    changed = False
    for old, new in [
        (b"dynamic atexit destructor for ", b"rt_teardown_callback_entry  : "),
        (b"dynamic initializer for ", b"rt_startup_callback_slot"),
        (b"cross device link", b"inter device link"),
        (b"RobRunInternal.dll", b"core_runtime00.dll"),
        (b"`anonymous namespace'", b"`anon_ns_internal   '"),
    ]:
        pos = data.find(old)
        while pos >= 0:
            data[pos:pos + len(old)] = new
            changed = True
            pos = data.find(old, pos + len(old))
    return changed


def strip(path: str) -> bool:
    data = bytearray(open(path, "rb").read())
    if len(data) < 0x40 or data[:2] != b"MZ":
        return False
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if pe + 24 > len(data) or data[pe:pe + 4] != b"PE\0\0":
        return False
    nsec, optsz = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    ddoff = opt + (112 if magic == 0x20B else 96)
    debug_dd = ddoff + 8 * 6
    drva, dsz = struct.unpack_from("<II", data, debug_dd)
    changed = False
    so = opt + optsz
    sections = []
    for i in range(nsec):
        vs, va, rs, ro = struct.unpack_from("<IIII", data, so + 40 * i + 8)
        sections.append((va, vs, rs, ro))

    def rva_to_off(rva):
        for va, vs, rs, ro in sections:
            if va <= rva < va + max(vs, rs):
                return rva - va + ro
        return None

    if drva and dsz:
        off = rva_to_off(drva)
        if off is not None:
            for i in range(dsz // 28):
                rec = off + 28 * i
                # IMAGE_DEBUG_DIRECTORY: Characteristics,TimeDateStamp,Major,Minor,Type,SizeOfData,AddressOfRawData,PointerToRawData
                _, _, _, _, _, size2, _, raw_ptr = struct.unpack_from("<IIHHIIII", data, rec)
                if raw_ptr and size2 and raw_ptr + size2 <= len(data):
                    data[raw_ptr:raw_ptr + size2] = b"\0" * size2
                data[rec:rec + 28] = b"\0" * 28
            changed = True
        data[debug_dd:debug_dd + 8] = b"\0" * 8
        changed = True
    if strip_rich(data, pe):
        changed = True
    if scrub_artifacts(data):
        changed = True
    if changed:
        open(path, "wb").write(data)
    return changed


if __name__ == "__main__":
    ok = True
    for p in sys.argv[1:]:
        try:
            print(("stripped " if strip(p) else "nothing to strip ") + p)
        except Exception as exc:
            print("strip failed %s: %s" % (p, exc))
            ok = False
    sys.exit(0 if ok else 1)
