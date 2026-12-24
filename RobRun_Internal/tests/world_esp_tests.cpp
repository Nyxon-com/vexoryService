#include "world_esp.h"
#include "config.h"
#include "il2cpp.h"
#include "offsets.h"
#include "renderer.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
struct FakeClass {
    std::array<unsigned char, 0x100> hdr{};
    const char* name = nullptr;
};
struct FakeMethod {
    void* pointer = nullptr;
    std::array<unsigned char, 0x60> raw{};
};
struct FakeReg {
    FakeClass* klass = nullptr;
    const char* methodName = nullptr;
    int argCount = 0;
    FakeMethod method{};
};
FakeReg g_slotGetterReg{};
FakeClass* g_realmExtCls = nullptr;
FakeMethod g_realmInvItemValMethod{};
int32_t FakeSlotUnpackGetter(void*, const void*) { return 7; }
int32_t FakeRealmGetInvItemVal(void* desc, int32_t count, int32_t, int32_t, const void*) {
    return desc ? 5000 * (count > 0 ? count : 1) : 0;
}
} // namespace

namespace rr::il2cpp {
Il2CppClass* FindClass(const char*, const char*, const char* clsName) {
    if (g_realmExtCls && clsName && std::strcmp(clsName, "RealmAssetsValueExtensions") == 0) {
        return reinterpret_cast<Il2CppClass*>(g_realmExtCls);
    }
    return nullptr;
}
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    if (g_slotGetterReg.klass && reinterpret_cast<Il2CppClass*>(g_slotGetterReg.klass) == klass &&
        g_slotGetterReg.methodName && name && std::strcmp(name, g_slotGetterReg.methodName) == 0 &&
        args == g_slotGetterReg.argCount) {
        return reinterpret_cast<const MethodInfo*>(&g_slotGetterReg.method);
    }
    if (g_realmExtCls && reinterpret_cast<Il2CppClass*>(g_realmExtCls) == klass &&
        name && std::strcmp(name, "GetInventoryItemAssetsValue") == 0 && args == 4) {
        return reinterpret_cast<const MethodInfo*>(&g_realmInvItemValMethod);
    }
    return nullptr;
}
void* GetMethodPointer(const MethodInfo* m) {
    if (!m) return nullptr;
    return reinterpret_cast<const FakeMethod*>(m)->pointer;
}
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
        const auto dNeg = EstimateDecoders(-10);
        Check(dNeg.uncommon == 0 && dNeg.epic == 0 && dNeg.legendary == 0, "negative def -> zero decoders");
        const auto d25 = EstimateDecoders(25);
        Check(d25.uncommon == 25 && d25.epic == 9 && d25.legendary == 5, "25 def -> 25 u, 9 e, 5 l");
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
        Check(DrawCargoIconByIndex(0, 10.f, 10.f, 32.f, 32.f),
            "draw cargo sprite directly by catalog index");
    }

    // 5. Cargo rarity lookup, palette colors, and filter bitmasks
    {
        Check(GetCargoCatalogCount() == 85, "cargo catalog has all 85 cargo types");
        const int valuableIdx = FindCargoCatalogIndex("valuable_cargo");
        Check(valuableIdx >= 0 && std::strcmp(GetCargoCatalogId(static_cast<size_t>(valuableIdx)), "valuable_cargo") == 0,
            "find valuable_cargo catalog index");
        Check(std::strlen(GetCargoCatalogName(0)) > 0, "cargo catalog names resolve");
        Check(LookupCargoRarity("bush_growing_1", -1) == 2, "uncommon cargo rarity from catalog");
        Check(LookupCargoRarity("valuable_cargo", -1) == 5, "legendary cargo rarity from catalog");
        Check(LookupCargoRarity("valuable_cargo_2", -1) == 6, "exotic cargo rarity from catalog");
        Check(LookupCargoRarity("unknown_cargo_id", 3) == 3, "runtime rarity override used when valid");
        Check(LookupCargoRarity("unknown_cargo_id", -1) == 1, "unknown cargo falls back to common rarity");

        Check(std::strcmp(CargoRarityName(0), "No Rare") == 0, "rarity 0 name");
        Check(std::strcmp(CargoRarityName(1), "Common") == 0, "rarity 1 name");
        Check(std::strcmp(CargoRarityName(2), "Uncommon") == 0, "rarity 2 name");
        Check(std::strcmp(CargoRarityName(3), "Rare") == 0, "rarity 3 name");
        Check(std::strcmp(CargoRarityName(4), "Epic") == 0, "rarity 4 name");
        Check(std::strcmp(CargoRarityName(5), "Legendary") == 0, "rarity 5 name");
        Check(std::strcmp(CargoRarityName(6), "Exotic") == 0, "rarity 6 name");
        Check(CargoRarityColorRgba(5) == rr::renderer::PackColor(255, 213, 0, 255), "legendary gold RGB");
        Check(CargoRarityColorRgba(6) == rr::renderer::PackColor(232, 48, 48, 255), "exotic red RGB");

        rr::Config cfg{};
        Check(CountSelectedCargoFilters(cfg) == 85, "all 85 cargo types enabled by default");
        Check(IsCargoFilterSelected(cfg, -1, true), "event cargo spawns enabled by default");

        SetCargoCatalogSelected(cfg, 0, false);
        SetCargoCatalogSelected(cfg, 31, false);
        SetCargoCatalogSelected(cfg, 84, false);
        Check(!IsCargoCatalogSelected(cfg, 0) && IsCargoCatalogSelected(cfg, 1),
            "mask0 clears index 0 without touching index 1");
        Check(!IsCargoCatalogSelected(cfg, 31) && IsCargoCatalogSelected(cfg, 30),
            "mask1 clears index 31 without touching index 30");
        Check(!IsCargoCatalogSelected(cfg, 84) && IsCargoCatalogSelected(cfg, 83),
            "mask2 clears index 84 without touching index 83");
        Check(CountSelectedCargoFilters(cfg) == 82, "3 cargo filters disabled cleanly across masks");

        SetAllCargoFilters(cfg, false);
        Check(CountSelectedCargoFilters(cfg) == 0 && !IsCargoFilterSelected(cfg, -1, true),
            "SetAllCargoFilters(false) disables all cargos and event spawns");

        ToggleRarityCargoFilters(cfg, 5);
        Check(HasAllRarityCargoSelected(cfg, 5) && !HasAllRarityCargoSelected(cfg, 6),
            "ToggleRarityCargoFilters enables only target rarity");
        ToggleRarityCargoFilters(cfg, 5);
        Check(CountSelectedCargoFilters(cfg) == 0,
            "toggling active rarity again clears that rarity cleanly");

        SetAllCargoFilters(cfg, true);
        Check(CountSelectedCargoFilters(cfg) == 85 && IsCargoFilterSelected(cfg, -1, true),
            "SetAllCargoFilters(true) restores all cargos and event spawns");
    }

    // 6. Bit-packed slot getter priority & InventoryEntityId resolution regression tests
    {
        using rr::Vec3;
        auto writePtr = [](std::vector<uint8_t>& buf, uint32_t off, void* p) {
            std::memcpy(buf.data() + off, &p, sizeof(p));
        };
        auto writeI32 = [](std::vector<uint8_t>& buf, uint32_t off, int32_t v) {
            std::memcpy(buf.data() + off, &v, sizeof(v));
        };
        auto setupClass = [](FakeClass& fc, const char* nm) {
            fc = {};
            fc.name = nm;
            const char** nameSlot = reinterpret_cast<const char**>(fc.hdr.data() + 0x10);
            *nameSlot = nm;
        };

        // (a) Packed bitfield slot model invokes get_Value() first instead of returning raw _data+0x18 (0x10000005).
        FakeClass packedCls{}, plainCls{}, dataCls{};
        setupClass(packedCls, "InventorySlotStackModel");
        setupClass(plainCls, "IntModel");
        setupClass(dataCls, "InventorySlotData");
        g_slotGetterReg.klass = &packedCls;
        g_slotGetterReg.methodName = "get_Value";
        g_slotGetterReg.argCount = 0;
        g_slotGetterReg.method.pointer = reinterpret_cast<void*>(&FakeSlotUnpackGetter);

        std::vector<uint8_t> slotData(0x30, 0);
        writePtr(slotData, 0x00, &dataCls);
        writeI32(slotData, rr::offsets::field::BasePrimitiveData_Value, 0x10000005);

        std::vector<uint8_t> packedModel(0x30, 0);
        writePtr(packedModel, 0x00, &packedCls);
        writePtr(packedModel, rr::offsets::field::PrimitiveModel_Data, slotData.data());

        int32_t unpacked = 0;
        Check(UnpackSlotIntForTest(packedModel.data(), unpacked) && unpacked == 7,
            "packed slot int model uses get_Value() before raw _data+0x18");

        // Fallback to raw _data+0x18 when no get_Value() exists on plain primitive model
        std::vector<uint8_t> plainData(0x30, 0);
        writePtr(plainData, 0x00, &dataCls);
        writeI32(plainData, rr::offsets::field::BasePrimitiveData_Value, 42);
        std::vector<uint8_t> plainModel(0x30, 0);
        writePtr(plainModel, 0x00, &plainCls);
        writePtr(plainModel, rr::offsets::field::PrimitiveModel_Data, plainData.data());

        int32_t plainVal = 0;
        Check(UnpackSlotIntForTest(plainModel.data(), plainVal) && plainVal == 42,
            "plain primitive model still reads _data+0x18 when get_Value is absent");
        g_slotGetterReg.klass = nullptr;

        // (b) StorageBoxModel and PlotContainerModel resolve InventoryEntityId (+0x14) rather than ModelEntityId (+0x10).
        FakeClass boxCls{}, pcCls{}, dmCls{}, locDescCls{}, eIdsCls{};
        setupClass(boxCls, "StorageBoxModel");
        setupClass(pcCls, "PlotContainerModel");
        setupClass(dmCls, "DescriptionModel");
        setupClass(locDescCls, "LocationStorageDescription");
        setupClass(eIdsCls, "StorageEntityIds");

        std::vector<uint8_t> sEids(0x28, 0);
        writePtr(sEids, 0x00, &eIdsCls);
        writeI32(sEids, rr::offsets::field::StorageEntityIds_ModelEntityId, 201);
        writeI32(sEids, rr::offsets::field::StorageEntityIds_InventoryEntityId, 202);

        std::vector<uint8_t> locDesc(0x40, 0);
        writePtr(locDesc, 0x00, &locDescCls);
        writePtr(locDesc, rr::offsets::field::LocStorageDesc_EntityIds, sEids.data());

        std::vector<uint8_t> dm(0x20, 0);
        writePtr(dm, 0x00, &dmCls);
        writePtr(dm, 0x10, locDesc.data());

        std::vector<uint8_t> boxModel(0x60, 0);
        writePtr(boxModel, 0x00, &boxCls);
        writePtr(boxModel, rr::offsets::field::StorageBox_DescriptionModel, dm.data());

        int32_t mId = -1, iId = -1;
        Check(ResolveStorageInventoryIdForTest(boxModel.data(), false, nullptr, nullptr, mId, iId) &&
              mId == 201 && iId == 202,
            "StorageBoxModel resolves InventoryEntityId (+0x14) separately from ModelEntityId (+0x10)");

        std::vector<uint8_t> pcEids(0x28, 0);
        writePtr(pcEids, 0x00, &eIdsCls);
        writeI32(pcEids, rr::offsets::field::StorageEntityIds_ModelEntityId, 301);
        writeI32(pcEids, rr::offsets::field::StorageEntityIds_InventoryEntityId, 302);

        std::vector<uint8_t> pcDesc(0x40, 0);
        writePtr(pcDesc, 0x00, &locDescCls);
        writePtr(pcDesc, rr::offsets::field::LocPlotContainerDesc_EntityIds, pcEids.data());

        std::vector<uint8_t> pcModel(0x60, 0);
        writePtr(pcModel, 0x00, &pcCls);
        writePtr(pcModel, rr::offsets::field::PlotContainer_Description, pcDesc.data());

        mId = -1; iId = -1;
        Check(ResolveStorageInventoryIdForTest(pcModel.data(), true, nullptr, nullptr, mId, iId) &&
              mId == 301 && iId == 302,
            "PlotContainerModel resolves InventoryEntityId (+0x14) separately from ModelEntityId (+0x10)");
    }

    // 7. Plot ESP valuation regression: no unbuilt 8-storage / 84-rack inflation, IsEmpty storage skips awaiting,
    //    and Mature Bush (_cargos) + CargoChargeWorkbenches + WorldEntities_StorageInventories inside AABB all sum.
    {
        using rr::Vec3;
        auto writePtr = [](std::vector<uint8_t>& buf, uint32_t off, void* p) {
            std::memcpy(buf.data() + off, &p, sizeof(p));
        };
        auto writeI32 = [](std::vector<uint8_t>& buf, uint32_t off, int32_t v) {
            std::memcpy(buf.data() + off, &v, sizeof(v));
        };
        auto writeVec3 = [](std::vector<uint8_t>& buf, uint32_t off, rr::Vec3 v) {
            std::memcpy(buf.data() + off, &v, sizeof(v));
        };
        auto setupClass = [](FakeClass& fc, const char* nm) {
            fc = {};
            fc.name = nm;
            const char** nameSlot = reinterpret_cast<const char**>(fc.hdr.data() + 0x10);
            *nameSlot = nm;
        };
        auto makeArr = [&](FakeClass& arrCls, const std::vector<void*>& ptrs) {
            std::vector<uint8_t> buf(rr::offsets::field::Array_Data + ptrs.size() * sizeof(void*), 0);
            writePtr(buf, 0x00, &arrCls);
            const uint32_t len = static_cast<uint32_t>(ptrs.size());
            std::memcpy(buf.data() + rr::offsets::field::Array_Length, &len, sizeof(len));
            for (size_t i = 0; i < ptrs.size(); ++i) {
                writePtr(buf, rr::offsets::field::Array_Data + static_cast<uint32_t>(i * sizeof(void*)), ptrs[i]);
            }
            return buf;
        };
        auto makeList = [&](FakeClass& listCls, std::vector<uint8_t>& backingArr, int32_t count) {
            std::vector<uint8_t> listBuf(0x28, 0);
            writePtr(listBuf, 0x00, &listCls);
            writePtr(listBuf, 0x10, backingArr.data());
            writeI32(listBuf, 0x18, count);
            return listBuf;
        };
        struct DictEntry { int32_t key; void* val; };
        auto makeIntDict = [&](FakeClass& dictCls, FakeClass& arrCls, const std::vector<DictEntry>& items,
                               std::vector<uint8_t>& outEntriesBuf) {
            outEntriesBuf.assign(rr::offsets::field::Array_Data + items.size() * rr::offsets::field::DictIntObj_Stride, 0);
            writePtr(outEntriesBuf, 0x00, &arrCls);
            const uint32_t cap = static_cast<uint32_t>(items.size());
            std::memcpy(outEntriesBuf.data() + rr::offsets::field::Array_Length, &cap, sizeof(cap));
            for (size_t i = 0; i < items.size(); ++i) {
                const uint32_t base = rr::offsets::field::Array_Data + static_cast<uint32_t>(i * rr::offsets::field::DictIntObj_Stride);
                writeI32(outEntriesBuf, base + rr::offsets::field::DictIntObj_EntryHash, items[i].key & 0x7FFFFFFF);
                writeI32(outEntriesBuf, base + rr::offsets::field::DictIntObj_EntryKey, items[i].key);
                writePtr(outEntriesBuf, base + rr::offsets::field::DictIntObj_EntryValue, items[i].val);
            }
            std::vector<uint8_t> dictBuf(0x30, 0);
            writePtr(dictBuf, 0x00, &dictCls);
            writePtr(dictBuf, rr::offsets::field::Dict_Entries, outEntriesBuf.data());
            writeI32(dictBuf, rr::offsets::field::Dict_Count, static_cast<int32_t>(items.size()));
            return dictBuf;
        };
        auto makeManagedStr = [&](FakeClass& strCls, const char* ascii) {
            const int32_t len = static_cast<int32_t>(std::strlen(ascii));
            std::vector<uint8_t> sBuf(0x14 + static_cast<size_t>(len + 1) * 2u, 0);
            writePtr(sBuf, 0x00, &strCls);
            writeI32(sBuf, 0x10, len);
            for (int32_t i = 0; i < len; ++i) {
                const uint16_t ch = static_cast<uint8_t>(ascii[i]);
                std::memcpy(sBuf.data() + 0x14 + static_cast<size_t>(i) * 2u, &ch, sizeof(ch));
            }
            return sBuf;
        };

        FakeClass realmCls{}, arrCls{}, listCls{}, dictCls{}, strCls{}, battleEntCls{}, worldEntCls{},
                  plotCls{}, plotDescCls{}, plotDataCls{}, mainBCls{}, mbDescCls{}, dmCls{},
                  storageCls{}, shelvingCls{}, pcCls{}, pcDescCls{}, fakePointsCls{},
                  cargoCls{}, cargoDescCls{}, chargeWbCls{}, chargeDescCls{}, cargoInvCls{}, cargoSlotCls{}, cargoPropCls{},
                  invCls{}, invSlotCls{}, invItemCls{}, interactCls{}, posModelCls{};
        setupClass(realmCls, "RealmAssetsValueExtensions");
        setupClass(arrCls, "Object[]");
        setupClass(listCls, "List`1");
        setupClass(dictCls, "Dictionary`2");
        setupClass(strCls, "String");
        setupClass(battleEntCls, "BattleEntitiesModel");
        setupClass(worldEntCls, "WorldEntitiesModel");
        setupClass(plotCls, "PlotModel");
        setupClass(plotDescCls, "LocationPlotDescription");
        setupClass(plotDataCls, "PlotData");
        setupClass(mainBCls, "MainBuildingModel");
        setupClass(mbDescCls, "LocationMainBuildingDescription");
        setupClass(dmCls, "DescriptionModel");
        setupClass(storageCls, "StorageBoxModel");
        setupClass(shelvingCls, "ShelvingModel");
        setupClass(pcCls, "PlotContainerModel");
        setupClass(pcDescCls, "LocationPlotContainerDescription");
        setupClass(fakePointsCls, "StoragePoint[]");
        setupClass(cargoCls, "CargoModel");
        setupClass(cargoDescCls, "CargoDescription");
        setupClass(chargeWbCls, "CargoChargeWorkbenchModel");
        setupClass(chargeDescCls, "LocationCargoChargeWorkbenchDescription");
        setupClass(cargoInvCls, "CargoInventoryModel");
        setupClass(cargoSlotCls, "CargoInventorySlotModel");
        setupClass(cargoPropCls, "CargoData");
        setupClass(invCls, "InventoryModel");
        setupClass(invSlotCls, "InventorySlotModel");
        setupClass(invItemCls, "InventoryItemDescription");
        setupClass(interactCls, "InteractEntityModel");
        setupClass(posModelCls, "PositionModel");

        g_realmExtCls = &realmCls;
        g_realmInvItemValMethod.pointer = reinterpret_cast<void*>(&FakeRealmGetInvItemVal);
        const bool prevApiInit = rr::il2cpp::g_api.initialized;
        rr::il2cpp::g_api.initialized = true;
        const rr::Config savedCfg = rr::g_cfg;
        rr::g_cfg.espBases = true;
        rr::g_cfg.espBasesHideEmpty = false;
        rr::g_cfg.espBaseMaxDistance = 500.0f;

        // Owner string so PlotData._ownerPublicId marks plot occupied
        auto ownerStr = makeManagedStr(strCls, "owner_pub_1");
        std::vector<uint8_t> ownerPrimData(0x28, 0);
        writePtr(ownerPrimData, 0x00, &dmCls);
        writePtr(ownerPrimData, rr::offsets::field::BasePrimitiveData_Value, ownerStr.data());
        std::vector<uint8_t> plotData(0x40, 0);
        writePtr(plotData, 0x00, &plotDataCls);
        writePtr(plotData, rr::offsets::field::PlotData_OwnerPublicId, ownerPrimData.data());

        // LocationMainBuildingDescription claims 8 template storage points & 14 shelving points -> must NOT inflate!
        std::vector<void*> eightSlots(8, &arrCls);
        std::vector<void*> fourteenRacks(14, &arrCls);
        auto fakeStorPts = makeArr(fakePointsCls, eightSlots);
        auto fakeShelvPts = makeArr(fakePointsCls, fourteenRacks);
        std::vector<uint8_t> locMbDesc(0xD0, 0);
        writePtr(locMbDesc, 0x00, &mbDescCls);
        writePtr(locMbDesc, rr::offsets::field::LocMainBuildingDesc_StoragePoints, fakeStorPts.data());
        writePtr(locMbDesc, rr::offsets::field::LocMainBuildingDesc_ShelvingPoints, fakeShelvPts.data());

        std::vector<uint8_t> mbDm(0x20, 0);
        writePtr(mbDm, 0x00, &dmCls);
        writePtr(mbDm, 0x10, locMbDesc.data());

        // Unbuilt ctor placeholders: StorageBoxModel (dm._value == nullptr), ShelvingModel (dm._value == nullptr),
        // and un-registered PlotContainerModel (even with Description != nullptr & IsEmpty == false).
        std::vector<uint8_t> emptyDm(0x20, 0);
        writePtr(emptyDm, 0x00, &dmCls);

        std::vector<uint8_t> unbuiltStorage(0x50, 0);
        writePtr(unbuiltStorage, 0x00, &storageCls);
        writePtr(unbuiltStorage, rr::offsets::field::StorageBox_DescriptionModel, emptyDm.data());
        unbuiltStorage[0x38] = 0; // IsEmpty = false (unbuilt)

        std::vector<uint8_t> unbuiltShelving(0x30, 0);
        writePtr(unbuiltShelving, 0x00, &shelvingCls);
        writePtr(unbuiltShelving, rr::offsets::field::ShelvingModel_DescriptionModel, emptyDm.data());

        std::vector<uint8_t> unregPcDesc(0x20, 0);
        writePtr(unregPcDesc, 0x00, &pcDescCls);
        std::vector<uint8_t> unbuiltPlotContainer(0x50, 0);
        writePtr(unbuiltPlotContainer, 0x00, &pcCls);
        writePtr(unbuiltPlotContainer, rr::offsets::field::PlotContainer_Description, unregPcDesc.data());
        unbuiltPlotContainer[0x40] = 0;

        auto unbuiltStorArr = makeArr(arrCls, {unbuiltStorage.data()});
        auto unbuiltStorList = makeList(listCls, unbuiltStorArr, 1);
        auto unbuiltShelvArr = makeArr(arrCls, {unbuiltShelving.data()});
        auto unbuiltShelvList = makeList(listCls, unbuiltShelvArr, 1);
        auto unbuiltPcArr = makeArr(arrCls, {unbuiltPlotContainer.data()});
        auto unbuiltPcList = makeList(listCls, unbuiltPcArr, 1);

        std::vector<uint8_t> mainBuilding(0xE0, 0);
        writePtr(mainBuilding, 0x00, &mainBCls);
        writePtr(mainBuilding, rr::offsets::field::MainBuilding_DescriptionModel, mbDm.data());
        writePtr(mainBuilding, rr::offsets::field::MainBuilding_Storages, unbuiltStorList.data());
        writePtr(mainBuilding, rr::offsets::field::MainBuilding_Shelvings, unbuiltShelvList.data());
        writePtr(mainBuilding, rr::offsets::field::MainBuilding_PlotContainers, unbuiltPcList.data());

        std::vector<uint8_t> plotDesc(0xD0, 0);
        writePtr(plotDesc, 0x00, &plotDescCls);
        writeVec3(plotDesc, rr::offsets::field::PlotDesc_Position, Vec3{10.0f, 0.0f, 10.0f});
        writeVec3(plotDesc, rr::offsets::field::PlotDesc_Aabb, Vec3{-20.0f, -10.0f, -20.0f});
        writeVec3(plotDesc, rr::offsets::field::PlotDesc_Aabb + 12u, Vec3{40.0f, 30.0f, 40.0f});

        std::vector<uint8_t> plotModel(0xB0, 0);
        writePtr(plotModel, 0x00, &plotCls);
        writePtr(plotModel, rr::offsets::field::PlotModel_Data, plotData.data());
        writeI32(plotModel, rr::offsets::field::PlotModel_Id, 77);
        writePtr(plotModel, rr::offsets::field::PlotModel_PlotDescription, plotDesc.data());
        writePtr(plotModel, rr::offsets::field::PlotModel_MainBuilding, mainBuilding.data());

        std::vector<uint8_t> plotsEntries;
        auto plotsDict = makeIntDict(dictCls, arrCls, {{77, plotModel.data()}}, plotsEntries);

        // Baseline: unbuilt placeholders on empty base -> 0 storage, 0 racks, 0 awaitingInventories, $0 total
        std::vector<uint8_t> emptyWorldEnt(0x490, 0);
        writePtr(emptyWorldEnt, 0x00, &worldEntCls);
        writePtr(emptyWorldEnt, rr::offsets::field::WorldEntities_Plots, plotsDict.data());
        std::vector<uint8_t> emptyBattleEnt(0xF0, 0);
        writePtr(emptyBattleEnt, 0x00, &battleEntCls);
        writePtr(emptyBattleEnt, rr::offsets::field::BattleEntities_PlotsModels, plotsDict.data());

        PlotEvalTestSummary baseline{};
        Check(EvaluatePlotForTest(emptyBattleEnt.data(), emptyWorldEnt.data(), Vec3{0.0f, 0.0f, 0.0f}, baseline) &&
              baseline.found && baseline.occupied &&
              baseline.totalStorage == 0 && baseline.totalRacks == 0 &&
              baseline.awaitingInventories == 0 && baseline.knownTotal == 0,
            "unbuilt ctor placeholders and Location*Description points never inflate empty buildings (0 storage, 0 racks, 0 awaiting)");

        // Add built empty StorageBoxModel (IsEmpty == true) + WorldEntities_Cargos ($60,000 Mature Bush) +
        // CargoChargeWorkbenches ($25,000) + WorldEntities_StorageInventories ($5,000).
        std::vector<uint8_t> boolEmptyData(0x20, 0);
        writePtr(boolEmptyData, 0x00, &dmCls);
        boolEmptyData[rr::offsets::field::BasePrimitiveData_Value] = 1;
        std::vector<uint8_t> builtStorage(0x50, 0);
        writePtr(builtStorage, 0x00, &storageCls);
        writePtr(builtStorage, 0x38u, boolEmptyData.data()); // IsEmpty primitive pointer -> true
        auto builtStorArr = makeArr(arrCls, {builtStorage.data()});
        auto builtStorList = makeList(listCls, builtStorArr, 1);
        writePtr(mainBuilding, rr::offsets::field::MainBuilding_Storages, builtStorList.data());

        // Registered storages master dict
        std::vector<uint8_t> storagesMasterEntries;
        auto storagesMasterDict = makeIntDict(dictCls, arrCls, {{601, builtStorage.data()}}, storagesMasterEntries);

        // WorldEntities_Cargos: Mature Bush worth $60,000 at InteractEntity pos (15, 0, 15) inside AABB
        auto bushIdStr = makeManagedStr(strCls, "bush_mature_1");
        std::vector<uint8_t> bushCargoDesc(0x50, 0);
        writePtr(bushCargoDesc, 0x00, &cargoDescCls);
        writePtr(bushCargoDesc, rr::offsets::field::EnumItem_Id, bushIdStr.data());
        writeI32(bushCargoDesc, rr::offsets::field::CargoDesc_ExchangeCoinsReward, 60000);
        std::vector<uint8_t> bushCargo(0x60, 0);
        writePtr(bushCargo, 0x00, &cargoCls);
        writeI32(bushCargo, rr::offsets::field::CargoModel_Id, 701);
        writePtr(bushCargo, rr::offsets::field::CargoModel_Description, bushCargoDesc.data());

        std::vector<uint8_t> bushPosModel(0x20, 0);
        writePtr(bushPosModel, 0x00, &posModelCls);
        writeVec3(bushPosModel, rr::offsets::field::PositionModel_Vec3, Vec3{15.0f, 0.0f, 15.0f});
        std::vector<uint8_t> bushInteract(0x20, 0);
        writePtr(bushInteract, 0x00, &interactCls);
        writePtr(bushInteract, rr::offsets::field::InteractEntity_Position, bushPosModel.data());

        std::vector<uint8_t> cargosEntries, interactEntries;
        auto cargosDict = makeIntDict(dictCls, arrCls, {{701, bushCargo.data()}}, cargosEntries);

        // CargoChargeWorkbenches inside plot AABB with $25,000 cargo
        auto chargeIdStr = makeManagedStr(strCls, "charged_weed_1");
        std::vector<uint8_t> chargeCargoDesc(0x50, 0);
        writePtr(chargeCargoDesc, 0x00, &cargoDescCls);
        writePtr(chargeCargoDesc, rr::offsets::field::EnumItem_Id, chargeIdStr.data());
        writeI32(chargeCargoDesc, rr::offsets::field::CargoDesc_ExchangeCoinsReward, 25000);
        std::vector<uint8_t> chargeCargoProp(0x30, 0);
        writePtr(chargeCargoProp, 0x00, &cargoPropCls);
        writePtr(chargeCargoProp, rr::offsets::field::BasePrimitiveData_Value, chargeCargoDesc.data());
        std::vector<uint8_t> chargeCargoSlotData(0x30, 0);
        writePtr(chargeCargoSlotData, 0x00, &cargoPropCls);
        writePtr(chargeCargoSlotData, rr::offsets::field::CargoSlotData_CargoProp, chargeCargoProp.data());
        std::vector<uint8_t> chargeCargoSlot(0x20, 0);
        writePtr(chargeCargoSlot, 0x00, &cargoSlotCls);
        writePtr(chargeCargoSlot, 0x10u, chargeCargoSlotData.data());
        auto chargeSlotArr = makeArr(arrCls, {chargeCargoSlot.data()});
        auto chargeSlotList = makeList(listCls, chargeSlotArr, 1);
        std::vector<uint8_t> chargeCargoInv(0x30, 0);
        writePtr(chargeCargoInv, 0x00, &cargoInvCls);
        writePtr(chargeCargoInv, 0x10, chargeSlotList.data());
        std::vector<uint8_t> chargeWbLocDesc(0x80, 0);
        writePtr(chargeWbLocDesc, 0x00, &chargeDescCls);
        writeVec3(chargeWbLocDesc, 0x3Cu, Vec3{12.0f, 0.0f, 12.0f}); // InteractPoint fallback inside AABB
        std::vector<uint8_t> chargeWb(0x50, 0);
        writePtr(chargeWb, 0x00, &chargeWbCls);
        writePtr(chargeWb, rr::offsets::field::CargoChargeWB_LocationDesc, chargeWbLocDesc.data());
        writePtr(chargeWb, rr::offsets::field::CargoChargeWB_CargoInventory, chargeCargoInv.data());
        std::vector<uint8_t> chargeWbEntries;
        auto chargeWbDict = makeIntDict(dictCls, arrCls, {{801, chargeWb.data()}}, chargeWbEntries);

        // WorldEntities_StorageInventories inside plot AABB with 1 item ($5,000)
        std::vector<uint8_t> storageItemDesc(0xA0, 0);
        writePtr(storageItemDesc, 0x00, &invItemCls);
        storageItemDesc[rr::offsets::field::InventoryItemDesc_HasDurability] = 0;
        std::vector<uint8_t> storageItemProp(0x28, 0);
        writePtr(storageItemProp, 0x00, &dmCls);
        writePtr(storageItemProp, rr::offsets::field::BasePrimitiveData_Value, storageItemDesc.data());
        std::vector<uint8_t> storageItemSlot(0x38, 0);
        writePtr(storageItemSlot, 0x00, &invSlotCls);
        writePtr(storageItemSlot, rr::offsets::field::InventorySlot_ItemModel, storageItemProp.data());
        auto invSlotArr = makeArr(arrCls, {storageItemSlot.data()});
        auto invSlotList = makeList(listCls, invSlotArr, 1);
        std::vector<uint8_t> storageInvModel(0x28, 0);
        writePtr(storageInvModel, 0x00, &invCls);
        writePtr(storageInvModel, rr::offsets::field::InventoryModel_Slots, invSlotList.data());
        std::vector<uint8_t> storageInvEntity(0x28, 0);
        writePtr(storageInvEntity, 0x00, &dmCls);
        writePtr(storageInvEntity, 0x18u, storageInvModel.data());

        std::vector<uint8_t> invPosModel(0x20, 0);
        writePtr(invPosModel, 0x00, &posModelCls);
        writeVec3(invPosModel, rr::offsets::field::PositionModel_Vec3, Vec3{18.0f, 0.0f, 18.0f});
        std::vector<uint8_t> invInteract(0x20, 0);
        writePtr(invInteract, 0x00, &interactCls);
        writePtr(invInteract, rr::offsets::field::InteractEntity_Position, invPosModel.data());

        std::vector<uint8_t> storageInvEntries;
        auto storageInvDict = makeIntDict(dictCls, arrCls, {{901, storageInvEntity.data()}}, storageInvEntries);

        auto interactDict = makeIntDict(dictCls, arrCls,
            {{701, bushInteract.data()}, {901, invInteract.data()}}, interactEntries);

        std::vector<uint8_t> fullWorldEnt(0x490, 0);
        writePtr(fullWorldEnt, 0x00, &worldEntCls);
        writePtr(fullWorldEnt, rr::offsets::field::WorldEntities_Plots, plotsDict.data());
        writePtr(fullWorldEnt, rr::offsets::field::WorldEntities_InteractEntities, interactDict.data());
        writePtr(fullWorldEnt, rr::offsets::field::WorldEntities_Cargos, cargosDict.data());
        writePtr(fullWorldEnt, rr::offsets::field::WorldEntities_Storages, storagesMasterDict.data());
        writePtr(fullWorldEnt, rr::offsets::field::WorldEntities_StorageInventories, storageInvDict.data());
        writePtr(fullWorldEnt, rr::offsets::field::WorldEntities_CargoChargeWorkbenches, chargeWbDict.data());

        PlotEvalTestSummary populated{};
        Check(EvaluatePlotForTest(emptyBattleEnt.data(), fullWorldEnt.data(), Vec3{0.0f, 0.0f, 0.0f}, populated) &&
              populated.found &&
              populated.totalStorage == 1 &&
              populated.awaitingInventories == 0 &&
              populated.cargoValue == 85000 &&
              populated.itemsValue == 5000 &&
              populated.knownTotal == 90000,
            "confirmed-empty storage skips awaitingInventories while plot sums Mature Bush cargos ($60k), chargeWB ($25k), and storage items ($5k)");

        rr::g_cfg = savedCfg;
        rr::il2cpp::g_api.initialized = prevApiInit;
        g_realmExtCls = nullptr;
        g_realmInvItemValMethod.pointer = nullptr;
    }

    std::printf("PASS: %d world ESP and catalog checks\n", checks);
    return 0;
}
