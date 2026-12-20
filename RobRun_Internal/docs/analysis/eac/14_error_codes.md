# 14 — Error-code production: `E-0503` (SecurityViolation), `E-0506` (AntiCheatViolation), and the display-string builder

Analysis-only (no repo files modified other than this report). Static work: capstone 5.0.7 + PE mapping of the installed `GameAssembly.dll`; UnityPy for the localized string table and `BuiltInLocalization` asset. No game launch.

Companion reports written by sibling sessions cover the same binary area and agree with the findings below:
- `analysis\eac\01_securityviolation_updater.md` — `SecurityViolationCheckUpdater.Update` / `TryRead...` / ctor and the transport 403 path.
- `analysis\eac\02_securityviolation_xrefs.md` — full xref map, `SecurityViolationDetailsRules` tables, EOS callback path.

This file focuses on what the task asked: **the exact code that builds the `E-0503` display string, what `05` and `03` mean, the localized text actually shown, whether the error is local or server-driven, and `AntiCheatViolationError` / model flags.**

---

## 0. Build provenance and RVA drift (read first)

| Item | Value |
|---|---|
| Installed binary analysed | `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\GameAssembly.dll` |
| Size / PE TimeDateStamp | `148,324,352` bytes / `0x6B1BFD8F` (2026-12-11), ImageBase `0x180000000` |
| Metadata | `ROB RUN_Data\il2cpp_data\Metadata\global-metadata.dat`, sanity `0xFAB11BAF`, **version 39** |
| Steam app manifest | `appmanifest_4262460.acf`, `buildid 27322087`, `LastUpdated 1797022364` |
| Checked-in `dump\*.cs` | generated **2026-11-27 18:58**, i.e. an **older** build |
| Current-build dump used for names | `C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\dump.cs` + `stringliteral.json` + `script.json` (read-only artifacts already in the environment, generated 2026-12-16 from the installed DLL) |
| Code sections | `.text` RVA `0x1000..0x7AB800`; IL2CPP managed code in section `il2cpp` RVA `0x7AC800..` |

**The RVAs named in the ticket are from the 2026-11-27 dump and do not match the installed DLL.** Examples:

| Method | Old dump RVA (2026-11-27) | Installed-build RVA (2026-12-11, verified by capstone) |
|---|---:|---:|
| `Game.Start.StartGameErrorCodeUtils.GetCategory` | `0x908e00` | **`0x911ce0`** |
| `Game.Start.StartGameErrorCodeUtils.ToDisplayText` | `0x908e20` | **`0x911d00`** |
| `SecurityViolationError.get_Code` | `0x908da0` | **`0x911ae0`** |
| `AntiCheatViolationError.get_Code` | `0x9036c0` | **`0x90b540`** |
| `Game.Start.GameErrorHandler.ShowError` | `0x10af1d0` | **`0x10b3790`** |
| `Game.Start.GameErrorHandler.ShowAntiCheatViolation` | `0x10af090` | **`0x10b3670`** |
| `Game.Start.GameErrorHandler.LogError` | `0x10aec60` | **`0x10b3240`** |
| `Game.Start.GameErrorHandler.ShowExitScreen(StartGameError)` | `0x10af7d0` | **`0x10b3df0`** |
| `Game.Start.GameErrorHandler.ShowExitScreen(string,string)` | `0x10af6a0` | **`0x10b3cc0`** |
| `Game.Start.GameErrorHandler.BuildScreenText` | `0x10ae780` | **`0x10b2c10`** |
| `Game.Start.GameErrorHandler.BuildLocalizedText` | `0x10ae630` | **`0x10b2810`** |
| `Game.Start.GameErrorHandler.GetPreciseMessage` | `0x10aea10` | **`0x10b2d50`** |
| `Game.Start.GameErrorHandler.GetCategoryText` | `0x10ae9a0` | **`0x10b2ce0`** |
| `Game.Start.GameErrorHandler.BuildCopyText` | `0x10ae5c0` | **`0x10b27a0`** |
| `Game.Network.SecurityViolationCheckUpdater.Update` | `0x10df870` | **`0x10e5110`** |
| `Game.Network.SecurityViolationCheckUpdater..ctor` | `0x10df8f0` | **`0x10e51d0`** |
| `Game.Network.UserBanCheckUpdater.Update` | `0x10e3ed0` | **`0x10e9700`** |
| `StartGameProcessor.SendViolationType` | `0x10b4ab0` | **`0x10b9190`** |
| `StartGameProcessor.<Process>b__14_0` | `0x10b4cd0` | **`0x10b93b0`** |

Old-build `0x908e00` in the installed DLL is one byte into an unrelated ctor (`0x908dd0..0x908e54`); nothing named in the ticket sits at the ticket RVAs. All addresses below are **installed-build RVAs** (add `0x180000000` for VA), and every one was confirmed by disassembling the bytes at that RVA.

Build-to-build differences relevant here (old dump → installed dump):
- `StartGameErrorCode` gained explicit numeric values including a TPM block `510..532` (old dump printed no values and had no TPM members).
- `SecurityViolationError` gained a `string Details` field at `0x10` (old class was empty).
- `SecurityViolationCheckUpdater` gained `_eosAntiCheatModel` at `0x18` (handler moved to `0x20`) and the method `TryReadSecurityViolationDetailsFromDroppedRequests`.
- `EosAntiCheatModel` gained `public string SecurityViolationDetails; // 0x20`.
- `AntiCheatLocalization` gained `GameFileViolation` (`0x28`) and eight `Security*Recommendation` `UI.Text` fields (`0x38..0x70`).

---

## 1. What builds the `E-0503` display string

### 1.1 `StartGameErrorCodeUtils.ToDisplayText` — RVA `0x911D00`, VA `0x180911D00`

Function size `0x52` bytes (`0x911D00..0x911D51`). Full disassembly (capstone):

```asm
00911D00  push    rbx
00911D02  sub     rsp, 0x20
00911D06  cmp     byte ptr [rip + 0x7d682d6], 0      ; lazy metadata init guard
00911D0D  mov     ebx, ecx                           ; ebx = code (StartGameErrorCode)
00911D0F  jne     0x180911D24
00911D11  lea     rcx, [rip + 0x7904370]              ; metadata slot -> literal "E-{0:D4}"
00911D18  call    0x1806e1690                         ; il2cpp_codegen_initialize_runtime_metadata
00911D1D  mov     byte ptr [rip + 0x7d682bf], 1
00911D24  mov     rcx, qword ptr [rip + 0x7d941dd]    ; System.Int32 class slot (boxing)
00911D2B  lea     rdx, [rsp + 0x30]
00911D30  mov     dword ptr [rsp + 0x30], ebx        ; box (int)code
00911D34  call    0x1806e09a0                         ; il2cpp box helper
00911D39  mov     rcx, qword ptr [rip + 0x7904348]    ; [0x8216088] -> "E-{0:D4}"
00911D40  xor     r8d, r8d
00911D43  mov     rdx, rax
00911D46  call    0x184b964a0                         ; System.String.Format(string format, object arg0)
00911D4B  add     rsp, 0x20
00911D4F  pop     rbx
00911D50  ret
```

- Format literal: **`E-{0:D4}`**, metadata string-literal slot RVA **`0x8216088`** (`script.json` `ScriptString` address `136405128`; decoded literal index `6638`). It is the only `E-*` format literal in the binary.
- Format call: `System.String.Format(string, object)` at VA `0x184B964A0` (RVA `0x4B964A0`).
- No literal `"E-0503"` exists anywhere in `GameAssembly.dll` metadata, string literals, or the Unity localization tables. `E-0503` is always generated by this function from the numeric `StartGameErrorCode` passed to it.
- Formatting is `D4` (4 decimal digits, zero-padded) over the **whole** enum value: `503` → `"0503"` → `"E-0503"`. Examples: `501 → E-0501`, `502 → E-0502`, `503 → E-0503`, `506 → E-0506`, `510 → E-0510`, `904 → E-0904` (the project already observes `E-0904` for `UnhandledException = 904` in `src\entity_identity.cpp:124`).

### 1.2 `StartGameErrorCodeUtils.GetCategory` — RVA `0x911CE0`, VA `0x180911CE0`

```asm
00911CE0  mov     eax, 0x51eb851f
00911CE5  imul    ecx                 ; edx:eax = code * 0x51EB851F
00911CE7  sar     edx, 5
00911CEA  mov     eax, edx
00911CEC  shr     eax, 0x1f
00911CEF  add     eax, edx             ; eax = (int)code / 100
00911CF1  ret
```

That is compiler magic-number **signed division by 100**: `GetCategory(code) = code / 100`. It does not look at any table.

### 1.3 Enum values (installed build, `dump.cs` lines 1999224 / 1999239; metadata v39 now carries explicit constants)

`Game.Start.StartGameErrorCategory`:
`None=0, Content=1, Network=2, Version=3, Account=4, Security=5, Device=6, Unknown=9`.

`Game.Start.StartGameErrorCode` (selected; full security-relevant block shown):

| Member | Value | `ToDisplayText` | Category (`/100`) |
|---|---:|---|---:|
| `None` | 0 | `E-0000` | 0 |
| `AntiCheatInitializationFailed` | 501 | `E-0501` | 5 Security |
| `AntiCheatModuleNotLoaded` | 502 | `E-0502` | 5 Security |
| **`SecurityViolation`** | **503** | **`E-0503`** | **5 Security** |
| *(504, 505 unassigned)* | — | — | — |
| `AntiCheatViolation` | 506 | `E-0506` | 5 Security |
| *(507–509 unassigned)* | — | — | — |
| `TpmBootUnverified` | 510 | `E-0510` | 5 Security |
| `TpmBootSecureBootUnverified` | 511 | `E-0511` | 5 Security |
| `TpmBootValidationFailed` | 512 | `E-0512` | 5 Security |
| `TpmBootUntrustedCertificate` | 513 | `E-0513` | 5 Security |
| `TpmBootHashAuthority` | 514 | `E-0514` | 5 Security |
| `TpmCertificateUnverified` | 520 | `E-0520` | 5 Security |
| `TpmCertificateIdentityFailed` | 521 | `E-0521` | 5 Security |
| `TpmCertificateEkVerificationFailed` | 522 | `E-0522` | 5 Security |
| `TpmCertificateEkMissing` | 523 | `E-0523` | 5 Security |
| `TpmCertificateLoadFailed` | 524 | `E-0524` | 5 Security |
| `TpmDeviceUnverified` | 530 | `E-0530` | 5 Security |
| `TpmDeviceCommunicationFailed` | 531 | `E-0531` | 5 Security |
| `TpmDeviceChallengeFailed` | 532 | `E-0532` | 5 Security |
| `InputDeviceNotResolved` | 601 | `E-0601` | 6 Device |
| `Unknown` / `UnknownMultiple` / `Composite` / `UnhandledException` | 901 / 902 / 903 / 904 | `E-0901`..`E-0904` | 9 Unknown |

Other numeric ranges (from the same enum): Content `101,102,110,120..124`; Network `201,202`; Version `301..304`; Account `401..408`.

### 1.4 Meaning of the digits in `E-0503`

- The code is **not** two fields concatenated by a formatter. `ToDisplayText` formats the single integer `503` with `D4`, giving `0503`.
- The enum's numeric scheme is `category * 100 + index`: `503 = 5 * 100 + 3`.
  - **`05` = category `Security`** (`StartGameErrorCategory.Security = 5`; also exactly what `GetCategory(503)` returns: `503 / 100 = 5`).
  - **`03` = index 3 inside the 5xx security block** = `StartGameErrorCode.SecurityViolation` (third security code after `01` AntiCheatInitializationFailed and `02` AntiCheatModuleNotLoaded; `06` is AntiCheatViolation).
- So `E-0503` reads as `E-` + `Security (05)` + `SecurityViolation (03)`, produced by formatting the enum integer `503` as `D4`.

### 1.5 `get_Code` overrides (who returns 503 vs other numbers)

`StartGameError` is an abstract record base; each nested error record overrides `get_Code()` to a constant (or a small computation). Disassembled from the installed DLL:

| Class (`StartGameError.*`) | `get_Code` RVA | Value returned | Display |
|---|---:|---:|---|
| `SecurityViolationError` | `0x911AE0` | `0x1F7` (503) **unless `Details != null` and matches a TPM rule → 510..532** | `E-0503` (or `E-05xx` TPM) |
| `AntiCheatViolationError` | `0x90B540` | `0x1FA` (506) | `E-0506` |
| `AntiCheatGameFileViolationError` | `0x90B540` (ICF-folded same body) | `0x1FA` (506) | `E-0506` |
| `EosAntiCheatInitializationError` | `0x90D920` | `0x1F5` (501) | `E-0501` |
| `EosAntiCheatModuleNotLoadedError` | `0x90DE10` | `0x1F6` (502) | `E-0502` |
| `ConnectionLostError` | `0x90CDF0` | `0xC9` (201) | `E-0201` |
| `UnhandledException` | `0x913530` | `0x388` (904) | `E-0904` |
| `EosAuthorizationError` | `0x90E290` | `0x193` (403) | `E-0403` |
| `EosPlatformInitializationError` | `0x90E4C0` | `0x194` (404) | `E-0404` |
| `SteamInitializationError` | `0x912F20` | `0x195` (405) | `E-0405` |
| `SteamAuthTicketInvalidError` / `FailedError` / `TimeoutError` | `0x912AA0` / `0x912590` / `0x912CD0` | 406 / 407 / 408 | `E-0406`..`E-0408` |
| `BanError`, `HardwareWarningQuitError`, `MaintenanceServerStartGameError` | `0x7E68F0` | `0` (None) | `E-0000` (not shown via E-code format) |
| `NotResolvedInputDevice` | `0x910B90` | `0x259` (601) | `E-0601` |
| `BuildNumberStartGameError` / `VersionNotFoundConfigError` / `HashFailedReferencesError` / `DecodeFailedReferencesError` | `0x90C410` / `0x913CB0` / `0x90F6D0` / `0x90D6F0` | 302 / 301 / 303 / 304 | `E-0301`..`E-0304` |
| `LoadingFailedConfigError` / `DecodeFailedConfigError` / `LoadingFailedReferencesError` / `LoadingFailedContentError` / `AddressableDownloadingFailedContentError` / `CheckForCatalogUpdatesFailedError` / `UpdateCatalogsFailedError` / `ResourceManagerError` | `0x90FDF0` / `0x90D270` / `0x910270` / `0x910020` / `0x90B050` / `0x90C660` / `0x913780` / `0x910E60` | 101 / 102 / 110 / 120 / 121 / 122 / 123 / 124 | `E-0101`..`E-0124` |
| `Error` / `HttpErrors` / `Errors` (fallback records) | `0x90E940` / `0x90EDE0` | 901 / 902 | `E-0901` / `E-0902` |
| `GameTokenError` / `LoginRequestError` | `0x90F030` / `0x9106F0` | 402 / `0x191`=401 (or `0xCA`=202 `LoginUnavailable` if a field matches a specific type) | `E-0402` / `E-0401` (or `E-0202`) |

`SecurityViolationError.get_Code` (`0x911AE0`) in detail:
- If `[this+0x10]` (`Details`) is `null` → immediately `mov eax, 0x1F7; ret` (`503`).
- Otherwise it iterates the static tables of `Game.Start.SecurityViolationDetailsRules` (inlined copy of `GetCode`, original at RVA `0x910EC0`): first `_tpmDetails` (`(string Prefix, StartGameErrorCode Code)[]`) with `String.StartsWith(details, prefix, StringComparison.Ordinal)` (`call 0x184B9BFA0`, `r8d=4`), then `_tpmRegexDetails` (`(Regex, StartGameErrorCode)[]`) with `Regex.IsMatch(details)` (`0x1856A46E0`); first match returns that tuple's code; no match → `503`.

Note: `E-0504` does **not exist** in the installed enum. `504` and `505` are unassigned, and `AntiCheatViolationError` returns `506` → **`E-0506`**, not `E-0504`. (Whether the older 2026-11-27 build used `504` for `AntiCheatViolationError` cannot be confirmed: the old dump omits enum values and the old binary is gone. The ticket's `E-0504?` guess does not apply to the installed build.)

---

## 2. Where `SecurityViolationError` / `E-0503` is raised — server-driven disconnect, local polling check

### 2.1 The only producer: `SecurityViolationCheckUpdater.Update` — RVA `0x10E5110`, VA `0x1810E5110`

Class `Game.Network.SecurityViolationCheckUpdater : IUpdater` (installed dump, line 1710980):

| Field | Offset | Type |
|---|---:|---|
| `_battleConnectionInfo` | `0x10` | `GameStates.RoomConnectionInfo` |
| `_eosAntiCheatModel` | `0x18` | `Game.Global.EpicOnlineServices.EosAntiCheatModel` |
| `_gameErrorHandler` | `0x20` | `Game.Start.GameErrorHandler` |

Constructor `.ctor(GameModel model, GameErrorHandler gameErrorHandler)` at RVA `0x10E51D0`, VA `0x1810E51D0` wires:
- `_battleConnectionInfo = model.ConnectionState[0x58].BattleConnectionInfo[0x30]`
- `_eosAntiCheatModel = model.GlobalModel[0x30].EosGlobalModel[0x3A0].AntiCheatModel[0x28]`
- `_gameErrorHandler = arg2`

`Update()` (RVA `0x10E5110`, VA `0x1810E5110`, `0xBA` bytes) — literal flow:

```asm
010E5110  push    rbx / sub rsp,0x20
010E5116..  lazy init of SecurityViolationError TypeInfo slot (0x81b62e0)
010E5135  mov     rax, [rbx+0x10]              ; _battleConnectionInfo
010E5148  cmp     dword ptr [rax+0x64], 0x193  ; RoomConnectionInfo.LastDisconnectReason == 403
010E514F  jne     0x1810E51B4                  ; not 403 -> return (do nothing)
010E5151  mov     rcx, [rbx+0x18]              ; _eosAntiCheatModel
010E515A  mov     rcx, [rcx+0x20]              ; EosAntiCheatModel.SecurityViolationDetails
010E515E  call    String.IsNullOrEmpty(rcx)    ; 0x184B97D80
010E5167  je      0x1810E5173                  ; if empty -> still skip TryRead? (jne path)
010E5169  call    TryReadSecurityViolationDetailsFromDroppedRequests(this)  ; 0x10E4ED0
010E5173  mov     rax, [rbx+0x18]              ; _eosAntiCheatModel
010E517C  mov     rdi, [rbx+0x20]              ; _gameErrorHandler
010E5180  mov     rcx, [SecurityViolationError_TypeInfo slot]  ; 0x81B62E0
010E5187  mov     rbx, [rax+0x20]              ; Details = SecurityViolationDetails
010E518B  call    il2cpp_codegen_object_new    ; 0x1806E18F0
010E5190  mov     rdx, rbx                     ; ctor arg = Details
010E5196  mov     rcx, rax
010E519C  call    0x18090B020                  ; shared record .ctor(string) -> sets [obj+0x10]=Details
010E51A6  mov     rdx, rsi                     ; result = new SecurityViolationError(Details)
010E51AC  mov     rcx, rdi                     ; this = _gameErrorHandler
010E51AF  call    0x1810B3790                  ; GameErrorHandler.ShowError(result)
010E51B4  ... ret
```

Key facts:
- **The trigger is `RoomConnectionInfo.LastDisconnectReason == 403`** (`0x193`). `Models.Utils.DisconnectReasons` (installed dump, TypeDefIndex 5) defines `SecurityViolation = 403` (alongside `Replaced=301`, `BattlePlayerLeft=400`, `BattleReplicationNoAckBufferLimit=401`, `Banned=402`).
- It is not a client-computed integrity verdict. `SecurityViolationCheckUpdater.Update` does no hashing, no EOS calls, no scanning; it only reads the replicated connection state and (if empty) a dropped-packet buffer.
- `RoomConnectionInfo` offsets read here: `LastDisconnectReason` at **`0x64`**, plus `DroppedRequestsBySecurityViolationDisconnect` (`List<byte[]>`) at **`0x68`** used by `TryRead...`.
- RIP-relative / direct-xref scan over the whole `il2cpp` code section found **exactly one external constructor site for `SecurityViolationError`**: `0x10E5180` inside this `Update` (the other references to TypeInfo slot `0x81B62E0` are the record's own `Equals`/`<Clone>$`, `ShowError`'s two type checks, `GetPreciseMessage`'s two type checks, and this method's init + creator).

### 2.2 Where `LastDisconnectReason = 403` comes from: `RoomConnection.ProcessPackets` — RVA `0x4E17200`

`Network.Connection.RoomConnection.ProcessPackets` (RVA `0x4E17200`, VA `0x184E17200`) handles `DisconnectedNetworkPeerPacket` (`Framework.Network.Client.NetworkPeer.NetworkPeerPacket.DisconnectedNetworkPeerPacket`):

- `packet.Reason` is read from `[packet+0x18]` (used e.g. at `0x4E1748B`/`0x4E17492` for the log enrichment `"Reason"`), then stored into the `RoomConnectionInfo`: `mov dword ptr [rcx+0x64], eax` at `0x4E17604` → `LastDisconnectReason = Reason`.
- Immediately after, `cmp dword ptr [rdi+0x18], 0x193; jne ...` at `0x4E17676`; if `Reason == 403` it calls `RoomConnection.SaveDroppedRequestsBySecurityViolation()` (`RVA 0x4E17A60`, call at `0x4E17684`).
- `SaveDroppedRequestsBySecurityViolation` (`0x4E17A60`) enumerates the local `Queue<(byte[] bytes, long ts)> _receivedRequests` (`[this+0x30]`), calls `List<byte[]>.Add` on `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` (`[this+0x18]` → `RoomConnectionInfo`, offset `+0x68`), and clears the queue.

So **403 is delivered to the client as the peer disconnect reason over the room connection** (the room/server side closing or kicking the room connection with code 403 `SecurityViolation`), and `RoomConnectionInfo` is the local model on which `SecurityViolationCheckUpdater.Update` polls. The ticket's question "raised from a local flag or received from server" answers as: *the code path is a local polling updater, but the only state it tests (`LastDisconnectReason == 403`) is a server/transport-supplied disconnect reason; the client-side EOS integrity callback does not construct `SecurityViolationError` and does not produce E-0503.*

### 2.3 `TryReadSecurityViolationDetailsFromDroppedRequests` — RVA `0x10E4ED0`, VA `0x1810E4ED0` (new in installed build)

Called by `Update` only when `_eosAntiCheatModel.SecurityViolationDetails` is null/empty: `call String.IsNullOrEmpty` at `0x10E5160`, then `test al, al; je 0x1810E5173` at `0x10E5165/0x10E5167` skips the call when the field is non-empty, and only the empty case reaches `call TryRead...` at `0x10E516E`.

```asm
010E4F6F  mov     rax, [rsi+0x10]              ; _battleConnectionInfo
010E4F7C  mov     rdx, [rax+0x68]              ; DroppedRequestsBySecurityViolationDisconnect (List<byte[]>)
...
010E4F89  call    List<byte[]>.GetEnumerator()
010E4FDF  call    List<Enumerator>.MoveNext()
010E5000  call    ReadOnlyMemory<byte>.op_Implicit(byte[])
010E5005..0x10E502A  new BinaryReadStream(ReadOnlyMemory<byte>)   ; Framework.Core.BinaryStream
010E503D  call    0x1844AC6E0  ; BattleNetworkPacketExtensions.TryReadBattleNetworkPacketType(stream, out type)
010E5042  test    al, al / je    next
010E5046  cmp     byte ptr [rsp+0xb0], 9       ; BattleNetworkPacketType.SecurityViolation == 9
010E504E  jne     next
010E5059  mov     ecx, 0xD
010E505E  mov     dword ptr [rsp+0x20], 0x100  ; 256 = EOSSecurityViolationDetailsLength
010E5066  lea     r9, [rsp+0xc0]               ; out string
010E506E  mov     r8, rdi                      ; stream
010E5071  mov     rdx, [IBinaryReadStream_TypeInfo]
010E5078  call    0x180007AE0                  ; generic stream string reader (max 256)
010E507D  test    al, al / je    next
010E5085  mov     rcx, [rsi+0x18]              ; _eosAntiCheatModel
010E5089  mov     rdx, [rsp+0xc0]              ; decoded details string
010E5096  mov     qword ptr [rcx+0x20], rdx    ; EosAntiCheatModel.SecurityViolationDetails = details
```

- Iterates saved dropped requests; looks for a `BattleNetworkPacketType` byte of **`9` = `SecurityViolation`** (`Models.Replication.NetworkPacketHeader.BattleNetworkPacketType`: Init 0, UpdateDiff 1, UpdateWhole 2, Notification 3, DebugShots 4, PhysicsDebug 5, DelayedResponse 6, AntiCheat 7, WaitForReady 8, **SecurityViolation 9**).
- Reads a string of max `0x100` = **256** characters/bytes (`EOSSecurityViolationDetailsLength = 256` in the constants class) and stores it into **`EosAntiCheatModel.SecurityViolationDetails`** (`+0x20`).
- This is the only writer of `SecurityViolationDetails` found in the installed build's dump/disassembly. Constructor `EosAntiCheatModel..ctor` (RVA `0x35B6E50`) allocates `ServerToClientMessages` (`Queue<byte[]>`, `0x10`) and leaves `BeginSessionRequest` (`0x18`), `SessionActive` (`0x19`) and `SecurityViolationDetails` (`0x20`) zero/null.

### 2.4 `EosAntiCheatModel` / `EosGlobalModel` layout (installed dump)

```
class Game.Global.EpicOnlineServices.EosAntiCheatModel          // TypeDefIndex 10815
  Queue<byte[]> ServerToClientMessages;    // 0x10
  bool          BeginSessionRequest;       // 0x18
  bool          SessionActive;             // 0x19
  string        SecurityViolationDetails;  // 0x20   (new)

class Game.Global.EpicOnlineServices.EosGlobalModel              // TypeDefIndex 10816
  readonly bool  HasAntiCheat;              // 0x10
  readonly bool  HasVoiceChat;              // 0x11
  bool           <IsServerServiceUnavailable>k__BackingField; // 0x12
  AntiCheatCommonClientSystemConfig <SystemConfig>k__BackingField; // 0x14
  readonly EosUserToken UserToken;          // 0x18
  readonly EosPlatformInterfaces PlatformInterfaces; // 0x20
  readonly EosAntiCheatModel AntiCheatModel; // 0x28

// resolution path used by SecurityViolationCheckUpdater ctor:
GameModel.GlobalModel (0x30) -> GlobalModel.<EosGlobalModel>k__BackingField (0x3A0)
  -> EosGlobalModel.AntiCheatModel (0x28) -> EosAntiCheatModel.SecurityViolationDetails (0x20)
GameModel.ConnectionState (0x58) -> ConnectionState.BattleConnectionInfo (0x30)
  -> RoomConnectionInfo.LastDisconnectReason (0x64) / DroppedRequestsBySecurityViolationDisconnect (0x68)
```

---

## 3. `GameErrorHandler` — how the error becomes the on-screen text and code line

All RVAs installed-build. `Game.Start.GameErrorHandler` fields: `_logoScreenView 0x10`, `_errorScreenView 0x18`, `_banScreenView 0x20`, `_builtInLocalization 0x28`, `_banReasonViewDescriptions 0x30`, `_builtInModel 0x38`.

| Method | RVA | VA |
|---|---:|---:|
| `.ctor(BuiltInModel, ViewContainer)` | `0x10B3EC0` | `0x1810B3EC0` |
| `ShowError(StartGameError result)` | `0x10B3790` | `0x1810B3790` |
| `LogError(StartGameError result)` | `0x10B3240` | `0x1810B3240` |
| `ShowAntiCheatViolation(StartGameError result, Text.ReadOnly<string> violationTemplate, string localizedReason)` | `0x10B3670` | `0x1810B3670` |
| `ShowExitScreen(StartGameError result)` | `0x10B3DF0` | `0x1810B3DF0` |
| `ShowExitScreen(string error, string copyText)` | `0x10B3CC0` | `0x1810B3CC0` |
| `BuildScreenText(StartGameError result)` | `0x10B2C10` | `0x1810B2C10` |
| `BuildLocalizedText(StartGameError result)` | `0x10B2810` | `0x1810B2810` |
| `GetPreciseMessage(StartGameError result)` | `0x10B2D50` | `0x1810B2D50` |
| `GetRecommendationMessage(StartGameErrorCode code)` | `0x10B30B0` | `0x1810B30B0` |
| `GetCategoryText(StartGameErrorCategory category)` | `0x10B2CE0` | `0x1810B2CE0` |
| `BuildCopyText(StartGameError result)` | `0x10B27A0` | `0x1810B27A0` |
| `<ShowExitScreen>b__11_0()` | `0x10B3E90` | `0x1810B3E90` |

### 3.1 `ShowError` dispatch (RVA `0x10B3790`)

`ShowError` hides the logo screen and then compares `result`'s `Il2CppClass` against encoded type slots (inlined `isinst`-style checks):

| Type check (order) | Branch target / action |
|---|---|
| `MaintenanceServerStartGameError` (`0x10B3877`) | sets `_builtInModel` flags (`[0x58]+0x10 = 1`, `[0x50]+0x20 = 8`), returns |
| `BanError` (`0x10B38E6`) | `BanScreenView.Show(errorText, gameRulesUrl, exitAction, endGameModel)` (`0x10C62D0`), returns |
| **`SecurityViolationError`** (`0x10B3A91`) | `cmp qword ptr [rsi+0x10], r14` (`Details == null`, `r14=0`): **if `Details != null` → `0x10B3C9E` = `LogError(result)` then `ShowExitScreen(result)`**; **if `Details == null` → `0x10B3AB9..0x10B3B0A`: `r8 = AntiCheatLocalization.Violation` (`ReadOnly<string>`, offset 0x20), `r9 = AntiCheatLocalization.SecurityViolationReason.GetLocalizedString()` (UI.Text, offset 0x30), `call ShowAntiCheatViolation(result, Violation, localizedReason)`** |
| `AntiCheatViolationError` (`0x10B3B22`) | `LogError(result)`; `r9 = result.ViolationMessage` (`+0x10`), `r8 = AntiCheatLocalization.Violation` (`+0x20`), `jmp ShowAntiCheatViolation` |
| `AntiCheatGameFileViolationError` (`0x10B3B81`) | `LogError(result)`; `r9 = result.ViolationMessage` (`+0x10`), `r8 = AntiCheatLocalization.GameFileViolation` (`+0x28`), `jmp ShowAntiCheatViolation` |
| `ConnectionLostError` (`0x10B3BE3`) | `LogError(result)` then `ShowExitScreen(result)` (if class matches) |
| `HardwareWarningQuitError` (`0x10B3C0F`) | sets `_builtInModel` flags (`[0x10]+0x10=1`, `[0x10]+0x11=1`), returns |
| `UnhandledException` (`0x10B3C68`) | `LogError(result)` then `ShowExitScreen(result)` (if class matches) |
| default (`0x10B3C90`) | `LogError(result)` + `ShowExitScreen(result)` |

All 7 callers of `ShowError` in the installed binary (direct `call` xref scan): `Game.Game.FailStart` (`0x10971F0`, call `0x1097205`), `GameExceptionHandlersBinder.HandleExceptions` (`0x10B40D0` → `0x10B417E`), `GameExceptionHandlersBinder.ResourceManagerExceptionHandler` (`0x10B41A0` → `0x10B452D`), `StartGameProcessor.<Process>b__14_0` (`0x10B93B0` → `0x10B949C`), `ConnectionLostUpdater.Update` (`0x10DC380` → `0x10DC49E`), `SecurityViolationCheckUpdater.Update` (`0x10E5110` → `0x10E51AF`), `UserBanCheckUpdater.Update` (`0x10E9700` → `0x10E998A`).

### 3.2 `ShowAntiCheatViolation` — RVA `0x10B3670`: where `E-0503` gets assembled

```asm
010B3670  ... prologue; rsi = r9 (localizedReason), rdi = rdx (result), rbp = rcx (this)
010B36C6  lea     rcx, [rsp+0x40]
010B36D2  call    0x1827AAA10                 ; clone violationTemplate (UI.Text.ReadOnly<string>)
010B36E3  mov     r8,  [Method$UI.Text<string>.Set() info]
010B36EA  mov     rdx, rsi                     ; arg = localizedReason
010B36F0  call    0x182B19BD0                 ; UI.Text<string>.Set(localizedReason)
010B36F5  mov     rdx, [Method$UI.Text<string>.GetLocalizedString() info]
010B36FC  mov     rcx, rbx                     ; cloned+arg'd Text<string>
010B36FF  call    0x182B17800                 ; UI.Text<string>.GetLocalizedString()
010B370B  mov     rbx, rax                     ; => ERROR TEXT (localized template with {0} filled)

010B3710  lazy init of literal '{0}\n{1}' (item in same literal pool)
010B3723  test    rdi, rdi / je throw nullref
010B372E  mov     rax, [rdx+0x198]             ; virtual result.get_Code()
010B373C  call    rax                          ; eax = code (503 for SecurityViolationError)
010B3741  mov     ecx, eax
010B3743  call    0x180911D00                  ; StartGameErrorCodeUtils.ToDisplayText(code) => "E-0503"
010B3748  mov     rcx, [rip+0x716DBF9]         ; literal "{0}\n{1}"
010B374F  xor     r9d, r9d
010B3752  mov     r8,  rdi                     ; arg1 = result (ToString)
010B3755  mov     rdx, rax                     ; arg0 = "E-0503"
010B3758  call    0x184B96750                  ; System.String.Format("{0}\n{1}", "E-0503", result)
010B3769  call    0x1810B3CC0                  ; ShowExitScreen(error: rbx, copyText: rax)
```

`ShowExitScreen(string error, string copyText)` (`RVA 0x10B3CC0`) calls `Game.ExitScreen.ErrorScreenView.Show(string error, string copyText, InputAction submitInputAction, Action submitAction)` at **RVA `0x10C6F30`, VA `0x1810C6F30`** (call at `0x10B3DB7`), with:
- `error` = localized `Violation` template with `{0}` replaced by the localized `SecurityViolationReason` string (for E-0503 with `Details == null`);
- `copyText` = `"E-0503\n" + result.ToString()`.

For reference, `ToDisplayText` call sites in the installed binary (direct xref): `BuildCopyText` (`0x10B27E4`), `BuildLocalizedText` (`0x10B2B28`, `0x10B2B7C`), `LogError` (`0x10B3532`), `ShowAntiCheatViolation` (`0x10B3743`), `ShowExitScreen(StartGameError)` (`0x10B3E4C`) — all E-code display formatting goes through the one `E-{0:D4}` function.

### 3.3 `LogError` — RVA `0x10B3240`

Builds a structured `Utils.CustomLoggers` entry with fingerprints for `LoadingFailedConfigError`/`LoadingFailedReferencesError` (`"config-provider"` / `"references-provider"`), parameters `"Result"` = `result.ToString()` and `"Code"` = `ToDisplayText(result.Code)` (call `0x10B3532`). Not called in the `SecurityViolationError(Details == null)` branch (that path goes straight to `ShowAntiCheatViolation`); it is called for `AntiCheatViolationError`, `AntiCheatGameFileViolationError`, non-null-Details `SecurityViolationError`, and the default/`ConnectionLost`/`UnhandledException` branches.

### 3.4 Localized text actually shown (English; from the shipped Unity Localization table + asset)

The `BuiltInLocalization` ScriptableObject is serialized in `ROB RUN_Data\sharedassets0.assets`, MonoBehaviour `path_id 1566`. Parsing that object's raw serialized fields in order maps each field to its `m_TableEntryReference` key id; the strings live in the addressable bundle `ROB RUN_Data\StreamingAssets\aa\StandaloneWindows64\localization-string-tables-english(unitedstates)(en-us)_assets_all.bundle`, asset `StaticStrings_en-US` (`m_TableData` `m_Id` → `m_Localized`, 4964 entries). Locale bundle also exists in live (146 KB, UnityFS block info lists `6000.3.29f1`).

Mapping of `AntiCheatLocalization` fields (serialized blocks at 68-byte stride starting at raw offset 96 = `_missing`; field order = declared field order from the installed dump):

| Field | Table key (`m_Id`) | English string |
|---|---:|---|
| `BuiltInLocalization._missing` | `7470393008964817015` | `Localization not found` |
| `ErrorOutdatedVersion` | `134884931869188096` | `This version of the game is outdated. Update the game to the latest version.\nIf the update is unavailable, please try again later.` |
| `ErrorServerConnectionLost` | `79419554002968576` | `Server connection lost. This may be due to a temporary issue or unstable internet connection.\n\nPlease check your internet connection and try again.` |
| `ErrorLoggedInOnAnotherDevice` | `550552809049108480` | `You have signed in on another device.` |
| `SomethingWentWrong` | `202584508079751168` | `Something went wrong` |
| `ErrorContentLoading` | `530208114526433281` | `Failed to load game data. Check your internet connection and try again.` |
| `ErrorAccount` | `527325498516447233` | `Failed to sign in. Please try again later.` |
| `JoinRealmUsersCountReachedCapError` | `278685579131269120` | `State overpopulated` |
| `EosLocalization.InitializationError` | `7388573413681974874` | `Failed to initialize Epic Online Services. Please restart the game.` |
| `EosLocalization.AuthorizationError` | `7439634339239350041` | `Failed to sign in to Epic Online Services. Please check your internet connection and try again. {0}` |
| **`AntiCheatLocalization.InterfaceNotFound`** | `7388573512919207515` | `Easy Anti-Cheat is not running. Restart the game with anti-cheat enabled to play.` |
| **`AntiCheatLocalization.ModuleNotLoaded`** | `524387378908237824` | `Failed to download the latest Easy Anti-Cheat module. Please check your internet connection and restart the game. Error code: {0}.` |
| **`AntiCheatLocalization.Violation`** (template, `ReadOnly<string>`) | **`7388573587087085148`** | **`Connection terminated by anti-cheat system. {0}`** |
| **`AntiCheatLocalization.GameFileViolation`** (template, `ReadOnly<string>`) | **`555697296289824768`** | **`The security system detected a problem with a game file. Please verify the integrity of the game files. If the error persists, delete the specified file and run the integrity check again. {0}`** |
| **`AntiCheatLocalization.SecurityViolationReason`** | **`524387405881806848`** | **`Signs of a possible safety violation have been detected.`** |
| `AntiCheatLocalization.SecurityBootUnverifiedRecommendation` (`0x38`) | `555697296289824774` | `Failed to verify the Secure Boot setting. Please make sure Secure Boot is enabled in the BIOS.` |
| `AntiCheatLocalization.SecurityBootRecommendation` (`0x40`) | `555697296289824769` | `Failed to verify the Secure Boot setting. Please make sure Secure Boot is enabled in the BIOS.` |
| `AntiCheatLocalization.SecurityBootLogRecommendation` (`0x48`) | `555697296289824770` | `Failed to verify the system boot log. Disable Windows Fast Startup and Hibernation, then restart your PC. Prevent cleanup programs from deleting the MeasuredBoot folder.` |
| `AntiCheatLocalization.SecurityBootKeysRecommendation` (`0x50`) | `555697296289824771` | `Failed to verify the boot components; they are signed with non-standard Secure Boot keys. Reset the Secure Boot keys to their factory defaults in the BIOS.` |
| `AntiCheatLocalization.SecurityCertificateUnverifiedRecommendation` (`0x58`) | `555697296289824775` | `Failed to verify the TPM certificate. Please check your Internet connection and make sure your BIOS version is up-to-date.` |
| `AntiCheatLocalization.SecurityCertificateRecommendation` (`0x60`) | `555697296289824772` | `Failed to verify the TPM certificate. Please check your Internet connection, make sure your BIOS version is up-to-date, and reinstall Easy Anti-Cheat.\nDo not run the game in a virtual machine.` |
| `AntiCheatLocalization.SecurityDeviceUnverifiedRecommendation` (`0x68`) | `555697296289824776` | `Failed to connect to the TPM. Please make sure the TPM is enabled in the BIOS.` |
| `AntiCheatLocalization.SecurityDeviceRecommendation` (`0x70`) | `555697296289824773` | `Failed to connect to the TPM. Please make sure the TPM is enabled in the BIOS.` |

(Hardware warning strings at raw offsets 1660..2136 are `HardwareWarningLocalization`: AVX2, Intel microcode, no GPU driver, VRAM/DirectX 11, 12 GB RAM, 4-thread CPU, Windows 10/11, compute shaders.)

**Exact E-0503 output (normal path, `Details == null`):**
- Main error text (`ErrorScreenView.Show` `error` parameter):
  `Connection terminated by anti-cheat system. Signs of a possible safety violation have been detected.`
  (`Violation` template key `7388573587087085148` with `{0}` = localized `SecurityViolationReason` key `524387405881806848`).
- Copy/technical text (`copyText` parameter):
  `"E-0503\n" + result.ToString()` → for `SecurityViolationError` record with `Details == null`: `E-0503\nSecurityViolationError { Details =  }` (record `PrintMembers` at `0x9118E0` appends `, `+`Details = `+`Details`; `ToString` at `0x911980` wraps `SecurityViolationError { ... }`; null prints empty).

**Exact E-0506 output (EOS integrity violation path):**
- `AntiCheatViolationError` (types 0, 8–15):
  `Violation` template with `{0}` = `result.ViolationMessage` (the string delivered by EOS in `OnClientIntegrityViolatedCallbackInfo`) → `Connection terminated by anti-cheat system. <EOS violation message>`.
  Copy text: `E-0506\nAntiCheatViolationError { ViolationMessage = <msg> }`.
- `AntiCheatGameFileViolationError` (types 1–7):
  `GameFileViolation` template with `{0}` = `result.ViolationMessage` → `The security system detected a problem with a game file. Please verify the integrity of the game files. If the error persists, delete the specified file and run the integrity check again. <msg>`.
  Copy text: `E-0506\nAntiCheatGameFileViolationError { ViolationMessage = <msg> }`.

### 3.5 `Details != null` path for `SecurityViolationError` (TPM details; E-05xx)

`ShowError` → `LogError` (`0x10B3240`) + `ShowExitScreen(StartGameError)` (`0x10B3DF0`).

- `ShowExitScreen(result)` (`0x10B3DF0`):
  - `error = BuildScreenText(result)` → `BuildLocalizedText(result)` (`0x10B2810`).
  - `copyText = String.Format("{0}\n{1}", ToDisplayText(result.get_Code()), result)` at `0x10B3E51..0x10B3E61` (literal `{0}\n{1}`, call `0x184B96750`).
  - tail-calls `ShowExitScreen(error, copyText)`.
- `BuildLocalizedText(result)` (`0x10B2810`):
  1. `precise = GetPreciseMessage(result)` (`0x10B2D50`). If null → localized category fallback via `GetCategoryText(category)` (`0x10B2CE0`: Content→`ErrorContentLoading`, Network→`ErrorServerConnectionLost`, Version→`ErrorOutdatedVersion`, Account→`ErrorAccount`, default→`SomethingWentWrong`). If `precise` is null/empty → returns null.
  2. For `SecurityViolationError` (`GetPreciseMessage` slot check at `0x10B2FE1`): if `Details != null` (`0x10B3012`), it clones `AntiCheatLocalization.Violation` (`ReadOnly<string>`), calls `SecurityViolationDetailsRules.GetHeader(details)` (`0x10B3068` → RVA `0x911030`), sets the header as `{0}` (`UI.Text<string>.Set` `0x182B17990`), then `UI.Text<string>.GetLocalizedString()` (`0x182B17800`). Result: `Connection terminated by anti-cheat system. <header>`.
  3. Then `code = result.get_Code()`; if `code` is in **510..532** (`add eax, -510; cmp eax, 0x16; ja fallback`), a jump table at **RVA `0x10B2BA8`** (`23` entries, base `0x10B2950`, image-base-relative RVAs) selects an `AntiCheatLocalization.Security*Recommendation` field; `precise + "\n" + recommendation + "\n" + ToDisplayText(code)` is returned (`String.Concat(string[5])` at `0x10B2B48`). If the recommendation string is null/empty or code is not in 510..532 (e.g. 503 fallback): `precise + "\n" + ToDisplayText(code)` (`String.Concat(str0,str1,str2)` at `0x10B2B91`).

Jump-table decode (`code - 510` → recommendation field of `AntiCheatLocalization`):

| code | enum | recommendation field |
|---:|---|---|
| 510 | `TpmBootUnverified` | `SecurityBootUnverifiedRecommendation` (`0x38`) |
| 511 | `TpmBootSecureBootUnverified` | `SecurityBootRecommendation` (`0x40`) |
| 512 | `TpmBootValidationFailed` | `SecurityBootLogRecommendation` (`0x48`) |
| 513 | `TpmBootUntrustedCertificate` | `SecurityBootKeysRecommendation` (`0x50`) |
| 514 | `TpmBootHashAuthority` | `SecurityBootKeysRecommendation` (`0x50`) |
| 520 | `TpmCertificateUnverified` | `SecurityCertificateUnverifiedRecommendation` (`0x58`) |
| 521–524 | `TpmCertificateIdentityFailed` / `EkVerificationFailed` / `EkMissing` / `LoadFailed` | `SecurityCertificateRecommendation` (`0x60`) |
| 530 | `TpmDeviceUnverified` | `SecurityDeviceUnverifiedRecommendation` (`0x68`) |
| 531–532 | `TpmDeviceCommunicationFailed` / `ChallengeFailed` | `SecurityDeviceRecommendation` (`0x70`) |
| 515–519, 525–529, others | unassigned | fallback: `precise + "\n" + E-code` |

`GetPreciseMessage` (`0x10B2D50`) other type-specific branches (for context): `BuildNumberStartGameError`/`VersionNotFoundConfigError` → `BuiltInLocalization.ErrorOutdatedVersion.GetLocalizedString()`; `EosPlatformInitializationError` → `EosLocalization.InitializationError`; `EosAntiCheatInitializationError` → `AntiCheatLocalization.InterfaceNotFound`; `EosAntiCheatModuleNotLoadedError` → `AntiCheatLocalization.ModuleNotLoaded` (formatted with an int); `SecurityViolationError` with non-null `Details` → described above; otherwise null. `GetRecommendationMessage` (`0x10B30B0`) is a sibling switch over `code - 510..532` returning the same `UI.Text` recommendation fields (used outside the main `ShowError` path).

### 3.6 `SecurityViolationDetailsRules` (new in installed build; `Auth` area, RVA `0x910EC0..0x9116B1`)

- `GetCode(string details)` — RVA `0x910EC0` (logic inlined into `SecurityViolationError.get_Code` at `0x911AE0`).
- `GetHeader(string details)` — RVA `0x911030`: returns the matching prefix from `_tpmDetails` if `details.StartsWith(prefix, Ordinal)`, else `details.Substring(0, details.IndexOf(':'))` if a `:` exists, else `details`.
- `.cctor()` — RVA `0x911130`: builds two static arrays:
  - `_tpmDetails` (`ValueTuple<string, StartGameErrorCode>[10]`, checked with `StartsWith(..., StringComparison.Ordinal)` in this order; `mov r8d, code` immediates confirmed from disasm):

| # | Prefix string | Code |
|---:|---|---:|
| 0 | `TPM attestation failed: Unable to verify Secure boot` | `0x1FF` = 511 |
| 1 | `TPM attestation failed: Boot validation failed` | `0x200` = 512 |
| 2 | `TPM attestation failed: Untrusted Secure Boot certificate used to verify a boot component` | `0x201` = 513 |
| 3 | `TPM attestation failed: SB variable authority` | `0x202` = 514 |
| 4 | `TPM attestation failed: TPM identity verification failed` | `0x209` = 521 |
| 5 | `TPM verification failed: Failed to verify EK certificate` | `0x20A` = 522 |
| 6 | `TPM verification failed: Missing EkCert` | `0x20B` = 523 |
| 7 | `TPM verification failed: Failed to load player's TPM certificate` | `0x20C` = 524 |
| 8 | `TPM verification failed: Unable to communicate with tpm` | `0x213` = 531 |
| 9 | `TPM verification failed: Failed to create TPM challenge` | `0x214` = 532 |

  - `_tpmRegexDetails` (`ValueTuple<Regex, StartGameErrorCode>[3]`, `new Regex(pattern, RegexOptions.IgnoreCase = 1)`, checked in order after prefixes):

| # | Regex pattern | Code |
|---:|---|---:|
| 0 | `boot\|\bSB\b` | `0x1FE` = 510 |
| 1 | `cert\|identity\|\bEK\b` | `0x208` = 520 |
| 2 | `communicat\|challenge` | `0x212` = 530 |

- No match → `503` (`0x1F7`), which yields `E-0503`.

So `Details` is the server-supplied security-violation detail text (parsed from the dropped `BattleNetworkPacketType.SecurityViolation` packet, max 256). If it matches a TPM prefix/regex, the same `SecurityViolationError` reports a TPM code (`E-0510`..`E-0532`), and the exit screen appends the matching BIOS/TPM recommendation. Otherwise (null, empty, or unknown details text) it stays `E-0503`.

---

## 4. `AntiCheatViolationError` / `AntiCheatGameFileViolationError` (E-0506) — EOS local callback path

### 4.1 Classes (`Auth` area, installed dump)

| Class (`StartGameError.*`) | Field | `get_Code` RVA | Value |
|---|---|---|---:|
| `StartGameError.AntiCheatViolationError` | `private readonly string <ViolationMessage>k__BackingField; // 0x10` | `0x90B540` | `0x1FA` = **506** |
| `StartGameError.AntiCheatGameFileViolationError` | `private readonly string <ViolationMessage>k__BackingField; // 0x10` | `0x90B540` (same folded body) | `0x1FA` = **506** |

TypeInfo slots (used by `ShowError` and creators): `AntiCheatViolationError_TypeInfo` = `0x81B3B08`; `AntiCheatGameFileViolationError_TypeInfo` = `0x81B3970`; `SecurityViolationError_TypeInfo` = `0x81B62E0`.
Shared `(string)` record constructor used by both: RVA `0x90B020` (sets `[obj+0x10] = arg`).
`Violation and the `AntiCheatGameFileViolationError` branch of `ShowError` are the only places these classes are handled; both go `LogError` → `ShowAntiCheatViolation(result, template, result.ViolationMessage)` (see §3.1/§3.4).

### 4.2 Creation — `StartGameProcessor.<Process>b__14_0` — RVA `0x10B93B0`, VA `0x1810B93B0`

`Game.Start.StartGameProcessor` (`_gameModel 0x10`, `_viewContainer 0x18`, `_screenManager 0x20`, `_networkConfig 0x28`, `_scheduler 0x30`, `_roomConnections 0x38`, `_ghApiClient 0x40`, `_ghUrlSelector 0x48`, `_remoteContentDownloader 0x50`, `_mobileConnectionDialogModel 0x58`, `_settingsDataStorage 0x60`, `_builtInModel 0x68`, `_gameErrorHandler 0x70`).

`<Process>b__14_0(ref OnClientIntegrityViolatedCallbackInfo data)` is the callback body registered on the EOS AntiCheatClient `AddNotifyClientIntegrityViolated` notification (the sibling report 02 §5.1 shows the registration in `<Process>d__14::MoveNext`):

```asm
010B93EC  rbp = [rbx+0x70]                     ; StartGameProcessor._gameErrorHandler
010B93F7  edi = dword ptr [rsi+8]              ; data.violationType (int)
010B93FA  r14 = qword ptr [rsi+0x10]           ; data.violationMessage (Utf8String)
010B9411  call Utf8String::op_Implicit          ; 0x181018A60 -> string violationMessage
010B9422..0x10B9435  init TypeInfo for AntiCheatGameFileViolationError (0x81B3970) & AntiCheatViolationError (0x81B3B08)
010B9441  lea ecx, [rdi-1]; cmp ecx, 5; jbe 0x10B946D     ; violationType 1..6
010B9449  cmp edi, 7; je 0x10B946D                        ; violationType 7
010B944E  mov rcx, [AntiCheatViolationError_TypeInfo]     ; else (0 or 8..15)
010B9455  call il2cpp_codegen_object_new
010B945A  mov rdx, r14 (violationMessage); mov rcx, rax
010B9466  call 0x18090B020                     ; new AntiCheatViolationError(message)
010B946B  jmp 0x10B948A
010B946D  mov rcx, [AntiCheatGameFileViolationError_TypeInfo]
010B9474  call il2cpp_codegen_object_new
010B9479  mov rdx, r14 (violationMessage); mov rcx, rax
010B9485  call 0x18090B020                     ; new AntiCheatGameFileViolationError(message)
010B948A  test rbp, rbp / je throw
010B9493  mov rdx, rdi (error); mov rcx, rbp (this)
010B949C  call 0x1810B3790                     ; GameErrorHandler.ShowError(error)
; --- then report the violation type to the server ---
010B94D8  mov rax, [rbx+0x10]                  ; _gameModel
010B94E5  mov rax, [rax+0x58]                  ; GameModel.ConnectionState
010B94F2  mov rax, [rax+0x28]                  ; ConnectionState.RegionUserConnectionInfo
010B94FF  cmp byte ptr [rax+0x60], 0           ; RoomConnectionInfo.IsConnected (0x60)
010B9503  je  skip
010B9509..0x10B9522  rbx = _roomConnections[0x38] (IRoomConnections) -> room connection
010B9527  mov rcx, [ClientIntegrityViolatedMessage_TypeInfo] ; 0x713A292
010B9531  call il2cpp_codegen_object_new
010B9539  mov edx, edi (violationType)
010B9541  call 0x184A14FD0                     ; new Models.Messages.EOS.ClientIntegrityViolatedMessage(int violationType)
010B959F  call r9                              ; IRoomConnection.SendMessage(msg) virtual call
```

- `OnClientIntegrityViolatedCallbackInfo` layout from the code: `violationType` = int at `+0x8`, `violationMessage` = `Epic.OnlineServices.Utf8String` at `+0x10` (implicitly converted to `string` at `0x181018A60`).
- **Mapping**: `AntiCheatClientViolationType` values from the installed dump: `Invalid=0`, `IntegrityCatalogNotFound=1`, `IntegrityCatalogError=2`, `IntegrityCatalogCertificateRevoked=3`, `IntegrityCatalogMissingMainExecutable=4`, `GameFileMismatch=5`, `RequiredGameFileNotFound=6`, `UnknownGameFileForbidden=7`, `SystemFileUntrusted=8`, `ForbiddenModuleLoaded=9`, `CorruptedMemory=10`, `ForbiddenToolDetected=11`, `InternalAntiCheatViolation=12`, `CorruptedNetworkMessageFlow=13`, `VirtualMachineNotAllowed=14`, `ForbiddenSystemConfiguration=15`.
  - **1..7** → `AntiCheatGameFileViolationError(message)` (`get_Code` 506 → `E-0506`, uses `AntiCheatLocalization.GameFileViolation` template).
  - **0, 8..15** → `AntiCheatViolationError(message)` (`get_Code` 506 → `E-0506`, uses `AntiCheatLocalization.Violation` template).
- After `ShowError`, if `GameModel.ConnectionState[0x58].RegionUserConnectionInfo[0x28].IsConnected [0x60]` is true, it sends `Models.Messages.EOS.ClientIntegrityViolatedMessage(violationType)` to the server through `_roomConnections` (`this+0x38`). This is how a local EOS integrity violation gets reported upstream (which can in turn lead to a server-side `403` disconnect and an E-0503 on the next/other client state — the two paths are separate classes/messages).
- `StartGameProcessor.SendViolationType(AntiCheatClientViolationType)` — RVA `0x10B9190`, VA `0x1810B9190` — duplicates the same send: checks `_gameModel.ConnectionState[0x58].RegionUserConnectionInfo[0x28].IsConnected [0x60]`, builds `ClientIntegrityViolatedMessage(violationType)`, virtual-sends via `_roomConnections`. It has no direct `call` xref in the installed binary (the async state machine path was likely inlined or it is only invoked indirectly).
- `StartGameProcessor.CreateAntiCheatViolationError(AntiCheatClientViolationType, string)` — RVA `0x10B8A20`, VA `0x1810B8A20` — same 1..7→`AntiCheatGameFileViolationError` else `AntiCheatViolationError` logic; no direct callers found (inlined into `b__14_0`).
- `StartGameProcessor.IsFixedByGameFilesIntegrityCheck` — RVA `0x10B8E40` (adjacent helper for violation types; not E-code producing).

So the `AntiCheatViolationError` family (`E-0506`) is the **local** EOS/EAC callback display path (triggered by native EOS AntiCheat integrity violation notifications), while `SecurityViolationError` (`E-0503`) is the **server disconnect-reason 403** path.

---

## 5. Other anti-cheat / ban-adjacent error handling in the same funnel

- **`EosAntiCheatInitializationError`** — `get_Code` RVA `0x90D920` → `0x1F5` = 501 → `E-0501`. `GetPreciseMessage` maps it to `AntiCheatLocalization.InterfaceNotFound.GetLocalizedString()` = `Easy Anti-Cheat is not running. Restart the game with anti-cheat enabled to play.` (installed text).
- **`EosAntiCheatModuleNotLoadedError`** — `get_Code` RVA `0x90DE10` → `0x1F6` = 502 → `E-0502`. `GetPreciseMessage` maps it to `AntiCheatLocalization.ModuleNotLoaded` = `Failed to download the latest Easy Anti-Cheat module. Please check your internet connection and restart the game. Error code: {0}.` (UI.Text<int>, parameter set from somewhere in the error object; the template literally has `{0}`).
- **`UserBanCheckUpdater.Update`** — RVA `0x10E9700`, VA `0x1810E9700` (fields `_userData 0x10`, `_gameErrorHandler 0x18`, `_userConnectionInfo 0x20`, `_userInitedModel 0x28`, `_userNow 0x30`, `_gameConfig 0x38`; ctor `0x10E99F0`): if `_userConnectionInfo.IsAuthorized [0x61] != 0` and `_userInitedModel.[0x10] != 0`, unboxes the server/user-data `IPrimitiveData<long>` at `_userData.[0x20].[0xE8]` (ban-until timestamp) and compares it to `INow` (`Core.Extensions.Get(now)` at `0x10F21560`); if still in the future, unboxes `IPrimitiveData<BanReasonDescription>` at `[0x20].[0xF0]`, computes `timeLeft = banUntil - now`, reads `_gameConfig.[0x38]` (`GameSupportUrl`), constructs `new BanError(long timeLeft, BanReasonDescription reason, string gameSupportUrl)` (ctor `0x90C0F0` at call; ICF-annotated), and calls `_gameErrorHandler.ShowError(BanError)`. `BanError.get_Code` returns `0` (None); `ShowError` routes `BanError` to `BanScreenView.Show` (`0x10C62D0`), not the `E-*` exit screen.
  - Ban message from `UserBanCheckUpdater` is server-supplied user data, local polling only.
- **`ConnectionLostUpdater.Update`** — RVA `0x10DC380`; calls `ShowError` at `0x10DC49E` with `ConnectionLostError` (`get_Code` `0x90CDF0` → 201 → `E-0201`).
- `GameErrorHandler.ShowError` callers from `GameExceptionHandlersBinder.HandleExceptions` (`0x10B417E`) and `ResourceManagerExceptionHandler` (`0x10B452D`) feed `UnhandledException` (`get_Code` `0x913530` → 904 → `E-0904`) and others; `Game.Game.FailStart` (`0x1097205`) handles the start-up `StartGameProcessor` errors (`E-0501`/`E-0502`/etc.).

---

## 6. Flags and fields in game models (installed build) — summary for local gating

| Owner | Field | Offset | Role in E-0503/E-0506 | Notes |
|---|---|---:|---|---|
| `GameStates.RoomConnectionInfo` | `LastDisconnectReason` | `0x64` | **the only gate for `SecurityViolationCheckUpdater.Update`**: `== 403` (`DisconnectReasons.SecurityViolation`) creates `SecurityViolationError` | set from `DisconnectedNetworkPeerPacket.Reason` in `RoomConnection.ProcessPackets` (`0x4E17604`) |
| `GameStates.RoomConnectionInfo` | `DroppedRequestsBySecurityViolationDisconnect` | `0x68` | `List<byte[]>` copied from `RoomConnection._receivedRequests` when reason is 403 (`SaveDroppedRequestsBySecurityViolation`, `0x4E17A60`); scanned by `TryRead...` for packet type 9 `SecurityViolation` carrying the details string | read-only input to details |
| `GameStates.RoomConnectionInfo` | `IsConnected` / `IsAuthorized` / `IsProcessing` | `0x60` / `0x61` / `0x62` | `IsConnected` gates the outbound `ClientIntegrityViolatedMessage` send in `StartGameProcessor`; `IsAuthorized` gates `UserBanCheckUpdater.Update` | not E-0503 gate |
| `GameStates.ConnectionState` | `UserConnectionInfo` / `RegionUserConnectionInfo` / `BattleConnectionInfo` | `0x20` / `0x28` / `0x30` | `BattleConnectionInfo` is what `SecurityViolationCheckUpdater` polls; `RegionUserConnectionInfo` is what the EOS violation reporter checks (`IsConnected`) | |
| `GameStates.ConnectionState` | `NeedReconnect` / `IsReplaced` / `GameRequestAttempts` | `0x10` / `0x11` / `0x14` | unrelated | |
| `Game.Global.EpicOnlineServices.EosAntiCheatModel` | `ServerToClientMessages` | `0x10` | `Queue<byte[]>` | anti-cheat session transport |
| | `BeginSessionRequest` / `SessionActive` | `0x18` / `0x19` | session state | |
| | `SecurityViolationDetails` | `0x20` | **`SecurityViolationError.Details` source**; if null/empty, `TryRead...` tries to parse it from dropped packet type 9; written at `0x10E5096` | null default from ctor `0x35B6E50` |
| `Game.Global.EpicOnlineServices.EosGlobalModel` | `HasAntiCheat` / `HasVoiceChat` | `0x10` / `0x11` | flags (bool) | `EosGlobalModel` resolved via `GlobalModel.EosGlobalModel` (`0x3A0`) |
| | `AntiCheatModel` | `0x28` | `EosAntiCheatModel` | |
| `Game.Start.StartGameError.SecurityViolationError` | `Details` | `0x10` | **switch between UI paths**: null → `ShowAntiCheatViolation` (`E-0503` + `SecurityViolationReason` text); non-null → `ShowExitScreen(result)` with `GetPreciseMessage` (`GetHeader(details)`) and code possibly `E-0510..E-0532` | base class `StartGameError` has no fields |
| `Game.Start.StartGameError.AntiCheatViolationError` | `ViolationMessage` | `0x10` | text argument into `Violation`/`GameFileViolation` template; code always 506 | |
| `Game.Start.StartGameError.AntiCheatGameFileViolationError` | `ViolationMessage` | `0x10` | same, template `GameFileViolation`; code always 506 | |
| `Game.Start.GameErrorHandler` | `_builtInLocalization` | `0x28` | `BuiltInLocalization` ScriptableObject; `.AntiCheatLocalization` at `0x60` inside it (`BuiltInLocalization` layout: `_missing 0x18`, `ErrorOutdatedVersion 0x20`, `ErrorServerConnectionLost 0x28`, `ErrorLoggedInOnAnotherDevice 0x30`, `SomethingWentWrong 0x38`, `ErrorContentLoading 0x40`, `ErrorAccount 0x48`, `JoinRealmUsersCountReachedCapError 0x50`, `EosLocalization 0x58`, `AntiCheatLocalization 0x60`, `HardwareWarningLocalization 0x68`) | text source |
| `Game.Start.GameErrorHandler` | `_errorScreenView` / `_banScreenView` / `_logoScreenView` | `0x18` / `0x20` / `0x10` | `ErrorScreenView.Show` (`0x10C6F30`), `BanScreenView.Show` (`0x10C62D0`), `LogoScreenView.Hide` (`0x10C7D00`) | |
| `Game.Start.StartGameProcessor` | `_gameErrorHandler` / `_gameModel` / `_roomConnections` | `0x70` / `0x10` / `0x38` | EOS callback displays via `_gameErrorHandler`, sends `ClientIntegrityViolatedMessage` via `_roomConnections` | |

### 6.1 Suppression view (for the existing guard code)

- `src\eac_guard.cpp` already resolves `SecurityViolationCheckUpdater.Update` by name through IL2CPP metadata and patches its method pointer/interface slot (`guardSecurityViolation`); that is the correct place for E-0503: the only producer is `SecurityViolationCheckUpdater.Update` (`0x10E5110`) and the only data gate is `RoomConnectionInfo.LastDisconnectReason == 403` at `[battleConnectionInfo+0x64]`.
- Simply clearing `EosAntiCheatModel.SecurityViolationDetails` would **not** suppress the error: null Details selects the `ShowAntiCheatViolation` branch (still E-0503); non-null details selects the precise/TPM exit screen. Gating `LastDisconnectReason` (or skipping the updater) is what prevents `SecurityViolationError` from being constructed.
- For the EOS callback family (`E-0506`), `StartGameProcessor.<Process>b__14_0` (`0x10B93B0`) both shows the error via `_gameErrorHandler.ShowError` and sends `ClientIntegrityViolatedMessage(violationType)` to the server; blocking the send only changes server-side reporting while `ShowError` would still display `E-0506`.
- Stale-RVA warning for `src\offsets.h`: the installed-build RVAs differ from the constants currently in `offsets.h` (used as inline-hook fallbacks in `eac_guard.cpp`):
  - `SecurityViolationCheckUpdater_Update`: offsets.h `0x10E3480` → installed `0x10E5110`
  - `UserBanCheckUpdater_Update`: offsets.h `0x10E7AE0` → installed `0x10E9700`
  - `StartGameProcessor_SendViolationType`: offsets.h `0x10B8120` → installed `0x10B9190`
  - `StartGameProcessor_IntegrityCallback` (`<Process>b__14_0`): offsets.h `0x10B8340` → installed `0x10B93B0`
  - `EOS_OnClientIntegrityViolated_EntryPoint`: offsets.h `0x10885A0` → installed `0x10899E0` (`OnClientIntegrityViolatedCallbackInternalImplementation.EntryPoint`)
  - `EosInitializer_Initialize`: offsets.h `0x10A9DF0` → installed `0x10AAE00`
  - (`eac_guard.cpp`'s `il2cpp::FindMethod`/`SetMethodPointer` path resolves by metadata name and is unaffected; only the raw-RVA `resolveTarget` fallbacks and any external consumer of these constants are stale.)

---

## 7. Compact answer to the ticket questions

1. **Exact code that builds `E-0503`:** `Game.Start.StartGameErrorCodeUtils.ToDisplayText(StartGameErrorCode code)` at installed RVA `0x911D00` (VA `0x180911D00`, old dump RVA `0x908e20` was stale). It boxes `(int)code` and calls `System.String.Format("E-{0:D4}", boxed)` (`0x184B964A0`); the literal `E-{0:D4}` sits at RVA `0x8216088`. `503 → "0503" → "E-0503"`. No literal `E-0503` exists in the binary.
2. **Meaning of `05` and `03`:** Formatting is `D4` over the single enum value `503 = 5*100 + 3`. `GetCategory(code)` at RVA `0x911CE0` is `code / 100` → `5` = `StartGameErrorCategory.Security`. `03` is index 3 in the `5xx` security block → `StartGameErrorCode.SecurityViolation = 503` (`501` AntiCheatInitializationFailed, `502` AntiCheatModuleNotLoaded, `503` SecurityViolation, `506` AntiCheatViolation; TPM codes `510..514, 520..524, 530..532`). So `E-0503` = category `Security (05)` / code `SecurityViolation (03)`.
3. **Localized text shown:** `AntiCheatLocalization` fields are serialized in `sharedassets0.assets` (MonoBehaviour `path_id 1566`, `BuiltInLocalization` asset); English table = `localization-string-tables-english(unitedstates)(en-us)_assets_all.bundle` / `StaticStrings_en-US`.
   - `Violation` (key `7388573587087085148`) = `Connection terminated by anti-cheat system. {0}`.
   - `SecurityViolationReason` (key `524387405881806848`) = `Signs of a possible safety violation have been detected.`
   - Normal E-0503 (`Details == null`) screen text = `Connection terminated by anti-cheat system. Signs of a possible safety violation have been detected.`; copy text = `E-0503\nSecurityViolationError { Details =  }` (from `ShowAntiCheatViolation` → `String.Format("{0}\n{1}", ToDisplayText(code), result)` → `ErrorScreenView.Show` at RVA `0x10C6F30`).
   - With non-null `Details` matching TPM rules, the screen switches to `GetPreciseMessage` + `SecurityViolationDetailsRules.GetHeader(details)` + an optional `AntiCheatLocalization.Security*Recommendation` BIOS/TPM text and displays `E-0510`..`E-0532`; unrecognized details remain `E-0503` with `Violation(header)` + `\nE-0503`.
4. **Local flag or server:** The display is raised by a local polling updater (`SecurityViolationCheckUpdater.Update`, RVA `0x10E5110`), but the sole trigger it reads is `RoomConnectionInfo.LastDisconnectReason == 403` (`0x193` = `Models.Utils.DisconnectReasons.SecurityViolation`), which `RoomConnection.ProcessPackets` (`0x4E17200`) stores from `DisconnectedNetworkPeerPacket.Reason`; when 403 it also copies queued requests into `DroppedRequestsBySecurityViolationDisconnect` (`0x68`), and `Update` calls `TryReadSecurityViolationDetailsFromDroppedRequests` (`0x10E4ED0`) to fill `EosAntiCheatModel.SecurityViolationDetails` (`0x20`) from a dropped `BattleNetworkPacketType.SecurityViolation` (9) packet (string ≤ 256). So E-0503 is **server/transport-driven** (disconnect reason 403), not computed by a local memory/hash check. `SecurityViolationCheckUpdater.Update` is the only place a `SecurityViolationError` is constructed.
5. **`AntiCheatViolationError` / E-0504:** No `E-0504` exists in the installed enum (504/505 unassigned). `StartGameError.AntiCheatViolationError` and `AntiCheatGameFileViolationError` both return `get_Code() = 0x1FA` (`506`) at shared RVA `0x90B540` → **`E-0506`**. They are created in `StartGameProcessor.<Process>b__14_0` (RVA `0x10B93B0`) from the EOS AntiCheat `OnClientIntegrityViolatedCallbackInfo` (violationType `[data+8]`, message Utf8String `[data+0x10]`): types 1..7 → `AntiCheatGameFileViolationError` (template `GameFileViolation` key `555697296289824768`), types 0 and 8..15 → `AntiCheatViolationError` (template `Violation`); `ShowError` then calls `ShowAntiCheatViolation(result, template, ViolationMessage)`, and the processor reports `ClientIntegrityViolatedMessage(violationType)` to the server if `ConnectionState[0x58].RegionUserConnectionInfo[0x28].IsConnected[0x60]`. This is the local EOS/native callback path (E-0506), distinct from the server 403 → E-0503 path.
6. **Model flags:** `RoomConnectionInfo.LastDisconnectReason 0x64` and `DroppedRequestsBySecurityViolationDisconnect 0x68`; `EosAntiCheatModel.SecurityViolationDetails 0x20` (plus `ServerToClientMessages 0x10`, `BeginSessionRequest 0x18`, `SessionActive 0x19`); `EosGlobalModel.HasAntiCheat 0x10`, `AntiCheatModel 0x28`; `GlobalModel.EosGlobalModel 0x3A0`; `GameModel.ConnectionState 0x58`, `GlobalModel 0x30`; `SecurityViolationError.Details 0x10` / `AntiCheatViolationError.ViolationMessage 0x10`; `GameErrorHandler._builtInLocalization 0x28` (`.AntiCheatLocalization 0x60`).

---

## 8. Provenance / reproduction notes

- Installed DLL mapped by PE section table (`GameAssembly.dll` ImageBase `0x180000000`); `.pdata` RUNTIME_FUNCTION table parsed for 396,261 function ranges; every listed RVA disassembled linearly with capstone 5.0.7 (`CS_ARCH_X86`, `CS_MODE_64`) from the exact RVA in the current build.
- Method names/RVAs cross-checked against the current-build dump `C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\dump.cs` (generated from the installed `GameAssembly.dll` + `global-metadata.dat` v39). String literal `E-{0:D4}` address `0x8216088` cross-checked against `stringliteral.json` (`136405128`). TypeInfo/field metadata names cross-checked against the dump's `script.json` `ScriptMetadata` section (e.g. `Game.Start.StartGameError.SecurityViolationError_TypeInfo` at RVA `0x81B62E0`; `AntiCheatViolationError_TypeInfo` at `0x81B3B08`; `AntiCheatGameFileViolationError_TypeInfo` at `0x81B3970`).
- Xref scans: regex over the PE `il2cpp` section (RVA `0x7AC800..`) for `48..4F 8B/8D modrm(00,rm=101) disp32` RIP-relative references and `E8 rel32` direct calls; hits mapped to containing method RVA. Direct callers of `ShowError`: 7 (table §3.1); direct callers of `ToDisplayText`: 5 (listed §3.2); RIP references to `SecurityViolationError_TypeInfo`: 10 (record `Equals`/`<Clone>$`, `ShowError` ×2, `GetPreciseMessage` ×2, `SecurityViolationCheckUpdater.Update` ×2 — the last pair includes the single creator at `0x10E5180`).
- English strings extracted with UnityPy from `localization-string-tables-english(unitedstates)(en-us)_assets_all.bundle` asset `StaticStrings_en-US` (`m_TableData`, 4964 entries) and raw-parsed `BuiltInLocalization` MonoBehaviour (`sharedassets0.assets` `path_id 1566`, 2168 bytes) by 8-byte little-endian `m_Id` lookup: key ids at raw offsets 96 (`_missing`) then 68-byte stride per `LocalizedString` field in declared order; keys at offsets 776..1592 map 1:1 to the 13 `AntiCheatLocalization` fields (`InterfaceNotFound, ModuleNotLoaded, Violation, GameFileViolation, SecurityViolationReason, BootUnverified, Boot, BootLog, BootKeys, CertUnverified, Cert, DeviceUnverified, Device`). Other locale bundles exist (fr, de, pt, ru, es) and were not dumped.
- No live game launch and no writes outside this report. Old-build RVAs from `dump\*.cs` are listed only for traceability; they do not resolve to the named methods in the installed DLL.
