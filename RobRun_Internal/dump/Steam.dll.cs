// TypeDefIndex: 37820 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 37821 Token: 0x2000003
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 37822 Token: 0x2000002
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x51c59a0 VA: 0x1851c59a0 Token: 0x6000001 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000002 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37823 Token: 0x2000005
class .<Provide>d__4 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Game.Steam.SteamWebApiTicketProvider <>4__this; // 0x20
    string identity; // 0x28
    object <>u__1; // 0x30
    // RVA: 0x51c4bb0 VA: 0x1851c4bb0 Token: 0x6000008 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x51c4f10 VA: 0x1851c4f10 Token: 0x6000009 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 37824 Token: 0x2000004
class Game.Steam.SteamWebApiTicketProvider : object {
    Steamworks.Callback`1<...> _callback; // 0x10
    Framework.Async.Awaiter.Awaiter`1<...> _awaiter; // 0x18
    Steamworks.HAuthTicket& _authTicket; // 0x20
    // RVA: 0x51c4ae0 VA: 0x1851c4ae0 Token: 0x6000003 Flags: 0x1886
    void& .ctor();
    // RVA: 0x51c4a00 VA: 0x1851c4a00 Token: 0x6000004 Flags: 0x86
    Framework.Async.Awaiter.IAwaiter`1<...> Provide(string identity);
    // RVA: 0x51c4850 VA: 0x1851c4850 Token: 0x6000005 Flags: 0x81
    void& OnGetTicketForWebApiResponse(Steamworks.GetTicketForWebApiResponse_t& response);
    // RVA: 0x51c4800 VA: 0x1851c4800 Token: 0x6000006 Flags: 0x1e6
    void& Dispose();
    // RVA: 0x51c4710 VA: 0x1851c4710 Token: 0x6000007 Flags: 0x86
    void& Cancel();
}

// TypeDefIndex: 37825 Token: 0x2000007
class .<Provide>d__8 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Game.Start.GameTokenProvider.SteamTokenProvider <>4__this; // 0x20
    byte[] <ticketBuffer>5__2; // 0x28
    uint& <ticketSize>5__3; // 0x30
    object <>u__1; // 0x38
    // RVA: 0x51c4f70 VA: 0x1851c4f70 Token: 0x600000f Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x51c5940 VA: 0x1851c5940 Token: 0x6000010 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 37826 Token: 0x2000006
class Game.Start.GameTokenProvider.SteamTokenProvider : object {
    int& _ticketBufferSize; // 0x0
    ClientCore.GhApiClient.IGhApiClient _ghApiClient; // 0x10
    Core.IScheduler _scheduler; // 0x18
    System.TimeSpan& _ticketTimeout; // 0x20
    Steamworks.Callback`1<...> _callback; // 0x28
    Steamworks.HAuthTicket& _ticket; // 0x30
    System.Nullable`1<...>& _ticketResult; // 0x34
    // RVA: 0x51c4600 VA: 0x1851c4600 Token: 0x600000a Flags: 0x1886
    void& .ctor(ClientCore.GhApiClient.IGhApiClient ghApiClient, Core.IScheduler scheduler, System.TimeSpan& ticketTimeout);
    // RVA: 0x51c4500 VA: 0x1851c4500 Token: 0x600000b Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Provide();
    // RVA: 0x51c4450 VA: 0x1851c4450 Token: 0x600000c Flags: 0x81
    void& OnGetAuthSessionTicketResponse(Steamworks.GetAuthSessionTicketResponse_t& param);
    // RVA: 0x51c43f0 VA: 0x1851c43f0 Token: 0x600000d Flags: 0x81
    void& CancelTicket();
    // RVA: 0x51c45c0 VA: 0x1851c45c0 Token: 0x600000e Flags: 0x81
    bool& <Provide>b__8_0();
}

// TypeDefIndex: 37827 Token: 0x2000009
class .__StaticArrayInitTypeSize=93 : System.ValueType {
}

// TypeDefIndex: 37828 Token: 0x200000a
class .__StaticArrayInitTypeSize=105 : System.ValueType {
}

// TypeDefIndex: 37829 Token: 0x2000008
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=105& 05FE34C6C496CF7D26C0F1BFBC94A653A4D52476792AFB1A6AFDF561AE9C9465; // 0x0
    __StaticArrayInitTypeSize=93& 2FF165A1F8A1857D8880E0D66B38982052333B5833D870A707E0D8A5A4950EBD; // 0x69
}
