// TypeDefIndex: 37426 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 37427 Token: 0x2000002
class Microsoft.CodeAnalysis.EmbeddedAttribute : System.Attribute {
    // RVA: 0x7b6c60 VA: 0x1807b6c60 Token: 0x6000001 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37428 Token: 0x2000003
class System.Runtime.CompilerServices.NullableAttribute : System.Attribute {
    byte[] NullableFlags; // 0x10
    // RVA: 0xfe2f50 VA: 0x180fe2f50 Token: 0x6000002 Flags: 0x1886
    void& .ctor(byte& );
    // RVA: 0x8e2a90 VA: 0x1808e2a90 Token: 0x6000003 Flags: 0x1886
    void& .ctor(byte[] );
}

// TypeDefIndex: 37429 Token: 0x2000005
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 37430 Token: 0x2000004
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0xfe5190 VA: 0x180fe5190 Token: 0x6000004 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000005 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37431 Token: 0x2000007
class .<>c__DisplayClass3_0 : object {
    int& authorizationRetries; // 0x10
    Epic.OnlineServices.Authorization.EosDeviceIdAuthorizer <>4__this; // 0x18
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600000e Flags: 0x1886
    void& .ctor();
    // RVA: 0xfe4a60 VA: 0x180fe4a60 Token: 0x600000f Flags: 0x83
    Framework.Async.Awaiter.IAwaiter`1<...> <Login>b__0();
    // RVA: 0xfe4b70 VA: 0x180fe4b70 Token: 0x6000010 Flags: 0x83
    bool& <Login>b__1();
}

// TypeDefIndex: 37432 Token: 0x2000008
class .<>c__DisplayClass5_0 : object {
    Framework.Async.Awaiter.Awaiter`1<...> deleteAwaiter; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000011 Flags: 0x1886
    void& .ctor();
    // RVA: 0xfe4c70 VA: 0x180fe4c70 Token: 0x6000012 Flags: 0x83
    void& <DeleteDeviceId>b__0(Epic.OnlineServices.Connect.DeleteDeviceIdCallbackInfo data);
}

// TypeDefIndex: 37433 Token: 0x2000009
class .<>c__DisplayClass6_0 : object {
    Framework.Async.Awaiter.Awaiter`1<...> createDeviceIdAwaiter; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000013 Flags: 0x1886
    void& .ctor();
    // RVA: 0xfe4dc0 VA: 0x180fe4dc0 Token: 0x6000014 Flags: 0x83
    void& <Authorize>b__0(Epic.OnlineServices.Connect.CreateDeviceIdCallbackInfo data);
}

// TypeDefIndex: 37434 Token: 0x200000a
class .<>c__DisplayClass7_0 : object {
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x10
    Framework.Async.Awaiter.Awaiter`1<...> awaiter; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000015 Flags: 0x1886
    void& .ctor();
    // RVA: 0xfe4f00 VA: 0x180fe4f00 Token: 0x6000016 Flags: 0x83
    void& <LoginWithDeviceId>b__0(Epic.OnlineServices.Connect.LoginCallbackInfo loginData);
}

// TypeDefIndex: 37435 Token: 0x200000b
class .<Authorize>d__6 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x20
    Epic.OnlineServices.Authorization.EosDeviceIdAuthorizer <>4__this; // 0x28
    object <>u__1; // 0x30
    // RVA: 0xfe2fd0 VA: 0x180fe2fd0 Token: 0x6000017 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xfe3500 VA: 0x180fe3500 Token: 0x6000018 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 37436 Token: 0x200000c
class .<Login>d__3 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Epic.OnlineServices.Authorization.EosDeviceIdAuthorizer <>4__this; // 0x20
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x28
    object <>u__1; // 0x30
    // RVA: 0xfe4190 VA: 0x180fe4190 Token: 0x6000019 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xfe46d0 VA: 0x180fe46d0 Token: 0x600001a Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 37437 Token: 0x200000d
class .<LoginAttempt>d__4 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    bool& isLastAttempt; // 0x20
    Epic.OnlineServices.Authorization.EosDeviceIdAuthorizer <>4__this; // 0x28
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x30
    object <>u__1; // 0x38
    // RVA: 0xfe3560 VA: 0x180fe3560 Token: 0x600001b Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xfe3ba0 VA: 0x180fe3ba0 Token: 0x600001c Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 37438 Token: 0x2000006
class Epic.OnlineServices.Authorization.EosDeviceIdAuthorizer : object {
    int& _maxAuthorizationRetries; // 0x0
    bool& _useMultipleAuthorizationSetups; // 0x10
    // RVA: 0x842ce0 VA: 0x180842ce0 Token: 0x6000006 Flags: 0x1886
    void& .ctor(bool& useMultipleAuthorizationSetups);
    // RVA: 0xfe2810 VA: 0x180fe2810 Token: 0x6000007 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Login(Epic.OnlineServices.Connect.ConnectInterface connectInterface);
    // RVA: 0xfe23e0 VA: 0x180fe23e0 Token: 0x6000008 Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> LoginAttempt(Epic.OnlineServices.Connect.ConnectInterface connectInterface, bool& isLastAttempt);
    // RVA: 0xfe21d0 VA: 0x180fe21d0 Token: 0x6000009 Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> DeleteDeviceId(Epic.OnlineServices.Connect.ConnectInterface connectInterface);
    // RVA: 0xfe20f0 VA: 0x180fe20f0 Token: 0x600000a Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> Authorize(Epic.OnlineServices.Connect.ConnectInterface connectInterface);
    // RVA: 0xfe24d0 VA: 0x180fe24d0 Token: 0x600000b Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> LoginWithDeviceId(Epic.OnlineServices.Connect.ConnectInterface connectInterface);
    // RVA: 0xfe22f0 VA: 0x180fe22f0 Token: 0x600000c Flags: 0x91
    string GetDeviceName();
    // RVA: 0xfe2320 VA: 0x180fe2320 Token: 0x600000d Flags: 0x91
    string GetPlayerDeviceName();
}

// TypeDefIndex: 37439 Token: 0x200000f
class .<>c__DisplayClass3_0 : object {
    Epic.OnlineServices.Authorization.EosSteamAuthorizer <>4__this; // 0x10
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x18
    Framework.Async.Awaiter.Awaiter`1<...> awaiter; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000022 Flags: 0x1886
    void& .ctor();
    // RVA: 0xfe4730 VA: 0x180fe4730 Token: 0x6000023 Flags: 0x83
    void& <Authorize>b__0(Epic.OnlineServices.Connect.LoginCallbackInfo loginData);
}

// TypeDefIndex: 37440 Token: 0x2000010
class .<>c__DisplayClass4_0 : object {
    Framework.Async.Awaiter.Awaiter`1<...> awaiter; // 0x10
    Epic.OnlineServices.Authorization.EosSteamAuthorizer <>4__this; // 0x18
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000024 Flags: 0x1886
    void& .ctor();
    // RVA: 0xfe4b80 VA: 0x180fe4b80 Token: 0x6000025 Flags: 0x83
    void& <CreateUser>b__0(Epic.OnlineServices.Connect.CreateUserCallbackInfo createUserData);
}

// TypeDefIndex: 37441 Token: 0x2000011
class .<Login>d__2 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Epic.OnlineServices.Authorization.EosSteamAuthorizer <>4__this; // 0x20
    Epic.OnlineServices.Connect.ConnectInterface connectInterface; // 0x28
    object <>u__1; // 0x30
    // RVA: 0xfe3c00 VA: 0x180fe3c00 Token: 0x6000026 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0xfe4130 VA: 0x180fe4130 Token: 0x6000027 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 37442 Token: 0x200000e
class Epic.OnlineServices.Authorization.EosSteamAuthorizer : object {
    string _ticketIdentity; // 0x0
    Game.Steam.SteamWebApiTicketProvider _ticketProvider; // 0x10
    // RVA: 0xfe2e00 VA: 0x180fe2e00 Token: 0x600001d Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Login(Epic.OnlineServices.Connect.ConnectInterface connectInterface);
    // RVA: 0xfe28f0 VA: 0x180fe28f0 Token: 0x600001e Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> Authorize(Epic.OnlineServices.Connect.ConnectInterface connectInterface, string ticket);
    // RVA: 0xfe2cc0 VA: 0x180fe2cc0 Token: 0x600001f Flags: 0x81
    void& CreateUser(Epic.OnlineServices.Connect.ConnectInterface connectInterface, Epic.OnlineServices.ContinuanceToken continuanceToken, Framework.Async.Awaiter.Awaiter`1<...> awaiter);
    // RVA: 0xfe2b50 VA: 0x180fe2b50 Token: 0x6000020 Flags: 0x81
    void& CopyIdToken(Epic.OnlineServices.Connect.ConnectInterface connectInterface, Epic.OnlineServices.ProductUserId productUserId, Framework.Async.Awaiter.Awaiter`1<...> awaiter);
    // RVA: 0xfe2ee0 VA: 0x180fe2ee0 Token: 0x6000021 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37443 Token: 0x2000013
class .__StaticArrayInitTypeSize=117 : System.ValueType {
}

// TypeDefIndex: 37444 Token: 0x2000014
class .__StaticArrayInitTypeSize=155 : System.ValueType {
}

// TypeDefIndex: 37445 Token: 0x2000012
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=117& 5340B84A8E7BE4C28B5F3C474DB87AA25F5F01C611A73DB0059A00DEB3EB420E; // 0x0
    __StaticArrayInitTypeSize=155& 5C0FCD8316DAC1F24691F2D005E02AD8C9119CA057123F4525A995B7B0B262C0; // 0x75
}
