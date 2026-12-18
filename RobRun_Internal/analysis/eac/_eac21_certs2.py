import os, struct, sys, hashlib, re
from cryptography import x509
from cryptography.hazmat.primitives import hashes
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
OUT = os.path.join(os.environ['LOCALAPPDATA'], r'Temp\opencode\eac21')
b = open(os.path.join(OUT, 'blob3_mod.bin'), 'rb').read()

# Walk .rdata searching for DER SEQUENCEs that parse as cert / crl at any 0x30 0x82 / 0x30 0x81 boundary
for m in re.finditer(rb'\x30\x82', b[0x279a00:0x279a00+0x77200]):
    o = 0x279a00 + m.start()
    ln = struct.unpack_from('>H', b, o+2)[0] + 4
    if ln < 200 or o + ln > len(b): continue
    blob = b[o:o+ln]
    kind = None
    try:
        c = x509.load_der_x509_certificate(blob)
        kind = 'cert ' + c.subject.rfc4514_string() + ' | iss ' + c.issuer.rfc4514_string()
        sha = c.fingerprint(hashes.SHA256()).hex()
        kind += ' | nb %s na %s | sha256 %s' % (c.not_valid_before_utc, c.not_valid_after_utc, sha)
    except Exception as e:
        try:
            crl = x509.load_der_x509_crl(blob)
            kind = 'CRL issuer ' + crl.issuer.rfc4514_string()
        except Exception as e2:
            kind = 'not cert (%s)' % type(e).__name__
    print('@%#x len %d: %s' % (o, ln, kind))

# Dump region 0x2d1e00..0x2d2b00 summary using 0x30 tag lengths
print('\n=== 0x2d1c00..0x2d2b00 scan of DER 0x30 0x82/0x81/0x03 ===')
seg_start = 0x2d1c00; seg = b[seg_start:0x2d2b00]
for m in re.finditer(rb'\x30\x8[123]', seg):
    o = seg_start + m.start()
    if b[o+1] == 0x82: ln = struct.unpack_from('>H', b, o+2)[0] + 4; hl = 4
    elif b[o+1] == 0x81: ln = b[o+2] + 3; hl = 3
    else: ln = b[o+2] + 3; hl = 3
    print('  @%#x tag %s len %d head %s' % (o, b[o:o+2].hex(), ln, b[o:o+16].hex()))
