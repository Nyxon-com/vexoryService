# 2026-12-18 — working path: real EAC user-mode handshake, then service down

## Problem carried over from 2026-12-09

The local `version.dll` responder answers the server with synthetic
`NullClient [5, 8, n]` records. The live backend rejects those: the client is
dropped with `E-0503 SecurityViolationError` at startup, and battle joins end
with `RoomConnection.DisconnectedNetworkPeerPacket battle / Reason = 403` as
soon as the server's first challenge is answered with the fake body.

## Change of approach

Per the pointer "run the actual EAC user-mode clients and let it do the
talking, you just don't need it for the part everybody thinks it's needed for":

1. Let the real EAC user-mode stack (bootstrapper -> injected module ->
   `EasyAntiCheat_EOS` service) do the handshake with the backend during game
   startup. The server trusts this session.
2. Once `[EOS] AntiCheat system config = Iommu, StableOSVersion, DmaRemapping,
   result = Success` appears in `Player.log`, stop `EasyAntiCheat_EOS`
   (`sc stop`, permitted for standard users by the service SDDL) and terminate
   `start_protected_game.exe`.
3. Remove the fake responder files (`version.dll`, `emu_config.ini`) from the
   game folder before launch so they cannot intercept the real handshake.

Implemented as `tools/launch_usermode.ps1`; `tools/launch_unwrapped.bat` is
now a wrapper around it.

## Evidence (2026-12-18)

- 13:57 real launch reference: bootstrapper 13:56:56, module init
  "Launcher finished with 301" 13:57:03.010, `[EOS] AntiCheat interface
  successfully connected. BuildId = 14523` + `AntiCheat system config =
  Iommu, StableOSVersion, DmaRemapping` at 13:57:12.786.
- 13:49/14:07 launcher runs: service stop took effect; EAC processes gone;
  `ROB RUN.exe` stayed up. Via UI automation: main menu -> RUN -> loaded jail
  (`battle-f90bf400`: "Successfully joined room"), FPS 60 / PING 63, no
  `Reason = 403` / `E-0503` in the log. Same result on `battle-846624ba`.
- Stopping the service too early (right after "Launcher finished with 301",
  before the game's EOS init) fails startup with `E-0403
  EosAuthorizationFailed / NoConnection`.
- Launching the bootstrapper with `EOS_USE_ANTICHEATCLIENTNULL=1` (null
  client) loads no service/driver and fails with `E-0502
  EosAntiCheatModuleNotLoaded`.

## Limits (measured, not guessed)

| Probe | Result |
| --- | --- |
| `sc query EasyAntiCheat_EOS` after launcher | STOPPED |
| `EasyAntiCheat_EOS.exe` / `start_protected_game.exe` processes | none |
| `Get-CimInstance Win32_SystemDriver` `EasyAntiCheat_EOSSys` | Stop Pending while game runs; unloaded after game exit |
| `OpenProcess(0x410)` on game | succeeds, but `ReadProcessMemory` -> error 5 |
| Classic injector (`VirtualAllocEx`) on game | fails error 5 |
| Closing the game's `\Device\EasyAntiCheat_EOS` handle (0x8) | driver unloads; game process exits immediately |
| Locking `EasyAntiCheat_EOS.sys` before launch | bootstrapper aborts: error 30005 / "powershell.exe is preventing EAC from starting" |

So this mode removes the EAC user-mode service and launcher, and keeps the
server-authenticated session alive, but the kernel driver remains resident
(Stop Pending) and still blocks external memory access/injection until the game
exits. It is not a driverless EAC; it is the real user-mode client doing the
talking with the service shut down after init.
