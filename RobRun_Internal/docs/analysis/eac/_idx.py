import re, sys, glob, os, json, pickle

ROOT = r"C:\Users\space\Documents\lo\RobRunInternal"
CACHE = os.path.join(ROOT, "analysis", "eac", "_rva_index.pkl")

def build():
    idx = {}
    pat_rva = re.compile(r"// RVA: 0x([0-9A-Fa-f]+) VA: 0x[0-9A-Fa-f]+ Token: 0x[0-9A-Fa-f]+")
    for f in glob.glob(os.path.join(ROOT, "dump", "*.cs")):
        dll = os.path.basename(f)
        cur_class = "?"
        lines = open(f, encoding="utf-8", errors="replace").read().splitlines()
        n = len(lines)
        for i, ln in enumerate(lines):
            s = ln.strip()
            if s.startswith("class ") or s.startswith("struct ") or s.startswith("interface ") or s.startswith("enum "):
                cur_class = s.rstrip(" {")
            m = pat_rva.search(ln)
            if m:
                rva = int(m.group(1), 16)
                sig = lines[i + 1].strip() if i + 1 < n else "?"
                # also capture constructor name from class
                idx.setdefault(rva, (dll, cur_class, sig))
    return idx

def load():
    if os.path.exists(CACHE) and os.path.getmtime(CACHE) > os.path.getmtime(os.path.join(ROOT, "dump", "Game.dll.cs")):
        return pickle.load(open(CACHE, "rb"))
    idx = build()
    pickle.dump(idx, open(CACHE, "wb"))
    return idx

if __name__ == "__main__":
    idx = load()
    print(len(idx), "entries")
    for a in sys.argv[1:]:
        rva = int(a, 16)
        print(hex(rva), idx.get(rva))
