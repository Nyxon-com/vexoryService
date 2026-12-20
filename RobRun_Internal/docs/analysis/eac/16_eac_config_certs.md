# EAC Configuration, Certificates, Runtime & Local State

**Date:** 2026-12-16  
**Scope:** Read-only inspection of the installed Rob Run EAC/EOS files, certificates, registry, services, scheduled tasks, event logs, and bounded cache/log locations. No EAC/game files were modified and no services were started.

## 1. Summary

- **Title / executable:** `ROB RUN` / `ROB RUN.exe`
- **Product ID:** `7bac88ee604f45689f68596156b03a67`
- **Sandbox ID:** `6e439349f57d46d583e3ef43827245de`
- **Deployment ID:** `ad3b9ef1c6fb44d1b5339d9dbb2033e9`
- **Bootstrapper:** `start_protected_game.exe`, EOS Bootstrapper **1.9.4**, x86-64, signed by `EasyAntiCheat Oy` (leaf expired 2026-10-29, timestamped 2025-06-04, Authenticode valid).
- **Installed service:** `EasyAntiCheat_EOS.exe` **1.6.0** (Epic Games Inc. signed, valid), plus older `EasyAntiCheat_EOS.exe.bak` **1.5.9**; driver `EasyAntiCheat_EOS.sys` 48.1 MB, Epic Games Inc. signed, valid, loaded transiently and currently not present as a service key.
- **`base.bin`** is an EAC v5 **integrity hash catalogue** (`EAC\0`, version 5), 151,259 bytes, carrying a valid RSA-2048/SHA-256 PKCS#1 v1.5 signature under `base.cer`. Its catalogue body is encoded/compressed and has no readable paths, config, or strings.
- **`base.cer`** is the per-product catalogue/config signing certificate: subject `CN=7bac88ee604f45689f68596156b03a67`, issuer `CN=Anti-Cheat Integrity Intermediate CA1, OU=Online Services, O=Epic Games`, RSA-2048, valid **2025-10-21 08:01:32Z → 2085-10-21 08:01:32Z**.
- **`runtime.conf`** is 1,108 bytes, obfuscated with EAC's keyless chain codec. Decoded, it is `EAC\0` + a **256-byte RSA signature validating under `base.cer`** + 0x300 zero bytes + runtime config: version 1, max active client instances 1, crash reporter `crashpad_handler.exe`, no anti-tamper solution.
- **Local `Settings.json` has no module/check-disable toggle.** It only sets display/lifecycle options. Null-client/debug modes live in the bootstrapper: `EOS_USE_ANTICHEATCLIENTNULL` selects null-client mode and skips the live module; optional schema keys include `allow_null_client`, `hide_logo_animation`, and `environment` (GameDev CDN selection).

## 2. `Settings.json`

Path: `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\EasyAntiCheat\Settings.json`  
Size 380 B, SHA-256 `870a55249fa004ad02a743cb431f3088c361db44fa75773852ddfc9b894d1445`.

```json
{
    "title": "ROB RUN",
    "executable": "ROB RUN.exe",
    "productid": "7bac88ee604f45689f68596156b03a67",
    "sandboxid": "6e439349f57d46d583e3ef43827245de",
    "deploymentid": "ad3b9ef1c6fb44d1b5339d9dbb2033e9",
    "requested_splash": "EasyAntiCheat/SplashScreen.png",
    "wait_for_game_process_exit": "true",
    "hide_bootstrapper": "false",
    "hide_gui": "false"
}
```

| Key | Local value | Effect / evidence |
|---|---|---|
| `title` | `ROB RUN` | Logged as `ProcessTitle`. |
| `executable` | `ROB RUN.exe` | Target game process launched under EAC. |
| `productid` | `7bac88ee604f45689f68596156b03a67` | Scopes EAC/EOS product identity and cache directory. |
| `sandboxid` | `6e439349f57d46d583e3ef43827245de` | EOS sandbox identity. |
| `deploymentid` | `ad3b9ef1c6fb44d1b5339d9dbb2033e9` | Used in CDN path and EOS deployment identity. |
| `requested_splash` | `EasyAntiCheat/SplashScreen.png` | Relative splash image; file exists (392,856 B). |
| `wait_for_game_process_exit` | `"true"` | Bootstrapper waits and returns game exit code (observed). |
| `hide_bootstrapper` | `"false"` | Bootstrapper UI remains visible. |
| `hide_gui` | `"false"` | GUI not hidden. |

The local file has no `allow_null_client`, `environment`, `hide_logo_animation`, or module/check-disable keys.

## 3. Identifiers and Registry State

### 3.1 Service key

`HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS` exists; no other `EasyAntiCheat*` service key exists (including no persistent `EasyAntiCheat_EOSSys`).

| Value | Type | Data |
|---|---|---|
| `Type` | DWORD | `16` (`0x10`, WIN32 service) |
| `Start` | DWORD | `3` (DEMAND_START / Manual) |
| `ErrorControl` | DWORD | `1` (Normal) |
| `ImagePath` | ExpandString | `"C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe"` |
| `DisplayName` | String | `Easy Anti-Cheat (Epic Online Services)` |
| `WOW64` | DWORD | `332` (`0x14C`, x86 binary under WOW64) |
| `ObjectName` | String | `LocalSystem` |
| `Description` | String | `Provides security for online multiplayer games.` |

Subkey `Attestation`:

| Value | Type | Data | Interpretation |
|---|---|---|---|
| `QuoteKeyStatus` | DWORD | `2` | Provisioned / ready state (per public EAC service docs). |
| `QuoteKeyStatusCode` | DWORD | `0` | `TPM_RC_SUCCESS`. |

Current status: `sc query EasyAntiCheat_EOS` → **STOPPED**, exit code 0. The TPM AIK blob is not stored in this key; only state flags are present.

### 3.2 Error-report persistence

`HKLM\SOFTWARE\WOW6432Node\EasyAntiCheat_EOS` (32-bit view; no 64-bit `HKLM\SOFTWARE\EasyAntiCheat*` or HKCU equivalent):

| Value | Raw data | Decoded / notes |
|---|---|---|
| `ErrRpt_LastInitTime` | `134419161327526622` (QWORD) | FILETIME = **2026-12-16T17:35:32.752662Z** (matches last bootstrapper run). |
| `ErrRpt_LastInitInfo1` | `-8769181777920` (signed QWORD); unsigned `0xFFFFF80644090000` | Kernel VA-looking value. |
| `ErrRpt_LastInitInfo2` | `48439296` (`0x02E32000`) | Loaded image size/span candidate. |
| `ErrRpt_LastInitProductId` | `7bac88ee604f45689f68596156b03a67` | Product ID. |
| `ErrRpt_LastInitSandboxId` | `6e439349f57d46d583e3ef43827245de` | Sandbox ID. |
| `ErrRpt_LastInitDeploymentId` | `ad3b9ef1c6fb44d1b5339d9dbb2033e9` | Deployment ID. |
| `ErrRpt_LastInitBuildId` | `14523` (DWORD) | EAC build ID. |
| `ErrRpt_LastProductId` | `7bac88ee604f45689f68596156b03a67` | Product ID. |
| `ErrRpt_LastUnloadDuration` | `1371` (DWORD) | Last unload duration (~1.37 s if ms). |

No installer/uninstaller registry entries matched `EasyAntiCheat`.

## 4. Certificates and Signatures

### 4.1 `base.cer` — product catalogue/config signing certificate

Path: `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\EasyAntiCheat\Certificates\base.cer`  
Size 1,165 B; SHA-256 `fc536d89fed53ad696d17cfede2fb53010e74a5e74619634947b7ab2c1e05c8c`; SHA-1 `e739ee739a62cbfbbc855469170e7b9b733226a7`.

| Field | Value |
|---|---|
| Version | X.509 v3 |
| Subject | `CN=7bac88ee604f45689f68596156b03a67` (matches EAC Product ID) |
| Issuer | `CN=Anti-Cheat Integrity Intermediate CA1, OU=Online Services, O=Epic Games, L=Cary, S=North Carolina, C=US` |
| NotBefore | `2025-10-21T08:01:32Z` |
| NotAfter | `2085-10-21T08:01:32Z` (60 years) |
| Serial number | `0x1C72C2224CFC1B27` |
| Signature algorithm | `sha256WithRSAEncryption` (`1.2.840.113549.1.1.11`) |
| Public key | RSA 2048-bit, exponent `65537` (`0x10001`) |
| SPKI SHA-256 | `f97a58c04398920d1c3772f840ef094bab1887aa11a0570a4a2d81d317e5961e` |
| Subject Key Identifier | `4b7ac0ba7c3d9aef829303e7f1291afce8485491` |
| Key Usage (critical) | `digitalSignature`, `keyCertSign`, `cRLSign` |
| Basic Constraints (critical) | `CA=true`, `pathLenConstraint=1` |
| Other extensions | None (no Authority Key Identifier, EKU, or SAN) |

`base.cer` is **not** in Windows `LocalMachine`/`CurrentUser` Root, CA, or TrustedPublisher stores. EAC uses it as a file-based trust anchor under `EasyAntiCheat\Certificates`.

### 4.2 RSA signatures embedded in `base.bin` and `runtime.conf`

Both artifacts carry a 256-byte RSA block that verifies under `base.cer`'s public key after PKCS#1 v1.5 public operation (`s^e mod n`):

| Artifact | 256-byte signature offset | Recovered padded block / DigestInfo | SHA-256 digest inside DigestInfo |
|---|---|---|---|
| `base.bin` | raw file `0x008..0x107` | `00 01 FF...FF 00 30 31 30 0D 06 09 60 86 48 01 65 03 04 02 01 05 00 04 20 <digest>` | `653599a7b70aaf09770f41b4abfe6971c73f9748755e59943f59200b98e76ef3` |
| `runtime.conf` | decoded plaintext `0x004..0x103` | Same SHA-256 DigestInfo structure (`0001FF...FF00 3031300d...0420 <digest>`) | `4c321653012885f28799191605e1f1f87ba710c256d78a789e36af2450805a5a` |

The exact canonical byte range hashed for each signature was not equal to simple raw slices (payload-only / tail-only / magic+tail candidates tried). This indicates domain-separated or canonical serialization before signing, not lack of validity. The important structural result: the 256 bytes in decoded `runtime.conf` are an **RSA signature**, not a symmetric key blob.

### 4.3 Authenticode code-signing posture

| File | Size | SHA-256 | Version / TDS | Signer | Validity (UTC) / Timestamp | Status |
|---|---:|---|---|---|---|---|
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe` | 1,043,896 | `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` | 1.6.0; TDS 2026-11-23 06:08:22Z | `CN=Epic Games Inc., O=Epic Games Inc., L=Cary, S=North Carolina, C=US` (issuer DigiCert Trusted G4 Code Signing RSA4096 SHA384 2021 CA1) | 2026-02-02T00:00:00Z → 2029-02-01T23:59:59Z; timestamped 2026-08-05 | Valid |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys` | 48,115,352 | `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` | EAC EOS driver; modified 2026-12-16 18:35:32 local | Same Epic Games Inc. leaf | Same leaf; timestamped 2026-08-05 | Valid |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe.bak` | 1,041,336 | `0bbe6d48f45fc155f1c1d029df8de67f221b7329010164eda2dd06d7978340b9` | 1.5.9; TDS 2026-09-09 14:20:48Z | Same Epic Games Inc. leaf | Same leaf | Valid |
| `...\Rob Run\EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe` | 985,896 | `8b60d4e8962ee5b4b7130afabb029673e284367bc22a590293d14f089c9f46a0` | 1.5.9 installer | `CN=EasyAntiCheat Oy, O=EasyAntiCheat Oy, Helsinki, FI`, serial `2585063-4` (issuer GlobalSign GCC R45 EV CodeSigning CA 2020) | 2023-08-02T14:11:36Z → **2026-10-29T14:11:36Z**; timestamped 2025-06-04 | Valid (timestamped; leaf now expired) |
| `...\Rob Run\start_protected_game.exe` | 3,993,896 | `46d2552552ac95c436389a2c9f1aba6fda37ab998acf9b9ee026f3262dd70c53` | EAC EOS Bootstrapper 1.9.4 | Same `EasyAntiCheat Oy` leaf, serial `38C46F22CBB6D6A45FDD47D9`, thumbprint `32D373ED2CCFCC3C6C5BEE747BE93D53877AB1DC` | Same leaf; timestamped 2025-06-04 | Valid (timestamped) |
| `...\Rob Run\ROB RUN.exe` | 677,432 | — | Unity player 6000.3.29.9884414 | `CN=AP Kefir LTD, O=AP Kefir LTD, L=Limassol, CY` | — | Valid (not EAC-signed) |

Epic Games Inc. leaf details: serial `098C9339B51A60B6D52F36B70B5FAAA7`, SHA-1 thumbprint `3CD980E3BACD8FB6FB3F532AFF62753FB7DE47A8`, timestamp signer `DigiCert SHA256 RSA4096 Timestamp Responder 2026 1`.

Note: `.bak` (1.5.9, 1,041,336 B) is **not byte-identical** to the game's installer `EasyAntiCheat_EOS_Setup.exe` (1.5.9, 985,896 B), though both are signed by the same EasyAntiCheat Oy certificate.

## 5. `base.bin` Structure

Path: `...\EasyAntiCheat\Certificates\base.bin`  
Size 151,259 B; SHA-256 `c34d9e5f4794168e520ee91e4dd3267ed82f37263d1781fc321c45fcc51166c3`; SHA-1 `c1dddbcb649573236bd4de2e893fdac3cfffb8cc`; whole-file Shannon entropy **7.2608 bits/byte**; LastWriteTime 2026-12-11 21:52:41 local.

### 5.1 Observed layout

| Offset | Size | Bytes / value | Interpretation |
|---:|---:|---|---|
| `0x000` | 4 | `45 41 43 00` (`EAC\0`) | Magic. |
| `0x004` | 4 | `05 00 00 00` | Version **5** (u32 LE). |
| `0x008` | 256 | `2e 9c fd 75 ... 6c 4c ae` (starts `0x008`, ends `0x107`) | RSA-2048 PKCS#1 v1.5 SHA-256 signature; validates under `base.cer`. |
| `0x108` | 0x300 (768) | all zero | Zero padding. |
| `0x408` | 4 | `0x00000100` (256) | Header field; likely size/version/flags (unverified). |
| `0x40C` | 4 | `0x00000000` | Header field; likely flags/reserved. |
| `0x410` | 4 | `0x00024ABF` (150,207) | Exact size of trailing region `0x41C..EOF` (`151,259 - 0x41C`). |
| `0x414` | 4 | `0x00048260` (295,520) | Counts/size candidate (unverified; maybe uncompressed/index size). |
| `0x418` | 4 | `0x000001B2` (434) | Entry/file count candidate (unverified). |
| `0x41C` | 4 | `0x388C9D1F` | Checksum/hash/field (not CRC-32 of raw encoded body). |
| `0x420` | 4 | `0x004801A0` (4,719,008) | Uncompressed/decoded size candidate (unverified). |
| `0x424` | 150,199 | encoded bytes | Opaque, high-entropy catalogue body. |

The earlier apparent "204-byte prefix" at `0x3C..0x107` is simply the final 204 bytes of the 256-byte RSA signature.

### 5.2 Entropy, strings, embedded data

- 4-KiB entropy chunks: `0x000` **6.305** (header + zeros), `0x1000` **7.469**, then **7.17–7.29** through most of the body, final chunks **6.7–7.1**.
- No embedded PE (`MZ`), ELF, ZIP, gzip, bzip2, XZ, SQLite, JSON, XML, URL, or plaintext file path was found.
- No meaningful ASCII/UTF-16 strings: the only repeated apparent token is `6f 28 38 6d` (`"o(8m"`) at 216 offsets, an artifact of the encoded stream, not a path/config string.
- Product ID (ASCII or 16-byte binary), `base.cer` SHA-1/SHA-256, SPKI hashes, and Settings strings are not present in plaintext.
- Standard raw deflate, gzip, bzip2, XZ/LZMA, zstd, and LZ4-block decompression attempts over the body did not yield output.
- External vendor documentation identifies a file of this exact `EAC\0` v5 shape as EAC's **Anti-Cheat Integrity hash catalogue** readable/listed with Epic's `anticheat_integritytool.exe` (v3.0.1); paths and hashes are encoded and not plaintext. That matches the `en_us.cfg` strings (`Corrupt Easy Anti-Cheat Hash Catalogue`, `Easy Anti-Cheat Hash Catalogue not found`, `executable_not_hashed`).

## 6. `runtime.conf` Decoding & Semantics

Path: `...\EasyAntiCheat\Certificates\runtime.conf`  
Size **1,108 B** (`0x454`); raw SHA-256 `dd9ef1d28d2897f566cada707e7c230d1d1e2c788a0b65dcc6c804c40c479d91`; raw entropy **7.955 bits/byte**.

### 6.1 On-disk obfuscation

`runtime.conf` is wrapped in EAC's keyless tail-to-head byte-chain codec (same codec used for `.eac` wire/cache modules). Decode all 1,108 bytes in place:

```python
def deobfuscate(c: bytes) -> bytes:
    b = bytearray(c); n = len(b)
    v = (b[n - 1] - 3 * (n - 1)) & 0xFF; b[n - 1] = v
    for i in range(n - 2, 0, -1):
        v = (b[i] - v - 3 * i) & 0xFF; b[i] = v
    b[0] = (b[0] - b[1]) & 0xFF
    return bytes(b)
```

The on-disk file's dominant structure (`byte[i] == (3*i) mod 256` for 821/852 bytes after offset 0x100, with deviations only at signature boundaries) is a direct consequence of this codec over mostly-zero plaintext. No key is required.

### 6.2 Decoded layout

Decoded SHA-256: `7a2fbb52e11aabd5b1ad78fafe1d18fc8138f57895de510dda04c2804a2cd7c8`.

| Offset | Size | Value | Interpretation |
|---:|---:|---|---|
| `0x000` | 4 | `45 41 43 00` (`EAC\0`) | Magic. |
| `0x004` | 256 | `55 75 0d a6 ... bf 6c 4c ae` | RSA-2048 PKCS#1 v1.5 SHA-256 signature; validates under `base.cer`; signed digest `4c321653...805a5a`. |
| `0x104` | 0x300 (768) | all zero | Zero padding. |
| `0x404` | 4 | `0x00000100` (256) | Field (likely buffer size/flag; not directly identified). |
| `0x408` | 4 | `0x00000001` (1) | Runtime version / max-instances field; vendor schema reports both as 1. |
| `0x40C` | 4 | `0x00000001` (1) | Runtime version / max-instances field. |
| `0x410` | 68 | `crashpad_handler.exe\0` + zero padding | Crash reporter process name. |
| `0x454` | — | EOF | Total 1,108 bytes. |

No other nonzero bytes exist outside the signature and tail fields.

### 6.3 Semantics

Per the vendor integrity-tool schema (`runtime_configuration`: `max_active_game_instances`, `crash_reporter_name`, `anti_tamper_solution_name`), this decoded config means:

- **Config version:** 1
- **Maximum active client instances:** 1
- **Crash reporter name:** `crashpad_handler.exe`
- **Game binary anti-tamper solution:** None (no Arxan/Denuvo/Themida/StarForce/VMProtect/SteamDRM/AppSign/Theia/Generic configured)
- **Module/check toggles in `runtime.conf`:** None. It does not disable catalogue, module, or process checks.

External reverse-engineering of bootstrapper v1.9.4 (macOS arm64 build) reports the acceptance gate is only `file_size >= 1108`; content is decoded but not validated at that gate. The local Windows bootstrapper is also 1.9.4, but that size-only behavior was not dynamically tested here. `runtime.conf` is still cryptographically signed by the `base.cer` key.

## 7. Bootstrapper Settings, Environment Toggles, and Checks

Strings in local `start_protected_game.exe` (Bootstrapper 1.9.4) define these recognized `Settings.json` keys and environment controls:

### 7.1 Recognized `Settings.json` keys

| Key | In local file | Meaning |
|---|---|---|
| `title` | yes | Process/window title. |
| `executable` | yes | Target game executable. |
| `productid` | yes | EOS product identifier; must be valid EOS identifier. |
| `sandboxid` | yes | EOS sandbox identifier. |
| `deploymentid` | yes | Module CDN deployment identifier. |
| `requested_splash` | yes | Relative splash screen path (PNG size checked). |
| `wait_for_game_process_exit` | yes | Wait for game exit and return its exit code. |
| `hide_gui` | yes | Hide GUI. |
| `hide_bootstrapper` | yes | Hide bootstrapper window. |
| `environment` | no | Selects runtime environment; string `"Using GameDev environment."` and gamedev CDN URL exist. |
| `allow_null_client` | no | Optional key permitting null-client mode; paired with debug/null-client behavior. |
| `hide_logo_animation` | no | UI-only logo animation toggle. |

### 7.2 Environment variables / controls found in the bootstrapper

| Control | Evidence | Effect |
|---|---|---|
| `EOS_USE_ANTICHEATCLIENTNULL` | String at `0x35BA28`; log string: `Debug environment variable (%s) was present, launching with null client. To use the live module, remove the environment variable.` | Debug/null-client launch: skips the live EAC module. Only module-skipping control confirmed locally. |
| `EOS_ANTICHEAT_BOOTSTRAPPER_IMMEDIATE_EXIT_ON_ERROR` | String at `0x35C988` | Exit immediately on launch error instead of normal UI/error handling. |
| `EOS_ANTICHEAT_BOOTSTRAPPER_RUN_IN_HEADLESS_MODE` | String at `0x35C9C0` | Headless bootstrapper operation; UI/lifecycle control, not a detection toggle. |
| `allow_null_client` setting | Key at `0x35D850` | Schema option associated with null-client mode; absent locally. |
| Local CDN override | String `CDN path overridden by local config file.` at ~`0x35BE97` | Local config can override module CDN path. |

### 7.3 Module acquisition and verification flow

- Cache/module URL (observed in log):  
  `https://modules-cdn.eac-prod.on.epicgames.com/modules/7bac88ee604f45689f68596156b03a67/ad3b9ef1c6fb44d1b5339d9dbb2033e9/win64`
- Alternate template in binary: `https://modules-cdn.eac-gamedev.on.epicgames.com/modules/{{productid}}/{{deploymentid}}/{{system}}`
- HTTP headers: `User-Agent: EasyAntiCheat-Client/1.0`, `Accept: application/octet-stream`, `Accept-Encoding: identity`, `Cache-Control: max-age=0`, conditional `If-None-Match: <etag>`.
- Platform slugs in bootstrapper include `win64`, `winarm_x64_x64`, `winarm_x64_wow64`, `wow64`, `x64_wow64`, `win64_wow64`, and Linux/macOS variants.
- Module cache is written as `easyanticheat_x64.eac` plus `easyanticheat_x64.eac.metadata` (`sha1=...`, `etag="..."`).
- Log string `Anti-cheat service disabled on backend.` exists; local runs were not disabled.
- The local 1.9.4 bootstrapper does not contain the `Module signature verification failed but is being overridden by '%s'` string found in some newer bootstrapper builds.

## 8. Localized Security / Violation Strings (`en_us.cfg`)

File: `...\EasyAntiCheat\Localization\en_us.cfg` (9,264 B, 19 locale files present). Parsed sections: `launcher_error` (80 entries), `game_error` (17), `launcher` (14), `bugreport` (11), `setup_error` (7), `windows_fonts` (empty).

### 8.1 `game_error` — gameplay/security violations (all 17 local entries)

| Key | Localized string | EOS violation enum correspondence |
|---|---|---|
| `error_catalogue_not_found` | `Easy Anti-Cheat Hash Catalogue not found` | `IntegrityCatalogNotFound` (1) |
| `error_catalogue_corrupted` | `Corrupt Easy Anti-Cheat Hash Catalogue` | `IntegrityCatalogError` (2) |
| `error_certificate_revoked` | `EAC index certificate revoked` | `IntegrityCatalogCertificateRevoked` (3) |
| `executable_not_hashed` | `Could not locate game executable entry in the catalogue.` | `IntegrityCatalogMissingMainExecutable` (4) |
| `error_file_version` | `Unknown file version` | `GameFileMismatch` (5) |
| `error_file_not_found` | `Missing required file` | `RequiredGameFileNotFound` (6) |
| `error_file_forbidden` | `Unknown game file` | `UnknownGameFileForbidden` (7) |
| `error_system_version` | `Untrusted system file` | `SystemFileUntrusted` (8) |
| `error_module_forbidden` | `Forbidden module` | `ForbiddenModuleLoaded` (9) |
| `error_corrupted_memory` | `Corrupted memory` | `CorruptedMemory` (10) |
| `error_tool_forbidden` | `Forbidden tool` | `ForbiddenToolDetected` (11) |
| `error_violation` | `Internal anti-cheat error` | `InternalAntiCheatViolation` (12) |
| `error_corrupted_network` | `Corrupted packet flow` | `CorruptedNetworkMessageFlow` (13) |
| `error_virtual` | `Cannot run under Virtual Machine.` | `VirtualMachineNotAllowed` (14) |
| `error_system_configuration` | `Forbidden system configuration` | `ForbiddenSystemConfiguration` (15) |
| `error_missing_secure_core_feature` | `{0} is required to play.` | System requirement (not enum 1–15) |
| `error_missing_secure_core_feature_list` | `{0} are required to play.` | System requirement (not enum 1–15) |

### 8.2 Security-relevant `launcher_error` entries

| Key | String |
|---|---|
| `error_debugger` | `Debugger has been detected. Please unload it and try again` |
| `error_dotlocal` | `DotLocal DLL redirection detected.` |
| `error_driver_verifier_enabled` | `Easy Anti-Cheat cannot run with Driver Verifier enabled.` |
| `error_forbidden_tool` | `Please close {0} before starting the game` |
| `error_forbidden_driver` | `Please unload {0} before starting the game` |
| `error_kernel_debug` | `Easy Anti-Cheat cannot run if Kernel Debugging is enabled` |
| `error_kernel_dse` | `Easy Anti-Cheat cannot run if Driver Signature Enforcement has been disabled` |
| `error_kernel_modified` | `Forbidden Windows kernel modification detected` |
| `error_patched` | `Patched Windows boot loader detected` |
| `error_patched_boot_loader` | `Patched Windows boot loader detected. (Kernel Patch Protection disabled)` |
| `error_dtrace_enabled` | `Easy Anti-Cheat cannot run if Dynamic Tracing (DTrace) is enabled` |
| `error_safe_mode` | `Easy Anti-Cheat cannot run under Windows Safe Mode` |
| `error_uncpath_forbidden` | `Cannot run the game through a network share. (UNC path)` |
| `error_case_sensitive_game_path` | `The game is installed under a case-sensitive directory in path.` |
| `error_incompatible_driver_version` | `An incompatible Easy Anti-Cheat driver version is already running. Please exit other running games or reboot` |
| `error_incompatible_service` | `An incompatible Easy Anti-Cheat service is already running. Please exit other running games or reboot` |
| `error_module_load` | `Failed to load the anti-cheat module` |
| `error_module_not_found` | `No anti-cheat module has been found for this game and platform.` |
| `error_module_loading` | `Failed to load the anti-cheat module.` |
| `error_module_initialize` | `Module initialization failed with {0}` |
| `error_certificate_validation` | `Error validating EasyAntiCheat code signing certificate.` |
| `error_configuration` | `Could not validate the anti-cheat configuration.` |
| `error_game_security_violation` | `Game Security Violation {0}` |
| `error_unknown_process` | `Unrecognized game client. Cannot continue.` |
| `error_unknown_game` | `Unconfigured game. Cannot continue.` |
| `error_unrecognized_blacklisted_driver` | `N/A has been detected. Please unload it and try again.` |
| `error_unsupported_arm64` | `ARM64 CPU is not supported.` |
| `error_arm64_not_supported_for_game` | `ARM64 CPU is not currently supported for this game.` |
| `error_unsupported_hvci` | `VBS is enabled without TPM and secure boot. Please turn off VBS or enable TPM and secure boot.` |
| `error_unsupported_hyperv` | `Hyper-V is enabled without VBS, please turn off Hyper-V or enable VBS.` |
| `error_deleted_driver` | `The driver {0} is loaded but its file is missing. Please reboot your system to unload the driver.` |
| `error_unsigned_driver` | `The driver {0} is loaded without valid signature. Please reboot your system to unload the driver.` |
| `error_win10_required` | `Windows 10 or newer is required. Please upgrade your OS.` |
| `error_winupdate_required` | `Your Windows 10 is lacking important updates. Please use Windows Update to install May 2020 Update or newer.` |
| `error_active_hide_pid` | `Cannot run if hidepid is enabled.` |
| `error_bad_exe_format` | `64-bit OS required` |
| `error_bitset_32` / `error_bitset_64` | `Please use the 32-bit version of the game` / `Please use the 64-bit version of the game` |
| `error_application` | `Game client encountered an application error. Error code: {0}` |
| `error_launch_ex` | `Launch Error: {0}` |
| `error_configuration_validation` | Not defined in local 9,264 B `en_us.cfg`; the key string `launcher_error.error_configuration_validation` exists in the cached module, while local localization defines `error_configuration` instead. |

Local `game_error` lacks `error_service_unavailable`, `error_service_required`, `error_service_update_failed`, `error_untrusted_boot_signer`, and `error_win10_22h2_required` found in newer SDK-package localization files. `setup_error` strings: encrypted folder, not installed, registry denied, insufficient privileges, cannot create service, access to System32 denied.

## 9. Services, Scheduled Tasks, Events, Running State

### 9.1 Current state

- `EasyAntiCheat_EOS` service: **Stopped**, Manual, LocalSystem, x86 WOW64.
- No `EasyAntiCheat_EOSSys` service key, driver entry in `Win32_SystemDriver`, or loaded EAC minifilter at inspection time.
- No processes matching `EasyAntiCheat*`, `ROB RUN`, `start_protected_game`, or EOSSDK running.
- Scheduled tasks: **none** match `EasyAntiCheat`/`EAC`/`Easy Anti-Cheat` in task name, path, or action; no matching files in `C:\Windows\System32\Tasks` (depth 1).
- `.sys` file remains on disk at `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys` (modified today 18:35:32), while its transient kernel service was removed after unload.

### 9.2 Event Logs

- **Application log:** no EasyAntiCheat/EAC events (all available).
- **System log:** 9 matching events today, all `Microsoft-Windows-FilterManager` and `Service Control Manager`:

| Local time (UTC+1) | Log / ID | Event |
|---|---|---|
| 18:11:14 | System / SCM 7045 | Kernel service `EasyAntiCheat_EOSSys` installed; path `...\EasyAntiCheat_EOS.sys`; demand start. |
| 18:11:14 | System / FilterManager 6 | Filter `EasyAntiCheat_EOSSys` loaded/registered (version `10.0`, `2026-12-09T10:48:21Z`). |
| 18:12:07 | System / FilterManager 1 | Filter `EasyAntiCheat_EOSSys` unloaded. |
| 18:12:31 | System / SCM 7045 | `EasyAntiCheat_EOSSys` installed again. |
| 18:12:32 | System / FilterManager 6 | Filter loaded again. |
| 18:35:29 | System / FilterManager 1 | Filter unloaded. |
| 18:35:32 | System / SCM 7045 | `EasyAntiCheat_EOSSys` installed again. |
| 18:35:33 | System / FilterManager 6 | Filter loaded again. |
| 18:35:55 | System / FilterManager 1 | Filter unloaded. |

- No dedicated `EasyAntiCheat` event log/provider exists. (An `EA Javelin Anticheat` provider exists on the system but is unrelated EA anti-cheat, not EAC.)
- Correlating bootstrapper logs (UTC): last run 17:35:31–17:35:55Z; driver load 17:35:32–17:35:33Z; unload 17:35:55Z. Earlier runs: 16:30–17:12Z.

## 10. EAC Cache and Logs

Only `%APPDATA%\EasyAntiCheat` contains EAC runtime data. Bounded checks found no EAC cache/logs at `%LOCALAPPDATA%\EasyAntiCheat*`, `C:\ProgramData\EasyAntiCheat*`, `C:\ProgramData\Epic\EasyAntiCheat`, `C:\Windows\Temp`, or `%LOCALAPPDATA%\Temp` (depth ≤2; `C:\ProgramData\eaanticheat` belongs to EA Javelin, not EasyAntiCheat).

Directory: `C:\Users\space\AppData\Roaming\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\` (12 entries = 2 dirs + 10 files).

| File | Size | Notes |
|---|---:|---|
| `anticheatlauncher.log` | 3,132 B | Latest run; timestamps 17:35:31–17:35:55Z. |
| `anticheatlauncher-backup-2026.12.16-*.log` (7 files) | 3,073–3,132 B | Earlier runs 16:30–17:12Z. |
| `easyanticheat_x64.eac` | 37,092,280 B | Downloaded EAC module container. |
| `easyanticheat_x64.eac.metadata` | 88 B | `sha1=4a71f4403b18dbd72242089e353f4152c1878508`, `etag="f05ad9f6d8e606eb0837f4948dcb9497"`. |

### 10.1 Launcher log behavior (all 8 runs)

- Bootstrapper 1.9.4, architecture x86-64, loaded game `Settings.json`.
- User locale `it_IT`; localization `it_it` used at runtime.
- Modules CDN request to `.../modules/7bac88ee604f45689f68596156b03a67/ad3b9ef1c6fb44d1b5339d9dbb2033e9/win64`.
- First run HTTP **200** (downloaded module); subsequent runs HTTP **304**, `No update needed.`
- Launcher finished with code **301** (`Easy Anti-Cheat caricato in gioco` / loaded in-game), waited for game window, waited for process exit, terminated with **0**. No error entries.

### 10.2 Cached `.eac` module

- Raw SHA-1 `4a71f4403b18dbd72242089e353f4152c1878508` (matches metadata), SHA-256 `0f819b41d981cfcff064110163c27c3d5f3ed9f4116d54c87819ea72beafc086`, raw entropy ~8.0 bits/byte.
- Applying the same keyless chain codec to all 37,092,280 bytes yields a valid PE32+ x64 image (decoded SHA-256 `731e462978f757996702ebbdff0687501651674b437713ecf51e8e432045ed4b`, PE timestamp `2026-12-09T16:21:11Z`, image base `0x180000000`, entry RVA `0xBF165`, `.data` ~33.5 MiB high-entropy VMProtect-style payload, Authenticode certificate directory size `0x29B8`). This is the live downloaded module body, not a persistent check/config file.

## 11. Key File Hashes (Quick Reference)

| Path | Size | SHA-256 |
|---|---:|---|
| `...\Rob Run\EasyAntiCheat\Settings.json` | 380 | `870a55249fa004ad02a743cb431f3088c361db44fa75773852ddfc9b894d1445` |
| `...\Rob Run\EasyAntiCheat\Certificates\base.bin` | 151,259 | `c34d9e5f4794168e520ee91e4dd3267ed82f37263d1781fc321c45fcc51166c3` |
| `...\Rob Run\EasyAntiCheat\Certificates\base.cer` | 1,165 | `fc536d89fed53ad696d17cfede2fb53010e74a5e74619634947b7ab2c1e05c8c` |
| `...\Rob Run\EasyAntiCheat\Certificates\runtime.conf` | 1,108 | `dd9ef1d28d2897f566cada707e7c230d1d1e2c788a0b65dcc6c804c40c479d91` |
| `...\Rob Run\EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe` | 985,896 | `8b60d4e8962ee5b4b7130afabb029673e284367bc22a590293d14f089c9f46a0` |
| `...\Rob Run\start_protected_game.exe` | 3,993,896 | `46d2552552ac95c436389a2c9f1aba6fda37ab998acf9b9ee026f3262dd70c53` |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe` | 1,043,896 | `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe.bak` | 1,041,336 | `0bbe6d48f45fc155f1c1d029df8de67f221b7329010164eda2dd06d7978340b9` |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys` | 48,115,352 | `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` |
| `%APPDATA%\EasyAntiCheat\...\easyanticheat_x64.eac` | 37,092,280 | `0f819b41d981cfcff064110163c27c3d5f3ed9f4116d54c87819ea72beafc086` |

## 12. Cross-References and Limitations

External corroboration used for format semantics:

- `https://github.com/Leeksov/eac-reversing` — bootstrapper/runtime.conf container codec, decoded 1,108-byte layout, `size >= 1108` validation gate.
- `https://github.com/jhon2f/fortnite-ac-reversal` — `docs/62_protocol_recreation.md` Part 14 and `research/EOS_SDK_1_20_1_2_VENDOR_BASELINE.md` §11: `anticheat_integritytool` v3.0.1 catalogue/runtime.conf field schema and `base.bin` integrity hash catalogue identification.

Limitations:

- No dynamic instrumentation, no service start, no module execution, and no network requests were performed.
- `base.bin` body uses an opaque/encoded catalogue stream not decoded here; field meanings at `0x414`, `0x418`, and `0x420` are candidates, not tool-confirmed values.
- Exact canonical byte ranges hashed inside the RSA signatures of `base.bin` and `runtime.conf` were not recovered; signature validity under `base.cer` was confirmed structurally via PKCS#1 v1.5 DigestInfo recovery.
