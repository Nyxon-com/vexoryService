# 17 — EOS anti-cheat client protocol (ROB RUN ↔ EOS / game server)

Scope: `EOSSDK-Win64-Shipping.dll` (AntiCheatClient exports + strings) and the managed wrappers in
`GameAssembly.dll` (`Game.Battle.AntiCheat.AntiCheatBattleUpdater`, `Game.Global.EpicOnlineServices.*`,
`Game.Start.StartGameProcessor`, `Game.Network.*`, `Game.Battle.Network.BattleIncomingPacketsUpdater`).
Static analysis only; game was not launched and nothing in the game/EAC folders was touched.

## 0. Sources, build identity, method

- `GameAssembly.dll` in the installed game: ImageBase `0x180000000`, PE TimeDateStamp `0x6b1bfd8f`
  (2026-12-11 13:41 UTC), Unity 6000.3.18f1 IL2CPP, **metadata v39**.
- `EOSSDK-Win64-Shipping.dll`: ImageBase `0x180000000`, TimeDateStamp `0x6aea7e7f` (2026-11-04), 685 exports.
- `dump\*.cs` in this repo were produced 2026-11-27 from an **older** GameAssembly. Its RVAs no longer match
  the installed binary (e.g. `StartGameProcessor::Process` was `0x10b48e0`, is `0x10b8fc0`; `ACBU::BeginSession`
  was `0xd46d20`, is `0xd4cf40`). `src\offsets.h` lines 32–48 are also stale (`StartGameProcessor_SendViolationType`
  `0x10B8120` → real `0x10B9190`; `AntiCheatBattleUpdater_Update` `0xD4E0C0` → real `0xD4DB90`;
  `PInvoke_EOS_*` entries at `0x86B2xxx` are metadata blobs, not P/Invoke slots).
- All addresses below are **current-build RVAs** resolved by parsing `global-metadata.dat` (v39) and the
  per-module method-pointer tables (`Il2CppCodeGenModule`) in `GameAssembly.dll`, then disassembling with Capstone.
  Anything marked *(inferred)* is not directly proven by a call site.

## 1. Executive summary

1. **Mode used: `EOS_ACCM_ClientServer` (= 1)**. `AntiCheatBattleUpdater.BeginSession` builds
   `BeginSessionOptions{ LocalUserId = EosUserToken.ProductUserId, Mode = 1 }` and calls
   `EOS_AntiCheatClient_BeginSession`. `Invalid=0`, `ClientServer=1`, `PeerToPeer=2` (enum default-value blob).
2. **Only two EOS AntiCheat facilities are used**: client-integrity notifications
   (`AddNotifyClientIntegrityViolated`, registered once during `StartGameProcessor.Process`) and the
   **message relay** (`AddNotifyMessageToServer` → game → server; server → game → `ReceiveMessageFromServer`).
   `ProtectMessage` / `UnprotectMessage` / `GetProtectMessageOutputLength` / peer APIs / `PollStatus` /
   `AddExternalIntegrityCatalog` are **never called** by the client. This is *not* protected-messages mode.
3. **Client → server payloads are two game ECS messages**:
   - `Models.Messages.EOS.AntiCheatClientToServerMessage` (`Type = "anti_cheat_client_to_server"`, field `Data: byte[]`)
     carrying opaque EOS AntiCheat client frames from EOSSDK's `OnMessageToServer` callback, sent on the
     **battle room connection**.
   - `Models.Messages.EOS.ClientIntegrityViolatedMessage` (`Type = "client_integrity_violated"`, field
     `ViolationType: int`) sent through `_roomConnections` when the local EOS integrity callback fires and the
     region/user room is connected.
4. **Server → client payloads arrive as battle packets** (`BattleNetworkPacketType`): type **7 = AntiCheat**
   (raw bytes enqueued into `EosAntiCheatModel.ServerToClientMessages` and fed to EOSSDK
   `ReceiveMessageFromServer`), type **9 = SecurityViolation** (string, max 0x100 bytes, stored into
   `EosAntiCheatModel.SecurityViolationDetails`).
5. **`SecurityViolation` (UI `SecurityViolationError`)** is raised by `SecurityViolationCheckUpdater.Update`
   when the **battle room connection ends with code 403 (`0x193`)**: it takes the reason string from
   `EosAntiCheatModel.SecurityViolationDetails` (or recovers it from dropped requests if a SecurityViolation
   packet arrived too late) and shows `SecurityViolationError(reason)`.
6. **`AntiCheatViolation` (`AntiCheatViolationError` / `AntiCheatGameFileViolationError`)** is raised locally by
   `StartGameProcessor.<Process>b__14_0` from the EOS `OnClientIntegrityViolated` callback, split on violation code
   1..7 (game-file/catalog class) vs 8..15 (module/memory/tool/VM/flow class).
7. **Ban** is independent of EOS: `UserBanCheckUpdater.Update` reads the player's ban record and shows
   `BanError(bannedUntil, reason)`; `StartGameErrorCode` has `SecurityViolation`, `AntiCheatViolation`,
   `AntiCheatInitializationFailed`, `AntiCheatModuleNotLoaded`.
8. **EOSSDK internals**: `FAntiCheatClient` depends on the EasyAntiCheat EOS bootstrapper/EAC runtime
   (`EasyAntiCheat_EOS_Setup.exe`, `start_protected_game.exe`, `EasyAntiCheat\Settings.json`). If the game is not
   started through the bootstrapper it logs "Anti-cheat client not available. Verify that the game was started
   using the anti-cheat bootstrapper…" and protection is inactive; `EOS_USE_ANTICHEATCLIENTNULL` env switches to the
   dummy `FAntiCheatClientNull`. Backend helpers: `QueryServiceStatus`, `GameStatus`, `ClientMessage`,
   `SendClientMessage`; persistent data in `settings.bin` under `EasyAntiCheat`.

## 2. Topology

```
                    EOSSDK-Win64-Shipping.dll (FAntiCheatClient, EAC-EOS backed)
 StartGameProcessor.Process ──AddNotifyClientIntegrityViolated(cb=<Process>b__14_0)──┐
 EosInitializer.Initialize ──GetModuleBuildId / GetSystemConfig (log + store)         │
 AntiCheatBattleUpdater.Update (per frame)                                           │
   ├─ if model.BeginSessionRequest: BeginSession() ──EOS_AntiCheatClient_BeginSession(ClientServer)
   │        └─ AddNotifyMessageToServer(cb=<BeginSession>b__0 → ACBU.OnMessageToServer)
   └─ if model.SessionActive: ResolveMessagesFromServer()
            └─ dequeue Queue<byte[]> → EOS_AntiCheatClient_ReceiveMessageFromServer

 EOSSDK OnMessageToServer(byte[] frame)
   └─ ACBU.OnMessageToServer → SendMessageToServer (async)
        └─ new AntiCheatClientToServerMessage(data) ── _battleRoomConnection (IRoomConnection) ──► game server

 Game server (battle packets, BattleNetworkPacketType)
   ├─ 7 AntiCheat ────────► BattleIncomingPacketsUpdater → EosAntiCheatModel.ServerToClientMessages.Enqueue(bytes)
   ├─ 9 SecurityViolation ► EosAntiCheatModel.SecurityViolationDetails = string(≤256 B)  (+ dropped-request fallback)
   └─ battle room close code 403 ─► SecurityViolationCheckUpdater.Update → SecurityViolationError(reason)

 EOSSDK ClientIntegrityViolated(violationType, message)
   └─ StartGameProcessor.<Process>b__14_0
        ├─ AntiCheatGameFileViolationError (type 1..7) / AntiCheatViolationError (8..15) → GameErrorHandler.ShowError
        └─ if ConnectionState.RegionUserConnectionInfo.IsConnected:
              new ClientIntegrityViolatedMessage(violationType) ── _roomConnections ──► game server
```

## 3. EOSSDK export surface and mode

### 3.1 Exports present in `EOSSDK-Win64-Shipping.dll` (685 total)

AntiCheatClient: `AddExternalIntegrityCatalog`, `AddNotifyClientIntegrityViolated`, `AddNotifyMessageToPeer`,
`AddNotifyMessageToServer`, `AddNotifyPeerActionRequired`, `AddNotifyPeerAuthStatusChanged`, `BeginSession`,
`EndSession`, `GetModuleBuildId`, `GetPersistentSetting`, `GetProtectMessageOutputLength`, `GetSystemConfig`,
`GetSystemRequirementStatus`, `PollStatus`, `ProtectMessage`, `ReceiveMessageFromPeer`,
`ReceiveMessageFromServer`, `RegisterPeer`, `RemoveNotifyClientIntegrityViolated`,
`RemoveNotifyMessageToPeer`, `RemoveNotifyMessageToServer`, `RemoveNotifyPeerActionRequired`,
`RemoveNotifyPeerAuthStatusChanged`, `Reserved02`, `SetPersistentSetting`, `UnprotectMessage`, `UnregisterPeer`.
Plus `EOS_AntiCheatServer_*` (server only) and `EOS_Platform_GetAntiCheatClientInterface` /
`EOS_Platform_GetAntiCheatServerInterface`. No `EOS_AntiCheatCommon_*` exports in this build.

### 3.2 What the client actually calls (direct call sites in GameAssembly)

Scanned every `E8/E9 rel32` in `.text`+`il2cpp` for calls to the C# wrapper methods of
`Epic.OnlineServices.AntiCheatClient.AntiCheatClientInterface`:

| EOS wrapper | Called from | Current RVA |
|---|---|---|
| `AntiCheatClientInterface.BeginSession` | `AntiCheatBattleUpdater.BeginSession` | `0xD4CF40` (call at `0xD4D0FE`) |
| `AntiCheatClientInterface.EndSession` | `AntiCheatBattleUpdater.EndSession` | `0xD4D2A0` (call at `0xD4D3E7`) |
| `AntiCheatClientInterface.AddNotifyMessageToServer` | `<>c__DisplayClass6_0.<BeginSession>b__0` | `0xD52DE0` (call at `0xD52E67`) |
| `AntiCheatClientInterface.ReceiveMessageFromServer` | `ACBU.ReceiveMessageFromServer`, `ACBU.ResolveMessagesFromServer` | `0xD4D6D0`, `0xD4D880` |
| `AntiCheatClientInterface.AddNotifyClientIntegrityViolated` | `StartGameProcessor.<Process>d__14.MoveNext` | `0x10BCF70` (call at `0x10BE52F`) |
| `AntiCheatClientInterface.GetModuleBuildId` | `EosInitializer.<Initialize>d__4.MoveNext` | `0x10BC210` (call at `0x10BC8B9`) |
| `AntiCheatClientInterface.GetSystemConfig` | `EosInitializer.<Initialize>d__4.MoveNext` (+2 other sites `0x370A2C5`, `0x370A53A`) | `0x10BC997` |
| `ProtectMessage`, `UnprotectMessage`, `GetProtectMessageOutputLength`, `PollStatus`, `RegisterPeer`, `AddNotifyMessageToPeer`, any `AddNotifyPeer*`, `AddExternalIntegrityCatalog`, `GetSystemRequirementStatus`, `GetPersistentSetting`, `SetPersistentSetting`, `RemoveNotify*` | **no call sites found** | — |

`EOS_Platform_GetAntiCheatClientInterface` is reached through
`EosPlatformInterfaces.Set(PlatformInterface)` (`0x35B72F0`): stores `Instance` (+0x10), `ConnectInterface`
(+0x18), `AnticheatInterface = GetAntiCheatClientInterface()` (+0x20), `RtcInterface` (+0x28), `AudioInterface`
(+0x30).

### 3.3 Mode = ClientServer

`ACBU.BeginSession` (`0xD4CF40`):
- builds `<>c__DisplayClass6_0 { antiCheatClientInterface, <>4__this }`;
- first call of the closure: `0x181091570(&_messageToServerNotificationId, delegate, 0)` – memoised invoke of
  `<BeginSession>b__0` which creates `OnMessageToServerCallback(this.OnMessageToServer)` and calls
  `AddNotifyMessageToServer(options, null, callback)`, returning the notification id (cached in
  `_messageToServerNotificationId`, `ACBU+0x28`). If 0 → logs "AntiCheat AddNotifyMessageToServer failed" (literal).
- creates `BeginSessionOptions` with `LocalUserId = eosGlobalModel.UserToken.ProductUserId` (chain
  `[this+0x10] → [+0x18]`) and **`Mode = 1` (`EOS_ACCM_ClientServer`)** (`mov dword [rsp+0x38], 1`),
  then calls `BeginSession`. On `EOS_EResult != 0` logs `"AntiCheat BeginSession failed with errorCode={0}"`;
  on success sets `EosAntiCheatModel.SessionActive = 1` (`[model+0x19]`).

No `EOS_ACCM_PeerToPeer`, no `ProtectMessage`/`UnprotectMessage`: the game only runs **client integrity +
opaque client↔server anti-cheat messaging**, not the protected-messages mode.

## 4. Managed data model (current build)

`EosGlobalModel` (ctor `0x35B6ED0`, args: hasAntiCheat, hasVoiceChat, systemConfig):
| off | field |
|---|---|
| 0x10 | `HasAntiCheat` (bool) |
| 0x11 | `HasVoiceChat` (bool) |
| 0x12 | `IsServerServiceUnavailable` *(inferred from getter)* |
| 0x14 | `SystemConfig` (int; from `GetSystemConfig`) |
| 0x18 | `UserToken` (`EosUserToken`) |
| 0x20 | `PlatformInterfaces` (`Instance`, `ConnectInterface`, `AnticheatInterface@0x20`, `RtcInterface`, `AudioInterface`) |
| 0x28 | `AntiCheatModel` (`EosAntiCheatModel`) |

`EosAntiCheatModel` (ctor `0x35B6E50`):
| off | field |
|---|---|
| 0x10 | `ServerToClientMessages` `Queue<byte[]>` (allocated in ctor) |
| 0x18 | `BeginSessionRequest` (bool) |
| 0x19 | `SessionActive` (bool) |
| 0x20 | `SecurityViolationDetails` (string; new in this build) |

`Game.Start.EosOptions` (`Game.Start.Options + 0x98`): `ProductId 0x10`, `SandboxId 0x18`, `DeploymentId 0x20`,
`HasAntiCheat 0x28`, `HasVoiceChat 0x29`, `IsLogsEnabled 0x2A`, `FakeSystemConfig 0x2C`. Consumed when building
`EosGlobalModel` (`0x109A2DA..0x109A310`: reads `[options+0x28]`, `[+0x29]`, `[+0x2c]`).

`Game.Start.StartGameProcessor` field offsets: `_gameModel 0x10`, `_viewContainer 0x18`, `_screenManager 0x20`,
`_networkConfig 0x28`, `_scheduler 0x30`, `_roomConnections 0x38`, `_ghApiClient 0x40`, `_ghUrlSelector 0x48`,
`_remoteContentDownloader 0x50`, `_mobileConnectionDialogModel 0x58`, `_settingsDataStorage 0x60`,
`_builtInModel 0x68`, `_gameErrorHandler 0x70`.

`GameModel`: `_battleModel 0x10`, `_realmModel 0x18`, `UserTimeModel 0x20`, `RegionUserTimeModel 0x28`,
`GlobalModel 0x30`, `UserInitedModel 0x38`, `RegionUserInitedModel 0x40`, `StartGameModel 0x48`,
`LoadScreensModel 0x50`, `ConnectionState 0x58`, …

`GameStates.ConnectionState`: `RegionUserConnectionInfo 0x28`, `BattleConnectionInfo 0x30`.
`GameStates.RoomConnectionInfo`: `IsConnected 0x60`, `IsAuthorized 0x61`, `IsProcessing 0x62`,
`LastDisconnectReason 0x64` (int), `DroppedRequestsBySecurityViolationDisconnect 0x68`.

`Game.Battle.AntiCheat.AntiCheatBattleUpdater` (fields): `_eosGlobalModel 0x10`, `_battleRoomConnection 0x18`,
`_antiCheatModel 0x20`, `_messageToServerNotificationId 0x28`.

## 5. Startup path

### 5.1 `EosInitializer.Initialize` (`<Initialize>d__4.MoveNext`, `0x10BC210`)

After platform creation/login and `EosPlatformInterfaces.Set(platform)`:
- checks `[EosGlobalModel+0x28]` byte `HasAntiCheat` (`0x10BC859`); if false, skips everything below;
- `iface = EosGlobalModel.PlatformInterfaces.AnticheatInterface`; if null (`op_Equality`) → error path;
- `GetModuleBuildId(ref bool out?, out uint buildId)` → on success logs
  **"AntiCheat interface successfully connected. BuildId = {0}"**;
- `GetSystemConfig(&opts, out int systemConfig)` → stores into `EosGlobalModel.SystemConfig (+0x14)` and logs
  **"AntiCheat system config = {0}, result = {1}"**.

So anti-cheat is initialised lazily during EOS bring-up, before any battle exists. `EosInitializer` lives in
`EosInitializer.Initialize` (`0x10A9DF0` per stale offsets.h; real body in state machine `0x10BC210`).

### 5.2 `StartGameProcessor.Process` — callback registration (`<Process>d__14.MoveNext`, `0x10BCF70`)

Once the auth/startup pipeline reaches the anti-cheat step:
- `builtInModel = StartGameProcessor._builtInModel (+0x68)` → `EosGlobalModel` (via `BuiltInModel+0x68`)
  → `HasAntiCheat` (`[+0x10]`, `0x10BE4B3`);
- if true: `iface = PlatformInterfaces.AnticheatInterface (+0x20)`, creates
  `OnClientIntegrityViolatedCallback` delegate bound to `StartGameProcessor.<Process>b__14_0` and calls
  `AddNotifyClientIntegrityViolated(options, null, callback)` at `0x10BE52F`. Returned notification id is
  **not stored** (no `RemoveNotifyClientIntegrityViolated` call anywhere; lives for process lifetime).
- If `HasAntiCheat` is false, no EOS integrity callback exists at all; ACBU is also not constructed (below).

`EosGlobalUpdater.Update` (`0x9B4EF0` tail-thunk → `0xF1FD90`) only iterates registered updaters; no direct
anti-cheat work.

## 6. Battle runtime — `AntiCheatBattleUpdater` (current RVAs)

### 6.1 Construction (`0xD4DBE0`)

Called from the battle updater-graph builder (`0xA53F3A..0xA585D4`, call at `0xA57DDD`) **only when**
`EosGlobalModel.HasAntiCheat` (`0xA57D65: cmp byte [rax+0x10], 0`). Arguments:
`(eosGlobalModel, battleRoomConnection, registerDisposable)`.
Stores `_eosGlobalModel`, `_battleRoomConnection`, `_antiCheatModel = eosGlobalModel.AntiCheatModel` (+0x28);
creates an `UpdateFunction` around `this.Update` and registers it via `IRegisterDisposable.Register` (slot 1).
Battle model keeps the updater at `+0x3C8`.

### 6.2 `Update` (`0xD4DB90`)

```
model = this._antiCheatModel;
if (model.BeginSessionRequest) {            // byte [model+0x18]
    model.BeginSessionRequest = false;
    this.BeginSession();                    // -> EOS_AntiCheatClient_BeginSession(ClientServer)
}
model = this._antiCheatModel;
if (model.SessionActive) {                  // byte [model+0x19]
    this.ResolveMessagesFromServer();
}
```

`BeginSessionRequest` is the only trigger for `BeginSession`. Note: a literal-store scan over all mapped code
found the `= 0` clear in `Update` but **no `= 1`/register store to `[EosAntiCheatModel+0x18]`**; either the setter
lives in an unmapped generic/native path, is written via a `ref`, or the flag is currently never raised in this
build. Behaviourally: flipping `EosAntiCheatModel.BeginSessionRequest = 1` (with `HasAntiCheat` true and valid
EOS session) forces the session start on the next frame. *(inferred / open item)*

### 6.3 `OnMessageToServer(OnMessageToServerCallbackInfo data)` (`0xD4D4D0`)

- Reads `MessageData` (`ArraySegment<byte>`: array at `[data+8]`, array length `[array+0x18]`).
- If array is null or empty → logs **"AntiCheat MessageToServer data is empty"** and returns.
- Otherwise copies the payload into a fresh `byte[]` and starts the async state machine
  `<SendMessageToServer>d__9` (`SendMessageToServer`, `0xD4DAC0`, `MoveNext` `0xD52A10`).

### 6.4 `SendMessageToServer(byte[] data)` (`0xD4DAC0` / `0xD52A10`)

```
var conn = this._battleRoomConnection;                     // ACBU+0x18
var msg  = new Models.Messages.EOS.AntiCheatClientToServerMessage(data); // ctor 0x4A105E0, field Data:byte[]
var result = await conn.SendMessage(msg);                  // interface dispatch on _battleRoomConnection
if (failed) Log("AntiCheat MessageToServer failed reason=" + reason);
```
`AntiCheatClientToServerMessage.Type` literal = `"anti_cheat_client_to_server"` (from metadata string literals;
field key `"violation_type"` / payload key naming is in serializers). The message travels over the **battle room
connection** as a normal game ECS message — the server is expected to forward it to its EOS AntiCheatServer
(`EOS_AntiCheatServer_ReceiveMessageFromClient`).

### 6.5 `ResolveMessagesFromServer()` (`0xD4D880`)

```
while (true) {
    model = this._antiCheatModel;
    if (!model?.ServerToClientMessages) break;
    if (!Queue<byte[]>.TryDequeue(model.ServerToClientMessages, out data)) break;
    iface = this._eosGlobalModel.PlatformInterfaces.AnticheatInterface;
    var seg = new ArraySegment<byte>(data);
    var res = iface.ReceiveMessageFromServer(new ReceiveMessageFromServerOptions{Data=seg}, 0);
    if (res != 0) Log("AntiCheat ReceiveMessageFromServer failed with errorCode={0}", (int)res);
}
```
(`Queue<byte[]>` shared methods: `TryDequeue` at `0x278A060`, ctor at `0x278A720`.)

### 6.6 `ReceiveMessageFromServer(byte[] data)` (`0xD4D6D0`)

Single-message variant: null/empty guard, builds `ArraySegment<byte>`, calls
`AnticheatInterface.ReceiveMessageFromServer(options, 0)`, logs
`"AntiCheat ReceiveMessageFromServer failed with errorCode={0}"` on failure. (No direct call sites found in
managed code — effectively a helper / dead path; the queue path `ResolveMessagesFromServer` is what runs.)

### 6.7 `EndSession()` (`0xD4D2A0`)

Called when tearing down (no direct call sites found in managed code; likely lifecycle/delegate *(inferred)*):
```
model = this._antiCheatModel;
if (!model.SessionActive) return;
model.SessionActive = false;
Queue<byte[]>.Clear(model.ServerToClientMessages);
model.SecurityViolationDetails = null;
iface = this._eosGlobalModel.PlatformInterfaces.AnticheatInterface;
RemoveNotifyMessageToServer(iface, this._messageToServerNotificationId); // clears notification id
res = iface.EndSession(new EndSessionOptions(), 0);
if (res != 0) Log("AntiCheat EndSession failed with errorCode={0}", (int)res);
```

## 7. Wire messages and battle packet types

### 7.1 ECS messages (type strings from `global-metadata.dat` string literals)

| Managed type | `Type` string | Fields | Sent via |
|---|---|---|---|
| `Models.Messages.EOS.AntiCheatClientToServerMessage` | `anti_cheat_client_to_server` | `Data: byte[]` (raw EOS anti-cheat frame) | `ACBU._battleRoomConnection.SendMessage` |
| `Models.Messages.EOS.ClientIntegrityViolatedMessage` | `client_integrity_violated` | `ViolationType: int` (`AntiCheatClientViolationType`) | `StartGameProcessor._roomConnections` (slot 1 → Send) |

No `anti_cheat_server_to_client` message string exists; the server→client direction uses battle network packets.

### 7.2 `Models.Replication.NetworkPacketHeader.BattleNetworkPacketType`

| value | name | client handling |
|---|---|---|
| 0 | Init | battle handshake |
| 1 | UpdateDiff | state diff |
| 2 | UpdateWhole | full state |
| 3 | Notification | notifications |
| 4 | DebugShots | debug |
| 5 | PhysicsDebug | debug |
| 6 | DelayedResponse | delayed responses |
| **7** | **AntiCheat** | bytes read (max 0x200) → `Queue<byte[]>.Enqueue(EosAntiCheatModel.ServerToClientMessages, bytes)`; sets flag `[updaterCtx+0xA8]+0x10 = 1`; packet stat category 5/6 |
| 8 | WaitForReady | flow control |
| **9** | **SecurityViolation** | string read (max 0x100) → `EosAntiCheatModel.SecurityViolationDetails = str` (`[model+0x20]`) |

(Enum numeric values decoded from the v39 default-value blob: each stored byte is `value << 1`.)

Handling sites:
- `Game.Battle.Network.BattleIncomingPacketsUpdater.Update` (`0x982330`) → `TryReadPacket` (`0x981540`) →
  packet reader body (`0x981647..0x982330`):
  - AntiCheat case around `0x9820D5..0x982114`:
    `model = this._eosAntiCheatModel ([r14+0x98])`; `queue = [model+0x10]`; reads `byte[]` (cap 0x200);
    `Queue<byte[]>.Enqueue(queue, data)` (`0x182789090`); marks `[r14+0xA8]+0x10 = 1` (`0x98215A`).
  - SecurityViolation case around `0x98216C..0x982201`: reads a string with max length `0x100` (256) and stores
    it into `[model+0x20]` (`EosAntiCheatModel.SecurityViolationDetails`), with GC write barrier.
- `Game.Network.SecurityViolationCheckUpdater.TryReadSecurityViolationDetailsFromDroppedRequests` (`0x10E4ED0`)
  re-parses the same packet type 9 payload from dropped-request buffers when the connection closed with 403
  before the normal reader ran.

## 8. Notifications, local checks, and client reaction

### 8.1 What triggers `ClientIntegrityViolated`

EOSSDK (`FAntiCheatClient`) raises `OnClientIntegrityViolated` when its local integrity subsystems or the
anti-cheat backend report a violation. `AntiCheatClientViolationType` (v39 default-value blob, numeric order):

| value | name | error class in game |
|---|---|---|
| 0 | Invalid | — |
| 1 | IntegrityCatalogNotFound | AntiCheatGameFileViolationError |
| 2 | IntegrityCatalogError | AntiCheatGameFileViolationError |
| 3 | IntegrityCatalogCertificateRevoked | AntiCheatGameFileViolationError |
| 4 | IntegrityCatalogMissingMainExecutable | AntiCheatGameFileViolationError |
| 5 | GameFileMismatch | AntiCheatGameFileViolationError |
| 6 | RequiredGameFileNotFound | AntiCheatGameFileViolationError |
| 7 | UnknownGameFileForbidden | AntiCheatGameFileViolationError |
| 8 | SystemFileUntrusted | AntiCheatViolationError |
| 9 | ForbiddenModuleLoaded | AntiCheatViolationError |
| 10 | CorruptedMemory | AntiCheatViolationError |
| 11 | ForbiddenToolDetected | AntiCheatViolationError |
| 12 | InternalAntiCheatViolation | AntiCheatViolationError |
| 13 | CorruptedNetworkMessageFlow | AntiCheatViolationError |
| 14 | VirtualMachineNotAllowed | AntiCheatViolationError |
| 15 | ForbiddenSystemConfiguration | AntiCheatViolationError |

Local checks implied by EOSSDK strings/exports and the type list: signed integrity catalog validation of the
game module and game files (via `IntegrityCatalog*`, `GameFileMismatch`, `RequiredGameFileNotFound`,
`UnknownGameFileForbidden`, `SystemFileUntrusted`), loaded-module blacklist (`ForbiddenModuleLoaded`),
memory tamper (`CorruptedMemory`), tool/debugger detection (`ForbiddenToolDetected`), VM detection
(`VirtualMachineNotAllowed`), forbidden system configuration (`ForbiddenSystemConfiguration`), anti-cheat
protocol framing checks (`CorruptedNetworkMessageFlow`), plus backend-side checks (`QueryServiceStatus` /
`GameStatus`; see §10). Game-specific bypass/allow lists are not configured by the client — it never calls
`AddExternalIntegrityCatalog` or `SetPersistentSetting`.

### 8.2 How the game reacts — `StartGameProcessor.<Process>b__14_0` (`0x10B93B0`)

Callback info layout passed by ref: `[info+8] = ViolationType (int)`, `[info+0x10] = ViolationMessage` (Utf8String).
```
type = data.ViolationType;
msg  = Utf8String.op_Implicit(data.ViolationMessage);   // localized text from EOS
error = CreateAntiCheatViolationError(type, msg);
GameErrorHandler.ShowError(error);                       // 0x10B3790

// optional server report:
gameModel = this._gameModel;                             // StartGameProcessor+0x10
if (gameModel.ConnectionState (+0x58).RegionUserConnectionInfo (+0x28).IsConnected (+0x60)) {
    msg = new ClientIntegrityViolatedMessage(type);
    SendThroughRoomConnections(msg);                     // _roomConnections (+0x38), interface slot 1
}
```
- `CreateAntiCheatViolationError(type, msg)` (`0x10B8A20`): `type in 1..7` → `new AntiCheatGameFileViolationError(msg)`
  (class ptr slot `0x81B3970`); else `new AntiCheatViolationError(msg)` (`0x81B3B08`).
- `IsFixedByGameFilesIntegrityCheck(type)` (`0x10B8E40`): `type in 1..7` → true (used for the "verify game
  files" recommendation hint).
- `GameErrorHandler.ShowError` → `BuildScreenText` / `BuildLocalizedText` / `GetPreciseMessage` /
  `GetRecommendationMessage` / `GetCategoryText` / `ShowAntiCheatViolation` (`0x10B3670`) — error screen using
  `Game.Global.Localization.AntiCheatLocalization` strings (`InterfaceNotFound`, `ModuleNotLoaded`, `Violation`,
  `GameFileViolation`, `SecurityViolationReason`, `Security*Recommendation`).
- `StartGameProcessor.SendViolationType(type)` (`0x10B9190`) is the same report logic extracted into a method
  (gate check `ConnectionState.RegionUserConnectionInfo.IsConnected`, send
  `ClientIntegrityViolatedMessage(type)` via `_roomConnections`); it has no direct call sites in the current
  binary (the callback inlines it) — kept as a callable hook target.

### 8.3 EOSSDK internal behaviour seen in strings (`EOSSDK-Win64-Shipping.dll`)

ASCII / UTF-16 strings inside `FAntiCheatClient`/`FAntiCheatClientSession`/`FAntiCheatClientNull`:
- `EOS_USE_ANTICHEATCLIENTNULL` (env) → `FAntiCheatClientNull` dummy; logs
  "Anti-cheat client protection not active (dummy client)" / "(NullClient)".
- `[AntiCheatClient] Anti-cheat client not available. Verify that the game was started using the anti-cheat
  bootstrapper if you intend to use it.` / `Anti-cheat client not available, using null client` /
  `Anti-cheat client not available. Result code %i (%s).`
- `[AntiCheatClient] EOS_AntiCheatClient_BeginSession: No handler has been bound with AddNotifyMessageToServer.`
  / `A session is already active.` / `called with invalid LocalUserId` /
  `[BeginSession-%03i] Mode: %i` / `PlatformUserId: %s AccessToken: %s`.
- `[AntiCheatClient] PollStatus: Called with NotifyClientIntegrityViolated present, the callback replaces this function`
  (the game uses the callback, not PollStatus).
- `[AntiCheatClient] [PollStatusInternal] Client Violation with Type: %i Message: %s, len: %i` and
  `Calling the ClientIntegrityViolated callback with violation information.`
- `[AntiCheatClient] The message provided by the client-side exceeded our capacity.`
- `[AntiCheatClient] [ReceiveMessageFromServer] Size: %i`.
- Backend plumbing: `QueryServiceStatus`, `GameStatus`, `ClientMessage`, `SendClientMessage`; logs
  "Backend message request completed", "Backend responded with ServiceUnavailable. Waiting %u ms…",
  "Backend responded with unexpected error", "Received backend info message: %s",
  "Backend API called too many times, throttling."
- Backend result strings: `Client integrity violation`, `Corrupt or invalid backend message`,
  `Client is temporarily banned`, `Client is permanently banned`, `Client failed a run-time check`,
  `Anti-cheat client protection not active (NullClient)`.
- Persistence: `settings.bin`, `settings.bin.tmp`, `EasyAntiCheat` (persistent settings directory/name).
- Error names: `EOS_AntiCheat_InvalidMode`, `EOS_AntiCheat_ClientProtectionNotAvailable`,
  `EOS_AntiCheat_ProtectMessageValidationFailed`, `EOS_AntiCheat_ProtectMessageSessionKeyRequired`,
  `EOS_AntiCheat_ClientSandboxIdMismatch`, `EOS_AntiCheat_ClientProductIdMismatch`,
  `EOS_AntiCheat_ClientDeploymentIdMismatch`, `EOS_AntiCheat_ProtectMessageInitializationFailed`,
  `EOS_AntiCheat_DeviceIdAuthIsNotSupported` (the last check rejects DeviceId auth for anti-cheat sessions).
- Anti-cheat config keys/IDs are **not** in the registry or the game's config: platform init receives
  `ProductId` / `SandboxId` / `DeploymentId` from `Game.Start.EosOptions`; the anti-cheat side uses the EOS
  access token from the Connect login (`BeginSession` logs PlatformUserId + AccessToken). Related EOS keys:
  only the `EOS_USE_ANTICHEATCLIENTNULL` env toggle.

### 8.4 EAC EOS bootstrapper layer (separate from EOSSDK)

Game folder contains `start_protected_game.exe` (EAC EOS bootstrapper, 3.99 MB) and:
- `EasyAntiCheat\Settings.json`: `title: "ROB RUN"`, `executable: "ROB RUN.exe"`,
  `productid: 7bac88ee604f45689f68596156b03a67`, `sandboxid: 6e439349f57d46d583e3ef43827245de`,
  `deploymentid: ad3b9ef1c6fb44d1b5339d9dbb2033e9`, `wait_for_game_process_exit: true`,
  `hide_bootstrapper:false`, `hide_gui:false`.
- `EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe` (+ `Certificates\base.bin`, `base.cer`, `runtime.conf`,
  `Localization\*.cfg`, `SplashScreen.png`).
- `fix_eac.bat`: `EasyAntiCheat_EOS_Setup.exe install <productid>` then
  `"%ProgramFiles(x86)%\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe" repair`.
- `%ProgramFiles(x86)%\EasyAntiCheat_EOS` is currently not installed on this machine.

The EOSSDK anti-cheat client refuses to activate when the process was not launched through this bootstrapper
(§8.3); the `EosAntiCheatInitializationError` / `EosAntiCheatModuleNotLoadedError` error types and localization
strings `InterfaceNotFound` / `ModuleNotLoaded` exist in the game for that startup failure path, and
`StartGameErrorCode` carries `AntiCheatInitializationFailed`, `AntiCheatModuleNotLoaded`.

## 9. Server → client mapping: SecurityViolation / AntiCheatViolation / kick / ban

### 9.1 `SecurityViolationError` (403 disconnect)

`Game.Network.SecurityViolationCheckUpdater` (fields: `_battleConnectionInfo 0x10`, `_antiCheatModel 0x18`,
`_gameErrorHandler 0x20`; ctor `0x10E51D0`, `Update 0x10E5110`, `TryReadSecurityViolationDetailsFromDroppedRequests 0x10E4ED0`):

```
info = _battleConnectionInfo;              // GameModel.ConnectionState (+0x58).BattleConnectionInfo (+0x30)
if (info.LastDisconnectReason (+0x64) != 0x193 /* 403 */) return;
if (string.IsNullOrEmpty(_antiCheatModel.SecurityViolationDetails (+0x20)))
    TryReadSecurityViolationDetailsFromDroppedRequests();   // parse dropped requests for packet type 9
error = new SecurityViolationError(_antiCheatModel.SecurityViolationDetails);
_gameErrorHandler.ShowError(error);
```
`TryReadSecurityViolationDetailsFromDroppedRequests` iterates
`_battleConnectionInfo.DroppedRequestsBySecurityViolationDisconnect (+0x68)`, lazily parses each dropped request
via `BattleNetworkPacketExtensions.TryReadBattleNetworkPacketType`, and for **type 9 (SecurityViolation)** reads
a string (max `0x100` = 256 bytes) into `EosAntiCheatModel.SecurityViolationDetails (+0x20)`.
`Network.Connection.RoomConnection.SaveDroppedRequestsBySecurityViolation` (`0x4E17A60`) snapshots the pending
request list into that field when the connection is torn down by a security-violation response.

### 9.2 Room connection "left" response (Auth.dll)

`Network.Connection.RoomConnection` (`Network.dll`):
`TryParseLeftResponse` (`0x4E17DE0`) and `HandleLeftResponse` (`0x4E16C20`) parse the server's close/left
payload (status/header/details), build a formatted reason, and log it with the leave reason literal
`"security_violation"`; `Game.Start.SecurityViolationDetailsRules` (`GetCode 0x910EC0`, `GetHeader 0x911030`,
cctor `0x911130`) classifies a details/header string against static `(header, code)` tables and returns an error
code (default `0x1F7` = 503). `GameStates.RoomConnectionInfo.LastDisconnectReason` (0x64) receives the close
code that `SecurityViolationCheckUpdater` compares to 403.

### 9.3 Kick / Ban

- **Ban (persistent)**: `Game.Network.UserBanCheckUpdater.Update` (`0x10E9700`, ctor `0x10E99F0`) evaluates the
  user's ban data; if the ban end time is in the future it constructs `BanError(bannedUntilTs, reason)` and calls
  `GameErrorHandler.ShowError`. Models: `Models.Models.Ban.BanModel` (`Ban(endTs, reason)`, `IsBanned(now)`),
  `BanReasonDescriptions` (`AbusiveBehavior`, `AbusiveName`, `Cheating`, `Fraud`, `Spamming`, `Deleted`,
  `Security`), fields `ban_end_ts`, `ban_reason`.
- **Battle leave reasons** (`Models.References.PlayerLeaveBattleReasonDescription`): `CheatExit`, `Ban`,
  `SecurityViolation`, `KickFromClanBattle` exist as server-driven battle leave reasons.
- **Kick from battle on cheat**: the server ends the battle/room; client UI path is `SecurityViolationError`
  (code 403) or `SecurityViolation` / `AntiCheatViolation` start errors. `UserBanCheckUpdater` handles account
  bans when returning to the game shell.
- `Game.Start.StartGameErrorCode` values relevant here: `AntiCheatInitializationFailed`,
  `AntiCheatModuleNotLoaded`, `SecurityViolation`, `AntiCheatViolation` (plus `BanError`, `BannedError`,
  `EosAntiCheatInitializationError`, `EosAntiCheatModuleNotLoadedError` error classes).
- `GameErrorHandler.ShowAntiCheatViolation(Game.Start.StartGameError result, string localizedReason)` (`0x10B3670`)
  is the UI entry that renders these error classes.

### 9.4 Who decides what

The client does not classify server verdicts beyond the 403 disconnect + `SecurityViolation` packet string and
the ban record. The EOS AntiCheatServer (server-side, not in this binary) receives the client's relayed EOS
frames, validates integrity/session, and decides kick/ban; the client only renders:
- local integrity callback → `AntiCheatGameFileViolationError` / `AntiCheatViolationError` (+ report to server);
- 403 close + reason → `SecurityViolationError`;
- ban record → `BanError`.

## 10. What the client sends to the server (concrete)

1. `anti_cheat_client_to_server` (`AntiCheatClientToServerMessage.Data: byte[]`): opaque EOS AntiCheat client
   message frames produced by `EOS_AntiCheatClient` via `OnMessageToServer` (session/integrity/heartbeat and
   any client→server anti-cheat protocol data). Payload length equal to EOS `MessageData` segment; empty frames
   are dropped before sending. Sent on the battle room connection for the duration of the battle session.
2. `client_integrity_violated` (`ClientIntegrityViolatedMessage.ViolationType: int`): the EOS
   `AntiCheatClientViolationType` value that fired locally; sent on `_roomConnections` only when
   `ConnectionState.RegionUserConnectionInfo.IsConnected` is true.
3. Regular EOS session bootstrap metadata (outside those messages): Connect ID token/JWT
   (`SetEOSProductUserIdMessage`), room token (`UpdateEOSRoomTokenMessage`), and the EOS platform
   `ProductId` / `SandboxId` / `DeploymentId` from `EosOptions`.

## 11. Notes for the internal tool / guard (analysis only)

- `EosGlobalModel.HasAntiCheat` is the master switch: it gates (a) EOS anti-cheat interface bring-up in
  `EosInitializer` (`GetModuleBuildId`/`GetSystemConfig`), (b) `AddNotifyClientIntegrityViolated` registration
  in `StartGameProcessor.Process`, and (c) construction of `AntiCheatBattleUpdater` in the battle graph builder
  (`0xA57D65`). With it false, no EOS AntiCheatClient API is touched and no EOS frame relay/session exists;
  `EosAntiCheatModel` still exists (empty queue, flags false).
- Even with `HasAntiCheat` true, `AntiCheatBattleUpdater` only starts EOS protection when
  `EosAntiCheatModel.BeginSessionRequest` becomes true; the per-frame `Update` polls it. `SessionActive` is set
  only on `BeginSession` success (`EOS_EResult == 0`).
- `EOS_USE_ANTICHEATCLIENTNULL=1` (process env) switches EOSSDK to `FAntiCheatClientNull`; however with the EAC
  EOS bootstrapper missing the real client also degrades to null client with a logged warning. Either way
  `AddNotifyClientIntegrityViolated` / `BeginSession` may succeed without protection.
- `StartGameProcessor.<Process>b__14_0` (`0x10B93B0`) is the integrity-callback choke point; the reporting leg is
  gated only by `ConnectionState.RegionUserConnectionInfo.IsConnected` (`RoomConnectionInfo+0x60`), and the
  `ClientIntegrityViolatedMessage` send can be suppressed without touching EOSSDK.
- `AntiCheatBattleUpdater.EndSession` (`0xD4D2A0`) is the clean teardown (`RemoveNotifyMessageToServer`,
  `EndSession`, clears queue + `SecurityViolationDetails`); no managed caller was located for it in this build.
- Corrected current-build RVAs for the hooks used in `src\eac_guard.cpp` / `src\offsets.h`:
  `EosInitializer.Initialize` state machine `0x10BC210` (outer method `0x10A9DF0`),
  `StartGameProcessor.SendViolationType 0x10B9190`, `<Process>b__14_0 0x10B93B0`,
  `SecurityViolationCheckUpdater.Update 0x10E5110`, `UserBanCheckUpdater.Update 0x10E9700`,
  `AntiCheatBattleUpdater.Update 0xD4DB90`, `BeginSession 0xD4CF40`, `EndSession 0xD4D2A0`,
  `EosPlatformInterfaces.Set 0x35B72F0`, `EosGlobalModel..ctor 0x35B6ED0`.

## 12. Confidence / open items

- **Proven (disassembly + metadata):** mode 1 (`ClientServer`), API call set (no ProtectMessage/Unprotect/
  peer APIs), callback registration site, ACBU flow (Update/BeginSession/EndSession/OnMessageToServer/
  SendMessageToServer/ResolveMessagesFromServer), message type strings, field/type layout, `ClientIntegrityViolated`
  → error classes → optional report, AntiCheat(7)/SecurityViolation(9) packet handling, 403 → SecurityViolation
  flow, BanError flow, EOSSDK strings/env/bootstrapper dependency.
- **Inferred / open:**
  - writer of `EosAntiCheatModel.BeginSessionRequest = true` (not found as a literal store in mapped code);
  - server-side handling of `anti_cheat_client_to_server` and the exact EOS AntiCheatServer verdict mapping
    (kick vs ban) is outside the client binary;
  - which exact EAC/EOS module the EOSSDK loads from `%ProgramFiles(x86)%\EasyAntiCheat_EOS` (not installed on
    this machine; inferred from bootstrapper strings, `start_protected_game.exe`, and `fix_eac.bat`);
  - `EosAntiCheatModel.ServerToClientMessages` enqueue path proven by code shape (`Queue<byte[]>.Enqueue` on
    `[model+0x10]`) rather than by a runtime trace.
