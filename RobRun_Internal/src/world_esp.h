#pragma once
#include <cstddef>
#include <cstdint>

namespace rr { struct Config; struct Vec3; }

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
bool DrawCargoIconByIndex(size_t index, float x, float y, float maxW, float maxH, uint32_t color = 0xFFFFFFFFu);
const char* LookupItemName(const char* itemId);
const char* LookupCargoName(const char* cargoId);
const char* LookupBuildingName(const char* buildingId, int kindHint = -1);
const char* LookupVehicleName(const char* vehicleId);

size_t GetCargoCatalogCount();
const char* GetCargoCatalogId(size_t index);
const char* GetCargoCatalogName(size_t index);
uint8_t GetCargoCatalogRarity(size_t index);
int FindCargoCatalogIndex(const char* cargoId);
uint8_t LookupCargoRarity(const char* cargoId, int32_t runtimeRare = -1);
const char* CargoRarityName(uint8_t rarity);
uint32_t CargoRarityColorRgba(uint8_t rarity);

bool IsCargoCatalogSelected(const Config& cfg, size_t index);
void SetCargoCatalogSelected(Config& cfg, size_t index, bool enabled);
bool IsCargoFilterSelected(const Config& cfg, int catalogIndex, bool isEventSpawn);
void SetAllCargoFilters(Config& cfg, bool enabled);
void ToggleRarityCargoFilters(Config& cfg, uint8_t rarity);
bool HasAllRarityCargoSelected(const Config& cfg, uint8_t rarity);
size_t CountSelectedCargoFilters(const Config& cfg);

// Regression verification hooks over shared container-key, slot-unpacking, and plot-valuation paths.
struct PlotEvalTestSummary {
    bool found = false;
    bool occupied = false;
    int32_t spotIndex = 0;
    int64_t knownTotal = 0;
    int64_t itemsValue = 0;
    int64_t cargoValue = 0;
    int64_t tablesValue = 0;
    int64_t dirtyCash = 0;
    int64_t cleanCash = 0;
    int stockedX = 0;
    int stockedY = 0;
    int awaitingInventories = 0;
    int totalStorage = 0;
    int breachedStorage = 0;
    int totalRacks = 0;
    int filledRacks = 0;
    int buildingCount = 0;
};

bool UnpackSlotIntForTest(void* slotIntModel, int32_t& outVal);
bool ResolveStorageInventoryIdForTest(void* boxModel, bool isPlotContainer,
                                      void* masterDict, void* byInvDict,
                                      int32_t& outModelId, int32_t& outInvId);
bool EvaluatePlotForTest(void* battleEntities, void* worldEntities,
                         const Vec3& playerPos, PlotEvalTestSummary& outSummary);

void OnMainThreadTick();
void RenderOverlay();
void ShutdownOnMainThread();

} // namespace rr::world_esp
