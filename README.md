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
- `src/skin_changer.cpp/.h`, `src/skin_icons.inl` — skin changer and its baked icon atlas; source assets in `assets/skin_icons.png/.json`, extracted via `scripts/extract_skin_assets.py`
- `src/world_esp.cpp/.h`, `src/world_catalog.inl` — world/item/cargo/base value ESP with baked item icon catalog (`scripts/extract_world_icons.py`); includes inventory value overlays and per-category distance/value filters
- `tests/` — unit + integration suites wired into CTest (includes `skin_changer_tests.cpp` / `RRSkinChangerTests`, `world_esp_tests.cpp`)
- `dump/`, `analysis/`, `docs/analysis/eac/` — IL2CPP dump output, EAC RVA analysis indexes, and EAC security/ban-cause/network research notes
- `friend/` — ready-to-ship loader package layout (see `friend/README.txt`)
- `eac_emulator_hj/` — EAC emulator package: `eac-emulator/` (EACServer.exe, EOSSDK wrapper, install/play/uninstall scripts), `wrap/` (EOSSDK wrapper build), `stub/` (eac_stub.exe), `launch_hj.bat`
- `assets/models_src/` — source FBX models and textures (`garam`, `sahur`); baked output lives in `src/character_models_data.inl` / `src/character_models.h` via `scripts/bake_character_models.py`

Run `build.bat` from the folder root. Outputs land in `build/` and `bin/`; prebuilt artifacts (`build/RobRunInternal.dll`, `build/RobRunLoader.exe`, test executables, `bin/` drop) are committed as-built. Tests: `ctest --test-dir build -C Release`.

## RobRun_Spoofer

- `src/` — spoofer UI and driver orchestration (`spoofer.cpp`, `main.cpp`), kernel filter `src/driver/disk_filter.c`, SinMapper bridge
- `vendor/` — ImGui, SinMapper (modified fork of armvirus/SinMapper), sweeper, fav usermode helpers
- `resources/` — ROB RUN plans, EAC analysis docs, manifest
- `vmx86.sys` — bundled VMware driver used by the VM path

Run `build.bat` from the folder root. Prebuilt outputs are committed in `build/`: `NyxoriaSpoofer.exe`, `VerifyIdentity.exe`, `StorFilter.sys`, mapper and object files.

## RobRun_Emulator

- `src/` — `version.dll` proxy and EOS AntiCheat hooks (`eos_ac_hooks.cpp`, `heartbeat_relay.cpp`)
- `tools/` — `launch_usermode.ps1`, `launch_unwrapped.bat`, `diff_frames.py`
- `config/emu_config.ini`, `docs/` — session notes

See `RobRun_Emulator/README.md` for the current working launch path. Configure with CMake x64; prebuilt `build/bin/Release/version.dll` and the CMake tree are committed.

## Notes

- Whole working trees are committed as-built: build directories, compiled binaries, object intermediates, logs, archives, dumps and analysis caches included. No `.gitignore` filtering in this repo.
- `.git` metadata inside `vendor/SinMapper` is stripped; the vendored tree is the locally modified copy used by the spoofer build, so the nested upstream git directory itself is not in the repo.
