import os, re, sys, collections
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
d = open(os.path.join(OUT, 'blob3_mod.bin'), 'rb').read()
secs = [('.text', 0x400, 0x279600), ('.rdata', 0x279a00, 0x77200), ('.data', 0x2f0c00, 0x200), ('<zero>', 0x2f0e00, 0x7800), ('_RDATA', 0x2f8600, 0x200), ('.reloc', 0x2f8800, 0x4600), ('<vm>', 0x2fce00, 0x13ac000), ('.pdata', 0x16a8e00, 0x8a00)]
def sec_of(off):
    for n, p, s in secs:
        if p <= off < p + s: return n
    return '?'
asc = [(m.start(), m.group().decode('latin1')) for m in re.finditer(rb'[\x20-\x7e]{5,}', d)]
cnt = collections.Counter(sec_of(o) for o, _ in asc)
print('ASCII>=5 by section:', cnt)

# heuristic: "real-looking" strings: has at least 3 alpha chars and typical word patterns
def wordy(s):
    letters = sum(c.isalpha() for c in s)
    if letters < 4: return False
    # common english-ish substrings
    return bool(re.search(r'[A-Za-z]{3,}[ _\-\./:][A-Za-z]{2,}', s)) or bool(re.search(r'^[A-Z][a-z]{3,}', s)) or bool(re.search(r'[a-z]{5,}', s))

for name, p, s in secs:
    seg = d[p:p+s]
    hits = []
    for m in re.finditer(rb'[\x20-\x7e]{6,}', seg):
        t = m.group().decode('latin1')
        if wordy(t):
            hits.append((p + m.start(), t))
    print('\n=== %s wordy-looking strings: %d ===' % (name, len(hits)))
    for off, t in hits[:80]:
        print('  %08x %s' % (off, t[:170]))
