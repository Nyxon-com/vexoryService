import os, struct, sys, hashlib, re
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')

def find_certs(buf, base=0, label=''):
    print('=== CERTS in %s ===' % label)
    seen = set()
    res = []
    for m in re.finditer(rb'\x30\x82', buf):
        o = m.start()
        if o + 4 > len(buf): continue
        ln = struct.unpack_from('>H', buf, o + 2)[0] + 4
        if ln < 400 or o + ln > len(buf): continue
        blob = buf[o:o+ln]
        try:
            c = x509.load_der_x509_certificate(blob)
            key = c.fingerprint(hashes.SHA256())
            if key in seen: continue
            seen.add(key)
            # sanity: re-encode length identical
            if len(blob) != ln: continue
            res.append((base + o, ln, c))
        except Exception:
            pass
    for off, ln, c in res:
        print('  @%#x len %d sha256 %s' % (off, ln, c.fingerprint(hashes.SHA256()).hex()))
        print('     subj: %s' % c.subject.rfc4514_string())
        print('     iss : %s' % c.issuer.rfc4514_string())
        print('     nb  : %s  na: %s  serial %#x' % (c.not_valid_before_utc, c.not_valid_after_utc, c.serial_number))
        try:
            print('     key : %s %s' % (type(c.public_key()).__name__, getattr(c.public_key(), 'key_size', '')))
        except Exception as e:
            print('     key err', e)
        try:
            for ext in c.extensions:
                print('     ext : %s critical=%s' % (ext.oid._name, ext.critical))
        except Exception:
            pass
    print('  total unique certs:', len(res))
    return res

dec = open(os.path.join(OUT, 'decoded.bin'), 'rb').read()
a_rdata = dec[0xefc00:0xefc00 + 0x1a000]
find_certs(a_rdata, 0xefc00, 'a.dll .rdata')

b = open(os.path.join(OUT, 'blob3_mod.bin'), 'rb').read()
b_rdata = b[0x279a00:0x279a00 + 0x77200]
find_certs(b_rdata, 0x279a00, 'b.dll .rdata')

# also dump the .rdata region around 0x2d2000..0x2d2b00 in b.dll to see structure
print('\n=== b.dll .rdata 0x2d2200..0x2d2b00 hex/ascii ===')
seg = b[0x2d2200:0x2d2b00]
for i in range(0, len(seg), 16):
    c = seg[i:i+16]
    asc = ''.join(chr(x) if 32 <= x < 127 else '.' for x in c)
    if i < 0x200 or any(32 <= x < 127 for x in c):
        print('  %08x %s %s' % (0x2d2200 + i, c.hex(' '), asc))
