// TypeDefIndex: 30454 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 30455 Token: 0x2000002
class .<>f__AnonymousType0`1 : object {
    T6325 <uid>i__Field; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000001 Flags: 0x886
    T6325 get_uid();
    // RVA: 0x0 VA: 0x0 Token: 0x6000002 Flags: 0x1886
    void& .ctor(T6325 uid);
    // RVA: 0x0 VA: 0x0 Token: 0x6000003 Flags: 0xc6
    bool& Equals(object value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000004 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x6000005 Flags: 0xc6
    string ToString();
}

// TypeDefIndex: 30456 Token: 0x2000003
class .<>f__AnonymousType1`1 : object {
    T6326 <ticket>i__Field; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000006 Flags: 0x886
    T6326 get_ticket();
    // RVA: 0x0 VA: 0x0 Token: 0x6000007 Flags: 0x1886
    void& .ctor(T6326 ticket);
    // RVA: 0x0 VA: 0x0 Token: 0x6000008 Flags: 0xc6
    bool& Equals(object value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000009 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x600000a Flags: 0xc6
    string ToString();
}

// TypeDefIndex: 30457 Token: 0x2000004
class Microsoft.CodeAnalysis.EmbeddedAttribute : System.Attribute {
    // RVA: 0x7b6c60 VA: 0x1807b6c60 Token: 0x600000b Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30458 Token: 0x2000005
class System.Runtime.CompilerServices.NullableAttribute : System.Attribute {
    byte[] NullableFlags; // 0x10
    // RVA: 0xe58010 VA: 0x180e58010 Token: 0x600000c Flags: 0x1886
    void& .ctor(byte& );
    // RVA: 0x8e2a90 VA: 0x1808e2a90 Token: 0x600000d Flags: 0x1886
    void& .ctor(byte[] );
}

// TypeDefIndex: 30459 Token: 0x2000006
class System.Runtime.CompilerServices.NullableContextAttribute : System.Attribute {
    byte& Flag; // 0x10
    // RVA: 0x8e2ad0 VA: 0x1808e2ad0 Token: 0x600000e Flags: 0x1886
    void& .ctor(byte& );
}

// TypeDefIndex: 30460 Token: 0x2000008
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 30461 Token: 0x2000007
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0xe7b240 VA: 0x180e7b240 Token: 0x600000f Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000010 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30462 Token: 0x2000009
class Client.Models.SettlementHelperModel.ClientSettlementHelperModel : object {
    Models.Models.Settlement.SettlementModel _settlementModel; // 0x10
    Models.Models.WorldEntities.WorldEntitiesModel _worldEntitiesModel; // 0x18
    Models.Models.CharacterSlotsModel.ICharacterSlotsModel _characterSlotsModel; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x6000011 Flags: 0x1886
    void& .ctor(Models.Models.Settlement.SettlementModel settlementModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, Models.Models.CharacterSlotsModel.ICharacterSlotsModel characterSlotsModel);
    // RVA: 0xe52e00 VA: 0x180e52e00 Token: 0x6000012 Flags: 0x1e6
    bool& IsOwnerByEntityId(Models.References.PlotSlotDescription plotSlotDescription, int& characterEntityId);
    // RVA: 0xe52d00 VA: 0x180e52d00 Token: 0x6000013 Flags: 0x1e6
    bool& HaveAccessEntity(int& entityId, long& publicId);
    // RVA: 0xe53240 VA: 0x180e53240 Token: 0x6000014 Flags: 0x1e6
    bool& IsSettlementPlotOwner(long& publicId);
    // RVA: 0xe52f60 VA: 0x180e52f60 Token: 0x6000015 Flags: 0x1e6
    bool& IsSettlementHasOwner();
    // RVA: 0xe53100 VA: 0x180e53100 Token: 0x6000016 Flags: 0x1e6
    bool& IsSettlementOwner(int& characterEntityId);
    // RVA: 0xe53210 VA: 0x180e53210 Token: 0x6000017 Flags: 0x1e6
    bool& IsSettlementOwner(long& publicId);
    // RVA: 0xe52f80 VA: 0x180e52f80 Token: 0x6000018 Flags: 0x1e6
    bool& IsSettlementOwnerOrPlotOwner(int& characterEntityId);
    // RVA: 0xe530b0 VA: 0x180e530b0 Token: 0x6000019 Flags: 0x1e6
    bool& IsSettlementOwnerOrPlotOwner(long& publicId);
    // RVA: 0xe52f40 VA: 0x180e52f40 Token: 0x600001a Flags: 0x1e6
    bool& IsSectorHasOwner();
    // RVA: 0xe52de0 VA: 0x180e52de0 Token: 0x600001b Flags: 0x1e6
    bool& IsCentralSectorHasOwner();
}

// TypeDefIndex: 30463 Token: 0x200000a
class Client.Models.LocationBuilderPlotsDamageZonesModel.ILocationBuilderPlotsDamageZonesModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600001c Flags: 0x5c6
    Client.Models.LocationBuilderPlotSlotDamageZonesModel.ILocationBuilderPlotSlotDamageZonesModel GetPlotSlotDamageZones(Models.References.PlotSlotDescription slot);
}

// TypeDefIndex: 30464 Token: 0x200000b
class Client.Models.LocationBuilderPlotsDamageZonesModel.LocationBuilderPlotsDamageZonesModel : object {
    System.Collections.Generic.Dictionary`2<...> _slotDamageZones; // 0x10
    // RVA: 0xe56bd0 VA: 0x180e56bd0 Token: 0x600001d Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> slots);
    // RVA: 0xe56b70 VA: 0x180e56b70 Token: 0x600001e Flags: 0x1e6
    Client.Models.LocationBuilderPlotSlotDamageZonesModel.ILocationBuilderPlotSlotDamageZonesModel GetPlotSlotDamageZones(Models.References.PlotSlotDescription slot);
}

// TypeDefIndex: 30465 Token: 0x200000c
class Client.Models.LocationBuilderPlotsCollidersModel.ILocationBuilderPlotsCollidersModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600001f Flags: 0x5c6
    Client.Models.LocationBuilderPlotSlotCollidersModel.ILocationBuilderPlotSlotCollidersModel GetPlotSlotColliders(Models.References.PlotSlotDescription slot);
}

// TypeDefIndex: 30466 Token: 0x200000d
class Client.Models.LocationBuilderPlotsCollidersModel.LocationBuilderPlotsCollidersModel : object {
    System.Collections.Generic.Dictionary`2<...> _slotColliders; // 0x10
    // RVA: 0xe56900 VA: 0x180e56900 Token: 0x6000020 Flags: 0x1886
    void& .ctor(Models.References.Plot.PlotSchemeDescription scheme, System.Collections.Generic.IEnumerable`1<...> slots);
    // RVA: 0xe568a0 VA: 0x180e568a0 Token: 0x6000021 Flags: 0x1e6
    Client.Models.LocationBuilderPlotSlotCollidersModel.ILocationBuilderPlotSlotCollidersModel GetPlotSlotColliders(Models.References.PlotSlotDescription slot);
}

// TypeDefIndex: 30467 Token: 0x200000e
class Client.Models.LocationBuilderPlotSlotDamageZonesModel.ILocationBuilderPlotSlotDamageZonesModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000022 Flags: 0xdc6
    System.Collections.Generic.IReadOnlyList`1<...> get_CompoundWall();
}

// TypeDefIndex: 30468 Token: 0x200000f
class Client.Models.LocationBuilderPlotSlotDamageZonesModel.LocationBuilderPlotSlotDamageZonesModel : object {
    System.Collections.Generic.IReadOnlyList`1<...> <CompoundWall>k__BackingField; // 0x10
    // RVA: 0xe56700 VA: 0x180e56700 Token: 0x6000023 Flags: 0x1886
    void& .ctor();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000024 Flags: 0x9e6
    System.Collections.Generic.IReadOnlyList`1<...> get_CompoundWall();
}

// TypeDefIndex: 30469 Token: 0x2000010
class Client.Models.LocationBuilderPlotSlotCollidersModel.ILocationBuilderPlotSlotCollidersModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000025 Flags: 0xdc6
    Models.Utils.Data.Colliders.CollidersIdData get_MainBuilding();
    // RVA: 0x0 VA: 0x0 Token: 0x6000026 Flags: 0xdc6
    Models.Utils.Data.Colliders.CollidersIdData get_CompoundWall();
    // RVA: 0x0 VA: 0x0 Token: 0x6000027 Flags: 0x5c6
    Models.Utils.Data.Colliders.CollidersIdData OutBuilding(Models.References.Builder.OutbuildingSlotDescription slot);
}

// TypeDefIndex: 30470 Token: 0x2000011
class Client.Models.LocationBuilderPlotSlotCollidersModel.LocationBuilderPlotSlotCollidersModel : object {
    System.Collections.Generic.Dictionary`2<...> _outbuildingColliders; // 0x10
    Models.Utils.Data.Colliders.CollidersIdData <MainBuilding>k__BackingField; // 0x18
    Models.Utils.Data.Colliders.CollidersIdData <CompoundWall>k__BackingField; // 0x20
    // RVA: 0xe56400 VA: 0x180e56400 Token: 0x6000028 Flags: 0x1886
    void& .ctor(Models.References.Plot.PlotSchemeDescription scheme);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000029 Flags: 0x9e6
    Models.Utils.Data.Colliders.CollidersIdData get_MainBuilding();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600002a Flags: 0x9e6
    Models.Utils.Data.Colliders.CollidersIdData get_CompoundWall();
    // RVA: 0xe563a0 VA: 0x180e563a0 Token: 0x600002b Flags: 0x1e6
    Models.Utils.Data.Colliders.CollidersIdData OutBuilding(Models.References.Builder.OutbuildingSlotDescription slot);
}

// TypeDefIndex: 30471 Token: 0x2000012
class ClientCore.Utils.IClientUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x600002c Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30472 Token: 0x2000013
class ClientCore.Utils.SmoothValue.ISmoothValue {
    // RVA: 0x0 VA: 0x0 Token: 0x600002d Flags: 0xdc6
    long& get_Value();
    // RVA: 0x0 VA: 0x0 Token: 0x600002e Flags: 0x5c6
    void& Update(long& targetValue);
    // RVA: 0x0 VA: 0x0 Token: 0x600002f Flags: 0x5c6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x6000030 Flags: 0x5c6
    void& Reset();
    // RVA: 0x0 VA: 0x0 Token: 0x6000031 Flags: 0x5c6
    void& Reset(long& startValue);
}

// TypeDefIndex: 30473 Token: 0x2000014
class ClientCore.Utils.SmoothValue.SmoothValue : object {
    Framework.Core.Now.INow _now; // 0x10
    float& _valueChangeSpeed; // 0x18
    long& _currentValue; // 0x20
    long& _targetValue; // 0x28
    long& _ts; // 0x30
    // RVA: 0xe77ca0 VA: 0x180e77ca0 Token: 0x6000032 Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now, long& startValue, float& valueChangeSpeed);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000033 Flags: 0x9e6
    long& get_Value();
    // RVA: 0xe77c90 VA: 0x180e77c90 Token: 0x6000034 Flags: 0x1e6
    void& Update(long& targetValue);
    // RVA: 0xe77c80 VA: 0x180e77c80 Token: 0x6000035 Flags: 0x1e6
    void& Update();
    // RVA: 0xe77ab0 VA: 0x180e77ab0 Token: 0x6000036 Flags: 0x81
    void& InnerUpdate();
    // RVA: 0xe77c20 VA: 0x180e77c20 Token: 0x6000037 Flags: 0x1e6
    void& Reset();
    // RVA: 0xe77bb0 VA: 0x180e77bb0 Token: 0x6000038 Flags: 0x1e6
    void& Reset(long& startValue);
}

// TypeDefIndex: 30474 Token: 0x2000015
class ClientCore.Utils.CountAverageValue.CountAverageValue : object {
    int& _count; // 0x10
    System.Collections.Generic.Queue`1<...> _valuesQueue; // 0x18
    long& _average; // 0x20
    long& _sum; // 0x28
    // RVA: 0xe54080 VA: 0x180e54080 Token: 0x6000039 Flags: 0x1886
    void& .ctor(int& count);
    // RVA: 0xe53f80 VA: 0x180e53f80 Token: 0x600003a Flags: 0x1e6
    void& Add(long& value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600003b Flags: 0x9e6
    long& get_Average();
    // RVA: 0xe54030 VA: 0x180e54030 Token: 0x600003c Flags: 0x1e6
    void& Clear();
}

// TypeDefIndex: 30475 Token: 0x2000016
class ClientCore.Utils.CountAverageValue.ICountAverageValue {
    // RVA: 0x0 VA: 0x0 Token: 0x600003d Flags: 0x5c6
    void& Add(long& value);
    // RVA: 0x0 VA: 0x0 Token: 0x600003e Flags: 0xdc6
    long& get_Average();
    // RVA: 0x0 VA: 0x0 Token: 0x600003f Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30476 Token: 0x2000017
class ClientCore.Utils.AverageValue.AverageValue : object {
    Framework.Core.Now.INow _now; // 0x10
    long& _period; // 0x18
    long& _sum; // 0x20
    System.Collections.Generic.Queue`1<...> _tsQueue; // 0x28
    System.Collections.Generic.Queue`1<...> _valuesQueue; // 0x30
    // RVA: 0xe50950 VA: 0x180e50950 Token: 0x6000040 Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now, long& period);
    // RVA: 0xe50240 VA: 0x180e50240 Token: 0x6000041 Flags: 0x1e6
    void& Add(long& value);
    // RVA: 0xe507e0 VA: 0x180e507e0 Token: 0x6000042 Flags: 0x1e6
    bool& TryGetAverage(float average);
    // RVA: 0xe50650 VA: 0x180e50650 Token: 0x6000043 Flags: 0x1e6
    bool& TryGetAverage(float average, int count);
    // RVA: 0xe50360 VA: 0x180e50360 Token: 0x6000044 Flags: 0x1e6
    float& GetDeviation(float& average);
    // RVA: 0xe502f0 VA: 0x180e502f0 Token: 0x6000045 Flags: 0x1e6
    void& Clear();
    // RVA: 0xe50550 VA: 0x180e50550 Token: 0x6000046 Flags: 0x81
    void& RemoveOldValue();
    // RVA: 0xe50a30 VA: 0x180e50a30 Token: 0x6000047 Flags: 0x881
    long& get_Now();
}

// TypeDefIndex: 30477 Token: 0x2000018
class ClientCore.Utils.AverageValue.IAverageValue {
    // RVA: 0x0 VA: 0x0 Token: 0x6000048 Flags: 0x5c6
    void& Add(long& value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000049 Flags: 0x5c6
    bool& TryGetAverage(float average);
    // RVA: 0x0 VA: 0x0 Token: 0x600004a Flags: 0x5c6
    bool& TryGetAverage(float average, int count);
    // RVA: 0x0 VA: 0x0 Token: 0x600004b Flags: 0x5c6
    float& GetDeviation(float& average);
    // RVA: 0x0 VA: 0x0 Token: 0x600004c Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30478 Token: 0x2000019
class ClientCore.UrlSelectors.IUrlSelector {
    // RVA: 0x0 VA: 0x0 Token: 0x600004d Flags: 0x5c6
    string Get();
    // RVA: 0x0 VA: 0x0 Token: 0x600004e Flags: 0x5c6
    void& Next();
}

// TypeDefIndex: 30479 Token: 0x200001a
class ClientCore.UrlSelectors.RoundUrlSelector : object {
    System.Collections.Generic.IReadOnlyList`1<...> _urls; // 0x10
    int& _currentIndex; // 0x18
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x600004f Flags: 0x1886
    void& .ctor(System.Collections.Generic.IReadOnlyList`1<...> urls);
    // RVA: 0xe76f50 VA: 0x180e76f50 Token: 0x6000050 Flags: 0x1e6
    string Get();
    // RVA: 0xe77010 VA: 0x180e77010 Token: 0x6000051 Flags: 0x1e6
    void& Next();
}

// TypeDefIndex: 30480 Token: 0x200001b
class ClientCore.Updaters.UpdateCharactersRuntimeModelsUpdater : object {
    ClientCore.DataModels.IDataModels _dataModels; // 0x10
    ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel _updatedEntitiesModel; // 0x18
    int& _playerEntityId; // 0x20
    ClientCore.Time.TimeModel _time; // 0x28
    Models.Models.Content.ContentCacheModel _contentCacheModel; // 0x30
    Dictionary`2<...> _battleCharacters; // 0x38
    Dictionary`2<...> _vehicles; // 0x40
    System.Collections.Generic.Dictionary`2<...> _updatedCharactersByTickIndex; // 0x48
    long& _lastServerUpdateTs; // 0x50
    // RVA: 0xe7bcc0 VA: 0x180e7bcc0 Token: 0x6000052 Flags: 0x1886
    void& .ctor(ClientCore.DataModels.IDataModels dataModels, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel updatedEntitiesModel, int& playerEntityId, ClientCore.Time.TimeModel time, Models.Models.Content.ContentCacheModel contentCacheModel);
    // RVA: 0xe7b8c0 VA: 0x180e7b8c0 Token: 0x6000053 Flags: 0x1e6
    void& Update();
    // RVA: 0xe7b7b0 VA: 0x180e7b7b0 Token: 0x6000054 Flags: 0x81
    void& UpdateCharacterByVehicleSeat(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel);
    // RVA: 0xe7b580 VA: 0x180e7b580 Token: 0x6000055 Flags: 0x81
    bool& NeedUpdateCharacter(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel, ClientCore.DataModel.IDataModel characterDataModel, long newDataTickIndex);
    // RVA: 0xe7b320 VA: 0x180e7b320 Token: 0x6000056 Flags: 0x81
    bool& IsCharacterChanged(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel, ClientCore.DataModel.IDataModel characterDataModel, long newTickIndex);
    // RVA: 0xe7b410 VA: 0x180e7b410 Token: 0x6000057 Flags: 0x81
    bool& IsCharacterVehicleChanged(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel, long newTickIndex);
}

// TypeDefIndex: 30481 Token: 0x200001c
class ClientCore.Updaters.UpdateVehiclesRuntimeModelsUpdater : object {
    ClientCore.DataModels.IDataModels _dataModels; // 0x10
    ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel _updatedEntitiesModel; // 0x18
    Dictionary`2<...> _cars; // 0x20
    ClientCore.Time.TimeModel _time; // 0x28
    System.Collections.Generic.Dictionary`2<...> _entityIdToLastDataTickIndex; // 0x30
    long& _lastServerUpdateTs; // 0x38
    // RVA: 0xe7c5a0 VA: 0x180e7c5a0 Token: 0x6000058 Flags: 0x1886
    void& .ctor(ClientCore.DataModels.IDataModels dataModels, ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel updatedEntitiesModel, Dictionary`2<...> cars, ClientCore.Time.TimeModel time);
    // RVA: 0xe7c0a0 VA: 0x180e7c0a0 Token: 0x6000059 Flags: 0x1e6
    void& Update();
    // RVA: 0xe7bde0 VA: 0x180e7bde0 Token: 0x600005a Flags: 0x81
    bool& NeedUpdateCar(Models.Models.Car.CarModel car, ClientCore.DataModel.IDataModel carDataModel, long newDataTickIndex);
    // RVA: 0xe7bed0 VA: 0x180e7bed0 Token: 0x600005b Flags: 0x81
    void& UpdateCarDriveInput(Models.Models.Car.CarModel car);
}

// TypeDefIndex: 30482 Token: 0x200001d
class ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600005c Flags: 0xdc6
    System.Collections.Generic.HashSet`1<...> get_Added();
    // RVA: 0x0 VA: 0x0 Token: 0x600005d Flags: 0xdc6
    System.Collections.Generic.HashSet`1<...> get_Removed();
    // RVA: 0x0 VA: 0x0 Token: 0x600005e Flags: 0x5c6
    void& Add(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x600005f Flags: 0x5c6
    void& Remove(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000060 Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30483 Token: 0x200001e
class ClientCore.UpdatedEntitiesModel.UpdatedEntitiesModel : object {
    System.Collections.Generic.HashSet`1<...> _added; // 0x10
    System.Collections.Generic.HashSet`1<...> _removed; // 0x18
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000061 Flags: 0x9e6
    System.Collections.Generic.HashSet`1<...> get_Added();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000062 Flags: 0x9e6
    System.Collections.Generic.HashSet`1<...> get_Removed();
    // RVA: 0xe7c690 VA: 0x180e7c690 Token: 0x6000063 Flags: 0x1e6
    void& Add(int& id);
    // RVA: 0xe7c770 VA: 0x180e7c770 Token: 0x6000064 Flags: 0x1e6
    void& Remove(int& id);
    // RVA: 0xe7c710 VA: 0x180e7c710 Token: 0x6000065 Flags: 0x1e6
    void& Clear();
    // RVA: 0xe7c7f0 VA: 0x180e7c7f0 Token: 0x6000066 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30484 Token: 0x200001f
class ClientCore.Time.ClientServerShiftModel : object {
    ClientCore.Utils.CountAverageValue.ICountAverageValue <AverageValue>k__BackingField; // 0x10
    ClientCore.Utils.SmoothValue.ISmoothValue <SmoothValue>k__BackingField; // 0x18
    // RVA: 0xe52bc0 VA: 0x180e52bc0 Token: 0x6000067 Flags: 0x1886
    void& .ctor(int& averageValuesCount, Framework.Core.Now.INow now, float& valueInTimeChangeSpeed);
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000068 Flags: 0x886
    ClientCore.Utils.CountAverageValue.ICountAverageValue get_AverageValue();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000069 Flags: 0x886
    ClientCore.Utils.SmoothValue.ISmoothValue get_SmoothValue();
    // RVA: 0xe52ba0 VA: 0x180e52ba0 Token: 0x600006a Flags: 0x96
    long& CalculateShift(long& serverTs, long& clientTs, long& rtt);
}

// TypeDefIndex: 30485 Token: 0x2000020
class ClientCore.Time.StopwatchNow : object {
    System.DateTime& _start; // 0x10
    System.Diagnostics.Stopwatch _watch; // 0x18
    double& _appStart; // 0x20
    // RVA: 0xe77d60 VA: 0x180e77d60 Token: 0x600006b Flags: 0x1886
    void& .ctor();
    // RVA: 0xe77e90 VA: 0x180e77e90 Token: 0x600006c Flags: 0x9e6
    double& get_Get();
    // RVA: 0xe77d40 VA: 0x180e77d40 Token: 0x600006d Flags: 0x1e6
    void& Dispose();
}

// TypeDefIndex: 30486 Token: 0x2000021
class ClientCore.Time.TimeModel : object {
    float& ValueInTimeChangeSpeed; // 0x0
    long& EmptyInputTickIndex; // 0x0
    int& <ServerTickPeriod>k__BackingField; // 0x10
    ClientCore.Time.ClientServerShiftModel <ShiftModel>k__BackingField; // 0x18
    ClientCore.Time.TimeInitArgsModel.ITimeInitArgsModel <InitArgsModel>k__BackingField; // 0x20
    ClientCore.Time.TimeUpdateEventsModel.ITimeUpdateEventsModel <UpdateEventsModel>k__BackingField; // 0x28
    ClientCore.Time.TimeInputEventsModel.ITimeInputEventsModel <InputEventsModel>k__BackingField; // 0x30
    ClientCore.Time.TimeBuffer.Model.ITimeBufferModel <InputTimeBufferModel>k__BackingField; // 0x38
    ClientCore.Time.TimeBuffer.Model.ITimeBufferModel <UpdateTimeBufferModel>k__BackingField; // 0x40
    ClientCore.Utils.SmoothValue.ISmoothValue <RttSmoothValue>k__BackingField; // 0x48
    long& <ServerStartTs>k__BackingField; // 0x50
    Framework.Core.Now.ISetNow <ServerNow>k__BackingField; // 0x58
    Framework.Core.Now.ISetNow <SimulatedNow>k__BackingField; // 0x60
    Framework.Core.Now.ISetNow <PlayerNow>k__BackingField; // 0x68
    long& <LastServerUpdateTs>k__BackingField; // 0x70
    long& <LastGuaranteedDeliveredInputTick>k__BackingField; // 0x78
    long& <LastPlayerTickIndex>k__BackingField; // 0x80
    bool& <IsNewPlayerTick>k__BackingField; // 0x88
    // RVA: 0xe79770 VA: 0x180e79770 Token: 0x600006e Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now, int& serverTickPeriod);
    // RVA: 0x7aa080 VA: 0x1807aa080 Token: 0x600006f Flags: 0x886
    int& get_ServerTickPeriod();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000070 Flags: 0x886
    ClientCore.Time.ClientServerShiftModel get_ShiftModel();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000071 Flags: 0x886
    ClientCore.Time.TimeInitArgsModel.ITimeInitArgsModel get_InitArgsModel();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000072 Flags: 0x886
    ClientCore.Time.TimeUpdateEventsModel.ITimeUpdateEventsModel get_UpdateEventsModel();
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000073 Flags: 0x886
    ClientCore.Time.TimeInputEventsModel.ITimeInputEventsModel get_InputEventsModel();
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000074 Flags: 0x886
    ClientCore.Time.TimeBuffer.Model.ITimeBufferModel get_InputTimeBufferModel();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000075 Flags: 0x886
    ClientCore.Time.TimeBuffer.Model.ITimeBufferModel get_UpdateTimeBufferModel();
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000076 Flags: 0x886
    ClientCore.Utils.SmoothValue.ISmoothValue get_RttSmoothValue();
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000077 Flags: 0x886
    long& get_ServerStartTs();
    // RVA: 0xb35e50 VA: 0x180b35e50 Token: 0x6000078 Flags: 0x886
    void& set_ServerStartTs(long& value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000079 Flags: 0x886
    Framework.Core.Now.ISetNow get_ServerNow();
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x600007a Flags: 0x886
    Framework.Core.Now.ISetNow get_SimulatedNow();
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x600007b Flags: 0x886
    Framework.Core.Now.ISetNow get_PlayerNow();
    // RVA: 0xe79760 VA: 0x180e79760 Token: 0x600007c Flags: 0x86
    long& GetTickStartTs(long& tickIndex);
    // RVA: 0xe79740 VA: 0x180e79740 Token: 0x600007d Flags: 0x86
    long& GetTickIndexByTs(long& ts);
    // RVA: 0xe79b10 VA: 0x180e79b10 Token: 0x600007e Flags: 0x886
    long& get_PlayerTickIndex();
    // RVA: 0xe79b80 VA: 0x180e79b80 Token: 0x600007f Flags: 0x886
    long& get_SimulatedTickIndex();
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x6000080 Flags: 0x886
    long& get_LastServerUpdateTs();
    // RVA: 0xab7fb0 VA: 0x180ab7fb0 Token: 0x6000081 Flags: 0x886
    void& set_LastServerUpdateTs(long& value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000082 Flags: 0x886
    long& get_LastGuaranteedDeliveredInputTick();
    // RVA: 0xab7fa0 VA: 0x180ab7fa0 Token: 0x6000083 Flags: 0x886
    void& set_LastGuaranteedDeliveredInputTick(long& value);
    // RVA: 0xab7f60 VA: 0x180ab7f60 Token: 0x6000084 Flags: 0x886
    void& set_LastPlayerTickIndex(long& value);
    // RVA: 0x925800 VA: 0x180925800 Token: 0x6000085 Flags: 0x886
    long& get_LastPlayerTickIndex();
    // RVA: 0xe79b00 VA: 0x180e79b00 Token: 0x6000086 Flags: 0x886
    bool& get_IsNewPlayerTick();
    // RVA: 0xe79bf0 VA: 0x180e79bf0 Token: 0x6000087 Flags: 0x886
    void& set_IsNewPlayerTick(bool& value);
    // RVA: 0xe795d0 VA: 0x180e795d0 Token: 0x6000088 Flags: 0x86
    long& GetIndexRollback();
}

// TypeDefIndex: 30487 Token: 0x2000022
class ClientCore.Time.UserTimeModel : object {
    float& _valueInTimeChangeSpeed; // 0x0
    Framework.Core.Now.ISetNow <ServerNow>k__BackingField; // 0x10
    ClientCore.Time.ClientServerShiftModel <ShiftModel>k__BackingField; // 0x18
    // RVA: 0xe7c8a0 VA: 0x180e7c8a0 Token: 0x6000089 Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now);
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600008a Flags: 0x886
    Framework.Core.Now.ISetNow get_ServerNow();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600008b Flags: 0x886
    ClientCore.Time.ClientServerShiftModel get_ShiftModel();
}

// TypeDefIndex: 30488 Token: 0x2000023
class ClientCore.Time.TimeUpdater.ITimeUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x600008c Flags: 0x5c6
    void& Update(long& rawRtt);
}

// TypeDefIndex: 30489 Token: 0x2000024
class ClientCore.Time.TimeUpdater.IUserTimeUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x600008d Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30490 Token: 0x2000025
class ClientCore.Time.TimeUpdater.TimeUpdater : object {
    Framework.Core.Now.INow _now; // 0x10
    ClientCore.Time.TimeModel _time; // 0x18
    ClientCore.Time.ClientServerShiftModel _shiftModel; // 0x20
    ClientCore.Time.TimeBuffer.Updater.ITimeBufferModelUpdater _inputTimeBufferModelUpdater; // 0x28
    ClientCore.Time.TimeBuffer.Updater.ITimeBufferModelUpdater _updateTimeBufferModelUpdater; // 0x30
    long& _clientTs; // 0x38
    // RVA: 0xe7afb0 VA: 0x180e7afb0 Token: 0x600008e Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now, ClientCore.Time.TimeModel time);
    // RVA: 0xe7ae10 VA: 0x180e7ae10 Token: 0x600008f Flags: 0x1e6
    void& Update(long& rawRtt);
    // RVA: 0xe7a6c0 VA: 0x180e7a6c0 Token: 0x6000090 Flags: 0x81
    void& InitTime(long& clientTs, long& rawRtt);
    // RVA: 0xe7a3f0 VA: 0x180e7a3f0 Token: 0x6000091 Flags: 0x81
    void& FillUpdatesShifts(long& rtt);
    // RVA: 0xe7aaa0 VA: 0x180e7aaa0 Token: 0x6000092 Flags: 0x81
    void& UpdateTime(long& previousClientTs, long& currentClientTs, long& rawRtt);
    // RVA: 0xe7a650 VA: 0x180e7a650 Token: 0x6000093 Flags: 0x81
    long& GetNextServerTickTs(long& serverTs);
    // RVA: 0xe79f20 VA: 0x180e79f20 Token: 0x6000094 Flags: 0x81
    void& FillInputsBuffer();
    // RVA: 0xe7a160 VA: 0x180e7a160 Token: 0x6000095 Flags: 0x81
    void& FillUpdatesBuffer(long& clientNow);
    // RVA: 0xe79e20 VA: 0x180e79e20 Token: 0x6000096 Flags: 0x81
    int& CalculateUpdateBufferTime(long& clientNow, long& simulationNow, long& clientReceiveTs, long& updateTickIndex);
    // RVA: 0xe79e50 VA: 0x180e79e50 Token: 0x6000097 Flags: 0x81
    long& ClampCalculatedValue(long& oldValue, long& calculatedValue, float& valueChangeSpeed, long& dt);
}

// TypeDefIndex: 30491 Token: 0x2000026
class ClientCore.Time.TimeUpdater.UserTimeUpdater : object {
    Framework.Core.Now.INow _now; // 0x10
    ClientCore.Time.UserTimeModel _time; // 0x18
    ClientCore.Time.ClientServerShiftModel _shiftModel; // 0x20
    // RVA: 0xe7ca80 VA: 0x180e7ca80 Token: 0x6000098 Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now, ClientCore.Time.UserTimeModel time);
    // RVA: 0xe7c960 VA: 0x180e7c960 Token: 0x6000099 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30492 Token: 0x2000027
class ClientCore.Time.TimeUpdateEventsModel.ITimeUpdateEventsModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600009a Flags: 0xdc6
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x600009b Flags: 0x5c6
    ClientCore.Time.TimeUpdateEventsModel.TimeUpdateData GetEvent(int& index);
    // RVA: 0x0 VA: 0x0 Token: 0x600009c Flags: 0x5c6
    void& Add(long& serverRealTs, long& tickIndex, long& clientReceiveTs);
    // RVA: 0x0 VA: 0x0 Token: 0x600009d Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30493 Token: 0x2000028
class ClientCore.Time.TimeUpdateEventsModel.TimeUpdateData : System.ValueType {
    long& ServerRealTs; // 0x10
    long& TickIndex; // 0x18
    long& ClientReceiveTs; // 0x20
}

// TypeDefIndex: 30494 Token: 0x2000029
class ClientCore.Time.TimeUpdateEventsModel.TimeUpdateEventsModel : object {
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> _eventsSet; // 0x10
    // RVA: 0xe79dd0 VA: 0x180e79dd0 Token: 0x600009e Flags: 0x9e6
    int& get_Count();
    // RVA: 0xe79cf0 VA: 0x180e79cf0 Token: 0x600009f Flags: 0x1e6
    ClientCore.Time.TimeUpdateEventsModel.TimeUpdateData GetEvent(int& index);
    // RVA: 0xe79c00 VA: 0x180e79c00 Token: 0x60000a0 Flags: 0x1e6
    void& Add(long& serverRealTs, long& tickIndex, long& clientReceiveTs);
    // RVA: 0xe79ca0 VA: 0x180e79ca0 Token: 0x60000a1 Flags: 0x1e6
    void& Clear();
    // RVA: 0xe79d50 VA: 0x180e79d50 Token: 0x60000a2 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30495 Token: 0x200002a
class ClientCore.Time.TimeInputEventsModel.ITimeInputEventsModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60000a3 Flags: 0xdc6
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x60000a4 Flags: 0x5c6
    ClientCore.Time.TimeInputEventsModel.TimeInputData GetEvent(int& index);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a5 Flags: 0x5c6
    void& Add(long& inputIndex, int& inputBufferTime);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a6 Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30496 Token: 0x200002b
class ClientCore.Time.TimeInputEventsModel.TimeInputData : System.ValueType {
    long& TickIndex; // 0x10
    int& BufferTime; // 0x18
}

// TypeDefIndex: 30497 Token: 0x200002c
class ClientCore.Time.TimeInputEventsModel.TimeInputEventsModel : object {
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> _eventsSet; // 0x10
    // RVA: 0xe79580 VA: 0x180e79580 Token: 0x60000a7 Flags: 0x9e6
    int& get_Count();
    // RVA: 0xe794a0 VA: 0x180e794a0 Token: 0x60000a8 Flags: 0x1e6
    ClientCore.Time.TimeInputEventsModel.TimeInputData GetEvent(int& index);
    // RVA: 0xe793c0 VA: 0x180e793c0 Token: 0x60000a9 Flags: 0x1e6
    void& Add(long& inputIndex, int& inputBufferTime);
    // RVA: 0xe79450 VA: 0x180e79450 Token: 0x60000aa Flags: 0x1e6
    void& Clear();
    // RVA: 0xe79500 VA: 0x180e79500 Token: 0x60000ab Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30498 Token: 0x200002d
class ClientCore.Time.TimeInitArgsModel.ITimeInitArgsModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60000ac Flags: 0xdc6
    bool& get_HasArgs();
    // RVA: 0x0 VA: 0x0 Token: 0x60000ad Flags: 0x5c6
    void& SetArgs(long& serverRealTs, long& serverTickStartTs, long& serverTickIndex, long& clientReceiveTs);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ae Flags: 0x5c6
    void& Unset();
    // RVA: 0x0 VA: 0x0 Token: 0x60000af Flags: 0xdc6
    long& get_ServerRealTs();
    // RVA: 0x0 VA: 0x0 Token: 0x60000b0 Flags: 0xdc6
    long& get_ServerTickStartTs();
    // RVA: 0x0 VA: 0x0 Token: 0x60000b1 Flags: 0xdc6
    long& get_ServerTickIndex();
    // RVA: 0x0 VA: 0x0 Token: 0x60000b2 Flags: 0xdc6
    long& get_ClientReceiveTs();
    // RVA: 0x0 VA: 0x0 Token: 0x60000b3 Flags: 0xdc6
    bool& get_IsInitialized();
    // RVA: 0x0 VA: 0x0 Token: 0x60000b4 Flags: 0xdc6
    void& set_IsInitialized(bool& value);
}

// TypeDefIndex: 30499 Token: 0x200002e
class ClientCore.Time.TimeInitArgsModel.TimeInitArgsModel : object {
    bool& _isSet; // 0x10
    long& _serverRealTs; // 0x18
    long& _serverTickStartTs; // 0x20
    long& _serverTickIndex; // 0x28
    long& _clientReceiveTs; // 0x30
    bool& <IsInitialized>k__BackingField; // 0x38
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x60000b5 Flags: 0x9e6
    bool& get_HasArgs();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000b6 Flags: 0x9e6
    long& get_ServerRealTs();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000b7 Flags: 0x9e6
    long& get_ServerTickStartTs();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60000b8 Flags: 0x9e6
    long& get_ServerTickIndex();
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60000b9 Flags: 0x9e6
    long& get_ClientReceiveTs();
    // RVA: 0xe793a0 VA: 0x180e793a0 Token: 0x60000ba Flags: 0x1e6
    void& SetArgs(long& serverRealTs, long& serverTickStartTs, long& serverTickIndex, long& clientReceiveTs);
    // RVA: 0x844d10 VA: 0x180844d10 Token: 0x60000bb Flags: 0x1e6
    void& Unset();
    // RVA: 0x8b60c0 VA: 0x1808b60c0 Token: 0x60000bc Flags: 0x9e6
    bool& get_IsInitialized();
    // RVA: 0x8b60d0 VA: 0x1808b60d0 Token: 0x60000bd Flags: 0x9e6
    void& set_IsInitialized(bool& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000be Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30500 Token: 0x200002f
class ClientCore.Time.TimeBuffer.Updater.ITimeBufferModelUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60000bf Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30501 Token: 0x2000030
class ClientCore.Time.TimeBuffer.Updater.TimeBufferModelUpdater : object {
    ClientCore.Time.TimeBuffer.Model.ITimeBufferModel _model; // 0x10
    Framework.Core.Now.INow _now; // 0x18
    long& _recalcPeriod; // 0x20
    // RVA: 0xe79000 VA: 0x180e79000 Token: 0x60000c0 Flags: 0x1886
    void& .ctor(ClientCore.Time.TimeBuffer.Model.ITimeBufferModel model, Framework.Core.Now.INow now, long& recalcPeriod);
    // RVA: 0xe78c80 VA: 0x180e78c80 Token: 0x60000c1 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30502 Token: 0x2000031
class ClientCore.Time.TimeBuffer.Model.ITimeBufferModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60000c2 Flags: 0x5c6
    void& AddTime(int& time);
    // RVA: 0x0 VA: 0x0 Token: 0x60000c3 Flags: 0x5c6
    void& Reset();
    // RVA: 0x0 VA: 0x0 Token: 0x60000c4 Flags: 0xdc6
    long& get_TargetTime();
    // RVA: 0x0 VA: 0x0 Token: 0x60000c5 Flags: 0xdc6
    long& get_Step();
    // RVA: 0x0 VA: 0x0 Token: 0x60000c6 Flags: 0xdc6
    long& get_MinBufferSize();
    // RVA: 0x0 VA: 0x0 Token: 0x60000c7 Flags: 0xdc6
    long& get_MaxBufferSize();
    // RVA: 0x0 VA: 0x0 Token: 0x60000c8 Flags: 0xdc6
    long& get_BufferSize();
    // RVA: 0x0 VA: 0x0 Token: 0x60000c9 Flags: 0xdc6
    void& set_BufferSize(long& value);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ca Flags: 0xdc6
    long& get_RecalcTs();
    // RVA: 0x0 VA: 0x0 Token: 0x60000cb Flags: 0xdc6
    void& set_RecalcTs(long& value);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cc Flags: 0x5c6
    bool& TryGetAverageTime(float averageTime);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cd Flags: 0xdc6
    float& get_AverageTime();
    // RVA: 0x0 VA: 0x0 Token: 0x60000ce Flags: 0x5c6
    float& GetDeviation(float& averageTime);
}

// TypeDefIndex: 30503 Token: 0x2000032
class ClientCore.Time.TimeBuffer.Model.TimeBufferModel : object {
    long& _startBufferSize; // 0x10
    ClientCore.Utils.AverageValue.IAverageValue _times; // 0x18
    long& <TargetTime>k__BackingField; // 0x20
    long& <Step>k__BackingField; // 0x28
    long& <MinBufferSize>k__BackingField; // 0x30
    long& <MaxBufferSize>k__BackingField; // 0x38
    long& <BufferSize>k__BackingField; // 0x40
    long& <RecalcTs>k__BackingField; // 0x48
    // RVA: 0xe791e0 VA: 0x180e791e0 Token: 0x60000cf Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now, long& targetTime, long& minBufferSize, long& maxBufferSize, long& step, long& startBufferSize, long& recalcPeriod);
    // RVA: 0xe79060 VA: 0x180e79060 Token: 0x60000d0 Flags: 0x1e6
    void& AddTime(int& time);
    // RVA: 0xe79120 VA: 0x180e79120 Token: 0x60000d1 Flags: 0x1e6
    void& Reset();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000d2 Flags: 0x9e6
    long& get_TargetTime();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60000d3 Flags: 0x9e6
    long& get_Step();
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60000d4 Flags: 0x9e6
    long& get_MinBufferSize();
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60000d5 Flags: 0x9e6
    long& get_MaxBufferSize();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60000d6 Flags: 0x9e6
    long& get_BufferSize();
    // RVA: 0x9d2780 VA: 0x1809d2780 Token: 0x60000d7 Flags: 0x9e6
    void& set_BufferSize(long& value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60000d8 Flags: 0x9e6
    long& get_RecalcTs();
    // RVA: 0x981d00 VA: 0x180981d00 Token: 0x60000d9 Flags: 0x9e6
    void& set_RecalcTs(long& value);
    // RVA: 0xe79180 VA: 0x180e79180 Token: 0x60000da Flags: 0x1e6
    bool& TryGetAverageTime(float averageTime);
    // RVA: 0xe79340 VA: 0x180e79340 Token: 0x60000db Flags: 0x9e6
    float& get_AverageTime();
    // RVA: 0xe790c0 VA: 0x180e790c0 Token: 0x60000dc Flags: 0x1e6
    float& GetDeviation(float& averageTime);
}

// TypeDefIndex: 30504 Token: 0x2000033
class ClientCore.Systems.BattleCharacterStaminaClientSystem : Models.Systems.BattleCharacterStaminaSystem {
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60000dd Flags: 0xc4
    void& HandleDamage(int& entityId, int& damage, long& now);
    // RVA: 0xe50a80 VA: 0x180e50a80 Token: 0x60000de Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30505 Token: 0x2000034
class ClientCore.Systems.CarAnyPredictionSavePhysicsAndTickDataSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    // RVA: 0xe51b30 VA: 0x180e51b30 Token: 0x60000df Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel);
    // RVA: 0xe512e0 VA: 0x180e512e0 Token: 0x60000e0 Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
    // RVA: 0xe51250 VA: 0x180e51250 Token: 0x60000e1 Flags: 0x91
    Models.Timeline.Data.Entity.CarWheelTimelineTickData& BuildWheelTimelineTickData(System.ValueTuple`3<...>& wheelTickData);
}

// TypeDefIndex: 30506 Token: 0x2000035
class ClientCore.Systems.CarAnyPredictionUpdatePhysicsAndTickDataSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    float& _eps; // 0x0
    // RVA: 0xe52520 VA: 0x180e52520 Token: 0x60000e2 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel);
    // RVA: 0xe51b90 VA: 0x180e51b90 Token: 0x60000e3 Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
    // RVA: 0xe52070 VA: 0x180e52070 Token: 0x60000e4 Flags: 0x81
    void& UpdatePhysicsScene(Models.Timeline.Data.Entity.CarTimelineTickData timelineTickData, Models.Timeline.Data.Entity.CarTimelineSubTickData timelineSubTickData, Models.Physics.PhysicsBodies.PhysicsBodyId& bodyId);
    // RVA: 0xe524a0 VA: 0x180e524a0 Token: 0x60000e5 Flags: 0x91
    void& UpdateWheel(Models.Timeline.Data.Entity.CarWheelTimelineTickData timelineTickData, System.ValueTuple`3<...>& wheelTickData);
}

// TypeDefIndex: 30507 Token: 0x2000036
class ClientCore.Systems.CarVsCarCollisionClientSystem : Models.Systems.CarVsCarCollisionSystem {
    Dictionary`2<...> _predictedCars; // 0x30
    // RVA: 0xe525e0 VA: 0x180e525e0 Token: 0x60000e6 Flags: 0x1886
    void& .ctor(Dictionary`2<...> characters, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Physics.Collections.Data.PhysicsLinkedListData`1<...> carVsCarSpecialCollisions, Dictionary`2<...> predictedCars);
    // RVA: 0xe52580 VA: 0x180e52580 Token: 0x60000e7 Flags: 0xc4
    bool& IsCanApplyTurnWheelsBonnetToTrunkCollisionEffect(Models.Models.Car.CarModel carWithTrunk);
}

// TypeDefIndex: 30508 Token: 0x2000037
class ClientCore.Systems.CharacterControllerPhysicsPredictionSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    // RVA: 0xe52aa0 VA: 0x180e52aa0 Token: 0x60000e8 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel);
    // RVA: 0xe52610 VA: 0x180e52610 Token: 0x60000e9 Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30509 Token: 0x2000038
class ClientCore.Systems.ClearVehicleBreakableCollidersCollisionSystem : object {
    ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel _vehicleCollisionsWithBreakableCollidersModel; // 0x10
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x60000ea Flags: 0x1886
    void& .ctor(ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel);
    // RVA: 0xe52b00 VA: 0x180e52b00 Token: 0x60000eb Flags: 0x1e6
    void& Update(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30510 Token: 0x2000039
class ClientCore.Systems.ClearVehiclesCollisionSystem : object {
    ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel _vehiclesCollisionsModel; // 0x10
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x60000ec Flags: 0x1886
    void& .ctor(ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel);
    // RVA: 0xe52b50 VA: 0x180e52b50 Token: 0x60000ed Flags: 0x1e6
    void& Update(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30511 Token: 0x200003a
class ClientCore.Systems.CollectVehicleCollisionsWithBreakableCollidersSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    Models.Models.PhysicsBodies.PhysicsBodiesModel _physicsBodiesModel; // 0x40
    ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel _vehicleCollisionsWithBreakableCollidersModel; // 0x48
    // RVA: 0xe53730 VA: 0x180e53730 Token: 0x60000ee Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel);
    // RVA: 0xe53470 VA: 0x180e53470 Token: 0x60000ef Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30512 Token: 0x200003b
class ClientCore.Systems.CollectVehiclesCollisionsSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    Models.Models.PhysicsBodies.PhysicsBodiesModel _physicsBodiesModel; // 0x40
    ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel _vehiclesCollisionsModel; // 0x48
    System.Collections.Generic.List`1<...> _usedContacts; // 0x50
    // RVA: 0xe53e90 VA: 0x180e53e90 Token: 0x60000f0 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel);
    // RVA: 0xe537d0 VA: 0x180e537d0 Token: 0x60000f1 Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30513 Token: 0x200003c
class ClientCore.Systems.HelicopterAnyPredictionSavePhysicsAndTickDataSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    // RVA: 0xe55c20 VA: 0x180e55c20 Token: 0x60000f2 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel);
    // RVA: 0xe55800 VA: 0x180e55800 Token: 0x60000f3 Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30514 Token: 0x200003d
class ClientCore.Systems.HelicopterAnyPredictionUpdatePhysicsAndTickDataSystem : Framework.Ecs.System.System`1<...> {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x38
    float& _eps; // 0x0
    // RVA: 0xe56340 VA: 0x180e56340 Token: 0x60000f4 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel);
    // RVA: 0xe55c80 VA: 0x180e55c80 Token: 0x60000f5 Flags: 0xc4
    void& Tick(Framework.Ecs.Tick.ITick tick);
    // RVA: 0xe55f20 VA: 0x180e55f20 Token: 0x60000f6 Flags: 0x81
    void& UpdatePhysicsScene(Models.Timeline.Data.Entity.HelicopterTimelineData timelineData, Models.Physics.PhysicsBodies.PhysicsBodyId& bodyId);
}

// TypeDefIndex: 30515 Token: 0x200003e
class ClientCore.SteamOps.ISteamOpsApiClient {
    // RVA: 0x0 VA: 0x0 Token: 0x60000f7 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> StoreInfo(string steamTicket);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f8 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> CreateOrder(string steamTicket, ClientCore.SteamOps.Requests.CreateOrderRequest request);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f9 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> AuthorizeOrder(string steamTicket, long& orderId);
}

// TypeDefIndex: 30516 Token: 0x200003f
class ClientCore.SteamOps.Responses.DetailErrorResponse : object {
    string <Message>k__BackingField; // 0x10
    string <Slug>k__BackingField; // 0x18
    // RVA: 0x90a5b0 VA: 0x18090a5b0 Token: 0x60000fa Flags: 0x1886
    void& .ctor(string Message, string Slug);
    // RVA: 0xe557b0 VA: 0x180e557b0 Token: 0x60000fb Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60000fc Flags: 0x886
    string get_Message();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60000fd Flags: 0x886
    void& set_Message(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000fe Flags: 0x886
    string get_Slug();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60000ff Flags: 0x886
    void& set_Slug(string value);
    // RVA: 0xe55640 VA: 0x180e55640 Token: 0x6000100 Flags: 0xc6
    string ToString();
    // RVA: 0xe555a0 VA: 0x180e555a0 Token: 0x6000101 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x6000102 Flags: 0x896
    bool& op_Inequality(ClientCore.SteamOps.Responses.DetailErrorResponse left, ClientCore.SteamOps.Responses.DetailErrorResponse right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000103 Flags: 0x896
    bool& op_Equality(ClientCore.SteamOps.Responses.DetailErrorResponse left, ClientCore.SteamOps.Responses.DetailErrorResponse right);
    // RVA: 0xe55490 VA: 0x180e55490 Token: 0x6000104 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe552c0 VA: 0x180e552c0 Token: 0x6000105 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe55350 VA: 0x180e55350 Token: 0x6000106 Flags: 0x1c6
    bool& Equals(ClientCore.SteamOps.Responses.DetailErrorResponse other);
    // RVA: 0xe55730 VA: 0x180e55730 Token: 0x6000107 Flags: 0x1c6
    ClientCore.SteamOps.Responses.DetailErrorResponse <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x6000108 Flags: 0x1884
    void& .ctor(ClientCore.SteamOps.Responses.DetailErrorResponse original);
    // RVA: 0x90a0a0 VA: 0x18090a0a0 Token: 0x6000109 Flags: 0x86
    void& Deconstruct(string Message, string Slug);
}

// TypeDefIndex: 30517 Token: 0x2000040
class ClientCore.SteamOps.Responses.OrderResponse : object {
    long& <OrderId>k__BackingField; // 0x10
    long& <TransactionId>k__BackingField; // 0x18
    // RVA: 0xabb910 VA: 0x180abb910 Token: 0x600010a Flags: 0x1886
    void& .ctor(long& OrderId, long& TransactionId);
    // RVA: 0xe585a0 VA: 0x180e585a0 Token: 0x600010b Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600010c Flags: 0x886
    long& get_OrderId();
    // RVA: 0x8bfd60 VA: 0x1808bfd60 Token: 0x600010d Flags: 0x886
    void& set_OrderId(long& value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600010e Flags: 0x886
    long& get_TransactionId();
    // RVA: 0x8d5a40 VA: 0x1808d5a40 Token: 0x600010f Flags: 0x886
    void& set_TransactionId(long& value);
    // RVA: 0xe58440 VA: 0x180e58440 Token: 0x6000110 Flags: 0xc6
    string ToString();
    // RVA: 0xe58370 VA: 0x180e58370 Token: 0x6000111 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x6000112 Flags: 0x896
    bool& op_Inequality(ClientCore.SteamOps.Responses.OrderResponse left, ClientCore.SteamOps.Responses.OrderResponse right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000113 Flags: 0x896
    bool& op_Equality(ClientCore.SteamOps.Responses.OrderResponse left, ClientCore.SteamOps.Responses.OrderResponse right);
    // RVA: 0xe58260 VA: 0x180e58260 Token: 0x6000114 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe581d0 VA: 0x180e581d0 Token: 0x6000115 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe58090 VA: 0x180e58090 Token: 0x6000116 Flags: 0x1c6
    bool& Equals(ClientCore.SteamOps.Responses.OrderResponse other);
    // RVA: 0xe58530 VA: 0x180e58530 Token: 0x6000117 Flags: 0x1c6
    ClientCore.SteamOps.Responses.OrderResponse <Clone>$();
    // RVA: 0xabb8d0 VA: 0x180abb8d0 Token: 0x6000118 Flags: 0x1884
    void& .ctor(ClientCore.SteamOps.Responses.OrderResponse original);
    // RVA: 0xabb2d0 VA: 0x180abb2d0 Token: 0x6000119 Flags: 0x86
    void& Deconstruct(long OrderId, long TransactionId);
}

// TypeDefIndex: 30518 Token: 0x2000041
class ClientCore.SteamOps.Responses.StoreInfoResponse : object {
    ClientCore.SteamOps.Responses.StoreUserInfo <User>k__BackingField; // 0x10
    string[] <TransactionTiers>k__BackingField; // 0x18
    // RVA: 0x90a5b0 VA: 0x18090a5b0 Token: 0x600011a Flags: 0x1886
    void& .ctor(ClientCore.SteamOps.Responses.StoreUserInfo User, string[] TransactionTiers);
    // RVA: 0xe78420 VA: 0x180e78420 Token: 0x600011b Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600011c Flags: 0x886
    ClientCore.SteamOps.Responses.StoreUserInfo get_User();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x600011d Flags: 0x886
    void& set_User(ClientCore.SteamOps.Responses.StoreUserInfo value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600011e Flags: 0x886
    string[] get_TransactionTiers();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x600011f Flags: 0x886
    void& set_TransactionTiers(string[] value);
    // RVA: 0xe782b0 VA: 0x180e782b0 Token: 0x6000120 Flags: 0xc6
    string ToString();
    // RVA: 0xe78210 VA: 0x180e78210 Token: 0x6000121 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x6000122 Flags: 0x896
    bool& op_Inequality(ClientCore.SteamOps.Responses.StoreInfoResponse left, ClientCore.SteamOps.Responses.StoreInfoResponse right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000123 Flags: 0x896
    bool& op_Equality(ClientCore.SteamOps.Responses.StoreInfoResponse left, ClientCore.SteamOps.Responses.StoreInfoResponse right);
    // RVA: 0xe780f0 VA: 0x180e780f0 Token: 0x6000124 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe77f10 VA: 0x180e77f10 Token: 0x6000125 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe77fa0 VA: 0x180e77fa0 Token: 0x6000126 Flags: 0x1c6
    bool& Equals(ClientCore.SteamOps.Responses.StoreInfoResponse other);
    // RVA: 0xe783a0 VA: 0x180e783a0 Token: 0x6000127 Flags: 0x1c6
    ClientCore.SteamOps.Responses.StoreInfoResponse <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x6000128 Flags: 0x1884
    void& .ctor(ClientCore.SteamOps.Responses.StoreInfoResponse original);
    // RVA: 0x90a0a0 VA: 0x18090a0a0 Token: 0x6000129 Flags: 0x86
    void& Deconstruct(ClientCore.SteamOps.Responses.StoreUserInfo User, string[] TransactionTiers);
}

// TypeDefIndex: 30519 Token: 0x2000042
class ClientCore.SteamOps.Responses.StoreUserInfo : object {
    string <State>k__BackingField; // 0x10
    string <Country>k__BackingField; // 0x18
    string <Currency>k__BackingField; // 0x20
    string <Status>k__BackingField; // 0x28
    // RVA: 0xe78b50 VA: 0x180e78b50 Token: 0x600012a Flags: 0x1886
    void& .ctor(string State, string Country, string Currency, string Status);
    // RVA: 0xe78c30 VA: 0x180e78c30 Token: 0x600012b Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600012c Flags: 0x886
    string get_State();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x600012d Flags: 0x886
    void& set_State(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600012e Flags: 0x886
    string get_Country();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x600012f Flags: 0x886
    void& set_Country(string value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000130 Flags: 0x886
    string get_Currency();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000131 Flags: 0x886
    void& set_Currency(string value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000132 Flags: 0x886
    string get_Status();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000133 Flags: 0x886
    void& set_Status(string value);
    // RVA: 0xe789c0 VA: 0x180e789c0 Token: 0x6000134 Flags: 0xc6
    string ToString();
    // RVA: 0xe788c0 VA: 0x180e788c0 Token: 0x6000135 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x6000136 Flags: 0x896
    bool& op_Inequality(ClientCore.SteamOps.Responses.StoreUserInfo left, ClientCore.SteamOps.Responses.StoreUserInfo right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000137 Flags: 0x896
    bool& op_Equality(ClientCore.SteamOps.Responses.StoreUserInfo left, ClientCore.SteamOps.Responses.StoreUserInfo right);
    // RVA: 0xe78720 VA: 0x180e78720 Token: 0x6000138 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe784e0 VA: 0x180e784e0 Token: 0x6000139 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe78570 VA: 0x180e78570 Token: 0x600013a Flags: 0x1c6
    bool& Equals(ClientCore.SteamOps.Responses.StoreUserInfo other);
    // RVA: 0xe78ab0 VA: 0x180e78ab0 Token: 0x600013b Flags: 0x1c6
    ClientCore.SteamOps.Responses.StoreUserInfo <Clone>$();
    // RVA: 0xe78bc0 VA: 0x180e78bc0 Token: 0x600013c Flags: 0x1884
    void& .ctor(ClientCore.SteamOps.Responses.StoreUserInfo original);
    // RVA: 0xe78470 VA: 0x180e78470 Token: 0x600013d Flags: 0x86
    void& Deconstruct(string State, string Country, string Currency, string Status);
}

// TypeDefIndex: 30520 Token: 0x2000043
class ClientCore.SteamOps.Requests.CreateOrderRequest : object {
    string <Uid>k__BackingField; // 0x10
    string <TransactionTier>k__BackingField; // 0x18
    string <VirtualItemId>k__BackingField; // 0x20
    string <Language>k__BackingField; // 0x28
    string <Currency>k__BackingField; // 0x30
    // RVA: 0xe54950 VA: 0x180e54950 Token: 0x600013e Flags: 0x1886
    void& .ctor(string Uid, string TransactionTier, string VirtualItemId, string Language, string Currency);
    // RVA: 0xe549e0 VA: 0x180e549e0 Token: 0x600013f Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000140 Flags: 0x886
    string get_Uid();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000141 Flags: 0x886
    void& set_Uid(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000142 Flags: 0x886
    string get_TransactionTier();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000143 Flags: 0x886
    void& set_TransactionTier(string value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000144 Flags: 0x886
    string get_VirtualItemId();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000145 Flags: 0x886
    void& set_VirtualItemId(string value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000146 Flags: 0x886
    string get_Language();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000147 Flags: 0x886
    void& set_Language(string value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000148 Flags: 0x886
    string get_Currency();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000149 Flags: 0x886
    void& set_Currency(string value);
    // RVA: 0xe54720 VA: 0x180e54720 Token: 0x600014a Flags: 0xc6
    string ToString();
    // RVA: 0xe545f0 VA: 0x180e545f0 Token: 0x600014b Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x600014c Flags: 0x896
    bool& op_Inequality(ClientCore.SteamOps.Requests.CreateOrderRequest left, ClientCore.SteamOps.Requests.CreateOrderRequest right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x600014d Flags: 0x896
    bool& op_Equality(ClientCore.SteamOps.Requests.CreateOrderRequest left, ClientCore.SteamOps.Requests.CreateOrderRequest right);
    // RVA: 0xe54410 VA: 0x180e54410 Token: 0x600014e Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe54190 VA: 0x180e54190 Token: 0x600014f Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe54220 VA: 0x180e54220 Token: 0x6000150 Flags: 0x1c6
    bool& Equals(ClientCore.SteamOps.Requests.CreateOrderRequest other);
    // RVA: 0xe54810 VA: 0x180e54810 Token: 0x6000151 Flags: 0x1c6
    ClientCore.SteamOps.Requests.CreateOrderRequest <Clone>$();
    // RVA: 0xe548c0 VA: 0x180e548c0 Token: 0x6000152 Flags: 0x1884
    void& .ctor(ClientCore.SteamOps.Requests.CreateOrderRequest original);
    // RVA: 0xe54110 VA: 0x180e54110 Token: 0x6000153 Flags: 0x86
    void& Deconstruct(string Uid, string TransactionTier, string VirtualItemId, string Language, string Currency);
}

// TypeDefIndex: 30521 Token: 0x2000044
class ClientCore.ReplicationDebug.DebugBattleReplicationModel : object {
    bool& <IsDataDebugEnabled>k__BackingField; // 0x10
    ClientCore.ReplicationDebug.ReplicationSequencesModel <DataSequences>k__BackingField; // 0x18
    bool& <IsPacketsDebugEnabled>k__BackingField; // 0x20
    ClientCore.ReplicationDebug.ReplicationSequencesModel <PacketsSequences>k__BackingField; // 0x28
    // RVA: 0xe54a30 VA: 0x180e54a30 Token: 0x6000154 Flags: 0x1886
    void& .ctor(bool& isDataDebugEnabled, bool& isPacketsDebugEnabled);
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x6000155 Flags: 0x886
    bool& get_IsDataDebugEnabled();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x6000156 Flags: 0x886
    void& set_IsDataDebugEnabled(bool& value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000157 Flags: 0x886
    ClientCore.ReplicationDebug.ReplicationSequencesModel get_DataSequences();
    // RVA: 0x858ed0 VA: 0x180858ed0 Token: 0x6000158 Flags: 0x886
    bool& get_IsPacketsDebugEnabled();
    // RVA: 0x858ee0 VA: 0x180858ee0 Token: 0x6000159 Flags: 0x886
    void& set_IsPacketsDebugEnabled(bool& value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600015a Flags: 0x886
    ClientCore.ReplicationDebug.ReplicationSequencesModel get_PacketsSequences();
}

// TypeDefIndex: 30522 Token: 0x2000046
class .<>c__DisplayClass3_0 : object {
    ClientCore.DataModel.IDataModel dataModel; // 0x10
    Framework.Core.BinaryStream.IBinaryReadStream stream; // 0x18
    long& tickIndex; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000160 Flags: 0x1886
    void& .ctor();
    // RVA: 0xe7b160 VA: 0x180e7b160 Token: 0x6000161 Flags: 0x83
    void& <DebugFrom>g__ReadAction|0();
}

// TypeDefIndex: 30523 Token: 0x2000047
class .<>c__DisplayClass5_0 : object {
    ClientCore.DataModel.IDataModel dataModel; // 0x10
    Framework.Core.BinaryStream.IBinaryReadStream stream; // 0x18
    bool& hasUpdate; // 0x20
    long& fromTickIndex; // 0x28
    long& toTickIndex; // 0x30
    bool& forceRevert; // 0x38
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000162 Flags: 0x1886
    void& .ctor();
    // RVA: 0xe7b1c0 VA: 0x180e7b1c0 Token: 0x6000163 Flags: 0x83
    void& <DebugUpdate>g__ReadAction|0();
}

// TypeDefIndex: 30524 Token: 0x2000045
class ClientCore.ReplicationDebug.DebugReplicationExtensions : object {
    string _readTypeWhole; // 0x0
    string _readTypeDiff; // 0x0
    // RVA: 0xe54fa0 VA: 0x180e54fa0 Token: 0x600015b Flags: 0x96
    void& From(ClientCore.DataModel.IDataModel dataModel, Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel);
    // RVA: 0xe54af0 VA: 0x180e54af0 Token: 0x600015c Flags: 0x91
    void& DebugFrom(ClientCore.DataModel.IDataModel dataModel, Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel);
    // RVA: 0xe55110 VA: 0x180e55110 Token: 0x600015d Flags: 0x96
    void& Update(ClientCore.DataModel.IDataModel dataModel, Framework.Core.BinaryStream.IBinaryReadStream stream, bool& hasUpdate, long& fromTickIndex, long& toTickIndex, bool& forceRevert, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel);
    // RVA: 0xe54e60 VA: 0x180e54e60 Token: 0x600015e Flags: 0x91
    void& DebugUpdate(ClientCore.DataModel.IDataModel dataModel, Framework.Core.BinaryStream.IBinaryReadStream stream, bool& hasUpdate, long& fromTickIndex, long& toTickIndex, bool& forceRevert, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel);
    // RVA: 0xe54c10 VA: 0x180e54c10 Token: 0x600015f Flags: 0x91
    void& DebugRead(string readType, System.Action readAction, ClientCore.DataModel.IDataModel dataModel, Framework.Core.BinaryStream.IBinaryReadStream stream, ClientCore.ReplicationDebug.ReplicationSequencesModel replicationSequencesModel);
}

// TypeDefIndex: 30525 Token: 0x2000048
class ClientCore.ReplicationDebug.Percentile : object {
    // RVA: 0x0 VA: 0x0 Token: 0x6000164 Flags: 0x96
    t0x1e[] Calculate(System.Collections.Generic.IEnumerable`1<...> sequence, float[] percentiles);
}

// TypeDefIndex: 30526 Token: 0x2000049
class ClientCore.ReplicationDebug.ReplicationSequencesModel : object {
    System.Collections.Generic.Dictionary`2<...> _sequences; // 0x10
    // RVA: 0xe76bc0 VA: 0x180e76bc0 Token: 0x6000165 Flags: 0x86
    void& Add(string tag, int& value);
    // RVA: 0xe76eb0 VA: 0x180e76eb0 Token: 0x6000166 Flags: 0x886
    int& get_TagsCount();
    // RVA: 0xe76f00 VA: 0x180e76f00 Token: 0x6000167 Flags: 0x886
    System.Collections.Generic.IEnumerable`1<...> get_Tags();
    // RVA: 0xe76dc0 VA: 0x180e76dc0 Token: 0x6000168 Flags: 0x86
    int& GetTagSequenceLength(string tag);
    // RVA: 0xe76d60 VA: 0x180e76d60 Token: 0x6000169 Flags: 0x86
    System.Collections.Generic.IEnumerable`1<...> GetSequence(string tag);
    // RVA: 0xe76d10 VA: 0x180e76d10 Token: 0x600016a Flags: 0x86
    void& Clear();
    // RVA: 0xe76e30 VA: 0x180e76e30 Token: 0x600016b Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30527 Token: 0x200004a
class ClientCore.Replication.ReplicatedEntitiesEventsData.EnteredEntityEventsData : System.ValueType {
    int& EntityId; // 0x10
    bool& IsTemporaryCached; // 0x14
}

// TypeDefIndex: 30528 Token: 0x200004b
class ClientCore.Replication.ReplicatedEntitiesEventsData.LeftEntityEventData : System.ValueType {
    int& EntityId; // 0x10
}

// TypeDefIndex: 30529 Token: 0x200004c
class ClientCore.Replication.ReplicatedEntitiesEventsData.IReplicatedEntitiesEventsData {
    // RVA: 0x0 VA: 0x0 Token: 0x600016c Flags: 0xdc6
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> get_Entered();
    // RVA: 0x0 VA: 0x0 Token: 0x600016d Flags: 0xdc6
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> get_Left();
}

// TypeDefIndex: 30530 Token: 0x200004d
class ClientCore.Replication.ReplicatedEntitiesEventsData.ReplicatedEntitiesEventsData : object {
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> <Entered>k__BackingField; // 0x10
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> <Left>k__BackingField; // 0x18
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600016e Flags: 0x9e6
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> get_Entered();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600016f Flags: 0x9e6
    Models.Utils.Collections.EventsSet.IEventsSet`1<...> get_Left();
    // RVA: 0xe76af0 VA: 0x180e76af0 Token: 0x6000170 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30531 Token: 0x200004e
class ClientCore.Replication.ReadPlayerSerializer.IReadPlayerSerializer {
    // RVA: 0x0 VA: 0x0 Token: 0x6000171 Flags: 0x5c6
    void& ReadWhole(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000172 Flags: 0x5c6
    void& ReadDiff(Framework.Core.BinaryStream.IBinaryReadStream stream, long& fromTickIndex, long& toTickIndex);
}

// TypeDefIndex: 30532 Token: 0x200004f
class ClientCore.Replication.ReadPlayerSerializer.ReadPlayerSerializer : object {
    ClientCore.DataModels.IDataModels _dataModels; // 0x10
    ClientCore.ReplicationDebug.DebugBattleReplicationModel _debugBattleReplicationModel; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x6000173 Flags: 0x1886
    void& .ctor(ClientCore.DataModels.IDataModels dataModels, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel);
    // RVA: 0xe76a70 VA: 0x180e76a70 Token: 0x6000174 Flags: 0x1e6
    void& ReadWhole(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0xe76930 VA: 0x180e76930 Token: 0x6000175 Flags: 0x1e6
    void& ReadDiff(Framework.Core.BinaryStream.IBinaryReadStream stream, long& fromTickIndex, long& toTickIndex);
}

// TypeDefIndex: 30533 Token: 0x2000050
class ClientCore.Replication.ReadCharacterSerializer.IReadCharacterSerializer {
    // RVA: 0x0 VA: 0x0 Token: 0x6000176 Flags: 0x5c6
    void& ReadWhole(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000177 Flags: 0x5c6
    void& ReadDiff(Framework.Core.BinaryStream.IBinaryReadStream stream, long& fromTickIndex, long& toTickIndex);
}

// TypeDefIndex: 30534 Token: 0x2000051
class ClientCore.Replication.ReadCharacterSerializer.ReadCharacterSerializer : object {
    ClientCore.DataModel.IDataModel _dataModel; // 0x10
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _readFromSerializer; // 0x18
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _readUpdateSerializer; // 0x20
    ClientCore.DataUpdates.IDataUpdates _dataUpdates; // 0x28
    ClientCore.ReplicationDebug.DebugBattleReplicationModel _debugBattleReplicationModel; // 0x30
    // RVA: 0xe76630 VA: 0x180e76630 Token: 0x6000178 Flags: 0x1886
    void& .ctor(ClientCore.DataModel.IDataModel dataModel, ClientCore.DataUpdates.IDataUpdates dataUpdates, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel);
    // RVA: 0xe764f0 VA: 0x180e764f0 Token: 0x6000179 Flags: 0x1e6
    void& ReadWhole(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0xe763c0 VA: 0x180e763c0 Token: 0x600017a Flags: 0x1e6
    void& ReadDiff(Framework.Core.BinaryStream.IBinaryReadStream stream, long& fromTickIndex, long& toTickIndex);
    // RVA: 0xe76550 VA: 0x180e76550 Token: 0x600017b Flags: 0x81
    void& SaveUpdate(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer serializer);
}

// TypeDefIndex: 30535 Token: 0x2000052
class ClientCore.Replication.ReadBattleEntitiesSerializer.IReadBattleEntitiesSerializer {
    // RVA: 0x0 VA: 0x0 Token: 0x600017c Flags: 0x5c6
    void& ReadWhole(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x600017d Flags: 0x5c6
    void& ReadDiff(Framework.Core.BinaryStream.IBinaryReadStream stream, long& fromTickIndex, long& toTickIndex);
}

// TypeDefIndex: 30536 Token: 0x2000053
class ClientCore.Replication.ReadBattleEntitiesSerializer.ReadBattleEntitiesSerializer : object {
    ClientCore.Models.BattleEntityDataModels.IBattleEntityDataModels _battleEntityDataModels; // 0x10
    ClientCore.DataUpdatesModel.IDataUpdatesModel _dataUpdatesModel; // 0x18
    ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel _updatedEntitiesModel; // 0x20
    ClientCore.Replication.ReplicatedEntitiesEventsData.IReplicatedEntitiesEventsData _replicatedEntitiesEventsData; // 0x28
    System.Collections.Generic.Dictionary`2<...> _cachedData; // 0x30
    ClientCore.Replication.LocationDescriptionEntitiesDataModel.ILocationDescriptionEntitiesDataModel _locationDescriptionEntitiesDataModel; // 0x38
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _readFromSerializer; // 0x40
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _readUpdateSerializer; // 0x48
    Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer _writeSerializer; // 0x50
    Framework.Core.BinaryStream.IPooledBinaryWriteStream _writeStream; // 0x58
    ClientCore.ReplicationDebug.DebugBattleReplicationModel _debugBattleReplicationModel; // 0x60
    Models.Replication.BattleEntityReadDescription.BattleEntityReadDescriptions _battleEntityReadDescriptions; // 0x68
    Models.Replication.ReplicationIndexes.ReplicationIndexesMaps _replicationIndexesMaps; // 0x70
    System.Collections.Generic.Dictionary`2<...> _entityReplicationDescriptions; // 0x78
    // RVA: 0xe76230 VA: 0x180e76230 Token: 0x600017e Flags: 0x1886
    void& .ctor(ClientCore.Models.BattleEntityDataModels.IBattleEntityDataModels battleEntityDataModels, ClientCore.DataUpdatesModel.IDataUpdatesModel dataUpdatesModel, ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel updatedEntitiesModel, Models.Replication.BattleEntityReadDescription.BattleEntityReadDescriptions battleEntityReadDescriptions, ClientCore.Replication.ReplicatedEntitiesEventsData.IReplicatedEntitiesEventsData replicatedEntitiesEventsData, System.Collections.Generic.Dictionary`2<...> cachedData, ClientCore.Replication.LocationDescriptionEntitiesDataModel.LocationDescriptionEntitiesDataModel locationDescriptionEntitiesDataModel, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer readFromSerializer, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer readUpdateSerializer, Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer writeSerializer, Framework.Core.BinaryStream.IPooledBinaryWriteStream writeStream, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel, Models.Replication.ReplicationIndexes.ReplicationIndexesMaps replicationIndexesMaps);
    // RVA: 0xe752b0 VA: 0x180e752b0 Token: 0x600017f Flags: 0x1e6
    void& ReadWhole(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0xe745a0 VA: 0x180e745a0 Token: 0x6000180 Flags: 0x1e6
    void& ReadDiff(Framework.Core.BinaryStream.IBinaryReadStream stream, long& fromTickIndex, long& toTickIndex);
    // RVA: 0xe75ed0 VA: 0x180e75ed0 Token: 0x6000181 Flags: 0x81
    bool& TryGetDataModel(int& entityId, Models.Replication.BattleEntityReadDescription.BattleEntityReadDescription battleEntityReadDescription, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0xe75da0 VA: 0x180e75da0 Token: 0x6000182 Flags: 0x81
    void& SaveUpdate(int& id, ClientCore.DataModel.IDataModel dataModel, Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer serializer);
    // RVA: 0xe75d00 VA: 0x180e75d00 Token: 0x6000183 Flags: 0x81
    void& RemoveEntityReplicationIndex(int& entityId);
}

// TypeDefIndex: 30537 Token: 0x2000054
class ClientCore.Replication.LocationDescriptionEntitiesDataModel.ILocationDescriptionEntitiesDataModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000184 Flags: 0x5c6
    bool& TryGet(int& entityId, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0x0 VA: 0x0 Token: 0x6000185 Flags: 0xdc6
    System.Collections.Generic.IReadOnlyDictionary`2<...> get_DataModels();
}

// TypeDefIndex: 30538 Token: 0x2000055
class ClientCore.Replication.LocationDescriptionEntitiesDataModel.LocationDescriptionEntitiesDataModel : object {
    System.Collections.Generic.Dictionary`2<...> _entities; // 0x10
    // RVA: 0xe57020 VA: 0x180e57020 Token: 0x6000186 Flags: 0x1886
    void& .ctor(Models.References.Location.LocationDescription locationDescription, Models.References.BattleModeDescription battleModeDescription, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer fromSerializer, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer updateSerializer, Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer writeSerializer, Framework.Core.BinaryStream.IPooledBinaryWriteStream writeStream);
    // RVA: 0xe56fb0 VA: 0x180e56fb0 Token: 0x6000187 Flags: 0x1e6
    bool& TryGet(int& entityId, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000188 Flags: 0x9e6
    System.Collections.Generic.IReadOnlyDictionary`2<...> get_DataModels();
}

// TypeDefIndex: 30539 Token: 0x2000056
class ClientCore.Replication.CachedDataUpdater.CachedDataUpdater : object {
    ClientCore.Replication.ReplicatedEntitiesEventsData.IReplicatedEntitiesEventsData _replicatedEntitiesEventsData; // 0x10
    System.Collections.Generic.Dictionary`2<...> _cachedData; // 0x18
    Models.Replication.EntitiesParams.EntitiesParamsModel _entitiesParamsModel; // 0x20
    Models.Utils.TimeCache.ITimeCache`1<...> _temporaryEntitiesTimeCache; // 0x28
    System.Collections.Generic.HashSet`1<...> _temporaryCachedEntities; // 0x30
    // RVA: 0xe51130 VA: 0x180e51130 Token: 0x6000189 Flags: 0x1886
    void& .ctor(ClientCore.Replication.ReplicatedEntitiesEventsData.IReplicatedEntitiesEventsData replicatedEntitiesEventsData, System.Collections.Generic.Dictionary`2<...> cachedData, long& cacheTime, Models.Replication.EntitiesParams.EntitiesParamsModel entitiesParamsModel);
    // RVA: 0xe50db0 VA: 0x180e50db0 Token: 0x600018a Flags: 0x1e6
    void& Update(long& now);
    // RVA: 0xe50a90 VA: 0x180e50a90 Token: 0x600018b Flags: 0x81
    void& ProcessEnteredEvents(Models.Utils.Collections.EventsSet.IEventsSet`1<...> entered);
    // RVA: 0xe50c10 VA: 0x180e50c10 Token: 0x600018c Flags: 0x81
    void& ProcessLeftEvents(long& now, Models.Utils.Collections.EventsSet.IEventsSet`1<...> left);
}

// TypeDefIndex: 30540 Token: 0x2000057
class ClientCore.Replication.CachedDataUpdater.ICachedDataUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x600018d Flags: 0x5c6
    void& Update(long& now);
}

// TypeDefIndex: 30541 Token: 0x2000058
class ClientCore.References.VehiclesCollisionPointsDescription : object {
    float& LowVelocityBottomLimit; // 0x0
    float& HighVelocityBottomLimit; // 0x0
    float& ScratchVelocityBottomLimit; // 0x0
}

// TypeDefIndex: 30542 Token: 0x2000059
class ClientCore.ReadyForUpdates.ReadyForUpdatesModel : object {
    bool& <NeedSend>k__BackingField; // 0x10
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x600018e Flags: 0x886
    bool& get_NeedSend();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x600018f Flags: 0x886
    void& set_NeedSend(bool& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000190 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30543 Token: 0x200005a
class ClientCore.ReadyForUpdates.SendReadyForUpdatesUpdater : object {
    System.Action`1<...> _send; // 0x10
    ClientCore.ReadyForUpdates.ReadyForUpdatesModel _readyForUpdatesModel; // 0x18
    Models.Messages.ReadyForUpdatesMessage _message; // 0x20
    // RVA: 0xe776f0 VA: 0x180e776f0 Token: 0x6000191 Flags: 0x1886
    void& .ctor(System.Action`1<...> send, ClientCore.ReadyForUpdates.ReadyForUpdatesModel readyForUpdatesModel);
    // RVA: 0xe776a0 VA: 0x180e776a0 Token: 0x6000192 Flags: 0x86
    void& Update();
}

// TypeDefIndex: 30544 Token: 0x200005b
class ClientCore.ReadClientNotificationSerializer.IReadClientNotificationSerializer {
    // RVA: 0x0 VA: 0x0 Token: 0x6000193 Flags: 0x5c6
    bool& TryRead(Framework.Core.BinaryStream.IBinaryReadStream stream, System.Collections.Generic.ICollection`1<...> notifications);
}

// TypeDefIndex: 30545 Token: 0x200005c
class ClientCore.ReadClientNotificationSerializer.ReadClientNotificationSerializer : object {
    Models.ClientNotification.ClientNotificationsSerializer.IClientNotificationSerializers _clientNotificationSerializers; // 0x10
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x6000194 Flags: 0x1886
    void& .ctor(Models.ClientNotification.ClientNotificationsSerializer.IClientNotificationSerializers clientNotificationSerializers);
    // RVA: 0xe76730 VA: 0x180e76730 Token: 0x6000195 Flags: 0x1e6
    bool& TryRead(Framework.Core.BinaryStream.IBinaryReadStream stream, System.Collections.Generic.ICollection`1<...> notifications);
}

// TypeDefIndex: 30546 Token: 0x200005d
class ClientCore.Prediction.PredictionSimulationModel : object {
    ClientCore.DataTickModel.IDataTickModel _dataTickModel; // 0x10
    ClientCore.Prediction.PredictionSimulation.IPredictionSimulation _simulation; // 0x18
    long& _lastDataTickIndex; // 0x20
    System.Collections.Generic.Dictionary`2<...> _dataTickIndexes; // 0x28
    System.Collections.Generic.Dictionary`2<...> _entityToDataModel; // 0x30
    // RVA: 0xe73160 VA: 0x180e73160 Token: 0x6000196 Flags: 0x1886
    void& .ctor(Models.References.BattleModeDescription battleMode, ClientCore.DataTickModel.IDataTickModel dataTickModel, ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel predictedInputsModel, ClientCore.Time.TimeModel time, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.HitBoxes.HitBoxesModel hitBoxesModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, Models.Models.Content.ContentCacheModel contentCacheModel, int& snapshotsHistorySize, Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel, Models.References.Location.LocationDescription locationDescription, Models.Models.PredictionExtraTime.PredictionExtraTimeModel predictionExtraTimeModel, Models.Models.PhysicsDebug.Models.PhysicsDebugEnabled.PhysicsDebugEnabledModel physicsDebugEnabledModel, Models.Models.PhysicsDebug.Models.PhysicsDebugModel.IPhysicsDebugModel physicsDebugModel, Models.Models.CrouchStandUp.CrouchStandUpModel crouchStandUpModel, Models.Models.CrouchSitDown.CrouchSitDownModel crouchSitDownModel, Models.Models.SettlementHelperModel.ISettlementHelperModel settlementHelperModel, Models.Models.Settlement.SettlementModel settlementModel, Models.Models.IPartyMemberAccessModel.IPartyMemberAccessModel partyMemberAccessModel, Models.Models.SettlementBonus.SettlementBonusModel settlementBonusModel, ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel, ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel, Models.Models.CharacterSlotsModel.ICharacterSlotsModel characterSlotsModel, Models.Models.ClanBattleCharacterTeamModel.IClanBattleCharacterTeamModel clanBattleCharacterTeamModel, Models.Models.LocationEventDataModel.IRobberLocationEventModels robberLocationEventModels, Models.Models.WorldWaterZonesModel.IWorldWaterZonesModel worldWaterZonesModel, ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel predictionWorldEntitiesModel, Models.Physics.BroadPhase.BroadPhaseCallbacks.IBroadPhaseCallback physicsBroadPhaseCallback, Models.Physics.NarrowPhase.NarrowPhaseCallbacks.INarrowPhaseCallback physicsNarrowPhaseCallback, Models.Models.ProlongedInteractionHandler.CommonProlongedInteractionHandlersModel commonProlongedInteractionHandlers);
    // RVA: 0xe728e0 VA: 0x180e728e0 Token: 0x6000197 Flags: 0x86
    bool& IsPartOfReconciliation(int& entityId);
    // RVA: 0xe72a30 VA: 0x180e72a30 Token: 0x6000198 Flags: 0x86
    bool& IsPredictionEntity(int& entityId);
    // RVA: 0xe72970 VA: 0x180e72970 Token: 0x6000199 Flags: 0x86
    bool& IsPartialPredictionEntity(int& entityId);
    // RVA: 0xe729d0 VA: 0x180e729d0 Token: 0x600019a Flags: 0x86
    bool& IsPhysicsPredictionEntity(int& entityId);
    // RVA: 0xe72160 VA: 0x180e72160 Token: 0x600019b Flags: 0x86
    void& AddBattleCharacterAsPlayer(ClientCore.DataModel.IDataModel dataModel, Models.Models.BattleCharacter.BattleCharacterModel serverModel);
    // RVA: 0xe72220 VA: 0x180e72220 Token: 0x600019c Flags: 0x86
    void& AddBattleCharacterWithPhysicsPrediction(Models.Models.BattleCharacter.BattleCharacterModel serverModel);
    // RVA: 0xe72340 VA: 0x180e72340 Token: 0x600019d Flags: 0x86
    void& AddCar(ClientCore.DataModel.IDataModel dataModel, Models.Models.Car.CarModel serverModel);
    // RVA: 0xe72280 VA: 0x180e72280 Token: 0x600019e Flags: 0x86
    void& AddCarWithPartialPrediction(ClientCore.DataModel.IDataModel dataModel, Models.Models.Car.CarModel serverModel);
    // RVA: 0xe724c0 VA: 0x180e724c0 Token: 0x600019f Flags: 0x86
    void& AddHelicopter(ClientCore.DataModel.IDataModel dataModel, Models.Models.Helicopter.HelicopterModel serverModel);
    // RVA: 0xe72400 VA: 0x180e72400 Token: 0x60001a0 Flags: 0x86
    void& AddHelicopterWithPartialPrediction(ClientCore.DataModel.IDataModel dataModel, Models.Models.Helicopter.HelicopterModel serverModel);
    // RVA: 0xe73040 VA: 0x180e73040 Token: 0x60001a1 Flags: 0x86
    void& Remove(int& entityId);
    // RVA: 0xe73100 VA: 0x180e73100 Token: 0x60001a2 Flags: 0x86
    void& Simulate(long& tickIndex);
    // RVA: 0xe72680 VA: 0x180e72680 Token: 0x60001a3 Flags: 0x86
    bool& IsDataForReconciliationUpdated();
    // RVA: 0xe72580 VA: 0x180e72580 Token: 0x60001a4 Flags: 0x86
    bool& IsDataForReconciliationUpdatedForEntity(int& entityId);
    // RVA: 0xe72850 VA: 0x180e72850 Token: 0x60001a5 Flags: 0x86
    bool& IsNeedReconciliation();
    // RVA: 0xe72a90 VA: 0x180e72a90 Token: 0x60001a6 Flags: 0x86
    void& PrepareForReconciliation();
    // RVA: 0xe72e90 VA: 0x180e72e90 Token: 0x60001a7 Flags: 0x81
    void& PreparePredictionForReconciliation();
    // RVA: 0xe72d70 VA: 0x180e72d70 Token: 0x60001a8 Flags: 0x81
    void& PreparePredictionDataForReconciliation(ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0xe72af0 VA: 0x180e72af0 Token: 0x60001a9 Flags: 0x81
    void& PreparePartialPredictionForReconciliation();
}

// TypeDefIndex: 30547 Token: 0x200005e
class ClientCore.Prediction.PredictionSimulationTimeline : object {
    // RVA: 0x0 VA: 0x0 Token: 0x60001aa Flags: 0x96
    void& GetLatestStateForTickIndex(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& tickIndex, Interpolation`1<...> interpolation, T6328 result);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ab Flags: 0x96
    void& UpdateState(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& tickIndex, long& subTickIndex, long& stateTs, T6329 data);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ac Flags: 0x96
    void& GetStateForTs(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& ts, Interpolation`1<...> interpolation, T6330 result);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ad Flags: 0x96
    bool& HasDataForTs(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& ts);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ae Flags: 0x91
    void& AssertEmptyTimeline(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots);
    // RVA: 0x0 VA: 0x0 Token: 0x60001af Flags: 0x91
    void& AssertLatestStateContainsDataForTickIndex(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x60001b0 Flags: 0x91
    void& AssertTsOutOfRange(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& ts);
    // RVA: 0x0 VA: 0x0 Token: 0x60001b1 Flags: 0x91
    void& AssertExtrapolationRange(Models.Timeline.Data.Internal.TimelineSnapshotsData`1<...> snapshots, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x60001b2 Flags: 0x91
    void& AssertNewExtrapolation(Models.Timeline.Data.Internal.TimelineExtrapolationsData`1<...> extrapolations, long& tickIndex, long& subTickIndex, long& stateTs);
}

// TypeDefIndex: 30548 Token: 0x200005f
class ClientCore.Prediction.SimulatePreviousTicksUpdater.ISimulatePreviousTicksUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60001b3 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30549 Token: 0x2000060
class ClientCore.Prediction.SimulatePreviousTicksUpdater.SimulatePreviousTicksUpdater : object {
    ClientCore.DataTickModel.IDataTickModel _dataTickModel; // 0x10
    ClientCore.Prediction.PredictionSimulationModel _simulationModel; // 0x18
    ClientCore.Time.TimeModel _time; // 0x20
    Models.Models.LastSimulatedTickModel.LastSimulatedTickModel _lastSimulatedTickModel; // 0x28
    // RVA: 0x948e10 VA: 0x180948e10 Token: 0x60001b4 Flags: 0x1886
    void& .ctor(ClientCore.DataTickModel.IDataTickModel dataTickModel, ClientCore.Prediction.PredictionSimulationModel simulationModel, ClientCore.Time.TimeModel time, Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel);
    // RVA: 0xe77830 VA: 0x180e77830 Token: 0x60001b5 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30550 Token: 0x2000061
class ClientCore.Prediction.SimulateNewTickUpdater.ISimulateNewTickUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60001b6 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30551 Token: 0x2000062
class ClientCore.Prediction.SimulateNewTickUpdater.SimulateNewTickUpdater : object {
    ClientCore.Prediction.PredictionSimulationModel _simulationModel; // 0x10
    ClientCore.Time.TimeModel _time; // 0x18
    Models.Models.LastSimulatedTickModel.LastSimulatedTickModel _lastSimulatedTickModel; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x60001b7 Flags: 0x1886
    void& .ctor(ClientCore.Prediction.PredictionSimulationModel simulationModel, ClientCore.Time.TimeModel time, Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel);
    // RVA: 0xe77790 VA: 0x180e77790 Token: 0x60001b8 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30552 Token: 0x2000063
class ClientCore.Prediction.SendBattleInputUpdater.ISendBattleInputUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60001b9 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30553 Token: 0x2000064
class ClientCore.Prediction.SendBattleInputUpdater.SendBattleInputUpdater : object {
    int& _inputsPerMessage; // 0x0
    ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel _battleInputDataModel; // 0x10
    ClientCore.DataTickModel.IDataTickModel _dataTickModel; // 0x18
    ClientCore.AckSnapshots.AckSnapshotsModel _ackSnapshotsModel; // 0x20
    ClientCore.Time.TimeModel _time; // 0x28
    System.Action`1<...> _unreliableSend; // 0x30
    long& _lastTickIndex; // 0x38
    long& _lastSentInputIndex; // 0x40
    ClientCore.Prediction.BattleInputCache.IBattleInputCache _inputsCache; // 0x48
    Models.Messages.BattleInputMessage _battleInputMessage; // 0x50
    // RVA: 0xe77580 VA: 0x180e77580 Token: 0x60001ba Flags: 0x1886
    void& .ctor(ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel battleInputDataModel, ClientCore.DataTickModel.IDataTickModel dataTickModel, ClientCore.AckSnapshots.AckSnapshotsModel ackSnapshotsModel, ClientCore.Time.TimeModel time, System.Action`1<...> unreliableSend);
    // RVA: 0xe77300 VA: 0x180e77300 Token: 0x60001bb Flags: 0x1e6
    void& Update();
    // RVA: 0xe77090 VA: 0x180e77090 Token: 0x60001bc Flags: 0x81
    void& SendInput();
}

// TypeDefIndex: 30554 Token: 0x2000065
class ClientCore.Prediction.PredictionSimulation.IPredictionSimulation {
    // RVA: 0x0 VA: 0x0 Token: 0x60001bd Flags: 0x5c6
    bool& IsAnyPredictionEntity(int& entityId);
    // RVA: 0x0 VA: 0x0 Token: 0x60001be Flags: 0x5c6
    bool& IsPredictionEntity(int& entityId);
    // RVA: 0x0 VA: 0x0 Token: 0x60001bf Flags: 0x5c6
    bool& IsPartialPredictionEntity(int& entityId);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c0 Flags: 0x5c6
    bool& IsPhysicsPredictionEntity(int& entityId);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c1 Flags: 0x5c6
    bool& ContainsReconciliationVehicles();
    // RVA: 0x0 VA: 0x0 Token: 0x60001c2 Flags: 0x5c6
    void& AddBattleCharacterAsPlayer(Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c3 Flags: 0x5c6
    void& AddBattleCharacterWithPhysicsPrediction(Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c4 Flags: 0x5c6
    void& AddCar(Models.Models.Car.CarModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c5 Flags: 0x5c6
    void& AddCarWithPartialPrediction(Models.Models.Car.CarModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c6 Flags: 0x5c6
    void& AddHelicopter(Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c7 Flags: 0x5c6
    void& AddHelicopterWithPartialPrediction(Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c8 Flags: 0x5c6
    void& Remove(int& entityId);
    // RVA: 0x0 VA: 0x0 Token: 0x60001c9 Flags: 0x5c6
    void& Simulate(long& tickIndex);
}

// TypeDefIndex: 30555 Token: 0x2000066
class ClientCore.Prediction.PredictionSimulation.PredictionSimulation : object {
    ClientCore.Prediction.PredictableWorld.IPredictableWorld _world; // 0x10
    ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel _predictedInputsModel; // 0x18
    ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel _predictionWorldEntitiesModel; // 0x20
    ClientCore.Time.TimeModel _time; // 0x28
    Models.Utils.Systems.SetTick _tick; // 0x30
    Models.Models.BattleCharacter.BattleCharacterModel _player; // 0x38
    // RVA: 0xe741f0 VA: 0x180e741f0 Token: 0x60001ca Flags: 0x1886
    void& .ctor(Models.References.BattleModeDescription battleMode, ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel predictedInputsModel, ClientCore.Time.TimeModel time, Models.Models.PhysicsScene.PhysicsSceneModel scene, Models.Models.HitBoxes.HitBoxesModel hitBoxesModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, Models.Models.Content.ContentCacheModel contentCacheModel, int& snapshotsHistorySize, Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel, Models.References.Location.LocationDescription locationDescription, Models.Models.PredictionExtraTime.PredictionExtraTimeModel predictionExtraTimeModel, Models.Models.PhysicsDebug.Models.PhysicsDebugEnabled.PhysicsDebugEnabledModel physicsDebugEnabledModel, Models.Models.PhysicsDebug.Models.PhysicsDebugModel.IPhysicsDebugModel physicsDebugModel, Models.Models.CrouchStandUp.CrouchStandUpModel crouchStandUpModel, Models.Models.CrouchSitDown.CrouchSitDownModel crouchSitDownModel, Models.Models.SettlementHelperModel.ISettlementHelperModel settlementHelperModel, Models.Models.Settlement.SettlementModel settlementModel, Models.Models.IPartyMemberAccessModel.IPartyMemberAccessModel partyMemberAccessModel, Models.Models.SettlementBonus.SettlementBonusModel settlementBonusModel, ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel, ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel, Models.Models.CharacterSlotsModel.ICharacterSlotsModel characterSlotsModel, Models.Models.ClanBattleCharacterTeamModel.IClanBattleCharacterTeamModel clanBattleCharacterTeamModel, Models.Models.LocationEventDataModel.IRobberLocationEventModels robberLocationEventModels, Models.Models.WorldWaterZonesModel.IWorldWaterZonesModel worldWaterZonesModel, ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel predictionWorldEntitiesModel, Models.Physics.BroadPhase.BroadPhaseCallbacks.IBroadPhaseCallback physicsBroadPhaseCallback, Models.Physics.NarrowPhase.NarrowPhaseCallbacks.INarrowPhaseCallback physicsNarrowPhaseCallback, Models.Models.ProlongedInteractionHandler.CommonProlongedInteractionHandlersModel commonProlongedInteractionHandlers);
    // RVA: 0xe73940 VA: 0x180e73940 Token: 0x60001cb Flags: 0x1e6
    bool& IsAnyPredictionEntity(int& entityId);
    // RVA: 0xe73ac0 VA: 0x180e73ac0 Token: 0x60001cc Flags: 0x1e6
    bool& IsPredictionEntity(int& entityId);
    // RVA: 0xe739c0 VA: 0x180e739c0 Token: 0x60001cd Flags: 0x1e6
    bool& IsPartialPredictionEntity(int& entityId);
    // RVA: 0xe73a40 VA: 0x180e73a40 Token: 0x60001ce Flags: 0x1e6
    bool& IsPhysicsPredictionEntity(int& entityId);
    // RVA: 0xe73810 VA: 0x180e73810 Token: 0x60001cf Flags: 0x1e6
    bool& ContainsReconciliationVehicles();
    // RVA: 0xe73440 VA: 0x180e73440 Token: 0x60001d0 Flags: 0x1e6
    void& AddBattleCharacterAsPlayer(Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0xe734f0 VA: 0x180e734f0 Token: 0x60001d1 Flags: 0x1e6
    void& AddBattleCharacterWithPhysicsPrediction(Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0xe73630 VA: 0x180e73630 Token: 0x60001d2 Flags: 0x1e6
    void& AddCar(Models.Models.Car.CarModel model);
    // RVA: 0xe73590 VA: 0x180e73590 Token: 0x60001d3 Flags: 0x1e6
    void& AddCarWithPartialPrediction(Models.Models.Car.CarModel model);
    // RVA: 0xe73770 VA: 0x180e73770 Token: 0x60001d4 Flags: 0x1e6
    void& AddHelicopter(Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0xe736d0 VA: 0x180e736d0 Token: 0x60001d5 Flags: 0x1e6
    void& AddHelicopterWithPartialPrediction(Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0xe73b40 VA: 0x180e73b40 Token: 0x60001d6 Flags: 0x1e6
    void& Remove(int& entityId);
    // RVA: 0xe74140 VA: 0x180e74140 Token: 0x60001d7 Flags: 0x1e6
    void& Simulate(long& tickIndex);
    // RVA: 0xe73e70 VA: 0x180e73e70 Token: 0x60001d8 Flags: 0x81
    void& SetTickInput(long& tickIndex);
}

// TypeDefIndex: 30556 Token: 0x2000067
class ClientCore.Prediction.PredictedInputsModelUpdater.IPredictedInputsModelUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60001d9 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30557 Token: 0x2000068
class ClientCore.Prediction.PredictedInputsModelUpdater.PredictedInputsModelUpdater : object {
    ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel _inputDataModel; // 0x10
    ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel _predictedInputsModel; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60001da Flags: 0x1886
    void& .ctor(ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel inputDataModel, ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel predictedInputsModel);
    // RVA: 0xe71c40 VA: 0x180e71c40 Token: 0x60001db Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30558 Token: 0x2000069
class ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60001dc Flags: 0x5c6
    void& AddInput(Models.Prediction.BattleInputData inputData);
    // RVA: 0x0 VA: 0x0 Token: 0x60001dd Flags: 0x5c6
    void& RemoveOldInputs(long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x60001de Flags: 0xdc6
    Enumerator<...>& get_Inputs();
}

// TypeDefIndex: 30559 Token: 0x200006a
class ClientCore.Prediction.PredictedInputsModel.PredictedInputsModel : object {
    ClientCore.Time.TimeModel _time; // 0x10
    System.Collections.Generic.Queue`1<...> _inputs; // 0x18
    // RVA: 0xe71fe0 VA: 0x180e71fe0 Token: 0x60001df Flags: 0x1886
    void& .ctor(ClientCore.Time.TimeModel time);
    // RVA: 0xe71e00 VA: 0x180e71e00 Token: 0x60001e0 Flags: 0x86
    void& AddInput(Models.Prediction.BattleInputData inputData);
    // RVA: 0xe71ef0 VA: 0x180e71ef0 Token: 0x60001e1 Flags: 0x1e6
    void& RemoveOldInputs(long& tickIndex);
    // RVA: 0xe72080 VA: 0x180e72080 Token: 0x60001e2 Flags: 0x9e6
    Enumerator<...>& get_Inputs();
    // RVA: 0xe71e00 VA: 0x180e71e00 Token: 0x60001e3 Flags: 0x1e1
    void& ClientCore.Prediction.PredictedInputsModel.IPredictedInputsModel.AddInput(Models.Prediction.BattleInputData inputData);
}

// TypeDefIndex: 30560 Token: 0x200006b
class ClientCore.Prediction.PredictableWorld.IPredictableWorld {
    // RVA: 0x0 VA: 0x0 Token: 0x60001e4 Flags: 0x5c6
    void& AddBattleCharacter(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001e5 Flags: 0x5c6
    void& RemoveBattleCharacter(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60001e6 Flags: 0x5c6
    void& AddBattleCharacterWithPhysicsPrediction(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001e7 Flags: 0x5c6
    void& RemoveBattleCharacterWithPhysicsPrediction(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60001e8 Flags: 0x5c6
    void& AddCar(int& id, Models.Models.Car.CarModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001e9 Flags: 0x5c6
    void& RemoveCar(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ea Flags: 0x5c6
    void& AddCarWithPartialPrediction(int& id, Models.Models.Car.CarModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001eb Flags: 0x5c6
    void& RemoveCarWithPartialPrediction(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ec Flags: 0x5c6
    void& AddHelicopter(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ed Flags: 0x5c6
    void& RemoveHelicopter(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ee Flags: 0x5c6
    void& AddHelicopterWithPartialPrediction(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60001ef Flags: 0x5c6
    void& RemoveHelicopterWithPartialPrediction(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60001f0 Flags: 0x5c6
    void& Initialize(Models.References.BattleModeDescription battleMode, int& tickPeriod, Models.Models.PhysicsScene.PhysicsSceneModel scene, Models.Models.HitBoxes.HitBoxesModel hitBoxesModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, Models.Models.Content.ContentCacheModel contentCacheModel, int& snapshotsHistorySize, Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel, Models.References.Location.LocationDescription locationDescription, Models.Models.PredictionExtraTime.PredictionExtraTimeModel predictionExtraTimeModel, Models.Models.PhysicsDebug.Models.PhysicsDebugEnabled.PhysicsDebugEnabledModel physicsDebugEnabledModel, Models.Models.PhysicsDebug.Models.PhysicsDebugModel.IPhysicsDebugModel physicsDebugModel, ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel predictionWorldEntitiesModel, Models.Models.CrouchStandUp.CrouchStandUpModel crouchStandUpModel, Models.Models.CrouchSitDown.CrouchSitDownModel crouchSitDownModel, Models.Models.SettlementHelperModel.ISettlementHelperModel settlementHelperModel, Models.Models.Settlement.SettlementModel settlementModel, Models.Models.IPartyMemberAccessModel.IPartyMemberAccessModel partyMemberAccessModel, Models.Models.SettlementBonus.SettlementBonusModel settlementBonusModel, ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel, ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel, Models.Models.CharacterSlotsModel.ICharacterSlotsModel characterSlotsModel, Models.Models.ClanBattleCharacterTeamModel.IClanBattleCharacterTeamModel clanBattleCharacterTeamModel, Models.Models.LocationEventDataModel.IRobberLocationEventModels robberLocationEventModels, Models.Models.WorldWaterZonesModel.IWorldWaterZonesModel worldWaterZonesModel, Models.Physics.BroadPhase.BroadPhaseCallbacks.IBroadPhaseCallback physicsBroadPhaseCallback, Models.Physics.NarrowPhase.NarrowPhaseCallbacks.INarrowPhaseCallback physicsNarrowPhaseCallback, Models.Models.ProlongedInteractionHandler.CommonProlongedInteractionHandlersModel commonProlongedInteractionHandlers);
    // RVA: 0x0 VA: 0x0 Token: 0x60001f1 Flags: 0x5c6
    void& Tick(Framework.Ecs.Tick.ITick tick);
}

// TypeDefIndex: 30561 Token: 0x200006d
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`1<...> <>9__201_2; // 0x8
    System.Func`1<...> <>9__201_3; // 0x10
    System.Func`1<...> <>9__201_4; // 0x18
    System.Func`1<...> <>9__201_5; // 0x20
    System.Func`1<...> <>9__201_6; // 0x28
    System.Func`1<...> <>9__201_7; // 0x30
    System.Func`1<...> <>9__201_8; // 0x38
    System.Func`1<...> <>9__201_9; // 0x40
    System.Func`1<...> <>9__201_11; // 0x48
    System.Func`1<...> <>9__201_12; // 0x50
    System.Func`1<...> <>9__201_13; // 0x58
    System.Func`1<...> <>9__201_14; // 0x60
    System.Func`1<...> <>9__201_15; // 0x68
    System.Func`1<...> <>9__201_20; // 0x70
    System.Func`1<...> <>9__201_26; // 0x78
    System.Func`1<...> <>9__201_29; // 0x80
    System.Func`1<...> <>9__201_33; // 0x88
    System.Func`1<...> <>9__201_34; // 0x90
    System.Func`1<...> <>9__201_39; // 0x98
    System.Func`1<...> <>9__201_40; // 0xa0
    System.Func`1<...> <>9__201_41; // 0xa8
    System.Func`1<...> <>9__201_42; // 0xb0
    System.Func`1<...> <>9__201_43; // 0xb8
    System.Func`1<...> <>9__201_44; // 0xc0
    System.Func`1<...> <>9__201_45; // 0xc8
    System.Func`1<...> <>9__201_46; // 0xd0
    System.Func`1<...> <>9__201_47; // 0xd8
    System.Func`1<...> <>9__201_48; // 0xe0
    System.Func`1<...> <>9__201_49; // 0xe8
    System.Func`1<...> <>9__201_50; // 0xf0
    System.Func`1<...> <>9__201_51; // 0xf8
    System.Func`1<...> <>9__201_54; // 0x100
    System.Func`1<...> <>9__201_57; // 0x108
    System.Func`1<...> <>9__201_73; // 0x110
    System.Func`1<...> <>9__201_74; // 0x118
    System.Func`1<...> <>9__201_75; // 0x120
    System.Func`1<...> <>9__201_85; // 0x128
    System.Func`1<...> <>9__201_88; // 0x130
    System.Func`1<...> <>9__201_94; // 0x138
    System.Func`1<...> <>9__201_95; // 0x140
    System.Func`1<...> <>9__201_96; // 0x148
    System.Func`1<...> <>9__201_99; // 0x150
    System.Func`1<...> <>9__201_100; // 0x158
    System.Func`1<...> <>9__201_101; // 0x160
    System.Func`1<...> <>9__201_103; // 0x168
    // RVA: 0xe90d20 VA: 0x180e90d20 Token: 0x6000204 Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000205 Flags: 0x1886
    void& .ctor();
    // RVA: 0xe8e600 VA: 0x180e8e600 Token: 0x6000206 Flags: 0x83
    Models.Systems.StopFireSystem <Initialize>b__201_2();
    // RVA: 0xe8e740 VA: 0x180e8e740 Token: 0x6000207 Flags: 0x83
    Models.Systems.FinishAimStateSystem <Initialize>b__201_3();
    // RVA: 0xe8eab0 VA: 0x180e8eab0 Token: 0x6000208 Flags: 0x83
    Models.Systems.FinishReloadSystem <Initialize>b__201_4();
    // RVA: 0xe8ec40 VA: 0x180e8ec40 Token: 0x6000209 Flags: 0x83
    Models.Systems.FinishUseItemSystem <Initialize>b__201_5();
    // RVA: 0xe8ec90 VA: 0x180e8ec90 Token: 0x600020a Flags: 0x83
    Models.Systems.FinishThrowItemSystem <Initialize>b__201_6();
    // RVA: 0xe8edd0 VA: 0x180e8edd0 Token: 0x600020b Flags: 0x83
    Models.Systems.FinishInventoryUseItemSystem <Initialize>b__201_7();
    // RVA: 0xe8eec0 VA: 0x180e8eec0 Token: 0x600020c Flags: 0x83
    Models.Systems.FinishQuickSlotSelectionSystem <Initialize>b__201_8();
    // RVA: 0xe8f050 VA: 0x180e8f050 Token: 0x600020d Flags: 0x83
    Models.Systems.FinishArrestGettingUpSystem <Initialize>b__201_9();
    // RVA: 0xe8e380 VA: 0x180e8e380 Token: 0x600020e Flags: 0x83
    Models.Systems.StopBecomeRobberSystem <Initialize>b__201_11();
    // RVA: 0xe8e3d0 VA: 0x180e8e3d0 Token: 0x600020f Flags: 0x83
    Models.Systems.StopMeleeAttackSystem <Initialize>b__201_12();
    // RVA: 0xe8e420 VA: 0x180e8e420 Token: 0x6000210 Flags: 0x83
    Models.Systems.ClearAfterKnockoutDelaySystem <Initialize>b__201_13();
    // RVA: 0xe8e470 VA: 0x180e8e470 Token: 0x6000211 Flags: 0x83
    Models.Systems.WeaponAutoReloadSystem <Initialize>b__201_14();
    // RVA: 0xe8e4c0 VA: 0x180e8e4c0 Token: 0x6000212 Flags: 0x83
    Models.Systems.ContextMenuUseSystem <Initialize>b__201_15();
    // RVA: 0xe8e510 VA: 0x180e8e510 Token: 0x6000213 Flags: 0x83
    Models.Systems.CarControllerClearInputSystem <Initialize>b__201_20();
    // RVA: 0xe8e560 VA: 0x180e8e560 Token: 0x6000214 Flags: 0x83
    Models.Systems.HelicopterControllerApplyHelicopterInputByPartialPredictionSystem <Initialize>b__201_26();
    // RVA: 0xe8e5b0 VA: 0x180e8e5b0 Token: 0x6000215 Flags: 0x83
    Models.Systems.SurrenderCommandSystem <Initialize>b__201_29();
    // RVA: 0xe8e650 VA: 0x180e8e650 Token: 0x6000216 Flags: 0x83
    Models.Systems.PredictVehicleEnterSystem <Initialize>b__201_33();
    // RVA: 0xe8e6a0 VA: 0x180e8e6a0 Token: 0x6000217 Flags: 0x83
    Models.Systems.VehicleLeaveRequestSystem <Initialize>b__201_34();
    // RVA: 0xe8e6f0 VA: 0x180e8e6f0 Token: 0x6000218 Flags: 0x83
    Models.Systems.StartUseItemSystem <Initialize>b__201_39();
    // RVA: 0xe8e790 VA: 0x180e8e790 Token: 0x6000219 Flags: 0x83
    Models.Systems.StartThrowItemSystem <Initialize>b__201_40();
    // RVA: 0xe8e7e0 VA: 0x180e8e7e0 Token: 0x600021a Flags: 0x83
    Models.Systems.StartInventoryUseItemSystem <Initialize>b__201_41();
    // RVA: 0xe8e830 VA: 0x180e8e830 Token: 0x600021b Flags: 0x83
    Models.Systems.AimCooldownSystem <Initialize>b__201_42();
    // RVA: 0xe8e880 VA: 0x180e8e880 Token: 0x600021c Flags: 0x83
    Models.Systems.StartAimStateSystem <Initialize>b__201_43();
    // RVA: 0xe8e8d0 VA: 0x180e8e8d0 Token: 0x600021d Flags: 0x83
    Models.Systems.AimModeSystem <Initialize>b__201_44();
    // RVA: 0xe8e920 VA: 0x180e8e920 Token: 0x600021e Flags: 0x83
    Models.Systems.ShotInterpolationSystem <Initialize>b__201_45();
    // RVA: 0xe8e970 VA: 0x180e8e970 Token: 0x600021f Flags: 0x83
    Models.Systems.StartMeleeAttackSystem <Initialize>b__201_46();
    // RVA: 0xe8e9c0 VA: 0x180e8e9c0 Token: 0x6000220 Flags: 0x83
    Models.Systems.FireSystem <Initialize>b__201_47();
    // RVA: 0xe8ea10 VA: 0x180e8ea10 Token: 0x6000221 Flags: 0x83
    Models.Systems.StartBattleStanceSystem <Initialize>b__201_48();
    // RVA: 0xe8ea60 VA: 0x180e8ea60 Token: 0x6000222 Flags: 0x83
    Models.Systems.StartArmedSystem <Initialize>b__201_49();
    // RVA: 0xe8eb00 VA: 0x180e8eb00 Token: 0x6000223 Flags: 0x83
    Models.Systems.FinishBattleStanceSystem <Initialize>b__201_50();
    // RVA: 0xe8eb50 VA: 0x180e8eb50 Token: 0x6000224 Flags: 0x83
    Models.Systems.FinishArmedSystem <Initialize>b__201_51();
    // RVA: 0xe8eba0 VA: 0x180e8eba0 Token: 0x6000225 Flags: 0x83
    Models.Systems.VehicleEngineSystem <Initialize>b__201_54();
    // RVA: 0xe8ebf0 VA: 0x180e8ebf0 Token: 0x6000226 Flags: 0x83
    Models.Systems.HelicopterControllerStateSystem <Initialize>b__201_57();
    // RVA: 0xe8ece0 VA: 0x180e8ece0 Token: 0x6000227 Flags: 0x83
    Models.Systems.CarControllerCombinedFrictionSystem <Initialize>b__201_73();
    // RVA: 0xe8ed30 VA: 0x180e8ed30 Token: 0x6000228 Flags: 0x83
    Models.Systems.CarControllerBlockedFrictionSystem <Initialize>b__201_74();
    // RVA: 0xe8ed80 VA: 0x180e8ed80 Token: 0x6000229 Flags: 0x83
    Models.Systems.CarControllerBurnoutFrictionSystem <Initialize>b__201_75();
    // RVA: 0xe8ee20 VA: 0x180e8ee20 Token: 0x600022a Flags: 0x83
    Models.Systems.CharacterInsideVehicleUpdateVelocitySystem <Initialize>b__201_85();
    // RVA: 0xe8ee70 VA: 0x180e8ee70 Token: 0x600022b Flags: 0x83
    Models.Systems.CharacterControllerAirTriggersSystem <Initialize>b__201_88();
    // RVA: 0xe8ef10 VA: 0x180e8ef10 Token: 0x600022c Flags: 0x83
    Models.Systems.PredictThrowGrenadeSystem <Initialize>b__201_94();
    // RVA: 0xe8ef60 VA: 0x180e8ef60 Token: 0x600022d Flags: 0x83
    Models.Systems.GrenadeBlindEffectOnCharacterSystem <Initialize>b__201_95();
    // RVA: 0xe8efb0 VA: 0x180e8efb0 Token: 0x600022e Flags: 0x83
    Models.Systems.WeaponSpreadArgsSystem <Initialize>b__201_96();
    // RVA: 0xe8f000 VA: 0x180e8f000 Token: 0x600022f Flags: 0x83
    ClientCore.Systems.BattleCharacterStaminaClientSystem <Initialize>b__201_99();
    // RVA: 0xe8e290 VA: 0x180e8e290 Token: 0x6000230 Flags: 0x83
    Models.Systems.WeaponSpreadSystem <Initialize>b__201_100();
    // RVA: 0xe8e2e0 VA: 0x180e8e2e0 Token: 0x6000231 Flags: 0x83
    Models.Systems.WeaponRoundsSystem <Initialize>b__201_101();
    // RVA: 0xe8e330 VA: 0x180e8e330 Token: 0x6000232 Flags: 0x83
    Models.Systems.ClearBattleCharacterVehiclesInputSystem <Initialize>b__201_103();
}

// TypeDefIndex: 30562 Token: 0x200006e
class .<>c__DisplayClass201_0 : object {
    Models.Models.PredictionExtraTime.PredictionExtraTimeModel predictionExtraTimeModel; // 0x10
    Models.Models.PhysicsScene.PhysicsSceneModel scene; // 0x18
    Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel; // 0x20
    Models.Models.PhysicsDebug.Models.PhysicsDebugEnabled.PhysicsDebugEnabledModel physicsDebugEnabledModel; // 0x28
    Models.Models.PhysicsDebug.Models.PhysicsDebugModel.IPhysicsDebugModel physicsDebugModel; // 0x30
    Models.Models.DropCargoModel.IDropCargoModel dropCargoModel; // 0x38
    float& tickDeltaTime; // 0x40
    Models.Models.SettlementHelperModel.ISettlementHelperModel settlementHelperModel; // 0x48
    Models.Models.IPartyMemberAccessModel.IPartyMemberAccessModel partyMemberAccessModel; // 0x50
    Models.Models.CharacterSlotsModel.ICharacterSlotsModel characterSlotsModel; // 0x58
    Models.Models.ClanBattleCharacterTeamModel.IClanBattleCharacterTeamModel clanBattleCharacterTeamModel; // 0x60
    Models.Models.WorldInterruptModel.IWorldInterruptModel interruptModel; // 0x68
    Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel; // 0x70
    System.Collections.Generic.List`1<...> notPredictedCars; // 0x78
    System.Collections.Generic.List`1<...> notPredictedHelicopters; // 0x80
    ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel; // 0x88
    ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel; // 0x90
    Models.Models.WorldTickData.WorldTickData worldTickData; // 0x98
    Models.Models.WorldModel.VehiclesWorld.VehiclesWorldModel vehiclesWorldModel; // 0xa0
    Models.Models.WorldWaterZonesModel.IWorldWaterZonesModel worldWaterZonesModel; // 0xa8
    Models.HitBox.Interpolation.Collection.InterpolatedHitBoxes interpolatedHitBoxes; // 0xb0
    int& snapshotsHistorySize; // 0xb8
    Models.Models.HitBoxes.HitBoxesModel hitBoxesModel; // 0xc0
    Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel; // 0xc8
    Models.Models.Snapshots.SnapshotsModel`1<...> physicsSnapshots; // 0xd0
    Models.Models.Raycast.RaycastModel raycastModel; // 0xd8
    Models.Models.SphereCast.SphereCastModel sphereCastModel; // 0xe0
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000233 Flags: 0x1886
    void& .ctor();
    // RVA: 0xe8f200 VA: 0x180e8f200 Token: 0x6000234 Flags: 0x83
    Models.Systems.PredictVehicleLeaveSystem <Initialize>b__0();
    // RVA: 0xe8f4c0 VA: 0x180e8f4c0 Token: 0x6000235 Flags: 0x83
    Models.Systems.CarParkingSystem <Initialize>b__1();
    // RVA: 0xe8f2c0 VA: 0x180e8f2c0 Token: 0x6000236 Flags: 0x83
    Models.Systems.FinishEquipDelaySystem <Initialize>b__10();
    // RVA: 0xe8f320 VA: 0x180e8f320 Token: 0x6000237 Flags: 0x83
    Models.Systems.CarControllerPreparePhysicsForTickSystem <Initialize>b__16();
    // RVA: 0xe8f380 VA: 0x180e8f380 Token: 0x6000238 Flags: 0x83
    Models.Systems.HelicopterControllerPreparePhysicsForTickSystem <Initialize>b__17();
    // RVA: 0xe8f3e0 VA: 0x180e8f3e0 Token: 0x6000239 Flags: 0x83
    Models.Systems.CarControllerControlOwnerSystem <Initialize>b__18();
    // RVA: 0xe8f450 VA: 0x180e8f450 Token: 0x600023a Flags: 0x83
    Models.Systems.HelicopterControllerControlOwnerSystem <Initialize>b__19();
    // RVA: 0xe8f520 VA: 0x180e8f520 Token: 0x600023b Flags: 0x83
    Models.Systems.CharacterControllerWaterSystem <Initialize>b__21();
    // RVA: 0xe8f5a0 VA: 0x180e8f5a0 Token: 0x600023c Flags: 0x83
    Models.Systems.CharacterControllerHeightAboveWaterSystem <Initialize>b__22();
    // RVA: 0xe8f620 VA: 0x180e8f620 Token: 0x600023d Flags: 0x83
    Models.Systems.ClientCarControllerApplyCarInputByDriverSystem <Initialize>b__23();
    // RVA: 0xe8f6a0 VA: 0x180e8f6a0 Token: 0x600023e Flags: 0x83
    Models.Systems.CarControllerApplyCarInputByPartialPredictionSystem <Initialize>b__24();
    // RVA: 0xe8f700 VA: 0x180e8f700 Token: 0x600023f Flags: 0x83
    Models.Systems.ClientHelicopterControllerApplyHelicopterInputByDriverSystem <Initialize>b__25();
    // RVA: 0xe8f780 VA: 0x180e8f780 Token: 0x6000240 Flags: 0x83
    Models.Systems.DropCargoSystem <Initialize>b__27();
    // RVA: 0xe8f7e0 VA: 0x180e8f7e0 Token: 0x6000241 Flags: 0x83
    Models.Systems.PredictSurrenderSystem <Initialize>b__28();
    // RVA: 0xe8f840 VA: 0x180e8f840 Token: 0x6000242 Flags: 0x83
    Models.Systems.CarControllerDownForceSystem <Initialize>b__30();
    // RVA: 0xe8f8a0 VA: 0x180e8f8a0 Token: 0x6000243 Flags: 0x83
    Models.Systems.CarControllerMovementStateSystem <Initialize>b__31();
    // RVA: 0xe8f900 VA: 0x180e8f900 Token: 0x6000244 Flags: 0x83
    Models.Systems.CarSteeringSystem <Initialize>b__32();
    // RVA: 0xe8f960 VA: 0x180e8f960 Token: 0x6000245 Flags: 0x83
    Models.Systems.PredictPutCargoInInventorySystem <Initialize>b__35();
    // RVA: 0xe8fa00 VA: 0x180e8fa00 Token: 0x6000246 Flags: 0x83
    Models.Systems.PredictCargoProductionWorkbenchInputSystem <Initialize>b__36();
    // RVA: 0xe8fa80 VA: 0x180e8fa80 Token: 0x6000247 Flags: 0x83
    Models.Systems.QuickSlotAutoSelectSystem <Initialize>b__37();
    // RVA: 0xe8faf0 VA: 0x180e8faf0 Token: 0x6000248 Flags: 0x83
    Models.Systems.SelectQuickSlotSystem <Initialize>b__38();
    // RVA: 0xe8fb50 VA: 0x180e8fb50 Token: 0x6000249 Flags: 0x83
    Models.Systems.CharacterControllerStickToWaterSystem <Initialize>b__52();
    // RVA: 0xe8fbb0 VA: 0x180e8fbb0 Token: 0x600024a Flags: 0x83
    Models.Systems.VehicleControllerDrownedPhysicsDragSystem <Initialize>b__53();
    // RVA: 0xe8fc10 VA: 0x180e8fc10 Token: 0x600024b Flags: 0x83
    Models.Systems.HelicopterControllerWheelGroundCheckSystem <Initialize>b__55();
    // RVA: 0xe8fcb0 VA: 0x180e8fcb0 Token: 0x600024c Flags: 0x83
    Models.Systems.HelicopterControllerWheelSuspensionSystem <Initialize>b__56();
    // RVA: 0xe8fd60 VA: 0x180e8fd60 Token: 0x600024d Flags: 0x83
    Models.Systems.HelicopterControllerChassisSystem <Initialize>b__58();
    // RVA: 0xe8fdd0 VA: 0x180e8fdd0 Token: 0x600024e Flags: 0x83
    Models.Systems.HelicopterControllerHandlingSystem <Initialize>b__59();
    // RVA: 0xe8fe30 VA: 0x180e8fe30 Token: 0x600024f Flags: 0x83
    Models.Systems.CarControllerWheelGroundCheckSystem <Initialize>b__60();
    // RVA: 0xe8fed0 VA: 0x180e8fed0 Token: 0x6000250 Flags: 0x83
    Models.Systems.CarControllerStuckSurfaceSystem <Initialize>b__61();
    // RVA: 0xe8ff30 VA: 0x180e8ff30 Token: 0x6000251 Flags: 0x83
    Models.Systems.CarControllerWheelSuspensionSystem <Initialize>b__62();
    // RVA: 0xe8ffe0 VA: 0x180e8ffe0 Token: 0x6000252 Flags: 0x83
    Models.Systems.PhysicsDebugClientNotPredictedVehiclesSpringStateSystem <Initialize>b__63();
    // RVA: 0xe90080 VA: 0x180e90080 Token: 0x6000253 Flags: 0x83
    Models.Systems.CarControllerDragSystem <Initialize>b__64();
    // RVA: 0xe900e0 VA: 0x180e900e0 Token: 0x6000254 Flags: 0x83
    Models.Systems.CarControllerFlipSystem <Initialize>b__65();
    // RVA: 0xe90150 VA: 0x180e90150 Token: 0x6000255 Flags: 0x83
    Models.Systems.CarControllerBurnoutSystem <Initialize>b__66();
    // RVA: 0xe901b0 VA: 0x180e901b0 Token: 0x6000256 Flags: 0x83
    Models.Systems.CarControllerTransmissionSystem <Initialize>b__67();
    // RVA: 0xe90210 VA: 0x180e90210 Token: 0x6000257 Flags: 0x83
    Models.Systems.CarControllerWheelMovementDataSystem <Initialize>b__68();
    // RVA: 0xe90290 VA: 0x180e90290 Token: 0x6000258 Flags: 0x83
    Models.Systems.CarControllerWheelApplyInputSystem <Initialize>b__69();
    // RVA: 0xe90330 VA: 0x180e90330 Token: 0x6000259 Flags: 0x83
    Models.Systems.CarControllerWheelFrictionSlipVelocitiesSystem <Initialize>b__70();
    // RVA: 0xe903a0 VA: 0x180e903a0 Token: 0x600025a Flags: 0x83
    Models.Systems.CarControllerWheelFrictionMaxPossibleForcesSystem <Initialize>b__71();
    // RVA: 0xe90430 VA: 0x180e90430 Token: 0x600025b Flags: 0x83
    Models.Systems.CarControllerCalculateSlipParamsSystem <Initialize>b__72();
    // RVA: 0xe904a0 VA: 0x180e904a0 Token: 0x600025c Flags: 0x83
    Models.Systems.CarControllerApplyFrictionSystem <Initialize>b__76();
    // RVA: 0xe90500 VA: 0x180e90500 Token: 0x600025d Flags: 0x83
    ClientCore.Systems.ClearVehiclesCollisionSystem <Initialize>b__77();
    // RVA: 0xe90560 VA: 0x180e90560 Token: 0x600025e Flags: 0x83
    ClientCore.Systems.ClearVehicleBreakableCollidersCollisionSystem <Initialize>b__78();
    // RVA: 0xe905c0 VA: 0x180e905c0 Token: 0x600025f Flags: 0x83
    Models.Systems.UpdateVehicleTransformFromPhysicsSceneSystem <Initialize>b__79();
    // RVA: 0xe90640 VA: 0x180e90640 Token: 0x6000260 Flags: 0x83
    Models.Systems.UpdateVehicleVelocitiesFromPhysicsSceneSystem <Initialize>b__80();
    // RVA: 0xe906a0 VA: 0x180e906a0 Token: 0x6000261 Flags: 0x83
    Models.Systems.UpdateVehicleSleepFromPhysicsSceneSystem <Initialize>b__81();
    // RVA: 0xe90700 VA: 0x180e90700 Token: 0x6000262 Flags: 0x83
    ClientCore.Systems.CarAnyPredictionSavePhysicsAndTickDataSystem <Initialize>b__82();
    // RVA: 0xe90760 VA: 0x180e90760 Token: 0x6000263 Flags: 0x83
    ClientCore.Systems.HelicopterAnyPredictionSavePhysicsAndTickDataSystem <Initialize>b__83();
    // RVA: 0xe907c0 VA: 0x180e907c0 Token: 0x6000264 Flags: 0x83
    Models.Systems.CharacterInsideVehicleUpdateTransformSystem <Initialize>b__84();
    // RVA: 0xe90830 VA: 0x180e90830 Token: 0x6000265 Flags: 0x83
    Models.Systems.CharacterControllerWaterCheckByCollisionsSystem <Initialize>b__86();
    // RVA: 0xe908d0 VA: 0x180e908d0 Token: 0x6000266 Flags: 0x83
    Models.Systems.BattleCharacterDamageZoneCollisionSystem <Initialize>b__87();
    // RVA: 0xe90950 VA: 0x180e90950 Token: 0x6000267 Flags: 0x83
    Models.Systems.CharacterControllerStickToWaterClearSystem <Initialize>b__89();
    // RVA: 0xe909b0 VA: 0x180e909b0 Token: 0x6000268 Flags: 0x83
    Models.Systems.VehicleControllerWaterCheckByCollisionsSystem <Initialize>b__90();
    // RVA: 0xe90a20 VA: 0x180e90a20 Token: 0x6000269 Flags: 0x83
    Models.Systems.ClearInterpolatedHitBoxesSystem <Initialize>b__91();
    // RVA: 0xe90a90 VA: 0x180e90a90 Token: 0x600026a Flags: 0x83
    Models.Systems.CollectHitBoxesInterpolateTimesSystem <Initialize>b__92();
    // RVA: 0xe90b00 VA: 0x180e90b00 Token: 0x600026b Flags: 0x83
    Models.Systems.ClientInterpolateHitBoxesSystem <Initialize>b__93();
    // RVA: 0xe90bb0 VA: 0x180e90bb0 Token: 0x600026c Flags: 0x83
    Models.Systems.ShotArgsSystem <Initialize>b__97();
    // RVA: 0xe90c70 VA: 0x180e90c70 Token: 0x600026d Flags: 0x83
    Models.Systems.PredictShotSystem <Initialize>b__98();
    // RVA: 0xe8f260 VA: 0x180e8f260 Token: 0x600026e Flags: 0x83
    Models.Systems.StartReloadSystem <Initialize>b__102();
}

// TypeDefIndex: 30563 Token: 0x200006c
class ClientCore.Prediction.PredictableWorld.PredictableWorld : object {
    System.Collections.Generic.List`1<...> _systems; // 0x10
    Models.Systems.WarpPhysicsScenePositionSystem _warpPhysicsScenePositionSystem; // 0x18
    Models.Systems.UpdateRigidBodyEnabledSystem _updateRigidBodyEnabledSystem; // 0x20
    Models.Systems.StopFireSystem _stopFireSystem; // 0x28
    Models.Systems.FinishAimStateSystem _finishAimStateSystem; // 0x30
    Models.Systems.FinishReloadSystem _finishReloadSystem; // 0x38
    Models.Systems.StopSprintTransitionSystem _stopSprintTransitionSystem; // 0x40
    Models.Systems.StopCrouchTransitionSystem _stopCrouchTransitionSystem; // 0x48
    Models.Systems.FinishUseItemSystem _finishUseItemSystem; // 0x50
    Models.Systems.FinishQuickSlotSelectionSystem _finishQuickSlotSelectionSystem; // 0x58
    Models.Systems.FinishEmotionSystem _finishEmotionSystem; // 0x60
    Models.Systems.QuickSlotAutoSelectSystem _quickSlotAutoSelectSystem; // 0x68
    Models.Systems.WeaponAutoReloadSystem _weaponAutoReloadSystem; // 0x70
    Models.Systems.ContextMenuUseSystem _contextMenuUseSystem; // 0x78
    Models.Systems.CharacterControllerStateInAirSystem _characterControllerStateInAirSystem; // 0x80
    Models.Systems.CharacterControllerGroundAndWaterCheckBySphereCastSystem _characterControllerGroundAndWaterCheckBySphereCastSystem; // 0x88
    Models.Systems.CharacterControllerStateByGroundAndWaterSystem _characterControllerStateByGroundAndWaterSystem; // 0x90
    Models.Systems.ApplyInputSystem _applyInputSystem; // 0x98
    Models.Systems.UseEntityRequestHandleSystem _useEntityRequestHandleSystem; // 0xa0
    Models.Systems.PredictVehicleEnterSystem _vehicleEnterSystem; // 0xa8
    Models.Systems.VehicleLeaveRequestSystem _vehicleLeaveRequestSystem; // 0xb0
    Models.Systems.CarParkingSystem _carParkingSystem; // 0xb8
    Models.Systems.StartEmotionSystem _startEmotionSystem; // 0xc0
    Models.Systems.CharacterControllerStartJumpSystem _characterControllerStartJumpSystem; // 0xc8
    Models.Systems.CharacterControllerMovementTypeSystem _characterControllerMovementTypeSystem; // 0xd0
    Models.Systems.StartUseItemSystem _startUseItemSystem; // 0xd8
    Models.Systems.StartAimStateSystem _startAimStateSystem; // 0xe0
    Models.Systems.CrouchSystem _crouchSystem; // 0xe8
    Models.Systems.SelectQuickSlotSystem _selectQuickSlotSystem; // 0xf0
    Models.Systems.ShotInterpolationSystem _shotInterpolationSystem; // 0xf8
    Models.Systems.LookDirectionSystem _lookDirectionSystem; // 0x100
    Models.Systems.FireSystem _fireSystem; // 0x108
    Models.Systems.CharacterControllerInputSystem _characterControllerInputSystem; // 0x110
    Models.Systems.MoveDirectionSystem _moveDirectionSystem; // 0x118
    Models.Systems.StopSprintSystem _stopSprintSystem; // 0x120
    Models.Systems.SprintSystem _sprintSystem; // 0x128
    Models.Systems.AdaptMoveInputToSprintSystem _adaptMoveInputToSprintSystem; // 0x130
    Models.Systems.CharacterControllerInputVelocitySystem _characterControllerInputVelocitySystem; // 0x138
    Models.Systems.CharacterControllerExtraVerticalVelocitySystem _characterControllerExtraVerticalVelocitySystem; // 0x140
    Models.Systems.CharacterControllerExtraHorizontalVelocitySystem _characterControllerExtraHorizontalVelocitySystem; // 0x148
    Models.Systems.CharacterControllerColliderSystem _characterControllerColliderSystem; // 0x150
    Models.Systems.CharacterControllerApplyVelocitySystem _characterControllerApplyVelocitySystem; // 0x158
    Models.Systems.CharacterControllerStickToGroundSystem _characterControllerStickToGroundSystem; // 0x160
    Models.Systems.CharacterControllerForwardMovementSystem _characterControllerForwardMovementSystem; // 0x168
    Models.Systems.PhysicsSceneTickPrepareSystem _physicsSceneTickPrepareSystem; // 0x170
    Models.Systems.PhysicsSceneTickContactsUpdateSystem _physicsSceneTickContactsUpdateSystem; // 0x178
    Models.Systems.PhysicsSceneTickContactsSolveSystem _physicsSceneTickContactsSolveSystem; // 0x180
    Models.Systems.BattleCharactersPhysicsContactEventsSystem _battleCharactersPhysicsContactEventsSystem; // 0x188
    Models.Systems.PrepareMovedEntitiesSystem _prepareMovedEntitiesSystem; // 0x190
    Models.Systems.UpdatePhysicsScenePositionSystem _updatePhysicsScenePositionSystem; // 0x198
    Models.Systems.UpdatePhysicsSceneVelocitySystem _updatePhysicsSceneVelocitySystem; // 0x1a0
    Models.Systems.CharacterControllerAirObstaclesSystem _characterControllerAirObstaclesSystem; // 0x1a8
    Models.Systems.CharacterControllerStuckInFallingSystem _characterControllerStuckInFallingSystem; // 0x1b0
    Models.Systems.CharacterControllerStickToGroundClearSystem _characterControllerStickToGroundClearSystem; // 0x1b8
    Models.Systems.CharacterControllerForwardMovementClearSystem _characterControllerForwardMovementClearSystem; // 0x1c0
    Models.Systems.TurningSystem _turningSystem; // 0x1c8
    Models.Systems.RotationPitchSystem _rotationPitchSystem; // 0x1d0
    Models.Systems.RotationYawSystem _rotationYawSystem; // 0x1d8
    Models.Systems.WeaponSpreadArgsSystem _weaponSpreadArgsSystem; // 0x1e0
    Models.Systems.ShotArgsSystem _shotArgsSystem; // 0x1e8
    Models.Systems.PredictShotSystem _shotSystem; // 0x1f0
    Models.Systems.WeaponSpreadSystem _weaponSpreadSystem; // 0x1f8
    Models.Systems.WeaponRoundsSystem _weaponRoundsSystem; // 0x200
    Models.Systems.StartReloadSystem _startReloadSystem; // 0x208
    Models.Systems.ClearMoveInputSystem _clearMoveInputSystem; // 0x210
    Models.Systems.ClearLookDirectionInputSystem _clearLookDirectionInputSystem; // 0x218
    Models.Systems.ClearEventsSystem _clearEventsSystem; // 0x220
    Models.Systems.ClearInputSystem _clearInputSystem; // 0x228
    Models.Systems.ClearBattleCharacterVehiclesInputSystem _clearBattleCharacterVehiclesInputSystem; // 0x230
    Models.Systems.UpdateVehicleTransformFromPhysicsSceneSystem _updateVehicleTransformFromPhysicsSceneSystem; // 0x238
    Models.Systems.UpdateVehicleVelocitiesFromPhysicsSceneSystem _updateVehicleVelocitiesFromPhysicsSceneSystem; // 0x240
    Models.Systems.UpdateVehicleSleepFromPhysicsSceneSystem _updateVehicleSleepFromPhysicsSceneSystem; // 0x248
    Models.Systems.CarSteeringSystem _carSteeringSystem; // 0x250
    Models.Systems.CharacterInsideVehicleUpdateTransformSystem _characterInsideVehicleUpdateTransformSystem; // 0x258
    Models.Systems.CharacterInsideVehicleUpdateVelocitySystem _characterInsideVehicleUpdateVelocitySystem; // 0x260
    Models.Systems.StartBattleStanceSystem _startBattleStanceSystem; // 0x268
    Models.Systems.StartArmedSystem _startArmedSystem; // 0x270
    Models.Systems.FinishBattleStanceSystem _finishBattleStanceSystem; // 0x278
    Models.Systems.FinishArmedSystem _finishArmedSystem; // 0x280
    Models.Systems.FinishInventoryUseItemSystem _finishInventoryUseItemSystem; // 0x288
    Models.Systems.StartInventoryUseItemSystem _startInventoryUseItemSystem; // 0x290
    Models.Systems.CarControllerFlipSystem _carControllerFlipSystem; // 0x298
    Models.Systems.CarControllerWheelGroundCheckSystem _carControllerWheelGroundCheckSystem; // 0x2a0
    Models.Systems.CarControllerWheelMovementDataSystem _carControllerWheelMovementDataSystem; // 0x2a8
    Models.Systems.CarControllerWheelSuspensionSystem _carControllerWheelSuspensionSystem; // 0x2b0
    Models.Systems.CarControllerWheelApplyInputSystem _carControllerWheelApplyInputSystem; // 0x2b8
    Models.Systems.CarControllerWheelFrictionSlipVelocitiesSystem _carControllerWheelFrictionSlipVelocitiesSystem; // 0x2c0
    Models.Systems.CarControllerWheelFrictionMaxPossibleForcesSystem _carControllerWheelFrictionMaxPossibleForcesSystem; // 0x2c8
    Models.Systems.VehicleControllerSuspensionLimitAddConstraintSystem _vehicleControllerSuspensionLimitAddConstraintSystem; // 0x2d0
    Models.Systems.VehicleControllerSuspensionLimitClearConstraintSystem _vehicleControllerSuspensionLimitClearConstraintSystem; // 0x2d8
    Models.Systems.CarControllerControlOwnerSystem _carControllerControlOwnerSystem; // 0x2e0
    Models.Systems.HelicopterControllerControlOwnerSystem _helicopterControllerControlOwnerSystem; // 0x2e8
    Models.Systems.CarControllerClearInputSystem _carControllerClearInputSystem; // 0x2f0
    Models.Systems.CarControllerApplyCarInputByDriverSystem _carControllerApplyCarInputByDriverSystem; // 0x2f8
    Models.Systems.CarControllerMovementStateSystem _carControllerMovementStateSystem; // 0x300
    Models.Systems.CarControllerCalculateSlipParamsSystem _carControllerCalculateSlipParamsSystem; // 0x308
    Models.Systems.CarControllerCombinedFrictionSystem _carControllerCombinedFrictionSystem; // 0x310
    Models.Systems.CarControllerBlockedFrictionSystem _carControllerBlockedFrictionSystem; // 0x318
    Models.Systems.CarControllerBurnoutFrictionSystem _carControllerBurnoutFrictionSystem; // 0x320
    Models.Systems.CarControllerApplyFrictionSystem _carControllerApplyFrictionSystem; // 0x328
    Models.Systems.PredictVehicleLeaveSystem _vehicleLeaveSystem; // 0x330
    Models.Systems.PhysicsGravitySystem _physicsGravitySystem; // 0x338
    Models.Systems.CarControllerDragSystem _carControllerDragSystem; // 0x340
    Models.Systems.CarControllerDownForceSystem _carControllerDownForceSystem; // 0x348
    Models.Systems.PredictSurrenderSystem _surrenderSystem; // 0x350
    Models.Systems.SurrenderCommandSystem _surrenderCommandSystem; // 0x358
    Models.Systems.FinishArrestGettingUpSystem _finishArrestGettingUpSystem; // 0x360
    Models.Systems.SubstepSystem _physicsSubstepSystem; // 0x368
    Models.Systems.PhysicsSceneClearContactEventsSystem _physicsSceneClearContactEventsSystem; // 0x370
    Models.Systems.PhysicsScenePrepareClientSystem _physicsScenePrepareClientSystem; // 0x378
    Models.Systems.PhysicsEntitySubStepSnapshotsClearSystem _physicsEntitySubStepSnapshotsClearSystem; // 0x380
    Models.Systems.PhysicsEntitySubStepSnapshotsAfterSubTickSystem _physicsEntitySubStepSnapshotsAfterSubTickSystem; // 0x388
    Models.Systems.PhysicsEntitySubStepSnapshotsBeforeSubTickSystem _physicsEntitySubStepSnapshotsBeforeSubTickSystem; // 0x390
    Models.Systems.StopBecomeRobberSystem _stopBecomeRobberSystem; // 0x398
    Models.Systems.AimCooldownSystem _aimCooldownSystem; // 0x3a0
    Models.Systems.ClearInterpolatedHitBoxesSystem _clearInterpolatedHitBoxesSystem; // 0x3a8
    Models.Systems.CollectHitBoxesInterpolateTimesSystem _collectHitBoxesInterpolateTimesSystem; // 0x3b0
    Models.Systems.InterpolateHitBoxesSystem _interpolateHitBoxesSystem; // 0x3b8
    Models.Systems.StartMeleeAttackSystem _startMeleeAttackSystem; // 0x3c0
    Models.Systems.StopMeleeAttackSystem _stopMeleeAttackSystem; // 0x3c8
    Models.Systems.InteractSystem _interactSystem; // 0x3d0
    Models.Systems.StopInteractSystem _stopInteractSystem; // 0x3d8
    Models.Systems.PhysicsDebugCollectClientNotPredictedEntitiesSystem _physicsDebugCollectClientNotPredictedEntitiesSystem; // 0x3e0
    Models.Systems.PhysicsDebugStartNewTickSystem _physicsDebugStartNewTickSystem; // 0x3e8
    Models.Systems.PhysicsDebugClientNotPredictedVehiclesSpringStateSystem _physicsDebugClientNotPredictedVehiclesSpringStateSystem; // 0x3f0
    Models.Systems.PhysicsDebugStartNewSubTickSystem _physicsDebugStartNewSubTickSystem; // 0x3f8
    Models.Systems.PhysicsDebugCollectSubTickTransformSystem _physicsDebugCollectSubTickTransformSystem; // 0x400
    Models.Systems.PhysicsDebugClientNotPredictedCollectSubTickTransformSystem _physicsDebugClientNotPredictedCollectSubTickTransformSystem; // 0x408
    Models.Systems.CarControllerTransmissionSystem _carControllerTransmissionSystem; // 0x410
    ClientCore.Systems.CarVsCarCollisionClientSystem _carVsCarCollisionSystem; // 0x418
    Models.Systems.ClearAfterKnockoutDelaySystem _clearAfterKnockoutDelaySystem; // 0x420
    ClientCore.Systems.CarAnyPredictionUpdatePhysicsAndTickDataSystem _carAnyPredictionUpdatePhysicsAndTickDataSystem; // 0x428
    ClientCore.Systems.CarAnyPredictionSavePhysicsAndTickDataSystem _carAnyPredictionSavePhysicsAndTickDataSystem; // 0x430
    ClientCore.Systems.HelicopterAnyPredictionUpdatePhysicsAndTickDataSystem _helicopterAnyPredictionUpdatePhysicsAndTickDataSystem; // 0x438
    ClientCore.Systems.HelicopterAnyPredictionSavePhysicsAndTickDataSystem _helicopterAnyPredictionSavePhysicsAndTickDataSystem; // 0x440
    Models.Systems.CarControllerPreparePhysicsForTickSystem _carControllerPreparePhysicsForTickSystem; // 0x448
    Models.Systems.CarControllerPreparePhysicsForSubTickSystem _carControllerPreparePhysicsForSubTickSystem; // 0x450
    Models.Systems.CarControllerApplyCarInputByPartialPredictionSystem _carControllerApplyCarInputByPartialPredictionSystem; // 0x458
    Models.Systems.PhysicsDebugEntitiesTickInitializeSystem _physicsDebugEntitiesTickInitializeSystem; // 0x460
    Models.Systems.StartColliderBreakingSystem _startColliderBreakingSystem; // 0x468
    Models.Systems.FinishColliderBreakingSystem _finishColliderBreakingSystem; // 0x470
    Models.Systems.RegisterSpecialCollisionsSystem _registerSpecialCollisionsSystem; // 0x478
    Models.Systems.VehicleVsCharacterCollisionSystem _vehicleVsCharacterCollisionSystem; // 0x480
    Models.Systems.PredictKnockdownSystem _predictKnockdownSystem; // 0x488
    Models.Systems.CharacterControllerImpulseVelocitySystem _characterControllerImpulseVelocitySystem; // 0x490
    Models.Systems.DropCargoSystem _dropCargoSystem; // 0x498
    Models.Systems.CarControllerStuckSurfaceSystem _carControllerStuckSurfaceSystem; // 0x4a0
    Models.Systems.CharacterControllerVerticalExtraVelocityChangedSystem _characterControllerVerticalExtraVelocityChangedSystem; // 0x4a8
    Models.Systems.FallDamageTrackSystem _fallDamageTrackSystem; // 0x4b0
    Models.Systems.ClearCrouchStandUpCheckResultsSystem _clearCrouchStandUpCheckResultsSystem; // 0x4b8
    Models.Systems.HelicopterControllerApplyHelicopterInputByDriverSystem _helicopterControllerApplyHelicopterInputByDriverSystem; // 0x4c0
    Models.Systems.HelicopterControllerApplyHelicopterInputByPartialPredictionSystem _helicopterControllerApplyHelicopterInputByPartialPredictionSystem; // 0x4c8
    Models.Systems.VehicleEngineSystem _vehicleEngineSystem; // 0x4d0
    Models.Systems.HelicopterControllerPreparePhysicsForTickSystem _helicopterControllerPreparePhysicsForTickSystem; // 0x4d8
    Models.Systems.HelicopterControllerHandlingSystem _helicopterControllerHandlingSystem; // 0x4e0
    Models.Systems.HelicopterControllerWheelGroundCheckSystem _helicopterControllerWheelGroundCheckSystem; // 0x4e8
    Models.Systems.HelicopterControllerPreparePhysicsForSubTickSystem _helicopterControllerPreparePhysicsForSubTickSystem; // 0x4f0
    Models.Systems.HelicopterControllerWheelSuspensionSystem _helicopterControllerWheelSuspensionSystem; // 0x4f8
    Models.Systems.HelicopterControllerChassisSystem _helicopterControllerChassisSystem; // 0x500
    Models.Systems.HelicopterControllerStateSystem _helicopterControllerStateSystem; // 0x508
    Models.Systems.PredictThrowGrenadeSystem _throwGrenadeSystem; // 0x510
    Models.Systems.GrenadeBlindEffectOnCharacterSystem _grenadeBlindEffectOnCharacterSystem; // 0x518
    Models.Systems.PredictPutCargoInInventorySystem _putCargoInInventorySystem; // 0x520
    Models.Systems.FinishThrowItemSystem _finishThrowItemSystem; // 0x528
    Models.Systems.StartThrowItemSystem _startThrowItemSystem; // 0x530
    ClientCore.Systems.ClearVehiclesCollisionSystem _clearVehiclesCollisionSystem; // 0x538
    ClientCore.Systems.ClearVehicleBreakableCollidersCollisionSystem _clearVehicleCollisionsWithBreakableCollidersSystem; // 0x540
    ClientCore.Systems.CollectVehiclesCollisionsSystem _collectVehiclesCollisionsSystem; // 0x548
    ClientCore.Systems.CollectVehicleCollisionsWithBreakableCollidersSystem _collectVehicleCollisionsWithBreakableCollidersSystem; // 0x550
    Models.Systems.AimModeSystem _aimModeSystem; // 0x558
    ClientCore.Systems.CharacterControllerPhysicsPredictionSystem _characterControllerPhysicsPredictionSystem; // 0x560
    Models.Systems.CarControllerBurnoutSystem _carControllerBurnoutSystem; // 0x568
    Models.Systems.KinematicObjectObstacleSystem _kinematicObjectObstacleSystem; // 0x570
    Models.Systems.CharacterControllerWaterCheckByCollisionsSystem _characterControllerWaterCheckByCollisionsSystem; // 0x578
    Models.Systems.BattleCharacterDamageZoneCollisionSystem _battleCharacterDamageZoneCollisionSystem; // 0x580
    Models.Systems.CharacterControllerAirTriggersSystem _characterControllerAirTriggersSystem; // 0x588
    Models.Systems.CharacterControllerWaterSystem _characterControllerWaterSystem; // 0x590
    Models.Systems.CharacterControllerHeightAboveWaterSystem _characterControllerHeightAboveWaterSystem; // 0x598
    Models.Systems.VehicleControllerDrownedPhysicsDragSystem _vehicleControllerDrownedPhysicsDragSystem; // 0x5a0
    Models.Systems.VehicleControllerWaterCheckByCollisionsSystem _vehicleControllerWaterCheckByCollisionsSystem; // 0x5a8
    Models.Systems.CharacterControllerStickToWaterSystem _characterControllerStickToWaterSystem; // 0x5b0
    Models.Systems.CharacterControllerStickToWaterClearSystem _characterControllerStickToWaterClearSystem; // 0x5b8
    Models.Systems.BattleCharacterInterruptionsByCharacterControllerSystem _battleCharacterInterruptionsByCharacterControllerSystem; // 0x5c0
    Models.Systems.BattleCharacterStaminaSystem _battleCharacterStaminaSystem; // 0x5c8
    Models.Systems.LeftShoulderViewSystem _leftShoulderViewSystem; // 0x5d0
    Models.Systems.FinishEquipDelaySystem _finishEquipDelaySystem; // 0x5d8
    Models.Systems.PredictCargoProductionWorkbenchInputSystem _cargoProductionWorkbenchInputSystem; // 0x5e0
    Models.Systems.StartProlongedInteractionSystem _startProlongedInteractionSystem; // 0x5e8
    Models.Systems.PredictFinishProlongedInteractionSystem _finishProlongedInteractionSystem; // 0x5f0
    // RVA: 0xe58a00 VA: 0x180e58a00 Token: 0x60001f2 Flags: 0x1e6
    void& AddBattleCharacter(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0xe6f2d0 VA: 0x180e6f2d0 Token: 0x60001f3 Flags: 0x1e6
    void& RemoveBattleCharacter(int& id);
    // RVA: 0xe585f0 VA: 0x180e585f0 Token: 0x60001f4 Flags: 0x1e6
    void& AddBattleCharacterWithPhysicsPrediction(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0xe6f180 VA: 0x180e6f180 Token: 0x60001f5 Flags: 0x1e6
    void& RemoveBattleCharacterWithPhysicsPrediction(int& id);
    // RVA: 0xe616a0 VA: 0x180e616a0 Token: 0x60001f6 Flags: 0x1e6
    void& AddCar(int& id, Models.Models.Car.CarModel model);
    // RVA: 0xe70a30 VA: 0x180e70a30 Token: 0x60001f7 Flags: 0x1e6
    void& RemoveCar(int& id);
    // RVA: 0xe5e870 VA: 0x180e5e870 Token: 0x60001f8 Flags: 0x1e6
    void& AddCarWithPartialPrediction(int& id, Models.Models.Car.CarModel model);
    // RVA: 0xe70430 VA: 0x180e70430 Token: 0x60001f9 Flags: 0x1e6
    void& RemoveCarWithPartialPrediction(int& id);
    // RVA: 0xe66130 VA: 0x180e66130 Token: 0x60001fa Flags: 0x1e6
    void& AddHelicopter(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0xe71550 VA: 0x180e71550 Token: 0x60001fb Flags: 0x1e6
    void& RemoveHelicopter(int& id);
    // RVA: 0xe64b00 VA: 0x180e64b00 Token: 0x60001fc Flags: 0x1e6
    void& AddHelicopterWithPartialPrediction(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0xe71170 VA: 0x180e71170 Token: 0x60001fd Flags: 0x1e6
    void& RemoveHelicopterWithPartialPrediction(int& id);
    // RVA: 0xe67a70 VA: 0x180e67a70 Token: 0x60001fe Flags: 0x1e6
    void& Initialize(Models.References.BattleModeDescription battleMode, int& tickPeriod, Models.Models.PhysicsScene.PhysicsSceneModel scene, Models.Models.HitBoxes.HitBoxesModel hitBoxesModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, Models.Models.Content.ContentCacheModel contentCacheModel, int& snapshotsHistorySize, Models.Models.LastSimulatedTickModel.LastSimulatedTickModel lastSimulatedTickModel, Models.References.Location.LocationDescription locationDescription, Models.Models.PredictionExtraTime.PredictionExtraTimeModel predictionExtraTimeModel, Models.Models.PhysicsDebug.Models.PhysicsDebugEnabled.PhysicsDebugEnabledModel physicsDebugEnabledModel, Models.Models.PhysicsDebug.Models.PhysicsDebugModel.IPhysicsDebugModel physicsDebugModel, ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel predictionWorldEntitiesModel, Models.Models.CrouchStandUp.CrouchStandUpModel crouchStandUpModel, Models.Models.CrouchSitDown.CrouchSitDownModel crouchSitDownModel, Models.Models.SettlementHelperModel.ISettlementHelperModel settlementHelperModel, Models.Models.Settlement.SettlementModel settlementModel, Models.Models.IPartyMemberAccessModel.IPartyMemberAccessModel partyMemberAccessModel, Models.Models.SettlementBonus.SettlementBonusModel settlementBonusModel, ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel vehiclesCollisionsModel, ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel vehicleCollisionsWithBreakableCollidersModel, Models.Models.CharacterSlotsModel.ICharacterSlotsModel characterSlotsModel, Models.Models.ClanBattleCharacterTeamModel.IClanBattleCharacterTeamModel clanBattleCharacterTeamModel, Models.Models.LocationEventDataModel.IRobberLocationEventModels robberLocationEventModels, Models.Models.WorldWaterZonesModel.IWorldWaterZonesModel worldWaterZonesModel, Models.Physics.BroadPhase.BroadPhaseCallbacks.IBroadPhaseCallback physicsBroadPhaseCallback, Models.Physics.NarrowPhase.NarrowPhaseCallbacks.INarrowPhaseCallback physicsNarrowPhaseCallback, Models.Models.ProlongedInteractionHandler.CommonProlongedInteractionHandlersModel commonProlongedInteractionHandlers);
    // RVA: 0xe71a00 VA: 0x180e71a00 Token: 0x60001ff Flags: 0x1e6
    void& Tick(Framework.Ecs.Tick.ITick tick);
    // RVA: 0x0 VA: 0x0 Token: 0x6000200 Flags: 0x81
    T6337 AddSystem(T6337 system);
    // RVA: 0x0 VA: 0x0 Token: 0x6000201 Flags: 0x81
    T6338 AddSystem(bool& condition, System.Func`1<...> build);
    // RVA: 0x0 VA: 0x0 Token: 0x6000202 Flags: 0x91
    void& AddProlongedModel(System.Collections.Generic.IList`1<...> list, bool& condition, System.Func`1<...> build);
    // RVA: 0xe71bc0 VA: 0x180e71bc0 Token: 0x6000203 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30564 Token: 0x200006f
class ClientCore.Prediction.ForceSendBattleInputUpdater.ForceSendInputUpdater : object {
    Models.Prediction.BattleInput.BattleInputModel _battleInputModel; // 0x10
    ClientCore.Time.TimeModel _time; // 0x18
    long& _inputTickIndexToGuaranteedDelivery; // 0x20
    bool& _needForceSendInput; // 0x28
    // RVA: 0xe84800 VA: 0x180e84800 Token: 0x600026f Flags: 0x1886
    void& .ctor(Models.Prediction.BattleInput.BattleInputModel battleInputModel, ClientCore.Time.TimeModel time);
    // RVA: 0xe84560 VA: 0x180e84560 Token: 0x6000270 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30565 Token: 0x2000070
class ClientCore.Prediction.ForceSendBattleInputUpdater.IForceSendInputUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x6000271 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30566 Token: 0x2000071
class ClientCore.Prediction.BattleInputUpdater.BattleInputUpdater : object {
    Models.Prediction.BattleInput.BattleInputModel _battleInputModel; // 0x10
    ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel _battleInputDataModel; // 0x18
    ClientCore.Time.TimeModel _time; // 0x20
    bool& _hasDelayedInput; // 0x28
    // RVA: 0xd4e6e0 VA: 0x180d4e6e0 Token: 0x6000272 Flags: 0x1886
    void& .ctor(ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel battleInputDataModel, Models.Prediction.BattleInput.BattleInputModel battleInputModel, ClientCore.Time.TimeModel time);
    // RVA: 0xe7ff60 VA: 0x180e7ff60 Token: 0x6000273 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30567 Token: 0x2000072
class ClientCore.Prediction.BattleInputUpdater.IBattleInputUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x6000274 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30568 Token: 0x2000073
class ClientCore.Prediction.BattleInputDataModel.BattleInputDataModel : object {
    bool& <HasNewInputData>k__BackingField; // 0x10
    Models.Prediction.BattleInputData& <InputData>k__BackingField; // 0x18
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x6000275 Flags: 0x9e6
    bool& get_HasNewInputData();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x6000276 Flags: 0x881
    void& set_HasNewInputData(bool& value);
    // RVA: 0xe7fe20 VA: 0x180e7fe20 Token: 0x6000277 Flags: 0x9e6
    Models.Prediction.BattleInputData& get_InputData();
    // RVA: 0xe7fec0 VA: 0x180e7fec0 Token: 0x6000278 Flags: 0x881
    void& set_InputData(Models.Prediction.BattleInputData& value);
    // RVA: 0xe7fcd0 VA: 0x180e7fcd0 Token: 0x6000279 Flags: 0x86
    void& SetNew(Models.Prediction.BattleInputData inputData);
    // RVA: 0x844d10 VA: 0x180844d10 Token: 0x600027a Flags: 0x1e6
    void& Clear();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600027b Flags: 0x1886
    void& .ctor();
    // RVA: 0xe7fcd0 VA: 0x180e7fcd0 Token: 0x600027c Flags: 0x1e1
    void& ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel.SetNew(Models.Prediction.BattleInputData inputData);
}

// TypeDefIndex: 30569 Token: 0x2000074
class ClientCore.Prediction.BattleInputDataModel.IBattleInputDataModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600027d Flags: 0xdc6
    bool& get_HasNewInputData();
    // RVA: 0x0 VA: 0x0 Token: 0x600027e Flags: 0xdc6
    Models.Prediction.BattleInputData& get_InputData();
    // RVA: 0x0 VA: 0x0 Token: 0x600027f Flags: 0x5c6
    void& SetNew(Models.Prediction.BattleInputData inputData);
    // RVA: 0x0 VA: 0x0 Token: 0x6000280 Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30570 Token: 0x2000075
class ClientCore.Prediction.BattleInputCache.BattleInputCache : object {
    Models.Prediction.BattleInputData& _previousInput; // 0x10
    Models.Prediction.BattleInputData& _currentInput; // 0x108
    // RVA: 0xe7f990 VA: 0x180e7f990 Token: 0x6000281 Flags: 0x86
    void& SetNewInput(Models.Prediction.BattleInputData inputData);
    // RVA: 0xe7fc30 VA: 0x180e7fc30 Token: 0x6000282 Flags: 0x9e6
    Models.Prediction.BattleInputData& get_PreviousInput();
    // RVA: 0xe7fb90 VA: 0x180e7fb90 Token: 0x6000283 Flags: 0x9e6
    Models.Prediction.BattleInputData& get_CurrentInput();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000284 Flags: 0x1886
    void& .ctor();
    // RVA: 0xe7f990 VA: 0x180e7f990 Token: 0x6000285 Flags: 0x1e1
    void& ClientCore.Prediction.BattleInputCache.IBattleInputCache.SetNewInput(Models.Prediction.BattleInputData inputData);
}

// TypeDefIndex: 30571 Token: 0x2000076
class ClientCore.Prediction.BattleInputCache.IBattleInputCache {
    // RVA: 0x0 VA: 0x0 Token: 0x6000286 Flags: 0x5c6
    void& SetNewInput(Models.Prediction.BattleInputData inputData);
    // RVA: 0x0 VA: 0x0 Token: 0x6000287 Flags: 0xdc6
    Models.Prediction.BattleInputData& get_PreviousInput();
    // RVA: 0x0 VA: 0x0 Token: 0x6000288 Flags: 0xdc6
    Models.Prediction.BattleInputData& get_CurrentInput();
}

// TypeDefIndex: 30572 Token: 0x2000077
class ClientCore.PhysicsDebug.IncomingPhysicsDebugDataModel.IIncomingPhysicsDebugDataModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000289 Flags: 0x5c6
    void& Add(Models.Models.PhysicsDebug.Data.PhysicsDebugTickData data);
    // RVA: 0x0 VA: 0x0 Token: 0x600028a Flags: 0x5c6
    System.Collections.Generic.IEnumerable`1<...> Get();
    // RVA: 0x0 VA: 0x0 Token: 0x600028b Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30573 Token: 0x2000078
class ClientCore.PhysicsDebug.IncomingPhysicsDebugDataModel.IncomingPhysicsDebugDataModel : object {
    System.Collections.Generic.List`1<...> _dataList; // 0x10
    // RVA: 0xe85c80 VA: 0x180e85c80 Token: 0x600028c Flags: 0x1e6
    void& Add(Models.Models.PhysicsDebug.Data.PhysicsDebugTickData data);
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600028d Flags: 0x1e6
    System.Collections.Generic.IEnumerable`1<...> Get();
    // RVA: 0xe85d30 VA: 0x180e85d30 Token: 0x600028e Flags: 0x1e6
    void& Clear();
    // RVA: 0xe85d90 VA: 0x180e85d90 Token: 0x600028f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30574 Token: 0x2000079
class ClientCore.Physics.BroadPhase.BroadPhaseCallbacks.ClientShooterBroadPhaseCallback : object {
    Models.Physics.BroadPhase.BroadPhaseCallbacks.IBroadPhaseCallback _baseCallback; // 0x10
    Models.Models.PhysicsBodies.PhysicsBodiesModel _physicsBodiesModel; // 0x18
    ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel _predictionWorldEntitiesModel; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x6000290 Flags: 0x1886
    void& .ctor(Models.Physics.BroadPhase.BroadPhaseCallbacks.IBroadPhaseCallback baseCallback, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel predictionWorldEntitiesModel);
    // RVA: 0xe814b0 VA: 0x180e814b0 Token: 0x6000291 Flags: 0x1e6
    void& HandleContact(Models.Physics.PhysicsBodies.PhysicsBodyId& bodyId1, int& bodyType1, Models.Physics.PhysicsBodies.PhysicsBodyId& bodyId2, int& bodyType2, Models.Physics.BroadPhase.Utils.BroadPhaseContactInfo result);
}

// TypeDefIndex: 30575 Token: 0x200007b
class .Error : ClientCore.Payments.PaymentError {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60002a0 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0xe84510 VA: 0x180e84510 Token: 0x60002a1 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0xe843b0 VA: 0x180e843b0 Token: 0x60002a2 Flags: 0xc6
    string ToString();
    // RVA: 0xe84340 VA: 0x180e84340 Token: 0x60002a3 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002a4 Flags: 0x896
    bool& op_Inequality(Error left, Error right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002a5 Flags: 0x896
    bool& op_Equality(Error left, Error right);
    // RVA: 0xe84330 VA: 0x180e84330 Token: 0x60002a6 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe842a0 VA: 0x180e842a0 Token: 0x60002a7 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002a8 Flags: 0xe6
    bool& Equals(ClientCore.Payments.PaymentError other);
    // RVA: 0xe84290 VA: 0x180e84290 Token: 0x60002a9 Flags: 0x1c6
    bool& Equals(Error other);
    // RVA: 0xe844a0 VA: 0x180e844a0 Token: 0x60002aa Flags: 0xc6
    ClientCore.Payments.PaymentError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60002ab Flags: 0x1884
    void& .ctor(Error original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60002ac Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 30576 Token: 0x200007c
class .BannedError : ClientCore.Payments.PaymentError {
    string <Slug>k__BackingField; // 0x18
    // RVA: 0xe7f030 VA: 0x180e7f030 Token: 0x60002ad Flags: 0x1886
    void& .ctor(string Slug, string Reason);
    // RVA: 0xe7f080 VA: 0x180e7f080 Token: 0x60002ae Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60002af Flags: 0x886
    string get_Slug();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60002b0 Flags: 0x886
    void& set_Slug(string value);
    // RVA: 0xe7eec0 VA: 0x180e7eec0 Token: 0x60002b1 Flags: 0xc6
    string ToString();
    // RVA: 0xe7edf0 VA: 0x180e7edf0 Token: 0x60002b2 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002b3 Flags: 0x896
    bool& op_Inequality(BannedError left, BannedError right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002b4 Flags: 0x896
    bool& op_Equality(BannedError left, BannedError right);
    // RVA: 0xe7ed70 VA: 0x180e7ed70 Token: 0x60002b5 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe7ece0 VA: 0x180e7ece0 Token: 0x60002b6 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002b7 Flags: 0xe6
    bool& Equals(ClientCore.Payments.PaymentError other);
    // RVA: 0xe7ec40 VA: 0x180e7ec40 Token: 0x60002b8 Flags: 0x1c6
    bool& Equals(BannedError other);
    // RVA: 0xe7efb0 VA: 0x180e7efb0 Token: 0x60002b9 Flags: 0xc6
    ClientCore.Payments.PaymentError <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x60002ba Flags: 0x1884
    void& .ctor(BannedError original);
    // RVA: 0xe7ec00 VA: 0x180e7ec00 Token: 0x60002bb Flags: 0x86
    void& Deconstruct(string Slug, string Reason);
}

// TypeDefIndex: 30577 Token: 0x200007d
class .RejectedError : ClientCore.Payments.PaymentError {
    string <Slug>k__BackingField; // 0x18
    // RVA: 0xe7f030 VA: 0x180e7f030 Token: 0x60002bc Flags: 0x1886
    void& .ctor(string Slug, string Reason);
    // RVA: 0xe8c2e0 VA: 0x180e8c2e0 Token: 0x60002bd Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60002be Flags: 0x886
    string get_Slug();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60002bf Flags: 0x886
    void& set_Slug(string value);
    // RVA: 0xe8c170 VA: 0x180e8c170 Token: 0x60002c0 Flags: 0xc6
    string ToString();
    // RVA: 0xe8c0a0 VA: 0x180e8c0a0 Token: 0x60002c1 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002c2 Flags: 0x896
    bool& op_Inequality(RejectedError left, RejectedError right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002c3 Flags: 0x896
    bool& op_Equality(RejectedError left, RejectedError right);
    // RVA: 0xe8c020 VA: 0x180e8c020 Token: 0x60002c4 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe8bf90 VA: 0x180e8bf90 Token: 0x60002c5 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002c6 Flags: 0xe6
    bool& Equals(ClientCore.Payments.PaymentError other);
    // RVA: 0xe8bef0 VA: 0x180e8bef0 Token: 0x60002c7 Flags: 0x1c6
    bool& Equals(RejectedError other);
    // RVA: 0xe8c260 VA: 0x180e8c260 Token: 0x60002c8 Flags: 0xc6
    ClientCore.Payments.PaymentError <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x60002c9 Flags: 0x1884
    void& .ctor(RejectedError original);
    // RVA: 0xe7ec00 VA: 0x180e7ec00 Token: 0x60002ca Flags: 0x86
    void& Deconstruct(string Slug, string Reason);
}

// TypeDefIndex: 30578 Token: 0x200007e
class .StoreUnavailableError : ClientCore.Payments.PaymentError {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60002cb Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0xe8cb30 VA: 0x180e8cb30 Token: 0x60002cc Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0xe8c9d0 VA: 0x180e8c9d0 Token: 0x60002cd Flags: 0xc6
    string ToString();
    // RVA: 0xe84340 VA: 0x180e84340 Token: 0x60002ce Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002cf Flags: 0x896
    bool& op_Inequality(StoreUnavailableError left, StoreUnavailableError right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002d0 Flags: 0x896
    bool& op_Equality(StoreUnavailableError left, StoreUnavailableError right);
    // RVA: 0xe84330 VA: 0x180e84330 Token: 0x60002d1 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe8c940 VA: 0x180e8c940 Token: 0x60002d2 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002d3 Flags: 0xe6
    bool& Equals(ClientCore.Payments.PaymentError other);
    // RVA: 0xe84290 VA: 0x180e84290 Token: 0x60002d4 Flags: 0x1c6
    bool& Equals(StoreUnavailableError other);
    // RVA: 0xe8cac0 VA: 0x180e8cac0 Token: 0x60002d5 Flags: 0xc6
    ClientCore.Payments.PaymentError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60002d6 Flags: 0x1884
    void& .ctor(StoreUnavailableError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60002d7 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 30579 Token: 0x200007a
class ClientCore.Payments.PaymentError : object {
    string <Reason>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000292 Flags: 0x1884
    void& .ctor(string Reason);
    // RVA: 0xe88b80 VA: 0x180e88b80 Token: 0x6000293 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000294 Flags: 0x886
    string get_Reason();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000295 Flags: 0x886
    void& set_Reason(string value);
    // RVA: 0xe88b10 VA: 0x180e88b10 Token: 0x6000296 Flags: 0xc6
    string ToString();
    // RVA: 0xe84340 VA: 0x180e84340 Token: 0x6000297 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x6000298 Flags: 0x896
    bool& op_Inequality(ClientCore.Payments.PaymentError left, ClientCore.Payments.PaymentError right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000299 Flags: 0x896
    bool& op_Equality(ClientCore.Payments.PaymentError left, ClientCore.Payments.PaymentError right);
    // RVA: 0xe88a40 VA: 0x180e88a40 Token: 0x600029a Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe889b0 VA: 0x180e889b0 Token: 0x600029b Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe888a0 VA: 0x180e888a0 Token: 0x600029c Flags: 0x1c6
    bool& Equals(ClientCore.Payments.PaymentError other);
    // RVA: 0x0 VA: 0x0 Token: 0x600029d Flags: 0x5c6
    ClientCore.Payments.PaymentError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x600029e Flags: 0x1884
    void& .ctor(ClientCore.Payments.PaymentError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x600029f Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 30580 Token: 0x200007f
class ClientCore.Models.VehiclesCollisionsModel.IVehicleCollisionsWithBreakableCollidersModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60002d8 Flags: 0x5c6
    Enumerator<...>& GetEnumerator();
    // RVA: 0x0 VA: 0x0 Token: 0x60002d9 Flags: 0x5c6
    void& AddBreakableColliderCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& bodyId);
    // RVA: 0x0 VA: 0x0 Token: 0x60002da Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30581 Token: 0x2000080
class ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60002db Flags: 0xdc6
    int& get_VehiclesWithCollisionPointsCount();
    // RVA: 0x0 VA: 0x0 Token: 0x60002dc Flags: 0x5c6
    bool& TryGetVehicleCollisionPoints(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId, System.ReadOnlySpan`1<...> collisionPoints);
    // RVA: 0x0 VA: 0x0 Token: 0x60002dd Flags: 0x5c6
    void& AddVehicleDefaultCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId, Models.Physics.PhysicsBodies.PhysicsBodyId& anotherBodyId, System.Numerics.Vector3 vehicleCenterOfMassPosition, System.Numerics.Vector3 vehicleLinearVelocity, System.Numerics.Vector3 vehicleAngularVelocity, Models.Physics.Utils.ManifoldPoint manifoldPoint, bool& inverse);
    // RVA: 0x0 VA: 0x0 Token: 0x60002de Flags: 0x5c6
    void& AddVehicleVehicleCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId1, System.Numerics.Vector3 vehicleCenterOfMassPosition1, System.Numerics.Vector3 vehicleLinearVelocity1, System.Numerics.Vector3 vehicleAngularVelocity1, Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId2, System.Numerics.Vector3 vehicleCenterOfMassPosition2, System.Numerics.Vector3 vehicleLinearVelocity2, System.Numerics.Vector3 vehicleAngularVelocity2, Models.Physics.Utils.ManifoldPoint manifoldPoint);
    // RVA: 0x0 VA: 0x0 Token: 0x60002df Flags: 0x5c6
    void& Clear();
    // RVA: 0x0 VA: 0x0 Token: 0x60002e0 Flags: 0x5c6
    void& ClearVehicleCollisionPoints(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId);
}

// TypeDefIndex: 30582 Token: 0x2000081
class ClientCore.Models.VehiclesCollisionsModel.VehicleCollisionPointData : System.ValueType {
    System.Numerics.Vector3& WorldPositionOnVehicle; // 0x10
    System.Numerics.Vector3& LocalPositionOnVehicle; // 0x1c
    System.Numerics.Vector3& WorldNormalOnAnotherBody; // 0x28
    Models.Physics.PhysicsBodies.PhysicsBodyId& AnotherBodyId; // 0x34
    byte& AnotherBodySurfaceType; // 0x3c
    bool& LowVelocityContact; // 0x3d
    bool& HighVelocityContact; // 0x3e
    bool& ScratchContact; // 0x3f
}

// TypeDefIndex: 30583 Token: 0x2000082
class ClientCore.Models.VehiclesCollisionsModel.VehicleCollisionsWithBreakableCollidersModel : object {
    System.Collections.Generic.HashSet`1<...> _breakableColliderBodyIds; // 0x10
    // RVA: 0xe91cf0 VA: 0x180e91cf0 Token: 0x60002e1 Flags: 0x1e6
    Enumerator<...>& GetEnumerator();
    // RVA: 0xe91c40 VA: 0x180e91c40 Token: 0x60002e2 Flags: 0x1e6
    void& AddBreakableColliderCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& bodyId);
    // RVA: 0xe91ca0 VA: 0x180e91ca0 Token: 0x60002e3 Flags: 0x1e6
    void& Clear();
    // RVA: 0xe91d60 VA: 0x180e91d60 Token: 0x60002e4 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30584 Token: 0x2000083
class ClientCore.Models.VehiclesCollisionsModel.VehiclesCollisionsModel : object {
    float& _lowVelocityBottomLimit; // 0x0
    float& _highVelocityBottomLimit; // 0x0
    float& _scratchSqrVelocityBottomLimit; // 0x0
    System.Collections.Generic.Dictionary`2<...> _bodyIdToCollisionPointsIndex; // 0x10
    Models.Physics.Collections.Data.PhysicsListData`1<...>[] _collisionPoints; // 0x18
    int& _collisionPointsStartCapacity; // 0x0
    // RVA: 0xe92f20 VA: 0x180e92f20 Token: 0x60002e5 Flags: 0x9e6
    int& get_VehiclesWithCollisionPointsCount();
    // RVA: 0xe92d30 VA: 0x180e92d30 Token: 0x60002e6 Flags: 0x1e6
    bool& TryGetVehicleCollisionPoints(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId, System.ReadOnlySpan`1<...> collisionPoints);
    // RVA: 0xe921d0 VA: 0x180e921d0 Token: 0x60002e7 Flags: 0x86
    void& AddVehicleDefaultCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId, Models.Physics.PhysicsBodies.PhysicsBodyId& anotherBodyId, System.Numerics.Vector3 vehicleCenterOfMassPosition, System.Numerics.Vector3 vehicleLinearVelocity, System.Numerics.Vector3 vehicleAngularVelocity, Models.Physics.Utils.ManifoldPoint manifoldPoint, bool& inverse);
    // RVA: 0xe92560 VA: 0x180e92560 Token: 0x60002e8 Flags: 0x86
    void& AddVehicleVehicleCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId1, System.Numerics.Vector3 vehicleCenterOfMassPosition1, System.Numerics.Vector3 vehicleLinearVelocity1, System.Numerics.Vector3 vehicleAngularVelocity1, Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId2, System.Numerics.Vector3 vehicleCenterOfMassPosition2, System.Numerics.Vector3 vehicleLinearVelocity2, System.Numerics.Vector3 vehicleAngularVelocity2, Models.Physics.Utils.ManifoldPoint manifoldPoint);
    // RVA: 0xe91de0 VA: 0x180e91de0 Token: 0x60002e9 Flags: 0x81
    void& AddCollisionPoint(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId, Models.Physics.PhysicsBodies.PhysicsBodyId& anotherBodyId, float& linearVelocityTowardsEachOther, float& sqrLinearVelocitySideEachOther, Models.Physics.Utils.ManifoldPoint manifoldPoint, bool& inverse);
    // RVA: 0xe92bd0 VA: 0x180e92bd0 Token: 0x60002ea Flags: 0x1e6
    void& Clear();
    // RVA: 0xe92b30 VA: 0x180e92b30 Token: 0x60002eb Flags: 0x1e6
    void& ClearVehicleCollisionPoints(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId);
    // RVA: 0xe92e70 VA: 0x180e92e70 Token: 0x60002ec Flags: 0x1886
    void& .ctor();
    // RVA: 0xe92ca0 VA: 0x180e92ca0 Token: 0x60002ed Flags: 0x1e1
    void& ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel.AddVehicleDefaultCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId, Models.Physics.PhysicsBodies.PhysicsBodyId& anotherBodyId, System.Numerics.Vector3 vehicleCenterOfMassPosition, System.Numerics.Vector3 vehicleLinearVelocity, System.Numerics.Vector3 vehicleAngularVelocity, Models.Physics.Utils.ManifoldPoint manifoldPoint, bool& inverse);
    // RVA: 0xe92cc0 VA: 0x180e92cc0 Token: 0x60002ee Flags: 0x1e1
    void& ClientCore.Models.VehiclesCollisionsModel.IVehiclesCollisionsModel.AddVehicleVehicleCollision(Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId1, System.Numerics.Vector3 vehicleCenterOfMassPosition1, System.Numerics.Vector3 vehicleLinearVelocity1, System.Numerics.Vector3 vehicleAngularVelocity1, Models.Physics.PhysicsBodies.PhysicsBodyId& vehicleBodyId2, System.Numerics.Vector3 vehicleCenterOfMassPosition2, System.Numerics.Vector3 vehicleLinearVelocity2, System.Numerics.Vector3 vehicleAngularVelocity2, Models.Physics.Utils.ManifoldPoint manifoldPoint);
}

// TypeDefIndex: 30585 Token: 0x2000084
class ClientCore.Models.PredictionWorldEntitiesModel.IPredictionWorldEntitiesModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60002ef Flags: 0xdc6
    Dictionary`2<...> get_BattleCharacters();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f0 Flags: 0xdc6
    Dictionary`2<...> get_PhysicsPredictionBattleCharacters();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f1 Flags: 0xdc6
    Dictionary`2<...> get_Cars();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f2 Flags: 0xdc6
    Dictionary`2<...> get_PartialPredictionCars();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f3 Flags: 0xdc6
    Dictionary`2<...> get_Helicopters();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f4 Flags: 0xdc6
    Dictionary`2<...> get_PartialPredictionHelicopters();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f5 Flags: 0xdc6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_AnyPredictionEntities();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f6 Flags: 0xdc6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_PredictionEntities();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f7 Flags: 0xdc6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_PartialPredictionEntities();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f8 Flags: 0xdc6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_PhysicsPredictionEntities();
    // RVA: 0x0 VA: 0x0 Token: 0x60002f9 Flags: 0x5c6
    void& AddBattleCharacter(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60002fa Flags: 0x5c6
    void& RemoveBattleCharacter(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60002fb Flags: 0x5c6
    void& AddPhysicsPredictionBattleCharacter(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60002fc Flags: 0x5c6
    void& RemovePhysicsPredictionBattleCharacter(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60002fd Flags: 0x5c6
    void& AddCar(int& id, Models.Models.Car.CarModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x60002fe Flags: 0x5c6
    void& RemoveCar(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60002ff Flags: 0x5c6
    void& AddPartialPredictionCar(int& id, Models.Models.Car.CarModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x6000300 Flags: 0x5c6
    void& RemovePartialPredictionCar(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000301 Flags: 0x5c6
    void& AddHelicopter(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x6000302 Flags: 0x5c6
    void& RemoveHelicopter(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000303 Flags: 0x5c6
    void& AddPartialPredictionHelicopter(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0x0 VA: 0x0 Token: 0x6000304 Flags: 0x5c6
    void& RemovePartialPredictionHelicopter(int& id);
}

// TypeDefIndex: 30586 Token: 0x2000085
class ClientCore.Models.PredictionWorldEntitiesModel.PredictionWorldEntitiesModel : object {
    System.Collections.Generic.Dictionary`2<...> _battleCharacters; // 0x10
    System.Collections.Generic.Dictionary`2<...> _physicsPredictionBattleCharacters; // 0x18
    System.Collections.Generic.Dictionary`2<...> _cars; // 0x20
    System.Collections.Generic.Dictionary`2<...> _partialPredictionCars; // 0x28
    System.Collections.Generic.Dictionary`2<...> _helicopters; // 0x30
    System.Collections.Generic.Dictionary`2<...> _partialPredictionHelicopters; // 0x38
    Models.Models.WorldEntitiesSet.WorldEntitiesSetModel _anyPredictionEntities; // 0x40
    Models.Models.WorldEntitiesSet.WorldEntitiesSetModel _predictionEntities; // 0x48
    Models.Models.WorldEntitiesSet.WorldEntitiesSetModel _partialPredictionEntities; // 0x50
    Models.Models.WorldEntitiesSet.WorldEntitiesSetModel _physicsPredictionEntities; // 0x58
    Dictionary`2<...> <BattleCharacters>k__BackingField; // 0x60
    Dictionary`2<...> <PhysicsPredictionBattleCharacters>k__BackingField; // 0x68
    Dictionary`2<...> <Cars>k__BackingField; // 0x70
    Dictionary`2<...> <PartialPredictionCars>k__BackingField; // 0x78
    Dictionary`2<...> <Helicopters>k__BackingField; // 0x80
    Dictionary`2<...> <PartialPredictionHelicopters>k__BackingField; // 0x88
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x6000305 Flags: 0x9e6
    Dictionary`2<...> get_BattleCharacters();
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x6000306 Flags: 0x9e6
    Dictionary`2<...> get_PhysicsPredictionBattleCharacters();
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x6000307 Flags: 0x9e6
    Dictionary`2<...> get_Cars();
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000308 Flags: 0x9e6
    Dictionary`2<...> get_PartialPredictionCars();
    // RVA: 0x925800 VA: 0x180925800 Token: 0x6000309 Flags: 0x9e6
    Dictionary`2<...> get_Helicopters();
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x600030a Flags: 0x9e6
    Dictionary`2<...> get_PartialPredictionHelicopters();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600030b Flags: 0x9e6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_AnyPredictionEntities();
    // RVA: 0x841560 VA: 0x180841560 Token: 0x600030c Flags: 0x9e6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_PredictionEntities();
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x600030d Flags: 0x9e6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_PartialPredictionEntities();
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x600030e Flags: 0x9e6
    Models.Models.WorldEntitiesSet.IWorldEntitiesSetModel get_PhysicsPredictionEntities();
    // RVA: 0xe8b8c0 VA: 0x180e8b8c0 Token: 0x600030f Flags: 0x1886
    void& .ctor();
    // RVA: 0xe8b260 VA: 0x180e8b260 Token: 0x6000310 Flags: 0x1e6
    void& AddBattleCharacter(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0xe8b5c0 VA: 0x180e8b5c0 Token: 0x6000311 Flags: 0x1e6
    void& RemoveBattleCharacter(int& id);
    // RVA: 0xe8b530 VA: 0x180e8b530 Token: 0x6000312 Flags: 0x1e6
    void& AddPhysicsPredictionBattleCharacter(int& id, Models.Models.BattleCharacter.BattleCharacterModel model);
    // RVA: 0xe8b840 VA: 0x180e8b840 Token: 0x6000313 Flags: 0x1e6
    void& RemovePhysicsPredictionBattleCharacter(int& id);
    // RVA: 0xe8b2f0 VA: 0x180e8b2f0 Token: 0x6000314 Flags: 0x1e6
    void& AddCar(int& id, Models.Models.Car.CarModel model);
    // RVA: 0xe8b640 VA: 0x180e8b640 Token: 0x6000315 Flags: 0x1e6
    void& RemoveCar(int& id);
    // RVA: 0xe8b410 VA: 0x180e8b410 Token: 0x6000316 Flags: 0x1e6
    void& AddPartialPredictionCar(int& id, Models.Models.Car.CarModel model);
    // RVA: 0xe8b740 VA: 0x180e8b740 Token: 0x6000317 Flags: 0x1e6
    void& RemovePartialPredictionCar(int& id);
    // RVA: 0xe8b380 VA: 0x180e8b380 Token: 0x6000318 Flags: 0x1e6
    void& AddHelicopter(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0xe8b6c0 VA: 0x180e8b6c0 Token: 0x6000319 Flags: 0x1e6
    void& RemoveHelicopter(int& id);
    // RVA: 0xe8b4a0 VA: 0x180e8b4a0 Token: 0x600031a Flags: 0x1e6
    void& AddPartialPredictionHelicopter(int& id, Models.Models.Helicopter.HelicopterModel model);
    // RVA: 0xe8b7c0 VA: 0x180e8b7c0 Token: 0x600031b Flags: 0x1e6
    void& RemovePartialPredictionHelicopter(int& id);
}

// TypeDefIndex: 30587 Token: 0x2000087
class .RequestWithDelayedResponse : object {
    int& <Id>k__BackingField; // 0x10
    long& <Ts>k__BackingField; // 0x18
    Framework.Async.Awaiter.IDeferred`1<...> <Deferred>k__BackingField; // 0x20
    // RVA: 0xe8c330 VA: 0x180e8c330 Token: 0x6000324 Flags: 0x1886
    void& .ctor(int& id, long& ts, Framework.Async.Awaiter.IDeferred`1<...> deferred);
    // RVA: 0x7aa080 VA: 0x1807aa080 Token: 0x6000325 Flags: 0x886
    int& get_Id();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000326 Flags: 0x886
    long& get_Ts();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000327 Flags: 0x886
    Framework.Async.Awaiter.IDeferred`1<...> get_Deferred();
}

// TypeDefIndex: 30588 Token: 0x2000089
class .TimeoutError : RawResponse {
    // RVA: 0xe8cd50 VA: 0x180e8cd50 Token: 0x6000333 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0xe8cc10 VA: 0x180e8cc10 Token: 0x6000334 Flags: 0xc6
    string ToString();
    // RVA: 0x7ec9f0 VA: 0x1807ec9f0 Token: 0x6000335 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x6000336 Flags: 0x896
    bool& op_Inequality(TimeoutError left, TimeoutError right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x6000337 Flags: 0x896
    bool& op_Equality(TimeoutError left, TimeoutError right);
    // RVA: 0xe80b30 VA: 0x180e80b30 Token: 0x6000338 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe8cb80 VA: 0x180e8cb80 Token: 0x6000339 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600033a Flags: 0xe6
    bool& Equals(RawResponse other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x600033b Flags: 0x1c6
    bool& Equals(TimeoutError other);
    // RVA: 0xe8cd00 VA: 0x180e8cd00 Token: 0x600033c Flags: 0xc6
    RawResponse <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600033d Flags: 0x1884
    void& .ctor(TimeoutError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600033e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30589 Token: 0x200008a
class .ClearError : RawResponse {
    // RVA: 0xe80c80 VA: 0x180e80c80 Token: 0x600033f Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0xe80b40 VA: 0x180e80b40 Token: 0x6000340 Flags: 0xc6
    string ToString();
    // RVA: 0x7ec9f0 VA: 0x1807ec9f0 Token: 0x6000341 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x6000342 Flags: 0x896
    bool& op_Inequality(ClearError left, ClearError right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x6000343 Flags: 0x896
    bool& op_Equality(ClearError left, ClearError right);
    // RVA: 0xe80b30 VA: 0x180e80b30 Token: 0x6000344 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe80aa0 VA: 0x180e80aa0 Token: 0x6000345 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000346 Flags: 0xe6
    bool& Equals(RawResponse other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x6000347 Flags: 0x1c6
    bool& Equals(ClearError other);
    // RVA: 0xe80c30 VA: 0x180e80c30 Token: 0x6000348 Flags: 0xc6
    RawResponse <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000349 Flags: 0x1884
    void& .ctor(ClearError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600034a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30590 Token: 0x200008b
class .Result : RawResponse {
    Framework.Core.BinaryStream.IBinaryReadStream <Stream>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x600034b Flags: 0x1886
    void& .ctor(Framework.Core.BinaryStream.IBinaryReadStream Stream);
    // RVA: 0xe8c790 VA: 0x180e8c790 Token: 0x600034c Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600034d Flags: 0x886
    Framework.Core.BinaryStream.IBinaryReadStream get_Stream();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x600034e Flags: 0x886
    void& set_Stream(Framework.Core.BinaryStream.IBinaryReadStream value);
    // RVA: 0xe8c630 VA: 0x180e8c630 Token: 0x600034f Flags: 0xc6
    string ToString();
    // RVA: 0xe8c5b0 VA: 0x180e8c5b0 Token: 0x6000350 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x6000351 Flags: 0x896
    bool& op_Inequality(Result left, Result right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x6000352 Flags: 0x896
    bool& op_Equality(Result left, Result right);
    // RVA: 0xe8c530 VA: 0x180e8c530 Token: 0x6000353 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe8c390 VA: 0x180e8c390 Token: 0x6000354 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000355 Flags: 0xe6
    bool& Equals(RawResponse other);
    // RVA: 0xe8c420 VA: 0x180e8c420 Token: 0x6000356 Flags: 0x1c6
    bool& Equals(Result other);
    // RVA: 0xe8c720 VA: 0x180e8c720 Token: 0x6000357 Flags: 0xc6
    RawResponse <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000358 Flags: 0x1884
    void& .ctor(Result original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000359 Flags: 0x86
    void& Deconstruct(Framework.Core.BinaryStream.IBinaryReadStream Stream);
}

// TypeDefIndex: 30591 Token: 0x2000088
class .RawResponse : object {
    // RVA: 0xe8bea0 VA: 0x180e8bea0 Token: 0x6000328 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0xe8bdb0 VA: 0x180e8bdb0 Token: 0x6000329 Flags: 0xc6
    string ToString();
    // RVA: 0x7ec9f0 VA: 0x1807ec9f0 Token: 0x600032a Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x600032b Flags: 0x896
    bool& op_Inequality(RawResponse left, RawResponse right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x600032c Flags: 0x896
    bool& op_Equality(RawResponse left, RawResponse right);
    // RVA: 0xe8bd30 VA: 0x180e8bd30 Token: 0x600032d Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe8bca0 VA: 0x180e8bca0 Token: 0x600032e Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x908e80 VA: 0x180908e80 Token: 0x600032f Flags: 0x1c6
    bool& Equals(RawResponse other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000330 Flags: 0x5c6
    RawResponse <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000331 Flags: 0x1884
    void& .ctor(RawResponse original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000332 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 30592 Token: 0x200008c
class .<WaitResponse>d__7`1 : System.ValueType {
    int& <>1__state; // 0x0
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x0
    ClientCore.Models.DelayedResponsesModel.DelayedResponsesModel <>4__this; // 0x0
    int& requestId; // 0x0
    Framework.Rpc.Serializer.ISerializer`1<...> serializer; // 0x0
    object <>u__1; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x600035a Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x0 VA: 0x0 Token: 0x600035b Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30593 Token: 0x2000086
class ClientCore.Models.DelayedResponsesModel.DelayedResponsesModel : object {
    long& _responseTimeout; // 0x0
    RawResponse _timeout; // 0x10
    RawResponse _clear; // 0x18
    Framework.Core.Now.INow _now; // 0x20
    System.Collections.Generic.Dictionary`2<...> _requests; // 0x28
    Models.Utils.LinkedQueue.ILinkedQueue`1<...> _linkedQueue; // 0x30
    // RVA: 0xe84140 VA: 0x180e84140 Token: 0x600031c Flags: 0x1886
    void& .ctor(Framework.Core.Now.INow now);
    // RVA: 0x0 VA: 0x0 Token: 0x600031d Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> WaitResponse(int& requestId, Framework.Rpc.Serializer.ISerializer`1<...> serializer);
    // RVA: 0xe83ff0 VA: 0x180e83ff0 Token: 0x600031e Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> WaitResponse(int& requestId);
    // RVA: 0x0 VA: 0x0 Token: 0x600031f Flags: 0x81
    ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> ParseRawResponse(Framework.Core.BinaryStream.IBinaryReadStream stream, Framework.Rpc.Serializer.ISerializer`1<...> serializer);
    // RVA: 0xe83f00 VA: 0x180e83f00 Token: 0x6000320 Flags: 0x1e6
    void& Update();
    // RVA: 0xe83c20 VA: 0x180e83c20 Token: 0x6000321 Flags: 0x1e6
    void& ResponseReceived(int& requestId, Framework.Core.BinaryStream.IBinaryReadStream stream);
    // RVA: 0xe83a70 VA: 0x180e83a70 Token: 0x6000322 Flags: 0x1e6
    void& Clear();
    // RVA: 0xe83dd0 VA: 0x180e83dd0 Token: 0x6000323 Flags: 0x81
    void& Response(RequestWithDelayedResponse requestWithDelayedResponse, RawResponse response);
}

// TypeDefIndex: 30594 Token: 0x200008d
class ClientCore.Models.DelayedResponsesModel.IDelayedResponsesModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600035c Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> WaitResponse(int& requestId, Framework.Rpc.Serializer.ISerializer`1<...> serializer);
    // RVA: 0x0 VA: 0x0 Token: 0x600035d Flags: 0x5c6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x600035e Flags: 0x5c6
    void& ResponseReceived(int& requestId, Framework.Core.BinaryStream.IBinaryReadStream stream);
    // RVA: 0x0 VA: 0x0 Token: 0x600035f Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30595 Token: 0x200008f
class .TimeoutError : ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> {
    // RVA: 0x0 VA: 0x0 Token: 0x600036b Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x0 VA: 0x0 Token: 0x600036c Flags: 0xc6
    string ToString();
    // RVA: 0x0 VA: 0x0 Token: 0x600036d Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x0 VA: 0x0 Token: 0x600036e Flags: 0x896
    bool& op_Inequality(TimeoutError<...> left, TimeoutError<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x600036f Flags: 0x896
    bool& op_Equality(TimeoutError<...> left, TimeoutError<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000370 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x6000371 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x0 VA: 0x0 Token: 0x6000372 Flags: 0xe6
    bool& Equals(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000373 Flags: 0x1c6
    bool& Equals(TimeoutError<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000374 Flags: 0xc6
    ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> <Clone>$();
    // RVA: 0x0 VA: 0x0 Token: 0x6000375 Flags: 0x1884
    void& .ctor(TimeoutError<...> original);
    // RVA: 0x0 VA: 0x0 Token: 0x6000376 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30596 Token: 0x2000090
class .ParseError : ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> {
    // RVA: 0x0 VA: 0x0 Token: 0x6000377 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x0 VA: 0x0 Token: 0x6000378 Flags: 0xc6
    string ToString();
    // RVA: 0x0 VA: 0x0 Token: 0x6000379 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x0 VA: 0x0 Token: 0x600037a Flags: 0x896
    bool& op_Inequality(ParseError<...> left, ParseError<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x600037b Flags: 0x896
    bool& op_Equality(ParseError<...> left, ParseError<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x600037c Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x600037d Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x0 VA: 0x0 Token: 0x600037e Flags: 0xe6
    bool& Equals(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x600037f Flags: 0x1c6
    bool& Equals(ParseError<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000380 Flags: 0xc6
    ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> <Clone>$();
    // RVA: 0x0 VA: 0x0 Token: 0x6000381 Flags: 0x1884
    void& .ctor(ParseError<...> original);
    // RVA: 0x0 VA: 0x0 Token: 0x6000382 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30597 Token: 0x2000091
class .ClearError : ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> {
    // RVA: 0x0 VA: 0x0 Token: 0x6000383 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x0 VA: 0x0 Token: 0x6000384 Flags: 0xc6
    string ToString();
    // RVA: 0x0 VA: 0x0 Token: 0x6000385 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x0 VA: 0x0 Token: 0x6000386 Flags: 0x896
    bool& op_Inequality(ClearError<...> left, ClearError<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000387 Flags: 0x896
    bool& op_Equality(ClearError<...> left, ClearError<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000388 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x6000389 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x0 VA: 0x0 Token: 0x600038a Flags: 0xe6
    bool& Equals(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x600038b Flags: 0x1c6
    bool& Equals(ClearError<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x600038c Flags: 0xc6
    ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> <Clone>$();
    // RVA: 0x0 VA: 0x0 Token: 0x600038d Flags: 0x1884
    void& .ctor(ClearError<...> original);
    // RVA: 0x0 VA: 0x0 Token: 0x600038e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30598 Token: 0x2000092
class .Result : ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> {
    T6347 <Value>k__BackingField; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x600038f Flags: 0x1886
    void& .ctor(T6347 Value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000390 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x0 VA: 0x0 Token: 0x6000391 Flags: 0x886
    T6347 get_Value();
    // RVA: 0x0 VA: 0x0 Token: 0x6000392 Flags: 0x886
    void& set_Value(T6347 value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000393 Flags: 0xc6
    string ToString();
    // RVA: 0x0 VA: 0x0 Token: 0x6000394 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x0 VA: 0x0 Token: 0x6000395 Flags: 0x896
    bool& op_Inequality(Result<...> left, Result<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000396 Flags: 0x896
    bool& op_Equality(Result<...> left, Result<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000397 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x6000398 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x0 VA: 0x0 Token: 0x6000399 Flags: 0xe6
    bool& Equals(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x600039a Flags: 0x1c6
    bool& Equals(Result<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x600039b Flags: 0xc6
    ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> <Clone>$();
    // RVA: 0x0 VA: 0x0 Token: 0x600039c Flags: 0x1884
    void& .ctor(Result<...> original);
    // RVA: 0x0 VA: 0x0 Token: 0x600039d Flags: 0x86
    void& Deconstruct(T6347 Value);
}

// TypeDefIndex: 30599 Token: 0x200008e
class ClientCore.Models.DelayedResponsesModel.DelayedResponse`1 : object {
    // RVA: 0x0 VA: 0x0 Token: 0x6000360 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x0 VA: 0x0 Token: 0x6000361 Flags: 0xc6
    string ToString();
    // RVA: 0x0 VA: 0x0 Token: 0x6000362 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x0 VA: 0x0 Token: 0x6000363 Flags: 0x896
    bool& op_Inequality(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> left, ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000364 Flags: 0x896
    bool& op_Equality(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> left, ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> right);
    // RVA: 0x0 VA: 0x0 Token: 0x6000365 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x0 VA: 0x0 Token: 0x6000366 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x0 VA: 0x0 Token: 0x6000367 Flags: 0x1c6
    bool& Equals(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000368 Flags: 0x5c6
    ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> <Clone>$();
    // RVA: 0x0 VA: 0x0 Token: 0x6000369 Flags: 0x1884
    void& .ctor(ClientCore.Models.DelayedResponsesModel.DelayedResponse`1<...> original);
    // RVA: 0x0 VA: 0x0 Token: 0x600036a Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 30600 Token: 0x2000093
class ClientCore.Models.CheatModel.CheatModel : object {
    bool& <IsEnabled>k__BackingField; // 0x10
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x600039e Flags: 0x9e6
    bool& get_IsEnabled();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x600039f Flags: 0x9e6
    void& set_IsEnabled(bool& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60003a0 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30601 Token: 0x2000094
class ClientCore.Models.CheatModel.ICheatModel {
    // RVA: 0x0 VA: 0x0 Token: 0x60003a1 Flags: 0xdc6
    bool& get_IsEnabled();
    // RVA: 0x0 VA: 0x0 Token: 0x60003a2 Flags: 0xdc6
    void& set_IsEnabled(bool& value);
}

// TypeDefIndex: 30602 Token: 0x2000095
class ClientCore.Models.BattleEntityDataModels.BattleEntityDataModels : object {
    System.Collections.Generic.Dictionary`2<...> _dataModels; // 0x10
    // RVA: 0xe7f8f0 VA: 0x180e7f8f0 Token: 0x60003a3 Flags: 0x9e6
    KeyCollection<...> get_Keys();
    // RVA: 0xe7f940 VA: 0x180e7f940 Token: 0x60003a4 Flags: 0x9e6
    ValueCollection<...> get_Values();
    // RVA: 0xe7f670 VA: 0x180e7f670 Token: 0x60003a5 Flags: 0x1e6
    void& Add(int& id, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0xe7f740 VA: 0x180e7f740 Token: 0x60003a6 Flags: 0x1e6
    void& Remove(int& id);
    // RVA: 0xe7f6e0 VA: 0x180e7f6e0 Token: 0x60003a7 Flags: 0x1e6
    bool& Contains(int& id);
    // RVA: 0xe7f7a0 VA: 0x180e7f7a0 Token: 0x60003a8 Flags: 0x1e6
    bool& TryGet(int& id, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0xe7f890 VA: 0x180e7f890 Token: 0x60003a9 Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_Item(int& id);
    // RVA: 0xe7f810 VA: 0x180e7f810 Token: 0x60003aa Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30603 Token: 0x2000096
class ClientCore.Models.BattleEntityDataModels.IBattleEntityDataModels {
    // RVA: 0x0 VA: 0x0 Token: 0x60003ab Flags: 0xdc6
    KeyCollection<...> get_Keys();
    // RVA: 0x0 VA: 0x0 Token: 0x60003ac Flags: 0xdc6
    ValueCollection<...> get_Values();
    // RVA: 0x0 VA: 0x0 Token: 0x60003ad Flags: 0x5c6
    void& Add(int& id, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0x0 VA: 0x0 Token: 0x60003ae Flags: 0x5c6
    void& Remove(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60003af Flags: 0x5c6
    bool& Contains(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x60003b0 Flags: 0x5c6
    bool& TryGet(int& id, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0x0 VA: 0x0 Token: 0x60003b1 Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_Item(int& id);
}

// TypeDefIndex: 30604 Token: 0x2000098
class .NoResponse : ClientCore.Http.HttpFail {
    string <Message>k__BackingField; // 0x18
    // RVA: 0xe887b0 VA: 0x180e887b0 Token: 0x60003c1 Flags: 0x1886
    void& .ctor(string Url, string Message);
    // RVA: 0xe88800 VA: 0x180e88800 Token: 0x60003c2 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60003c3 Flags: 0x886
    string get_Message();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60003c4 Flags: 0x886
    void& set_Message(string value);
    // RVA: 0xe886d0 VA: 0x180e886d0 Token: 0x60003c5 Flags: 0xc6
    string ToString();
    // RVA: 0xe88600 VA: 0x180e88600 Token: 0x60003c6 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0xe88870 VA: 0x180e88870 Token: 0x60003c7 Flags: 0x896
    bool& op_Inequality(NoResponse left, NoResponse right);
    // RVA: 0xe88850 VA: 0x180e88850 Token: 0x60003c8 Flags: 0x896
    bool& op_Equality(NoResponse left, NoResponse right);
    // RVA: 0xe88580 VA: 0x180e88580 Token: 0x60003c9 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe883f0 VA: 0x180e883f0 Token: 0x60003ca Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60003cb Flags: 0xe6
    bool& Equals(ClientCore.Http.HttpFail other);
    // RVA: 0xe884e0 VA: 0x180e884e0 Token: 0x60003cc Flags: 0x1e6
    bool& Equals(NoResponse other);
    // RVA: 0xe88730 VA: 0x180e88730 Token: 0x60003cd Flags: 0xc6
    ClientCore.Http.HttpFail <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x60003ce Flags: 0x1881
    void& .ctor(NoResponse original);
    // RVA: 0x90a0a0 VA: 0x18090a0a0 Token: 0x60003cf Flags: 0x86
    void& Deconstruct(string Url, string Message);
}

// TypeDefIndex: 30605 Token: 0x2000099
class .UnexpectedStatus : ClientCore.Http.HttpFail {
    int& <StatusCode>k__BackingField; // 0x18
    string <Content>k__BackingField; // 0x20
    // RVA: 0xe91430 VA: 0x180e91430 Token: 0x60003d0 Flags: 0x1886
    void& .ctor(string Url, int& StatusCode, string Content);
    // RVA: 0xe91480 VA: 0x180e91480 Token: 0x60003d1 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ab140 VA: 0x1807ab140 Token: 0x60003d2 Flags: 0x886
    int& get_StatusCode();
    // RVA: 0x7ab180 VA: 0x1807ab180 Token: 0x60003d3 Flags: 0x886
    void& set_StatusCode(int& value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60003d4 Flags: 0x886
    string get_Content();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60003d5 Flags: 0x886
    void& set_Content(string value);
    // RVA: 0xe91290 VA: 0x180e91290 Token: 0x60003d6 Flags: 0x1886
    void& .ctor(string url, Framework.Http.HttpTransport.HttpResponse response);
    // RVA: 0xe91190 VA: 0x180e91190 Token: 0x60003d7 Flags: 0xc6
    string ToString();
    // RVA: 0xe91070 VA: 0x180e91070 Token: 0x60003d8 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0xe914f0 VA: 0x180e914f0 Token: 0x60003d9 Flags: 0x896
    bool& op_Inequality(UnexpectedStatus left, UnexpectedStatus right);
    // RVA: 0xe914d0 VA: 0x180e914d0 Token: 0x60003da Flags: 0x896
    bool& op_Equality(UnexpectedStatus left, UnexpectedStatus right);
    // RVA: 0xe90fa0 VA: 0x180e90fa0 Token: 0x60003db Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe90e50 VA: 0x180e90e50 Token: 0x60003dc Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60003dd Flags: 0xe6
    bool& Equals(ClientCore.Http.HttpFail other);
    // RVA: 0xe90eb0 VA: 0x180e90eb0 Token: 0x60003de Flags: 0x1e6
    bool& Equals(UnexpectedStatus other);
    // RVA: 0xe91200 VA: 0x180e91200 Token: 0x60003df Flags: 0xc6
    ClientCore.Http.HttpFail <Clone>$();
    // RVA: 0xe913d0 VA: 0x180e913d0 Token: 0x60003e0 Flags: 0x1881
    void& .ctor(UnexpectedStatus original);
    // RVA: 0xe90e00 VA: 0x180e90e00 Token: 0x60003e1 Flags: 0x86
    void& Deconstruct(string Url, int StatusCode, string Content);
}

// TypeDefIndex: 30606 Token: 0x2000097
class ClientCore.Http.HttpFail : object {
    string <Url>k__BackingField; // 0x10
    int& _maxContentBytes; // 0x0
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60003b2 Flags: 0x1884
    void& .ctor(string Url);
    // RVA: 0xe85aa0 VA: 0x180e85aa0 Token: 0x60003b3 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60003b4 Flags: 0x886
    string get_Url();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60003b5 Flags: 0x886
    void& set_Url(string value);
    // RVA: 0xe858c0 VA: 0x180e858c0 Token: 0x60003b6 Flags: 0x91
    string ReadContent(byte[] data);
    // RVA: 0xe859b0 VA: 0x180e859b0 Token: 0x60003b7 Flags: 0xc6
    string ToString();
    // RVA: 0xe85850 VA: 0x180e85850 Token: 0x60003b8 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x60003b9 Flags: 0x896
    bool& op_Inequality(ClientCore.Http.HttpFail left, ClientCore.Http.HttpFail right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x60003ba Flags: 0x896
    bool& op_Equality(ClientCore.Http.HttpFail left, ClientCore.Http.HttpFail right);
    // RVA: 0xe85780 VA: 0x180e85780 Token: 0x60003bb Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe856f0 VA: 0x180e856f0 Token: 0x60003bc Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe855e0 VA: 0x180e855e0 Token: 0x60003bd Flags: 0x1c6
    bool& Equals(ClientCore.Http.HttpFail other);
    // RVA: 0x0 VA: 0x0 Token: 0x60003be Flags: 0x5c6
    ClientCore.Http.HttpFail <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60003bf Flags: 0x1884
    void& .ctor(ClientCore.Http.HttpFail original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60003c0 Flags: 0x86
    void& Deconstruct(string Url);
}

// TypeDefIndex: 30607 Token: 0x200009a
class ClientCore.Ghl.GameResponse : object {
    string <Uid>k__BackingField; // 0x10
    string <Token>k__BackingField; // 0x18
    string <Host>k__BackingField; // 0x20
    ushort& <Port>k__BackingField; // 0x28
    // RVA: 0xe84fe0 VA: 0x180e84fe0 Token: 0x60003e2 Flags: 0x1886
    void& .ctor(string Uid, string Token, string Host, ushort& Port);
    // RVA: 0xe85050 VA: 0x180e85050 Token: 0x60003e3 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60003e4 Flags: 0x886
    string get_Uid();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60003e5 Flags: 0x886
    void& set_Uid(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60003e6 Flags: 0x886
    string get_Token();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60003e7 Flags: 0x886
    void& set_Token(string value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60003e8 Flags: 0x886
    string get_Host();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60003e9 Flags: 0x886
    void& set_Host(string value);
    // RVA: 0xe850a0 VA: 0x180e850a0 Token: 0x60003ea Flags: 0x886
    ushort& get_Port();
    // RVA: 0xe850b0 VA: 0x180e850b0 Token: 0x60003eb Flags: 0x886
    void& set_Port(ushort& value);
    // RVA: 0xe84de0 VA: 0x180e84de0 Token: 0x60003ec Flags: 0xc6
    string ToString();
    // RVA: 0xe84cc0 VA: 0x180e84cc0 Token: 0x60003ed Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x60003ee Flags: 0x896
    bool& op_Inequality(ClientCore.Ghl.GameResponse left, ClientCore.Ghl.GameResponse right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x60003ef Flags: 0x896
    bool& op_Equality(ClientCore.Ghl.GameResponse left, ClientCore.Ghl.GameResponse right);
    // RVA: 0xe84b20 VA: 0x180e84b20 Token: 0x60003f0 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe848d0 VA: 0x180e848d0 Token: 0x60003f1 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe84960 VA: 0x180e84960 Token: 0x60003f2 Flags: 0x1c6
    bool& Equals(ClientCore.Ghl.GameResponse other);
    // RVA: 0xe84ed0 VA: 0x180e84ed0 Token: 0x60003f3 Flags: 0x1c6
    ClientCore.Ghl.GameResponse <Clone>$();
    // RVA: 0xe84f70 VA: 0x180e84f70 Token: 0x60003f4 Flags: 0x1884
    void& .ctor(ClientCore.Ghl.GameResponse original);
    // RVA: 0xe84860 VA: 0x180e84860 Token: 0x60003f5 Flags: 0x86
    void& Deconstruct(string Uid, string Token, string Host, ushort Port);
}

// TypeDefIndex: 30608 Token: 0x200009b
class ClientCore.Ghl.LoginResponse : object {
    string <AuthToken>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60003f6 Flags: 0x1886
    void& .ctor(string AuthToken);
    // RVA: 0xe883a0 VA: 0x180e883a0 Token: 0x60003f7 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60003f8 Flags: 0x886
    string get_AuthToken();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60003f9 Flags: 0x886
    void& set_AuthToken(string value);
    // RVA: 0xe88240 VA: 0x180e88240 Token: 0x60003fa Flags: 0xc6
    string ToString();
    // RVA: 0xe881d0 VA: 0x180e881d0 Token: 0x60003fb Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x60003fc Flags: 0x896
    bool& op_Inequality(ClientCore.Ghl.LoginResponse left, ClientCore.Ghl.LoginResponse right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x60003fd Flags: 0x896
    bool& op_Equality(ClientCore.Ghl.LoginResponse left, ClientCore.Ghl.LoginResponse right);
    // RVA: 0xe88100 VA: 0x180e88100 Token: 0x60003fe Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe88070 VA: 0x180e88070 Token: 0x60003ff Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe87f60 VA: 0x180e87f60 Token: 0x6000400 Flags: 0x1c6
    bool& Equals(ClientCore.Ghl.LoginResponse other);
    // RVA: 0xe88330 VA: 0x180e88330 Token: 0x6000401 Flags: 0x1c6
    ClientCore.Ghl.LoginResponse <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000402 Flags: 0x1884
    void& .ctor(ClientCore.Ghl.LoginResponse original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000403 Flags: 0x86
    void& Deconstruct(string AuthToken);
}

// TypeDefIndex: 30609 Token: 0x200009d
class .<Game>d__3 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    ClientCore.GhApiClient.GhApiClient <>4__this; // 0x20
    string authToken; // 0x28
    string <url>5__2; // 0x30
    object <>u__1; // 0x38
    // RVA: 0xe8cda0 VA: 0x180e8cda0 Token: 0x600040b Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xe8d4b0 VA: 0x180e8d4b0 Token: 0x600040c Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30610 Token: 0x200009e
class .<LoginSteam>d__5 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    ClientCore.GhApiClient.GhApiClient <>4__this; // 0x20
    string ticket; // 0x28
    string <url>5__2; // 0x30
    object <>u__1; // 0x38
    // RVA: 0xe8d510 VA: 0x180e8d510 Token: 0x600040d Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xe8db70 VA: 0x180e8db70 Token: 0x600040e Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30611 Token: 0x200009f
class .<LoginTest>d__4 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    ClientCore.GhApiClient.GhApiClient <>4__this; // 0x20
    string uid; // 0x28
    string <url>5__2; // 0x30
    object <>u__1; // 0x38
    // RVA: 0xe8dbd0 VA: 0x180e8dbd0 Token: 0x600040f Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xe8e230 VA: 0x180e8e230 Token: 0x6000410 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30612 Token: 0x200009c
class ClientCore.GhApiClient.GhApiClient : object {
    Framework.Http.HttpTransport.IHttpTransport _transport; // 0x10
    ClientCore.UrlSelectors.IUrlSelector _urlSelector; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x6000404 Flags: 0x1886
    void& .ctor(Framework.Http.HttpTransport.IHttpTransport transport, ClientCore.UrlSelectors.IUrlSelector urlSelector);
    // RVA: 0xe852a0 VA: 0x180e852a0 Token: 0x6000405 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Game(string authToken);
    // RVA: 0xe85500 VA: 0x180e85500 Token: 0x6000406 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> LoginTest(string uid);
    // RVA: 0xe85420 VA: 0x180e85420 Token: 0x6000407 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> LoginSteam(string ticket);
    // RVA: 0xe850c0 VA: 0x180e850c0 Token: 0x6000408 Flags: 0x91
    System.Uri BuildUri(string url, string path, System.ValueTuple`2<...>[] arguments);
    // RVA: 0xe85200 VA: 0x180e85200 Token: 0x6000409 Flags: 0x81
    Framework.Core.Either.IEither`2<...> GameFailed(ClientCore.Http.HttpFail httpFail);
    // RVA: 0xe85380 VA: 0x180e85380 Token: 0x600040a Flags: 0x81
    Framework.Core.Either.IEither`2<...> LoginFailed(ClientCore.Http.HttpFail httpFail);
}

// TypeDefIndex: 30613 Token: 0x20000a0
class ClientCore.GhApiClient.IGhApiClient {
    // RVA: 0x0 VA: 0x0 Token: 0x6000411 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Game(string authToken);
    // RVA: 0x0 VA: 0x0 Token: 0x6000412 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> LoginTest(string uid);
    // RVA: 0x0 VA: 0x0 Token: 0x6000413 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> LoginSteam(string ticket);
}

// TypeDefIndex: 30614 Token: 0x20000a1
class ClientCore.Extensions.CharactersRuntimeModelsExtensions : object {
    // RVA: 0xe80880 VA: 0x180e80880 Token: 0x6000414 Flags: 0x96
    void& UpdateCharacterByVehicleSeat(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel, System.Numerics.Vector3& seatWorldPosition, System.Numerics.Quaternion& seatWorldOrientation);
    // RVA: 0xe806d0 VA: 0x180e806d0 Token: 0x6000415 Flags: 0x96
    void& UpdateCharacterByReplicatedData(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel);
    // RVA: 0xe80590 VA: 0x180e80590 Token: 0x6000416 Flags: 0x91
    void& SetPositionAndOrientation(System.Numerics.Vector3 position, float& rx, float& ry, float& rz, Models.Models.TransformModel.ITransformModel transform);
    // RVA: 0xe804a0 VA: 0x180e804a0 Token: 0x6000417 Flags: 0x91
    void& SetLookDirection(System.Numerics.Vector3 value, Models.Models.LookDirection.LookDirectionModel lookDirection);
    // RVA: 0xe808f0 VA: 0x180e808f0 Token: 0x6000418 Flags: 0x96
    void& UpdateCharacterEmotionByReplicatedData(Models.Models.BattleCharacter.BattleCharacterModel battleCharacterModel, Models.Models.Content.ContentCacheModel contentCacheModel);
}

// TypeDefIndex: 30615 Token: 0x20000a2
class ClientCore.DebugShots.IncomingDebugShotsModel.IIncomingDebugShotsModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000419 Flags: 0x5c6
    void& Add(Models.Models.ShotDebugInfoModel.ShotDebugInfo shotDebugInfo);
    // RVA: 0x0 VA: 0x0 Token: 0x600041a Flags: 0x5c6
    System.Collections.Generic.IEnumerable`1<...> Get();
    // RVA: 0x0 VA: 0x0 Token: 0x600041b Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30616 Token: 0x20000a3
class ClientCore.DebugShots.IncomingDebugShotsModel.IncomingDebugShotsModel : object {
    System.Collections.Generic.List`1<...> _shots; // 0x10
    // RVA: 0xe85af0 VA: 0x180e85af0 Token: 0x600041c Flags: 0x1e6
    void& Add(Models.Models.ShotDebugInfoModel.ShotDebugInfo shotDebugInfo);
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600041d Flags: 0x1e6
    System.Collections.Generic.IEnumerable`1<...> Get();
    // RVA: 0xe85ba0 VA: 0x180e85ba0 Token: 0x600041e Flags: 0x1e6
    void& Clear();
    // RVA: 0xe85c00 VA: 0x180e85c00 Token: 0x600041f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30617 Token: 0x20000a4
class ClientCore.DataUpdatesModel.DataUpdatesModel : object {
    System.Collections.Generic.Dictionary`2<...> _items; // 0x10
    // RVA: 0xe835a0 VA: 0x180e835a0 Token: 0x6000420 Flags: 0x1e6
    ClientCore.DataUpdates.IDataUpdates Get(int& id);
    // RVA: 0xe836d0 VA: 0x180e836d0 Token: 0x6000421 Flags: 0x1e6
    void& Remove(int& id);
    // RVA: 0xe83730 VA: 0x180e83730 Token: 0x6000422 Flags: 0x1e6
    bool& TryGet(int& id, ClientCore.DataUpdates.IDataUpdates dataUpdates);
    // RVA: 0xe83500 VA: 0x180e83500 Token: 0x6000423 Flags: 0x1e6
    System.Collections.Generic.IEnumerator`1<...> GetEnumerator();
    // RVA: 0xe83500 VA: 0x180e83500 Token: 0x6000424 Flags: 0x1e1
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator();
    // RVA: 0xe837a0 VA: 0x180e837a0 Token: 0x6000425 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30618 Token: 0x20000a5
class ClientCore.DataUpdatesModel.IDataUpdatesModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000426 Flags: 0x5c6
    ClientCore.DataUpdates.IDataUpdates Get(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000427 Flags: 0x5c6
    void& Remove(int& id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000428 Flags: 0x5c6
    bool& TryGet(int& id, ClientCore.DataUpdates.IDataUpdates dataUpdates);
}

// TypeDefIndex: 30619 Token: 0x20000a6
class ClientCore.DataUpdates.DataUpdates : object {
    System.Collections.Generic.Queue`1<...> _dataUpdates; // 0x10
    // RVA: 0xe83820 VA: 0x180e83820 Token: 0x6000429 Flags: 0x1e6
    void& Add(long& tickIndex, ClientCore.DataUpdate.IDataUpdate dataUpdate);
    // RVA: 0xe838c0 VA: 0x180e838c0 Token: 0x600042a Flags: 0x1e6
    void& Apply(Framework.Replication.Data.IData data, long& tickIndex);
    // RVA: 0xe839a0 VA: 0x180e839a0 Token: 0x600042b Flags: 0x1e6
    void& Clear();
    // RVA: 0xe839f0 VA: 0x180e839f0 Token: 0x600042c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30620 Token: 0x20000a7
class ClientCore.DataUpdates.IDataUpdates {
    // RVA: 0x0 VA: 0x0 Token: 0x600042d Flags: 0x5c6
    void& Add(long& tickIndex, ClientCore.DataUpdate.IDataUpdate dataUpdate);
    // RVA: 0x0 VA: 0x0 Token: 0x600042e Flags: 0x5c6
    void& Apply(Framework.Replication.Data.IData data, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x600042f Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30621 Token: 0x20000a8
class ClientCore.DataUpdate.DataUpdate : object {
    Framework.Core.BinaryStream.IBinaryReadStream _stream; // 0x10
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _serializer; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x6000430 Flags: 0x1886
    void& .ctor(Framework.Core.BinaryStream.IBinaryReadStream stream, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer serializer);
    // RVA: 0xe834a0 VA: 0x180e834a0 Token: 0x6000431 Flags: 0x1e6
    void& Apply(Framework.Replication.Data.IData data);
}

// TypeDefIndex: 30622 Token: 0x20000a9
class ClientCore.DataUpdate.IDataUpdate {
    // RVA: 0x0 VA: 0x0 Token: 0x6000432 Flags: 0x5c6
    void& Apply(Framework.Replication.Data.IData data);
}

// TypeDefIndex: 30623 Token: 0x20000aa
class ClientCore.DataTickModel.DataTickModel : object {
    long& <LastUpdateTickIndex>k__BackingField; // 0x10
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000433 Flags: 0x9e6
    long& get_LastUpdateTickIndex();
    // RVA: 0x8bfd60 VA: 0x1808bfd60 Token: 0x6000434 Flags: 0x886
    void& set_LastUpdateTickIndex(long& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000435 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30624 Token: 0x20000ab
class ClientCore.DataTickModel.IDataTickModel {
    // RVA: 0x0 VA: 0x0 Token: 0x6000436 Flags: 0xdc6
    long& get_LastUpdateTickIndex();
}

// TypeDefIndex: 30625 Token: 0x20000ac
class ClientCore.DataModels.DataModels : object {
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _fromSerializer; // 0x10
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _updateSerializer; // 0x18
    Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer _writeSerializer; // 0x20
    Framework.Core.BinaryStream.IPooledBinaryWriteStream _writeStream; // 0x28
    ClientCore.Models.BattleEntityDataModels.IBattleEntityDataModels <BattleEntityDataModels>k__BackingField; // 0x30
    ClientCore.DataModel.IDataModel <WorldDataModel>k__BackingField; // 0x38
    ClientCore.DataModel.IDataModel <PlayerBattleDataModel>k__BackingField; // 0x40
    ClientCore.DataModel.IDataModel <PlayerCharacterDataModel>k__BackingField; // 0x48
    ClientCore.DataModel.IDataModel <PlayerPartyDataModel>k__BackingField; // 0x50
    Dictionary`2<...> <RoleDataModels>k__BackingField; // 0x58
    ClientCore.DataModel.IDataModel <WorldSettingsOverrideDataModel>k__BackingField; // 0x60
    ClientCore.DataModel.IDataModel <ShooterDataModel>k__BackingField; // 0x68
    ClientCore.DataModel.IDataModel <SettlementDataModel>k__BackingField; // 0x70
    ClientCore.DataModel.IDataModel <ClanBattleDataModel>k__BackingField; // 0x78
    ClientCore.DataModel.IDataModel <ClanBattleTeamPositionsDataModel>k__BackingField; // 0x80
    // RVA: 0xe82b90 VA: 0x180e82b90 Token: 0x6000437 Flags: 0x1886
    void& .ctor(Models.Models.BattleData.IBattleData battleData, Framework.Replication.Data.IData playerBattleData, Framework.Replication.Data.IData playerCharacterData, Framework.Replication.Data.IData playerPartyData, Framework.Replication.Data.IData clanBattleTeamPositionsData);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000438 Flags: 0x9e6
    ClientCore.Models.BattleEntityDataModels.IBattleEntityDataModels get_BattleEntityDataModels();
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000439 Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_WorldDataModel();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600043a Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_PlayerBattleDataModel();
    // RVA: 0x841560 VA: 0x180841560 Token: 0x600043b Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_PlayerCharacterDataModel();
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x600043c Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_PlayerPartyDataModel();
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x600043d Flags: 0x9e6
    Dictionary`2<...> get_RoleDataModels();
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x600043e Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_WorldSettingsOverrideDataModel();
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x600043f Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_ShooterDataModel();
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x6000440 Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_SettlementDataModel();
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000441 Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_ClanBattleDataModel();
    // RVA: 0x925800 VA: 0x180925800 Token: 0x6000442 Flags: 0x9e6
    ClientCore.DataModel.IDataModel get_ClanBattleTeamPositionsDataModel();
    // RVA: 0xe82ae0 VA: 0x180e82ae0 Token: 0x6000443 Flags: 0x81
    ClientCore.DataModel.IDataModel BuildDataModel(bool& isPredictable, Framework.Replication.Data.IData data);
}

// TypeDefIndex: 30626 Token: 0x20000ad
class ClientCore.DataModels.IDataModels {
    // RVA: 0x0 VA: 0x0 Token: 0x6000444 Flags: 0xdc6
    ClientCore.Models.BattleEntityDataModels.IBattleEntityDataModels get_BattleEntityDataModels();
    // RVA: 0x0 VA: 0x0 Token: 0x6000445 Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_WorldDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x6000446 Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_PlayerBattleDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x6000447 Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_PlayerCharacterDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x6000448 Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_PlayerPartyDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x6000449 Flags: 0xdc6
    Dictionary`2<...> get_RoleDataModels();
    // RVA: 0x0 VA: 0x0 Token: 0x600044a Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_WorldSettingsOverrideDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x600044b Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_ShooterDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x600044c Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_SettlementDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x600044d Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_ClanBattleDataModel();
    // RVA: 0x0 VA: 0x0 Token: 0x600044e Flags: 0xdc6
    ClientCore.DataModel.IDataModel get_ClanBattleTeamPositionsDataModel();
}

// TypeDefIndex: 30627 Token: 0x20000ae
class ClientCore.DataModel.DataModel : object {
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _fromSerializer; // 0x10
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _updateSerializer; // 0x18
    bool& _isSimulatedData; // 0x20
    ClientCore.DataTickModel.DataTickModel _dataTickModel; // 0x28
    bool& _isUpdatedAfterLastBackup; // 0x30
    Framework.Replication.Data.IData <Data>k__BackingField; // 0x38
    ClientCore.DataBackups.IDataBackups <DataBackups>k__BackingField; // 0x40
    bool& <IsPredictable>k__BackingField; // 0x48
    // RVA: 0xe82870 VA: 0x180e82870 Token: 0x600044f Flags: 0x1886
    void& .ctor(Framework.Replication.Data.IData data, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer fromSerializer, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer updateSerializer, Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer writeSerializer, Framework.Core.BinaryStream.IPooledBinaryWriteStream writeStream, bool& isPredictable);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000450 Flags: 0x9e6
    Framework.Replication.Data.IData get_Data();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000451 Flags: 0x9e6
    ClientCore.DataBackups.IDataBackups get_DataBackups();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000452 Flags: 0x9e6
    ClientCore.DataTickModel.IDataTickModel get_DataTickModel();
    // RVA: 0x8e1ac0 VA: 0x1808e1ac0 Token: 0x6000453 Flags: 0x9e6
    bool& get_IsPredictable();
    // RVA: 0x8e1c30 VA: 0x1808e1c30 Token: 0x6000454 Flags: 0x881
    void& set_IsPredictable(bool& value);
    // RVA: 0xe82520 VA: 0x180e82520 Token: 0x6000455 Flags: 0x1e6
    void& SetPredictable(bool& value);
    // RVA: 0xe82ac0 VA: 0x180e82ac0 Token: 0x6000456 Flags: 0x9e6
    bool& get_IsSimulated();
    // RVA: 0xe822d0 VA: 0x180e822d0 Token: 0x6000457 Flags: 0x1e6
    void& From(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0xe82730 VA: 0x180e82730 Token: 0x6000458 Flags: 0x1e6
    void& Update(Framework.Core.BinaryStream.IBinaryReadStream stream, bool& hasUpdate, long& fromTickIndex, long& toTickIndex, bool& forceRevert);
    // RVA: 0xe82560 VA: 0x180e82560 Token: 0x6000459 Flags: 0x1e6
    void& UpdateBackups(long& newBackupTickIndex, long& oldBackupTickIndex);
    // RVA: 0xe823d0 VA: 0x180e823d0 Token: 0x600045a Flags: 0x1e6
    void& Revert(long& tickIndex);
    // RVA: 0xe82270 VA: 0x180e82270 Token: 0x600045b Flags: 0x1e6
    void& Clear();
}

// TypeDefIndex: 30628 Token: 0x20000af
class ClientCore.DataModel.IDataModel {
    // RVA: 0x0 VA: 0x0 Token: 0x600045c Flags: 0xdc6
    Framework.Replication.Data.IData get_Data();
    // RVA: 0x0 VA: 0x0 Token: 0x600045d Flags: 0xdc6
    ClientCore.DataBackups.IDataBackups get_DataBackups();
    // RVA: 0x0 VA: 0x0 Token: 0x600045e Flags: 0xdc6
    ClientCore.DataTickModel.IDataTickModel get_DataTickModel();
    // RVA: 0x0 VA: 0x0 Token: 0x600045f Flags: 0xdc6
    bool& get_IsPredictable();
    // RVA: 0x0 VA: 0x0 Token: 0x6000460 Flags: 0x5c6
    void& SetPredictable(bool& value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000461 Flags: 0xdc6
    bool& get_IsSimulated();
    // RVA: 0x0 VA: 0x0 Token: 0x6000462 Flags: 0x5c6
    void& From(Framework.Core.BinaryStream.IBinaryReadStream stream, long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000463 Flags: 0x5c6
    void& Update(Framework.Core.BinaryStream.IBinaryReadStream stream, bool& hasUpdate, long& fromTickIndex, long& toTickIndex, bool& forceRevert);
    // RVA: 0x0 VA: 0x0 Token: 0x6000464 Flags: 0x5c6
    void& UpdateBackups(long& newBackupTickIndex, long& oldBackupTickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000465 Flags: 0x5c6
    void& Revert(long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000466 Flags: 0x5c6
    void& Clear();
}

// TypeDefIndex: 30629 Token: 0x20000b0
class ClientCore.DataBackups.DataBackups : object {
    System.Collections.Generic.Dictionary`2<...> _backups; // 0x10
    System.Collections.Generic.LinkedList`1<...> _ticks; // 0x18
    System.Collections.Generic.Dictionary`2<...> _backupsCounters; // 0x20
    Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer _writeSerializer; // 0x28
    Framework.Core.BinaryStream.IPooledBinaryWriteStream _writeStream; // 0x30
    // RVA: 0xe82000 VA: 0x180e82000 Token: 0x6000467 Flags: 0x1886
    void& .ctor(Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer writeSerializer, Framework.Core.BinaryStream.IPooledBinaryWriteStream writeStream);
    // RVA: 0xe81be0 VA: 0x180e81be0 Token: 0x6000468 Flags: 0x81
    System.Buffers.IMemoryOwner`1<...> CreateBackup(Framework.Replication.Data.IData data);
    // RVA: 0xe81b30 VA: 0x180e81b30 Token: 0x6000469 Flags: 0x1e6
    void& CopyLast(long& tickIndex);
    // RVA: 0xe817c0 VA: 0x180e817c0 Token: 0x600046a Flags: 0x1e6
    void& Add(long& tickIndex, Framework.Replication.Data.IData data);
    // RVA: 0xe816b0 VA: 0x180e816b0 Token: 0x600046b Flags: 0x81
    void& Add(long& tickIndex, System.Buffers.IMemoryOwner`1<...> backup);
    // RVA: 0xe818e0 VA: 0x180e818e0 Token: 0x600046c Flags: 0x1e6
    void& Clear();
    // RVA: 0xe82140 VA: 0x180e82140 Token: 0x600046d Flags: 0x9e6
    System.ReadOnlyMemory`1<...>& get_Item(long& tickIndex);
    // RVA: 0xe81ce0 VA: 0x180e81ce0 Token: 0x600046e Flags: 0x1e6
    void& RemoveOld(long& oldTickIndex);
    // RVA: 0xe81ed0 VA: 0x180e81ed0 Token: 0x600046f Flags: 0x1e6
    bool& TryGetLast(long last);
    // RVA: 0xe81f70 VA: 0x180e81f70 Token: 0x6000470 Flags: 0x1e6
    bool& TryGetOldest(long tickIndex);
}

// TypeDefIndex: 30630 Token: 0x20000b1
class ClientCore.DataBackups.IDataBackups {
    // RVA: 0x0 VA: 0x0 Token: 0x6000471 Flags: 0x5c6
    void& CopyLast(long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000472 Flags: 0x5c6
    void& Add(long& tickIndex, Framework.Replication.Data.IData data);
    // RVA: 0x0 VA: 0x0 Token: 0x6000473 Flags: 0x5c6
    void& RemoveOld(long& oldTickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000474 Flags: 0x5c6
    void& Clear();
    // RVA: 0x0 VA: 0x0 Token: 0x6000475 Flags: 0xdc6
    System.ReadOnlyMemory`1<...>& get_Item(long& tickIndex);
    // RVA: 0x0 VA: 0x0 Token: 0x6000476 Flags: 0x5c6
    bool& TryGetLast(long last);
    // RVA: 0x0 VA: 0x0 Token: 0x6000477 Flags: 0x5c6
    bool& TryGetOldest(long tickIndex);
}

// TypeDefIndex: 30631 Token: 0x20000b2
class ClientCore.ClanBattle.ClanBattleUpdater : object {
    Models.Models.ClanBattle.ClanBattleModel _clanBattleModel; // 0x10
    Models.Models.ClanBattleTeamZones.ClanBattleTeamZonesModel _clanBattleTeamZonesModel; // 0x18
    Models.References.ClanBattle.ClanBattlePhaseDescription _oldPhase; // 0x20
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x6000478 Flags: 0x1886
    void& .ctor(Models.Models.ClanBattle.ClanBattleModel clanBattleModel, Models.Models.ClanBattleTeamZones.ClanBattleTeamZonesModel clanBattleTeamZonesModel);
    // RVA: 0xe80a10 VA: 0x180e80a10 Token: 0x6000479 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30632 Token: 0x20000b3
class ClientCore.CharacterSlotsModel.CharacterSlotsModelUpdater : object {
    Models.Models.BattleCharacterSlots.BattleCharacterSlotsModel _battleCharacterSlotsModel; // 0x10
    ClientCore.CharacterSlotsModel.ClientCharacterSlotsModel _characterSlotsModel; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x600047a Flags: 0x1886
    void& .ctor(Models.Models.BattleCharacterSlots.BattleCharacterSlotsModel battleCharacterSlotsModel, ClientCore.CharacterSlotsModel.ClientCharacterSlotsModel characterSlotsModel);
    // RVA: 0xe80100 VA: 0x180e80100 Token: 0x600047b Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30633 Token: 0x20000b4
class ClientCore.CharacterSlotsModel.ClientCharacterSlotsModel : object {
    System.Collections.Generic.Dictionary`2<...> _slotByPublicId; // 0x10
    System.Collections.Generic.Dictionary`2<...> _slotByEntityId; // 0x18
    System.Collections.Generic.Dictionary`2<...> _idsBySlots; // 0x20
    System.Collections.Generic.Dictionary`2<...> _idsBySlotDescription; // 0x28
    int& <Count>k__BackingField; // 0x30
    // RVA: 0x7e5560 VA: 0x1807e5560 Token: 0x600047c Flags: 0x9e6
    int& get_Count();
    // RVA: 0x8bc9f0 VA: 0x1808bc9f0 Token: 0x600047d Flags: 0x881
    void& set_Count(int& value);
    // RVA: 0xe80ef0 VA: 0x180e80ef0 Token: 0x600047e Flags: 0x86
    void& Remove(Models.Models.BattleCharacterSlots.BattleCharacterSlotModel slotModel);
    // RVA: 0xe80cd0 VA: 0x180e80cd0 Token: 0x600047f Flags: 0x86
    void& Add(Models.Models.BattleCharacterSlots.BattleCharacterSlotModel slotModel);
    // RVA: 0xe80e90 VA: 0x180e80e90 Token: 0x6000480 Flags: 0x86
    bool& ContainsSlot(Models.Models.BattleCharacterSlots.BattleCharacterSlotModel slot);
    // RVA: 0xe810a0 VA: 0x180e810a0 Token: 0x6000481 Flags: 0x86
    bool& TryGetIdsBySlot(Models.Models.BattleCharacterSlots.BattleCharacterSlotModel slot, System.ValueTuple`2<...> ids);
    // RVA: 0xe81290 VA: 0x180e81290 Token: 0x6000482 Flags: 0x86
    bool& TryIdsBySlotDescription(Models.References.BattleCharacterSlotDescription slot, System.ValueTuple`2<...> ids);
    // RVA: 0xe81450 VA: 0x180e81450 Token: 0x6000483 Flags: 0x886
    Models.Models.BattleCharacterSlots.BattleCharacterSlotModel get_Item(int& id);
    // RVA: 0xe811b0 VA: 0x180e811b0 Token: 0x6000484 Flags: 0x1e6
    bool& TryGetSlotByEntityId(int& entityId, Models.Models.BattleCharacterSlots.BattleCharacterSlotModel model);
    // RVA: 0xe81220 VA: 0x180e81220 Token: 0x6000485 Flags: 0x1e6
    bool& TryGetSlotByPublicId(long& publicId, Models.Models.BattleCharacterSlots.BattleCharacterSlotModel model);
    // RVA: 0xe81110 VA: 0x180e81110 Token: 0x6000486 Flags: 0x1e6
    bool& TryGetPublicIdByEntityId(int& entityId, long publicId);
    // RVA: 0xe81000 VA: 0x180e81000 Token: 0x6000487 Flags: 0x1e6
    bool& TryGetEntityIdByPublicId(long& publicId, int entityId);
    // RVA: 0xe81300 VA: 0x180e81300 Token: 0x6000488 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30634 Token: 0x20000b6
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`2<...> <>9__1_0; // 0x8
    System.Func`2<...> <>9__1_1; // 0x10
    System.Func`2<...> <>9__1_2; // 0x18
    System.Func`2<...> <>9__1_3; // 0x20
    System.Func`2<...> <>9__1_4; // 0x28
    System.Func`2<...> <>9__1_5; // 0x30
    System.Func`2<...> <>9__1_6; // 0x38
    System.Func`2<...> <>9__1_7; // 0x40
    System.Func`2<...> <>9__1_8; // 0x48
    System.Func`2<...> <>9__1_9; // 0x50
    System.Func`2<...> <>9__1_10; // 0x58
    System.Func`2<...> <>9__1_11; // 0x60
    // RVA: 0xe90d90 VA: 0x180e90d90 Token: 0x600048b Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600048c Flags: 0x1886
    void& .ctor();
    // RVA: 0xe8f0a0 VA: 0x180e8f0a0 Token: 0x600048d Flags: 0x83
    Models.References.Builder.MainBuildingDescription <.ctor>b__1_0(Models.Models.PrimitiveModel.IPrimitiveModel`1<...> model);
    // RVA: 0xc33cc0 VA: 0x180c33cc0 Token: 0x600048e Flags: 0x83
    System.Collections.Generic.IReadOnlyList`1<...> <.ctor>b__1_1(Models.References.Builder.MainBuildingDescription description);
    // RVA: 0xe8f0f0 VA: 0x180e8f0f0 Token: 0x600048f Flags: 0x83
    Models.References.Builder.MainBuildingDescription <.ctor>b__1_2(Models.Models.PrimitiveModel.IPrimitiveModel`1<...> model);
    // RVA: 0xb17630 VA: 0x180b17630 Token: 0x6000490 Flags: 0x83
    Models.References.Colliders.CollidersDescription <.ctor>b__1_3(Models.References.Builder.MainBuildingDescription description);
    // RVA: 0xe8f140 VA: 0x180e8f140 Token: 0x6000491 Flags: 0x83
    Models.References.Builder.CompoundWallDescription <.ctor>b__1_4(Models.Models.PrimitiveModel.IPrimitiveModel`1<...> model);
    // RVA: 0xb17630 VA: 0x180b17630 Token: 0x6000492 Flags: 0x83
    Models.References.Colliders.CollidersDescription <.ctor>b__1_5(Models.References.Builder.CompoundWallDescription description);
    // RVA: 0xe8f190 VA: 0x180e8f190 Token: 0x6000493 Flags: 0x83
    Models.References.Builder.CompoundWallDescription <.ctor>b__1_6(Models.Models.PrimitiveModel.IPrimitiveModel`1<...> model);
    // RVA: 0xe8f1e0 VA: 0x180e8f1e0 Token: 0x6000494 Flags: 0x83
    System.Collections.Generic.IReadOnlyList`1<...> <.ctor>b__1_7(Models.References.Builder.CompoundWallDescription description);
    // RVA: 0xc33c50 VA: 0x180c33c50 Token: 0x6000495 Flags: 0x83
    Models.References.Builder.OutbuildingDescription <.ctor>b__1_8(Models.Models.PlotOutbuildingSlot.PlotOutbuildingSlotModel model);
    // RVA: 0xc33ce0 VA: 0x180c33ce0 Token: 0x6000496 Flags: 0x83
    System.Collections.Generic.IReadOnlyList`1<...> <.ctor>b__1_9(Models.References.Builder.OutbuildingDescription description);
    // RVA: 0xc33c50 VA: 0x180c33c50 Token: 0x6000497 Flags: 0x83
    Models.References.Builder.OutbuildingDescription <.ctor>b__1_10(Models.Models.PlotOutbuildingSlot.PlotOutbuildingSlotModel model);
    // RVA: 0xb17630 VA: 0x180b17630 Token: 0x6000498 Flags: 0x83
    Models.References.Colliders.CollidersDescription <.ctor>b__1_11(Models.References.Builder.OutbuildingDescription description);
}

// TypeDefIndex: 30635 Token: 0x20000b5
class ClientCore.Builder.LocationBuilderModelPlotsUpdater : object {
    System.Collections.Generic.List`1<...> _updaters; // 0x10
    // RVA: 0xe86230 VA: 0x180e86230 Token: 0x6000489 Flags: 0x1886
    void& .ctor(Models.Models.Settlement.SettlementModel settlementModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, Client.Models.LocationBuilderPlotsCollidersModel.ILocationBuilderPlotsCollidersModel plotsCollidersModel, Client.Models.LocationBuilderPlotsDamageZonesModel.ILocationBuilderPlotsDamageZonesModel plotsDamageZonesModel);
    // RVA: 0xe86090 VA: 0x180e86090 Token: 0x600048a Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30636 Token: 0x20000b7
class ClientCore.Builder.LocationPlotSpotsModelUpdater : object {
    Models.Models.PlotSlot.PlotSlotModel _plotSlotModel; // 0x10
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x18
    bool& _contains; // 0x20
    int& _spotIndex; // 0x24
    bool& _isLocked; // 0x28
    int& _lockedSpotIndex; // 0x2c
    // RVA: 0xe87db0 VA: 0x180e87db0 Token: 0x6000499 Flags: 0x1886
    void& .ctor(Models.Models.PlotSlot.PlotSlotModel plotSlotModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel);
    // RVA: 0xe87c10 VA: 0x180e87c10 Token: 0x600049a Flags: 0x1e6
    void& Update();
    // RVA: 0xe87b20 VA: 0x180e87b20 Token: 0x600049b Flags: 0x81
    void& UpdateSlotSpot();
    // RVA: 0xe87a50 VA: 0x180e87a50 Token: 0x600049c Flags: 0x81
    void& UpdateSlotLockedArea();
}

// TypeDefIndex: 30637 Token: 0x20000b8
class ClientCore.Builder.LocationPlotSpotsUpdater : object {
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x10
    Models.Models.Settlement.SettlementModel _settlementModel; // 0x18
    Models.References.Location.LocationDescription _locationDescription; // 0x20
    Models.Models.WorldEntities.WorldEntitiesModel _worldEntitiesModel; // 0x28
    // RVA: 0x948e10 VA: 0x180948e10 Token: 0x600049d Flags: 0x1886
    void& .ctor(Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel, Models.Models.Settlement.SettlementModel settlementModel, Models.References.Location.LocationDescription locationDescription, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel);
    // RVA: 0xe87e50 VA: 0x180e87e50 Token: 0x600049e Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30638 Token: 0x20000b9
class ClientCore.Builder.PlotBuildingTerrainUpdater`2 : object {
    T6349 _model; // 0x0
    System.Numerics.Vector3& _slotPosition; // 0x0
    System.Numerics.Quaternion& _slotOrientation; // 0x0
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x0
    Models.Models.PlotSlot.PlotSlotModel _plotSlotModel; // 0x0
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x0
    System.Func`2<...> _getValueFunc; // 0x0
    System.Func`2<...> _terrainCarveZonesFunc; // 0x0
    T6350 _oldValue; // 0x0
    int& _spotIndex; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x600049f Flags: 0x1886
    void& .ctor(T6349 model, System.Numerics.Vector3& slotPosition, System.Numerics.Quaternion& slotOrientation, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PlotSlot.PlotSlotModel plotSlotModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel, System.Func`2<...> getValueFunc, System.Func`2<...> terrainCarveZonesFunc);
    // RVA: 0x0 VA: 0x0 Token: 0x60004a0 Flags: 0x1e6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x60004a1 Flags: 0x81
    void& Remove();
    // RVA: 0x0 VA: 0x0 Token: 0x60004a2 Flags: 0x81
    void& Add(int& spotIndex, T6350 description);
}

// TypeDefIndex: 30639 Token: 0x20000ba
class ClientCore.Builder.PlotCollidersUpdater : object {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x10
    Models.Models.PlotSlot.PlotSlotModel _plotSlotModel; // 0x18
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x20
    Models.References.Builder.PlotGradeDescription _grade; // 0x28
    Models.Utils.Data.Colliders.CollidersIdData _collidersIdData; // 0x30
    bool& _hasOwner; // 0x38
    int& _spotIndex; // 0x3c
    // RVA: 0xe89250 VA: 0x180e89250 Token: 0x60004a3 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PlotSlot.PlotSlotModel plotSlotModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel);
    // RVA: 0xe88eb0 VA: 0x180e88eb0 Token: 0x60004a4 Flags: 0x1e6
    void& Update();
    // RVA: 0xe88bd0 VA: 0x180e88bd0 Token: 0x60004a5 Flags: 0x81
    void& AddPlotColliders();
    // RVA: 0xe88cf0 VA: 0x180e88cf0 Token: 0x60004a6 Flags: 0x81
    void& RemovePlotColliders();
}

// TypeDefIndex: 30640 Token: 0x20000bb
class ClientCore.Builder.PlotConstructionBlockingColliderUpdater : object {
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x10
    Models.Models.PlotSlot.PlotSlotModel _plotSlotModel; // 0x18
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x20
    bool& _isBlockingColliderActive; // 0x28
    bool& _isLocked; // 0x29
    int& _spotIndex; // 0x2c
    bool& _hasOwner; // 0x30
    System.Collections.Generic.List`1<...> _blockingBodyIds; // 0x38
    // RVA: 0xe89940 VA: 0x180e89940 Token: 0x60004a7 Flags: 0x1886
    void& .ctor(Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PlotSlot.PlotSlotModel plotSlotModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel);
    // RVA: 0xe895a0 VA: 0x180e895a0 Token: 0x60004a8 Flags: 0x1e6
    void& Update();
    // RVA: 0xe893d0 VA: 0x180e893d0 Token: 0x60004a9 Flags: 0x81
    void& AddBlockingCollider(Models.References.Plot.PlotSchemeDescription plotSchemeDescription);
    // RVA: 0xe89540 VA: 0x180e89540 Token: 0x60004aa Flags: 0x81
    void& RemoveBlockingCollider();
}

// TypeDefIndex: 30641 Token: 0x20000bc
class ClientCore.Builder.PlotGarageSlotsColliderUpdater`2 : object {
    ClientCore.DataModel.IDataModel _dataModel; // 0x0
    System.Collections.Generic.List`1<...> _updater; // 0x0
    long& _dataTickIndex; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004ab Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> vehicles, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0x0 VA: 0x0 Token: 0x60004ac Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30642 Token: 0x20000bd
class ClientCore.Builder.PlotGarageSlotsUpdater : object {
    ClientCore.DataModel.IDataModel _dataModel; // 0x10
    System.Collections.Generic.List`1<...> _updater; // 0x18
    long& _dataTickIndex; // 0x20
    // RVA: 0xe89c50 VA: 0x180e89c50 Token: 0x60004ad Flags: 0x1886
    void& .ctor(Models.Models.Plot.PlotModel plotModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel, ClientCore.DataModel.IDataModel dataModel);
    // RVA: 0xe89a60 VA: 0x180e89a60 Token: 0x60004ae Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30643 Token: 0x20000be
class ClientCore.Builder.PlotMainBuildingVehicleSlotUpdater : object {
    Models.Models.MainBuildingModel.IMainBuildingModel _mainBuildingModel; // 0x10
    Models.Models.WorldEntities.WorldEntitiesModel _worldEntitiesModel; // 0x18
    System.Collections.Generic.List`1<...> _updater; // 0x20
    Models.References.Builder.LocationMainBuildingDescription _description; // 0x28
    // RVA: 0xe8a800 VA: 0x180e8a800 Token: 0x60004af Flags: 0x1886
    void& .ctor(Models.Models.MainBuildingModel.IMainBuildingModel mainBuildingModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel);
    // RVA: 0xe8a4c0 VA: 0x180e8a4c0 Token: 0x60004b0 Flags: 0x1e6
    void& Update();
    // RVA: 0xe8a100 VA: 0x180e8a100 Token: 0x60004b1 Flags: 0x81
    void& Create();
    // RVA: 0xe8a460 VA: 0x180e8a460 Token: 0x60004b2 Flags: 0x81
    void& Dispose();
}

// TypeDefIndex: 30644 Token: 0x20000bf
class ClientCore.Builder.PlotOutbuildingVehicleSlotUpdater : object {
    Models.Models.WorldEntities.WorldEntitiesModel _worldEntitiesModel; // 0x10
    System.Collections.Generic.List`1<...> _updater; // 0x18
    Models.References.Builder.LocationOutbuildingDescription _description; // 0x20
    Models.Models.Outbuilding.OutbuildingModel _outbuildingModel; // 0x28
    // RVA: 0xe8b1a0 VA: 0x180e8b1a0 Token: 0x60004b3 Flags: 0x1886
    void& .ctor(Models.Models.Outbuilding.OutbuildingModel outbuildingModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel);
    // RVA: 0xe8aef0 VA: 0x180e8aef0 Token: 0x60004b4 Flags: 0x1e6
    void& Update();
    // RVA: 0xe8a8c0 VA: 0x180e8a8c0 Token: 0x60004b5 Flags: 0x81
    void& Create();
    // RVA: 0xe8ae90 VA: 0x180e8ae90 Token: 0x60004b6 Flags: 0x81
    void& Dispose();
}

// TypeDefIndex: 30645 Token: 0x20000c0
class ClientCore.Builder.PlotVehicleSlotCollidersUpdater`2 : object {
    Models.Models.PlotVehicleModel.IPlotVehicleModel`2<...> _plotVehicleModel; // 0x0
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x0
    Models.Models.PhysicsBodies.PhysicsBodiesModel _physicsBodiesModel; // 0x0
    T6354 _description; // 0x0
    bool& _hasColliders; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004b7 Flags: 0x1886
    void& .ctor(Models.Models.PlotVehicleModel.IPlotVehicleModel`2<...> plotVehicleModel, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel);
    // RVA: 0x0 VA: 0x0 Token: 0x60004b8 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30646 Token: 0x20000c1
class ClientCore.Builder.PlotVehicleSlotUpdater`2 : object {
    ClientCore.Utils.IClientUpdater _plotVehicleTrunkInteractionUpdater; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004b9 Flags: 0x1886
    void& .ctor(Models.Models.PlotVehicleModel.IPlotVehicleModel`2<...> plotVehicleModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel);
    // RVA: 0x0 VA: 0x0 Token: 0x60004ba Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30647 Token: 0x20000c2
class ClientCore.Builder.PlotVehicleTrunkInteractionUpdater`2 : object {
    Models.Models.PlotVehicleModel.IPlotVehicleModel`2<...> _plotVehicleModel; // 0x0
    Models.Models.WorldEntities.WorldEntitiesModel _worldEntitiesModel; // 0x0
    bool& _hasTrunk; // 0x0
    bool& _hasVehicle; // 0x0
    T6358 _vehicle; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004bb Flags: 0x1886
    void& .ctor(Models.Models.PlotVehicleModel.IPlotVehicleModel`2<...> plotVehicleModel, Models.Models.WorldEntities.WorldEntitiesModel worldEntitiesModel);
    // RVA: 0x0 VA: 0x0 Token: 0x60004bc Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30648 Token: 0x20000c3
class ClientCore.Builder.SettlementConstructionCollidersUpdater`2 : object {
    T6359 _model; // 0x0
    System.Numerics.Vector3& _slotPosition; // 0x0
    System.Numerics.Quaternion& _slotOrientation; // 0x0
    Models.Models.PlotSlot.PlotSlotModel _plotSlotModel; // 0x0
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x0
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x0
    System.Func`2<...> _getValueFunc; // 0x0
    System.Func`2<...> _collidersFunc; // 0x0
    Models.Utils.Data.Colliders.CollidersIdData _collidersIdData; // 0x0
    T6360 _oldValue; // 0x0
    int& _spotIndex; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004bd Flags: 0x1886
    void& .ctor(T6359 model, System.Numerics.Vector3& slotPosition, System.Numerics.Quaternion& slotOrientation, Models.Models.PlotSlot.PlotSlotModel plotSlotModel, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel, System.Func`2<...> getValueFunc, System.Func`2<...> collidersFunc, Models.Utils.Data.Colliders.CollidersIdData collidersIdData);
    // RVA: 0x0 VA: 0x0 Token: 0x60004be Flags: 0x1e6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x60004bf Flags: 0x81
    void& Remove();
    // RVA: 0x0 VA: 0x0 Token: 0x60004c0 Flags: 0x81
    void& Add(T6360 description);
}

// TypeDefIndex: 30649 Token: 0x20000c4
class ClientCore.Builder.SettlementConstructionDamageZonesUpdater`2 : object {
    T6361 _model; // 0x0
    System.Numerics.Vector3& _slotPosition; // 0x0
    System.Numerics.Quaternion& _slotOrientation; // 0x0
    Models.Models.PlotSlot.PlotSlotModel _plotSlotModel; // 0x0
    Models.Models.PhysicsScene.PhysicsSceneModel _physicsSceneModel; // 0x0
    Models.Models.PhysicsBodies.PhysicsBodiesModel _physicsBodiesModel; // 0x0
    Models.Models.LocationPlotSpots.LocationPlotSpotsModel _locationPlotSpotsModel; // 0x0
    System.Func`2<...> _getValueFunc; // 0x0
    System.Func`2<...> _damageZonesFunc; // 0x0
    System.Collections.Generic.IReadOnlyList`1<...> _damageZones; // 0x0
    T6362 _oldValue; // 0x0
    int& _spotIndex; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004c1 Flags: 0x1886
    void& .ctor(T6361 model, System.Numerics.Vector3& slotPosition, System.Numerics.Quaternion& slotOrientation, Models.Models.PlotSlot.PlotSlotModel plotSlotModel, Models.Models.PhysicsScene.PhysicsSceneModel physicsSceneModel, Models.Models.PhysicsBodies.PhysicsBodiesModel physicsBodiesModel, Models.Models.LocationPlotSpots.LocationPlotSpotsModel locationPlotSpotsModel, System.Func`2<...> getValueFunc, System.Func`2<...> damageZonesFunc, System.Collections.Generic.IReadOnlyList`1<...> damageZones);
    // RVA: 0x0 VA: 0x0 Token: 0x60004c2 Flags: 0x1e6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x60004c3 Flags: 0x81
    void& Remove(T6362 description);
    // RVA: 0x0 VA: 0x0 Token: 0x60004c4 Flags: 0x81
    void& Add(T6362 description);
}

// TypeDefIndex: 30650 Token: 0x20000c5
class ClientCore.BattleIncomingPackets.BattleDataPacket : object {
    long& <TickIndex>k__BackingField; // 0x10
    Framework.Core.BinaryStream.IBinaryReadStream <Stream>k__BackingField; // 0x18
    // RVA: 0xe7f5a0 VA: 0x180e7f5a0 Token: 0x60004c5 Flags: 0x1884
    void& .ctor(long& TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
    // RVA: 0xe7f620 VA: 0x180e7f620 Token: 0x60004c6 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60004c7 Flags: 0x886
    long& get_TickIndex();
    // RVA: 0x8bfd60 VA: 0x1808bfd60 Token: 0x60004c8 Flags: 0x886
    void& set_TickIndex(long& value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60004c9 Flags: 0x886
    Framework.Core.BinaryStream.IBinaryReadStream get_Stream();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60004ca Flags: 0x886
    void& set_Stream(Framework.Core.BinaryStream.IBinaryReadStream value);
    // RVA: 0xe7f4b0 VA: 0x180e7f4b0 Token: 0x60004cb Flags: 0xc6
    string ToString();
    // RVA: 0xe7f3f0 VA: 0x180e7f3f0 Token: 0x60004cc Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x60004cd Flags: 0x896
    bool& op_Inequality(ClientCore.BattleIncomingPackets.BattleDataPacket left, ClientCore.BattleIncomingPackets.BattleDataPacket right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x60004ce Flags: 0x896
    bool& op_Equality(ClientCore.BattleIncomingPackets.BattleDataPacket left, ClientCore.BattleIncomingPackets.BattleDataPacket right);
    // RVA: 0xe7f2d0 VA: 0x180e7f2d0 Token: 0x60004cf Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe7f0f0 VA: 0x180e7f0f0 Token: 0x60004d0 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0xe7f180 VA: 0x180e7f180 Token: 0x60004d1 Flags: 0x1c6
    bool& Equals(ClientCore.BattleIncomingPackets.BattleDataPacket other);
    // RVA: 0x0 VA: 0x0 Token: 0x60004d2 Flags: 0x5c6
    ClientCore.BattleIncomingPackets.BattleDataPacket <Clone>$();
    // RVA: 0xe7f5d0 VA: 0x180e7f5d0 Token: 0x60004d3 Flags: 0x1884
    void& .ctor(ClientCore.BattleIncomingPackets.BattleDataPacket original);
    // RVA: 0xe7f0d0 VA: 0x180e7f0d0 Token: 0x60004d4 Flags: 0x86
    void& Deconstruct(long TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
}

// TypeDefIndex: 30651 Token: 0x20000c6
class ClientCore.BattleIncomingPackets.InitBattleIncomingPacket : ClientCore.BattleIncomingPackets.BattleDataPacket {
    // RVA: 0xe7f5a0 VA: 0x180e7f5a0 Token: 0x60004d5 Flags: 0x1886
    void& .ctor(long& TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
    // RVA: 0xe86040 VA: 0x180e86040 Token: 0x60004d6 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0xe85ed0 VA: 0x180e85ed0 Token: 0x60004d7 Flags: 0xc6
    string ToString();
    // RVA: 0xe85ec0 VA: 0x180e85ec0 Token: 0x60004d8 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60004d9 Flags: 0x896
    bool& op_Inequality(ClientCore.BattleIncomingPackets.InitBattleIncomingPacket left, ClientCore.BattleIncomingPackets.InitBattleIncomingPacket right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60004da Flags: 0x896
    bool& op_Equality(ClientCore.BattleIncomingPackets.InitBattleIncomingPacket left, ClientCore.BattleIncomingPackets.InitBattleIncomingPacket right);
    // RVA: 0xe85eb0 VA: 0x180e85eb0 Token: 0x60004db Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe85e10 VA: 0x180e85e10 Token: 0x60004dc Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60004dd Flags: 0xe6
    bool& Equals(ClientCore.BattleIncomingPackets.BattleDataPacket other);
    // RVA: 0xe85ea0 VA: 0x180e85ea0 Token: 0x60004de Flags: 0x1c6
    bool& Equals(ClientCore.BattleIncomingPackets.InitBattleIncomingPacket other);
    // RVA: 0xe85fc0 VA: 0x180e85fc0 Token: 0x60004df Flags: 0xc6
    ClientCore.BattleIncomingPackets.BattleDataPacket <Clone>$();
    // RVA: 0xe7f5d0 VA: 0x180e7f5d0 Token: 0x60004e0 Flags: 0x1884
    void& .ctor(ClientCore.BattleIncomingPackets.InitBattleIncomingPacket original);
    // RVA: 0xe7f0d0 VA: 0x180e7f0d0 Token: 0x60004e1 Flags: 0x86
    void& Deconstruct(long TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
}

// TypeDefIndex: 30652 Token: 0x20000c7
class ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket : ClientCore.BattleIncomingPackets.BattleDataPacket {
    long& <FromTickIndex>k__BackingField; // 0x20
    // RVA: 0xe91970 VA: 0x180e91970 Token: 0x60004e2 Flags: 0x1886
    void& .ctor(long& FromTickIndex, long& TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
    // RVA: 0xe919a0 VA: 0x180e919a0 Token: 0x60004e3 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60004e4 Flags: 0x886
    long& get_FromTickIndex();
    // RVA: 0x9bcae0 VA: 0x1809bcae0 Token: 0x60004e5 Flags: 0x886
    void& set_FromTickIndex(long& value);
    // RVA: 0xe917b0 VA: 0x180e917b0 Token: 0x60004e6 Flags: 0xc6
    string ToString();
    // RVA: 0xe916f0 VA: 0x180e916f0 Token: 0x60004e7 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60004e8 Flags: 0x896
    bool& op_Inequality(ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket left, ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60004e9 Flags: 0x896
    bool& op_Equality(ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket left, ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket right);
    // RVA: 0xe91670 VA: 0x180e91670 Token: 0x60004ea Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe91540 VA: 0x180e91540 Token: 0x60004eb Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60004ec Flags: 0xe6
    bool& Equals(ClientCore.BattleIncomingPackets.BattleDataPacket other);
    // RVA: 0xe915d0 VA: 0x180e915d0 Token: 0x60004ed Flags: 0x1c6
    bool& Equals(ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket other);
    // RVA: 0xe918a0 VA: 0x180e918a0 Token: 0x60004ee Flags: 0xc6
    ClientCore.BattleIncomingPackets.BattleDataPacket <Clone>$();
    // RVA: 0xe91920 VA: 0x180e91920 Token: 0x60004ef Flags: 0x1884
    void& .ctor(ClientCore.BattleIncomingPackets.UpdateDiffBattleIncomingPacket original);
    // RVA: 0xe91520 VA: 0x180e91520 Token: 0x60004f0 Flags: 0x86
    void& Deconstruct(long FromTickIndex, long TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
}

// TypeDefIndex: 30653 Token: 0x20000c8
class ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket : ClientCore.BattleIncomingPackets.BattleDataPacket {
    // RVA: 0xe7f5a0 VA: 0x180e7f5a0 Token: 0x60004f1 Flags: 0x1886
    void& .ctor(long& TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
    // RVA: 0xe91bf0 VA: 0x180e91bf0 Token: 0x60004f2 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0xe91a80 VA: 0x180e91a80 Token: 0x60004f3 Flags: 0xc6
    string ToString();
    // RVA: 0xe85ec0 VA: 0x180e85ec0 Token: 0x60004f4 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60004f5 Flags: 0x896
    bool& op_Inequality(ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket left, ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60004f6 Flags: 0x896
    bool& op_Equality(ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket left, ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket right);
    // RVA: 0xe85eb0 VA: 0x180e85eb0 Token: 0x60004f7 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0xe919f0 VA: 0x180e919f0 Token: 0x60004f8 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60004f9 Flags: 0xe6
    bool& Equals(ClientCore.BattleIncomingPackets.BattleDataPacket other);
    // RVA: 0xe85ea0 VA: 0x180e85ea0 Token: 0x60004fa Flags: 0x1c6
    bool& Equals(ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket other);
    // RVA: 0xe91b70 VA: 0x180e91b70 Token: 0x60004fb Flags: 0xc6
    ClientCore.BattleIncomingPackets.BattleDataPacket <Clone>$();
    // RVA: 0xe7f5d0 VA: 0x180e7f5d0 Token: 0x60004fc Flags: 0x1884
    void& .ctor(ClientCore.BattleIncomingPackets.UpdateWholeBattleIncomingPacket original);
    // RVA: 0xe7f0d0 VA: 0x180e7f0d0 Token: 0x60004fd Flags: 0x86
    void& Deconstruct(long TickIndex, Framework.Core.BinaryStream.IBinaryReadStream Stream);
}

// TypeDefIndex: 30654 Token: 0x20000ca
class .RequestNode : object {
    T6363 Item; // 0x0
    long& Tick; // 0x0
    System.Collections.Generic.HashSet`1<...> NextNodes; // 0x0
    RequestNode<...> ParentNode; // 0x0
    bool& IsReachable; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000507 Flags: 0x86
    void& Reset();
    // RVA: 0x0 VA: 0x0 Token: 0x6000508 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30655 Token: 0x20000cb
class .<>c : object {
    <>c<...> <>9; // 0x0
    System.Func`1<...> <>9__13_0; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000509 Flags: 0x1891
    void& .cctor();
    // RVA: 0x0 VA: 0x0 Token: 0x600050a Flags: 0x1886
    void& .ctor();
    // RVA: 0x0 VA: 0x0 Token: 0x600050b Flags: 0x83
    RequestNode<...> <.ctor>b__13_0();
}

// TypeDefIndex: 30656 Token: 0x20000c9
class ClientCore.BattleIncomingPackets.Model.BattleDataPacketsModel`1 : object {
    Models.Utils.Pool.IPool`1<...> _requestNodesPool; // 0x0
    System.Collections.Generic.HashSet`1<...> _leaves; // 0x0
    System.Collections.Generic.Dictionary`2<...> _nodes; // 0x0
    System.Collections.Generic.List`1<...> _toRemove; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60004fe Flags: 0x1e6
    void& AddWhole(T6365 item, long& tick);
    // RVA: 0x0 VA: 0x0 Token: 0x60004ff Flags: 0x1e6
    void& AddDiff(long& currentTick, T6365 item, long& fromTick, long& toTick);
    // RVA: 0x0 VA: 0x0 Token: 0x6000500 Flags: 0x81
    RequestNode<...> CreateNode(long& tick);
    // RVA: 0x0 VA: 0x0 Token: 0x6000501 Flags: 0x81
    void& SetReachable(RequestNode<...> node);
    // RVA: 0x0 VA: 0x0 Token: 0x6000502 Flags: 0x1e6
    void& CleanUp(long& currentTick);
    // RVA: 0x0 VA: 0x0 Token: 0x6000503 Flags: 0x81
    void& RemovePreviousNodes(RequestNode<...> node);
    // RVA: 0x0 VA: 0x0 Token: 0x6000504 Flags: 0x81
    void& RemoveNextNodes(RequestNode<...> node);
    // RVA: 0x0 VA: 0x0 Token: 0x6000505 Flags: 0x1e6
    void& GetPackets(System.Collections.Generic.List`1<...> result);
    // RVA: 0x0 VA: 0x0 Token: 0x6000506 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30657 Token: 0x20000cc
class ClientCore.BattleIncomingPackets.Model.IBattleDataPacketsModel`1 {
    // RVA: 0x0 VA: 0x0 Token: 0x600050c Flags: 0x5c6
    void& AddWhole(T6366 item, long& tick);
    // RVA: 0x0 VA: 0x0 Token: 0x600050d Flags: 0x5c6
    void& AddDiff(long& currentTick, T6366 item, long& fromTick, long& toTick);
    // RVA: 0x0 VA: 0x0 Token: 0x600050e Flags: 0x5c6
    void& GetPackets(System.Collections.Generic.List`1<...> result);
    // RVA: 0x0 VA: 0x0 Token: 0x600050f Flags: 0x5c6
    void& CleanUp(long& currentTick);
}

// TypeDefIndex: 30658 Token: 0x20000cd
class ClientCore.Auth.AuthorizeOptions : int& {
    int& value__; // 0x10
    ClientCore.Auth.AuthorizeOptions& Steam; // 0x0
    ClientCore.Auth.AuthorizeOptions& Develop; // 0x0
}

// TypeDefIndex: 30659 Token: 0x20000ce
class ClientCore.ApplyDataUpdater.ApplyDataUpdater : object {
    Models.References.BattleModeDescription _battleMode; // 0x10
    Models.References.BattleUserTypeDescription _userType; // 0x18
    ClientCore.DataModels.IDataModels _dataModels; // 0x20
    ClientCore.DataTickModel.DataTickModel _dataTickModel; // 0x28
    ClientCore.BattleIncomingPackets.Model.IBattleDataPacketsModel`1<...> _packetsModel; // 0x30
    ClientCore.Time.TimeModel _time; // 0x38
    ClientCore.Models.CheatModel.ICheatModel _cheatModel; // 0x40
    ClientCore.ReplicationDebug.DebugBattleReplicationModel _debugBattleReplicationModel; // 0x48
    Framework.Replication.Data.Primitive.IPrimitiveData`1<...> _roleData; // 0x50
    Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer _readFromSerializer; // 0x58
    ClientCore.Replication.ReadBattleEntitiesSerializer.IReadBattleEntitiesSerializer _battleEntitiesSerializer; // 0x60
    ClientCore.Replication.ReadPlayerSerializer.IReadPlayerSerializer _playerSerializer; // 0x68
    ClientCore.Replication.ReadCharacterSerializer.IReadCharacterSerializer _characterSerializer; // 0x70
    System.Collections.Generic.List`1<...> _packetsResult; // 0x78
    // RVA: 0xe7e7c0 VA: 0x180e7e7c0 Token: 0x6000510 Flags: 0x1886
    void& .ctor(Models.References.BattleModeDescription battleMode, int& playerEntityId, Models.References.BattleUserTypeDescription userType, ClientCore.DataModels.IDataModels dataModels, ClientCore.DataTickModel.DataTickModel dataTickModel, ClientCore.BattleIncomingPackets.Model.IBattleDataPacketsModel`1<...> packetsModel, ClientCore.Time.TimeModel time, Models.Replication.BattleEntityReadDescription.BattleEntityReadDescriptions battleEntityReadDescriptions, ClientCore.UpdatedEntitiesModel.IUpdatedEntitiesModel updatedEntitiesModel, ClientCore.DataUpdatesModel.IDataUpdatesModel dataUpdatesModel, ClientCore.Models.CheatModel.ICheatModel cheatModel, ClientCore.Replication.ReplicatedEntitiesEventsData.IReplicatedEntitiesEventsData replicatedEntitiesEventsData, System.Collections.Generic.Dictionary`2<...> cachedData, ClientCore.Replication.LocationDescriptionEntitiesDataModel.LocationDescriptionEntitiesDataModel locationDescriptionEntitiesDataModel, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer readFromSerializer, Framework.Replication.Serializer.Binary.Read.IReadBinarySerializer readUpdateSerializer, Framework.Replication.Serializer.Binary.Write.IWriteBinarySerializer writeSerializer, Framework.Core.BinaryStream.IPooledBinaryWriteStream writeStream, ClientCore.ReplicationDebug.DebugBattleReplicationModel debugBattleReplicationModel, Models.Replication.ReplicationIndexes.ReplicationIndexesMaps replicationIndexesMaps);
    // RVA: 0xe7e610 VA: 0x180e7e610 Token: 0x6000511 Flags: 0x1e6
    void& Update();
    // RVA: 0xe7ce80 VA: 0x180e7ce80 Token: 0x6000512 Flags: 0x81
    void& ApplyBattleDataPacket(ClientCore.BattleIncomingPackets.BattleDataPacket packet);
    // RVA: 0xe7dec0 VA: 0x180e7dec0 Token: 0x6000513 Flags: 0x81
    void& ReadWholeData(Models.References.Battle.PlayerRoleDescription role, long& tickIndex, Framework.Core.BinaryStream.IBinaryReadStream stream);
    // RVA: 0xe7d190 VA: 0x180e7d190 Token: 0x6000514 Flags: 0x81
    void& ReadDiffData(Models.References.Battle.PlayerRoleDescription role, long& fromTickIndex, long& toTickIndex, Framework.Core.BinaryStream.IBinaryReadStream stream);
    // RVA: 0xe7e2c0 VA: 0x180e7e2c0 Token: 0x6000515 Flags: 0x81
    void& UpdateBackups(long& newBackupTickIndex, long& oldBackupTickIndex);
    // RVA: 0xe7e5d0 VA: 0x180e7e5d0 Token: 0x6000516 Flags: 0x81
    void& UpdateLastServerUpdateTs(long& tickIndex);
    // RVA: 0xe7dd50 VA: 0x180e7dd50 Token: 0x6000517 Flags: 0x81
    Models.References.Battle.PlayerRoleDescription ReadRoleFromStream(Framework.Core.BinaryStream.IBinaryReadStream stream);
}

// TypeDefIndex: 30660 Token: 0x20000cf
class ClientCore.ApplyDataUpdater.IApplyDataUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x6000518 Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30661 Token: 0x20000d0
class ClientCore.ApplyDataUpdater.ReceivedRequestsModel : object {
    bool& <IsInit>k__BackingField; // 0x10
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x6000519 Flags: 0x886
    bool& get_IsInit();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x600051a Flags: 0x886
    void& set_IsInit(bool& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600051b Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30662 Token: 0x20000d1
class ClientCore.AckSnapshots.AckSnapshotsModel : object {
    long& <LastAcknowledgedSnapshot>k__BackingField; // 0x10
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600051c Flags: 0x886
    long& get_LastAcknowledgedSnapshot();
    // RVA: 0x8bfd60 VA: 0x1808bfd60 Token: 0x600051d Flags: 0x886
    void& set_LastAcknowledgedSnapshot(long& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600051e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30663 Token: 0x20000d2
class ClientCore.AckSnapshots.SendAckSnapshotUpdater.ISendAckSnapshotUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x600051f Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 30664 Token: 0x20000d3
class ClientCore.AckSnapshots.SendAckSnapshotUpdater.SendAckSnapshotUpdater : object {
    System.Action`1<...> _unreliableSend; // 0x10
    ClientCore.AckSnapshots.AckSnapshotsModel _ackSnapshotsModel; // 0x18
    ClientCore.DataTickModel.IDataTickModel _dataTickModel; // 0x20
    Models.Messages.AckUpdateMessage _message; // 0x28
    // RVA: 0xe8c880 VA: 0x180e8c880 Token: 0x6000520 Flags: 0x1886
    void& .ctor(System.Action`1<...> unreliableSend, ClientCore.AckSnapshots.AckSnapshotsModel ackSnapshotsModel, ClientCore.DataTickModel.IDataTickModel dataTickModel);
    // RVA: 0xe8c7e0 VA: 0x180e8c7e0 Token: 0x6000521 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30665 Token: 0x20000d5
class .__StaticArrayInitTypeSize=10276 : System.ValueType {
}

// TypeDefIndex: 30666 Token: 0x20000d6
class .__StaticArrayInitTypeSize=17947 : System.ValueType {
}

// TypeDefIndex: 30667 Token: 0x20000d4
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=10276& 6AB959C3C3CA5168FDD89FC1C9C5CBF8F105B9443476AE4ED9A977CC072DB1CA; // 0x0
    __StaticArrayInitTypeSize=17947& A31372794CA3587C7C7AABC2E88733B6512528F1373AE9928BE83BE37401524B; // 0x2824
}
