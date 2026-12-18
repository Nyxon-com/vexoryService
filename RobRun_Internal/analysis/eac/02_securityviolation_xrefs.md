# 02 — SecurityViolation / E-0503 and AntiCheatViolation xref map

Target: `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\GameAssembly.dll`
(148,324,352 bytes, base `0x180000000`, PE timestamp 2026-12-11)
Metadata: `ROB RUN_Data\il2cpp_data\Metadata\global-metadata.dat` (sanity `0xFAB11BAF`, version **39**)
Method: static only. PE mapped with pefile, disassembled with capstone, all addresses below are **image RVAs** (add `0x180000000` for VA). No game launch, no writes outside this report.

> **RVA drift warning.** `dump\*.cs` was generated **2026-11-27**, the installed `GameAssembly.dll` is **2026-12-11**. The dump RVAs are stale (e.g. dump `SecurityViolationCheckUpdater.Update` = `0x10df870`, current = `0x10e5110`; dump `SecurityViolationError.get_Code` = `0x908da0`, current = `0x911ae0`; dumping `0x908da0` now lands inside an unrelated ctor). Current RVAs in this report were rebuilt from `global-metadata.dat` v39 (`typeDefs`, `methods`, `images`) plus each image's `Il2CppCodeGenModule` (`moduleName` / `methodPointerCount` / `methodPointers` at struct offsets `+0x00/+0x08/+0x10`) found via pointers to the module-name strings in `.rdata`. That yields 210 modules / 265,584 methods / 160,895 distinct RVAs, which is what every current RVA below is resolved against. New-build methods absent from the dump are marked `(new)`.

---

## 0. Verdict

| Path | Code | Trigger owner | Local integrity check? |
|---|---|---|---|
| `Game.Network.SecurityViolationCheckUpdater.Update` → `new SecurityViolationError(details)` | **0x1F7 = 503 → E-0503** (fallback); specific TPM codes `0x1FE..0x214` if details match rules | **Server**. Server close/left code `403` sets `RoomConnectionInfo.LastDisconnectReason`, plus optional dropped `BattleNetworkPacketType.SecurityViolation` (byte 9) packet carrying a details string. | **No.** Polling updater reacts to a replicated/server-supplied disconnect code + server packet. No client-side code hash / memory / module check raises E-0503. |
| `StartGameProcessor.<Process>b__14_0` (EOS AntiCheatClient `OnClientIntegrityViolated` callback) → `new AntiCheatGameFileViolationError(msg)` or `new AntiCheatViolationError(msg)` | **0x1FA = 506 → E-0506** (both classes share the same `get_Code`) | **EOS AntiCheat / EasyAntiCheat_EOS callback**. Registered through `Epic.OnlineServices.AntiCheatClient.AntiCheatClientInterface.AddNotifyClientIntegrityViolated`. | Violation detection happens inside the native EOS/EAC runtime (`EOSSDK-Win64-Shipping.dll`, `EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe`); `GameAssembly.dll` only receives the callback and displays the error. |
| `Game.Battle.AntiCheat.AntiCheatBattleUpdater.*` | none | Session lifecycle + message transport only (`BeginSession` / `EndSession` / `AddNotifyMessageToServer` / `ReceiveMessageFromServer`). Never creates an error, never calls `GameErrorHandler.ShowError`. | n/a |
| `Game.Network.UserBanCheckUpdater.Update` | `BanError` (not a security violation) | Server/user-data ban timestamp check. | n/a |

**The only client-side `new SecurityViolationError(...)` in the entire binary is `Game.Network.SecurityViolationCheckUpdater.Update`.** The only live `new AntiCheatViolationError` / `new AntiCheatGameFileViolationError` sites are the EOS integrity-violation callback (`StartGameProcessor.<Process>b__14_0`). There is **no direct EasyAntiCheat import/string in `GameAssembly.dll`**; EAC is reached through EOS AntiCheat (`AntiCheatClientInterface` P/Invokes into `EOSSDK-Win64-Shipping.dll`).

---

## 1. Error classes, codes, display text

### 1.1 Current RVAs (Auth.dll methods)

| Method | Current RVA | Old dump RVA | Notes |
|---|---:|---:|---|
| `SecurityViolationError..ctor(string Details)` (ICF-shared) | `0x0090b020` | `0x7aa710` (old `()` layout; `Details` ctor is new) | All identical `(string)` error ctors folded here (201 callers). Sets `[this+0x10]=rdx` via write barrier, then `base..ctor()`. |
| `SecurityViolationError.get_Code` | `0x00911ae0` | `0x908da0` | Returns `0x1F7` unless `Details` matches a TPM rule. |
| `SecurityViolationError.get_Details` | `0x007ef410` | `?` | Shared getter: `mov rax,[rcx+0x10]; ret`. |
| `SecurityViolationError.ToString` | `0x00911980` | `0x908c60` | record-generated. |
| `SecurityViolationError.<Clone>$` | `0x00911a70` | `0x908d50` | uses class slot `0x1881b62e0`; not a creator of a new violation. |
| `SecurityViolationDetailsRules.GetCode` | `0x00910ec0` | (new) | No direct callers (inlined into `get_Code`). |
| `SecurityViolationDetailsRules.GetHeader` | `0x00911030` | (new) | Called once from `GameErrorHandler.GetPreciseMessage` @ `0x10b3068`. |
| `SecurityViolationDetailsRules..cctor` | `0x00911130` | (new) | Builds TPM prefix/regex tables. |
| `AntiCheatViolationError..ctor(string)` | `0x0090b020` | `0x9031a0` | ICF-shared. |
| `AntiCheatViolationError.get_Code` | `0x0090b540` | `0x9036c0` | `b8 fa 01 00 00 c3` → **0x1FA (506)**. |
| `AntiCheatGameFileViolationError..ctor(string)` (new) | `0x0090b020` | (new) | ICF-shared. |
| `AntiCheatGameFileViolationError.get_Code` (new) | `0x0090b540` | (new) | Same pointer as `AntiCheatViolationError.get_Code` → also **0x1FA**. |
| `BanError..ctor(...)` | `0x0090c0f0` | `0x903e00` | Separate path (user ban). |
| `StartGameErrorCodeUtils.GetCategory` | `0x00911ce0` | `0x908e00` | `code / 100` (magic `0x51eb851f`), so 503/506 are categories 5. |
| `StartGameErrorCodeUtils.ToDisplayText` | `0x00911d00` | `0x908e20` | `String.Format("E-{0:D4}", code)`. |

### 1.2 `SecurityViolationError.get_Code` @ `0x911ae0`

```
00911b05  48 83 7b 10 00        cmp qword ptr [rbx+0x10], 0        ; Details == null ?
00911b0a  75 0b                 jne 0x180911b17
00911b0c  b8 f7 01 00 00        mov eax, 0x1f7                     ; 503 -> E-0503
00911b11  48 83 c4 30           add rsp, 0x30
00911b15  5b                    pop rbx
00911b16  c3                    ret
...
; Details != null:
;   loop 1: SecurityViolationDetailsRules._tpmDetails  (ValueTuple<string,int>[])
;     StartsWith(Details, prefix, StringComparison.Ordinal=4)  -> return tuple.Item2 (code)
;   loop 2: SecurityViolationDetailsRules._tpmRegexDetails (ValueTuple<Regex,int>[])
;     Regex.IsMatch(Details)                                    -> return tuple.Item2 (code)
;   no match:
00911c70  b8 f7 01 00 00        mov eax, 0x1f7                     ; fallback 503 -> E-0503
```
Call targets: `0x184b9bfa0` = `System.String::StartsWith`, `0x1856a46e0` = `System.Text.RegularExpressions.Regex::IsMatch`.

The byte scan for `B8 F7 01 00 00` across both code sections finds only:
- `0x91100e` in `SecurityViolationDetailsRules.GetCode` (inlined twin),
- `0x911b0c` and `0x911c70` in `SecurityViolationError.get_Code`,
- one unrelated hit in `Models...CityLocationContextBuilder.BuildRandomCargos` (`0x42fd65b`).

So **E-0503 is produced only by `SecurityViolationError.get_Code`** (and its inlined copy), when `Details` is null/empty or does not match any TPM rule.

### 1.3 `StartGameErrorCodeUtils.ToDisplayText` @ `0x911d00`

```
00911d11  48 8d 0d 70 43 90 07   lea rcx, [rip+0x7904370]   ; slot 0x188216088
                                                           ; encoded 0xA00033DD -> kind 5 (string literal), idx 6638
00911d24  48 8b 0d dd 41 d9 07   mov rcx, [rip+0x7d941dd]   ; System.Int32 metadata
00911d30  89 5c 24 30            mov dword ptr [rsp+0x30], ebx
00911d34  e8 67 ec dc ff         call 0x1806e09a0            ; box int
00911d39  48 8b 0d 48 43 90 07   mov rcx, [rip+0x7904348]   ; "E-{0:D4}"
00911d40  45 33 c0               xor r8d, r8d
00911d43  48 8b d0               mov rdx, rax
00911d46  e8 55 47 28 04         call 0x184b964a0            ; String.Format("E-{0:D4}", code)
```
Metadata string-literal extraction (v39 header: offsets table at file `380`, `32005` × uint32; data blob at `128400`; literal `i = data[off[i]:off[i+1]]`):
- literal **6638** = `E-{0:D4}` → `503` = **`E-0503`**, `506` = **`E-0506`**, `0x1FE` = `E-0510`, etc.
- No `E-0503` literal exists in metadata or `GameAssembly.dll`; the string is always generated by `ToDisplayText`.

### 1.4 `AntiCheatViolationError.get_Code` @ `0x90b540`

```
0090b540  b8 fa 01 00 00   mov eax, 0x1fa    ; 506 -> E-0506
0090b545  c3               ret
```
`AntiCheatGameFileViolationError.get_Code` resolves to the exact same RVA (`0x90b540`) by ICF; both show **E-0506** and differ only in which localized reason/header `GameErrorHandler` passes.

---

## 2. SecurityViolationError xref map (current build)

### 2.1 How the class was located (ctor ICF noise)

`SecurityViolationError..ctor(string)` is at `0x90b020`, but that body is shared by 90+ identical `(string)` ctors (`E8` scan finds 201 call sites across all assemblies). The per-class discriminator is the **type-info metadata usage slot** loaded before `il2cpp_codegen_object_new` (`call 0x1806e18f0`):

- `SecurityViolationError` class slot: **`0x1881b62e0`** (file qword `0x2003403D`: odd encoded usage, `kind = v>>29 = 1` (Il2CppType), `idx = (v>>1)&0x0FFFFFFF = 0x1A01E`). Code does `lea rcx,[slot]; call 0x1806e1690` (`il2cpp_codegen_initialize_runtime_metadata`, decodes slot in `0x6ece40`) or `mov rcx,[slot]` before `object_new`.
- `AntiCheatViolationError` class slot: **`0x1881b3b08`**.
- `AntiCheatGameFileViolationError` class slot: **`0x1881b3970`** (both new build).
- `BanError` class slot: **`0x1881b3ca0`**.

### 2.2 Every code reference to slot `0x1881b62e0` (RIP-relative scan, sections `.text` + `il2cpp`)

| Ref RVA | Method | Meaning |
|---:|---|---|
| `0x009117e9`, `0x00911803` | `SecurityViolationError.Equals` | `is`/type check |
| `0x00911a86`, `0x00911a99` | `SecurityViolationError.<Clone>$` | allocates a clone (record copy) |
| `0x010b2dc1`, `0x010b2fe1` | `GameErrorHandler.GetPreciseMessage` | `is SecurityViolationError` checks to read `Details` / `GetHeader` |
| `0x010b3800`, `0x010b3a91` | `GameErrorHandler.ShowError` | type check routing for SecurityViolationError |
| `0x010e5122`, `0x010e5180` | `Game.Network.SecurityViolationCheckUpdater.Update` | class init + **`object_new` → the ONLY live `new SecurityViolationError(details)`** |

No other code in the binary loads this class slot. No code calls `SecurityViolationError.get_Code` directly (`E8` scan = 0; it is invoked virtually from `ShowAntiCheatViolation`).

### 2.3 Full creator disassembly — `SecurityViolationCheckUpdater.Update` @ `0x10e5110`

Type fields (current metadata): `_battleConnectionInfo` (`+0x10`), `_eosAntiCheatModel` (`+0x18`), `_gameErrorHandler` (`+0x20`).
`EosAntiCheatModel` fields: `ServerToClientMessages` (+0x10), `BeginSessionRequest` (+0x18 bool), `SessionActive` (+0x19 bool), **`SecurityViolationDetails` (+0x20 string)**.

```
010e5135  48 8b 43 10              mov rax, [rbx+0x10]          ; _battleConnectionInfo
010e5143  48 85 c0                 test rax, rax
010e5146  74 7c                    je throw
010e5148  81 78 64 93 01 00 00     cmp dword ptr [rax+0x64], 0x193   ; LastDisconnectReason == 403
010e514f  75 63                    jne 0x1810e51b4                   ; not 403 -> return
010e5151  48 8b 4b 18              mov rcx, [rbx+0x18]          ; _eosAntiCheatModel
010e5155  48 85 c9                 test rcx, rcx
010e5158  74 6a                    je throw
010e515a  48 8b 49 20              mov rcx, [rcx+0x20]          ; SecurityViolationDetails
010e515e  33 d2                    xor edx, edx
010e5160  e8 1b 2c ab 03           call 0x184b97d80             ; System.String.IsNullOrEmpty
010e5165  84 c0                    test al, al
010e5167  74 0a                    je 0x1810e5173               ; already has details -> skip parse
010e5169  33 d2                    xor edx, edx
010e516b  48 8b cb                 mov rcx, rbx
010e516e  e8 5d fd ff ff           call 0x1810e4ed0             ; TryReadSecurityViolationDetailsFromDroppedRequests
010e5173  48 8b 43 18              mov rax, [rbx+0x18]          ; _eosAntiCheatModel
010e517a  74 48                    je throw
010e517c  48 8b 7b 20              mov rdi, [rbx+0x20]          ; _gameErrorHandler
010e5180  48 8b 0d 59 11 0d 07     mov rcx, [rip+0x70d1159]     ; SecurityViolationError type slot 0x1881b62e0
010e5187  48 8b 58 20              mov rbx, [rax+0x20]          ; Details string
010e518b  e8 60 c7 5f ff           call 0x1806e18f0             ; il2cpp_codegen_object_new
010e5190  45 33 c0                 xor r8d, r8d
010e5193  48 8b d3                 mov rdx, rbx
010e5196  48 8b c8                 mov rcx, rax
010e5199  48 8b f0                 mov rsi, rax
010e519c  e8 7f 5e 80 ff           call 0x18090b020             ; SecurityViolationError..ctor(string Details)
010e51a1  48 85 ff                 test rdi, rdi
010e51a4  74 1e                    je throw
010e51a6  45 33 c0                 xor r8d, r8d
010e51a9  48 8b d6                 mov rdx, rsi
010e51ac  48 8b cf                 mov rcx, rdi
010e51af  e8 dc e5 fc ff           call 0x1810b3790             ; GameErrorHandler.ShowError(error)
```
`0x193 = 403`. The first check at `0x10e5148` is the **gating condition**. `TryRead...` is only called if `EosAntiCheatModel.SecurityViolationDetails` is null/empty.

### 2.4 Details extraction — `SecurityViolationCheckUpdater.TryReadSecurityViolationDetailsFromDroppedRequests` @ `0x10e4ed0` (new)

```
010e4f6f  48 8b 46 10           mov rax, [rsi+0x10]             ; _battleConnectionInfo
010e4f73  48 85 c0              test rax, rax
010e4f7c  48 8b 50 68           mov rdx, [rax+0x68]             ; DroppedRequestsBySecurityViolationDisconnect (List<byte[]>)
010e4f80  48 85 d2              test rdx, rdx
010e4f95  e8 06 85 11 01        call 0x1821fd4a0                ; List<byte[]>.GetEnumerator(out enum, list)
010e4fbb  48 8d 9c 24 80 00 00 00  lea rbx, [rsp+0x80]
loop:
010e4fdf  e8 bc 38 83 00        call 0x1819188a0                ; Enumerator.MoveNext
010e4fe4  84 c0                 test al, al
010e4fe6  0f 84 c9 00 00 00     je 0x1810e50b5                  ; no more -> dispose/return (details unchanged)
010e4ff3  48 8b 94 24 90 00 00 00  mov rdx, [rsp+0x90]          ; dropped request byte[]
010e5000  e8 0b 31 45 01        call 0x182538110                ; byte[] -> 16-byte span view
010e500c  e8 df c8 5f ff        call 0x1806e18f0                ; object_new
010e5011  48 8b f8              mov rdi, rax
010e502a  e8 01 c6 72 02        call 0x183811630                ; BinaryReadStream..ctor(span)
010e503d  e8 9e 76 3c 03        call 0x1844ac6e0                ; BattleNetworkPacketExtensions.TryReadBattleNetworkPacketType(stream, out byte type)
010e5042  84 c0                 test al, al
010e5044  74 8a                 je loop
010e5046  80 bc 24 b0 00 00 00 09  cmp byte ptr [rsp+0xb0], 9    ; type == BattleNetworkPacketType.SecurityViolation
010e504e  75 80                 jne loop
010e5050  48 85 ff              test rdi, rdi
010e5053  0f 84 a3 00 00 00     je throw
010e5059  b9 0d 00 00 00        mov ecx, 0xd
010e505e  c7 44 24 20 00 01 00 00  mov dword ptr [rsp+0x20], 0x100
010e5066  4c 8d 8c 24 c0 00 00 00  lea r9, [rsp+0xc0]          ; out string
010e506e  4c 8b c7              mov r8, rdi                     ; stream
010e5071  48 8b 15 40 30 11 07  mov rdx, [rip+0x7113040]        ; method/interface metadata slot
010e5078  e8 63 2a f2 fe        call 0x180007ae0                ; .text generic/interface dispatch stub: read bounded string (max 0x100)
010e507d  84 c0                 test al, al
010e507f  0f 84 4b ff ff ff     je loop
010e5085  48 8b 4e 18           mov rcx, [rsi+0x18]             ; _eosAntiCheatModel
010e5089  48 8b 94 24 c0 00 00 00  mov rdx, [rsp+0xc0]          ; parsed string
010e5091  48 85 c9              test rcx, rcx
010e5094  74 60                 je throw
010e5096  48 89 51 20           mov qword ptr [rcx+0x20], rdx   ; SecurityViolationDetails = parsed string
010e509a  48 83 c1 20           add rcx, 0x20
010e509e  e8 1d b9 5f ff        call 0x1806e09c0                ; write barrier
...
010e50a4  ...                   ; dispose enumerator; return
```
Details:
- `BattleNetworkPacketType` (current metadata type index 586) has 10 members in declaration order: `Init, UpdateDiff, UpdateWhole, Notification, DebugShots, PhysicsDebug, DelayedResponse, AntiCheat, WaitForReady, SecurityViolation`. `TryRead...` checks the range, and the only compare in `TryReadSecurityViolationDetails...` is `byte == 9`; the 10th member (`SecurityViolation`, index 9) is the only packet type accepted.
- `0x180007ae0` is an IL2CPP generic/interface method dispatch stub in `.text` (looks up the target on the `IBinaryReadStream` vtable using the metadata slot in `rdx`, then invokes it with `r8 = stream`, `r9 = &out`, stack arg `0x100`); it is the bounded string read. It returns `bool`.
- The parsed string is stored into `EosAntiCheatModel.SecurityViolationDetails` at `+0x20`. If there is no matching dropped packet or the read fails, the field stays null/empty.

---

## 3. E-0503 end-to-end trigger path (server-driven)

### 3.1 Server disconnect code → `LastDisconnectReason = 403`

`Network.Connection.RoomConnection` (Network.dll, current RVAs):

| Method | Current RVA | Old dump RVA |
|---|---:|---:|
| `RoomConnection.ProcessPackets` | `0x04e17200` | (not separately shown in dump; likely inlined/old layout differs) |
| `RoomConnection.SaveDroppedRequestsBySecurityViolation` (new) | `0x04e17a60` | (new) |
| `RoomConnection.HandleLeftResponse` | `0x04e16c20` | – |
| `RoomConnection.TryParseLeftResponse` | `0x04e17de0` | – |
| `RoomConnection.Update` | `0x04e18080` | – |
| `RoomConnection.Disconnect` | `0x04e16b70` | – |

Disassembly excerpt from `RoomConnection.ProcessPackets` (`rdi` = parsed left/close response object from received server data; `rsi` = `RoomConnection`):

```
04e175f4  48 8b 4e 18           mov rcx, [rsi+0x18]         ; RoomConnectionInfo
04e175f8  48 85 c9              test rcx, rcx
04e175fb  0f 84 4c 04 00 00     je throw
04e17601  8b 47 18              mov eax, dword ptr [rdi+0x18] ; response/close code from the left response
04e17604  89 41 64              mov dword ptr [rcx+0x64], eax ; LastDisconnectReason = code
04e17607  81 7f 18 90 01 00 00  cmp dword ptr [rdi+0x18], 0x190  ; 400
04e1760e  74 09                 je 0x1804e17619
04e17610  81 7f 18 93 01 00 00  cmp dword ptr [rdi+0x18], 0x193  ; 403
04e17617  75 11                 jne 0x1804e1762a
04e17619  48 8b 46 18           mov rax, [rsi+0x18]
04e17626  44 88 60 28           mov byte ptr [rax+0x28], r12b ; RoomConnectionInfo.HasActualConnectData = false
04e1762a  81 7f 18 2d 01 00 00  cmp dword ptr [rdi+0x18], 0x12d  ; 301
04e17631  75 11                 jne 0x1804e17644
04e17633  48 8b 46 20           mov rax, [rsi+0x20]
04e17640  c6 40 11 01           mov byte ptr [rax+0x11], 1
...
04e17676  81 7f 18 93 01 00 00  cmp dword ptr [rdi+0x18], 0x193  ; 403 again
04e1767d  75 0a                 jne 0x1804e17689
04e1767f  33 d2                 xor edx, edx
04e17681  48 8b ce              mov rcx, rsi
04e17684  e8 d7 03 00 00        call 0x184e17a60            ; SaveDroppedRequestsBySecurityViolation(this, false)
```

`SaveDroppedRequestsBySecurityViolation` @ `0x4e17a60`:
- clears the ring buffer at `[rdi+0x18]+0x68` (list/array storage),
- enumerates `[rdi+0x30]` (the room connection's dropped-request collection) and appends each request into `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` (`RoomConnectionInfo+0x68`), which is the list read by `TryReadSecurityViolationDetailsFromDroppedRequests`.
- `RoomConnectionInfo` fields (current metadata, 17 fields): `... <IsProcessing>, <LastDisconnectReason> (+0x64), <DroppedRequestsBySecurityViolationDisconnect> (+0x68)`.

So `LastDisconnectReason == 403` is **written from the server's left/close response** (`[rdi+0x18]`), not by a client-side check. 403 also clears `HasActualConnectData` and triggers saving dropped requests.

### 3.2 Exact E-0503 conditions

Let `D = EosAntiCheatModel.SecurityViolationDetails` (string at `+0x20`), `R = RoomConnectionInfo.LastDisconnectReason`.

`SecurityViolationError.get_Code` returns **0x1F7 (E-0503)** iff:

1. `R == 0x193` (403) — otherwise `SecurityViolationCheckUpdater.Update` returns at `0x10e51b4` and creates no error; **and**
2. either:
   - `D` is null/empty after `TryReadSecurityViolationDetailsFromDroppedRequests` finds no dropped request whose first decoded `BattleNetworkPacketType` byte is `9` (SecurityViolation), or whose string read returns false; **or**
   - `D` is non-null but does not `StartsWith` any of the 10 TPM prefix strings and does not match any of the 3 TPM regexes.

If `D` matches a rule, `get_Code` returns a specific TPM code (`E-0510`, `E-0511`, ..., `E-0532`) instead of E-0503. The same details string also feeds `GetHeader` (`SecurityViolationDetailsRules.GetHeader` @ `0x911030`) via `GameErrorHandler.GetPreciseMessage` @ `0x10b2fxx/0x10b3068`.

### 3.3 Error display routing (`GameErrorHandler.ShowError` @ `0x10b3790`, old dump `0x10af1d0`)

`ShowError` is the funnel for all `StartGameError`s. Its only 7 `E8` callers in the current binary:

| Call site | Caller | Error family |
|---:|---|---|
| `0x01097205` | `Game.Game::FailStart` | startup errors |
| `0x010b417e` | `Game.Start.GameExceptionHandlersBinder::HandleExceptions` | unhandled exceptions |
| `0x010b452d` | `Game.Start.GameExceptionHandlersBinder::ResourceManagerExceptionHandler` | resource exceptions |
| `0x010b949c` | `Game.Start.StartGameProcessor::<Process>b__14_0` | **AntiCheatViolationError / AntiCheatGameFileViolationError (EOS callback)** |
| `0x010dc49e` | `Game.Network.ConnectionLostUpdater::Update` | ConnectionLostError |
| `0x010e51af` | `Game.Network.SecurityViolationCheckUpdater::Update` | **SecurityViolationError (E-0503 family)** |
| `0x010e998a` | `Game.Network.UserBanCheckUpdater::Update` | BanError |

Security-relevant type checks in `ShowError` (all compare the result's `Il2CppClass` against encoded type slots loaded from `.data`):

```
010b3a91  48 8b 15 48 28 10 07   mov rdx, [rip+0x7102848]   ; slot 0x1881b62e0 = SecurityViolationError
... type check ...
010b3ab9  4c 39 76 10            cmp qword ptr [rsi+0x10], r14  ; Details == null? (r14=0)
010b3abd  0f 85 db 01 00 00      jne 0x1810b3c9e            ; Details != null -> ShowExitScreen(result) @ 0x10b3df0
; Details == null -> load localized SecurityViolationReason, fall into ShowAntiCheatViolation
010b3b04  48 8b d6               mov rdx, rsi
010b3b07  48 8b cf               mov rcx, rdi
010b3b0a  e8 61 fb ff ff         call 0x1810b3670            ; ShowAntiCheatViolation(this, error, localizedReason, ...)

010b3b22  48 8b 15 df ff 0f 07   mov rdx, [rip+0x70fffdf]   ; slot 0x1881b3b08 = AntiCheatViolationError
... if match: LogError @ 0x10b3240, localized Violation reason, jmp ShowAntiCheatViolation
010b3b81  48 8b 15 e8 fd 0f 07   mov rdx, [rip+0x70ffde8]   ; slot 0x1881b3970 = AntiCheatGameFileViolationError
... if match: LogError, localized GameFileViolation reason, jmp ShowAntiCheatViolation
010b3be3  48 8b 15 16 07 10 07   mov rdx, [rip+0x7100716]   ; slot 0x1881b4300 (generic exit-screen error)
010b3c0f  48 8b 15 da 16 10 07   mov rdx, [rip+0x71016da]   ; slot 0x1881b52f0
010b3c68  48 8b 15 69 2e 10 07   mov rdx, [rip+0x7102e69]   ; slot 0x1881b6ad8
```

`ShowAntiCheatViolation` @ `0x10b3670` (old dump `0x10af090`) does the E-code formatting:

```
010b3723  48 85 ff              test rdi, rdi             ; result != null
010b3728  48 8b 17              mov rdx, [rdi]            ; result vtable
010b372e  4c 8b 82 98 01 00 00  mov r8, [rdx+0x198]       ; get_Code slot
010b3735  48 8b 92 a0 01 00 00  mov rdx, [rdx+0x1a0]
010b373c  41 ff d0              call r8                   ; virtual result.get_Code()
010b373f  33 d2                 xor edx, edx
010b3741  8b c8                 mov ecx, eax
010b3743  e8 b8 e5 85 ff        call 0x180911d00          ; StartGameErrorCodeUtils.ToDisplayText(code) -> "E-0503"
010b3748  48 8b 0d f9 db 16 07  mov rcx, [rip+0x716dbf9]  ; format string
010b374f  45 33 c9              xor r9d, r9d
010b3752  4c 8b c7              mov r8, rdi
010b3755  48 8b d0              mov rdx, rax
010b3758  e8 f3 2f ae 03        call 0x184b96750          ; String.Format(format, displayText)
010b375d  45 33 c9              xor r9d, r9d
010b3760  4c 8b c0              mov r8, rax
010b3763  48 8b d3              mov rdx, rbx
010b3766  48 8b cd              mov rcx, rbp
010b3769  e8 52 05 00 00        call 0x1810b3cc0          ; ShowExitScreen(localizedReason, formattedErrorText)
```

When `Details != null`, `ShowError` calls `ShowExitScreen(result)` @ `0x10b3df0`; that calls `BuildScreenText` @ `0x10b2c10` → `BuildLocalizedText` @ `0x10b2810` → `GetPreciseMessage` @ `0x10b2d50` (which branches on type slot `0x1881b62e0`, reads `Details`, calls `SecurityViolationDetailsRules.GetHeader` at `0x10b3068`) and calls `ToDisplayText` at `0x10b2b28`/`0x10b2b7c`. `BuildCopyText` (`0x10b27e4`) and `LogError` (`0x10b3532`) also call `ToDisplayText`. So E-0503 can be displayed either via `ShowAntiCheatViolation` (Details null) or `ShowExitScreen` (unrecognized non-null Details).

---

## 4. TPM / Secure Boot detail rules (`SecurityViolationDetailsRules`, new in current build)

`SecurityViolationDetailsRules..cctor` @ `0x911130` builds two static arrays held at `[class+0xB8][0]` (`_tpmDetails`, 10 elements `ValueTuple<string,int>`, stride 16) and `[class+0xB8][8]` (`_tpmRegexDetails`, 3 elements `ValueTuple<Regex,int>`, stride 16). It initializes 10 prefix strings, 3 regex strings (all via `il2cpp_codegen_initialize_runtime_metadata`), then fills array elements through the ICF-shared `ValueTuple<string,int>/.ctor` thunk at `0x180a31d50` (`rcx=&local`, `rdx=string/Regex`, `r8d=code`, `r9=shared-generic method-info slot`).

Decoding the string-literal metadata slots (kind `5`, index `(slotval>>1)&0x0FFFFFFF`) maps as follows.

### 4.1 Prefix table (`_tpmDetails`, checked with `String.StartsWith(details, prefix, Ordinal)` in this order)

| Order | Literal idx | Prefix string | `get_Code` result | Display |
|---:|---:|---|---:|---|
| 0 | 14496 | `TPM attestation failed: Unable to verify Secure boot` | 0x1FF (511) | E-0511 |
| 1 | 14493 | `TPM attestation failed: Boot validation failed` | 0x200 (512) | E-0512 |
| 2 | 14497 | `TPM attestation failed: Untrusted Secure Boot certificate used to verify a boot component` | 0x201 (513) | E-0513 |
| 3 | 14494 | `TPM attestation failed: SB variable authority` | 0x202 (514) | E-0514 |
| 4 | 14495 | `TPM attestation failed: TPM identity verification failed` | 0x209 (521) | E-0521 |
| 5 | 14500 | `TPM verification failed: Failed to verify EK certificate` | 0x20A (522) | E-0522 |
| 6 | 14501 | `TPM verification failed: Missing EkCert` | 0x20B (523) | E-0523 |
| 7 | 14499 | `TPM verification failed: Failed to load player's TPM certificate` | 0x20C (524) | E-0524 |
| 8 | 14502 | `TPM verification failed: Unable to communicate with tpm` | 0x213 (531) | E-0531 |
| 9 | 14498 | `TPM verification failed: Failed to create TPM challenge` | 0x214 (532) | E-0532 |

Call sites in `.cctor`: `0x91125e` (r8d=0x1ff), `0x9112ab` (0x200), `0x9112ec` (0x201), `0x91132d` (0x202), `0x91136e` (0x209), `0x9113af` (0x20a), `0x9113f0` (0x20b), `0x911437` (0x20c), `0x91147e` (0x213), `0x9114c5` (0x214).

### 4.2 Regex table (`_tpmRegexDetails`, checked with `new Regex(pattern, RegexOptions.IgnoreCase=1)` then `Regex.IsMatch(details)`)

| Order | Literal idx | Regex pattern (raw) | `get_Code` result | Display |
|---:|---:|---|---:|---|
| 0 | 20825 | `boot|\bSB\b` | 0x1FE (510) | E-0510 |
| 1 | 21372 | `cert|identity|\bEK\b` | 0x208 (520) | E-0520 |
| 2 | 21932 | `communicat|challenge` | 0x212 (530) | E-0530 |

Regex ctor calls: `0x911548` (pattern slot idx 20825, `r8d=1` IgnoreCase), `0x9115b5` (idx 21372), `0x911619` (idx 21932); tuple codes set at `0x911571` (`0x1fe`), `0x9115de` (`0x208`), `0x911642` (`0x212`).

`SecurityViolationDetailsRules.GetCode` @ `0x910ec0` is the non-inlined twin of the same logic (ends with `b8 f7 01 00 00` at `0x91100e`); `GetHeader` @ `0x911030` returns the matching prefix/header string for `GetPreciseMessage`.

**Interpretation:** E-0503 is the generic "security violation, no TPM sub-reason" code. Specific E-05xx variants are TPM attestation / Secure Boot / EK certificate failures reported by the server in a dropped `SecurityViolation` packet. Both are received from the server side; nothing in `GameAssembly.dll` performs a local TPM, boot, hash, module, or memory check to reach this error.

---

## 5. AntiCheatViolationError path (EOS AntiCheat / EasyAntiCheat_EOS callback)

### 5.1 Callback registration — `Game.Start.StartGameProcessor.<Process>d__14::MoveNext` @ `0x010bcf70`

```
010be499  48 8b 43 68              mov rax, [rbx+0x68]        ; EosGlobalModel / platform model
010be4a6  48 8b 48 68              mov rcx, [rax+0x68]
010be4b3  80 79 10 00              cmp byte ptr [rcx+0x10], 0 ; anti-cheat/platform availability gate
010be4b7  74 7b                    je 0x1810be534
010be4e8  4c 8b 70 20              mov r14, [rax+0x20]        ; AntiCheatClientInterface*
010be4ec  48 8b 0d 55 0f 16 07     mov rcx, [rip+0x7160f55]   ; delegate type slot
010be4f3  e8 f8 33 62 ff           call 0x1806e18f0           ; object_new
010be4f8  4c 8b f8                 mov r15, rax
010be4fb  45 33 c9                 xor r9d, r9d
010be4fe  4c 8b 05 83 cd 15 07     mov r8, [rip+0x715cd83]    ; method-info slot -> <Process>b__14_0
010be505  48 8b d3                 mov rdx, rbx               ; target = StartGameProcessor
010be508  48 8b c8                 mov rcx, rax
010be50b  e8 60 c4 f4 ff           call 0x18100a970           ; OnClientIntegrityViolatedCallback..ctor
010be510  4d 85 f6                 test r14, r14
010be513  0f 84 68 05 00 00        je throw
010be519  48 89 74 24 20           mov qword ptr [rsp+0x20], rsi
010be51e  4d 8b cf                 mov r9, r15                ; callback
010be521  45 33 c0                 xor r8d, r8d               ; clientData = null
010be524  48 8d 94 24 20 01 00 00  lea rdx, [rsp+0x120]       ; &notificationId
010be52c  49 8b ce                 mov rcx, r14               ; AntiCheatClientInterface*
010be52f  e8 cc 79 fc ff           call 0x181085f00           ; AntiCheatClientInterface::AddNotifyClientIntegrityViolated
```

- `0x181085f00` is the managed wrapper in `EpicOnlineServices.SDK.dll` around `EOS_AntiCheatClient_AddNotifyClientIntegrityViolated`.
- The callback delegate is constructed with target `StartGameProcessor` and the only matching lambda, `StartGameProcessor.<Process>b__14_0(OnClientIntegrityViolatedCallbackInfo)`.
- The EOS `AntiCheatClientInterface` instance comes from `EosGlobalModel` → `EosAntiCheatModel` / `EosPlatformInterfaces` (native `EOSSDK-Win64-Shipping.dll`; game ships `EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe`, i.e. EAC-EOS).

### 5.2 Callback body — `Game.Start.StartGameProcessor.<Process>b__14_0` @ `0x010b93b0`

```
010b93f7  8b 7e 08                 mov edi, dword ptr [rsi+8]  ; data.ViolationType (AntiCheatClientViolationType)
010b93fa  4c 8b 76 10              mov r14, [rsi+0x10]        ; data.ViolationMessage (Utf8String)
...
010b9411  e8 4a f6 f5 ff           call 0x181018a60           ; Utf8String::op_Implicit -> System.String message
010b9416  4c 8b f0                 mov r14, rax
...
010b9441  8d 4f ff                 lea ecx, [rdi-1]
010b9444  83 f9 05                 cmp ecx, 5
010b9447  76 24                    jbe 0x1810b946d            ; types 1..6 -> AntiCheatGameFileViolationError
010b9449  83 ff 07                 cmp edi, 7
010b944c  74 1f                    je 0x1810b946d             ; type 7     -> AntiCheatGameFileViolationError
010b944e  48 8b 0d b3 a6 0f 07     mov rcx, [rip+0x70fa6b3]   ; slot 0x1881b3b08 AntiCheatViolationError
010b9455  e8 96 84 62 ff           call 0x1806e18f0           ; object_new
010b945a  45 33 c0                 xor r8d, r8d
010b945d  49 8b d6                 mov rdx, r14               ; message
010b9460  48 8b c8                 mov rcx, rax
010b9463  48 8b f8                 mov rdi, rax
010b9466  e8 b5 1b 85 ff           call 0x18090b020           ; AntiCheatViolationError..ctor(string)
010b946b  eb 1d                    jmp 0x1810b948a
010b946d  48 8b 0d fc a4 0f 07     mov rcx, [rip+0x70fa4fc]   ; slot 0x1881b3970 AntiCheatGameFileViolationError
010b9474  e8 77 84 62 ff           call 0x1806e18f0           ; object_new
010b9479  45 33 c0                 xor r8d, r8d
010b947c  49 8b d6                 mov rdx, r14
010b947f  48 8b c8                 mov rcx, rax
010b9482  48 8b f8                 mov rdi, rax
010b9485  e8 96 1b 85 ff           call 0x18090b020           ; AntiCheatGameFileViolationError..ctor(string)
010b948a  48 85 ed                 test rbp, rbp              ; StartGameProcessor._gameErrorHandler
010b948d  0f 84 44 01 00 00        je throw
010b9493  45 33 c0                 xor r8d, r8d
010b9496  48 8b d7                 mov rdx, rdi
010b9499  48 8b cd                 mov rcx, rbp
010b949c  e8 ef a2 ff ff           call 0x1810b3790           ; GameErrorHandler.ShowError(error)
; --- follow-up: notify server, if room connection + feature flag present ---
010b94d8  48 8b 43 10              mov rax, [rbx+0x10]        ; _gameModel
010b94e5  48 8b 40 58              mov rax, [rax+0x58]
010b94f2  48 8b 40 28              mov rax, [rax+0x28]
010b94ff  80 78 60 00              cmp byte ptr [rax+0x60], 0 ; feature/room gate
010b9503  0f 84 99 00 00 00        je 0x1810b95a2
010b9509  4c 8b 43 38              mov r8, [rbx+0x38]         ; IRoomConnection
...
010b9527  48 8b 0d 92 a2 13 07     mov rcx, [rip+0x713a292]   ; slot: ClientIntegrityViolatedMessage
010b9536  45 33 c0                 xor r8d, r8d
010b9539  8b d7                    mov edx, edi               ; ViolationType
010b953b  48 8b c8                 mov rcx, rax
010b953e  48 8b f0                 mov rsi, rax
010b9541  e8 8a ba 95 03           call 0x184a14fd0           ; Models.Messages.EOS.ClientIntegrityViolatedMessage..ctor(int ViolationType)
...
010b959f  41 ff d1                 call r9                    ; virtual SendMessage(ClientIntegrityViolatedMessage)
```

`AntiCheatClientViolationType` (EpicOnlineServices.SDK.dll, 0-based enum, 16 values):
`Invalid=0, IntegrityCatalogNotFound=1, IntegrityCatalogError=2, IntegrityCatalogCertificateRevoked=3, IntegrityCatalogMissingMainExecutable=4, GameFileMismatch=5, RequiredGameFileNotFound=6, UnknownGameFileForbidden=7, SystemFileUntrusted=8, ForbiddenModuleLoaded=9, CorruptedMemory=10, ForbiddenToolDetected=11, InternalAntiCheatViolation=12, CorruptedNetworkMessageFlow=13, VirtualMachineNotAllowed=14, ForbiddenSystemConfiguration=15`.

So:
- ViolationType **1..7** (catalog / game file integrity family) → `AntiCheatGameFileViolationError(message)` (slot `0x1881b3970`) → `get_Code` 0x1FA → **E-0506**, shown with the GameFileViolation localized header.
- ViolationType **0 or 8..15** (system file, forbidden module/tool, corrupted memory, VM, etc.) → `AntiCheatViolationError(message)` (slot `0x1881b3b08`) → `get_Code` 0x1FA → **E-0506**, shown with the generic Violation header.
- `ShowError` routes both through `ShowAntiCheatViolation`, and the callback also sends `Models.Messages.EOS.ClientIntegrityViolatedMessage(violationType)` back through the room connection (server notification).

### 5.3 `CreateAntiCheatViolationError` / `SendViolationType` duplicates

- `StartGameProcessor.CreateAntiCheatViolationError` @ `0x010b8a20` has the exact same branch (`(type-1)<=5 || type==7` → slot `0x1881b3970`, else slot `0x1881b3b08`, ctor `0x90b020`) and `SendViolationType` @ `0x010b9190` is the extracted send-`ClientIntegrityViolatedMessage` block. Both have **0 direct `E8` callers** — they are inlined into `<Process>b__14_0`; they are the same path, not extra triggers.
- All slot refs for `0x1881b3b08`: Auth `Equals` (`0x90b629/0x90b643`), `<Clone>$` (`0x90b9d6/0x90b9e9`), `ShowError` (`0x10b37b8` init, `0x10b3b22` check), `CreateAntiCheatViolationError` (`0x10b8a44` init, `0x10b8a64` ctor), `<Process>b__14_0` (`0x10b942e` init, `0x10b944e` ctor). No other creator.
- All slot refs for `0x1881b3970`: Auth `Equals` (`0x90b249/0x90b263`), `<Clone>$` (`0x90b4e6/0x90b4f9`), `ShowError` (`0x10b37ac` init, `0x10b3b81` check), `CreateAntiCheatViolationError` (`0x10b8a38` init, `0x10b8a8f` ctor), `<Process>b__14_0` (`0x10b9422` init, `0x10b946d` ctor). No other creator.

No `EasyAntiCheat` string exists in `GameAssembly.dll`; PE imports contain no EAC/EOS DLL entry (the EOS SDK is invoked through managed P/Invoke to `EOSSDK-Win64-Shipping.dll`). The game directory does contain `ROB RUN_Data\Plugins\x86_64\EOSSDK-Win64-Shipping.dll` and `EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe`, so the detection originates in the native EOS/EAC runtime and reaches the managed game only via the EOS `OnClientIntegrityViolated` callback above.

---

## 6. `AntiCheatBattleUpdater` (Battle.dll) — no error path

Current RVAs (old dump RVAs differ; e.g. dump `Update` `0xd47950` vs current `0xd4db90`):

| Method | Current RVA |
|---|---:|
| `AntiCheatBattleUpdater.Update` | `0x00d4db90` |
| `AntiCheatBattleUpdater.BeginSession` | `0x00d4cf40` |
| `AntiCheatBattleUpdater.EndSession` | `0x00d4d2a0` |
| `AntiCheatBattleUpdater.OnMessageToServer` | `0x00d4d4d0` |
| `AntiCheatBattleUpdater.SendMessageToServer` | `0x00d4dac0` |
| `AntiCheatBattleUpdater.ResolveMessagesFromServer` | `0x00d4d880` |
| `AntiCheatBattleUpdater.ReceiveMessageFromServer` | `0x00d4d6d0` |
| `<>c__DisplayClass6_0.<BeginSession>b__0` (new) | `0x00d52de0` |

Behaviour (from call/operand scans):
- `Update` @ `0xd4db90`: reads `EosAntiCheatModel` at `[this+0x20]`; if `BeginSessionRequest` (`+0x18`) is set, clears it and calls `BeginSession` (`0xd4cf40`); if `SessionActive` (`+0x19`) is set, tail-calls `ResolveMessagesFromServer` (`0xd4d880`). No error creation, no `ShowError`.
- `BeginSession` @ `0xd4cf40`: creates a delegate / display class, calls `EosUtils.AddNotification` (`0x1091570`), checks `AntiCheatClientInterface.BeginSession` (`0x1086d20`); on failure logs via `Debug.LogError`/logger (not error handler). On success sets `EosAntiCheatModel.SessionActive` (`+0x19`) = 1. The display-class lambda `<BeginSession>b__0` @ `0xd52de0` calls `AntiCheatClientInterface.AddNotifyMessageToServer` (`0x10864b0` at call `0xd52e67`) to forward EOS anti-cheat client→server data.
- `EndSession` @ `0xd4d2a0`: `RemoveNotification` (`0x1091600`) + `AntiCheatClientInterface.EndSession` (`0x1086dc0`), logs only on failure.
- `OnMessageToServer` / `SendMessageToServer` / `ResolveMessagesFromServer` / `ReceiveMessageFromServer`: async state-machine forwarding of `Models.Messages.EOS.AntiCheatClientToServerMessage` / server messages via `IRoomConnection` and `AntiCheatClientInterface.ReceiveMessageFromServer` (`0x1087490`). None calls `ShowError`, `CreateAntiCheatViolationError`, or constructs any `*ViolationError`.
- `ShowError` caller scan confirms `AntiCheatBattleUpdater` never reaches `GameErrorHandler`.

---

## 7. Other related updaters / negative findings

- **`Game.Network.UserBanCheckUpdater.Update`** @ `0x010e9700` (old dump `0x10e3ed0`): checks `UserInitedModel` / ban metadata and eventually allocates `BanError` via slot `0x1881b3ca0` and ctor `0x90c0f0` (`call 0x10e9977`), then `ShowError` (`0x10e998a`). Not SecurityViolation, not E-0503, not AntiCheatViolation.
- **`ConnectionLostUpdater.Update`**: `ShowError` at `0x010dc49e`; unrelated `ConnectionLostError`.
- **`GameExceptionHandlersBinder.HandleExceptions` / `ResourceManagerExceptionHandler`** and **`Game.FailStart`**: `ShowError` callers for startup/unhandled exception error records, not security errors.
- **`StartGameProcessor` startup anti-cheat failures** (`AntiCheatInitializationFailed`, `AntiCheatModuleNotLoaded`) are separate `StartGameErrorCode` values and separate error objects; they do not produce `SecurityViolationError`, E-0503, `AntiCheatViolationError`, or E-0506. This report covers only the requested codes.
- **`SecurityViolationError.<Clone>$`** (`0x911a70`) / `AntiCheat*<Clone>$` are record clone helpers used when copying error records; they allocate using the same class slot but do not create a new semantic trigger.
- **`GameErrorHandler.GetPreciseMessage`** references the SecurityViolationError slot only to read `Details` and call `SecurityViolationDetailsRules.GetHeader` for the exit-screen text; it is display-only.
- **`RoomConnectionInfo.LastDisconnectReason`** read sites: `SecurityViolationCheckUpdater.Update` (`0x10e5148`) is the only security consumer found in `GameAssembly.dll`. The only write observed in the current build is `RoomConnection.ProcessPackets` `0x4e17604` from the parsed server left/close response (`[rdi+0x18]`).

---

## 8. Compact answer to the trigger question

**E-0503 is not a client-side integrity verdict.** It is the default code of `SecurityViolationError` when the client has been told by the server that the battle room ended with code **403** (`LastDisconnectReason == 0x193`) and there is no `EosAntiCheatModel.SecurityViolationDetails` string (or the string doesn't match the TPM/SecureBoot/EK regex/prefix rules). The details string, when present, comes from a dropped request frame of type `BattleNetworkPacketType.SecurityViolation` (byte `9`) parsed by `SecurityViolationCheckUpdater.TryReadSecurityViolationDetailsFromDroppedRequests`; that string then selects the specific E-0510..E-0532 TPM code. All of this is driven by server/replication data:
`server left/close code 403` → `RoomConnection.ProcessPackets` (`0x4e17604` store, `0x4e17684` `SaveDroppedRequestsBySecurityViolation`) → `SecurityViolationCheckUpdater.Update` (`0x10e5148` compare, `0x10e519c` ctor, `0x10e51af` `ShowError`) → `SecurityViolationError.get_Code` (`0x911ae0`) → `ToDisplayText` (`0x911d00`, `"E-{0:D4}"`) → `ShowExitScreen`/`ShowAntiCheatViolation`.

**AntiCheatViolation (E-0506) is the EOS/EAC callback path.** `StartGameProcessor.<Process>d__14::MoveNext` registers `AntiCheatClientInterface.AddNotifyClientIntegrityViolated` (`0x10be52f`) with `<Process>b__14_0` (`0x10b93b0`); when the native EOS AntiCheat / EasyAntiCheat_EOS runtime reports `OnClientIntegrityViolated`, the callback maps `ViolationType 1..7` to `AntiCheatGameFileViolationError` and all other types to `AntiCheatViolationError` (both `get_Code` = `0x1FA` → `E-0506`), calls `GameErrorHandler.ShowError` (`0x10b949c`), and optionally sends `ClientIntegrityViolatedMessage(violationType)` to the server.

---

## 9. Reproduction notes for the xref method

1. **Current method map:** parsed `global-metadata.dat` v39 header (each section entry is 12 bytes `offset,size,count`; strings at section 2, methods at section 5, typeDefinitions at 19, images at 20). `meta.pkl`-equivalent tuples: `typeDefs (namespace,name,methodStart,methodCount,...)`, `methods (name,declaringTypeIdx,token,...)`, `images (name,typeStart,typeCount,token)`. For each image, located its `Il2CppCodeGenModule` struct in `.rdata` by searching pointers to the image's module-name string, verified `[struct+8] == sum(methodCount for image types)`, read `methodPointers = [struct+0x10]`; `methodPointers[j]` plus `typeDefs[typeStart..].min(methodStart)+j` gives RVA → `DLL::Type::Method`. Result: 210 modules, 265,584 methods, 160,895 distinct RVAs.
2. **Class-slot decode:** metadata-usage slot cells in `.data` hold odd encoded qwords when uninitialized: `kind = v >> 29`, `index = (v >> 1) & 0x0FFFFFFF`. Kind 1 = `Il2CppType`/class (used before `il2cpp_codegen_object_new` @ `0x1806e18f0`), kind 5 = string literal (`literal = data[off[idx]:off[idx+1]]`, offsets table file `380`, data file `128400`), kind 6 = method info. The metadata-usage initializer is at `.text:0x6e1690` → `0x734ba0` → `0x6ece40` (jump table at `0x6ed084`).
3. **xref scans:** direct `E8 rel32` scanner over `.text` + `il2cpp` sections for ctor/get_Code targets; RIP-relative reference scan over the same sections using NumPy sliding 4-byte windows for `disp32 == target_va - (ins_end)` validated with capstone single-instruction decode, which produced the class-slot reference tables above.
4. **String literal extraction for rules:** for the `.cctor` at `0x911130`, each `lea rcx,[rip+disp]` target is a `.data` slot; decode odd qword kind 5 index, then read literal from metadata. This yielded the 10 TPM prefixes and 3 regexes with their code constants (`r8d` at each `0x180a31d50` tuple-ctor call).

No source, game or EAC files were modified; no process was launched.
