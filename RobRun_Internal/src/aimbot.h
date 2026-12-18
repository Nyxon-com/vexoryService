#pragma once
#include <cstdint>

namespace rr::aimbot {

struct AcquisitionDiagnostics {
    uint64_t generation = 0;
    uint32_t candidates = 0, positioned = 0;
    uint32_t invalidModel = 0, noPosition = 0, invalidDistance = 0;
    uint32_t outsideRange = 0, outsideView = 0, noMetadata = 0;
    uint32_t dead = 0, teammate = 0, civilian = 0, noAimPoint = 0, missingHead = 0, outsideFov = 0;
    uint32_t inFov = 0, visibilityBlocked = 0, visibilityUnavailable = 0, selected = 0;
    uint32_t pointRejects = 0;
    uint8_t lastPointReject = 0; // target_point::Reject of the most recent rejected point
    float nearestDistanceM = -1.0f, nearestFovPx = -1.0f;
    float maxDistanceM = 0.0f, radiusPx = 0.0f;
    bool traceRequired = false, traceOriginAvailable = false;
};

AcquisitionDiagnostics GetAcquisitionDiagnostics();
bool Initialize();
void OnMainThreadTick();
void OnCameraRender(void* camera);
void ShutdownOnMainThread();
void RenderOverlay();

} // namespace rr::aimbot
