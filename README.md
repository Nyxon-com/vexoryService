# vexoryService

ROB RUN (Steam AppID 4262460) tooling monorepo: internal cheat DLL + loader, HWID spoofer, and EAC emulation / launch tooling. Three independent projects, one folder each.

| Folder | What it is | Build |
|---|---|---|
| [`RobRun_Internal/`](RobRun_Internal) | IL2CPP internal cheat: ESP, aimbot, silent aim, noclip, weapon ESP, aim prediction, EAC guard, kernel delivery | `build.bat` (MSVC x64 + CMake/Ninja) |
| [`RobRun_Spoofer/`](RobRun_Spoofer) | User-mode + kernel HWID spoofer (SMBIOS, disk, GPU, EDID, NDIS, RAM, network), SinMapper driver mapping, ImGui UI | `build.bat` (MSVC x64 + WDK headers) |
| [`RobRun_Emulator/`](RobRun_Emulator) | EAC launch tooling: `version.dll` EOS AntiCheat proxy, user-mode handshake launcher, frame diff tools | CMake (x64) |

## RobRun_Internal

- `src/` — DLL source (`RobRunInternal.dll`), `loader/` — `RobRunLoader.exe`
- `KernelDelivery/` — `WmPort` mapper, `SmxRing` signed driver package, `kernel_inject` client, `rr_mapper`
- `tests/` — unit + integration suites wired into CTest
- `dump/`, `analysis/` — IL2CPP dump output and EAC RVA analysis indexes
- `friend/` — ready-to-ship loader package layout (see `friend/README.txt`)

Run `build.bat` from the folder root. Outputs land in `build/` and `bin/` (not tracked). Tests: `ctest --test-dir build -C Release`.

## RobRun_Spoofer

- `src/` — spoofer UI and driver orchestration (`spoofer.cpp`, `main.cpp`), kernel filter `src/driver/disk_filter.c`, SinMapper bridge
- `vendor/` — ImGui, SinMapper (modified fork of armvirus/SinMapper), sweeper, fav usermode helpers
- `resources/` — ROB RUN plans, EAC analysis docs, manifest
- `vmx86.sys` — bundled VMware driver used by the VM path

Run `build.bat` from the folder root. Outputs: `build/NyxoriaSpoofer.exe`, `build/VerifyIdentity.exe`, `build/StorFilter.sys`.

## RobRun_Emulator

- `src/` — `version.dll` proxy and EOS AntiCheat hooks (`eos_ac_hooks.cpp`, `heartbeat_relay.cpp`)
- `tools/` — `launch_usermode.ps1`, `launch_unwrapped.bat`, `diff_frames.py`
- `config/emu_config.ini`, `docs/` — session notes

See `RobRun_Emulator/README.md` for the current working launch path. Configure with CMake x64; output `version.dll` lands in `build/` (not tracked).

## Notes

- Build outputs, `.obj`/`.pdb`/`.ilk` intermediates and local CMake trees stay untracked in every project.
- `.git` metadata inside `vendor/SinMapper` is stripped; the vendored tree is the locally modified copy used by the spoofer build.
