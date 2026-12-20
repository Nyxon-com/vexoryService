import re, os, sys, bisect, pickle

DUMP = r"C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\dump.cs"
CACHE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "_idx_current.pkl")
cls_re = re.compile(r"^(?:public|private|internal|protected|abstract|sealed|static|readonly|\s)*(class|struct|interface|enum)\s+([^\s{]+)")
rva_re = re.compile(r"// RVA: 0x([0-9A-Fa-f]+) Offset: 0x([0-9A-Fa-f]+) VA: 0x([0-9A-Fa-f]+)")

def build():
    idx = {}
    ns = ""
    cur = "?"
    with open(DUMP, encoding="utf-8", errors="replace") as fh:
        lines = fh.read().splitlines()
    for i, line in enumerate(lines):
        s = line.strip()
        if s.startswith("// Namespace:"):
            ns = s.split(":", 1)[1].strip()
            continue
        m = cls_re.match(s)
        if m and not s.startswith("//"):
            cur = (ns + "." if ns else "") + m.group(2).strip()
            continue
        m = rva_re.search(s)
        if m:
            rva = int(m.group(1), 16)
            decl = lines[i + 1].strip() if i + 1 < len(lines) else ""
            if decl.startswith("["):
                decl = lines[i + 2].strip() if i + 2 < len(lines) else decl
            idx[rva] = (cur, decl)
    return idx

def load():
    if os.path.exists(CACHE) and os.path.getmtime(CACHE) >= os.path.getmtime(DUMP):
        return pickle.load(open(CACHE, "rb"))
    idx = build()
    pickle.dump(idx, open(CACHE, "wb"))
    return idx

if __name__ == "__main__":
    idx = load()
    ks = sorted(idx)
    print(len(idx), "methods; range", hex(ks[0]), hex(ks[-1]))
    for a in sys.argv[1:]:
        rva = int(a, 16)
        hit = idx.get(rva)
        if hit:
            print(hex(rva), "=>", hit[0], "::", hit[1])
        else:
            i = bisect.bisect_left(ks, rva)
            print(hex(rva), "=> NONE; near:", [(hex(k), idx[k][0] + " :: " + idx[k][1]) for k in ks[max(0, i - 1):i + 2]])
