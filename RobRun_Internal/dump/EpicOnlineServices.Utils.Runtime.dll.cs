// TypeDefIndex: 37928 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 37929 Token: 0x2000003
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 37930 Token: 0x2000002
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x108d2a0 VA: 0x18108d2a0 Token: 0x6000001 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000002 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37931 Token: 0x2000004
class Epic.OnlineServices.Utils.EosUtils : object {
    // RVA: 0x108d120 VA: 0x18108d120 Token: 0x6000003 Flags: 0x96
    Epic.OnlineServices.Utils.IEosPlatformInterfaceProvider GetPlatformInterfaceProvider();
    // RVA: 0x108d0e0 VA: 0x18108d0e0 Token: 0x6000004 Flags: 0x96
    void& AddNotification(ulong notificationId, System.Func`1<...> subscribeAction);
    // RVA: 0x108d170 VA: 0x18108d170 Token: 0x6000005 Flags: 0x96
    void& RemoveNotification(ulong notificationId, System.Action`1<...> unsubscribeAction);
}

// TypeDefIndex: 37932 Token: 0x2000005
class Epic.OnlineServices.Utils.IEosAuthorizer {
    // RVA: 0x0 VA: 0x0 Token: 0x6000006 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Login(Epic.OnlineServices.Connect.ConnectInterface connectInterface);
}

// TypeDefIndex: 37933 Token: 0x2000006
class Epic.OnlineServices.Utils.IEosPlatformInterfaceProvider {
    // RVA: 0x0 VA: 0x0 Token: 0x6000007 Flags: 0x5c6
    bool& Provide(string productId, string sandboxId, string deploymentId, string clientId, string clientSecret, Epic.OnlineServices.Platform.PlatformInterface platformInterface);
    // RVA: 0x0 VA: 0x0 Token: 0x6000008 Flags: 0x5c6
    void& Release();
}

// TypeDefIndex: 37934 Token: 0x2000007
class Epic.OnlineServices.Utils.WindowsPlatformInterfaceProvider : object {
    Epic.OnlineServices.Platform.PlatformInterface _platformInterface; // 0x10
    // RVA: 0x108d6c0 VA: 0x18108d6c0 Token: 0x6000009 Flags: 0x1e6
    bool& Provide(string productId, string sandboxId, string deploymentId, string clientId, string clientSecret, Epic.OnlineServices.Platform.PlatformInterface platformInterface);
    // RVA: 0x108d9e0 VA: 0x18108d9e0 Token: 0x600000a Flags: 0x1e6
    void& Release();
    // RVA: 0x108d380 VA: 0x18108d380 Token: 0x600000b Flags: 0x81
    Epic.OnlineServices.Platform.WindowsOptions& CreatePlatformOptions(string productId, string sandboxId, string deploymentId, string clientId, string clientSecret, Epic.OnlineServices.IntegratedPlatform.IntegratedPlatformOptionsContainer integratedPlatformOptionsContainer);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600000c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37935 Token: 0x2000009
class .__StaticArrayInitTypeSize=207 : System.ValueType {
}

// TypeDefIndex: 37936 Token: 0x200000a
class .__StaticArrayInitTypeSize=311 : System.ValueType {
}

// TypeDefIndex: 37937 Token: 0x2000008
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=311& 3776F012E8EA602CCA40FF74A8954D88C532B483512037468CBED94635E1AE9A; // 0x0
    __StaticArrayInitTypeSize=207& 5512A09A97C543109911AC54E9B94063F2A8ADCB93E2EDD1BD9302FF791703C4; // 0x137
}
