# AntiCheatBattleUpdater / EOS AntiCheatClient — reverse engineering notes

Target: `Game.Battle.AntiCheat.AntiCheatBattleUpdater` in
`C:\Program Files (x86)\Steam\steamapps\common\Rob Run\GameAssembly.dll`
(image base `0x180000000`). Analysis only; source/game/EAC files untouched.

## 0. Build note — the RVAs in `dump\Battle.dll.cs` are stale

`dump\Battle.dll.cs` (27 Nov 2026) is older than the installed `GameAssembly.dll`
(11 Dec 2026). The RVAs printed there land inside unrelated functions in the
current binary. Current metadata (`global-metadata.dat` v39 + installed
`GameAssembly.dll`) resolves `AntiCheatBattleUpdater` to the RVAs below. All
annotations in this document use the **current-build RVAs**; the old dump RVA is
shown in the mapping table below for cross-reference.

| Method | Old dump RVA | Current RVA | Notes |
|---|---:|---:|---|
| `.ctor` | `0xD479A0` | `0xD4DBE0` | registers `EndSession` with `IRegisterDisposable` |
| `Update` | `0xD47950` | `0xD4DB90` | drains flags / queue |
| `BeginSession` | `0xD46D20` | `0xD4CF40` | cold fragments at `0xD4D131`, `0xD4D1E5`, `0xD4D294` |
| `EndSession` | `0xD47080` | `0xD4D2A0` | registered dispose action |
| `OnMessageToServer` | `0xD47290` | `0xD4D4D0` | managed callback from EOS SDK |
| `SendMessageToServer` | `0xD47880` | `0xD4DAC0` | async state-machine starter |
| `<SendMessageToServer>d__9.MoveNext` | `0xD51B10` | `0xD52A10` | actual network send + await |
| `ResolveMessagesFromServer` | `0xD47640` | `0xD4D880` | drains queue into EOS |
| `ReceiveMessageFromServer` | `0xD47490` | `0xD4D6D0` | duplicate/uncalled helper |
| `<BeginSession>b__0` | `0xD52100` | `0xD52DE0` | `Func<ulong>` subscribe lambda |

Note: `src\offsets.h` lines 40-41 contain `AntiCheatBattleUpdater_Update = 0x0D4E0C0`
and `AntiCheatBattleUpdater_BeginSession = 0x0D4D490`; those are stale as well
(in the installed DLL `0x0D4E0C0` lies inside unrelated function `0xD4E0B0`, and
`0x0D4D490` lies inside the current `EndSession` function that starts at
`0xD4D2A0`) and were left untouched.

## 1. Managed object layout (current build)

### `Game.Battle.AntiCheat.AntiCheatBattleUpdater` (TypeDefIndex 9556)

| Offset | Field |
|---:|---|
| `0x10` | `EosGlobalModel _eosGlobalModel` |
| `0x18` | `IRoomConnection _battleRoomConnection` |
| `0x20` | `EosAntiCheatModel _antiCheatModel` |
| `0x28` | `ulong _messageToServerNotificationId` |

`DisplayClass6_0` (closure for `BeginSession`): `0x10 = AntiCheatClientInterface antiCheatClientInterface`, `0x18 = AntiCheatBattleUpdater <>4__this`.

`<SendMessageToServer>d__9` layout as used by native code: `0x00 = int state`, `0x08 = AsyncVoidMethodBuilder`, `0x28 = AntiCheatBattleUpdater <>4__this`, `0x30 = byte[] data`, `0x38 = object awaiter`.

### `Game.Global.EpicOnlineServices.EosAntiCheatModel` (TypeDefIndex 10815)

| Offset | Field | Meaning |
|---:|---|---|
| `0x10` | `Queue<byte[]> ServerToClientMessages` | raw EOS server payloads queued by battle packet reader |
| `0x18` | `bool BeginSessionRequest` | set when a new battle session wants EOS anti-cheat started |
| `0x19` | `bool SessionActive` | set only after `EOS_AntiCheatClient_BeginSession` returns `EOS_Success` |
| `0x20` | `string SecurityViolationDetails` | added in current build; server security violation text |

### `Game.Global.EpicOnlineServices.EosGlobalModel` (TypeDefIndex 10816)

| Offset | Field | Meaning |
|---:|---|---|
| `0x10` | `bool HasAntiCheat` | gates EOS anti-cheat init, integrity callback, and `AntiCheatBattleUpdater` creation |
| `0x11` | `bool HasVoiceChat` | unrelated |
| `0x12` | `bool IsServerServiceUnavailable` | current build backing field |
| `0x14` | `AntiCheatCommonClientSystemConfig SystemConfig` | written by `EosInitializer` from EOS `GetSystemConfig` |
| `0x18` | `EosUserToken UserToken` | contains `IdToken.ProductUserId` at `+0x10` |
| `0x20` | `EosPlatformInterfaces PlatformInterfaces` | `+0x20` is `AntiCheatClientInterface AnticheatInterface` |
| `0x28` | `EosAntiCheatModel AntiCheatModel` | shared anti-cheat state object |

`EosPlatformInterfaces` (`0x10` Instance, `0x18` ConnectInterface, `0x20`
AnticheatInterface, `0x28` RtcInterface, `0x30` AudioInterface).
`EosPlatformInterfaces.Set` (`0x35B72F0`) calls `GetAntiCheatClientInterface`
(managed wrapper `0x1039080`) and stores it at `+0x20` (`0x35B7331`-`0x35B733A`).

## 2. Construction and lifecycle

### `BattleUpdater` integration

`BattleUpdater..ctor` (`0xA4FF30`) creates `AntiCheatBattleUpdater` only when
`GlobalModel.EosGlobalModel.HasAntiCheat` (`+0x10`) is non-zero:

- gate: `0xA57D55` loads `[globalModel + 0x3A0]` (EosGlobalModel), `0xA57D65` tests byte `+0x10`; if zero jumps over creation.
- args: `0xA57D8A` loads EosGlobalModel; `0xA57DA7`-`0xA57DB3` calls `IRoomConnections.Battle` (interface slot `2`); `0xA57DDD` calls `AntiCheatBattleUpdater..ctor`.
- stored in `BattleUpdater._antiCheatUpdater` at `+0x3C8` (`0xA57DE2`-`0xA57DE9`).

### `.ctor` `0xD4DBE0`

- `0xD4DC3E`: `this + 0x10 = eosGlobalModel`.
- `0xD4DC4E`: `this + 0x18 = battleRoomConnection`.
- `0xD4DC63`-`0xD4DC6B`: `this + 0x20 = [eosGlobalModel + 0x28]` (`AntiCheatModel`).
- `0xD4DC74`-`0xD4DC93`: allocates `Action` bound to `this.EndSession` (`0xD4D2A0`).
- `0xD4DC9D`-`0xD4DCC3`: calls `IRegisterDisposable.Register(Action)` (interface slot 1; generic dispatch helper `0x180003110`).
- No EOS calls happen in the constructor. `EndSession` runs when the registered disposable is disposed (battle teardown).

### `Update` `0xD4DB90`

Runs every updater tick:

1. `0xD4DB96`-`0xD4DBAA`: if `_antiCheatModel.BeginSessionRequest != 0`, clear it to `0` and call `BeginSession()` (`0xD4CF40`).
2. `0xD4DBB3`-`0xD4DBCC`: if `_antiCheatModel.SessionActive != 0`, tail-jump `ResolveMessagesFromServer()` (`0xD4D880`).
3. Null `_antiCheatModel` is a null-check throw (`0x6E1940`).

### When `BeginSessionRequest` is set

`Game.Network.BattleReadyForInitUpdater.ReadyForInit` state-machine `MoveNext`
(`0x10E7300`) sends/receives `ReadyForInitMessage`. On the success path:

- `0x10E744D`-`0x10E745E`: reads `_eosAntiCheatModel.SessionActive` (`+0x19`) into local `isReconnectToActiveSession` (`[rdi+0x30]`).
- `0x10E7892`-`0x10E78A6`: `BeginSessionRequest = (isReconnectToActiveSession == 0)`:
  `cmp byte [rdi+0x30],0; sete al; mov [rdx+0x18], al`.
- So a fresh battle session requests EOS BeginSession; a reconnect to a session already marked active does not.

The caller `BattleReadyForInitUpdater.Update` (`0x10DA0D0`) waits for the
battle room to be authorized/initialized and not in loading/intro before
starting `ReadyForInit` (`0x10DA333`-`0x10DA3BA`).

## 3. Session start — `BeginSession` `0xD4CF40`

Exact flow:

1. **Build closure + resolve interface.**
   - `0xD4CFD5`-`0xD4D003`: allocates `<>c__DisplayClass6_0` (`0x7AD710` trivial ctor).
   - `0xD4D00C`-`0xD4D017`: `closure + 0x18 = this`.
   - `0xD4D01C`-`0xD4D042`: walks `eosGlobalModel (+0x10)` -> `PlatformInterfaces (+0x20)` -> `AnticheatInterface (+0x20)` and stores it at `closure + 0x10`.
   - `0xD4D047`-`0xD4D057`: `AntiCheatClientInterface.op_Equality(interface, null)` (`0x181005420`). If null, jumps to the common return `0xD4D1E5` silently (no log, no retry; `BeginSessionRequest` was already cleared by `Update`).

2. **Subscribe `OnMessageToServer` notification.**
   - `0xD4D05D`-`0xD4D07C`: allocates `Func<ulong>` delegate targeting the closure, method `AntiCheatBattleUpdater.<>c__DisplayClass6_0.<BeginSession>b__0` (`0xD52DE0`).
   - `0xD4D081`-`0xD4D08B`: `EosUtils.AddNotification(ref this._messageToServerNotificationId /* +0x28 */, Func<ulong>)` at `0x181091570`.
   - `EosUtils.AddNotification` (`0x1091570`): if `*notificationId == 0`, invokes the `Func<ulong>` (`0x1091593`) and stores the returned notification id into `*notificationId`; if already non-zero it does nothing.
   - `b__0` (`0xD52DE0`): allocates `OnMessageToServerCallback` bound to `AntiCheatBattleUpdater.OnMessageToServer` (`0xD4D4D0`), prepares an empty `AddNotifyMessageToServerOptions`, and calls `AntiCheatClientInterface.AddNotifyMessageToServer(ref options, clientData=null, notificationFn)` (`0x1810864B0`).
   - The SDK wrapper (`0x10864B0`) null-checks `notificationFn`, converts options (API version `ADDNOTIFYMESSAGETOSERVER_API_LATEST = 1`), pins/wraps the managed delegate, creates the static native trampoline `OnMessageToServerCallbackInternalImplementation.EntryPoint` (`0x108A910`), and calls native binding `EOS_AntiCheatClient_AddNotifyMessageToServer` (`0x180FEA060`).
   - Native callback contract: `OnMessageToServerCallbackInfoInternal { m_ClientData @0, m_MessageData @8, m_MessageDataSizeBytes @0x10 }` is converted to `OnMessageToServerCallbackInfo { ClientData @0, ArraySegment<byte> MessageData @8 }`.

3. **Validate subscription.**
   - `0xD4D090`-`0xD4D095`: if `this + 0x28` (notification id) is `0`, jump to error path `0xD4D1F5`:
     - `0xD4D1F5`-`0xD4D27E`: logs CustomLogger error (`ecx=2`) string literal **`AntiCheat AddNotifyMessageToServer failed`**.
     - Does **not** call EOS `BeginSession`; `SessionActive` stays `false`.

4. **Build `BeginSessionOptions` and call EOS.**
   - `0xD4D09B`-`0xD4D0BF`: `rcx = eosGlobalModel.UserToken` (`+0x18`); call `get_ProductUserId` (`0x1807EF410`, shared getter returning `[UserToken + 0x10]` = inline `IdToken.ProductUserId`).
   - `0xD4D0C4`-`0xD4D0D6`: `options.LocalUserId = ProductUserId` at stack `+0x0`; `options.Mode = 1` (`AntiCheatClientMode.ClientServer`) at stack `+0x8`.
   - `0xD4D0DE`-`0xD4D0FE`: copy options to `[rsp+0x40]`; call `AntiCheatClientInterface.BeginSession(ref options)` (`0x181086D20`).
   - Wrapper `0x1086D20`: converts to `BeginSessionOptionsInternal` via `Set` (`0x1087BD0`, `m_ApiVersion = BEGINSESSION_API_LATEST = 3`), then calls native binding `EOS_AntiCheatClient_BeginSession` at `0x180FEA270`.
   - `0xD4D103`-`0xD4D116`: if result `eax == 0` (`EOS_Success`), sets `_antiCheatModel.SessionActive` (`+0x19`) to `1` and returns. `Update` will then begin draining server messages on the same tick.

5. **Rollback on BeginSession failure (result != 0).**
   - `0xD4D12A`-`0xD4D170`: logs error with `string.Format("AntiCheat BeginSession failed with errorCode={0}", result)` (format literal at `0xD4D163`, int boxed at `0xD4D152`-`0xD4D15E`).
   - `0xD4D1A9`-`0xD4D1DB`: allocates `Action<ulong>` bound to `AntiCheatClientInterface.RemoveNotifyMessageToServer` (`0x10876C0`), calls `EosUtils.RemoveNotification(ref this + 0x28, Action<ulong>)` (`0x181091600`).
   - `EosUtils.RemoveNotification` (`0x1091600`): if id non-zero, invokes unsubscribe action with the id, catches exceptions and logs `"There is an exception during RemoveNotification.\n{0}"`, then always writes `0` to the id.
   - `SessionActive` remains `false`; EOS `EndSession` is not called (session never started).

## 4. Notifications / callbacks subscribed

### A. Per-battle message notification

- API: `EOS_AntiCheatClient_AddNotifyMessageToServer` through managed wrapper `0x10864B0` / binding `0x180FEA060`; options are empty (API version 1), `clientData = null`, callback = `AntiCheatBattleUpdater.OnMessageToServer`.
- Stored id: `AntiCheatBattleUpdater._messageToServerNotificationId` (`+0x28`).
- Removed in `BeginSession` failure path or `EndSession`.
- While subscribed, native EOS callback invokes `OnMessageToServer` (see §5).
- Not subscribed here: `OnMessageToPeer`, `OnPeerActionRequired`, `OnPeerAuthStatusChanged`, `OnMessageToClient` (server-side only).

### B. Startup client-integrity notification

`StartGameProcessor.<Process>d__14.MoveNext` (`0x10BCF70`) subscribes to EOS
client integrity violations once after EOS init/authorization:

- `0x10BE499`-`0x10BE4B7`: `StartGameProcessor._builtInModel (+0x68)` -> `BuiltInModel.EosGlobalModel (+0x68)` -> `HasAntiCheat` (`+0x10`); if set:
- `0x10BE4C1`-`0x10BE4E8`: `_builtInModel (+0x68)` -> `EosGlobalModel (+0x68)` -> `PlatformInterfaces (+0x20)` -> `AnticheatInterface (+0x20)` loaded into `r14`.
- `0x10BE4EC`-`0x10BE50B`: allocates `OnClientIntegrityViolatedCallback` bound to `StartGameProcessor.<Process>b__14_0` (`0x10B93B0`).
- `0x10BE52F`: calls `AntiCheatClientInterface.AddNotifyClientIntegrityViolated(ref options, clientData=null, notificationFn)` (`0x1085F00`; native binding `0x180FE9F00`, API `ADDNOTIFYCLIENTINTEGRITYVIOLATED_API_LATEST = 1`).
- **The returned notification id is discarded** (never stored, never removed). This is a process-lifetime subscription, active from startup regardless of battle session.

### C. APIs explicitly not subscribed/called by game code

Direct-call xref scan of `GameAssembly.dll` (current build) found **no** game
callers for:

- `AntiCheatClientInterface.PollStatus` (`0x1087210`)
- `AddExternalIntegrityCatalog` (`0x1085E60`)
- `GetPersistentSetting` (`0x1086ED0`)
- `GetSystemRequirementStatus` (`0x1087120`)
- `ProtectMessage` (`0x10872F0`), `UnprotectMessage` (`0x10879A0`), `GetProtectMessageOutputLength` (`0x1086FF0`)
- `RegisterPeer` (`0x1087530`), `UnregisterPeer` (`0x1087AA0`)
- `AddNotifyPeerActionRequired` / `AddNotifyPeerAuthStatusChanged` / `AddNotifyMessageToPeer`
- `AntiCheatServerInterface.*` (including `OnClientActionRequired`, the server-side kick/ban action callback) — server-side only, not in client code.

`GetModuleBuildId` (`0x1086E40`) and `GetSystemConfig` (`0x1087090`) are called
only from `EosInitializer.<Initialize>d__4.MoveNext` (`0x10BC210`); `GetSystemConfig`
also appears in `SystemConfigPerformanceAnalyticsUpdater` for analytics.

## 5. Outgoing path — EOS callback to game server

### `OnMessageToServer(ref OnMessageToServerCallbackInfo data)` `0xD4D4D0`

- `0xD4D542`-`0xD4D55E`: copies `data.MessageData` (`ArraySegment<byte>`, callback struct `+8`) to stack; `rbx = MessageData.Array`.
- `0xD4D563`-`0xD4D571`: checks **`Array != null` and `Array.Length != 0`** (`[rbx+0x18]`). It does **not** check `ArraySegment.Count` or `Offset`; it later passes the whole backing array. (SDK max message size is 512; this would be a bug if EOS ever supplied a sub-segment with Offset > 0 or Count < Array.Length.)
- If empty: `0xD4D62F`-`0xD4D6C8` logs error **`AntiCheat MessageToServer data is empty`** and returns.
- Otherwise `0xD4D577`-`0xD4D619`: creates `<SendMessageToServer>d__9` state machine (`state = -1`, `<>4__this = this`, `data = array`), calls `AsyncVoidMethodBuilder.Start<...>` (`0x181533FB0`).

### `SendMessageToServer(byte[] data)` `0xD4DAC0`

Starter stub only: creates `AsyncVoidMethodBuilder` + `<SendMessageToServer>d__9` with `this` (`+0x28`) and `data` (`+0x30`), then calls `Start` (`0x181533FB0`).

### `<SendMessageToServer>d__9.MoveNext` `0xD52A10`

- Initial path (`state != 0`, `0xD52B09`):
  - `0xD52B12`: `rsi = _battleRoomConnection` (`this + 0x18`).
  - `0xD52B16`-`0xD52B32`: `r15 = data`; allocates `Models.Messages.EOS.AntiCheatClientToServerMessage` (`0x4A105E0`).
  - `0xD52B40`-`0xD52B4F`: dispatches `IRoomConnection.SendMessage(IMessage)` (interface slot `0`, generic dispatch helper `0x180003110`) on `_battleRoomConnection` with the message. Returns `IAwaiter<IEither<IValue, IValue>>`.
  - `0xD52B5D`-`0xD52B95`: checks awaiter completion; if incomplete, stores awaiter (`+0x38`), state `0`, calls `AsyncVoidMethodBuilder.AwaitOnCompleted` (`0x181529850`) and returns.
- Resume / completion path (`0xD52B9B`-`0xD52CB5`):
  - calls `IAwaiter.GetResult()` (slot 1) -> `IEither<IValue,IValue>`; calls `IEither.get_IsLeft()` (slot 2).
  - `0xD52BDF`: if `IsLeft` is **false** (success): no log, completes.
  - `0xD52BE5`-`0xD52CF6`: if `IsLeft` is **true** (failure): reads `AsLeft` (IValue) and logs error via CustomLogger with prefix literal **`AntiCheat MessageToServer failed reason=`** (0xD52CBB, concatenated at `0x184B93400`).
  - `0xD52CFC`-`0xD52D18`: sets state `-2`, calls `AsyncVoidMethodBuilder.SetResult` (`0x184C4D530`), returns.

### Message format — `Models.Messages.EOS.AntiCheatClientToServerMessage`

- `Type` getter `0x4A10800` returns literal **`anti_cheat_client_to_server`**.
- Field `_data` at `+0x20` is `IPrimitiveData<byte[]>`; ctor `0x4A105E0` constructs `Framework.Replication.Data.Primitive.ByteArrayData` with max length **`0x200` (512)** (`0x4A10654`), registers it under field name **`data`** (`0x4A10632`-`0x4A10693`), then sets value to the callback byte array.
- Encoded via `RoomConnection`'s `IMessageEncoder` (`MessageEncoder.Encode` `0x3815BA0`) and sent reliably (`IRoomConnection.SendMessage`, slot 0) on the **battle** room connection.
- The payload bytes are opaque EOS AntiCheatClient protocol data generated by the native SDK; game code does not construct or inspect them.

### Second outgoing message — `Models.Messages.EOS.ClientIntegrityViolatedMessage`

Used by the startup integrity callback, not by `AntiCheatBattleUpdater`:

- `Type` getter `0x4A15180` returns **`client_integrity_violated`**.
- Field `_violationType` at `+0x20` is `IPrimitiveData<int>` (`IntData`, range max **`0x1F` = 31** at `0x4A1504E`), registered under field name **`violation_type`** (`0x4A15021`).
- Constructor `0x4A14FD0`.
- Sent in `StartGameProcessor.<Process>b__14_0` (`0x10B93B0`):
  - checks `GameModel (+0x10)` -> `ConnectionState (+0x58)` -> `RegionUserConnectionInfo (+0x28)` -> `IsConnected` at `+0x60` (`0x10B94D8`-`0x10B9503`).
  - if connected: resolves `IRoomConnections (+0x38) -> RegionUser` (interface slot 1 via helper `0x180001F00`-style dispatch at `0x10B9516`-`0x10B9522`), creates `ClientIntegrityViolatedMessage(violationType)`, and calls `IRoomConnection.SendMessage(IMessage)` (slot 0) on that **RegionUser** connection (`0x10B954F`-`0x10B959F`).
  - `StartGameProcessor.SendViolationType` (`0x10B9190`) contains the same send logic as a helper but has **no callers** in the binary.

## 6. Incoming path — server messages to EOS client

### Battle packet reader — `Game.Battle.Network.BattleIncomingPacketsUpdater`

`BattleIncomingPacketsUpdater.Update` (`0x982330`) parses incoming reliable
battle requests as a `BinaryReadStream`, reads the first byte as
`BattleNetworkPacketType` (`0x98272F`-`0x982747`), and calls
`TryReadPacket` (`0x981540`) at `0x9827E2`. Switch values from jump table at
`0x982308`; `BattleNetworkPacketType` enum:

`0 Init, 1 UpdateDiff, 2 UpdateWhole, 3 Notification, 4 DebugShots, 5 PhysicsDebug, 6 DelayedResponse, 7 AntiCheat, 8 WaitForReady, 9 SecurityViolation`.

Relevant cases in `TryReadPacket`:

- **Type 7 = `AntiCheat`** (`case` block `0x982064`-`0x982145`):
  - `0x9820A8`-`0x9820CA`: reads a `ReadOnlySpan<byte>` of exactly **`0x200` (512) bytes** from the packet stream (`EOSAntiCheatMessageLength = 512`).
  - `0x9820D5`: loads `_eosAntiCheatModel` (`updater + 0x98`) -> `ServerToClientMessages` (`+0x10`).
  - `0x9820E5`-`0x9820F4`: `ReadOnlySpan<byte>.ToArray()` (`0x1828AD680`).
  - `0x982102`-`0x98210F`: `Queue<byte[]>.Enqueue(array)` (`0x182789090`).
  - If stats enabled, calls `AddPacketStat(5, packetSize)`.
- **Type 9 = `SecurityViolation`** (`case` block `0x98216C`-`0x982206`):
  - `0x9821B8`-`0x9821DA`: reads a string from the stream with max length **`0x100` (256)** (`EOSSecurityViolationDetailsLength = 256`).
  - `0x9821E5`-`0x982201`: stores it into `_antiCheatModel.SecurityViolationDetails` (`+0x20`).
  - If stats enabled, calls `AddPacketStat(6, packetSize)`.
- `AntiCheat` and `SecurityViolation` packets are only interpreted by the client; no game-state data is parsed from them by this class.

### Queue drain — `AntiCheatBattleUpdater.ResolveMessagesFromServer` `0xD4D880`

Loop (`0xD4D8D0`-`0xD4DA91`):

1. `rax = _antiCheatModel` (`this + 0x20`); `rcx = [rax + 0x10]` (`ServerToClientMessages` Queue<byte[]>).
2. `Queue<byte[]>.TryDequeue(out byte[] msg)` (`0x18278A060` at `0xD4D8EC`). If false, return (`0xD4DA96`).
3. `rdi = dequeued byte[]`.
4. Resolve `eosGlobalModel (+0x10)` -> `PlatformInterfaces (+0x20)` -> `AnticheatInterface (+0x20)` into `rbx` (`0xD4D94D`-`0xD4D977`).
5. Construct `ArraySegment<byte>(msg)` on stack (`0x181A73FF0` at `0xD4D98F`; copies 16 bytes `{array, offset=0, count=length}`).
6. Call `AntiCheatClientInterface.ReceiveMessageFromServer(ref ReceiveMessageFromServerOptions options)` (`0x181087490` at `0xD4D9CA`).
   - Wrapper `0x1087490`: converts `ArraySegment<byte>` to `ReceiveMessageFromServerOptionsInternal` (`m_ApiVersion = RECEIVEMESSAGEFROMSERVER_API_LATEST = 1`, `m_DataLengthBytes`, `m_Data`), calls native binding `EOS_AntiCheatClient_ReceiveMessageFromServer` (`0x180FEA8C0`).
7. `ebx = result`; if non-zero (`0xD4D9D1`-`0xD4D9D3`), logs error via CustomLogger with format literal **`AntiCheat ReceiveMessageFromServer failed with errorCode={0}`** (`0xD4DA46`, result int boxed at `0xD4DA3D`).
8. Continues loop regardless of error; returns when queue is empty or `_antiCheatModel` null-check throws.

`ReceiveMessageFromServer(byte[] data)` `0xD4D6D0` is a separate private method
implementing one iteration of the same logic (`0xD72C`-`0xD7AE`, same string and
`0x181087490` call). Direct call scan finds **no callers**; it appears to be
unused/duplicated code.

### EndSession `0xD4D2A0`

Called only through the `Action` registered with `IRegisterDisposable` in the ctor.

1. `0xD4D30D`-`0xD4D32D`: if `_antiCheatModel.SessionActive == 0`, return (no cleanup).
2. `0xD4D333`: `SessionActive = false`.
3. `0xD4D337`-`0xD4D358`: `_antiCheatModel.ServerToClientMessages.Clear()` (`0x182780110`).
4. `0xD4D35D`-`0xD4D378`: `_antiCheatModel.SecurityViolationDetails = null` (`+0x20`, write barrier `0x6E09C0`).
5. `0xD4D37D`-`0xD4D3B7`: gets `eosGlobalModel.PlatformInterfaces.AnticheatInterface`, allocates `Action<ulong>` bound to `AntiCheatClientInterface.RemoveNotifyMessageToServer` (`0x10876C0`).
6. `0xD4D3BF`-`0xD4D3C9`: `EosUtils.RemoveNotification(ref this + 0x28, Action<ulong>)` (`0x181091600`) → removes EOS notification and zeros `_messageToServerNotificationId`.
7. `0xD4D3D3`-`0xD4D3E7`: calls `AntiCheatClientInterface.EndSession(ref empty EndSessionOptions)` (`0x181086DC0`).
   - Wrapper `0x1086DC0`: creates internal `EndSessionOptionsInternal` with `m_ApiVersion = ENDSESSION_API_LATEST = 1` (`0x1086E01`); calls native binding `EOS_AntiCheatClient_EndSession` (`0x180FEA300`).
8. `0xD4D3EC`-`0xD4D4A0`: if result != 0, logs error with format literal **`AntiCheat EndSession failed with errorCode={0}`** (`0xD4D463`).
9. Interface null check throws only if `SessionActive` was true and interface became null; queue/details already cleared and notification already removed.

## 7. EOS initialization before battle

### `EosInitializer.<Initialize>d__4.MoveNext` `0x10BC210`

- After EOS authorization, checks `eosOptions.HasAntiCheat` (`0x10BC84C`-`0x10BC85D`; `eosOptions` field `+0x28`). If false, skips all anti-cheat setup.
- `0x10BC863`-`0x10BC890`: `_model (EosGlobalModel) -> PlatformInterfaces (+0x20) -> AnticheatInterface (+0x20)`; if null returns `StartGameError.EosAntiCheatInitializationError` (`0x10BCAE1`).
- `0x10BC8B9`: `GetModuleBuildId(ref options{apiVersion=1}, out uint buildId)` (`wrapper 0x1086E40`). If result non-zero -> `StartGameError.EosAntiCheatModuleNotLoadedError(result)` (`0x10BCAC1`). On success logs info **`AntiCheat interface successfully connected. BuildId = {0}`** (`0x10BC93F`).
- `0x10BC997`: `GetSystemConfig(ref options{apiVersion=1}, out AntiCheatCommonClientSystemConfig config)` (`wrapper 0x1087090`). Result stored in `r15d`; `0x10BC99F`-`0x10BC9B5`: writes into `EosGlobalModel.SystemConfig` (`+0x14`), using the EOS output value when result == 0 (`cmove ecx, [rsp+0x44]`). Logs **`AntiCheat system config = {0}, result = {1}`** (`0x10BCA1E`).

## 8. Violations, kick, and ban paths

### A. Client-side EOS integrity violation → local error + report to server

`OnClientIntegrityViolatedCallbackInfo` layout (`OnClientIntegrityViolatedCallbackInfo`, SDK TypeDefIndex 23109):
`ClientData` at `+0x0`, `ViolationType` (`AntiCheatClientViolationType`) at `+0x8`, `ViolationMessage` (`Utf8String`) at `+0x10`.

`AntiCheatClientViolationType` values (SDK enum, current dump):
`0 Invalid, 1 IntegrityCatalogNotFound, 2 IntegrityCatalogError, 3 IntegrityCatalogCertificateRevoked, 4 IntegrityCatalogMissingMainExecutable, 5 GameFileMismatch, 6 RequiredGameFileNotFound, 7 UnknownGameFileForbidden, 8 SystemFileUntrusted, 9 ForbiddenModuleLoaded, 10 CorruptedMemory, 11 ForbiddenToolDetected, 12 InternalAntiCheatViolation, 13 CorruptedNetworkMessageFlow, 14 VirtualMachineNotAllowed, 15 ForbiddenSystemConfiguration`.

`StartGameProcessor.<Process>b__14_0` `0x10B93B0`:

- `0x10B93F7`: `edi = data.ViolationType` (`[rsi+8]`); `r14 = data.ViolationMessage` (`[rsi+0x10]`).
- `0x10B940E`-`0x10B9411`: converts `Utf8String` to managed `string` (`0x181018A60`).
- `0x10B9441`-`0x10B9485`:
  - if `ViolationType` is `1..6` (test `(edi-1) <= 5`) or `== 7`: allocates `StartGameError.AntiCheatGameFileViolationError(message)`.
  - otherwise (e.g. `0`, `8..15`): allocates `StartGameError.AntiCheatViolationError(message)`.
- `0x10B9493`-`0x10B949C`: calls `GameErrorHandler.ShowError(error)` (`0x10B3790`) with `_gameErrorHandler` at `this + 0x70`.
- `0x10B94A1`-`0x10B959F`: if `GameModel.ConnectionState.RegionUserConnectionInfo.IsConnected` (`GameModel+0x10`, `ConnectionState+0x58`, `RegionUserConnectionInfo+0x28`, `IsConnected+0x60`), sends `ClientIntegrityViolatedMessage(violationType)` reliably on `IRoomConnections.RegionUser` (via `IRoomConnection.SendMessage`, slot 0).
- `GameErrorHandler.ShowError` (`0x10B3790`) routes:
  - `AntiCheatViolationError` (`0x10B3B22`-`0x10B3B7F`): `LogError` (`0x10B3240`) then `ShowAntiCheatViolation(error, localization.AntiCheatLocalization.Violation template, error.ViolationMessage)`.
  - `AntiCheatGameFileViolationError` (`0x10B3B81`-`0x10B3BDE`): `LogError` then `ShowAntiCheatViolation(error, GameFileViolation template, error.ViolationMessage)`.
  - `ShowAntiCheatViolation` (`0x10B3670`) formats `"{0}\n{1}"` using localized template with `Arg1 = localizedReason`, then calls `ShowExitScreen(string error, string copyText)` (`0x10B3CC0`), i.e. the error screen.

Effectively: EOS's native client reports local integrity violations through the
startup `OnClientIntegrityViolated` callback. Game shows an anti-cheat error
screen and reports the numeric violation type (0..31, actually 0..15) to the
RegionUser server via `client_integrity_violated` when connected. Any
subsequent kick/ban is a **server decision**.

### B. Server-side battle security violation / kick

- `RoomConnection.ProcessPackets` (`0x4E17200`): on a network-peer disconnect packet, `0x4E17601`-`0x4E17604` writes disconnect reason into `RoomConnectionInfo.LastDisconnectReason` (`+0x64`), clears `IsConnected`/`IsAuthorized` (`+0x60`, `+0x61`), and:
  - `0x4E17607`-`0x4E17626`: if reason == `0x190` (400, `DisconnectReasons.BattlePlayerLeft`) or `0x193` (403, `DisconnectReasons.SecurityViolation`), writes byte `0` to `RoomConnectionInfo+0x28`.
  - `0x4E1762A`-`0x4E17640`: if reason == `0x12D` (301, `Replaced`), sets another flag.
  - `0x4E17676`-`0x4E17684`: if reason == `0x193` (403), calls `SaveDroppedRequestsBySecurityViolation()` (`0x4E17A60`).
  - `0x4E17689`-`0x4E1769D`: clears the received-requests queue.
- `RoomConnection.SaveDroppedRequestsBySecurityViolation` (`0x4E17A60`): copies pending `(byte[] bytes, long ts)` requests from `this + 0x30` queue into `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` (`+0x68` List<byte[]>), then clears the queue.
- `Game.Network.SecurityViolationCheckUpdater.Update` (`0x10E5110`):
  - `0x10E5148`: checks `_battleConnectionInfo.LastDisconnectReason == 0x193` (403). Only 403 triggers this UI path.
  - `0x10E515A`-`0x10E516E`: checks `String.IsNullOrEmpty(_eosAntiCheatModel.SecurityViolationDetails)` (`0x184B97D80`); if empty calls `TryReadSecurityViolationDetailsFromDroppedRequests()` (`0x10E4ED0`).
  - `0x10E5173`-`0x10E51AF`: allocates `StartGameError.SecurityViolationError(SecurityViolationDetails)` (`0x18090B020`) and calls `GameErrorHandler.ShowError` (`0x1810B3790`).
- `TryReadSecurityViolationDetailsFromDroppedRequests` (`0x10E4ED0`): iterates `RoomConnectionInfo.DroppedRequestsBySecurityViolationDisconnect` (`+0x68`); each `byte[]` is wrapped in `BinaryReadStream` (`0x182538110` / `0x183811630`); reads a leading byte (`0x1844AC6E0`); if it equals `9` (SecurityViolation packet tag, `0x10E5046`), reads a string with max length `0x100` (`0x10E5059`-`0x10E507D`) and stores it into `_eosAntiCheatModel.SecurityViolationDetails` (`+0x20`, `0x10E5096`).
- `GameErrorHandler.ShowError` (`0x10B3790`) for `SecurityViolationError` (`0x10B3A91`-`0x10B3B0A`): loads `_builtInLocalization.AntiCheatLocalization.SecurityViolationReason` (`+0x60` -> `+0x30`), then calls `ShowAntiCheatViolation(error, localizedReasonTemplate, localizedReasonFromDetails)` (`0x10B3670`).

So a server-side violation/kick is delivered as either:
1. `BattleNetworkPacketType.SecurityViolation` (9) packet with a 256-char string while connected, stored in `EosAntiCheatModel.SecurityViolationDetails`; and/or
2. a battle connection close with reason code 403 (`DisconnectReasons.SecurityViolation`), which causes `SecurityViolationCheckUpdater` to reconstruct the details from dropped requests if needed and display `SecurityViolationError`.

`DisconnectReasons` also defines `Banned = 402`, but client-side `SecurityViolationCheckUpdater` only checks 403; account bans are handled by the ban check path below.

### C. Account ban

`Game.Network.UserBanCheckUpdater.Update` (`0x10E9700`):

- Reads user data (`this + 0x10` -> `+0x20` -> `+0xE8` / `+0xF0` primitive data) for ban status and ban reason (`BanReasonDescription`), compares ban end time with current time (`0x10E9848`, `0x10E98BC`, `0x10E98B3`).
- If active ban: creates `StartGameError.BanError` (`0x18090C0F0` at `0x10E9977`) and calls `GameErrorHandler.ShowError` (`0x10E998A`).
- `GameErrorHandler.ShowError` `BanError` branch (`0x10B38E6`-`0x10B3A8F`): resolves `BanReasonViewDescriptions` and calls `BanScreenView.Show(error, gameRulesUrl, exitAction, endGameModel)` (`0x10C62D0` at `0x10B3A21`).

### D. Server-side EOS AntiCheatServer action reasons (not in client code)

The client binary includes `Epic.OnlineServices.AntiCheatServer` wrappers and
`AntiCheatCommon` enums, but game C# never invokes the server interface. The
reasons a server/EOS backend may remove a client are defined in
`AntiCheatCommonClientActionReason` (TypeDefIndex 23017):

`0 Invalid, 1 InternalError, 2 InvalidMessage, 3 AuthenticationFailed, 4 NullClient, 5 HeartbeatTimeout, 6 ClientViolation, 7 BackendViolation, 8 TemporaryCooldown, 9 TemporaryBanned, 10 PermanentBanned`.

`AntiCheatCommonClientAction` has `RemovePlayer = 1`. These are server-side
decisions driven by EOS AntiCheatServer receiving/protecting messages and by
the game backend; the client code only relays EOS protocol bytes and reports
its local `OnClientIntegrityViolated` result.

### E. What does NOT directly cause kick/ban

- `AntiCheatBattleUpdater` only logs CustomLogger errors for:
  - `AntiCheat AddNotifyMessageToServer failed` (subscription id 0)
  - `AntiCheat BeginSession failed with errorCode={0}`
  - `AntiCheat EndSession failed with errorCode={0}`
  - `AntiCheat MessageToServer data is empty`
  - `AntiCheat MessageToServer failed reason=` (async `IEither.IsLeft`)
  - `AntiCheat ReceiveMessageFromServer failed with errorCode={0}`
- There is no retry loop inside `AntiCheatBattleUpdater` itself beyond the `BeginSessionRequest` flag and queue draining. If BeginSession fails, `SessionActive` stays false and no server messages are fed to EOS until a new request is raised (next battle/reconnect).
- If the anti-cheat interface is `null`, BeginSession returns silently (no log) after clearing `BeginSessionRequest`.

## 9. Client memory / module / handle checks — where they live

- The managed `AntiCheatClientInterface` (`Epic.OnlineServices.AntiCheatClient`) is only a P/Invoke wrapper. Its native bindings (`0xFEA060`, `0xFEA270`, `0xFEA300`, `0xFEA8C0`, `0xFE9F00`, etc.) call exports in
  `ROB RUN_Data\Plugins\x86_64\EOSSDK-Win64-Shipping.dll` (19,921,848 bytes, current build), which exports `EOS_AntiCheatClient_*` APIs including `BeginSession`, `EndSession`, `PollStatus`, `ProtectMessage`, `ReceiveMessageFromServer`, `AddNotifyClientIntegrityViolated`, etc.
- GameAssembly does **not** implement memory scanning, module enumeration, handle checks, file hashing, integrity catalogs, or cheat detection in `AntiCheatBattleUpdater` or elsewhere in managed code. All of that is inside the native **EOS SDK loaded in the game process** (`EOSSDK-Win64-Shipping.dll`, AntiCheatClient subsystem) and, when EOS's anti-cheat backend is EAC EOS, the associated EOS/EAC client components.
- Managed game code only:
  1. obtains the `AntiCheatClientInterface` from `EOS_Platform_GetAntiCheatClientInterface` (via `PlatformInterface.GetAntiCheatClientInterface` wrapper `0x1039080`),
  2. reads module build id/system config at startup,
  3. relays opaque 512-byte EOS protocol messages between the SDK and the game server over the battle room connection,
  4. receives `OnClientIntegrityViolated` callbacks from the SDK (e.g. `IntegrityCatalog*`, `GameFileMismatch`, `ForbiddenModuleLoaded`, `CorruptedMemory`, `ForbiddenToolDetected`, `CorruptedNetworkMessageFlow`, `VirtualMachineNotAllowed`, `ForbiddenSystemConfiguration`) and surfaces them as UI errors + `client_integrity_violated` server reports.
- No game code calls `EOS_AntiCheatClient_PollStatus`, `ProtectMessage`, `UnprotectMessage`, `RegisterPeer`, `AddExternalIntegrityCatalog`, or `GetSystemRequirementStatus` in this build; those remain available in the SDK wrapper but unused by the managed game.

## 10. Error / log string table (RVA of literal usage)

| Literal | Usage RVA | Function |
|---|---:|---|
| `AntiCheat AddNotifyMessageToServer failed` | `0xD4CFC2`/`0xD4D25E` | `BeginSession` |
| `AntiCheat BeginSession failed with errorCode={0}` | `0xD4CFB6`/`0xD4D163` | `BeginSession` |
| `AntiCheat EndSession failed with errorCode={0}` | `0xD4D2FA`/`0xD4D463` | `EndSession` |
| `AntiCheat MessageToServer data is empty` | `0xD4D528`/`0xD4D698` | `OnMessageToServer` |
| `AntiCheat MessageToServer failed reason=` | `0xD52A98`/`0xD52CBB` | `<SendMessageToServer>d__9.MoveNext` |
| `AntiCheat ReceiveMessageFromServer failed with errorCode={0}` | `0xD4D93A`/`0xD4DA46` and `0xD4D719`/`0xD4D825` | `ResolveMessagesFromServer`, `ReceiveMessageFromServer` |
| `There is an exception during RemoveNotification.\n{0}` | `0x1091682` | `EosUtils.RemoveNotification` |
| `AntiCheat interface successfully connected. BuildId = {0}` | `0x10BC30F`/`0x10BC93F` | `EosInitializer.<Initialize>d__4.MoveNext` |
| `AntiCheat system config = {0}, result = {1}` | `0x10BC327`/`0x10BCA1E` | `EosInitializer.<Initialize>d__4.MoveNext` |
| `anti_cheat_client_to_server` | `0x4A1080D` | `AntiCheatClientToServerMessage.get_Type` |
| `client_integrity_violated` | `0x4A1518D` | `ClientIntegrityViolatedMessage.get_Type` |

## 11. RVA quick reference (current build)

| Item | RVA |
|---|---:|
| `AntiCheatBattleUpdater..ctor` | `0xD4DBE0` |
| `AntiCheatBattleUpdater.Update` | `0xD4DB90` |
| `AntiCheatBattleUpdater.BeginSession` | `0xD4CF40` |
| `AntiCheatBattleUpdater.EndSession` | `0xD4D2A0` |
| `AntiCheatBattleUpdater.OnMessageToServer` | `0xD4D4D0` |
| `AntiCheatBattleUpdater.SendMessageToServer` | `0xD4DAC0` |
| `<SendMessageToServer>d__9.MoveNext` | `0xD52A10` |
| `AntiCheatBattleUpdater.ResolveMessagesFromServer` | `0xD4D880` |
| `AntiCheatBattleUpdater.ReceiveMessageFromServer` | `0xD4D6D0` |
| `<BeginSession>b__0` | `0xD52DE0` |
| `EosUtils.AddNotification` | `0x1091570` |
| `EosUtils.RemoveNotification` | `0x1091600` |
| `AntiCheatClientInterface.AddNotifyMessageToServer` | `0x10864B0` (native binding `0x180FEA060`) |
| `AntiCheatClientInterface.RemoveNotifyMessageToServer` | `0x10876C0` |
| `AntiCheatClientInterface.BeginSession` | `0x1086D20` (native binding `0x180FEA270`) |
| `AntiCheatClientInterface.EndSession` | `0x1086DC0` (native binding `0x180FEA300`) |
| `AntiCheatClientInterface.ReceiveMessageFromServer` | `0x1087490` (native binding `0x180FEA8C0`) |
| `AntiCheatClientInterface.AddNotifyClientIntegrityViolated` | `0x1085F00` (native binding `0x180FE9F00`) |
| `AntiCheatClientInterface.GetModuleBuildId` | `0x1086E40` |
| `AntiCheatClientInterface.GetSystemConfig` | `0x1087090` |
| `OnMessageToServerCallbackInternalImplementation.EntryPoint` | `0x108A910` |
| `OnClientIntegrityViolatedCallbackInternalImplementation.EntryPoint` | `0x10899E0` |
| `EosPlatformInterfaces.Set` | `0x35B72F0` |
| `EosInitializer.<Initialize>d__4.MoveNext` | `0x10BC210` |
| `BattleUpdater..ctor` (creates updater at `0xA57DDD`) | `0xA4FF30` |
| `BattleReadyForInitUpdater.Update` | `0x10DA0D0` |
| `BattleReadyForInitUpdater.<ReadyForInit>d__19.MoveNext` | `0x10E7300` |
| `BattleIncomingPacketsUpdater.Update` | `0x982330` |
| `BattleIncomingPacketsUpdater.TryReadPacket` | `0x981540` (`AntiCheat` case `0x982064`; `SecurityViolation` case `0x98216C`) |
| `AntiCheatClientToServerMessage..ctor` / `.get_Type` | `0x4A105E0` / `0x4A10800` |
| `ClientIntegrityViolatedMessage..ctor` / `.get_Type` | `0x4A14FD0` / `0x4A15180` |
| `StartGameProcessor.<Process>d__14.MoveNext` | `0x10BCF70` (subscribe at `0x10BE52F`) |
| `StartGameProcessor.<Process>b__14_0` | `0x10B93B0` |
| `GameErrorHandler.ShowError` | `0x10B3790` |
| `GameErrorHandler.ShowAntiCheatViolation` | `0x10B3670` |
| `GameErrorHandler.ShowExitScreen(string,string)` | `0x10B3CC0` |
| `BanScreenView.Show` | `0x10C62D0` |
| `SecurityViolationCheckUpdater.Update` | `0x10E5110` |
| `SecurityViolationCheckUpdater.TryReadSecurityViolationDetailsFromDroppedRequests` | `0x10E4ED0` |
| `RoomConnection.ProcessPackets` | `0x4E17200` (disconnect reason handling around `0x4E17601`-`0x4E1769D`) |
| `RoomConnection.SaveDroppedRequestsBySecurityViolation` | `0x4E17A60` |
| `RoomConnection.SendMessage` / `UnreliableSendMessage` | `0x4E17C60` / `0x4E17F70` |
| `UserBanCheckUpdater.Update` | `0x10E9700` |
| `MessageEncoder.Encode` | `0x3815BA0` |
