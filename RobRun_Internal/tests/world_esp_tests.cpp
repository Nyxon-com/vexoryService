#include "world_esp.h"
#include "il2cpp.h"
#include "renderer.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace rr::il2cpp {
Il2CppClass* FindClass(const char*, const char*, const char*) { return nullptr; }
const MethodInfo* FindMethod(Il2CppClass*, const char*, int) { return nullptr; }
void* GetMethodPointer(const MethodInfo*) { return nullptr; }
bool ResolveInstanceFieldOffset(void*, const char*, uint32_t*) { return false; }
bool ReadInstancePointer(void*, const char*, void**) { return false; }
bool ReadTransformPos(void*, Vec3&) { return false; }
} // namespace rr::il2cpp

namespace {
int checks = 0;
int drawCalls = 0;
uint32_t lastW = 0, lastH = 0;
float lastU0 = 0, lastV0 = 0, lastU1 = 0, lastV1 = 0;

void Check(bool ok, const char* msg) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        std::exit(1);
    }
}
} // namespace

namespace rr::renderer {
int GetScreenWidth() { return 1920; }
int GetScreenHeight() { return 1080; }
uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return static_cast<uint32_t>(r) | (static_cast<uint32_t>(g) << 8) |
           (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(a) << 24);
}
void DrawRectFilled(float, float, float, float, uint32_t) {}
void DrawRoundedRectFilled(float, float, float, float, float, uint32_t) {}
void DrawRoundedRectOutline(float, float, float, float, float, float, uint32_t) {}
void DrawText(float, float, uint32_t, const char*, float) {}
void DrawTextShadowed(float, float, uint32_t, const char*, float) {}
float MeasureTextWidth(const char* text, float scale) {
    return text ? static_cast<float>(std::strlen(text)) * 8.0f * scale : 0.0f;
}
float GetTextHeight(float scale) { return 14.0f * scale; }
bool DrawImageRgba(const uint32_t* pixels, uint32_t texW, uint32_t texH,
                   float, float, float w, float h,
                   float u0, float v0, float u1, float v1, uint32_t) {
    ++drawCalls;
    lastW = texW;
    lastH = texH;
    lastU0 = u0;
    lastV0 = v0;
    lastU1 = u1;
    lastV1 = v1;
    return pixels != nullptr && w > 0.0f && h > 0.0f &&
           u0 >= 0.0f && v0 >= 0.0f && u1 <= 1.0f && v1 <= 1.0f && u1 > u0 && v1 > v0;
}
} // namespace rr::renderer

int main() {
    using namespace rr::world_esp;

    // 1. Decoder count estimation matching in-game math (ceil(def/1), ceil(def/3), ceil(def/5))
    {
        const auto d15 = EstimateDecoders(15);
        Check(d15.uncommon == 15 && d15.epic == 5 && d15.legendary == 3, "15 def -> 15 u, 5 e, 3 l");
        const auto d5 = EstimateDecoders(5);
        Check(d5.uncommon == 5 && d5.epic == 2 && d5.legendary == 1, "5 def -> 5 u, 2 e, 1 l");
        const auto d0 = EstimateDecoders(0);
        Check(d0.uncommon == 0 && d0.epic == 0 && d0.legendary == 0, "0 def -> zero decoders");
        const auto d16 = EstimateDecoders(16);
        Check(d16.uncommon == 16 && d16.epic == 6 && d16.legendary == 4, "16 def rounds up properly");
    }

    // 2. Currency formatting
    {
        char buf[64]{};
        FormatCurrency(0, buf, sizeof(buf));
        Check(std::strcmp(buf, "$0") == 0, "format 0 currency");
        FormatCurrency(546790, buf, sizeof(buf));
        Check(std::strcmp(buf, "$546,790") == 0, "format comma-grouped six-figure currency");
        FormatCurrency(-1250, buf, sizeof(buf));
        Check(std::strcmp(buf, "-$1,250") == 0, "format negative currency cleanly");
    }

    // 3. Player inventory value privacy / exclusion invariant
    {
        Check(!ShouldDisplayPlayerInventoryValue(true, true, true),
            "never show inventory value on local player");
        Check(ShouldDisplayPlayerInventoryValue(true, true, false),
            "show inventory value on other players when enabled");
        Check(!ShouldDisplayPlayerInventoryValue(false, true, false),
            "respect global ESP disabled switch");
        Check(!ShouldDisplayPlayerInventoryValue(true, false, false),
            "respect per-feature inventory value switch");
    }

    // 4. Encrypted catalog & dual PNG atlas decoding
    {
        const char* itemName = LookupItemName("rc556_m1");
        Check(itemName && std::strlen(itemName) > 0 && std::strcmp(itemName, "rc556_m1") != 0,
            "lookup item localized name");
        const char* itemNorm = LookupItemName("Rc556M1");
        Check(itemNorm && std::strcmp(itemNorm, itemName) == 0,
            "normalized item lookup matches mixed-case ID");
        const char* cargoName = LookupCargoName("bank_cash_bag");
        Check(cargoName && std::strcmp(cargoName, "Bank Money Bag") == 0,
            "lookup cargo localized name");
        const char* bName = LookupBuildingName("home_1", 0);
        Check(bName && std::strcmp(bName, "Small House") == 0,
            "lookup main building localized name");
        const char* wName = LookupBuildingName("compound_wall_2", 1);
        Check(wName && std::strcmp(wName, "Metal Fence") == 0,
            "lookup compound wall localized name");
        const char* oName = LookupBuildingName("narco_farm_1", 2);
        Check(oName && std::strcmp(oName, "Grow Room") == 0,
            "lookup outbuilding localized name");
        const char* vName = LookupVehicleName("longhorn_titan_5");
        Check(vName && std::strcmp(vName, "Longhorn Titan 5") == 0,
            "lookup vehicle localized name");

        drawCalls = 0;
        Check(DrawItemIconById("rc556_m1", 10.f, 10.f, 32.f, 32.f),
            "decode item PNG atlas and draw sprite with valid UVs");
        Check(drawCalls == 1 && lastW == 880 && lastH == 1056,
            "item atlas dimensions match 880x1056");

        Check(DrawCargoIconById("bank_cash_bag", 10.f, 10.f, 32.f, 32.f),
            "decode cargo PNG atlas and draw sprite with valid UVs");
        Check(drawCalls == 2 && lastW == 600 && lastH == 300,
            "cargo atlas dimensions match 600x300");
    }

    std::printf("PASS: %d world ESP and catalog checks\n", checks);
    return 0;
}
