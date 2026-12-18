# 01 — `Game.Network.SecurityViolationCheckUpdater.Update` (installed GameAssembly.dll)

Analysis-only. Target binary (read, not modified):

- `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\GameAssembly.dll`
- Size `148,324,352` bytes, PE TimeDateStamp `0x6B1BFD8F` (2026-12-11), ImageBase `0x180000000`
- Sections used for code: `.text` (RVA `0x1000..0x7AB800`) and `il2cpp` (RVA `0x7AD000..0x671D74C`)
- Method boundaries below come from the PE `.pdata` RUNTIME_FUNCTION table (x64 unwind entries), not from any dump.

## 0. Important: the checked-in dump is from an older build

The prompt pointed at `dump\Game.dll.cs` (2026-11-27) and `Update` RVA `0x10DF870` / ctor `0x10DF8F0`.
Those addresses do **not** match the installed 2026-12-11 DLL:

- In the installed DLL, RVA `0x10DF870` is in the middle of `Game.Network.NetworkStateUpdater::NotInRegion()` (`0x10DF610..0x10DF7EA`, VA `0x1810DF610`). It is not a hot/cold split of `Update`; the bytes at `0x1810DF870` (`test rcx, rcx`) are ordinary mid-function bytes, and the jump back to `0x1810DF743` is the normal epilogue of `NotInRegion()`.
- The old dump lists only two fields (`_battleConnectionInfo @ 0x10`, `_gameErrorHandler @ 0x18`). The installed build has three fields (`_eosAntiCheatModel` was added at `0x18`, `_gameErrorHandler` moved to `0x20`).
- `src\offsets.h:37` (`SecurityViolationCheckUpdater_Update = 0x10E3480`) is also stale for the installed build. RVA `0x10E3480` is not a method start; it falls inside `Game.Network.RegionUserPartyModelUpdater::Update()` (`0x10E3330..0x10E376F`) at `+0x150`. The runtime hook in `eac_guard.cpp` uses `il2cpp::FindMethod` (metadata method pointer), so that path is still valid; the raw-RVA fallback / hard-coded value is not.

A dump of the **installed** DLL already existed read-only in the environment and matches `.pdata` exactly:

- `C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\dump.cs` (generated 2026-12-16 18:47)
- `SecurityViolationCheckUpdater` at dump line `1710980`, TypeDefIndex `29557`

Use that dump (or `.pdata` + metadata) for this build. All RVAs below are from the installed DLL.

## 1. Class layout and enclosing function cluster

`Game.Network.SecurityViolationCheckUpdater : IUpdater` (TypeDefIndex `29557`):

| Field | Offset | Type |
|---|---|---|
| `_battleConnectionInfo` | `0x10` | `GameStates.RoomConnectionInfo` |
| `_eosAntiCheatModel` | `0x18` | `Game.Global.EpicOnlineServices.EosAntiCheatModel` |
| `_gameErrorHandler` | `0x20` | `Game.Start.GameErrorHandler` |

Enclosing functions in the installed build (`.pdata` ranges; VA = RVA + `0x180000000`):

| RVA range | VA start | Size | Method |
|---|---|---|---|
| `0x10E49C0..0x10E4BE6` | `0x1810E49C0` | `0x226` | `Game.Network.RegionUserRequestReceiverUpdater::.ctor(...)` |
| `0x10E4BF0..0x10E4CCE` | `0x1810E4BF0` | `0xDE` | `Game.Network.ReplacedConnectionUpdater::Update()` |
| `0x10E4CD0..0x10E4EC6` | `0x1810E4CD0` | `0x1F6` | `Game.Network.ReplacedConnectionUpdater::.ctor(...)` |
| **`0x10E4ED0..0x10E510E`** | **`0x1810E4ED0`** | **`0x23E`** | **`SecurityViolationCheckUpdater::TryReadSecurityViolationDetailsFromDroppedRequests()`** |
| **`0x10E5110..0x10E51CA`** | **`0x1810E5110`** | **`0xBA`** | **`SecurityViolationCheckUpdater::Update()`** |
| **`0x10E51D0..0x10E5259`** | **`0x1810E51D0`** | **`0x89`** | **`SecurityViolationCheckUpdater::.ctor(GameModel, GameErrorHandler)`** |
| `0x10E5260..0x10E529B` | `0x1810E5260` | `0x3B` | `Game.Network.SendPlatformUpdater::IsRealmLifetimeEnded(...)` |
| `0x10E52E0..0x10E5383` | `0x1810E52E0` | `0xA3` | `Game.Network.SendPlatformUpdater::SetPlatform()` |
| `0x10E5390..0x10E55B7` | `0x1810E5390` | `0x227` | `Game.Network.SendPlatformUpdater::Update()` |
| `0x10E55C0..0x10E57C8` | `0x1810E55C0` | `0x208` | `Game.Network.SendPlatformUpdater::.ctor(...)` |

No hot/cold split: `Update`, `TryRead...`, and `.ctor` are each one contiguous `.pdata` function, sitting back-to-back in the `Game.Network` updater region around `0x10E4ED0..0x10E5259`.

## 2. `SecurityViolationCheckUpdater::Update` — RVA `0x10E5110`, VA `0x1810E5110`, Slot 4

Full control-flow logic (compiler-generated, 0xBA bytes):

```asm
1810E5110: 4053                push rbx
1810E5112: 4883ec20            sub  rsp, 0x20
1810E5116: 803d40c2590700      cmp  byte ptr [rip+0x759c240], 0      ; class-init guard
1810E511D: 488bd9              mov  rbx, rcx                         ; rbx = this
1810E5120: 7513                jne  0x1810E5135
1810E5122: 488d0db7110d07      lea  rcx, [rip+...]
1810E5129: e862c55fff          call 0x1806E1690                      ; il2cpp_codegen_initialize_runtime_metadata
1810E512E: c60528c2590701      mov  byte ptr [rip+...], 1
1810E5135: 488b4310            mov  rax, [rbx+0x10]                  ; _battleConnectionInfo
1810E5139: ...                 (save rsi/rdi)
1810E5143: 4885c0              test rax, rax
1810E5146: 747c                je   0x1810E51C4                      ; null -> NullReferenceException
1810E5148: 81786493010000      cmp  dword ptr [rax+0x64], 0x193      ; RoomConnectionInfo.LastDisconnectReason == 403
1810E514F: 7563                jne  0x1810E51B4                      ; not 403 -> return
1810E5151: 488b4b18            mov  rcx, [rbx+0x18]                  ; _eosAntiCheatModel
1810E5155: 4885c9              test rcx, rcx
1810E5158: 746a                je   0x1810E51C4
1810E515A: 488b4920            mov  rcx, [rcx+0x20]                  ; EosAntiCheatModel.SecurityViolationDetails
1810E515E: 33d2                xor  edx, edx
1810E5160: e81b2cab03          call 0x184B97D80                      ; System.String.IsNullOrEmpty(string)
1810E5165: 84c0                test al, al
1810E5167: 740a                je   0x1810E5173
1810E5169: 33d2                xor  edx, edx
1810E516B: 488bcb              mov  rcx, rbx
1810E516E: e85dfdffff          call 0x1810E4ED0                      ; TryReadSecurityViolationDetailsFromDroppedRequests()
1810E5173: 488b4318            mov  rax, [rbx+0x18]                  ; _eosAntiCheatModel
1810E5177: 4885c0              test rax, rax
1810E517A: 7448                je   0x1810E51C4
1810E517C: 488b7b20            mov  rdi, [rbx+0x20]                  ; _gameErrorHandler
1810E5180: 488b0d59110d07      mov  rcx, [rip+0x70D1159]             ; [RVA 0x81B62E0] SecurityViolationError TypeInfo slot
1810E5187: 488b5820            mov  rbx, [rax+0x20]                  ; SecurityViolationDetails
1810E518B: e860c75fff          call 0x1806E18F0                      ; il2cpp_codegen_object_new(SecurityViolationError)
1810E5190: 4533c0              xor  r8d, r8d
1810E5193: 488bd3              mov  rdx, rbx                          ; arg: string Details
1810E5196: 488bc8              mov  rcx, rax
1810E5199: 488bf0              mov  rsi, rax
1810E519C: e87f5e82ff          call 0x18090B020                      ; SecurityViolationError..ctor(string Details)  (ICF-shared)
1810E51A1: 4885ff              test rdi, rdi
1810E51A4: 741e                je   0x1810E51C4
1810E51A6: 4533c0              xor  r8d, r8d
1810E51A9: 488bd6              mov  rdx, rsi                          ; StartGameError result
1810E51AC: 488bcf              mov  rcx, rdi                          ; this
1810E51AF: e8dce5fcff          call 0x1810B3790                      ; GameErrorHandler.ShowError(StartGameError)
1810E51B4: ... pop/ret
1810E51C4: e877c75fff          call 0x1806E1940                      ; il2cpp_codegen_raise_null_reference_exception
```

Callees resolved against the installed dump:

- `0x184B97D80` → `System.String.IsNullOrEmpty(string)`
- `0x1810E4ED0` → `SecurityViolationCheckUpdater.TryReadSecurityViolationDetailsFromDroppedRequests()` (private, self)
- `0x1806E18F0` → IL2CPP runtime `il2cpp_codegen_object_new` (not a managed method; RVA below the first IL2CPP method at `0x7AD000`)
- `0x18090B020` → shared/ICF `StartGameError.SecurityViolationError..ctor(string Details)` (the same RVA is shared by several identical single-ref-arg ctors, e.g. `TriggerActionDescription.Sequence..ctor(TriggerActionDescription[])`; metadata usage at `0x81B62E0` proves the intended class at this call site)
- `0x1810B3790` → `Game.Start.GameErrorHandler.ShowError(StartGameError result)`
- `0x1806E1690` → IL2CPP `il2cpp_codegen_initialize_runtime_metadata`; `0x1806E1940` → `il2cpp_codegen_raise_null_reference_exception`

So `Update()` is an every-tick poll of one integer, and nothing else:

```
if (_battleConnectionInfo.LastDisconnectReason == DisconnectReasons.SecurityViolation /* 403 */) {
    if (string.IsNullOrEmpty(_eosAntiCheatModel.SecurityViolationDetails))
        TryReadSecurityViolationDetailsFromDroppedRequests();
    _gameErrorHandler.ShowError(new StartGameError.SecurityViolationError(_eosAntiCheatModel.SecurityViolationDetails));
}
```

There is **no client-side detection** in `Update`. It does not read `EosAntiCheatModel.BeginSessionRequest`, `SessionActive`, or EOS callbacks. Its only trigger is the integer `LastDisconnectReason` at `RoomConnectionInfo + 0x64`, which is populated from the network layer.

## 3. Constructor wiring — RVA `0x10E51D0`, VA `0x1810E51D0`

```asm
1810E51DF: 488bfa              mov  rdi, rdx                         ; GameModel model
1810E51E2: 498bf0              mov  rsi, r8                          ; GameErrorHandler gameErrorHandler
1810E51E5: 33d2                xor  edx, edx
1810E51E7: 488bd9              mov  rbx, rcx                         ; this
1810E51EA: e891106dff          call 0x1807B6280                      ; ret-only ICF stub (empty base .ctor/dispose slot)
...
1810E51F4: 488b5758            mov  rdx, [rdi+0x58]                  ; model.ConnectionState        (GameModel+0x58)
1810E51FD: 488b5230            mov  rdx, [rdx+0x30]                  ; ConnectionState.BattleConnectionInfo (+0x30)
1810E5201: 488d4b10            lea  rcx, [rbx+0x10]
1810E5205: 48895310            mov  [rbx+0x10], rdx                  ; this._battleConnectionInfo
1810E5209: e8b2b75fff          call 0x1806E09C0                      ; il2cpp_gc_wbarrier_set_field
1810E520E: 488b5730            mov  rdx, [rdi+0x30]                  ; model.GlobalModel           (GameModel+0x30)
1810E5217: 488b92a0030000      mov  rdx, [rdx+0x3A0]                 ; GlobalModel.EosGlobalModel  (+0x3A0)
1810E5223: 488b5228            mov  rdx, [rdx+0x28]                  ; EosGlobalModel.AntiCheatModel (+0x28)
1810E5227: 488d4b18            lea  rcx, [rbx+0x18]
1810E522B: 48895318            mov  [rbx+0x18], rdx                  ; this._eosAntiCheatModel
1810E522F: e88cb75fff          call 0x1806E09C0                      ; wbarrier
1810E5234: 488d4b20            lea  rcx, [rbx+0x20]
1810E5238: 48897320            mov  [rbx+0x20], rsi                  ; this._gameErrorHandler
1810E524E: e96db75fff          jmp  0x1806E09C0                      ; tail wbarrier
```

Type confirmation from the installed dump:

- `GameModel.ConnectionState` @ `0x58`, `ConnectionState.BattleConnectionInfo` @ `0x30` (`RoomConnectionInfo`)
- `GameModel.GlobalModel` @ `0x30`, `GlobalModel.EosGlobalModel` @ `0x3A0`, `EosGlobalModel.AntiCheatModel` @ `0x28` (`EosAntiCheatModel`)
- `RoomConnectionInfo` fields of interest: `HasActualConnectData @ 0x28` (bool), `LastDisconnectReason @ 0x64` (int), `DroppedRequestsBySecurityViolationDisconnect @ 0x68` (`List<byte[]>`)
- `EosAntiCheatModel` fields: `ServerToClientMessages @ 0x10` (`Queue<byte[]>`), `BeginSessionRequest @ 0x18`, `SessionActive @ 0x19`, `SecurityViolationDetails @ 0x20` (`string`)

## 4. `TryReadSecurityViolationDetailsFromDroppedRequests` — RVA `0x10E4ED0`, VA `0x1810E4ED0`

Recovered logic and the key annotated instructions:

1. `this._battleConnectionInfo` (`[rsi+0x10]`, `0x1810E4F6F`) must be non-null, then `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` (`List<byte[]>`, field `0x68`, read at `0x1810E4F7C`) must be non-null.
2. `List<byte[]>.GetEnumerator` (`0x1821FD4A0`, generic-shared) at `0x1810E4F95`; loop calls `List<byte[]>.Enumerator.MoveNext` (`0x18188A0` / thunk `0x1819188A0`) at `0x1810E4FDF`. It is a normal `foreach` over each dropped raw request `byte[]`.
3. For each `byte[]`:
   - `Memory<byte>.op_Implicit(byte[])` (`0x182538110`, out Memory<byte> on stack) at `0x1810E5000`.
   - `il2cpp_codegen_object_new` (`0x1806E18F0`) + `BinaryReadStream..ctor(ReadOnlyMemory<byte> buffer)` (`0x183811630`) at `0x1810E5011..0x1810E502A` — wraps the raw request in a read stream.
   - `BattleNetworkPacketExtensions.TryReadBattleNetworkPacketType(IBinaryReadStream stream, out BattleNetworkPacketType)` (`0x1844AC6E0`) at `0x1810E503D`; result byte is at `[rsp+0xB0]`.
   - `cmp byte ptr [rsp+0xB0], 9` at `0x1810E5046` — `9 = BattleNetworkPacketType.SecurityViolation` (installed dump line 18392; enum: `AntiCheat = 7`, `WaitForReady = 8`, `SecurityViolation = 9`). Non-9 packets are skipped.
   - On 9: interface dispatch thunk `0x180007AE0` at `0x1810E5078` invokes `IBinaryReadStream.TryReadString(out string value, int maxLength)` with slot index `0xD` (13) and `maxLength = 0x100` (256 = `EOSSecurityViolationDetailsLength`, constant visible at dump line 66262 / old dump line 19923x).
   - If that returns true: stores the resulting string into `this._eosAntiCheatModel.SecurityViolationDetails` (`[rsi+0x18]` object, `[rcx+0x20]` field, at `0x1810E5085..0x1810E509E` via `il2cpp_gc_wbarrier_set_field`), then `break`s out of the enumeration.
4. Finally disposes the enumerator via `0x1807B6280` (ICF `ret` stub used as `IDisposable.Dispose`) and returns.

In short: it scans the raw requests that were dropped when the server cut the connection, finds the `BattleNetworkPacketType.SecurityViolation` (type 9) packet, reads the server-supplied details string (max 256), caches it in `EosAntiCheatModel.SecurityViolationDetails`, and lets `Update` pass it to `StartGameError.SecurityViolationError`.

## 5. Where the 403 flag comes from (server/transport, not a local check)

Constants (`Models.Utils.DisconnectReasons`, installed dump line ~303):

```
Replaced                              = 301
BattlePlayerLeft                      = 400
BattleReplicationNoAckBufferLimit     = 401
Banned                                = 402
SecurityViolation                     = 403
```

Path into `LastDisconnectReason`:

1. `Framework.Network.Client.NetworkPeer.NetworkPeer::TryGetPacket(TransportPeerPacket, out NetworkPeerPacket)` — RVA `0x386F790` (chunk `0x386F93E..0x386FA54`). It reads the transport packet's reason (`[rdi+0x18]` at `0x18386F8F4`) and, when the queue is drained, creates `NetworkPeerPacket.DisconnectedNetworkPeerPacket(Ts, Reason)`:
   ```asm
   18386FA1F: mov  rcx, [rip+0x49E37D2]  ; [RVA 0x82531F8] DisconnectedNetworkPeerPacket TypeInfo
   18386FA26: call 0x1806E18F0           ; il2cpp_codegen_object_new
   18386FA33: mov  [rax+0x10], r15      ; Ts
   18386FA37: mov  dword ptr [rax+0x18], ebp ; Reason (from transport packet)
   ```
   TypeInfo slot `0x82531F8` resolves in `script.json` to `Framework.Network.Client.NetworkPeer.NetworkPeerPacket.DisconnectedNetworkPeerPacket_TypeInfo`.
2. `Network.Connection.RoomConnection::ProcessPackets()` — RVA `0x4E17200` (chunks up to `0x4E17A5F`). It dequeues peer packets and type-checks them against TypeInfo slots `0x82531F8` (`DisconnectedNetworkPeerPacket`), `0x8253398` (`ReceivedNetworkPeerPacket`), `0x8253538` (`UnreliableReceivedNetworkPeerPacket`). For `DisconnectedNetworkPeerPacket`:
   ```asm
   184E17601: 8b4718              mov  eax, dword ptr [rdi+0x18]        ; DisconnectedNetworkPeerPacket.Reason
   184E17604: 894164              mov  dword ptr [rcx+0x64], eax        ; RoomConnectionInfo.LastDisconnectReason
   184E17607: 817f1890010000      cmp  dword ptr [rdi+0x18], 0x190      ; 400 BattlePlayerLeft
   184E1760E: 7409                je   0x184E17619
   184E17610: 817f1893010000      cmp  dword ptr [rdi+0x18], 0x193      ; 403 SecurityViolation
   184E17617: 7511                jne  0x184E1762A
   184E17619: 488b4618            mov  rax, [rsi+0x18]                  ; RoomConnectionInfo
   184E17626: 44886028            mov  byte ptr [rax+0x28], r12b        ; HasActualConnectData = false
   184E1762A: 817f182d010000      cmp  dword ptr [rdi+0x18], 0x12D      ; 301 Replaced
   184E17631: 7511                jne  0x184E17644
   184E17633: 488b4620            mov  rax, [rsi+0x20]                  ; ConnectionState
   184E17640: c6401101            mov  byte ptr [rax+0x11], 1           ; IsReplaced = true
   ...
   184E17676: 817f1893010000      cmp  dword ptr [rdi+0x18], 0x193      ; 403?
   184E1767D: 750a                jne  0x184E17689
   184E1767F: 33d2                xor  edx, edx
   184E17681: 488bce              mov  rcx, rsi
   184E17684: e8d7030000          call 0x184E17A60                       ; SaveDroppedRequestsBySecurityViolation()
   ```
3. `RoomConnection::SaveDroppedRequestsBySecurityViolation()` — RVA `0x4E17A60`. Iterates `RoomConnection._receivedRequests` (`Queue<ValueTuple<byte[], long>>` at `+0x30`), appends each raw `byte[]` (`[rsp+0x38]`) into `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` (`List<byte[]>`, field `0x68`), using `Queue.GetEnumerator` (`0x181900740`), `ValueTuple<byte[],long>..ctor` / `List.Add` helpers. That list is exactly what `TryReadSecurityViolationDetailsFromDroppedRequests` later scans.

Therefore `LastDisconnectReason == 403` is a **server/transport-issued disconnect reason** (`DisconnectedNetworkPeerPacket.Reason == 403`), not a local anti-cheat verdict computed by this updater. The server sends disconnect 403, `RoomConnection.ProcessPackets` mirrors it into `RoomConnectionInfo.LastDisconnectReason`, and `SecurityViolationCheckUpdater.Update` turns it into a `StartGameError.SecurityViolationError` on the next updater tick.

## 6. How that becomes `E-0503`

- `StartGameErrorCode.SecurityViolation = 503` (installed dump line ~1999269, enum `Game.Start.StartGameErrorCode`).
- `StartGameError.SecurityViolationError` holds `Details` at `0x10`, overrides `get_Code()` at RVA `0x911AE0`:
  - `Details == null` → `mov eax, 0x1F7` (503) and return.
  - otherwise it executes the inlined `SecurityViolationDetailsRules.GetCode(details)` logic (RVA `0x910EC0`): linear scan of `_tpmDetails` with `string.StartsWith(..., StringComparison.Ordinal /*4*/)`; if no prefix matches, linear scan of `_tpmRegexDetails` with `Regex.IsMatch(input)`; if nothing matches, return `0x1F7` (503).
  - `SecurityViolationDetailsRules.GetHeader(details)` — RVA `0x911030` — is called from `GameErrorHandler.GetPreciseMessage` at `0x1810B3068` for detailed messages.
- `StartGameErrorCodeUtils.ToDisplayText(code)` — RVA `0x911D00`, VA `0x180911D00` — calls `System.String.Format(string format, object arg0)` (`0x184B964A0`) with format literal `"E-{0:D4}"` (confirmed in `stringliteral.json`). `503` formatted as `D4` → `E-0503`.
- Callers of `ToDisplayText`:
  - `GameErrorHandler.BuildCopyText` (`0x10B27A0`; call at `0x1810B27E4`, after virtual `StartGameError.get_Code()`)
  - `GameErrorHandler.BuildLocalizedText` (`0x10B2810`; calls at `0x10B2B28`, `0x10B2B7C`)
  - `GameErrorHandler.LogError`/`ShowAntiCheatViolation` (`0x10B3532`, `0x10B3743`)
  - `GameErrorHandler.ShowExitScreen(StartGameError)` (`0x10B3E4C`)
- `GameErrorHandler.ShowError(StartGameError)` — RVA `0x10B3790`, VA `0x1810B3790` — has a dedicated dispatch branch for `StartGameError.SecurityViolationError` (compares result's class against TypeInfo slot `0x81B62E0`, at `0x1810B3A91..0x1810B3AB7`), then routes into `ShowAntiCheatViolation` / exit screen handling and error text formatting. Other branches handle `AntiCheatViolationError` (`0x81B3B08`), `BanError` (`0x81B3CA0`), etc.

So the concrete chain for the observed error is:

```
server/transport DisconnectedNetworkPeerPacket.Reason = 403
  -> RoomConnection.ProcessPackets: RoomConnectionInfo.LastDisconnectReason = 403,
     HasActualConnectData = false, SaveDroppedRequestsBySecurityViolation()
  -> (next frame) SecurityViolationCheckUpdater.Update sees [RoomConnectionInfo+0x64] == 0x193
  -> if EosAntiCheatModel.SecurityViolationDetails empty:
        TryReadSecurityViolationDetailsFromDroppedRequests()
        scans dropped raw requests for BattleNetworkPacketType.SecurityViolation (9),
        reads string via IBinaryReadStream.TryReadString(maxLength=256)
        into EosAntiCheatModel.SecurityViolationDetails
  -> new StartGameError.SecurityViolationError(details)
  -> GameErrorHandler.ShowError -> codes 503 / E-0503 (or a mapped TPM/specific code if Details matches the rules table)
```

## 7. Could a client-side patch suppress it?

Yes for the local error/reporting effect; no for the server-side disconnect itself.

Suppression points, cheapest first:

1. **No-op `Update` itself** — patch entry `0x10E5110` to `C3` (`ret`) or detour it. If callers use the `IUpdater` interface slot (`Update` is `Slot: 4` in the dump; `eac_guard.cpp` patches `secCls`/`IUpdater` interface slot), also patch the interface/vtable slot or use `il2cpp::SetMethodPointer`, because the runtime can call through the interface dispatch table. The repo already contains this exact hook: `src/eac_guard.cpp:139` (`Hook_SecurityViolationCheckUpdate` returns early when `g_cfg.guardSecurityViolation`), installed at `src/eac_guard.cpp:216..229` via `il2cpp::FindMethod(secCls, "Update", 0)` + `PatchClassInterfaceSlot(...)`. That only silences the E-0503 path; it does not change the fact that the room has been disconnected.
2. **Clear the data flag before the updater runs** — write `0` to `RoomConnectionInfo.LastDisconnectReason` (`ConnectionState.BattleConnectionInfo + 0x64`), e.g. from a `RoomConnection.ProcessPackets` hook after the copy at `0x184E17604`, or from a pre-update hook. Also suppresses the `ShowError` branch without touching code bytes. Note `ProcessPackets` uses the reason again at `0x184E17676` to decide whether to save dropped requests, so clearing too early only skips saving details (fine if the goal is just to hide the error).
3. **Intercept the consumer** — detour `GameErrorHandler.ShowError` (`0x10B3790`) to ignore `SecurityViolationError`, or patch `SecurityViolationError..ctor`/`get_Code`. This leaves the rest of error handling intact and only drops the security-violation UI; it does not need to know the class layout if it checks the type or simply filters by `StartGameError.SecurityViolationError` TypeInfo (`0x81B62E0`).
4. **Patch the transport/room layer** — prevent `RoomConnection.ProcessPackets` from writing 403 (`0x184E17604`) or neutralize the `DisconnectedNetworkPeerPacket.Reason` before it reaches `LastDisconnectReason`. Still just presentation-level suppression: the network peer/session is already torn down by the disconnect packet.

What suppression does **not** do:

- It does not undo the server-side 403 or restore the severed `INetworkPeer` connection. `HasActualConnectData` is set false and the peer has emitted `DisconnectedNetworkPeerPacket`; the battle/room is gone regardless of whether the updater shows an error.
- It does not bypass server-side anti-cheat, EOS anti-cheat (`OnClientIntegrityViolated` callback / `StartGameProcessor.SendViolationType`), or any ban. It only hides the local `E-0503` error screen/copy/log path fed by `GameErrorHandler`.
- Because `Update` reads `_eosAntiCheatModel.SecurityViolationDetails` directly before constructing `SecurityViolationError`, patching only the error-display text is not enough; the trigger watch (`LastDisconnectReason == 0x193`) is in `Update` and the dropped-request parser is in `TryReadSecurityViolationDetailsFromDroppedRequests` (`0x10E4ED0`). Both are plain IL2CPP methods, so either the method pointer/vtable entry, the `RoomConnectionInfo+0x64` field, or `ShowError` can be intercepted without touching EAC files.

### Reference installer note

For the installed build the live values are:

- `SecurityViolationCheckUpdater.Update` = **RVA `0x10E5110`** / VA `0x1810E5110`
- `SecurityViolationCheckUpdater.ctor` = RVA `0x10E51D0` / VA `0x1810E51D0`
- `SecurityViolationCheckUpdater.TryReadSecurityViolationDetailsFromDroppedRequests` = RVA `0x10E4ED0` / VA `0x1810E4ED0`
- `RoomConnectionInfo.LastDisconnectReason` = offset `0x64` (value `0x193` = 403)
- `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` = offset `0x68`
- `EosAntiCheatModel.SecurityViolationDetails` = offset `0x20`
- `SecurityViolationCheckUpdater._eosAntiCheatModel` = offset `0x18`; `_gameErrorHandler` = offset `0x20`
- `GameErrorHandler.ShowError` = RVA `0x10B3790` / VA `0x1810B3790`
- `StartGameError.SecurityViolationError` TypeInfo slot = RVA `0x81B62E0`; `get_Code` = RVA `0x911AE0`
- `StartGameErrorCodeUtils.ToDisplayText` = RVA `0x911D00`; format string `"E-{0:D4}"`
