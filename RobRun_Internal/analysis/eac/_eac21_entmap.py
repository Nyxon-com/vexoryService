import os, math
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
pe_off = 0x109c00; data_off = 0x10b000
data = dec[pe_off:pe_off + 0x215f200]
def ent(b):
    c=[0]*256
    for x in b: c[x]+=1
    n=len(b); return -sum((k/n)*math.log2(k/n) for k in c if k)

BS = 0x10000
vals = []
for off in range(0, len(data), BS):
    vals.append(ent(data[off:off+BS]))
# summarize runs by rounded entropy
print('block size', hex(BS), 'nblocks', len(vals))
# print compact rows: offset, entropy for transitions where entropy < 7.9 or change > 0.02
prev = None
for i, e in enumerate(vals):
    tag = ''
    if e < 7.9: tag = ' <7.9'
    if prev is not None and abs(e - prev) > 0.05: tag += ' JUMP'
    if tag:
        print('  data+%#09x RVA %#09x ent %.4f%s' % (i*BS, data_off + i*BS, e, tag))
    prev = e

print('\n=== Exhaustive scan: find blocks where entropy < 7.5 (ranges) ===')
inrun = None
runs = []
for i, e in enumerate(vals):
    if e < 7.5:
        if inrun is None: inrun = [i, i, e]
        else: inrun[1] = i; inrun[2] = min(inrun[2], e)
    else:
        if inrun is not None: runs.append(inrun); inrun = None
if inrun: runs.append(inrun)
for a, b, mn in runs[:80]:
    print('  data+%#09x..%#09x (%d blocks) min ent %.3f' % (a*BS, (b+1)*BS, b-a+1, mn))

# Find first offset where entropy drops below 7.9 from the start
for i, e in enumerate(vals):
    if e < 7.9:
        print('first <7.9 block at data+%#x ent %.4f' % (i*BS, e)); break

# Detailed 4K profile 0x1600000..0x1800000 boundaries
print('\n=== 256K map from data+0x1600000 to 0x1900000 ===')
for off in range(0x1600000, 0x1900000, 0x40000):
    print('  data+%#09x %.4f' % (off, ent(data[off:off+0x40000])))
