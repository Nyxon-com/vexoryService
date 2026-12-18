// TypeDefIndex: 36038 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 36039 Token: 0x2000002
class UnityEngine.ContactPoint : System.ValueType {
    UnityEngine.Vector3& m_Point; // 0x10
    UnityEngine.Vector3& m_Normal; // 0x1c
    UnityEngine.Vector3& m_Impulse; // 0x28
    UnityEngine.EntityId& m_ThisColliderEntityId; // 0x34
    UnityEngine.EntityId& m_OtherColliderEntityId; // 0x38
    float& m_Separation; // 0x3c
}

// TypeDefIndex: 36040 Token: 0x2000003
class UnityEngine.Collision : object {
    UnityEngine.ContactPairHeader& m_Header; // 0x10
    UnityEngine.ContactPair& m_Pair; // 0x58
    bool& m_Flipped; // 0x80
    UnityEngine.ContactPoint[] m_LegacyContacts; // 0x88
    // RVA: 0x63ad6c0 VA: 0x1863ad6c0 Token: 0x6000001 Flags: 0x886
    UnityEngine.Vector3& get_relativeVelocity();
    // RVA: 0x63ad550 VA: 0x1863ad550 Token: 0x6000002 Flags: 0x886
    UnityEngine.Component get_body();
    // RVA: 0x63ad5d0 VA: 0x1863ad5d0 Token: 0x6000003 Flags: 0x886
    UnityEngine.Collider get_collider();
    // RVA: 0x63ad600 VA: 0x1863ad600 Token: 0x6000004 Flags: 0x886
    UnityEngine.GameObject get_gameObject();
    // RVA: 0x1d232f0 VA: 0x181d232f0 Token: 0x6000005 Flags: 0x883
    void& set_Flipped(bool& value);
    // RVA: 0x63ad4d0 VA: 0x1863ad4d0 Token: 0x6000006 Flags: 0x1886
    void& .ctor();
    // RVA: 0x63ad240 VA: 0x1863ad240 Token: 0x6000007 Flags: 0x1883
    void& .ctor(UnityEngine.ContactPairHeader header, UnityEngine.ContactPair pair, bool& flipped);
    // RVA: 0x63ad1c0 VA: 0x1863ad1c0 Token: 0x6000008 Flags: 0x83
    void& Reuse(UnityEngine.ContactPairHeader header, UnityEngine.ContactPair pair);
}

// TypeDefIndex: 36041 Token: 0x2000004
class UnityEngine.BoxCollider : UnityEngine.Collider {
    // RVA: 0x63ac010 VA: 0x1863ac010 Token: 0x6000009 Flags: 0x886
    UnityEngine.Vector3& get_center();
    // RVA: 0x63ac1f0 VA: 0x1863ac1f0 Token: 0x600000a Flags: 0x886
    void& set_center(UnityEngine.Vector3& value);
    // RVA: 0x63ac100 VA: 0x1863ac100 Token: 0x600000b Flags: 0x886
    UnityEngine.Vector3& get_size();
    // RVA: 0x63ac2d0 VA: 0x1863ac2d0 Token: 0x600000c Flags: 0x886
    void& set_size(UnityEngine.Vector3& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600000d Flags: 0x1886
    void& .ctor();
    // RVA: 0x63abfc0 VA: 0x1863abfc0 Token: 0x600000e Flags: 0x91
    void& get_center_Injected(IntPtr& _unity_self, UnityEngine.Vector3 ret);
    // RVA: 0x63ac1a0 VA: 0x1863ac1a0 Token: 0x600000f Flags: 0x91
    void& set_center_Injected(IntPtr& _unity_self, UnityEngine.Vector3 value);
    // RVA: 0x63ac0b0 VA: 0x1863ac0b0 Token: 0x6000010 Flags: 0x91
    void& get_size_Injected(IntPtr& _unity_self, UnityEngine.Vector3 ret);
    // RVA: 0x63ac280 VA: 0x1863ac280 Token: 0x6000011 Flags: 0x91
    void& set_size_Injected(IntPtr& _unity_self, UnityEngine.Vector3 value);
}

// TypeDefIndex: 36042 Token: 0x2000005
class UnityEngine.CapsuleCollider : UnityEngine.Collider {
    // RVA: 0x63ac3b0 VA: 0x1863ac3b0 Token: 0x6000012 Flags: 0x886
    UnityEngine.Vector3& get_center();
    // RVA: 0x63ac6e0 VA: 0x1863ac6e0 Token: 0x6000013 Flags: 0x886
    void& set_center(UnityEngine.Vector3& value);
    // RVA: 0x63ac610 VA: 0x1863ac610 Token: 0x6000014 Flags: 0x886
    float& get_radius();
    // RVA: 0x63ac970 VA: 0x1863ac970 Token: 0x6000015 Flags: 0x886
    void& set_radius(float& value);
    // RVA: 0x63ac550 VA: 0x1863ac550 Token: 0x6000016 Flags: 0x886
    float& get_height();
    // RVA: 0x63ac890 VA: 0x1863ac890 Token: 0x6000017 Flags: 0x886
    void& set_height(float& value);
    // RVA: 0x63ac490 VA: 0x1863ac490 Token: 0x6000018 Flags: 0x886
    int& get_direction();
    // RVA: 0x63ac7b0 VA: 0x1863ac7b0 Token: 0x6000019 Flags: 0x886
    void& set_direction(int& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600001a Flags: 0x1886
    void& .ctor();
    // RVA: 0x63ac360 VA: 0x1863ac360 Token: 0x600001b Flags: 0x91
    void& get_center_Injected(IntPtr& _unity_self, UnityEngine.Vector3 ret);
    // RVA: 0x63ac690 VA: 0x1863ac690 Token: 0x600001c Flags: 0x91
    void& set_center_Injected(IntPtr& _unity_self, UnityEngine.Vector3 value);
    // RVA: 0x63ac5d0 VA: 0x1863ac5d0 Token: 0x600001d Flags: 0x91
    float& get_radius_Injected(IntPtr& _unity_self);
    // RVA: 0x63ac920 VA: 0x1863ac920 Token: 0x600001e Flags: 0x91
    void& set_radius_Injected(IntPtr& _unity_self, float& value);
    // RVA: 0x63ac510 VA: 0x1863ac510 Token: 0x600001f Flags: 0x91
    float& get_height_Injected(IntPtr& _unity_self);
    // RVA: 0x63ac840 VA: 0x1863ac840 Token: 0x6000020 Flags: 0x91
    void& set_height_Injected(IntPtr& _unity_self, float& value);
    // RVA: 0x63ac450 VA: 0x1863ac450 Token: 0x6000021 Flags: 0x91
    int& get_direction_Injected(IntPtr& _unity_self);
    // RVA: 0x63ac770 VA: 0x1863ac770 Token: 0x6000022 Flags: 0x91
    void& set_direction_Injected(IntPtr& _unity_self, int& value);
}

// TypeDefIndex: 36043 Token: 0x2000006
class UnityEngine.ControllerColliderHit : object {
    UnityEngine.CharacterController m_Controller; // 0x10
    UnityEngine.Collider m_Collider; // 0x18
    UnityEngine.Vector3& m_Point; // 0x20
    UnityEngine.Vector3& m_Normal; // 0x2c
    UnityEngine.Vector3& m_MoveDirection; // 0x38
    float& m_MoveLength; // 0x44
    int& m_Push; // 0x48
}

// TypeDefIndex: 36044 Token: 0x2000007
class UnityEngine.CharacterController : UnityEngine.Collider {
}

// TypeDefIndex: 36045 Token: 0x2000008
class UnityEngine.Collider : UnityEngine.Component {
    // RVA: 0x63acf80 VA: 0x1863acf80 Token: 0x6000023 Flags: 0x886
    bool& get_enabled();
    // RVA: 0x63ad050 VA: 0x1863ad050 Token: 0x6000024 Flags: 0x886
    void& set_enabled(bool& value);
    // RVA: 0x63acdb0 VA: 0x1863acdb0 Token: 0x6000025 Flags: 0x886
    UnityEngine.Rigidbody get_attachedRigidbody();
    // RVA: 0x63ad130 VA: 0x1863ad130 Token: 0x6000026 Flags: 0x886
    void& set_isTrigger(bool& value);
    // RVA: 0x63aca60 VA: 0x1863aca60 Token: 0x6000027 Flags: 0x86
    UnityEngine.Vector3& ClosestPoint(UnityEngine.Vector3& position);
    // RVA: 0x63acea0 VA: 0x1863acea0 Token: 0x6000028 Flags: 0x886
    UnityEngine.Bounds& get_bounds();
    // RVA: 0x63acb80 VA: 0x1863acb80 Token: 0x6000029 Flags: 0x81
    UnityEngine.RaycastHit& Raycast(UnityEngine.Ray& ray, float& maxDistance, bool hasHit);
    // RVA: 0x63acc50 VA: 0x1863acc50 Token: 0x600002a Flags: 0x86
    bool& Raycast(UnityEngine.Ray& ray, UnityEngine.RaycastHit hitInfo, float& maxDistance);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600002b Flags: 0x1886
    void& .ctor();
    // RVA: 0x63acf40 VA: 0x1863acf40 Token: 0x600002c Flags: 0x91
    bool& get_enabled_Injected(IntPtr& _unity_self);
    // RVA: 0x63ad000 VA: 0x1863ad000 Token: 0x600002d Flags: 0x91
    void& set_enabled_Injected(IntPtr& _unity_self, bool& value);
    // RVA: 0x63acd70 VA: 0x1863acd70 Token: 0x600002e Flags: 0x91
    IntPtr& get_attachedRigidbody_Injected(IntPtr& _unity_self);
    // RVA: 0x63ad0e0 VA: 0x1863ad0e0 Token: 0x600002f Flags: 0x91
    void& set_isTrigger_Injected(IntPtr& _unity_self, bool& value);
    // RVA: 0x63aca00 VA: 0x1863aca00 Token: 0x6000030 Flags: 0x91
    void& ClosestPoint_Injected(IntPtr& _unity_self, UnityEngine.Vector3 position, UnityEngine.Vector3 ret);
    // RVA: 0x63ace50 VA: 0x1863ace50 Token: 0x6000031 Flags: 0x91
    void& get_bounds_Injected(IntPtr& _unity_self, UnityEngine.Bounds ret);
    // RVA: 0x63acb10 VA: 0x1863acb10 Token: 0x6000032 Flags: 0x91
    void& Raycast_Injected(IntPtr& _unity_self, UnityEngine.Ray ray, float& maxDistance, bool hasHit, UnityEngine.RaycastHit ret);
}

// TypeDefIndex: 36046 Token: 0x200000a
class .ContactEventDelegate : System.MulticastDelegate {
    // RVA: 0x1928af0 VA: 0x181928af0 Token: 0x6000070 Flags: 0x1886
    void& .ctor(object object, IntPtr& method);
    // RVA: 0x1927360 VA: 0x181927360 Token: 0x6000071 Flags: 0x1c6
    void& Invoke(UnityEngine.PhysicsScene& scene, ReadOnly<...>& headerArray);
}

// TypeDefIndex: 36047 Token: 0x2000009
class UnityEngine.Physics : object {
    System.Action`2<...> ContactModifyEvent; // 0x0
    System.Action`2<...> ContactModifyEventCCD; // 0x8
    System.Action`4<...> GenericContactModifyEvent; // 0x10
    ContactEventDelegate ContactEvent; // 0x18
    UnityEngine.Collision s_ReusableCollision; // 0x20
    // RVA: 0x63af960 VA: 0x1863af960 Token: 0x6000033 Flags: 0x91
    void& OnSceneContactModify(UnityEngine.PhysicsScene& scene, IntPtr& buffer, int& count, bool& isCCD);
    // RVA: 0x63afd90 VA: 0x1863afd90 Token: 0x6000034 Flags: 0x91
    void& PhysXOnSceneContactModify(UnityEngine.PhysicsScene& scene, IntPtr& buffer, int& count, bool& isCCD);
    // RVA: 0x63b2610 VA: 0x1863b2610 Token: 0x6000035 Flags: 0x896
    bool& get_invokeCollisionCallbacks();
    // RVA: 0x2b5a570 VA: 0x182b5a570 Token: 0x6000036 Flags: 0x896
    UnityEngine.PhysicsScene& get_defaultPhysicsScene();
    // RVA: 0x63b1090 VA: 0x1863b1090 Token: 0x6000037 Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b0df0 VA: 0x1863b0df0 Token: 0x6000038 Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance, int& layerMask);
    // RVA: 0x63b1880 VA: 0x1863b1880 Token: 0x6000039 Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance);
    // RVA: 0x63b1630 VA: 0x1863b1630 Token: 0x600003a Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction);
    // RVA: 0x63b1550 VA: 0x1863b1550 Token: 0x600003b Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit hitInfo, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b1160 VA: 0x1863b1160 Token: 0x600003c Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit hitInfo, float& maxDistance, int& layerMask);
    // RVA: 0x63b0d20 VA: 0x1863b0d20 Token: 0x600003d Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit hitInfo, float& maxDistance);
    // RVA: 0x63b0ec0 VA: 0x1863b0ec0 Token: 0x600003e Flags: 0x96
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit hitInfo);
    // RVA: 0x63b1480 VA: 0x1863b1480 Token: 0x600003f Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b1240 VA: 0x1863b1240 Token: 0x6000040 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, float& maxDistance, int& layerMask);
    // RVA: 0x63b1300 VA: 0x1863b1300 Token: 0x6000041 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, float& maxDistance);
    // RVA: 0x63b1940 VA: 0x1863b1940 Token: 0x6000042 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray);
    // RVA: 0x63b17a0 VA: 0x1863b17a0 Token: 0x6000043 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, UnityEngine.RaycastHit hitInfo, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b0f90 VA: 0x1863b0f90 Token: 0x6000044 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, UnityEngine.RaycastHit hitInfo, float& maxDistance, int& layerMask);
    // RVA: 0x63b13b0 VA: 0x1863b13b0 Token: 0x6000045 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, UnityEngine.RaycastHit hitInfo, float& maxDistance);
    // RVA: 0x63b16e0 VA: 0x1863b16e0 Token: 0x6000046 Flags: 0x96
    bool& Raycast(UnityEngine.Ray& ray, UnityEngine.RaycastHit hitInfo);
    // RVA: 0x63af830 VA: 0x1863af830 Token: 0x6000047 Flags: 0x91
    UnityEngine.RaycastHit[] Internal_RaycastAll(UnityEngine.PhysicsScene& physicsScene, UnityEngine.Ray& ray, float& maxDistance, int& mask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b0260 VA: 0x1863b0260 Token: 0x6000048 Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b01b0 VA: 0x1863b01b0 Token: 0x6000049 Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance, int& layerMask);
    // RVA: 0x63b04b0 VA: 0x1863b04b0 Token: 0x600004a Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance);
    // RVA: 0x63b0550 VA: 0x1863b0550 Token: 0x600004b Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction);
    // RVA: 0x63b0400 VA: 0x1863b0400 Token: 0x600004c Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Ray& ray, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b0110 VA: 0x1863b0110 Token: 0x600004d Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Ray& ray, float& maxDistance, int& layerMask);
    // RVA: 0x63b0070 VA: 0x1863b0070 Token: 0x600004e Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Ray& ray, float& maxDistance);
    // RVA: 0x63b05f0 VA: 0x1863b05f0 Token: 0x600004f Flags: 0x96
    UnityEngine.RaycastHit[] RaycastAll(UnityEngine.Ray& ray);
    // RVA: 0x63b0a90 VA: 0x1863b0a90 Token: 0x6000050 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Ray& ray, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b0810 VA: 0x1863b0810 Token: 0x6000051 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Ray& ray, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask);
    // RVA: 0x63b0680 VA: 0x1863b0680 Token: 0x6000052 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Ray& ray, UnityEngine.RaycastHit[] results, float& maxDistance);
    // RVA: 0x63b0750 VA: 0x1863b0750 Token: 0x6000053 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Ray& ray, UnityEngine.RaycastHit[] results);
    // RVA: 0x63b0b70 VA: 0x1863b0b70 Token: 0x6000054 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b09b0 VA: 0x1863b09b0 Token: 0x6000055 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask);
    // RVA: 0x63b08e0 VA: 0x1863b08e0 Token: 0x6000056 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results, float& maxDistance);
    // RVA: 0x63b0c50 VA: 0x1863b0c50 Token: 0x6000057 Flags: 0x96
    int& RaycastNonAlloc(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results);
    // RVA: 0x63b24a0 VA: 0x1863b24a0 Token: 0x6000058 Flags: 0x96
    void& SyncTransforms();
    // RVA: 0x63b2640 VA: 0x1863b2640 Token: 0x6000059 Flags: 0x896
    bool& get_reuseCollisionCallbacks();
    // RVA: 0x63aff00 VA: 0x1863aff00 Token: 0x600005a Flags: 0x91
    bool& Query_ComputePenetration(UnityEngine.Collider colliderA, UnityEngine.Vector3& positionA, UnityEngine.Quaternion& rotationA, UnityEngine.Collider colliderB, UnityEngine.Vector3& positionB, UnityEngine.Quaternion& rotationB, UnityEngine.Vector3 direction, float distance);
    // RVA: 0x63af270 VA: 0x1863af270 Token: 0x600005b Flags: 0x96
    bool& ComputePenetration(UnityEngine.Collider colliderA, UnityEngine.Vector3& positionA, UnityEngine.Quaternion& rotationA, UnityEngine.Collider colliderB, UnityEngine.Vector3& positionB, UnityEngine.Quaternion& rotationB, UnityEngine.Vector3 direction, float distance);
    // RVA: 0x63afcc0 VA: 0x1863afcc0 Token: 0x600005c Flags: 0x96
    int& OverlapSphereNonAlloc(UnityEngine.Vector3& position, float& radius, UnityEngine.Collider[] results, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63afbc0 VA: 0x1863afbc0 Token: 0x600005d Flags: 0x96
    int& OverlapSphereNonAlloc(UnityEngine.Vector3& position, float& radius, UnityEngine.Collider[] results, int& layerMask);
    // RVA: 0x63b20d0 VA: 0x1863b20d0 Token: 0x600005e Flags: 0x96
    int& SphereCastNonAlloc(UnityEngine.Vector3& origin, float& radius, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63b22a0 VA: 0x1863b22a0 Token: 0x600005f Flags: 0x96
    int& SphereCastNonAlloc(UnityEngine.Vector3& origin, float& radius, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask);
    // RVA: 0x63af5a0 VA: 0x1863af5a0 Token: 0x6000060 Flags: 0x93
    UnityEngine.Collider GetColliderByInstanceID(UnityEngine.EntityId& entityId);
    // RVA: 0x63af4e0 VA: 0x1863af4e0 Token: 0x6000061 Flags: 0x93
    UnityEngine.Component GetBodyByInstanceID(UnityEngine.EntityId& entityId);
    // RVA: 0x63b1e50 VA: 0x1863b1e50 Token: 0x6000062 Flags: 0x91
    void& SendOnCollisionEnter(UnityEngine.Component component, UnityEngine.Collision collision);
    // RVA: 0x63b2030 VA: 0x1863b2030 Token: 0x6000063 Flags: 0x91
    void& SendOnCollisionStay(UnityEngine.Component component, UnityEngine.Collision collision);
    // RVA: 0x63b1f40 VA: 0x1863b1f40 Token: 0x6000064 Flags: 0x91
    void& SendOnCollisionExit(UnityEngine.Component component, UnityEngine.Collision collision);
    // RVA: 0x63afa10 VA: 0x1863afa10 Token: 0x6000065 Flags: 0x91
    void& OnSceneContact(UnityEngine.PhysicsScene& scene, IntPtr& buffer, int& count);
    // RVA: 0x63b19e0 VA: 0x1863b19e0 Token: 0x6000066 Flags: 0x91
    void& ReportContacts(ReadOnly<...>& array);
    // RVA: 0x63af620 VA: 0x1863af620 Token: 0x6000067 Flags: 0x91
    UnityEngine.Collision GetCollisionToReport(UnityEngine.ContactPairHeader header, UnityEngine.ContactPair pair, bool& flipped);
    // RVA: 0x63b24d0 VA: 0x1863b24d0 Token: 0x6000068 Flags: 0x1891
    void& .cctor();
    // RVA: 0x63af7c0 VA: 0x1863af7c0 Token: 0x6000069 Flags: 0x91
    void& Internal_RaycastAll_Injected(UnityEngine.PhysicsScene physicsScene, UnityEngine.Ray ray, float& maxDistance, int& mask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction, UnityEngine.Bindings.BlittableArrayWrapper ret);
    // RVA: 0x63afe90 VA: 0x1863afe90 Token: 0x600006a Flags: 0x91
    bool& Query_ComputePenetration_Injected(IntPtr& colliderA, UnityEngine.Vector3 positionA, UnityEngine.Quaternion rotationA, IntPtr& colliderB, UnityEngine.Vector3 positionB, UnityEngine.Quaternion rotationB, UnityEngine.Vector3 direction, float distance);
    // RVA: 0x63af560 VA: 0x1863af560 Token: 0x600006b Flags: 0x91
    IntPtr& GetColliderByInstanceID_Injected(UnityEngine.EntityId entityId);
    // RVA: 0x63af4a0 VA: 0x1863af4a0 Token: 0x600006c Flags: 0x91
    IntPtr& GetBodyByInstanceID_Injected(UnityEngine.EntityId entityId);
    // RVA: 0x63b1e00 VA: 0x1863b1e00 Token: 0x600006d Flags: 0x91
    void& SendOnCollisionEnter_Injected(IntPtr& component, UnityEngine.Collision collision);
    // RVA: 0x63b1fe0 VA: 0x1863b1fe0 Token: 0x600006e Flags: 0x91
    void& SendOnCollisionStay_Injected(IntPtr& component, UnityEngine.Collision collision);
    // RVA: 0x63b1ef0 VA: 0x1863b1ef0 Token: 0x600006f Flags: 0x91
    void& SendOnCollisionExit_Injected(IntPtr& component, UnityEngine.Collision collision);
}

// TypeDefIndex: 36048 Token: 0x200000b
class UnityEngine.ModifiableContactPair : System.ValueType {
    IntPtr& actor; // 0x10
    IntPtr& otherActor; // 0x18
    IntPtr& shape; // 0x20
    IntPtr& otherShape; // 0x28
    UnityEngine.Quaternion& rotation; // 0x30
    UnityEngine.Vector3& position; // 0x40
    UnityEngine.Quaternion& otherRotation; // 0x4c
    UnityEngine.Vector3& otherPosition; // 0x5c
    int& numContacts; // 0x68
    IntPtr& contacts; // 0x70
}

// TypeDefIndex: 36049 Token: 0x200000c
class UnityEngine.MeshColliderCookingOptions : int& {
    int& value__; // 0x10
    UnityEngine.MeshColliderCookingOptions& None; // 0x0
    UnityEngine.MeshColliderCookingOptions& InflateConvexMesh; // 0x0
    UnityEngine.MeshColliderCookingOptions& CookForFasterSimulation; // 0x0
    UnityEngine.MeshColliderCookingOptions& EnableMeshCleaning; // 0x0
    UnityEngine.MeshColliderCookingOptions& WeldColocatedVertices; // 0x0
    UnityEngine.MeshColliderCookingOptions& UseFastMidphase; // 0x0
}

// TypeDefIndex: 36050 Token: 0x200000d
class UnityEngine.MeshCollider : UnityEngine.Collider {
    // RVA: 0x63addf0 VA: 0x1863addf0 Token: 0x6000072 Flags: 0x886
    UnityEngine.Mesh get_sharedMesh();
    // RVA: 0x63ae090 VA: 0x1863ae090 Token: 0x6000073 Flags: 0x886
    void& set_sharedMesh(UnityEngine.Mesh value);
    // RVA: 0x63adc70 VA: 0x1863adc70 Token: 0x6000074 Flags: 0x886
    bool& get_convex();
    // RVA: 0x63adee0 VA: 0x1863adee0 Token: 0x6000075 Flags: 0x886
    void& set_convex(bool& value);
    // RVA: 0x63add30 VA: 0x1863add30 Token: 0x6000076 Flags: 0x886
    UnityEngine.MeshColliderCookingOptions& get_cookingOptions();
    // RVA: 0x63adfb0 VA: 0x1863adfb0 Token: 0x6000077 Flags: 0x886
    void& set_cookingOptions(UnityEngine.MeshColliderCookingOptions& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000078 Flags: 0x1886
    void& .ctor();
    // RVA: 0x63addb0 VA: 0x1863addb0 Token: 0x6000079 Flags: 0x91
    IntPtr& get_sharedMesh_Injected(IntPtr& _unity_self);
    // RVA: 0x63ae040 VA: 0x1863ae040 Token: 0x600007a Flags: 0x91
    void& set_sharedMesh_Injected(IntPtr& _unity_self, IntPtr& value);
    // RVA: 0x63adc30 VA: 0x1863adc30 Token: 0x600007b Flags: 0x91
    bool& get_convex_Injected(IntPtr& _unity_self);
    // RVA: 0x63ade90 VA: 0x1863ade90 Token: 0x600007c Flags: 0x91
    void& set_convex_Injected(IntPtr& _unity_self, bool& value);
    // RVA: 0x63adcf0 VA: 0x1863adcf0 Token: 0x600007d Flags: 0x91
    UnityEngine.MeshColliderCookingOptions& get_cookingOptions_Injected(IntPtr& _unity_self);
    // RVA: 0x63adf70 VA: 0x1863adf70 Token: 0x600007e Flags: 0x91
    void& set_cookingOptions_Injected(IntPtr& _unity_self, UnityEngine.MeshColliderCookingOptions& value);
}

// TypeDefIndex: 36051 Token: 0x200000e
class UnityEngine.QueryTriggerInteraction : int& {
    int& value__; // 0x10
    UnityEngine.QueryTriggerInteraction& UseGlobal; // 0x0
    UnityEngine.QueryTriggerInteraction& Ignore; // 0x0
    UnityEngine.QueryTriggerInteraction& Collide; // 0x0
}

// TypeDefIndex: 36052 Token: 0x200000f
class UnityEngine.ContactPairHeader : System.ValueType {
    UnityEngine.EntityId& m_BodyID; // 0x10
    UnityEngine.EntityId& m_OtherBodyID; // 0x14
    IntPtr& m_StartPtr; // 0x18
    uint& m_NbPairs; // 0x20
    UnityEngine.CollisionPairHeaderFlags& m_Flags; // 0x24
    UnityEngine.Vector3& m_ThisBodyLinearVelocity; // 0x28
    UnityEngine.Vector3& m_ThisBodyAngularVelocity; // 0x34
    UnityEngine.Vector3& m_OtherBodyLinearVelocity; // 0x40
    UnityEngine.Vector3& m_OtherBodyAngularVelocity; // 0x4c
    // RVA: 0x63ad7c0 VA: 0x1863ad7c0 Token: 0x600007f Flags: 0x886
    UnityEngine.Component get_body();
    // RVA: 0x63ad830 VA: 0x1863ad830 Token: 0x6000080 Flags: 0x886
    UnityEngine.Component get_otherBody();
    // RVA: 0x9926e0 VA: 0x1809926e0 Token: 0x6000081 Flags: 0x886
    UnityEngine.Vector3& get_bodyLinearVelocity();
    // RVA: 0xb85c80 VA: 0x180b85c80 Token: 0x6000082 Flags: 0x886
    UnityEngine.Vector3& get_otherBodyLinearVelocity();
    // RVA: 0x63ad810 VA: 0x1863ad810 Token: 0x6000083 Flags: 0x883
    bool& get_hasRemovedBody();
    // RVA: 0x63ad7b0 VA: 0x1863ad7b0 Token: 0x6000084 Flags: 0x86
    UnityEngine.ContactPair GetContactPair(int& index);
    // RVA: 0x63ad730 VA: 0x1863ad730 Token: 0x6000085 Flags: 0x83
    UnityEngine.ContactPair* GetContactPair_Internal(int& index);
}

// TypeDefIndex: 36053 Token: 0x2000010
class UnityEngine.ContactPair : System.ValueType {
    UnityEngine.EntityId& m_ColliderID; // 0x10
    UnityEngine.EntityId& m_OtherColliderID; // 0x14
    IntPtr& m_StartPtr; // 0x18
    uint& m_NbPoints; // 0x20
    UnityEngine.CollisionPairFlags& m_Flags; // 0x24
    UnityEngine.CollisionPairEventFlags& m_Events; // 0x26
    UnityEngine.Vector3& m_ImpulseSum; // 0x28
    // RVA: 0x63adb00 VA: 0x1863adb00 Token: 0x6000086 Flags: 0x886
    UnityEngine.Collider get_collider();
    // RVA: 0x63adbb0 VA: 0x1863adbb0 Token: 0x6000087 Flags: 0x886
    UnityEngine.Collider get_otherCollider();
    // RVA: 0x63adb80 VA: 0x1863adb80 Token: 0x6000088 Flags: 0x886
    bool& get_isCollisionEnter();
    // RVA: 0x63adb90 VA: 0x1863adb90 Token: 0x6000089 Flags: 0x886
    bool& get_isCollisionExit();
    // RVA: 0x63adba0 VA: 0x1863adba0 Token: 0x600008a Flags: 0x886
    bool& get_isCollisionStay();
    // RVA: 0x63ad810 VA: 0x1863ad810 Token: 0x600008b Flags: 0x883
    bool& get_hasRemovedCollider();
    // RVA: 0x63ad880 VA: 0x1863ad880 Token: 0x600008c Flags: 0x83
    int& ExtractContactsArray(UnityEngine.ContactPoint[] managedContainer, bool& flipped);
    // RVA: 0x63adaf0 VA: 0x1863adaf0 Token: 0x600008d Flags: 0x86
    UnityEngine.ContactPairPoint GetContactPoint(int& index);
    // RVA: 0x63ada70 VA: 0x1863ada70 Token: 0x600008e Flags: 0x83
    UnityEngine.ContactPairPoint* GetContactPoint_Internal(int& index);
}

// TypeDefIndex: 36054 Token: 0x2000011
class UnityEngine.ContactPairPoint : System.ValueType {
    UnityEngine.Vector3& m_Position; // 0x10
    float& m_Separation; // 0x1c
    UnityEngine.Vector3& m_Normal; // 0x20
    uint& m_InternalFaceIndex0; // 0x2c
    UnityEngine.Vector3& m_Impulse; // 0x30
    uint& m_InternalFaceIndex1; // 0x3c
    // RVA: 0xc994e0 VA: 0x180c994e0 Token: 0x600008f Flags: 0x886
    UnityEngine.Vector3& get_position();
    // RVA: 0x900d70 VA: 0x180900d70 Token: 0x6000090 Flags: 0x886
    float& get_separation();
    // RVA: 0x97e9f0 VA: 0x18097e9f0 Token: 0x6000091 Flags: 0x886
    UnityEngine.Vector3& get_normal();
    // RVA: 0x9947b0 VA: 0x1809947b0 Token: 0x6000092 Flags: 0x886
    UnityEngine.Vector3& get_impulse();
}

// TypeDefIndex: 36055 Token: 0x2000012
class UnityEngine.CollisionPairHeaderFlags : ushort& {
    ushort& value__; // 0x10
    UnityEngine.CollisionPairHeaderFlags& RemovedActor; // 0x0
    UnityEngine.CollisionPairHeaderFlags& RemovedOtherActor; // 0x0
}

// TypeDefIndex: 36056 Token: 0x2000013
class UnityEngine.CollisionPairFlags : ushort& {
    ushort& value__; // 0x10
    UnityEngine.CollisionPairFlags& RemovedShape; // 0x0
    UnityEngine.CollisionPairFlags& RemovedOtherShape; // 0x0
    UnityEngine.CollisionPairFlags& ActorPairHasFirstTouch; // 0x0
    UnityEngine.CollisionPairFlags& ActorPairLostTouch; // 0x0
    UnityEngine.CollisionPairFlags& InternalHasImpulses; // 0x0
    UnityEngine.CollisionPairFlags& InternalContactsAreFlipped; // 0x0
}

// TypeDefIndex: 36057 Token: 0x2000014
class UnityEngine.CollisionPairEventFlags : ushort& {
    ushort& value__; // 0x10
    UnityEngine.CollisionPairEventFlags& SolveContacts; // 0x0
    UnityEngine.CollisionPairEventFlags& ModifyContacts; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyTouchFound; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyTouchPersists; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyTouchLost; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyTouchCCD; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyThresholdForceFound; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyThresholdForcePersists; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyThresholdForceLost; // 0x0
    UnityEngine.CollisionPairEventFlags& NotifyContactPoint; // 0x0
    UnityEngine.CollisionPairEventFlags& DetectDiscreteContact; // 0x0
    UnityEngine.CollisionPairEventFlags& DetectCCDContact; // 0x0
    UnityEngine.CollisionPairEventFlags& PreSolverVelocity; // 0x0
    UnityEngine.CollisionPairEventFlags& PostSolverVelocity; // 0x0
    UnityEngine.CollisionPairEventFlags& ContactEventPose; // 0x0
    UnityEngine.CollisionPairEventFlags& NextFree; // 0x0
    UnityEngine.CollisionPairEventFlags& ContactDefault; // 0x0
    UnityEngine.CollisionPairEventFlags& TriggerDefault; // 0x0
}

// TypeDefIndex: 36058 Token: 0x2000015
class UnityEngine.PhysicsScene : System.ValueType {
    int& m_index; // 0x10
    int& m_version; // 0x14
    // RVA: 0x63af1f0 VA: 0x1863af1f0 Token: 0x6000093 Flags: 0xc6
    string ToString();
    // RVA: 0x62d0e50 VA: 0x1862d0e50 Token: 0x6000094 Flags: 0x896
    bool& op_Equality(UnityEngine.PhysicsScene& lhs, UnityEngine.PhysicsScene& rhs);
    // RVA: 0x63ae400 VA: 0x1863ae400 Token: 0x6000095 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x63ae350 VA: 0x1863ae350 Token: 0x6000096 Flags: 0xc6
    bool& Equals(object other);
    // RVA: 0x63ae330 VA: 0x1863ae330 Token: 0x6000097 Flags: 0x1e6
    bool& Equals(UnityEngine.PhysicsScene& other);
    // RVA: 0x63ae9b0 VA: 0x1863ae9b0 Token: 0x6000098 Flags: 0x86
    bool& IsValid();
    // RVA: 0x63ae970 VA: 0x1863ae970 Token: 0x6000099 Flags: 0x91
    bool& IsValid_Internal(UnityEngine.PhysicsScene& physicsScene);
    // RVA: 0x2b5a570 VA: 0x182b5a570 Token: 0x600009a Flags: 0x93
    UnityEngine.PhysicsScene& GetDefaultScene();
    // RVA: 0x63aed90 VA: 0x1863aed90 Token: 0x600009b Flags: 0x86
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae650 VA: 0x1863ae650 Token: 0x600009c Flags: 0x91
    bool& Internal_RaycastTest(UnityEngine.PhysicsScene& physicsScene, UnityEngine.Ray& ray, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63aeef0 VA: 0x1863aeef0 Token: 0x600009d Flags: 0x86
    bool& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit hitInfo, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae730 VA: 0x1863ae730 Token: 0x600009e Flags: 0x91
    bool& Internal_Raycast(UnityEngine.PhysicsScene& physicsScene, UnityEngine.Ray& ray, float& maxDistance, UnityEngine.RaycastHit hit, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63aeb50 VA: 0x1863aeb50 Token: 0x600009f Flags: 0x86
    int& Raycast(UnityEngine.Vector3& origin, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] raycastHits, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae4e0 VA: 0x1863ae4e0 Token: 0x60000a0 Flags: 0x91
    int& Internal_RaycastNonAlloc(UnityEngine.PhysicsScene& physicsScene, UnityEngine.Ray& ray, UnityEngine.RaycastHit[] raycastHits, float& maxDistance, int& mask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae810 VA: 0x1863ae810 Token: 0x60000a1 Flags: 0x91
    int& Internal_SphereCastNonAlloc(UnityEngine.PhysicsScene& physicsScene, UnityEngine.Vector3& origin, float& radius, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] raycastHits, float& maxDistance, int& mask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63af070 VA: 0x1863af070 Token: 0x60000a2 Flags: 0x86
    int& SphereCast(UnityEngine.Vector3& origin, float& radius, UnityEngine.Vector3& direction, UnityEngine.RaycastHit[] results, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63aea60 VA: 0x1863aea60 Token: 0x60000a3 Flags: 0x91
    int& OverlapSphereNonAlloc_Internal(UnityEngine.PhysicsScene& physicsScene, UnityEngine.Vector3& position, float& radius, UnityEngine.Collider[] results, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63aead0 VA: 0x1863aead0 Token: 0x60000a4 Flags: 0x86
    int& OverlapSphere(UnityEngine.Vector3& position, float& radius, UnityEngine.Collider[] results, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae930 VA: 0x1863ae930 Token: 0x60000a5 Flags: 0x91
    bool& IsValid_Internal_Injected(UnityEngine.PhysicsScene physicsScene);
    // RVA: 0x63ae5e0 VA: 0x1863ae5e0 Token: 0x60000a6 Flags: 0x91
    bool& Internal_RaycastTest_Injected(UnityEngine.PhysicsScene physicsScene, UnityEngine.Ray ray, float& maxDistance, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae6c0 VA: 0x1863ae6c0 Token: 0x60000a7 Flags: 0x91
    bool& Internal_Raycast_Injected(UnityEngine.PhysicsScene physicsScene, UnityEngine.Ray ray, float& maxDistance, UnityEngine.RaycastHit hit, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae470 VA: 0x1863ae470 Token: 0x60000a8 Flags: 0x91
    int& Internal_RaycastNonAlloc_Injected(UnityEngine.PhysicsScene physicsScene, UnityEngine.Ray ray, UnityEngine.Bindings.ManagedSpanWrapper raycastHits, float& maxDistance, int& mask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae7a0 VA: 0x1863ae7a0 Token: 0x60000a9 Flags: 0x91
    int& Internal_SphereCastNonAlloc_Injected(UnityEngine.PhysicsScene physicsScene, UnityEngine.Vector3 origin, float& radius, UnityEngine.Vector3 direction, UnityEngine.Bindings.ManagedSpanWrapper raycastHits, float& maxDistance, int& mask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
    // RVA: 0x63ae9f0 VA: 0x1863ae9f0 Token: 0x60000aa Flags: 0x91
    int& OverlapSphereNonAlloc_Internal_Injected(UnityEngine.PhysicsScene physicsScene, UnityEngine.Vector3 position, float& radius, UnityEngine.Collider[] results, int& layerMask, UnityEngine.QueryTriggerInteraction& queryTriggerInteraction);
}

// TypeDefIndex: 36059 Token: 0x2000016
class UnityEngine.PhysicsSceneExtensions : object {
    // RVA: 0x63ae1f0 VA: 0x1863ae1f0 Token: 0x60000ab Flags: 0x96
    UnityEngine.PhysicsScene& GetPhysicsScene(UnityEngine.SceneManagement.Scene& scene);
    // RVA: 0x63ae1a0 VA: 0x1863ae1a0 Token: 0x60000ac Flags: 0x91
    UnityEngine.PhysicsScene& GetPhysicsScene_Internal(UnityEngine.SceneManagement.Scene& scene);
    // RVA: 0x63ae150 VA: 0x1863ae150 Token: 0x60000ad Flags: 0x91
    void& GetPhysicsScene_Internal_Injected(UnityEngine.SceneManagement.Scene scene, UnityEngine.PhysicsScene ret);
}

// TypeDefIndex: 36060 Token: 0x2000017
class UnityEngine.RaycastHit : System.ValueType {
    UnityEngine.Vector3& m_Point; // 0x10
    UnityEngine.Vector3& m_Normal; // 0x1c
    uint& m_FaceID; // 0x28
    float& m_Distance; // 0x2c
    UnityEngine.Vector2& m_UV; // 0x30
    UnityEngine.EntityId& m_Collider; // 0x38
    // RVA: 0x63b2670 VA: 0x1863b2670 Token: 0x60000ae Flags: 0x886
    UnityEngine.Collider get_collider();
    // RVA: 0x6227b90 VA: 0x186227b90 Token: 0x60000af Flags: 0x886
    UnityEngine.Vector3& get_point();
    // RVA: 0x12571f0 VA: 0x1812571f0 Token: 0x60000b0 Flags: 0x886
    void& set_point(UnityEngine.Vector3& value);
    // RVA: 0x6227b70 VA: 0x186227b70 Token: 0x60000b1 Flags: 0x886
    UnityEngine.Vector3& get_normal();
    // RVA: 0x59881e0 VA: 0x1859881e0 Token: 0x60000b2 Flags: 0x886
    void& set_normal(UnityEngine.Vector3& value);
    // RVA: 0x61f1b00 VA: 0x1861f1b00 Token: 0x60000b3 Flags: 0x886
    float& get_distance();
    // RVA: 0x91d460 VA: 0x18091d460 Token: 0x60000b4 Flags: 0x886
    void& set_distance(float& value);
    // RVA: 0x63b2820 VA: 0x1863b2820 Token: 0x60000b5 Flags: 0x886
    UnityEngine.Transform get_transform();
    // RVA: 0x63b2710 VA: 0x1863b2710 Token: 0x60000b6 Flags: 0x886
    UnityEngine.Rigidbody get_rigidbody();
}

// TypeDefIndex: 36061 Token: 0x2000018
class UnityEngine.Rigidbody : UnityEngine.Component {
    // RVA: 0x63b2950 VA: 0x1863b2950 Token: 0x60000b7 Flags: 0x886
    UnityEngine.Vector3& get_linearVelocity();
    // RVA: 0x63b2a30 VA: 0x1863b2a30 Token: 0x60000b8 Flags: 0x886
    float& get_mass();
    // RVA: 0x63b2be0 VA: 0x1863b2be0 Token: 0x60000b9 Flags: 0x886
    void& set_isKinematic(bool& value);
    // RVA: 0x63b2b00 VA: 0x1863b2b00 Token: 0x60000ba Flags: 0x886
    void& set_detectCollisions(bool& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60000bb Flags: 0x1886
    void& .ctor();
    // RVA: 0x63b2900 VA: 0x1863b2900 Token: 0x60000bc Flags: 0x91
    void& get_linearVelocity_Injected(IntPtr& _unity_self, UnityEngine.Vector3 ret);
    // RVA: 0x63b29f0 VA: 0x1863b29f0 Token: 0x60000bd Flags: 0x91
    float& get_mass_Injected(IntPtr& _unity_self);
    // RVA: 0x63b2b90 VA: 0x1863b2b90 Token: 0x60000be Flags: 0x91
    void& set_isKinematic_Injected(IntPtr& _unity_self, bool& value);
    // RVA: 0x63b2ab0 VA: 0x1863b2ab0 Token: 0x60000bf Flags: 0x91
    void& set_detectCollisions_Injected(IntPtr& _unity_self, bool& value);
}

// TypeDefIndex: 36062 Token: 0x2000019
class UnityEngine.SphereCollider : UnityEngine.Collider {
    // RVA: 0x63b2cc0 VA: 0x1863b2cc0 Token: 0x60000c0 Flags: 0x886
    UnityEngine.Vector3& get_center();
    // RVA: 0x63b2e70 VA: 0x1863b2e70 Token: 0x60000c1 Flags: 0x886
    void& set_center(UnityEngine.Vector3& value);
    // RVA: 0x63b2da0 VA: 0x1863b2da0 Token: 0x60000c2 Flags: 0x886
    float& get_radius();
    // RVA: 0x63b2f50 VA: 0x1863b2f50 Token: 0x60000c3 Flags: 0x886
    void& set_radius(float& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60000c4 Flags: 0x1886
    void& .ctor();
    // RVA: 0x63b2c70 VA: 0x1863b2c70 Token: 0x60000c5 Flags: 0x91
    void& get_center_Injected(IntPtr& _unity_self, UnityEngine.Vector3 ret);
    // RVA: 0x63b2e20 VA: 0x1863b2e20 Token: 0x60000c6 Flags: 0x91
    void& set_center_Injected(IntPtr& _unity_self, UnityEngine.Vector3 value);
    // RVA: 0x63b2d60 VA: 0x1863b2d60 Token: 0x60000c7 Flags: 0x91
    float& get_radius_Injected(IntPtr& _unity_self);
    // RVA: 0x63b2f00 VA: 0x1863b2f00 Token: 0x60000c8 Flags: 0x91
    void& set_radius_Injected(IntPtr& _unity_self, float& value);
}
