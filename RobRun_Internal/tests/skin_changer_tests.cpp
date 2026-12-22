#include "skin_changer.h"
#include "config.h"
#include "settings.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

namespace {

int g_checks = 0;

void Check(bool ok, const char* msg) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        std::exit(1);
    }
}

void TestCatalogAndUvs() {
    using Cat = rr::skinchanger::Category;
    const size_t masks = rr::skinchanger::GetCategoryCount(Cat::Masks);
    const size_t male = rr::skinchanger::GetCategoryCount(Cat::CostumesMale);
    const size_t female = rr::skinchanger::GetCategoryCount(Cat::CostumesFemale);
    const size_t bags = rr::skinchanger::GetCategoryCount(Cat::Bags);

    Check(masks == 36, "all 36 selectable masks decoded");
    Check(male == 37, "all 37 male costumes decoded");
    Check(female == 37, "all 37 female costumes decoded");
    Check(bags == 23, "all 23 bags decoded");

    const size_t expectedCounts[] = {masks, male, female, bags};
    for (int c = 0; c < 4; ++c) {
        const auto cat = static_cast<Cat>(c);
        for (size_t i = 0; i < expectedCounts[c]; ++i) {
            const auto* item = rr::skinchanger::GetCategoryItem(cat, static_cast<int>(i));
            Check(item != nullptr, "item pointer present");
            Check(item->category == cat, "item category matches bucket");
            Check(item->categoryIndex == i, "item category index matches position");
            Check(item->id && item->id[0] != '\0', "non-empty item id");
            Check(item->name && item->name[0] != '\0', "non-empty localized item name");
            Check(item->rarity <= 6, "rarity within 0..6");
            Check(item->u0 >= 0.0f && item->u1 <= 1.0f && item->u0 < item->u1, "valid U bounds");
            Check(item->v0 >= 0.0f && item->v1 <= 1.0f && item->v0 < item->v1, "valid V bounds");
            Check(item->width > 0 && item->height > 0, "positive icon dimensions");

            int foundIdx = -1;
            const auto* byId = rr::skinchanger::FindById(cat, item->id, &foundIdx);
            Check(byId == item && foundIdx == static_cast<int>(i), "FindById roundtrip matches");
        }
    }

    // Out of bounds returns null cleanly.
    Check(rr::skinchanger::GetCategoryItem(Cat::Masks, -1) == nullptr, "negative index returns nullptr");
    Check(rr::skinchanger::GetCategoryItem(Cat::Masks, 999) == nullptr, "overflow index returns nullptr");

    // Male / Female costume pairing.
    const int pairedFemale = rr::skinchanger::FindEquivalentCostumeIndex(Cat::CostumesMale, 0, Cat::CostumesFemale);
    Check(pairedFemale >= 0, "male costume pairs to female costume");
    const auto* maleItem = rr::skinchanger::GetCategoryItem(Cat::CostumesMale, 0);
    const auto* femaleItem = rr::skinchanger::GetCategoryItem(Cat::CostumesFemale, pairedFemale);
    Check(maleItem && femaleItem && std::strcmp(maleItem->name, femaleItem->name) == 0,
          "paired male and female costumes share localized name");
}

void TestAtlasDecodingAndRelease() {
    uint32_t w = 0, h = 0;
    const uint32_t* pixels = rr::skinchanger::GetPreviewAtlasPixels(&w, &h);
    Check(pixels != nullptr, "atlas pixels decode from embedded PNG");
    Check(w == 1024 && h == 576, "atlas dimensions match 1024x576");

    // Verify multiple distinct tiles across categories have visible non-transparent pixels.
    for (int c = 0; c < 4; ++c) {
        const auto* item = rr::skinchanger::GetCategoryItem(static_cast<rr::skinchanger::Category>(c), 0);
        Check(item != nullptr, "sample category item present");
        const uint32_t sx = static_cast<uint32_t>(item->u0 * static_cast<float>(w));
        const uint32_t sy = static_cast<uint32_t>(item->v0 * static_cast<float>(h));
        uint32_t opaquePixels = 0;
        for (uint32_t dy = 0; dy < item->height; ++dy) {
            for (uint32_t dx = 0; dx < item->width; ++dx) {
                const uint32_t px = pixels[(sy + dy) * w + (sx + dx)];
                if ((px >> 24) > 0) ++opaquePixels;
            }
        }
        Check(opaquePixels > 100, "atlas tile contains real opaque icon artwork");
    }

    auto diag = rr::skinchanger::GetDiagnostics();
    Check(diag.catalogReady && diag.atlasReady, "diagnostics report catalog and atlas ready");
    rr::skinchanger::ReleasePreviewAtlas();
    diag = rr::skinchanger::GetDiagnostics();
    Check(!diag.atlasReady, "ReleasePreviewAtlas frees preview pixel buffer");
    // Re-decode on demand succeeds cleanly into the stable fixed buffer.
    Check(rr::skinchanger::EnsurePreviewAtlas(), "preview atlas re-decodes cleanly after release");
    uint32_t w2 = 0, h2 = 0;
    const uint32_t* again = rr::skinchanger::GetPreviewAtlasPixels(&w2, &h2);
    Check(again != nullptr && w2 == w && h2 == h && again[0] == pixels[0],
          "re-decoded atlas matches the original pixels after release");
    Check(rr::skinchanger::GetPreviewAtlasPixels(&w2, &h2) == again,
          "preview atlas exposes one stable buffer across frames");
    rr::skinchanger::ReleasePreviewAtlas();
}

void TestSettingsPersistence() {
    namespace fs = std::filesystem;
    const fs::path tempDir = fs::temp_directory_path() / "rr_skinchanger_profile_test";
    std::error_code ec;
    fs::remove_all(tempDir, ec);
    rr::settings::testing::SetProfileDirectory(tempDir.wstring());

    rr::g_cfg = rr::Config{};
    rr::g_cfg.skinChangerEnabled = true;
    rr::g_cfg.skinMaskIndex = 12;
    rr::g_cfg.skinBodyIndex = 5;
    rr::g_cfg.skinFBodyIndex = 7;
    rr::g_cfg.skinBagIndex = 9;
    rr::g_cfg.skinForceShowMask = false;
    rr::g_cfg.skinForceShowBag = false;
    rr::g_cfg.skinPairCostumes = false;
    Check(rr::settings::Save(1), "save profile with skinchanger choices");

    rr::g_cfg = rr::Config{};
    Check(rr::settings::Load(1), "load profile restores skinchanger choices");
    Check(rr::g_cfg.skinChangerEnabled == true, "skinChangerEnabled persisted");
    Check(rr::g_cfg.skinMaskIndex == 12, "skinMaskIndex persisted");
    Check(rr::g_cfg.skinBodyIndex == 5, "skinBodyIndex persisted");
    Check(rr::g_cfg.skinFBodyIndex == 7, "skinFBodyIndex persisted");
    Check(rr::g_cfg.skinBagIndex == 9, "skinBagIndex persisted");
    Check(rr::g_cfg.skinForceShowMask == false, "skinForceShowMask persisted");
    Check(rr::g_cfg.skinForceShowBag == false, "skinForceShowBag persisted");
    Check(rr::g_cfg.skinPairCostumes == false, "skinPairCostumes persisted");

    rr::settings::ResetToDefaults();
    Check(rr::g_cfg.skinChangerEnabled == false && rr::g_cfg.skinMaskIndex == -1 &&
          rr::g_cfg.skinBodyIndex == -1 && rr::g_cfg.skinFBodyIndex == -1 && rr::g_cfg.skinBagIndex == -1,
          "ResetToDefaults restores default skinchanger values");

    fs::remove_all(tempDir, ec);
}

} // namespace

int main() {
    TestCatalogAndUvs();
    TestAtlasDecodingAndRelease();
    TestSettingsPersistence();
    std::printf("PASS: %d skinchanger checks\n", g_checks);
    return 0;
}
