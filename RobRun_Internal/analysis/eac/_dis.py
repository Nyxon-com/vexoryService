import sys, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pefile, capstone
import _idx_current

DLL = r"C:\Program Files (x86)\Steam\steamapps\common\Rob Run\GameAssembly.dll"

def load_dll():
    p = pefile.PE(DLL, fast_load=True)
    data = open(DLL, "rb").read()
    ib = p.OPTIONAL_HEADER.ImageBase
    secs = [(s.VirtualAddress, s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData), s.PointerToRawData) for s in p.sections]
    pd = [s for s in p.sections if s.Name.startswith(b".pdata")][0]
    funcs = []
    for i in range(0, pd.SizeOfRawData, 12):
        b, e, u = struct.unpack_from("<III", data, pd.PointerToRawData + i)
        if b:
            funcs.append((b, e))
    funcs.sort()
    return p, data, ib, secs, funcs

P, DATA, IB, SECS, FUNCS = load_dll()

def r2o(rva):
    for a, b, o in SECS:
        if a <= rva < b:
            return o + (rva - a)
    return None

def func_at(rva):
    import bisect
    starts = [f[0] for f in FUNCS]
    i = bisect.bisect_right(starts, rva) - 1
    if i >= 0 and FUNCS[i][0] <= rva < FUNCS[i][1]:
        return FUNCS[i]
    return None

def disasm(start, end, annotate=True, idx=None):
    off = r2o(start)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    out = []
    for i in md.disasm(DATA[off:off + (end - start)], IB + start):
        rva = i.address - IB
        note = ""
        if annotate:
            # direct call / jmp target
            if i.mnemonic in ("call", "jmp") and i.op_str.startswith("0x"):
                t = int(i.op_str, 16) - IB
                fi = func_at(t)
                nm = None
                if idx is not None:
                    nm = idx.get(t)
                if t in (0x6e1690, 0x6e18f0, 0x6e1940, 0x6e09c0, 0x6dd620, 0x6e19d0):
                    names = {0x6e1690: "il2cpp_codegen_initialize_runtime_metadata", 0x6e18f0: "il2cpp_codegen_object_new", 0x6e1940: "il2cpp_codegen_raise_null_reference_exception", 0x6e09c0: "il2cpp_gc_wbarrier_set_field", 0x6dd620: "il2cpp_codegen_raise_exception", 0x6e19d0: "??runtime"}
                    note = " ; " + names[t]
                elif nm:
                    note = " ; %s :: %s" % (nm[0], nm[1][:90])
                elif fi:
                    note = " ; func %X" % t
            # rip-relative memory operand
            try:
                if "rip" in i.op_str:
                    # compute target from displacement
                    for op in i.operands:
                        if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP:
                            tgt = i.address + i.size + op.mem.disp - IB
                            note += " ; [RVA %X]" % tgt
            except Exception:
                pass
        out.append("%X: %-18s %-42s%s" % (i.address, i.bytes.hex(), i.mnemonic + " " + i.op_str, note))
    return "\n".join(out)

if __name__ == "__main__":
    idx = _idx_current.load()
    args = sys.argv[1:]
    for a in args:
        if "-" in a:
            s, e = a.split("-")
            start, end = int(s, 16), int(e, 16)
        else:
            start = int(a, 16)
            f = func_at(start)
            if not f:
                print("no func at", a); continue
            end = f[1]
        print("=== RVA %X-%X (VA %X) ===" % (start, end, IB + start))
        print(disasm(start, end, True, idx))
