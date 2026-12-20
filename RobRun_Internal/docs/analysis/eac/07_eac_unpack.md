# 07 — EasyAntiCheat_EOS.sys — protection, unpack & payload audit

**Date:** 2026-12-16
**Target:** `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`
**Size:** 48,115,352 bytes (`0x2DE2E98`)
**SHA-256:** `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f`
**MD5:** `fbe48776fad4596e9d1daa0df261142d`
**Method:** read-only static analysis with Python 3.12 (`pefile`, `capstone`, `unicorn`), `rizin 0.9.1`, PowerShell `Get-AuthenticodeSignature`. One in-process Unicorn emulation of the first 2,753 instructions of the driver entry stub (no OS calls, no driver loading, no service touched, no files in `Program Files` modified). Nothing was executed from the target.

---

## 1. Verdict up front

| Question | Answer |
|---|---|
| Packer / compressor container? | **No.** No overlay, no packed section, no embedded archive. Sections map 1:1 (raw ≈ virtual) and `.text` is plainly mapped on disk. |
| Commercial protector? | **VMProtect 3.x-family (virtualization + mutation + import protection), section names scrubbed.** Two unnamed sections: a 32 KB zero section and the 42.3 MB R-X VM section at `0x3b8000`. No Themida/WinLicense markers or section names. |
| Real code recoverable with a generic unpacker? | **No generic unpack step exists.** Native code is already on disk. Several MB of logic is VMP bytecode behind ~9,400 VM entry sites, and `.text` itself is partly mutation-obfuscated (644 inline hash/call-obfuscation prologues). |
| Embedded PE / ELF / payload? | **None.** Only the file's own MZ/PE. Zero valid zlib/gzip/LZMA streams; no ZIP/7z/RAR/XZ/Zstd/LZ4. |
| Embedded config / scripts? | No scripts. `.rsrc` holds only `VS_VERSION_INFO`. A ~212 KB high-entropy data region lives in `.rdata` (crypto/OID tables, masked kernel-code patterns, TPM `Spec ID Event03`, opaque tables) — data, not a PE. |
| Emulatable statically? | **Only the VM entry stub / isolated native helpers.** Full driver init is not practical without a fake Windows kernel (`FltRegisterFilter`, driver/registry objects, TEB/PEB, CPUID/MSR, etc.). Unicorn proved the entry chain executes 2,753 instructions then dies on an environment-derived read. |
| What needs live dumping? | Resolved API pointers (only 1 static import), `FLT_REGISTRATION` + callbacks, any runtime-decoded state in the `.rdata` blob, VM context/pool, and everything inside virtualized functions (DriverEntry main is fully virtualized). |

---

## 2. Identity and headers

| Field | Value |
|---|---|
| Machine / format | `0x8664` PE32+ native driver, 8 sections |
| TimeDateStamp | `0x6B1923E5` = 2026-12-09 09:48:21 UTC |
| Linker | 14.00 (VS 2022), checksum `0x02DE8578` (matches computed) |
| ImageBase / SizeOfImage | `0x140000000` / `0x2E32000` (48,439,296 B) |
| Entry point | RVA `0x2AC5F8` (file offset `0x2AB9F8`) |
| Debug (CodeView RSDS) | `ZLLD` + GUID `7574003A0ED35A7F4C4C44205044422E1`, PDB `Core.pdb` |
| Version resource | Product `Easy Anti-Cheat (EOS)` / FileDescription `Easy Anti-Cheat (EOS) driver` / ProductVersion `3.2.0` / InternalName `EasyAntiCheat_EOS.sys` / Company `EasyAntiCheat Oy` / Copyright `Epic Games, Inc.` |
| Authenticode | **Valid.** Signer `CN=Epic Games Inc., O=Epic Games Inc., L=Cary, S=North Carolina, C=US, SERIALNUMBER=D03752763, OID.2.5.4.15=Private Organization, OID.1.3.6.1.4.1.311.60.2.1.2=Maryland, OID.1.3.6.1.4.1.311.60.2.1.3=US`; issuer `DigiCert Trusted G4 Code Signing RSA4096 SHA384 2021 CA1`; serial `098C9339B51A60B6D52F36B70B5FAAA7`; thumbprint `3CD980E3BACD8FB6FB3F532AFF62753FB7DE47A8`; valid 2026-02-02 → 2029-02-02. Timestamp cert: `DigiCert SHA256 RSA4096 Timestamp Responder 2026 1`. Security directory `0x2DDDC00`, size `0x5298` (21,144 B), ends exactly at EOF. |
| Imports | **One:** `FLTMGR.SYS!FltRegisterFilter` at IAT RVA `0x34FA88` (descriptor RVA `0x34FA50`). No `ntoskrnl.exe` imports at all. |
| Load config | RVA `0x309EF0`, size `0x140`; SecurityCookie VA `0x140359190`; GuardCFCheck `0x14034F9F0`; GuardCFDispatch `0x14034F9F8`; GuardFlags `0x100` (`IMAGE_GUARD_RF_INSTRUMENTED`), no CFG function table; GuardXFG check/dispatch/table pointers present. `0x2AC000` is a `jmp qword ptr [rip+0xA39F2]` CFG dispatch thunk. |
| Exception dir | RVA `0x2E21000`, size `0x10668` → 5,598 `RUNTIME_FUNCTION` entries; `.pdata` raw 0x10800. Function begin RVAs range `0x1270..0x4D53AB` (nothing above ~5.05 MB). |
| Relocations | `.reloc` RVA `0x3B4000`, size `0x33A4` (1,650-ish DIR64 entries) |
| Resources | Only `VS_VERSION_INFO`; no icons, manifests, scripts, or embedded files |
| Overlay after last section | **0 bytes** beyond the certificate (file ends at `0x2DE2E98` = cert end) |

Sibling files for context: `EasyAntiCheat_EOS.exe` (1,043,896 B, i386, signed Epic Games, PE timestamp 2026-11-21) and `EasyAntiCheat_EOS.exe.bak` (1,041,336 B, older i386 build, PE timestamp 2026-10-21, still validly signed). Both are service-era binaries, not covered here. The current `.sys` is transiently loaded as `EasyAntiCheat_EOSSys` per prior notes (`16_eac_config_certs.md`).

---

## 3. Section map and entropy

| # | Name | RVA | Virtual size | Raw ptr | Raw size | Entropy | Characteristics |
|---|---|---|---:|---:|---:|---:|---|
| 0 | `.text` | `0x1000` | `0x2AB624` | `0x400` | `0x2AB800` | 6.721 | RX code, not paged |
| 1 | `.rdata` | `0x2AD000` | `0xAB4E8` | `0x2ABC00` | `0xAB600` | 6.087 | R data, not paged |
| 2 | `.data` | `0x359000` | `0x50DC0` | `0x357200` | `0x2200` | 3.364 | RW data |
| 3 | *(empty name)* | `0x3AA000` | `0x80A0` | `0x359400` | `0x8200` | 0.000 | R data, all zero (zero-fill/BSS-like) |
| 4 | `.rsrc` | `0x3B3000` | `0x330` | `0x361600` | `0x400` | 2.750 | version info only |
| 5 | `.reloc` | `0x3B4000` | `0x33A4` | `0x361A00` | `0x3400` | 5.441 | relocs |
| 6 | *(empty name)* | `0x3B8000` | `0x2A69000` | `0x364E00` | `0x2A68600` | 6.655 | **RX code, 42.3 MB, VMProtect section** |
| 7 | `.pdata` | `0x2E21000` | `0x11000` | `0x2DCD400` | `0x10800` | 6.567 | R data |

Section SHA-256 prefixes (raw, first 16 bytes): `.text 2e9353da41144903…`, `.rdata 42777260e18667ba…`, `.data 0b0ed93be2feec4b…`, zero section `72ffff370b5cc9b0…`, unnamed RX `be4e422699f066a1…`, `.pdata 5c24579b2c1e64c7…`.

Per-1 MB sliding entropy across the whole file is flat at **6.31–6.72**; only the Authenticode certificate (7.587) and a 274 KB pocket in `.rdata` exceed 7.0 (see §5). The unnamed RX section's own 4 KB blocks average **6.488**, max **6.852**, zero blocks > 7.0 — dense x64 code with inline constants, not ciphertext.

---

## 4. Protection: what it is and how it was identified

### 4.1 VMProtect 3.x x64 VM / mutation / import protection

**No product strings remain** (`VMProtect`, `.vmp0`, `.vmp1`, `.vmp2` absent; section names zeroed). Identification is structural, from the code:

1. **DriverEntry delegates to a VM entry at `0x45A76C`:**
   ```
   0x1402AC5F8  mov [rsp+8],rbx; push rdi; sub rsp,0x20; ...
                call 0x1402AC5C8      ; __security_init_cookie style helper
                call 0x1400E36A2      ; -> e9 c5 70 37 00  (jmp 0x14045A76C)
   0x14045A76C  48 8d a4 24 40 fe ff ff   lea  rsp,[rsp-0x1c0]
                48 b8 0e d3 71 e2 67 4c cc 2a  movabs rax,0x2acc4c67e271d30e
                49 89 04 24              mov  [r12],rax
                48 83 e4 f0              and  rsp,-0x10
                48 83 ec 08              sub  rsp,8
                e9 7b 2a 74 01           jmp  0x141B9D20F
   ```
   `0x45A76C` is a complete VMP virtualized-function entry: reserve 0x1c0 on the stack, call the context-save helper at `0x3B8000`, write a unique 64-bit **seed** into `[r12]`, align, jump to the VM dispatcher stub.

2. **Context-save / restore helper pair** at the start of the unnamed RX section:
   - `0x3B8000`: saves all GPRs, XMM0–15, RFLAGS into a 0x1c0-byte frame; ends `lea r12,[rsp+8]; ret` (`0x3B810B`).
   - `0x3B812E`: restore path (`ret` at `0x3B8238` moves back to caller).
   - The "call gate" stubs around `0x3B8217` do:
     `mov rsp,r12; call restore; lea rsp,[rsp+0x1c0]; call qword ptr [rsp+8]; lea rsp,[rsp-0x1c0]; call save; movabs rax,seed; mov [r12],rax; and rsp,-0x10; sub rsp,8; jmp dispatcher`.
     This is a classic VMProtect call-context trampoline (VM → native → VM).

3. **Dispatcher / VM state on `r12`.** The target of DriverEntry's entry (`0x1B9D20F`) begins:
   ```
   mov rax,[r12]                 ; seed
   movabs rcx,0x02D952BCA4F062A6 ; per-VM add key
   add rcx,rax ; mov [r12],rcx
   movabs rcx,0x0F30EFD0EC8E1777
   add rcx,rax ; mov [r12+0x198],rcx
   add rax,[r12+0x158]
   movabs rcx,0xD533B3981DD01E83
   add rcx,rax ; jmp rcx
   ```
   followed by chains through other generated stubs (`0x1B9D250`, `0x1B9D2CF`, …). The 0x1c0 stack reserve, `r12` VM-stack pointer, save/restore pair, seed store, and page-handler chain are the VMProtect 3.x x64 architecture (the same layout documented in public VMP 3.x devirtualization work; exact VMP build/version is not byte-proven because version markers are stripped).

4. **Scale (measured with Python byte patterns, 2026-12-16 build):**

   | Pattern | Count | Where |
   |---|---:|---|
   | `lea rsp,[rsp-0x1c0]` | 13,875 | all in unnamed RX (`0x3B8000+`) |
   | `mov rsp,r12` | 13,327 | unnamed RX |
   | `lea rsp,[rsp+0x1c0]` | 13,324 | unnamed RX |
   | `call qword ptr [rsp+8]` | 12,017 | unnamed RX |
   | `mov [r12],rax` after seed load | 10,335 | unnamed RX (+60 incidental in `.text`) |
   | Loose VMENTER shape (`lea rsp,[rsp-0x1c0]; call; movabs rax,seed; mov [r12],rax`) | **9,440** | unnamed RX; **9,440 unique seeds** |
   | Strict 12-part VMENTER regex incl. save/call gate/`and`/`sub`/`jmp` | **8,602** | unnamed RX; **8,602 unique seeds** |

   Seeds are 64-bit and unique per site (no reuse). Dispatcher targets are mostly inside the unnamed RX section, spread across the entire 42 MB; 773 of the strict-pattern targets fell outside any section or in `.data/.pdata/.reloc` (misaligned pattern hits / non-standard stubs) and the rest inside the RX section.

5. **Handler code mass.** Samples at `0x500000`, `0x800000`, `0x1000000`, `0x1800000`, `0x2000000`, `0x2800000` decode as x64 with almost no invalid bytes and share the same opcode profile: `mov` ~30%, `xor`/`add`/`imul`/`shr`/`sub`/`and`/`or` ~6–10% each, `movabs` (10-byte) ~1,300–1,800 per 64 KB; instruction length mix dominated by 3-, 4-, 7- and 10-byte forms. Only the first ~1.4 MB of the section has unwind info (4,068 RUNTIME_FUNCTIONs); the remaining ~41 MB is unwind-less generated VM code / handler blobs / inline constants.

6. **Second obfuscation pass inside `.text`.** 644 occurrences of
   `48 b8 93 fd 59 66 b8 fe e8 d6` (`movabs rax, 0xD6E8FEB86659FD93`) in `.text` only. Functions such as `0x17201C` (Wintrust-name dispatcher), `0xA8E56` (disk/HWID formatting), `0xD10FD` (`\EasyAntiCheat_EOS\` path/cert routine), `0x1AD15E` (cert policy names) start with the same inline hash/mix sequence (`imul` → `shr 0x20` → variable `shr` → `xor` → `imul` → `xor`) and then make computed indirect calls through globals (`mov r9,[rip+…]; sub r9,rax; call r9`) — inline call/API obfuscation, mixed with normal MSVC code.

7. **`.text` is only ~half covered by `.pdata`.** 1,530 functions / 1,403,958 bytes = **50.2% of `.text`** (`0x2AB624` bytes). The other half contains padding, jump/constant tables, and no-unwind generated code (obfuscation/trampolines).

8. **Import protection.** Only `FLTMGR.SYS!FltRegisterFilter` is imported; there are no `ntoskrnl` imports and no static `Zw*`/`Mm*` IAT. Kernel APIs, registry/file calls, and FltMgr calls are resolved at runtime through obfuscated indirect calls (`call r8` computed from `[rip+global] - hash`) or through VMP-encrypted import stubs. Static call-graph recovery to Windows APIs is therefore blind outside the few direct hashed-call paths.

**Not Themida:** no `.winlice/.themida/.boot` section names, no Themida entry prologues or constants found; the entry/restore stubs and handler shapes match VMProtect 3.x, not Themida/Fish/Tiger.

---

## 5. Embedded payload, compression and entropy scan

### 5.1 Negative results

| Check | Result |
|---|---|
| Overlay after last section | **0 bytes** (certificate is inside the file's security directory; `pefile` "overlay 21144" is that certificate) |
| Valid embedded MZ/PE | 135 raw `MZ` byte pairs in code/data; only **1** has a plausible `e_lfanew` + `PE\0\0` + machine + section count: the file itself at offset 0. **No second PE.** |
| ELF (`\x7fELF`) | 0 |
| ZIP local (`PK\x03\x04`), 7z, RAR, CAB (`MSCF`), Zstd, LZ4 | 0 each |
| XZ / bzip2 | 0 each |
| gzip (`1f 8b 08`) | 1 byte hit at `0x279DB37` (inside handler code); **0 valid streams** |
| zlib (`78 9c`, `78 da`, `78 01`) | 500 sampled/checked candidate offsets; **0 decompressed valid output** |
| LZMA-alone (`5d 00 00`) | 71 hits; all 500-ish candidate windows tried with a forced size; **0 valid** |
| `.rsrc` | only `VS_VERSION_INFO` (parsed tree: type 16 → id 1 → lang 1033, 720-byte data) |
| Scripts / text config | none; no PowerShell/JS/Python/INI/JSON readable blocks outside normal wide strings |

### 5.2 Entropy map

- Whole file, 1 MB sliding: 6.31 → 6.72, except last 1 MB (certificate region) 6.70+.
- `.text`: 6.721; unnamed RX: 6.655; certificate: 7.587 over 21,144 B.
- **`.rdata` pocket:** 53 of 11,741 4 KB blocks are > 7.0, all in one RVA band **`0x30B400–0x34E400`** (file `0x30A000–0x34D000`); 41 blocks > 7.5 (max 7.97 at RVA `0x337000`). Contiguous high-entropy runs total 217,088 B out of 274,432 B in the band. This is the only ciphertext-class area in the image.

### 5.3 What the `.rdata` high-entropy band is

RVA `0x30B000–0x34F000` holds interleaved, structured data, not one compressed stream:

- At `0x30B2C8`: a self-referential table (`0x100, 0, 0, 0x14030B2C8, <random qwords…>`) — 846 qword pointers point into the band, 845 from inside itself (tables of tables).
- At `0x30D050–0x30D160`: **three masked code-pattern records**:
  `".text\0\0\0"` + `uint64 0x20` + 32-byte pattern + 32-byte wildcard mask, e.g. first pattern begins `48 8B C4 48 89 58 00 48 89 68 00 48 89 70 00 48 89 78 00 41 55 41 56 41 57 48 83 EC 00 41 8B 10` (x64 function prologues, wildcard bytes zero in mask). At `0x30D168`: `"PAGEKD\0\0"` and more pattern/code bytes. This is a kernel-prologue / function-location pattern database (`.text`, `PAGEKD` are ntoskrnl section names).
- `0x3250E0`: clean table of 64-bit VAs to Wintrust wide strings (see §6).
- `0x327130–0x3272D0`: byte/character-class tables and a 4-char-per-entry list (`ClfCClfIClfOClfsCM11CM13…`), then mixed binary tables.
- `0x329700–0x337000`: mixed tables, more pointer arrays, OID/DER blobs (`2a 86 48 86 f7 0d 01 01 0b` = sha256WithRSAEncryption, `…01 0c` = sha384WithRSAEncryption, etc.).
- `0x3339C0`: ASCII **`Spec ID Event03`** (TCG PC Client `TCG_EfiSpecIDEventStruct` signature used by TPM measured-boot event logs), followed by binary tables.
- `0x3375A8`: pointer table containing both in-band pointers and `.text` code pointers (`0x1400F7EED`, `0x1400F7F35`, `0x1403375D8`, `0x140337670`, `0x140337688`, …) — a vtable/dispatch structure.

Interpretation: the band is EAC's dense crypto/trust/config + signature/pattern data plus opaque (possibly encoded) tables — **not** an embedded PE and **not** a standard compressed stream. Strings like `Spec ID Event03` surviving inside 7.9-entropy data argue against a single compressed container. Whether any sub-blob is decoded/decrypted at runtime is a live-dump target (see §8).

### 5.4 Oodle compression SDK is statically linked

`.rdata` `0x34F75C–0x34F9C8` plus `.data` `0x359020–0x3591F8` hold unmistakable **Oodle (Epic/Rad Game Tools) LZ codec names and tables**:

- Codec names: `Kraken`, `Mermaid`, `Selkie`, `Leviathan`, `BitKnit`, `Hydra`, `LZHLW`, `LZBLW`, `LZNIB`, `LZNA`, `LZB16`, `lamsub`, `suband3`, `subandf`, `VeryFast`, `SuperFast`, `Fast`, `Normal`, `Optimal1..5`, `HyperFast1..4`, `None`, `default`, `aggressive`, `disable`, `normal`, `identity`.
- Error/format strings: `multiarray%s %d->%d : {`, `newlz chunk type %d = %s [%d->%d]`, `newlzf chunk type …`, `newlzhc chunk type …`.
- `.data` at `0x359190` (after the stack-cookie pair) is a small callback table pointing to `.text` stubs `0x1402912D0` (`xor eax,eax; ret`), `0x1402912E0` (`ret 0`), `0x1402912F0` (`mov eax,1; ret`), etc., followed by codec-name string pointers at `0x3591D0` and a byte string `0001020304…79`.
- Native `.text` references: `0x2A5AE0` (uses `" identity"` / `"multiarray…"`), `0x2A07E0`, `0x29A5E0`, `0x2930A0`, `0x2A5AE0` etc. These are ordinary MSVC functions, not virtualized, and the Oodle code is the bulk of the clean tail of `.text` (`0x28E000–0x2AC000`).

No Oodle stream was identified: the two large data areas (`.rdata` band, unnamed RX section) do not look like Oodle blocks, and there are no high-entropy blobs outside the `.rdata` band. The decompressor is present because EAC ships/links it, not because it wraps this driver's code. If a remote/config payload is fetched at runtime it would arrive outside this file.

---

## 6. Extracted strings and detection-logic leads

Only 56 wide strings exist outside code; 434 ASCII strings ≥6 chars in `.rdata` (most junk), 5,103 in `.text` (mostly instruction noise / obfuscation splinters), 16,121 junk runs in the unnamed RX section (`"MsrrnQb"` etc. inline constants). The meaningful ones are below.

### 6.1 Kernel-module / hypervisor artifacts

At `.rdata` RVA `0x34EBCD–0x34EC60` (ASCII, null-separated):
```
.ocx
.sys
.dll
\SystemRoot\System32\ntoskrnl.exe
\SystemRoot\System32\securekernel.exe
\SystemRoot\System32\hvix64.exe
\SystemRoot\System32\hvax64.exe
```
`hvix64.exe` / `hvax64.exe` are the Hyper-V hypervisor binaries, `securekernel.exe` is VBS/secure-kernel — strings consistent with a loaded-module / hypervisor-artifact scan alongside `.sys/.dll/.ocx` extension filters. No plain wide strings for this list (consume site likely virtualized or addressed through the `.rdata` tables; no direct RIP-relative reference found from `.text` or the unwind-covered RX functions).

### 6.2 Disk / volume / NIC hardware-ID formatting

Wide strings at RVA `0x34ED22–0x34EE68`:
```
%016llx-%016llx
:lun=%llx
MBR:%08x
%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x
%02x:%02x:%02x:%02x:%02x:%02x
Part:%u
CD:%u
%u.%u.%u.%u
```
`:lun=` (SCSI LUN), `MBR:` (MBR disk signature), `Part/ CD:` (partition/CD-ROM index), 16-byte and 6-byte MAC formatters, IPv4 dotted-quad. Xrefs: function **`0xA8E56–0xAA8F9`** uses all of these (`lea r8,[rip+…]` at `0xA95B7`, `0xAA0D6`, `0xAA283`, `0xAA36A`, `0xAA6E7`, `0xAA741`, `0xA97E8`, `0xA9EFD`). The function is heavily is mutated around normal calls and builds formatted hardware fingerprint strings.

### 6.3 Certificate / Wintrust trust verification

Wide strings at RVA `0x34ECA8–0x34F1C0`:
```
DriverCleanupPolicy, DriverFinalPolicy, DriverInitializePolicy
WintrustCertificateTrust, SoftpubCheckCert, SoftpubInitialize, SoftpubCleanup,
SoftpubAuthenticode, SoftpubLoadSignature, SoftpubLoadMessage, WintrustCertificateTrust,
CertCheck, Initialization, Certificate, Blob, _64_
FlightRoot, TrustedAppRoot, AuthRoot, ROOT
%016llx-%016llx
F750E6C3-38EE-11D1-85E5-00C04FC295EE
00AAC56B-CD44-11D0-8CC2-00C04FC295EE
\EasyAntiCheat_EOS\
% s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\   (actual: %s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\)
```
The two GUIDs are the Authenticode trust action IDs (`WINTRUST_ACTION_GENERIC_VERIFY_V2` = F750E6C3-…; 00AAC56B-… = generic cert verify). The table at `.rdata` `0x3250E0` is a list of 64-bit VAs to these strings (e.g., `0x14034F176` `F750E6C3-…`, `0x14034EF3E` `CertCheck`, `0x14034EE9A` `SoftpubCheckCert`, `0x14034EF76` `Certificate`, `0x14034EE68` `WintrustCertificateTrust`, `0x14034EEC0` `AuthRoot`, etc.). Native functions:
- **`0x17201C–0x1722B2`**: dispatch index (`dl`) 1..5 selects `FlightRoot` / `AuthRoot` / `TrustedAppRoot` / `WintrustCertificateTrust` / `Softpub…` strings via `lea r13,[rip+…]`, then hashed/obfuscated indirect calls. Looks like a name-based resolver / certificate-policy dispatcher for Wintrust-style verification.
- **`0x1AD15E–0x1AD941`**: references `DriverCleanupPolicy` (`0x34ECA8`), `DriverFinalPolicy` (`0x34ECD0`), `DriverInitializePolicy` (`0x34ECF4`), `WintrustCertificateTrust` (`0x34EE68`), `SoftpubLoadMessage` (`0x34EFB8`), `SoftpubAuthenticode` (`0x34EFDE`), `SoftpubCleanup` (`0x34EF02`), etc.; contains anti-tamper hash/mix and calls through computed globals. It reads a structure (`[rbx]` dword compared to `0xAF78A4D8` after an `imul`, checks `[rbx+0x10] == ebp`, checks `[rdi+0x114]` etc.) — policy/cert blob parsing.
- **`0xD10FD–0xD249C`**: uses `\EasyAntiCheat_EOS\` (`0x34F08E`), calls `0x2AC3C0` (a secure compare/hash helper), builds a registry path from `%s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\`, reads the system certificate store (`ROOT`, `AuthRoot`, `TrustedAppRoot`, `FlightRoot`) and its own `\EasyAntiCheat_EOS\` store. This is in-driver certificate verification, not a call to user-mode Wintrust.

### 6.4 TPM measured-boot / firmware

- ASCII **`Spec ID Event03`** at RVA `0x3339C0` inside the `.rdata` data band — the null-terminated TCG `TCG_EfiSpecIDEventStruct.Signature` used in TPM PC Client crypto-agile event logs. Only this signature survives; no `_SM_`/`_SM3_`, `RSD PTR`, `FACP`, `DSDT`, `SMBIOS`, `ACPI` strings appear in plaintext. Suggests firmware/TPM measurement-log inspection, with the consuming code virtualized/data-driven.
- ASCII fragments in the same band: `Spec ID Event03`, plus the masked `.text`/`PAGEKD` prologue-pattern records described in §5.3 (kernel code-integrity/hook detection signatures).

### 6.5 Other readable artifact strings

- `0x2AA2FC` wide `????`; `0x329800` wide `\??\UNC\\\.\\\?\`; `0x332160`/`0x3321E0` `\Dos`; `0x335464` `\??\` — native namespace/path parsing remnants (anti-symbolic-link / file-path handling).
- `.rdata` `0x34F9C8` `RSDS:` / `0x34F9D3` `ZLLD PDB.` / `0x34F9E0` `Core.pdb` / `0x34FA9A` `FltRegisterFilter` / `0x34FAAC` `FLTMGR.SYS`.
- `.text` at `0x28FCA0`/`0x291AD0`/`0x293880`/`0x29B020`/`0x2A5AE0` reference the Oodle format strings (`multiarray%s`, `newlz chunk type`, etc.) — normal Oodle decoder error paths.
- Runs like `0xFFFFFFFFDF…`, `0xFFFFFF…` relative-offset tables at `.rdata` `0x34EB00` (looked like 32-bit offsets) are exception/relocation-style tables, not strings.

No plaintext check names (`ProcessDebugPort`, `KdDebuggerEnabled`, `CPUID` brand strings, `vmware`, `VBox`, etc.) survive in the clear; those names would be inside virtualized code or the hashed API resolver. Hardware/VM detection strings that do survive (`hvix64.exe`, `hvax64.exe`, `securekernel.exe`, MBR/Part/CD/MAC formatters, `SystemCertificates`) are the strongest static leads to the driver's environmental collection and anti-VM/anti-tamper logic.

---

## 7. Static recoverability and emulation — what is feasible without running it

### 7.1 Feasibility matrix

| Area | Size / count | Static feasibility | Notes |
|---|---:|---|---|
| Headers, sections, reloc, version, cert | all | **Trivial** (done) | `pefile`, `rizin iI/iS/ii` match |
| Plain native `.text` functions | 1,530 functions / 1.40 MB (50% of `.text`) | **Directly disassemblable** with capstone/rizin/Ghidra/IDA | Pdata-guided analysis works; many functions call obfuscated helpers / computed pointers. Strings in §6 tie functions `0x17201C`, `0xA8E56`, `0xD10FD`, `0x1AD15E` to cert/disk/HWID logic. |
| Obfuscated `.text` functions | 644 hash-prologue sites; rest of `.text` without pdata | **Readable with effort** | Inline hash/indirect-call pattern; can be deobfuscated by pattern (hash of constant → computed global pointer → call). Not bytecode. |
| Oodle decompressor | Oodle names + code in `.text` tail | **Directly readable** | Normal SDK statically linked; no packed inputs found. Not the EAC protection. |
| VM entry stubs / seeds / dispatcher targets | 9,440 loose / 8,602 strict VMENTERs; unique seeds | **Enumerable statically** (done) | Can build a map of every virtualized function call site and its 64-bit seed. Does **not** reveal function semantics. |
| VM bytecode / handler semantics | inside 42.3 MB RX section; only 4,068 pdata funcs in first ~1.4 MB | **Hard** | VMP 3.x stack VM; handlers are heavily mutated (imul/xor/add/movabs chains), handler table/keys derived per VM, bytecode decoded incrementally with rolling keys. No plaintext bytecode or simple LZMA/zlib blob to extract. |
| Static devirtualization | 8,600+ entry sites | **Theoretically possible, not turn-key** | Approaches used in public work: NoVmp/VTIL lifting, handler symbolic execution / concolic recompilation (dragon-tales-style), or VMP 3.x handler-template lifting. Requires per-VM handler semantics and key material; at EAC scale (thousands of unique sites/seeds, 42 MB of handlers) this is weeks-to-months, not an `unpack.exe` step. Start with one small virtualized function (e.g., `0x45A76C` DriverEntry main) to validate any lifter. |
| Full-driver Unicorn emulation | — | **Not practical** | DriverEntry main is virtualized; init needs kernel objects, `FltRegisterFilter`, registry/file APIs, CPUID/MSR/RDTSC, TEB/PEB, loaded-module structures, and anti-debug checks. |
| Isolated stub emulation | — | **Works** (demonstrated) | See §7.2. |
| Embedded payloads / config / scripts | — | **None to extract** | No PE/ELF/archive/LZMA/zlib; no scripts; `.rsrc` version only. The `.rdata` data band is an analysis target but not decryptable with standard codecs. |

### 7.2 Unicorn experiment (entry stub only)

Script: map the PE at ImageBase `0x140000000` (all sections at their RVAs, headers at base), map a 2 MB stack at `0x7ff00000`, set `RSP=0x800ff000`, `RCX=0x11111111`, `RDX=0x22222222`, sentinel return at `[RSP]`, start at `0x14045A76C` (`DriverEntry`'s VMP entry) with hook counting instructions and logging pages, limit 2,000,000 instructions.

Result:
- **2,753 instructions executed** (0.02 s) across pages:
  `0x140450000` (VMP entry), `0x1403B8000` (context save helper), `0x141B90000` (`0x141B9D20F` dispatcher stub), `0x141240000`, `0x141250000`, `0x141340000`, `0x142C70000` (first VM handler pages).
- Final failure: `UNMAPPED read 8 bytes at 0xff78000000014`, `RIP=0x141347E98`, R12 rendered as `0x7ffffff`.
- Meaning: the per-function seed → dispatcher → first handlers chain runs deterministically for a couple thousand instructions. It then depends on real kernel state (stack/context/environment); with dummy registers it computes a garbage pointer. Emulating the whole driver would require a Windows kernel model, and even then the anti-emulation (CPUID/RDTSC/integrity) and thousands of virtualized functions make it a research project, not a static unpack. It does prove the entry stub/VMP sequencing can be instrumented offline if a single virtualized leaf is the target.

### 7.3 Static tooling that actually helps

- `rizin` on the PE gives headers/sections/imports and can disassemble native functions from pdata starts; however, linear-sweep/string xref analysis on the 42 MB unnamed section is mostly noise because VMP handlers use indirect flows and `.rdata` uses relocated 64-bit pointers + obfuscated references. Use pdata-bounded disassembly for `.text` and explicit VMENTER pattern scans for the VM section.
- Cross-reference the Wintrust string **pointer table** at `0x3250E0` and the Oodle string tables at `0x359020`; those are the only clean pointer tables that survive outside VMProtect.
- For cert logic, inspect native `0x17201C`, `0xD10FD`, `0x1AD15E`; for HWID logic `0xA8E56`; for Oodle `0x28E000–0x2AC000`. For everything DriverEntry calls (`0x45A76C`) the only static artifact is the seed and entry stub — the rest is VM bytecode.

---

## 8. What requires live dumping, and exact steps

### 8.1 Targets that only a live dump can give

1. **Resolved API pointer table.** Only `FLTMGR.SYS!FltRegisterFilter` is static; all ntoskrnl/FltMgr APIs called by EAC are resolved at runtime into globals or VMP context. Dump the image + `.data` after init and scan for pointers into ntoskrnl/fltmgr; map them with `lm`/`ln`.
2. **`FLT_REGISTRATION`** passed to `FltRegisterFilter`: `OperationRegistration` gives the minifilter callbacks (pre/post operation callbacks for IRP_MJ_CREATE, READ, WRITE, DEVICE_CONTROL, SET_INFORMATION, etc.) and any context registration. That callback table is the reachable in-kernel detection surface.
3. **Runtime decrypted/decoded `.rdata` band** (`base+0x30B000..0x34E400`) and any `.data`/pool config written at init. Dump before/after init and diff with disk. If EAC decodes the TPM/cert/pattern blob in place, the before/after diff will show it.
4. **VM context and pools.** `r12` context frames contain the virtual stack/registers and decrypted arguments when a VMENTER runs; dump kernel stack/pool around it when breaking on `FltRegisterFilter` or on native helper entry. Nonpaged pool allocations (resolved API tables, cert buffers, HWID buffers) are not in the image.
5. **Runtime behavior** (HWID/MBR/MAC lookups, registry certificate reads, driver-module enumeration, IOCTL contract). Strings point to the mechanisms; only tracing shows which run on a given machine.

### 8.2 Route A — live kernel debugger (WinDbg, test VM)

Use a disposable VM (no real EAC/game session; test only), enable kernel debugging, and capture while the transient driver is loaded.

```text
bcdedit /debug on
bcdedit /dbgsettings net hostip:192.168.56.1 port:50000 key:1.2.3.4
# boot VM with a serial/net pipe exposed; on host:
windbg -k net:port=50000,key=1.2.3.4
```

In WinDbg (admin, elevated, kernel):
```text
.symfix; .reload
sxe ld:EasyAntiCheat_EOS          ; break on driver image load
g
lm m EasyAntiCheat_EOS            ; note base (e.g. fffff800`12340000)
!dh <base> -f                     ; verify image matches SHA-256 above
bu <base>+2ac5f8                  ; DriverEntry (no public symbols needed)
g
r rcx, rdx                        ; DRIVER_OBJECT, RegistryPath
dq rdx L8                         ; UNICODE_STRING registry path
; set breakpoint on the only import (break at call target after load):
bu FLTMGR!FltRegisterFilter
g
; at hit: RCX=DriverObject, RDX=PFLT_REGISTRATION, R8=PFLT_FILTER*
? poi(@rdx+0x10)                  ; OperationRegistration pointer (x64 FLT_REGISTRATION)
dq @rdx L0x20                     ; dump registration (size/version/flags/ctx/op/unload/...)
; walk operation array: each entry: UCHAR MajorFunction; ... PreOperation @ +8; PostOperation @ +10;
; terminated by MajorFunction 0x80 (IRP_MJ_OPERATION_END)
dq poi(@rdx+0x10) L0x80
; after the call returns and init settles:
gu
!process 0 0
lm m EasyAntiCheat_EOS
.writemem C:\eac\dump\eac_img.bin <base> <base>+2e32000
```

Because the driver is transiently loaded by the game, an alternative breakpoint trigger is better: set `sxe ld:EasyAntiCheat_EOS` before launching the game (from a second admin console) and let the game/EAC load it naturally, or set the breakpoint on `FLTMGR!FltRegisterFilter` at boot and wait. Once broken at `FltRegisterFilter`, also save:
- `dq @rdx L0x20` and the operation array (callback RVAs are the best hook/detection targets),
- call stack `k` (shows the virtualized caller and any native trampoline),
- image base.

Also break at the native helpers identified statically just before/after the first filter registration:
```text
bu <base>+17201c      ; Wintrust-name resolver/dispatcher
bu <base>+a8e56       ; HWID formatting (MBR/Part/CD/MAC)
bu <base>+d10fd       ; cert store / \EasyAntiCheat_EOS\ path
bu <base>+1ad15e      ; cert policy blob parser
```
At each hit do `k L8`, dump the argument registers, then `g`. For string reads, hardware read breakpoints on the wide strings (e.g. `ba r1 <base>+34ebdc`, `0x34f08e`, `0x34ee68`) show which code paths touch them.

Caveats: enabling kernel debugging sets `KdDebuggerEnabled`/`SharedUserData` flags and can alter EAC anti-debug scoring; the driver may also unload quickly. Do not run a live game/online account in this VM; treat the driver as suspicious of the debugger. Capture quickly and offline.

### 8.3 Route B — crash dump (no debugger attached; bypasses KDP detection)

1. In the test VM enable Kernel memory dump: `System Properties → Advanced → Startup and Recovery → Settings → Write debugging information: Kernel memory dump`, pagefile on system drive.
2. Launch the game/EAC normally; confirm `EasyAntiCheat_EOS.sys` is loaded (e.g., Process Explorer driver list or `fltmc filters` / `driverquery`; it is transient).
3. While the game is running, crash the VM with Sysinternals `NotMyFault` (e.g. "High IRQL fault (Kernel-mode)") or an intentional keyboard-controller crash.
4. Reboot, open `C:\Windows\MEMORY.DMP` in WinDbg:
```text
.symfix; .reload
lm m EasyAntiCheat_EOS
!dh <base> -f
.writemem C:\eac\dump\eac_img.bin <base> <base>+2e32000
.writemem C:\eac\dump\eac_rdata.bin <base>+2ad000 (<base>+2ad000)+ab600
```
(If the image is paged out or `lm` doesn't list it because EAC unloaded before the crash, capture the crash while the game/EAC is alive; the full dump includes pool memory where VM contexts/allocations live. Scan the dump for the image base or unique bytes.)

### 8.4 Route C — VM snapshot / physical memory (least intrusive)

1. In a test VM (VMware/Hyper-V/VirtualBox), start the game/EAC so the driver is loaded and active.
2. Suspend the VM and copy the memory file (VMware `*.vmem`, Hyper-V saved-state `.bin`, or take a guest full-physical dump with `WinPmem`/DumpIt while running).
3. Offline, locate the driver by scanning for its PE entry bytes or the `Core.pdb` string; map kernel virtual addresses via `CR3`/page tables (Volatility/ReKall or a short WinDbg `kernel` dump analysis) or locate the driver image in physical memory if using a crash/full dump.
4. This avoids `sxe ld` timing but gives no callback/registry breakpoints; pair it with Route A/B to label the pointers.

### 8.5 Post-dump offline processing

```python
# sketch: parse the dumped image as a PE using the on-disk headers, then find resolved pointers
import pefile, struct, collections
disk = pefile.PE(r"C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys")
dump = open(r"C:\eac\dump\eac_img.bin","rb").read()   # written from <base>
# .data qwords that now look like kernel pointers (not 0x140xxxxxx) are resolved imports:
off = 0x359000 - 0x1000  # if dump starts at section raw 0 or at image base adjust offset
for i in range(0x359000-0x1000, len(dump)-8, 8):
    q = struct.unpack_from("<Q", dump, i)[0]
    if q and not (0x140000000 <= q < 0x140000000+0x2e32000):
        print(hex(0x140000000+i), hex(q))
```

In WinDbg, use `ln <q>` or export-list math to map each pointer to `nt!ExAllocatePool2` / `FLTMGR!FltGetFileNameInformation` etc. Build a table `global VA → API name → call sites referencing that global` (scan `.text` for RIP-relative references and VMP entry stubs that consume the global). Also dump the `.rdata` band before/after via two snapshots and diff.

**Does an IAT rebuild tool (Scylla) help?** Only partly: Scylla rebuilds a user-mode import table from resolved IAT thunks. This driver has one static import; the rest are hidden in globals/computed calls. A manual scan of the post-init image for kernel-code pointers plus `ln` is more useful than an IAT reconstructor for the VM-protected import resolver.

---

## 9. Exact addresses useful for follow-up

| RVA (VA with `0x140000000`) | What | Evidence |
|---|---|---|
| `0x2AC5F8` | DriverEntry | clean prologue, calls `0x2AC5C8` (cookie), `0xE36A2` |
| `0xE36A2` | `jmp 0x45A76C` | VMP entry for DriverEntry body |
| `0x45A76C` | VMENTER seed `0x2ACC4C67E271D30E`, dispatcher `0x1B9D20F` | loose + strict VMENTER patterns |
| `0x3B8000` / `0x3B812E` | Save/restore full context, `lea r12,[rsp+8]` | helper pair for all VM entries |
| `0x1B9D20F` | DriverEntry's first VM dispatcher stub | reads seed, computes handler target |
| `0x3B8000..0x4D53AB` | first ~1.4 MB has pdata functions (4,068) | rest of RX section unwind-less |
| `0x34EBCC` | `.ocx` / `.sys` / `.dll` / ntoskrnl, securekernel, hvix64, hvax64 paths | ASCII; consumer unknown (likely virtualized/table) |
| `0x17201C` | Wintrust name logic (`Softpub…`, `FlightRoot`, `AuthRoot`, `TrustedAppRoot`) | pdata func `0x17201C–0x1722B2` |
| `0xA8E56` | MBR / Part / CD / LUN / MAC / IPv4 formatting | refs at `0xA95B7`, `0xAA0D6`, `0xAA283`, `0xAA36A`, `0xAA6E7`, `0xAA741`, `0xA97E8`, `0xA9EFD` |
| `0xD10FD` | `\EasyAntiCheat_EOS\`, `%s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\` | ref at `0xD15A8` |
| `0x1AD15E` | cert policy names (`DriverCleanupPolicy`, `DriverFinalPolicy`, `DriverInitializePolicy`) | refs `0x1AD4DD`, `0x1AD5D6..0x1AD5FA` |
| `0x30D050..0x30D170` | masked `.text`/`PAGEKD` prologue-pattern records | 3 × 0x50-byte records + `PAGEKD` |
| `0x3250E0` | Wintrust string pointer table | 64-bit VAs to `0x34EE68..0x34F176` |
| `0x3339C0` | `Spec ID Event03` | TCG TPM event log signature inside `.rdata` band |
| `0x34F75C..0x34F9C8` + `0x359020` | Oodle codec names/tables | Oodle SDK strings and `.data` pointer table |
| `0x2AC000` | GuardCF dispatch thunk | `jmp qword ptr [rip+0xA39F2]` |

---

## 10. Bottom line

- On-disk protection is **VMProtect 3.x-family**: section names stripped, one 42.3 MB unnamed RX section hosting VMP entry/restore stubs, 9,440 unique VM entry sites (8,602 matched the strict 12-part shape), heavily mutated x64 handler mass, inline `.text` obfuscation (644 × `0xd6e8feb86659fd93` hashed indirect-call prologues), and only `FLTMGR.SYS!FltRegisterFilter` in the import table.
- **There is no packer layer to unpack and no embedded payload to carve**: no overlay, no embedded PE/ELF, no valid zlib/gzip/LZMA/archive data, no scripts, no extra resources; `.text` is already mapped native code and roughly half of it is directly analyzable. The only entropy-class blob is a 212–274 KB structured `.rdata` band (crypto/OIDs, pointer tables, masked kernel code patterns, TPM `Spec ID Event03`, Oodle codec tables), not a standard compressed file.
- **Static extraction is limited to the plain half of `.text`, strings, Oodle code, the VMENTER/seed map, and the `.rdata` tables.** Virtualized functions — including DriverEntry's actual main at `0x45A76C` — are VMP bytecode behind mutated handlers; no plaintext bytecode or key table is exposed. Unicorn can step the entry chain (2,753 instructions in the test) but dead-ends on kernel environment (invalid read `0xff78000000014` at `0x141347E98`).
- **Live dumping is required** for resolved API globals, `FLT_REGISTRATION`/callback table, decrypted runtime `.rdata`/config, and VM/pool state. Use a disposable test VM: either WinDbg kernel debug with `sxe ld:EasyAntiCheat_EOS`, break at `<base>+0x2AC5F8`, `FLTMGR!FltRegisterFilter`, and the native helpers listed in §9, then `.writemem <base> <base>+0x2E32000`; or (to avoid debugger-flag detection) trigger a kernel dump while the game/EAC is running and extract the image from `MEMORY.DMP`; or snapshot `.vmem` and reconstruct. Post-process by scanning post-init `.data`/globals for ntoskrnl/FLTMGR pointers and mapping with `lm`/`ln`, and diff the `.rdata` band against disk.

*Cross-reference: `16_eac_config_certs.md` (service/cert/state), `10_kernel_driver_audit.md` (loaded-module visibility, transient driver), `13_public_research.md` (EAC public research). No target files were modified; analysis scripts live under `C:\Users\space\AppData\Local\Temp\opencode\eac\`.*
