import sys, json

P = r"C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\script.json"
want = {int(a, 16) for a in sys.argv[1:]}
found = {}
pend = None
with open(P, encoding="utf-8", errors="replace") as f:
    for line in f:
        s = line.strip()
        if s.startswith('"Address": '):
            try:
                a = int(s.split(":", 1)[1].strip().rstrip(","))
            except ValueError:
                a = None
            pend = a if a in want else None
        elif pend is not None and s.startswith('"Name": '):
            found[pend] = s[len('"Name": '):].strip().rstrip(",")
            pend = None
        elif pend is not None and s.startswith('"Signature": '):
            found[pend] = found.get(pend, "") + " " + s[len('"Signature": '):].strip().rstrip(",")
            pend = None
for k in sorted(found):
    print(hex(k), found[k])
for k in sorted(want - set(found)):
    print(hex(k), "NOT FOUND")
