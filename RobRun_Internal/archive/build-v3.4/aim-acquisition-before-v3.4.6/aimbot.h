#pragma once

namespace rr::aimbot {

bool Initialize();
void OnMainThreadTick();
void OnCameraRender(void* camera);
void ShutdownOnMainThread();
void RenderOverlay();

} // namespace rr::aimbot
