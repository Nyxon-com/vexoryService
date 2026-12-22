#pragma once
#include <cstdint>

namespace rr::world_esp {

// Pure calculation & formatting helpers (exposed for unit tests).
struct DecoderEstimate {
    int uncommon = 0;
    int epic = 0;
    int legendary = 0;
};

inline constexpr DecoderEstimate EstimateDecoders(int defensePoints) {
    if (defensePoints <= 0) return {};
    return {defensePoints, (defensePoints + 2) / 3, (defensePoints + 4) / 5};
}

void FormatCurrency(int64_t amount, char* out, size_t capacity);
bool ShouldDisplayPlayerInventoryValue(bool espEnabled, bool featureEnabled, bool isLocalPlayer);

bool DrawItemIconById(const char* itemId, float x, float y, float maxW, float maxH, uint32_t color = 0xFFFFFFFFu);
bool DrawCargoIconById(const char* cargoId, float x, float y, float maxW, float maxH, uint32_t color = 0xFFFFFFFFu);
const char* LookupItemName(const char* itemId);
const char* LookupCargoName(const char* cargoId);
const char* LookupBuildingName(const char* buildingId, int kindHint = -1);
const char* LookupVehicleName(const char* vehicleId);

void OnMainThreadTick();
void RenderOverlay();
void ShutdownOnMainThread();

} // namespace rr::world_esp
