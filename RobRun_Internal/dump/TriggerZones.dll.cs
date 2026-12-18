// TypeDefIndex: 37279 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 37280 Token: 0x2000003
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 37281 Token: 0x2000002
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x5766b30 VA: 0x185766b30 Token: 0x6000001 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000002 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37282 Token: 0x2000004
class Utils.TriggerZones.TriggerZonesEntityData : System.ValueType {
    System.Action`2<...> OnTriggerEnterCallback; // 0x10
    System.Action`2<...> OnTriggerExitCallback; // 0x18
    UnityEngine.Collider Collider; // 0x20
    UnityEngine.Transform Transform; // 0x28
    UnityEngine.Vector3& LastPosition; // 0x30
    UnityEngine.Quaternion& LastOrientation; // 0x3c
    int& RegularGridId; // 0x4c
    int& DynamicGroupId; // 0x50
    bool& WasLogNonFiniteBounds; // 0x54
}

// TypeDefIndex: 37283 Token: 0x2000005
class Utils.TriggerZones.TriggerZonesSpatialStruct : object {
    Models.Physics.BVHTree.IBVHTree _tree; // 0x0
    Models.Physics.RegularGrid.IPhysicsRegularGrid _regularGrid; // 0x8
    int& _nullId; // 0x0
    // RVA: 0x57621a0 VA: 0x1857621a0 Token: 0x6000003 Flags: 0x96
    Utils.TriggerZones.TriggerZonesSpatialStructData BuildData(float& positionChangeTolerance, float& orientationChangeTolerance, float& zoneCenterX, float& zoneCenterY, float& zoneCenterZ, float& zoneExtensionX, float& zoneExtensionY, float& zoneExtensionZ, float& regularGridCellSize, int& startCapacity);
    // RVA: 0x5761b30 VA: 0x185761b30 Token: 0x6000004 Flags: 0x96
    int& AddTriggerZone(Utils.TriggerZones.TriggerZonesSpatialStructData data, UnityEngine.Collider collider, bool& isDynamic, System.Action`2<...> onTriggerEnterCallback, System.Action`2<...> onTriggerExitCallback);
    // RVA: 0x5765740 VA: 0x185765740 Token: 0x6000005 Flags: 0x96
    void& RemoveTriggerZone(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& triggerZoneId);
    // RVA: 0x57614c0 VA: 0x1857614c0 Token: 0x6000006 Flags: 0x96
    int& AddEntity(Utils.TriggerZones.TriggerZonesSpatialStructData data, UnityEngine.Collider collider, bool& isDynamic, System.Action`2<...> onTriggerEnterCallback, System.Action`2<...> onTriggerExitCallback);
    // RVA: 0x57653e0 VA: 0x1857653e0 Token: 0x6000007 Flags: 0x96
    void& RemoveEntity(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& entityId);
    // RVA: 0x5765fb0 VA: 0x185765fb0 Token: 0x6000008 Flags: 0x96
    void& UpdateAllTriggerZones(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5765ee0 VA: 0x185765ee0 Token: 0x6000009 Flags: 0x96
    void& UpdateAllEntities(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5766600 VA: 0x185766600 Token: 0x600000a Flags: 0x96
    void& UpdateTriggerZone(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& triggerZoneId);
    // RVA: 0x5766080 VA: 0x185766080 Token: 0x600000b Flags: 0x96
    void& UpdateEntity(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& entityId);
    // RVA: 0x4a44650 VA: 0x184a44650 Token: 0x600000c Flags: 0x91
    bool& IsFinite(UnityEngine.Vector3& vector);
    // RVA: 0x57630f0 VA: 0x1857630f0 Token: 0x600000d Flags: 0x91
    void& LogNonFiniteBoundsOnce(Utils.TriggerZones.TriggerZonesEntityData entity, UnityEngine.Vector3& boundsMin, UnityEngine.Vector3& boundsMax);
    // RVA: 0x5763f50 VA: 0x185763f50 Token: 0x600000e Flags: 0x91
    void& OnTriggerZoneTransformChanged(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& triggerZoneId);
    // RVA: 0x57634d0 VA: 0x1857634d0 Token: 0x600000f Flags: 0x91
    void& OnEntityTransformChanged(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& entityId);
    // RVA: 0x5764fa0 VA: 0x185764fa0 Token: 0x6000010 Flags: 0x96
    void& RaycastTriggerZones(Utils.TriggerZones.TriggerZonesSpatialStructData data, UnityEngine.Ray& ray, float& rayLength, System.Collections.Generic.List`1<...> results);
    // RVA: 0x5764b10 VA: 0x185764b10 Token: 0x6000011 Flags: 0x96
    void& OverlapSphereTriggerZones(Utils.TriggerZones.TriggerZonesSpatialStructData data, UnityEngine.Vector3& origin, float& radius, System.Collections.Generic.List`1<...> results);
    // RVA: 0x57629e0 VA: 0x1857629e0 Token: 0x6000012 Flags: 0x91
    void& ExitFromAllTriggerZoneContacts(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& triggerZoneId);
    // RVA: 0x5762750 VA: 0x185762750 Token: 0x6000013 Flags: 0x91
    void& ExitFromAllEntityContacts(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& entityId);
    // RVA: 0x5765e30 VA: 0x185765e30 Token: 0x6000014 Flags: 0x91
    int& ReserveDataForTriggerZone(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5762e20 VA: 0x185762e20 Token: 0x6000015 Flags: 0x91
    void& FreeDataForTriggerZone(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& triggerZoneId);
    // RVA: 0x5765d10 VA: 0x185765d10 Token: 0x6000016 Flags: 0x91
    int& ReserveDataForTriggerZoneDynamicGroup(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5762dc0 VA: 0x185762dc0 Token: 0x6000017 Flags: 0x91
    void& FreeDataForTriggerZoneDynamicGroup(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& triggerZoneDynamicGroupId);
    // RVA: 0x5765c60 VA: 0x185765c60 Token: 0x6000018 Flags: 0x91
    int& ReserveDataForEntity(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5762cd0 VA: 0x185762cd0 Token: 0x6000019 Flags: 0x91
    void& FreeDataForEntity(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& entityId);
    // RVA: 0x5765b40 VA: 0x185765b40 Token: 0x600001a Flags: 0x91
    int& ReserveDataForEntityDynamicGroup(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5762c70 VA: 0x185762c70 Token: 0x600001b Flags: 0x91
    void& FreeDataForEntityDynamicGroup(Utils.TriggerZones.TriggerZonesSpatialStructData data, int& entityDynamicGroupId);
    // RVA: 0x5763050 VA: 0x185763050 Token: 0x600001c Flags: 0x91
    System.Collections.Generic.HashSet`1<...> GetHashSet(Utils.TriggerZones.TriggerZonesSpatialStructData data);
    // RVA: 0x5762f10 VA: 0x185762f10 Token: 0x600001d Flags: 0x91
    void& FreeHashSet(Utils.TriggerZones.TriggerZonesSpatialStructData data, System.Collections.Generic.HashSet`1<...> hashSet);
    // RVA: 0x5766a60 VA: 0x185766a60 Token: 0x600001e Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 37284 Token: 0x2000006
class Utils.TriggerZones.TriggerZonesSpatialStructData : object {
    float& PositionChangeSqrTolerance; // 0x10
    float& OrientationChangeSqrTolerance; // 0x14
    Models.Physics.BVHTree.BVHTreeData TriggerZonesTree; // 0x18
    Models.Physics.RegularGrid.Data.PhysicsRegularGridData EntitiesRegularGrid; // 0x20
    Models.Physics.Collections.Data.PhysicsLinkedListData`1<...> TriggerZones; // 0x28
    Models.Physics.Collections.Data.PhysicsLinkedListLinksData TriggerZonesDynamicGroupLinks; // 0x30
    int[] TriggerZonesDynamicGroupTriggerZonesIds; // 0x38
    bool[] TriggerZonesDynamicGroupLastEnabled; // 0x40
    Models.Physics.Collections.Data.PhysicsLinkedListData`1<...> Entities; // 0x48
    Models.Physics.Collections.Data.PhysicsLinkedListLinksData EntitiesDynamicGroupLinks; // 0x50
    int[] EntitiesDynamicGroupEntitiesIds; // 0x58
    bool[] EntitiesDynamicGroupLastEnabled; // 0x60
    System.Collections.Generic.Dictionary`2<...> ContactsEntityToTriggerZone; // 0x68
    System.Collections.Generic.Dictionary`2<...> ContactsTriggerZoneToEntity; // 0x70
    System.Collections.Generic.List`1<...> HashSetPool; // 0x78
    int& HashSetPoolItemsCount; // 0x80
    System.Collections.Generic.List`1<...> SpatialStructQueriesResult; // 0x88
    System.Collections.Generic.List`1<...> Entered; // 0x90
    System.Collections.Generic.List`1<...> Exited; // 0x98
    // RVA: 0x5761320 VA: 0x185761320 Token: 0x600001f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37285 Token: 0x2000007
class Utils.TriggerZones.TriggerZonesTriggerZoneData : System.ValueType {
    System.Action`2<...> OnTriggerEnterCallback; // 0x10
    System.Action`2<...> OnTriggerExitCallback; // 0x18
    UnityEngine.Collider Collider; // 0x20
    UnityEngine.Transform Transform; // 0x28
    UnityEngine.Vector3& LastPosition; // 0x30
    UnityEngine.Quaternion& LastOrientation; // 0x3c
    int& TreeId; // 0x4c
    int& DynamicGroupId; // 0x50
}

// TypeDefIndex: 37286 Token: 0x2000009
class .__StaticArrayInitTypeSize=199 : System.ValueType {
}

// TypeDefIndex: 37287 Token: 0x200000a
class .__StaticArrayInitTypeSize=255 : System.ValueType {
}

// TypeDefIndex: 37288 Token: 0x2000008
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=255& 1FF03ED715A44D55DCFFC6DAAC920BD03FDCC05195A979BA9DD765E9143DA6AF; // 0x0
    __StaticArrayInitTypeSize=199& 67C07C09FB0E0E15CB1F5DDE85A8723B932C0CC7323CEC32B24FA2ED147B22D3; // 0xff
}
