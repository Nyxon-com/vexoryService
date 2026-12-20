#pragma once
#include <cstdint>
#include <cstddef>

namespace rr::skinchanger {

enum class Category : uint8_t {
    Masks = 0,
    CostumesMale = 1,
    CostumesFemale = 2,
    Bags = 3,
};

struct ItemInfo {
    uint16_t index = 0;         // Global index in atlas catalog
    uint16_t categoryIndex = 0; // Index within category (0..N-1)
    Category category = Category::Masks;
    uint8_t gender = 0;         // 0 = male/unisex, 1 = female
    uint8_t rarity = 1;         // 0..6 matching game RarityItem
    const char* id = "";
    const char* name = "";
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;
    uint16_t width = 60;
    uint16_t height = 60;
};

enum class State {
    Disabled,
    Ready,
    Active,
    WaitingRuntime,
    Unsupported,
    Failed,
};

struct Diagnostics {
    State state = State::Disabled;
    bool hooked = false;
    bool catalogReady = false;
    bool atlasReady = false;
    uint32_t masksResolved = 0;
    uint32_t bodiesMaleResolved = 0;
    uint32_t bodiesFemaleResolved = 0;
    uint32_t bagsResolved = 0;
    uint64_t hookHits = 0;
    const char* detail = "Default skin.";
};

// Catalog & Atlas preview API (callable cleanly from menu & unit tests)
size_t GetCategoryCount(Category category);
const ItemInfo* GetCategoryItem(Category category, int categoryIndex);
const ItemInfo* FindById(Category category, const char* id, int* outCategoryIndex = nullptr);
int FindEquivalentCostumeIndex(Category fromCategory, int fromIndex, Category toCategory);

// Lazily decodes embedded PNG preview atlas into stable RGBA buffer for renderer::DrawImageRgba.
bool EnsurePreviewAtlas();
const uint32_t* GetPreviewAtlasPixels(uint32_t* outWidth = nullptr, uint32_t* outHeight = nullptr);
void ReleasePreviewAtlas();

// Lifecycle & Runtime Hooks (Unity main thread / Clean unload)
void OnMainThreadTick();
void ShutdownOnMainThread();
void NotifySelectionChanged();

State CurrentState();
Diagnostics GetDiagnostics();
const char* StateName(State state);
const char* RarityName(uint8_t rarity);
uint32_t RarityColorRgba(uint8_t rarity);

} // namespace rr::skinchanger
