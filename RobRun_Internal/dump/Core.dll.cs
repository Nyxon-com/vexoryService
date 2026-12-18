// TypeDefIndex: 35383 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 35384 Token: 0x2000002
class Microsoft.CodeAnalysis.EmbeddedAttribute : System.Attribute {
    // RVA: 0x7b6c60 VA: 0x1807b6c60 Token: 0x6000001 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35385 Token: 0x2000003
class System.Runtime.CompilerServices.NullableAttribute : System.Attribute {
    byte[] NullableFlags; // 0x10
    // RVA: 0xf21840 VA: 0x180f21840 Token: 0x6000002 Flags: 0x1886
    void& .ctor(byte& );
    // RVA: 0x8e2a90 VA: 0x1808e2a90 Token: 0x6000003 Flags: 0x1886
    void& .ctor(byte[] );
}

// TypeDefIndex: 35386 Token: 0x2000004
class System.Runtime.CompilerServices.NullableContextAttribute : System.Attribute {
    byte& Flag; // 0x10
    // RVA: 0x8e2ad0 VA: 0x1808e2ad0 Token: 0x6000004 Flags: 0x1886
    void& .ctor(byte& );
}

// TypeDefIndex: 35387 Token: 0x2000006
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 35388 Token: 0x2000005
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0xf25c00 VA: 0x180f25c00 Token: 0x6000005 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000006 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35389 Token: 0x2000008
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`2<...> <>9__3_0; // 0x8
    // RVA: 0xf258e0 VA: 0x180f258e0 Token: 0x6000009 Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600000a Flags: 0x1886
    void& .ctor();
    // RVA: 0xf25720 VA: 0x180f25720 Token: 0x600000b Flags: 0x83
    string <get_Names>b__3_0(System.ValueTuple`2<...>& c);
}

// TypeDefIndex: 35390 Token: 0x2000007
class Utils.Builder.Scripts.Editor.Other.HitTypeValue : object {
    string[] _names; // 0x0
    int& Value; // 0x10
    // RVA: 0xf1fde0 VA: 0x180f1fde0 Token: 0x6000007 Flags: 0x896
    string[] get_Names();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000008 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35391 Token: 0x200000a
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`2<...> <>9__4_0; // 0x8
    System.Func`2<...> <>9__4_1; // 0x10
    System.Func`2<...> <>9__6_0; // 0x18
    System.Func`2<...> <>9__6_1; // 0x20
    // RVA: 0xf259c0 VA: 0x180f259c0 Token: 0x6000010 Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000011 Flags: 0x1886
    void& .ctor();
    // RVA: 0xf25730 VA: 0x180f25730 Token: 0x6000012 Flags: 0x83
    bool& <get_Values>b__4_0(System.Reflection.FieldInfo fi);
    // RVA: 0xf257a0 VA: 0x180f257a0 Token: 0x6000013 Flags: 0x83
    int& <get_Values>b__4_1(System.Reflection.FieldInfo c);
    // RVA: 0xf25730 VA: 0x180f25730 Token: 0x6000014 Flags: 0x83
    bool& <get_Names>b__6_0(System.Reflection.FieldInfo fi);
    // RVA: 0xf25770 VA: 0x180f25770 Token: 0x6000015 Flags: 0x83
    string <get_Names>b__6_1(System.Reflection.FieldInfo c);
}

// TypeDefIndex: 35392 Token: 0x2000009
class Utils.Builder.Scripts.Editor.Other.SurfaceTypeValue : object {
    int[] _values; // 0x0
    string[] _names; // 0x8
    byte& Value; // 0x10
    // RVA: 0xf23570 VA: 0x180f23570 Token: 0x600000c Flags: 0x896
    int[] get_Values();
    // RVA: 0xf232a0 VA: 0x180f232a0 Token: 0x600000d Flags: 0x896
    string[] get_Names();
    // RVA: 0xf23220 VA: 0x180f23220 Token: 0x600000e Flags: 0x96
    string GetName(int& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600000f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35393 Token: 0x200000b
class Core.CursorLockModel : object {
    System.Collections.Generic.SortedList`2<...> _locks; // 0x10
    // RVA: 0xf1d790 VA: 0x180f1d790 Token: 0x6000016 Flags: 0x86
    void& Add(Core.CursorLockKey& key, UnityEngine.CursorLockMode& mode);
    // RVA: 0xf1d800 VA: 0x180f1d800 Token: 0x6000017 Flags: 0x86
    void& Remove(Core.CursorLockKey& key);
    // RVA: 0xf1d8e0 VA: 0x180f1d8e0 Token: 0x6000018 Flags: 0x886
    UnityEngine.CursorLockMode& get_Value();
    // RVA: 0xf1d860 VA: 0x180f1d860 Token: 0x6000019 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35394 Token: 0x200000c
class Core.CursorLockKey : int& {
    int& value__; // 0x10
    Core.CursorLockKey& Battle; // 0x0
    Core.CursorLockKey& Focus; // 0x0
    Core.CursorLockKey& Codex; // 0x0
    Core.CursorLockKey& Dialog; // 0x0
    Core.CursorLockKey& SubDialog; // 0x0
    Core.CursorLockKey& ModalDialog; // 0x0
    Core.CursorLockKey& Death; // 0x0
    Core.CursorLockKey& SideMenu; // 0x0
    Core.CursorLockKey& Settings; // 0x0
    Core.CursorLockKey& ClanSettings; // 0x0
    Core.CursorLockKey& ClanSearch; // 0x0
    Core.CursorLockKey& VendorTree; // 0x0
    Core.CursorLockKey& Talk; // 0x0
    Core.CursorLockKey& Reputation; // 0x0
    Core.CursorLockKey& Tattoo; // 0x0
    Core.CursorLockKey& Reoulette; // 0x0
    Core.CursorLockKey& Processing; // 0x0
    Core.CursorLockKey& Achievements; // 0x0
    Core.CursorLockKey& Confirmation; // 0x0
    Core.CursorLockKey& Reconnect; // 0x0
    Core.CursorLockKey& Cheat; // 0x0
    Core.CursorLockKey& ClientBuildInspector; // 0x0
    Core.CursorLockKey& Crash; // 0x0
}

// TypeDefIndex: 35395 Token: 0x200000d
class Core.DataValues : object {
    Framework.Replication.Serializer.Stream.Write.WriteStreamSerializer _serializer; // 0x-80000000
    // RVA: 0xf1da00 VA: 0x180f1da00 Token: 0x600001a Flags: 0x96
    Framework.Value.Values.IValue ToValue(Framework.Replication.Data.IData data);
}

// TypeDefIndex: 35396 Token: 0x200000f
class .<Load>d__5 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Core.DeviceIdDataStorage <>4__this; // 0x20
    object <>u__1; // 0x28
    // RVA: 0xf24cd0 VA: 0x180f24cd0 Token: 0x600001f Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf25220 VA: 0x180f25220 Token: 0x6000020 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35397 Token: 0x200000e
class Core.DeviceIdDataStorage : object {
    string _path; // 0x10
    Core.IO.IFile _file; // 0x18
    Framework.Value.Format.IFormat _format; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x600001b Flags: 0x1886
    void& .ctor(string path, Core.IO.IFile file, Framework.Value.Format.IFormat format);
    // RVA: 0xf1dc60 VA: 0x180f1dc60 Token: 0x600001c Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Exist();
    // RVA: 0xf1dcb0 VA: 0x180f1dcb0 Token: 0x600001d Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Load();
    // RVA: 0xf1dd70 VA: 0x180f1dd70 Token: 0x600001e Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Save(string deviceId);
}

// TypeDefIndex: 35398 Token: 0x2000010
class Core.EnumExtension : object {
    // RVA: 0x0 VA: 0x0 Token: 0x6000021 Flags: 0x96
    T8057 Description(Core.IdentifiedProperty`1<...> identifiedProperty, Framework.Replication.Enum.ReadOnlyEnum`1<...> enum);
}

// TypeDefIndex: 35399 Token: 0x2000011
class Core.EnumValue`1 : object {
    T8058 <Value>k__BackingField; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000022 Flags: 0x9e6
    T8058 get_Value();
    // RVA: 0x0 VA: 0x0 Token: 0x6000023 Flags: 0x9e6
    void& set_Value(T8058 value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000024 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35400 Token: 0x2000012
class Core.EnumViewDescription : object {
    string <Id>k__BackingField; // 0x10
    string <Guid>k__BackingField; // 0x18
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000025 Flags: 0x9e6
    string get_Id();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000026 Flags: 0x881
    void& set_Id(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000027 Flags: 0x886
    string get_Guid();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000028 Flags: 0x881
    void& set_Guid(string value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000029 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35401 Token: 0x2000013
class Core.EnumViewDescriptions : UnityEngine.ScriptableObject {
    // RVA: 0x0 VA: 0x0 Token: 0x600002a Flags: 0x5c6
    bool& TryGetGuidById(string id, string guid);
    // RVA: 0x0 VA: 0x0 Token: 0x600002b Flags: 0x5c6
    bool& TryGetIdByGuid(string guid, string id);
    // RVA: 0x0 VA: 0x0 Token: 0x600002c Flags: 0x5c6
    System.Collections.Generic.IEnumerable`1<...> GetIds();
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x600002d Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 35402 Token: 0x2000014
class Core.EnumViewDescriptions`1 : Core.EnumViewDescriptions {
    System.Collections.Generic.List`1<...> <List>k__BackingField; // 0x0
    System.Collections.Generic.Dictionary`2<...> _dictionary; // 0x0
    System.Collections.Generic.Dictionary`2<...> _guidById; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x600002e Flags: 0x886
    System.Collections.Generic.List`1<...> get_List();
    // RVA: 0x0 VA: 0x0 Token: 0x600002f Flags: 0x881
    void& set_List(System.Collections.Generic.List`1<...> value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000030 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnBeforeSerialize();
    // RVA: 0x0 VA: 0x0 Token: 0x6000031 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnAfterDeserialize();
    // RVA: 0x0 VA: 0x0 Token: 0x6000032 Flags: 0xc6
    bool& TryGetGuidById(string id, string guid);
    // RVA: 0x0 VA: 0x0 Token: 0x6000033 Flags: 0xc6
    bool& TryGetIdByGuid(string guid, string id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000034 Flags: 0xc6
    System.Collections.Generic.IEnumerable`1<...> GetIds();
    // RVA: 0x0 VA: 0x0 Token: 0x6000035 Flags: 0x886
    T8059 get_Item(string guid);
    // RVA: 0x0 VA: 0x0 Token: 0x6000036 Flags: 0x884
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x6000037 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 35403 Token: 0x2000015
class Core.EnumViewDescriptionsProperty`1 : object {
    string _guid; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000038 Flags: 0x886
    string get_Guid();
    // RVA: 0x0 VA: 0x0 Token: 0x6000039 Flags: 0x1886
    void& .ctor();
    // RVA: 0x0 VA: 0x0 Token: 0x600003a Flags: 0x1886
    void& .ctor(string guid);
}

// TypeDefIndex: 35404 Token: 0x2000017
class .RollbackLayerAssignment : object {
    System.Collections.Generic.List`1<...> _gameObjects; // 0x10
    int& _layer; // 0x18
    bool& _isDisposed; // 0x1c
    // RVA: 0x7aa8f0 VA: 0x1807aa8f0 Token: 0x6000057 Flags: 0x1886
    void& .ctor(System.Collections.Generic.List`1<...> gameObjects, int& layer);
    // RVA: 0xf22360 VA: 0x180f22360 Token: 0x6000058 Flags: 0x1e6
    void& Dispose();
}

// TypeDefIndex: 35405 Token: 0x2000016
class Core.Extensions : object {
    UnityEngine.Vector3[] _corners; // 0x0
    // RVA: 0xf1f690 VA: 0x180f1f690 Token: 0x600003b Flags: 0x96
    UnityEngine.Vector3& Vector3(UnityEngine.Vector2& vector2);
    // RVA: 0xc38d00 VA: 0x180c38d00 Token: 0x600003c Flags: 0x96
    UnityEngine.Vector2& Vector2(UnityEngine.Vector3& vector3);
    // RVA: 0xf1ecb0 VA: 0x180f1ecb0 Token: 0x600003d Flags: 0x96
    long& Get(Framework.Core.Now.INow now);
    // RVA: 0x0 VA: 0x0 Token: 0x600003e Flags: 0x96
    T8061 Random(Framework.Replication.Enum.ReadOnlyEnum`1<...> enum);
    // RVA: 0xf1ef60 VA: 0x180f1ef60 Token: 0x600003f Flags: 0x96
    void& SetActive(UnityEngine.Component monoBehaviour, bool& isActive);
    // RVA: 0xf1edb0 VA: 0x180f1edb0 Token: 0x6000040 Flags: 0x96
    void& SetActive(UnityEngine.Component[] components, bool& isActive);
    // RVA: 0xf1ed60 VA: 0x180f1ed60 Token: 0x6000041 Flags: 0x96
    void& SetActive(UnityEngine.GameObject go, bool& isActive);
    // RVA: 0xf1ee90 VA: 0x180f1ee90 Token: 0x6000042 Flags: 0x96
    void& SetActive(UnityEngine.GameObject[] objects, bool& isActive);
    // RVA: 0xf1efb0 VA: 0x180f1efb0 Token: 0x6000043 Flags: 0x96
    void& SetEnabled(UnityEngine.Behaviour behaviour, bool& isEnabled);
    // RVA: 0xf1f000 VA: 0x180f1f000 Token: 0x6000044 Flags: 0x96
    void& SetLayerRecursively(UnityEngine.GameObject go, int& layer, string tag, int& excludingLayer);
    // RVA: 0xf1f4a0 VA: 0x180f1f4a0 Token: 0x6000045 Flags: 0x96
    System.IDisposable SwitchLayerToLayerRecursively(UnityEngine.GameObject go, int& layerFrom, int& layerTo);
    // RVA: 0xf1e1a0 VA: 0x180f1e1a0 Token: 0x6000046 Flags: 0x91
    void& GatherTransformsWithLayer(System.Collections.Generic.List`1<...> gameObjects, UnityEngine.GameObject root, int& layer);
    // RVA: 0xf1e120 VA: 0x180f1e120 Token: 0x6000047 Flags: 0x96
    long& Clamp(long& value, long& min, long& max);
    // RVA: 0xf1e960 VA: 0x180f1e960 Token: 0x6000048 Flags: 0x96
    UnityEngine.Vector2& GetWorldPosition(UnityEngine.RectTransform transform);
    // RVA: 0xf1e810 VA: 0x180f1e810 Token: 0x6000049 Flags: 0x96
    UnityEngine.Vector2& GetWorldPositionYInverse(UnityEngine.RectTransform transform);
    // RVA: 0xf1ec10 VA: 0x180f1ec10 Token: 0x600004a Flags: 0x96
    UnityEngine.Vector2& GetWorldSize(UnityEngine.RectTransform transform);
    // RVA: 0xf1eab0 VA: 0x180f1eab0 Token: 0x600004b Flags: 0x96
    UnityEngine.Rect& GetWorldRect(UnityEngine.RectTransform transform);
    // RVA: 0xf1f6c0 VA: 0x180f1f6c0 Token: 0x600004c Flags: 0x96
    UnityEngine.Vector2& WorldToNormalizedUnclamped(UnityEngine.RectTransform transform, UnityEngine.Vector2& worldPos);
    // RVA: 0xf1f140 VA: 0x180f1f140 Token: 0x600004d Flags: 0x96
    void& SetPivotWithWorldPositionStays(UnityEngine.RectTransform transform, UnityEngine.Vector2& pivot);
    // RVA: 0xf1e700 VA: 0x180f1e700 Token: 0x600004e Flags: 0x96
    UnityEngine.Vector2& GetWorldPositionIgnorePivot(UnityEngine.RectTransform transform, UnityEngine.Vector2& position);
    // RVA: 0xf1f340 VA: 0x180f1f340 Token: 0x600004f Flags: 0x96
    void& SetWorldPositionIgnorePivot(UnityEngine.RectTransform transform, UnityEngine.Vector2& position);
    // RVA: 0xf1e450 VA: 0x180f1e450 Token: 0x6000050 Flags: 0x96
    UnityEngine.Bounds& GetWorldBounds(UnityEngine.Bounds& localBounds, UnityEngine.Transform transform);
    // RVA: 0x0 VA: 0x0 Token: 0x6000051 Flags: 0x96
    T8062 FirstOrDefault(t0x1e[] source, System.Func`2<...> predicate);
    // RVA: 0x0 VA: 0x0 Token: 0x6000052 Flags: 0x96
    T8063 First(t0x1e[] source, System.Func`2<...> predicate);
    // RVA: 0x0 VA: 0x0 Token: 0x6000053 Flags: 0x96
    T8064 FirstOrDefault(System.Collections.Generic.List`1<...> source, System.Func`2<...> predicate);
    // RVA: 0x0 VA: 0x0 Token: 0x6000054 Flags: 0x96
    T8065 First(System.Collections.Generic.List`1<...> source, System.Func`2<...> predicate);
    // RVA: 0xf1e310 VA: 0x180f1e310 Token: 0x6000055 Flags: 0x96
    string GetFullName(UnityEngine.GameObject gameObject);
    // RVA: 0xf1f830 VA: 0x180f1f830 Token: 0x6000056 Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35406 Token: 0x2000019
class .<>c : object {
    <>c <>9; // 0x0
    // RVA: 0xf25950 VA: 0x180f25950 Token: 0x600005c Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600005d Flags: 0x1886
    void& .ctor();
    // RVA: 0xf256c0 VA: 0x180f256c0 Token: 0x600005e Flags: 0x83
    Framework.Value.Stream.IStream <.cctor>b__6_0(System.Buffers.IBufferWriter`1<...> buffer);
}

// TypeDefIndex: 35407 Token: 0x2000018
class Core.Formats : object {
    Framework.Value.Format.IFormat <MessagePack>k__BackingField; // 0x0
    Framework.Value.Format.IFormat <Json>k__BackingField; // 0x8
    // RVA: 0xf1fd90 VA: 0x180f1fd90 Token: 0x6000059 Flags: 0x896
    Framework.Value.Format.IFormat get_MessagePack();
    // RVA: 0xf1fd40 VA: 0x180f1fd40 Token: 0x600005a Flags: 0x896
    Framework.Value.Format.IFormat get_Json();
    // RVA: 0xf1fbc0 VA: 0x180f1fbc0 Token: 0x600005b Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35408 Token: 0x200001a
class Core.IDeviceIdDataStorage {
    // RVA: 0x0 VA: 0x0 Token: 0x600005f Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Exist();
    // RVA: 0x0 VA: 0x0 Token: 0x6000060 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Load();
    // RVA: 0x0 VA: 0x0 Token: 0x6000061 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Save(string deviceId);
}

// TypeDefIndex: 35409 Token: 0x200001b
class Core.IRegisterDisposable {
    // RVA: 0x0 VA: 0x0 Token: 0x6000062 Flags: 0xdc6
    bool& get_IsDisposed();
    // RVA: 0x0 VA: 0x0 Token: 0x6000063 Flags: 0x5c6
    void& Register(System.Action action);
}

// TypeDefIndex: 35410 Token: 0x200001c
class Core.IScheduler {
    // RVA: 0x0 VA: 0x0 Token: 0x6000064 Flags: 0x5c6
    UnityEngine.Coroutine StartCoroutine(System.Collections.IEnumerator enumerator);
    // RVA: 0x0 VA: 0x0 Token: 0x6000065 Flags: 0x5c6
    void& StopCoroutine(UnityEngine.Coroutine coroutine);
}

// TypeDefIndex: 35411 Token: 0x200001d
class Core.IdentifiedProperty`1 : object {
    string _id; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000066 Flags: 0x1886
    void& .ctor(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x6000067 Flags: 0x1886
    void& .ctor();
    // RVA: 0x0 VA: 0x0 Token: 0x6000068 Flags: 0x9e6
    string get_Id();
}

// TypeDefIndex: 35412 Token: 0x200001e
class Core.IdentifiedViewDescription`2 : object {
    Core.IdentifiedProperty`1<...> <Identified>k__BackingField; // 0x0
    T8068 <Description>k__BackingField; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000069 Flags: 0x886
    Core.IdentifiedProperty`1<...> get_Identified();
    // RVA: 0x0 VA: 0x0 Token: 0x600006a Flags: 0x881
    void& set_Identified(Core.IdentifiedProperty`1<...> value);
    // RVA: 0x0 VA: 0x0 Token: 0x600006b Flags: 0x9e6
    string get_Id();
    // RVA: 0x0 VA: 0x0 Token: 0x600006c Flags: 0x886
    T8068 get_Description();
    // RVA: 0x0 VA: 0x0 Token: 0x600006d Flags: 0x881
    void& set_Description(T8068 value);
    // RVA: 0x0 VA: 0x0 Token: 0x600006e Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 35413 Token: 0x200001f
class Core.JsonFormat : object {
    // RVA: 0xf20140 VA: 0x180f20140 Token: 0x600006f Flags: 0x1e6
    void& Encode(Framework.Value.Values.IValue value, System.Buffers.IBufferWriter`1<...> buffer);
    // RVA: 0xf1ffa0 VA: 0x180f1ffa0 Token: 0x6000070 Flags: 0x1e6
    Framework.Value.Values.IValue Decode(System.ReadOnlySpan`1<...>& data);
    // RVA: 0xf20a20 VA: 0x180f20a20 Token: 0x6000071 Flags: 0x1e6
    bool& TryDecode(System.ReadOnlySpan`1<...>& data, Framework.Value.Values.IValue value);
    // RVA: 0xf20370 VA: 0x180f20370 Token: 0x6000072 Flags: 0x91
    Framework.Value.Values.IValue ReadValue(System.Text.Json.JsonElement& element);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000073 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35414 Token: 0x2000021
class .ContainerState : int& {
    int& value__; // 0x10
    ContainerState& Array; // 0x0
    ContainerState& ObjectKey; // 0x0
    ContainerState& ObjectValue; // 0x0
}

// TypeDefIndex: 35415 Token: 0x2000020
class Core.JsonValueStream : object {
    System.Text.Json.Utf8JsonWriter _writer; // 0x10
    System.Collections.Generic.Stack`1<...> _containers; // 0x18
    // RVA: 0xf21340 VA: 0x180f21340 Token: 0x6000074 Flags: 0x1886
    void& .ctor(System.Text.Json.Utf8JsonWriter writer);
    // RVA: 0xf21000 VA: 0x180f21000 Token: 0x6000075 Flags: 0x1e6
    void& Write(bool& value);
    // RVA: 0xf20ef0 VA: 0x180f20ef0 Token: 0x6000076 Flags: 0x1e6
    void& Write(byte& value);
    // RVA: 0xf20f00 VA: 0x180f20f00 Token: 0x6000077 Flags: 0x1e6
    void& Write(short& value);
    // RVA: 0xf21330 VA: 0x180f21330 Token: 0x6000078 Flags: 0x1e6
    void& Write(int& value);
    // RVA: 0xf20f10 VA: 0x180f20f10 Token: 0x6000079 Flags: 0x1e6
    void& Write(long& value);
    // RVA: 0xf211a0 VA: 0x180f211a0 Token: 0x600007a Flags: 0x1e6
    void& Write(float& value);
    // RVA: 0xf20d50 VA: 0x180f20d50 Token: 0x600007b Flags: 0x1e6
    void& Write(double& value);
    // RVA: 0xf21090 VA: 0x180f21090 Token: 0x600007c Flags: 0x1e6
    void& Write(string value);
    // RVA: 0xf21040 VA: 0x180f21040 Token: 0x600007d Flags: 0x1e6
    void& Write(System.ReadOnlySpan`1<...>& value);
    // RVA: 0xf20ae0 VA: 0x180f20ae0 Token: 0x600007e Flags: 0x1e6
    void& BeginMap(uint& capacity);
    // RVA: 0xf20cc0 VA: 0x180f20cc0 Token: 0x600007f Flags: 0x1e6
    void& EndMap();
    // RVA: 0xf20a70 VA: 0x180f20a70 Token: 0x6000080 Flags: 0x1e6
    void& BeginList(uint& capacity);
    // RVA: 0xf20c60 VA: 0x180f20c60 Token: 0x6000081 Flags: 0x1e6
    void& EndList();
    // RVA: 0xf20d20 VA: 0x180f20d20 Token: 0x6000082 Flags: 0x1e6
    void& WriteNull();
    // RVA: 0xf213e0 VA: 0x180f213e0 Token: 0x6000083 Flags: 0x881
    bool& get_IsObjectKey();
    // RVA: 0xf20b50 VA: 0x180f20b50 Token: 0x6000084 Flags: 0x81
    void& BeginValue();
}

// TypeDefIndex: 35416 Token: 0x2000022
class Core.LayerId : object {
    int& Default; // 0x0
    int& Target; // 0x4
    int& TargetObstacle; // 0x8
    int& Player; // 0xc
    int& Npc; // 0x10
    int& Customize; // 0x14
    int& MainMenu; // 0x18
    int& Glass; // 0x1c
    int& Bush; // 0x20
    int& Smoke; // 0x24
    int& BuildingInterior; // 0x28
    int& SSRDoubleRenderer; // 0x2c
    int& LODTextureBaked; // 0x30
    int& Water; // 0x34
    int& WaterDepth; // 0x38
    int& Terrain; // 0x3c
    int& TerrainBuilderDefaultLayer; // 0x40
    int& TerrainBuilderCameraRenderLayer; // 0x44
    int& Dynamic; // 0x48
    int& Decals; // 0x4c
    int& Roulette; // 0x50
    int& WaterDynamicEffects; // 0x54
    // RVA: 0xf21450 VA: 0x180f21450 Token: 0x6000085 Flags: 0x96
    int& ToMask(int& layer);
    // RVA: 0xf21460 VA: 0x180f21460 Token: 0x6000086 Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35417 Token: 0x2000023
class Core.Tags : object {
    string CinemachineTarget; // 0x0
    string DontRemoveOnExport; // 0x8
    string UnpackOnExport; // 0x10
    string SkipBakingLODSubstitution; // 0x18
    string BakeLODSubstitutionOnBuild; // 0x20
    string BakeLODSubstitutionOnExport; // 0x28
    string Untagged; // 0x30
    // RVA: 0xf23840 VA: 0x180f23840 Token: 0x6000087 Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35418 Token: 0x2000025
class .<>c__DisplayClass7_0 : object {
    System.Type dataType; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000092 Flags: 0x1886
    void& .ctor();
    // RVA: 0x0 VA: 0x0 Token: 0x6000093 Flags: 0x83
    bool& <.cctor>b__0(System.Reflection.PropertyInfo x);
    // RVA: 0x0 VA: 0x0 Token: 0x6000094 Flags: 0x83
    bool& <.cctor>b__1(System.Reflection.FieldInfo x);
}

// TypeDefIndex: 35419 Token: 0x2000024
class Core.PropertySet`1 : object {
    t0x13[] _properties; // 0x0
    string _containerClassName; // 0x0
    string[] <Names>k__BackingField; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000088 Flags: 0x896
    System.Collections.Generic.IReadOnlyList`1<...> get_Properties();
    // RVA: 0x0 VA: 0x0 Token: 0x6000089 Flags: 0x896
    string[] get_Names();
    // RVA: 0x0 VA: 0x0 Token: 0x600008a Flags: 0x1891
    void& .cctor();
    // RVA: 0x0 VA: 0x0 Token: 0x600008b Flags: 0x96
    void& ValidateIndex(int index);
    // RVA: 0x0 VA: 0x0 Token: 0x600008c Flags: 0x96
    int& IndexOf(T8070 item);
    // RVA: 0x0 VA: 0x0 Token: 0x600008d Flags: 0x96
    string NameOf(int& index);
    // RVA: 0x0 VA: 0x0 Token: 0x600008e Flags: 0x96
    string ShortNameOf(int& index);
    // RVA: 0x0 VA: 0x0 Token: 0x600008f Flags: 0x96
    string NameOf(T8070 item);
    // RVA: 0x0 VA: 0x0 Token: 0x6000090 Flags: 0x96
    string ShortNameOf(T8070 item);
    // RVA: 0x0 VA: 0x0 Token: 0x6000091 Flags: 0x96
    T8070 Property(string name);
}

// TypeDefIndex: 35420 Token: 0x2000026
class Core.PropertySet : object {
    // RVA: 0x7d5050 VA: 0x1807d5050 Token: 0x6000095 Flags: 0x96
    bool& IsReferringToBackingField(System.Reflection.PropertyInfo propertyInfo);
}

// TypeDefIndex: 35421 Token: 0x2000028
class .<>c__DisplayClass11_0 : object {
    System.Type dataType; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60000a4 Flags: 0x1886
    void& .ctor();
    // RVA: 0x0 VA: 0x0 Token: 0x60000a5 Flags: 0x83
    bool& <CollectMembers>b__0(System.Reflection.PropertyInfo x);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a6 Flags: 0x83
    bool& <CollectMembers>b__1(System.Reflection.FieldInfo x);
}

// TypeDefIndex: 35422 Token: 0x2000027
class Core.PropertySetIdentified`1 : object {
    t0x13[] _properties; // 0x0
    string _containerClassName; // 0x0
    string[] <IDs>k__BackingField; // 0x0
    string[] <Names>k__BackingField; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000096 Flags: 0x896
    System.Collections.Generic.IReadOnlyList`1<...> get_Properties();
    // RVA: 0x0 VA: 0x0 Token: 0x6000097 Flags: 0x896
    string[] get_IDs();
    // RVA: 0x0 VA: 0x0 Token: 0x6000098 Flags: 0x896
    string[] get_Names();
    // RVA: 0x0 VA: 0x0 Token: 0x6000099 Flags: 0x1891
    void& .cctor();
    // RVA: 0x0 VA: 0x0 Token: 0x600009a Flags: 0x91
    System.Collections.Generic.List`1<...> CollectMembers(System.Type containerType, System.Type dataType);
    // RVA: 0x0 VA: 0x0 Token: 0x600009b Flags: 0x96
    string PropertyName(T8072 value);
    // RVA: 0x0 VA: 0x0 Token: 0x600009c Flags: 0x96
    string PropertyNameOrNull(T8072 value);
    // RVA: 0x0 VA: 0x0 Token: 0x600009d Flags: 0x96
    string PropertyNameOrNull(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x600009e Flags: 0x96
    string PropertyName(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x600009f Flags: 0x96
    string NameOf(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a0 Flags: 0x96
    int& IndexOf(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a1 Flags: 0x96
    T8072 Property(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a2 Flags: 0x96
    T8072 PropertyOrDefault(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x60000a3 Flags: 0x96
    bool& TryGetProperty(string id, T8072 result);
}

// TypeDefIndex: 35423 Token: 0x2000029
class Core.PropertySetIdentified : object {
    System.Reflection.MethodInfo _getIdsMethod; // 0x0
    // RVA: 0xf21ad0 VA: 0x180f21ad0 Token: 0x60000a7 Flags: 0x1891
    void& .cctor();
    // RVA: 0x0 VA: 0x0 Token: 0x60000a8 Flags: 0x96
    T8073 Property(Core.IdentifiedProperty`1<...> identified);
    // RVA: 0xf218c0 VA: 0x180f218c0 Token: 0x60000a9 Flags: 0x96
    string[] GetIDs(System.Type T);
    // RVA: 0x0 VA: 0x0 Token: 0x60000aa Flags: 0x91
    string[] GetIDsGeneric();
}

// TypeDefIndex: 35424 Token: 0x200002b
class .Size : int& {
    int& value__; // 0x10
    Size& Small; // 0x0
    Size& Big; // 0x0
    Size& Giant; // 0x0
}

// TypeDefIndex: 35425 Token: 0x200002c
class .<>c : object {
    <>c <>9; // 0x0
    // RVA: 0xf25a30 VA: 0x180f25a30 Token: 0x60000b0 Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000b1 Flags: 0x1886
    void& .ctor();
    // RVA: 0xf255a0 VA: 0x180f255a0 Token: 0x60000b2 Flags: 0x83
    System.Collections.Generic.List`1<...> <.cctor>b__12_0();
    // RVA: 0xf25600 VA: 0x180f25600 Token: 0x60000b3 Flags: 0x83
    System.Collections.Generic.List`1<...> <.cctor>b__12_1();
    // RVA: 0xf25660 VA: 0x180f25660 Token: 0x60000b4 Flags: 0x83
    System.Collections.Generic.List`1<...> <.cctor>b__12_2();
}

// TypeDefIndex: 35426 Token: 0x200002a
class Core.RegisterDisposable : object {
    Models.Utils.Pool.Pool`1<...> _poolGiant; // 0x0
    Models.Utils.Pool.Pool`1<...> _poolBig; // 0x8
    Models.Utils.Pool.Pool`1<...> _poolSmall; // 0x10
    Size& _size; // 0x10
    System.Collections.Generic.List`1<...> _actions; // 0x18
    bool& _disposed; // 0x20
    // RVA: 0x858ed0 VA: 0x180858ed0 Token: 0x60000ab Flags: 0x9e6
    bool& get_IsDisposed();
    // RVA: 0xf22260 VA: 0x180f22260 Token: 0x60000ac Flags: 0x1886
    void& .ctor(Size& size);
    // RVA: 0xf21e90 VA: 0x180f21e90 Token: 0x60000ad Flags: 0x1e6
    void& Register(System.Action action);
    // RVA: 0xf21b80 VA: 0x180f21b80 Token: 0x60000ae Flags: 0x1e6
    void& Dispose();
    // RVA: 0xf22030 VA: 0x180f22030 Token: 0x60000af Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35427 Token: 0x200002d
class Core.Scheduler : object {
    UnityEngine.MonoBehaviour _behaviour; // 0x10
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x60000b5 Flags: 0x1886
    void& .ctor(UnityEngine.MonoBehaviour behaviour);
    // RVA: 0xf22810 VA: 0x180f22810 Token: 0x60000b6 Flags: 0x1e6
    UnityEngine.Coroutine StartCoroutine(System.Collections.IEnumerator enumerator);
    // RVA: 0xf22830 VA: 0x180f22830 Token: 0x60000b7 Flags: 0x1e6
    void& StopCoroutine(UnityEngine.Coroutine coroutine);
}

// TypeDefIndex: 35428 Token: 0x200002f
class .<DelayRoutine>d__1 : object {
    int& <>1__state; // 0x10
    object <>2__current; // 0x18
    System.TimeSpan& delay; // 0x20
    Framework.Async.Awaiter.IDeferred`1<...> deferred; // 0x28
    // RVA: 0x7aa990 VA: 0x1807aa990 Token: 0x60000bc Flags: 0x1886
    void& .ctor(int& <>1__state);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60000bd Flags: 0x1e1
    void& System.IDisposable.Dispose();
    // RVA: 0xf23db0 VA: 0x180f23db0 Token: 0x60000be Flags: 0x1e1
    bool& MoveNext();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000bf Flags: 0x9e1
    object System.Collections.Generic.IEnumerator<System.Object>.get_Current();
    // RVA: 0xf23ec0 VA: 0x180f23ec0 Token: 0x60000c0 Flags: 0x1e1
    void& System.Collections.IEnumerator.Reset();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000c1 Flags: 0x9e1
    object System.Collections.IEnumerator.get_Current();
}

// TypeDefIndex: 35429 Token: 0x2000030
class .<WaitWhileRoutine>d__3 : object {
    int& <>1__state; // 0x10
    object <>2__current; // 0x18
    System.TimeSpan& timeout; // 0x20
    System.Func`1<...> condition; // 0x28
    Framework.Async.Awaiter.IDeferred`1<...> deferred; // 0x30
    float& <timeoutTs>5__2; // 0x38
    // RVA: 0x7aa990 VA: 0x1807aa990 Token: 0x60000c2 Flags: 0x1886
    void& .ctor(int& <>1__state);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60000c3 Flags: 0x1e1
    void& System.IDisposable.Dispose();
    // RVA: 0xf25aa0 VA: 0x180f25aa0 Token: 0x60000c4 Flags: 0x1e1
    bool& MoveNext();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000c5 Flags: 0x9e1
    object System.Collections.Generic.IEnumerator<System.Object>.get_Current();
    // RVA: 0xf25bc0 VA: 0x180f25bc0 Token: 0x60000c6 Flags: 0x1e1
    void& System.Collections.IEnumerator.Reset();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000c7 Flags: 0x9e1
    object System.Collections.IEnumerator.get_Current();
}

// TypeDefIndex: 35430 Token: 0x200002e
class Core.SchedulerExtensions : object {
    // RVA: 0xf22550 VA: 0x180f22550 Token: 0x60000b8 Flags: 0x96
    Framework.Async.Awaiter.IAwaiter`1<...> Delay(Core.IScheduler scheduler, System.TimeSpan& delay);
    // RVA: 0xf224d0 VA: 0x180f224d0 Token: 0x60000b9 Flags: 0x91
    System.Collections.IEnumerator DelayRoutine(System.TimeSpan& delay, Framework.Async.Awaiter.IDeferred`1<...> deferred);
    // RVA: 0xf226f0 VA: 0x180f226f0 Token: 0x60000ba Flags: 0x96
    Framework.Async.Awaiter.IAwaiter`1<...> WaitWhile(Core.IScheduler scheduler, System.Func`1<...> condition, System.TimeSpan& timeout);
    // RVA: 0xf22650 VA: 0x180f22650 Token: 0x60000bb Flags: 0x91
    System.Collections.IEnumerator WaitWhileRoutine(System.Func`1<...> condition, System.TimeSpan& timeout, Framework.Async.Awaiter.IDeferred`1<...> deferred);
}

// TypeDefIndex: 35431 Token: 0x2000031
class Core.ShaderId : object {
    int& Frestnel; // 0x0
    int& SupportEmission; // 0x4
    int& CharacterDithering; // 0x8
    int& Alpha; // 0xc
    int& DitherAlpha; // 0x10
    int& WaterAmount; // 0x14
    int& DirtAmount; // 0x18
    int& TattooSubsegmentMask; // 0x1c
    int& TattooSubsegmentCount; // 0x20
    int& TattooUnlockAnimation; // 0x24
    int& LightProbesBufferId; // 0x28
    int& LightProbesBufferUsed; // 0x2c
    int& LightProbesTwoSidedEnabled; // 0x30
    int& LightProbesTwoSidedParams0; // 0x34
    int& LightProbesTwoSidedParams1; // 0x38
    int& IsUnderwater; // 0x3c
    // RVA: 0xf22850 VA: 0x180f22850 Token: 0x60000c8 Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35432 Token: 0x2000032
class Core.TimelineList`1 : object {
    t0x13[] _array; // 0x0
    int& _firstIndex; // 0x0
    int& _lastIndex; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60000c9 Flags: 0x1886
    void& .ctor(int& capacity);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ca Flags: 0x86
    void& ReplaceFirst(T8075 item);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cb Flags: 0x86
    void& AddLast(T8075 item);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cc Flags: 0x86
    void& RemoveFirst();
    // RVA: 0x0 VA: 0x0 Token: 0x60000cd Flags: 0x886
    T8075 get_Item(int& index);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ce Flags: 0x886
    void& set_Item(int& index, T8075 value);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cf Flags: 0x886
    T8075 get_Last();
    // RVA: 0x0 VA: 0x0 Token: 0x60000d0 Flags: 0x886
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x60000d1 Flags: 0x881
    int& get_FirstIndex();
    // RVA: 0x0 VA: 0x0 Token: 0x60000d2 Flags: 0x881
    void& set_FirstIndex(int& value);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d3 Flags: 0x881
    int& get_LastIndex();
    // RVA: 0x0 VA: 0x0 Token: 0x60000d4 Flags: 0x881
    void& set_LastIndex(int& value);
}

// TypeDefIndex: 35433 Token: 0x2000033
class Core.UriExtensions : object {
    // RVA: 0xf25f80 VA: 0x180f25f80 Token: 0x60000d5 Flags: 0x96
    string GetQueryParam(string url, string paramName);
}

// TypeDefIndex: 35434 Token: 0x2000034
class Core.ViewDescriptions`2 : UnityEngine.ScriptableObject {
    System.Collections.Generic.List`1<...> <List>k__BackingField; // 0x0
    System.Collections.Generic.Dictionary`2<...> _dictionary; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60000d6 Flags: 0x886
    System.Collections.Generic.List`1<...> get_List();
    // RVA: 0x0 VA: 0x0 Token: 0x60000d7 Flags: 0x881
    void& set_List(System.Collections.Generic.List`1<...> value);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d8 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnBeforeSerialize();
    // RVA: 0x0 VA: 0x0 Token: 0x60000d9 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnAfterDeserialize();
    // RVA: 0x0 VA: 0x0 Token: 0x60000da Flags: 0x1c4
    void& AfterDeserialize();
    // RVA: 0x0 VA: 0x0 Token: 0x60000db Flags: 0x886
    T8077 get_Item(T8076 description);
    // RVA: 0x0 VA: 0x0 Token: 0x60000dc Flags: 0x886
    T8077 get_Item(string id);
    // RVA: 0x0 VA: 0x0 Token: 0x60000dd Flags: 0x86
    bool& Contains(T8076 description);
    // RVA: 0x0 VA: 0x0 Token: 0x60000de Flags: 0x884
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x60000df Flags: 0x1e6
    System.Collections.Generic.IEnumerator`1<...> GetEnumerator();
    // RVA: 0x0 VA: 0x0 Token: 0x60000e0 Flags: 0x1e1
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator();
    // RVA: 0x0 VA: 0x0 Token: 0x60000e1 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 35435 Token: 0x2000035
class Core.Updater.CompositeUpdater : object {
    System.Collections.Generic.List`1<...> _updaters; // 0x10
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x60000e2 Flags: 0x1886
    void& .ctor(System.Collections.Generic.List`1<...> updaters);
    // RVA: 0xf1d5f0 VA: 0x180f1d5f0 Token: 0x60000e3 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 35436 Token: 0x2000036
class Core.Updater.CompositeUpdaterExtension : object {
    // RVA: 0xf1d340 VA: 0x180f1d340 Token: 0x60000e4 Flags: 0x96
    void& Update(System.Collections.Generic.List`1<...> updaters);
    // RVA: 0xf1d1a0 VA: 0x180f1d1a0 Token: 0x60000e5 Flags: 0x96
    void& Update(System.Collections.Generic.List`1<...> updaters);
    // RVA: 0xf1d090 VA: 0x180f1d090 Token: 0x60000e6 Flags: 0x96
    void& Update(Core.Updater.IDisposableUpdater[] updaters);
    // RVA: 0xf1d4e0 VA: 0x180f1d4e0 Token: 0x60000e7 Flags: 0x96
    void& Update(Core.Updater.IUpdater[] updaters);
}

// TypeDefIndex: 35437 Token: 0x2000037
class Core.Updater.IDisposableUpdater {
}

// TypeDefIndex: 35438 Token: 0x2000038
class Core.Updater.IStoppedUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60000e8 Flags: 0x5c6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x60000e9 Flags: 0x5c6
    void& Stop();
}

// TypeDefIndex: 35439 Token: 0x2000039
class Core.Updater.IUpdater {
    // RVA: 0x0 VA: 0x0 Token: 0x60000ea Flags: 0x5c6
    void& Update();
}

// TypeDefIndex: 35440 Token: 0x200003a
class Core.Updater.StoppedUpdaterExtension : object {
    // RVA: 0xf22f70 VA: 0x180f22f70 Token: 0x60000eb Flags: 0x96
    void& Update(System.Collections.Generic.List`1<...> updaters);
    // RVA: 0xf22cb0 VA: 0x180f22cb0 Token: 0x60000ec Flags: 0x96
    void& Stop(System.Collections.Generic.List`1<...> updaters);
    // RVA: 0xf23110 VA: 0x180f23110 Token: 0x60000ed Flags: 0x96
    void& Update(Core.Updater.IStoppedUpdater[] updaters);
    // RVA: 0xf22e60 VA: 0x180f22e60 Token: 0x60000ee Flags: 0x96
    void& Stop(Core.Updater.IStoppedUpdater[] updaters);
}

// TypeDefIndex: 35441 Token: 0x200003c
class .<>c__1`1 : object {
    <>c__1`1<...> <>9; // 0x0
    System.Func`1<...> <>9__1_0; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x60000f1 Flags: 0x1891
    void& .cctor();
    // RVA: 0x0 VA: 0x0 Token: 0x60000f2 Flags: 0x1886
    void& .ctor();
    // RVA: 0x0 VA: 0x0 Token: 0x60000f3 Flags: 0x83
    object <Get>b__1_0();
}

// TypeDefIndex: 35442 Token: 0x200003b
class Core.Pool.UpdaterPool : object {
    System.Collections.Generic.Dictionary`2<...> _poolCollection; // 0x10
    // RVA: 0x0 VA: 0x0 Token: 0x60000ef Flags: 0x86
    T8078 Get(Core.IRegisterDisposable disposable);
    // RVA: 0xf25f00 VA: 0x180f25f00 Token: 0x60000f0 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35443 Token: 0x200003d
class Core.Pool.UpdaterPoolItem : object {
    UnityEngine.Pool.ObjectPool`1<...> _updaterPool; // 0x10
    System.Action _poolDispose; // 0x18
    // RVA: 0x0 VA: 0x0 Token: 0x60000f4 Flags: 0x5c4
    void& Dispose();
    // RVA: 0xf25ce0 VA: 0x180f25ce0 Token: 0x60000f5 Flags: 0x83
    System.Action GetDisposeAction(UnityEngine.Pool.ObjectPool`1<...> updaterPool);
    // RVA: 0x99ff30 VA: 0x18099ff30 Token: 0x60000f6 Flags: 0x86
    void& Update();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60000f7 Flags: 0x1c4
    void& OnUpdate();
    // RVA: 0xf25d80 VA: 0x180f25d80 Token: 0x60000f8 Flags: 0x81
    void& PoolDispose();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000f9 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 35444 Token: 0x200003f
class .<>c__DisplayClass0_0 : object {
    string path; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000fd Flags: 0x1886
    void& .ctor();
    // RVA: 0xf25800 VA: 0x180f25800 Token: 0x60000fe Flags: 0x83
    string[] <GetFiles>b__0();
}

// TypeDefIndex: 35445 Token: 0x2000040
class .<>c__DisplayClass1_0 : object {
    string path; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000ff Flags: 0x1886
    void& .ctor();
    // RVA: 0xf258a0 VA: 0x180f258a0 Token: 0x6000100 Flags: 0x83
    System.IO.DirectoryInfo <CreateDirectory>b__0();
}

// TypeDefIndex: 35446 Token: 0x2000041
class .<CreateDirectory>d__1 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    string path; // 0x20
    System.Runtime.CompilerServices.TaskAwaiter`1<...>& <>u__1; // 0x28
    // RVA: 0xf23a40 VA: 0x180f23a40 Token: 0x6000101 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf23d50 VA: 0x180f23d50 Token: 0x6000102 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35447 Token: 0x2000042
class .<GetFiles>d__0 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    string path; // 0x20
    System.Runtime.CompilerServices.TaskAwaiter`1<...>& <>u__1; // 0x28
    // RVA: 0xf24580 VA: 0x180f24580 Token: 0x6000103 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf24880 VA: 0x180f24880 Token: 0x6000104 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35448 Token: 0x200003e
class Core.IO.Directory : object {
    // RVA: 0xf1e060 VA: 0x180f1e060 Token: 0x60000fa Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> GetFiles(string path);
    // RVA: 0xf1dfa0 VA: 0x180f1dfa0 Token: 0x60000fb Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> CreateDirectory(string path);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000fc Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35449 Token: 0x2000044
class .<>c__DisplayClass0_0 : object {
    string path; // 0x10
    byte[] data; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600010a Flags: 0x1886
    void& .ctor();
    // RVA: 0xf25810 VA: 0x180f25810 Token: 0x600010b Flags: 0x83
    void& <Save>b__0();
}

// TypeDefIndex: 35450 Token: 0x2000045
class .<>c__DisplayClass1_0 : object {
    string path; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600010c Flags: 0x1886
    void& .ctor();
    // RVA: 0xf258b0 VA: 0x180f258b0 Token: 0x600010d Flags: 0x83
    void& <Delete>b__0();
}

// TypeDefIndex: 35451 Token: 0x2000046
class .<>c__DisplayClass2_0 : object {
    string path; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600010e Flags: 0x1886
    void& .ctor();
    // RVA: 0xf258c0 VA: 0x180f258c0 Token: 0x600010f Flags: 0x83
    byte[] <Load>b__0();
}

// TypeDefIndex: 35452 Token: 0x2000047
class .<>c__DisplayClass3_0 : object {
    string path; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000110 Flags: 0x1886
    void& .ctor();
    // RVA: 0xf258d0 VA: 0x180f258d0 Token: 0x6000111 Flags: 0x83
    bool& <Exist>b__0();
}

// TypeDefIndex: 35453 Token: 0x2000048
class .<Delete>d__1 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    string path; // 0x20
    System.Runtime.CompilerServices.TaskAwaiter& <>u__1; // 0x28
    // RVA: 0xf23f00 VA: 0x180f23f00 Token: 0x6000112 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf241c0 VA: 0x180f241c0 Token: 0x6000113 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35454 Token: 0x2000049
class .<Exist>d__3 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    string path; // 0x20
    System.Runtime.CompilerServices.TaskAwaiter`1<...>& <>u__1; // 0x28
    // RVA: 0xf24220 VA: 0x180f24220 Token: 0x6000114 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf24520 VA: 0x180f24520 Token: 0x6000115 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35455 Token: 0x200004a
class .<Load>d__2 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    string path; // 0x20
    System.Runtime.CompilerServices.TaskAwaiter`1<...>& <>u__1; // 0x28
    // RVA: 0xf248e0 VA: 0x180f248e0 Token: 0x6000116 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf24c70 VA: 0x180f24c70 Token: 0x6000117 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35456 Token: 0x200004b
class .<Save>d__0 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    string path; // 0x20
    byte[] data; // 0x28
    System.Runtime.CompilerServices.TaskAwaiter& <>u__1; // 0x30
    // RVA: 0xf25280 VA: 0x180f25280 Token: 0x6000118 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xf25540 VA: 0x180f25540 Token: 0x6000119 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35457 Token: 0x2000043
class Core.IO.File : object {
    // RVA: 0xf1fae0 VA: 0x180f1fae0 Token: 0x6000105 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Save(string path, byte[] data);
    // RVA: 0xf1f8a0 VA: 0x180f1f8a0 Token: 0x6000106 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Delete(string path);
    // RVA: 0xf1fa20 VA: 0x180f1fa20 Token: 0x6000107 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Load(string path);
    // RVA: 0xf1f960 VA: 0x180f1f960 Token: 0x6000108 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Exist(string path);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000109 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35458 Token: 0x200004c
class Core.IO.IDirectory {
    // RVA: 0x0 VA: 0x0 Token: 0x600011a Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> GetFiles(string path);
    // RVA: 0x0 VA: 0x0 Token: 0x600011b Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> CreateDirectory(string path);
}

// TypeDefIndex: 35459 Token: 0x200004d
class Core.IO.IFile {
    // RVA: 0x0 VA: 0x0 Token: 0x600011c Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Save(string path, byte[] data);
    // RVA: 0x0 VA: 0x0 Token: 0x600011d Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Delete(string path);
    // RVA: 0x0 VA: 0x0 Token: 0x600011e Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Load(string path);
    // RVA: 0x0 VA: 0x0 Token: 0x600011f Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Exist(string path);
}

// TypeDefIndex: 35460 Token: 0x200004f
class .Subscription`1 : object {
    Core.EventBus.SoundEventBus _eventBus; // 0x0
    System.Action`1<...> _handler; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000125 Flags: 0x1886
    void& .ctor(Core.EventBus.SoundEventBus eventBus, System.Action`1<...> handler);
    // RVA: 0x0 VA: 0x0 Token: 0x6000126 Flags: 0x1e6
    void& Dispose();
}

// TypeDefIndex: 35461 Token: 0x200004e
class Core.EventBus.SoundEventBus : object {
    System.Collections.Generic.Dictionary`2<...> _subscribers; // 0x10
    Core.EventBus.SoundEventBus _instance; // 0x0
    // RVA: 0xf22bb0 VA: 0x180f22bb0 Token: 0x6000120 Flags: 0x896
    Core.EventBus.SoundEventBus get_Instance();
    // RVA: 0x0 VA: 0x0 Token: 0x6000121 Flags: 0x86
    void& SendEvent(T8080 eventMessage);
    // RVA: 0x0 VA: 0x0 Token: 0x6000122 Flags: 0x86
    System.IDisposable Subscribe(System.Action`1<...> handler);
    // RVA: 0x0 VA: 0x0 Token: 0x6000123 Flags: 0x81
    void& Unsubscribe(System.Action`1<...> handler);
    // RVA: 0xf22b30 VA: 0x180f22b30 Token: 0x6000124 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35462 Token: 0x2000050
class Core.Collections.BidirectionalDictionary`2 : object {
    System.Collections.Generic.Dictionary`2<...> _forward; // 0x0
    System.Collections.Generic.Dictionary`2<...> _reversed; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000127 Flags: 0x886
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x6000128 Flags: 0x886
    System.Collections.Generic.IEnumerable`1<...> get_Keys();
    // RVA: 0x0 VA: 0x0 Token: 0x6000129 Flags: 0x886
    System.Collections.Generic.IEnumerable`1<...> get_Values();
    // RVA: 0x0 VA: 0x0 Token: 0x600012a Flags: 0x86
    void& Add(T8084 key, T8085 value);
    // RVA: 0x0 VA: 0x0 Token: 0x600012b Flags: 0x86
    bool& TryGetValue(T8084 key, T8085 value);
    // RVA: 0x0 VA: 0x0 Token: 0x600012c Flags: 0x86
    bool& TryGetValue(T8085 value, T8084 key);
    // RVA: 0x0 VA: 0x0 Token: 0x600012d Flags: 0x86
    bool& Remove(T8084 key);
    // RVA: 0x0 VA: 0x0 Token: 0x600012e Flags: 0x86
    bool& Remove(T8085 value);
    // RVA: 0x0 VA: 0x0 Token: 0x600012f Flags: 0x86
    void& Clear();
    // RVA: 0x0 VA: 0x0 Token: 0x6000130 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35463 Token: 0x2000051
class Core.Collections.CircularBuffer`1 : object {
    t0x13[] _items; // 0x0
    int& _head; // 0x0
    int& _count; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000131 Flags: 0x886
    T8086 get_Item(int& index);
    // RVA: 0x0 VA: 0x0 Token: 0x6000132 Flags: 0x886
    int& get_Count();
    // RVA: 0x0 VA: 0x0 Token: 0x6000133 Flags: 0x886
    int& get_Capacity();
    // RVA: 0x0 VA: 0x0 Token: 0x6000134 Flags: 0x1886
    void& .ctor(int& capacity);
    // RVA: 0x0 VA: 0x0 Token: 0x6000135 Flags: 0x86
    void& Add(T8086 item);
    // RVA: 0x0 VA: 0x0 Token: 0x6000136 Flags: 0x86
    bool& TryGet(T8086 item);
    // RVA: 0x0 VA: 0x0 Token: 0x6000137 Flags: 0x86
    void& Clear();
}

// TypeDefIndex: 35464 Token: 0x2000053
class .__StaticArrayInitTypeSize=1426 : System.ValueType {
}

// TypeDefIndex: 35465 Token: 0x2000054
class .__StaticArrayInitTypeSize=2149 : System.ValueType {
}

// TypeDefIndex: 35466 Token: 0x2000052
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=2149& 255C3043D54FC695C55E6F5B35DADDC0A6AEEDD2DEB866CE01C3A68A8ACBB50B; // 0x0
    __StaticArrayInitTypeSize=1426& 9D2DD6EC89EC7CDADF4190C63CE82F35DD0BBC210D6E1DCB5C6E75C0C1DC656C; // 0x865
}
