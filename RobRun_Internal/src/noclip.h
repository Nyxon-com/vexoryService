#pragma once
#include "config.h"

namespace rr::noclip {

bool Initialize();
bool EnsureMainThreadHook();
void OnMainThreadTick(void* unityEntry);
void SaveAnchor();
bool TeleportTo(const Vec3& pos);
bool SyncToServerPosition();
void SetLocalSafeDoorUnlocked(bool unlocked);
void RequestTeleport(const Vec3& pos);
void RequestSyncToServer();
void RequestSafeDoorState(bool unlocked);
void SetMainThreadExtraCallback(void (*callback)());

} // namespace rr::noclip
