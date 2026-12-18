# robrun_eac_emu

ROB RUN (Steam 4262460) anti-cheat launch tooling.

## Working path (2026-12-18): real EAC user-mode handshake, then EAC service down

The local fake responder built in `version.dll` cannot pass the live backend:
the server expects messages produced by the real EAC user-mode client (the
capture diff showed the body is not reproducible locally; every fake reply is
dropped with `E-0503 SecurityViolationError` / `Reason = 403`). What works is
letting the **real EAC user-mode client** do the talking, then stopping the
EAC user-mode service and bootstrapper as soon as the session is initialised:

```powershell
tools\launch_usermode.ps1        # or the wrapper: tools\launch_unwrapped.bat
```

Steps performed by the launcher:

1. Moves any `version.dll` / `emu_config.ini` fake-responder files out of the
   game folder (as `*.eac-emu-bak-<timestamp>`). They must not be loaded while
   the real client initialises.
2. Starts the game through `start_protected_game.exe` (the EAC bootstrapper),
   so the real EAC user-mode module is injected and completes the backend
   handshake (`[EOS] AntiCheat interface successfully connected`,
   `[EOS] AntiCheat system config = ... result = Success`).
3. As soon as that init line appears in `Player.log`, runs
   `sc stop EasyAntiCheat_EOS` (allowed for standard users by the service DCL)
   and terminates `start_protected_game.exe`.
4. Leaves `ROB RUN.exe` running with the authenticated session.

Verified 2026-12-18 (new account, real 1.20.0.3 SDK, EAC build 14523):
launcher exit 0, `EasyAntiCheat_EOS` STOPPED, no `EasyAntiCheat_EOS.exe` /
`start_protected_game.exe` processes, game reached the menu, joined
`battle-f90bf400` and stayed in-match. The game keeps sending valid anti-cheat
traffic because the in-game user-mode client already owns the channel.

### Limits of this path

- **Kernel driver stays loaded while the game runs.** After the service stop
  `EasyAntiCheat_EOSSys` goes to `Stop Pending` and its protections remain
  active until `ROB RUN.exe` exits (the game holds a handle to
  `\Device\EasyAntiCheat_EOS`; closing that handle externally kills the game).
  External `VirtualAllocEx` / `ReadProcessMemory` on the game process therefore
  still fail with `ACCESS_DENIED` (error 5) in this state, so the classic
  external injector cannot attach during the session. In-process loaders
  (e.g. a DLL loaded by the game at startup) are the only route left for code
  in the game process; the driver is not removed, only the EAC user-mode
  service/bootstrapper are down.
- Do **not** launch the game directly without `start_protected_game.exe`:
  no EAC module means `E-0501`/`E-0502` (the EAC module is load-bearing).
- Stopping `EasyAntiCheat_EOS` **before** the `AntiCheat system config` line
  aborts EOS startup (`E-0403 AuthorizationFailed NoConnection`).
- The old fake-responder path (deploying `version.dll` + `emu_config.ini` and
  launching directly with `-eac-nop-loaded -noeac`) still produces `E-0503`;
  it is kept below only for reference.

---

## Legacy fake responder (cannot satisfy the live server)

Proxy `version.dll` for ROB RUN. It hooks the EOS AntiCheatClient exports in
`EOSSDK-Win64-Shipping.dll` and answers the game-to-server anti-cheat channel
locally, so the game can start without the real EasyAntiCheat driver/blob.

## Why you got insta-kicked (403) on join — and what changed

Evidence: game folder `eac_emu.log` (19:17 session) + `Player.log`.

```
19:17:32.812  server SYN            -> client SYN-ACK (nonce)
19:17:33.149  server SYN-ACK        -> client READY
19:17:33.380  server data seq=0: Layer-2 [group=6, msg=10]
              -> ACK + NullClient response [5, 8, 1] (tx_seq=1)
19:17:33.629  server ACK ack_seq=1  (transport-level accept only)
19:17:33.877  battle server: RoomConnection.Disconnected, Reason = 403
```

The battle server accepted the transport frames, then severed the peer 248 ms
after the first Layer-2 response. Three defects were in the responder:

1. **Only the first challenge was ever answered.** `!null_client_sent` gated all
   replies: every later server record (next heartbeat challenge included) got a
   transport ACK but no Layer-2 reply. Silence after a challenge = kick.
   **Fix:** answer every new server record (`rx_seq` tracked); retransmits of an
   already-answered `rx_seq` stay ACK-only. The response counter now increments
   (1, 2, 3...) instead of replaying `1`.
2. **ACK+data frames dropped their payload.** A frame with the Ack bit set was
   handled as pure ACK (`else if`), so a piggybacked data payload was never decoded.
   **Fix:** record the ACK, then fall through and decode the payload.
3. **Stale game config.** The launcher only copied `emu_config.ini` if missing, so
   the game folder kept an obsolete config (no `EnableChallengeResponder`, no
   `SendSyntheticHeartbeat`). **Fix:** launcher always deploys current config,
   previous file kept as `emu_config.ini.bak`.

Honest limit, stated in `Documents\byss\analysis\eac_findings.md` and still true:
defects 1-3 are real responder bugs, but a fully local fake cannot forge a
server-valid signed heartbeat if the backend validates blob3 attestation content
(transport ACK ≠ content acceptance). Defect 1's fix covers repeated challenges;
whether the `[5, 8, n]` NullClient body itself passes backend validation is
**unverified** until a legit session is captured and diffed (next section).
Do not claim battle-join works until that diff exists and a join survives.

## Capture a legit session (ground truth)

1. Set `CaptureMode=1` in the deployed `emu_config.ini` (game folder).
2. Launch the game **legitimately** (Steam → `start_protected_game.exe`, real EAC
   loaded — not `launch_unwrapped.bat`). Capture mode is passthrough: the real
   client answers, this DLL only logs `FROM_SERVER` / `TO_SERVER` hex frames.
3. Join a battle, play a minute, quit. Log is game-folder `eac_emu.log`.
4. Set `CaptureMode=0` again.
5. Diff:

```powershell
python tools\diff_frames.py <capture-log> <emulator-log>
```

Compare the first server record and the client's first Layer-2 reply: group/msg,
body length, counter/echo fields. Whatever the real client puts there is what the
responder must reproduce — wire format first, crypto second (if the real reply body
is opaque/encrypted per session, local emulation cannot pass and the remaining
paths are woofer-only legit play or an external relay with a real client).

## Layout

```text
CMakeLists.txt
config/
  emu_config.ini           deployed copy goes beside version.dll in the game folder
include/
  detour.hpp               inline/IAT hook engine
  eos_ac_hooks.hpp         EOS ABI types, EmuConfig, runtime interface
src/
  dllmain.cpp              DllMain -> initialize/shutdown runtime
  proxy_version.cpp        version.dll exports forwarded to the real system DLL
  detour.cpp, eos_ac_hooks.cpp, heartbeat_relay.cpp (wire protocol + responder)
  version.def
tools/
  launch_unwrapped.bat     build + deploy + launch ROB RUN.exe bypassing the protected launcher
  diff_frames.py           decode/compare eac_emu.log FROM_SERVER/TO_SERVER frames
build/                     CMake output (bin/Release/version.dll)
docs/                      analysis notes
```

## Build & deploy

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
# deploy: build\bin\Release\version.dll + config\emu_config.ini -> game folder
# (tools\launch_unwrapped.bat does build+deploy+launch when run from this repo)
```

## Config (`emu_config.ini`)

| Key | Default | Meaning |
| --- | --- | --- |
| `EnableChallengeResponder` | 1 | Answer server challenges locally (EOS wire protocol) |
| `SendSyntheticHeartbeat` | 0 | Extra unrequested `EACH` frames when idle (keep 0 once handshake is live) |
| `HeartbeatIntervalMs` | 5000 | Synthetic heartbeat interval when enabled |
| `UseExternalRelay` | 0 | 1 = forward server blobs to a UDP relay instead of local responder |
| `CaptureMode` | 0 | 1 = passthrough logging only (real EAC must be running) |
| `EnableFileLog` | 1 | Write `eac_emu.log` in the game folder |

Verified 2026-12-09: Release build clean; proxy exports identical to previous
build (17/17); deployed to game folder (old DLL/config backed up as
`*.bak-20261209-2119`); unwrapped launch smoke reached hook installation
28/28 with no startup failure. Battle join after the responder fixes is the
user-side check (`Player.log` must no longer show `Reason = 403` at join).
