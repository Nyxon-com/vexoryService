// TypeDefIndex: 35619 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 35620 Token: 0x2000002
class Microsoft.CodeAnalysis.EmbeddedAttribute : System.Attribute {
    // RVA: 0x7b6c60 VA: 0x1807b6c60 Token: 0x6000001 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35621 Token: 0x2000003
class System.Runtime.CompilerServices.NullableAttribute : System.Attribute {
    byte[] NullableFlags; // 0x10
    // RVA: 0x4e1db90 VA: 0x184e1db90 Token: 0x6000002 Flags: 0x1886
    void& .ctor(byte& );
    // RVA: 0x8e2a90 VA: 0x1808e2a90 Token: 0x6000003 Flags: 0x1886
    void& .ctor(byte[] );
}

// TypeDefIndex: 35622 Token: 0x2000004
class System.Runtime.CompilerServices.NullableContextAttribute : System.Attribute {
    byte& Flag; // 0x10
    // RVA: 0x8e2ad0 VA: 0x1808e2ad0 Token: 0x6000004 Flags: 0x1886
    void& .ctor(byte& );
}

// TypeDefIndex: 35623 Token: 0x2000006
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 35624 Token: 0x2000005
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x4e26a10 VA: 0x184e26a10 Token: 0x6000005 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000006 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35625 Token: 0x2000007
class GameStates.AuthorizationInfo : object {
    string <AuthToken>k__BackingField; // 0x10
    string <Uid>k__BackingField; // 0x18
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000007 Flags: 0x886
    string get_AuthToken();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000008 Flags: 0x886
    void& set_AuthToken(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000009 Flags: 0x886
    string get_Uid();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x600000a Flags: 0x886
    void& set_Uid(string value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600000b Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35626 Token: 0x2000008
class GameStates.ConnectionState : object {
    bool& <NeedReconnect>k__BackingField; // 0x10
    bool& <IsReplaced>k__BackingField; // 0x11
    int& <GameRequestAttempts>k__BackingField; // 0x14
    GameStates.AuthorizationInfo <AuthorizationInfo>k__BackingField; // 0x18
    GameStates.RoomConnectionInfo <UserConnectionInfo>k__BackingField; // 0x20
    GameStates.RoomConnectionInfo <RegionUserConnectionInfo>k__BackingField; // 0x28
    GameStates.RoomConnectionInfo <BattleConnectionInfo>k__BackingField; // 0x30
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x600000c Flags: 0x886
    bool& get_NeedReconnect();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x600000d Flags: 0x886
    void& set_NeedReconnect(bool& value);
    // RVA: 0xa98b20 VA: 0x180a98b20 Token: 0x600000e Flags: 0x886
    bool& get_IsReplaced();
    // RVA: 0xa98b50 VA: 0x180a98b50 Token: 0x600000f Flags: 0x886
    void& set_IsReplaced(bool& value);
    // RVA: 0x7ab160 VA: 0x1807ab160 Token: 0x6000010 Flags: 0x886
    int& get_GameRequestAttempts();
    // RVA: 0x7ab1b0 VA: 0x1807ab1b0 Token: 0x6000011 Flags: 0x886
    void& set_GameRequestAttempts(int& value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000012 Flags: 0x886
    GameStates.AuthorizationInfo get_AuthorizationInfo();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000013 Flags: 0x886
    GameStates.RoomConnectionInfo get_UserConnectionInfo();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000014 Flags: 0x886
    GameStates.RoomConnectionInfo get_RegionUserConnectionInfo();
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000015 Flags: 0x886
    GameStates.RoomConnectionInfo get_BattleConnectionInfo();
    // RVA: 0x4e1d4f0 VA: 0x184e1d4f0 Token: 0x6000016 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35627 Token: 0x2000009
class GameStates.RoomConnectionInfo : object {
    System.Net.Sockets.AddressFamily& <AddressFamily>k__BackingField; // 0x10
    bool& <IsNetworkHostStarted>k__BackingField; // 0x14
    bool& <NeedWaitStopped>k__BackingField; // 0x15
    int& <DefaultRtt>k__BackingField; // 0x18
    string <Id>k__BackingField; // 0x20
    bool& <HasActualConnectData>k__BackingField; // 0x28
    string <Host>k__BackingField; // 0x30
    int& <Port>k__BackingField; // 0x38
    string <Token>k__BackingField; // 0x40
    string <Destination>k__BackingField; // 0x48
    string <AuthorizedDestination>k__BackingField; // 0x50
    string <Peer>k__BackingField; // 0x58
    bool& <IsConnected>k__BackingField; // 0x60
    bool& <IsAuthorized>k__BackingField; // 0x61
    bool& <IsProcessing>k__BackingField; // 0x62
    int& <LastDisconnectReason>k__BackingField; // 0x64
    // RVA: 0x4e1dd70 VA: 0x184e1dd70 Token: 0x6000017 Flags: 0x1886
    void& .ctor(string id);
    // RVA: 0x7aa080 VA: 0x1807aa080 Token: 0x6000018 Flags: 0x886
    System.Net.Sockets.AddressFamily& get_AddressFamily();
    // RVA: 0x7ab1a0 VA: 0x1807ab1a0 Token: 0x6000019 Flags: 0x886
    void& set_AddressFamily(System.Net.Sockets.AddressFamily& value);
    // RVA: 0x8564c0 VA: 0x1808564c0 Token: 0x600001a Flags: 0x886
    bool& get_IsNetworkHostStarted();
    // RVA: 0x8564e0 VA: 0x1808564e0 Token: 0x600001b Flags: 0x886
    void& set_IsNetworkHostStarted(bool& value);
    // RVA: 0x8564b0 VA: 0x1808564b0 Token: 0x600001c Flags: 0x886
    bool& get_NeedWaitStopped();
    // RVA: 0x8564d0 VA: 0x1808564d0 Token: 0x600001d Flags: 0x886
    void& set_NeedWaitStopped(bool& value);
    // RVA: 0x7ab140 VA: 0x1807ab140 Token: 0x600001e Flags: 0x886
    int& get_DefaultRtt();
    // RVA: 0x7ab180 VA: 0x1807ab180 Token: 0x600001f Flags: 0x886
    void& set_DefaultRtt(int& value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000020 Flags: 0x886
    string get_Id();
    // RVA: 0x4e1ddb0 VA: 0x184e1ddb0 Token: 0x6000021 Flags: 0x886
    bool& get_IsHostExist();
    // RVA: 0x9293e0 VA: 0x1809293e0 Token: 0x6000022 Flags: 0x881
    bool& get_HasActualConnectData();
    // RVA: 0x9293f0 VA: 0x1809293f0 Token: 0x6000023 Flags: 0x886
    void& set_HasActualConnectData(bool& value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000024 Flags: 0x886
    string get_Host();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000025 Flags: 0x886
    void& set_Host(string value);
    // RVA: 0x7bb080 VA: 0x1807bb080 Token: 0x6000026 Flags: 0x886
    int& get_Port();
    // RVA: 0x8b1d40 VA: 0x1808b1d40 Token: 0x6000027 Flags: 0x886
    void& set_Port(int& value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000028 Flags: 0x886
    string get_Token();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000029 Flags: 0x886
    void& set_Token(string value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x600002a Flags: 0x886
    string get_Destination();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x600002b Flags: 0x886
    void& set_Destination(string value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x600002c Flags: 0x886
    string get_AuthorizedDestination();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x600002d Flags: 0x886
    void& set_AuthorizedDestination(string value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x600002e Flags: 0x886
    string get_Peer();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x600002f Flags: 0x886
    void& set_Peer(string value);
    // RVA: 0x9bd940 VA: 0x1809bd940 Token: 0x6000030 Flags: 0x886
    bool& get_IsConnected();
    // RVA: 0xabfb30 VA: 0x180abfb30 Token: 0x6000031 Flags: 0x886
    void& set_IsConnected(bool& value);
    // RVA: 0x3574e50 VA: 0x183574e50 Token: 0x6000032 Flags: 0x886
    bool& get_IsAuthorized();
    // RVA: 0x3575440 VA: 0x183575440 Token: 0x6000033 Flags: 0x886
    void& set_IsAuthorized(bool& value);
    // RVA: 0x3574e60 VA: 0x183574e60 Token: 0x6000034 Flags: 0x886
    bool& get_IsProcessing();
    // RVA: 0x3575450 VA: 0x183575450 Token: 0x6000035 Flags: 0x886
    void& set_IsProcessing(bool& value);
    // RVA: 0x900880 VA: 0x180900880 Token: 0x6000036 Flags: 0x886
    int& get_LastDisconnectReason();
    // RVA: 0x900910 VA: 0x180900910 Token: 0x6000037 Flags: 0x886
    void& set_LastDisconnectReason(int& value);
}

// TypeDefIndex: 35628 Token: 0x200000a
class Game.Global.Models.ConnectStep : int& {
    int& value__; // 0x10
    Game.Global.Models.ConnectStep& Config; // 0x0
    Game.Global.Models.ConnectStep& References; // 0x0
    Game.Global.Models.ConnectStep& Game; // 0x0
    Game.Global.Models.ConnectStep& Dns; // 0x0
    Game.Global.Models.ConnectStep& Ping; // 0x0
    Game.Global.Models.ConnectStep& Connect; // 0x0
    Game.Global.Models.ConnectStep& Auth; // 0x0
    Game.Global.Models.ConnectStep& StartHost; // 0x0
    Game.Global.Models.ConnectStep& Proxy; // 0x0
}

// TypeDefIndex: 35629 Token: 0x200000b
class Game.Global.Models.ConnectGameLoggerModel : object {
    System.Collections.Generic.Dictionary`2<...> _stepsCounter; // 0x10
    System.Collections.Generic.Dictionary`2<...> _stepsLogs; // 0x18
    // RVA: 0x4e1be00 VA: 0x184e1be00 Token: 0x6000038 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4e1bd80 VA: 0x184e1bd80 Token: 0x6000039 Flags: 0x86
    void& OnStepSuccess(Game.Global.Models.ConnectStep& step);
    // RVA: 0x4e1bb40 VA: 0x184e1bb40 Token: 0x600003a Flags: 0x86
    void& OnStepFailed(Game.Global.Models.ConnectStep& step, string log, object[] args);
    // RVA: 0x4e1b280 VA: 0x184e1b280 Token: 0x600003b Flags: 0x86
    void& Clear();
    // RVA: 0x4e1b550 VA: 0x184e1b550 Token: 0x600003c Flags: 0x86
    int& GetAttempts(Game.Global.Models.ConnectStep& step);
    // RVA: 0x4e1b0c0 VA: 0x184e1b0c0 Token: 0x600003d Flags: 0x81
    void& AddLog(System.Collections.Generic.LinkedList`1<...> logs, string log, object[] args);
    // RVA: 0x4e1b5a0 VA: 0x184e1b5a0 Token: 0x600003e Flags: 0x86
    string GetLogString();
}

// TypeDefIndex: 35630 Token: 0x200000c
class Network.BattleConnectUpdater : Network.ConnectUpdater {
    GameStates.RoomConnectionInfo _userConnectionInfo; // 0xa0
    // RVA: 0x4e1a650 VA: 0x184e1a650 Token: 0x600003f Flags: 0x1886
    void& .ctor(Network.ClientHost host, Network.Connection.IPeerConnection peerConnection, GameStates.ConnectionState connectionState, Network.Config.NetworkConfig networkConfig, Framework.Http.Dns.IDns dns, Framework.Http.Ping.IPing unityPing, Game.Global.Models.ConnectGameLoggerModel connectGameLoggerModel, Core.IScheduler scheduler, Network.Connection.ProxyAddressesModel proxyAddressesModel, bool& isProxyPreferredByCountry, Framework.Http.Selector.ISelector`1<...> addressSelector, Analytics.Providers.IFluentAnalyticsBatchProvider analyticsBatchProvider, string analyticsSessionId);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000040 Flags: 0xc4
    void& AuthorizeSucceeded();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000041 Flags: 0xc4
    void& AuthorizeFailed();
    // RVA: 0x4e1a730 VA: 0x184e1a730 Token: 0x6000042 Flags: 0x8c4
    bool& get_NeedConnectSpecial();
}

// TypeDefIndex: 35631 Token: 0x200000e
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`2<...> <>9__21_0; // 0x8
    System.Func`2<...> <>9__21_1; // 0x10
    // RVA: 0x4e269a0 VA: 0x184e269a0 Token: 0x6000058 Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000059 Flags: 0x1886
    void& .ctor();
    // RVA: 0x39706d0 VA: 0x1839706d0 Token: 0x600005a Flags: 0x83
    bool& <Connect>b__21_0(System.ValueTuple`2<...>& address);
    // RVA: 0xf25720 VA: 0x180f25720 Token: 0x600005b Flags: 0x83
    System.Net.IPAddress <Connect>b__21_1(System.ValueTuple`2<...>& address);
}

// TypeDefIndex: 35632 Token: 0x200000f
class .<>c__DisplayClass27_0 : object {
    Network.ConnectUpdater <>4__this; // 0x10
    string host; // 0x18
    int& dnsAttempts; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600005c Flags: 0x1886
    void& .ctor();
    // RVA: 0x4e26740 VA: 0x184e26740 Token: 0x600005d Flags: 0x83
    Framework.Async.Awaiter.IAwaiter`1<...> <GetAddresses>b__0();
    // RVA: 0x4e26800 VA: 0x184e26800 Token: 0x600005e Flags: 0x83
    bool& <GetAddresses>b__1(Framework.Http.Dns.DnsError _);
}

// TypeDefIndex: 35633 Token: 0x2000011
class .<<ConnectInternal>b__0>d : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    <>c__DisplayClass28_0 <>4__this; // 0x20
    object <>u__1; // 0x28
    // RVA: 0x4e25e40 VA: 0x184e25e40 Token: 0x6000062 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x4e26680 VA: 0x184e26680 Token: 0x6000063 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35634 Token: 0x2000010
class .<>c__DisplayClass28_0 : object {
    int& connectAttempts; // 0x10
    Network.ConnectUpdater <>4__this; // 0x18
    System.Net.IPAddress address; // 0x20
    int& port; // 0x28
    string host; // 0x30
    string destination; // 0x38
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600005f Flags: 0x1886
    void& .ctor();
    // RVA: 0x4e26810 VA: 0x184e26810 Token: 0x6000060 Flags: 0x83
    Framework.Async.Awaiter.IAwaiter`1<...> <ConnectInternal>b__0();
    // RVA: 0x4e268d0 VA: 0x184e268d0 Token: 0x6000061 Flags: 0x83
    bool& <ConnectInternal>b__1(int& _);
}

// TypeDefIndex: 35635 Token: 0x2000012
class .<AttemptWhile>d__32`2 : System.ValueType {
    int& <>1__state; // 0x0
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x0
    Network.ConnectUpdater <>4__this; // 0x0
    System.TimeSpan& delay; // 0x0
    System.Func`1<...> awaiter; // 0x0
    System.Func`2<...> condition; // 0x0
    bool& <isFirstAttempt>5__2; // 0x0
    object <>u__1; // 0x0
    // RVA: 0x0 VA: 0x0 Token: 0x6000064 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x0 VA: 0x0 Token: 0x6000065 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35636 Token: 0x2000013
class .<Connect>d__21 : System.ValueType {
    int& <>1__state; // 0x10
    System.Runtime.CompilerServices.AsyncVoidMethodBuilder& <>t__builder; // 0x18
    Network.ConnectUpdater <>4__this; // 0x38
    bool& <isProxy>5__2; // 0x40
    string <host>5__3; // 0x48
    int& <port>5__4; // 0x50
    string <destination>5__5; // 0x58
    string <token>5__6; // 0x60
    object <>u__1; // 0x68
    Enumerator<...>& <>7__wrap6; // 0x70
    // RVA: 0x4e21fe0 VA: 0x184e21fe0 Token: 0x6000066 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x8db5f0 VA: 0x1808db5f0 Token: 0x6000067 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35637 Token: 0x2000014
class .<ConnectInternal>d__28 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Network.ConnectUpdater <>4__this; // 0x20
    System.Net.IPAddress address; // 0x28
    int& port; // 0x30
    string host; // 0x38
    string destination; // 0x40
    bool& isProxyAddress; // 0x48
    <>c__DisplayClass28_0 <>8__1; // 0x50
    string peer; // 0x58
    string token; // 0x60
    object <>u__1; // 0x68
    string <reason>5__2; // 0x70
    // RVA: 0x4e1fb20 VA: 0x184e1fb20 Token: 0x6000068 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x4e21f80 VA: 0x184e21f80 Token: 0x6000069 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35638 Token: 0x2000015
class .<GetAddresses>d__27 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Network.ConnectUpdater <>4__this; // 0x20
    string host; // 0x28
    <>c__DisplayClass27_0 <>8__1; // 0x30
    object <>u__1; // 0x38
    // RVA: 0x4e24570 VA: 0x184e24570 Token: 0x600006a Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x4e24ed0 VA: 0x184e24ed0 Token: 0x600006b Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35639 Token: 0x2000016
class .<InterruptByTargetChange>d__30 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Network.ConnectUpdater <>4__this; // 0x20
    object <>u__1; // 0x28
    // RVA: 0x4e24f30 VA: 0x184e24f30 Token: 0x600006c Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x4e251a0 VA: 0x184e251a0 Token: 0x600006d Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35640 Token: 0x2000017
class .<StartHost>d__25 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Network.ConnectUpdater <>4__this; // 0x20
    System.Net.Sockets.AddressFamily& addressFamily; // 0x28
    string host; // 0x30
    bool& isProxyAddress; // 0x38
    object <>u__1; // 0x40
    // RVA: 0x4e25590 VA: 0x184e25590 Token: 0x600006e Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x4e25de0 VA: 0x184e25de0 Token: 0x600006f Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35641 Token: 0x200000d
class Network.ConnectUpdater : object {
    string _targetChangedReason; // 0x0
    GameStates.RoomConnectionInfo _connectionInfo; // 0x10
    Network.ClientHost _host; // 0x18
    Network.Connection.IPeerConnection _peerConnection; // 0x20
    GameStates.ConnectionState _connectionState; // 0x28
    Network.Config.NetworkConfig _networkConfig; // 0x30
    Framework.Http.Dns.IDns _dns; // 0x38
    Framework.Http.Ping.IPing _unityPing; // 0x40
    Game.Global.Models.ConnectGameLoggerModel _connectGameLoggerModel; // 0x48
    Core.IScheduler _scheduler; // 0x50
    Network.Connection.ProxyAddressesModel _proxyAddressesModel; // 0x58
    Framework.Http.Selector.ISelector`1<...> _addressSelector; // 0x60
    bool& _isProxyPreferredByCountry; // 0x68
    System.Collections.Generic.HashSet`1<...> _analyticsHandledCodes; // 0x70
    Analytics.Providers.IFluentAnalyticsBatchProvider _analyticsBatchProvider; // 0x78
    string _analyticsSessionId; // 0x80
    System.Collections.Generic.HashSet`1<...> _unstableDirectHosts; // 0x88
    string _directAuthorizedHost; // 0x90
    long& _directAuthorizedAt; // 0x98
    // RVA: 0x4e1d270 VA: 0x184e1d270 Token: 0x6000043 Flags: 0x1884
    void& .ctor(Network.ClientHost host, Network.Connection.IPeerConnection peerConnection, GameStates.ConnectionState connectionState, GameStates.RoomConnectionInfo connectionInfo, Network.Config.NetworkConfig networkConfig, Framework.Http.Dns.IDns dns, Framework.Http.Ping.IPing unityPing, Game.Global.Models.ConnectGameLoggerModel connectGameLoggerModel, Core.IScheduler scheduler, Network.Connection.ProxyAddressesModel proxyAddressesModel, bool& isProxyPreferredByCountry, Framework.Http.Selector.ISelector`1<...> addressSelector, Analytics.Providers.IFluentAnalyticsBatchProvider analyticsBatchProvider, string analyticsSessionId);
    // RVA: 0x4e1d110 VA: 0x184e1d110 Token: 0x6000044 Flags: 0x1e6
    void& Update();
    // RVA: 0x4e1c2f0 VA: 0x184e1c2f0 Token: 0x6000045 Flags: 0x81
    void& Connect();
    // RVA: 0x4e1cd10 VA: 0x184e1cd10 Token: 0x6000046 Flags: 0x81
    void& RememberAuthorization(string host, bool& isProxy);
    // RVA: 0x4e1cb10 VA: 0x184e1cb10 Token: 0x6000047 Flags: 0x81
    void& MarkDirectHostUnstableIfConnectionLostQuickly(string host);
    // RVA: 0x4e1c490 VA: 0x184e1c490 Token: 0x6000048 Flags: 0x91
    long& GetNowMs();
    // RVA: 0x4e1cfe0 VA: 0x184e1cfe0 Token: 0x6000049 Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> StartHost(string host, bool& isProxyAddress, System.Net.Sockets.AddressFamily& addressFamily);
    // RVA: 0x4e1c5d0 VA: 0x184e1c5d0 Token: 0x600004a Flags: 0x81
    Framework.Core.Either.IEither`2<...> HostStartFailed(string host, bool& isProxyAddress, System.Net.Sockets.AddressFamily& addressFamily, string reason);
    // RVA: 0x4e1c3b0 VA: 0x184e1c3b0 Token: 0x600004b Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> GetAddresses(string host);
    // RVA: 0x4e1c190 VA: 0x184e1c190 Token: 0x600004c Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> ConnectInternal(string host, System.Net.IPAddress address, int& port, string destination, string peer, string token, bool& isProxyAddress);
    // RVA: 0x4e1ca90 VA: 0x184e1ca90 Token: 0x600004d Flags: 0x81
    bool& IsTargetChanged(string host, int& port, string destination);
    // RVA: 0x4e1c9d0 VA: 0x184e1c9d0 Token: 0x600004e Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> InterruptByTargetChange();
    // RVA: 0x4e1c500 VA: 0x184e1c500 Token: 0x600004f Flags: 0x91
    string GetReason(Framework.Value.Values.IValue value);
    // RVA: 0x0 VA: 0x0 Token: 0x6000050 Flags: 0x81
    Framework.Async.Awaiter.IAwaiter`1<...> AttemptWhile(System.Func`1<...> awaiter, System.Func`2<...> condition, System.TimeSpan& delay);
    // RVA: 0x4e1ced0 VA: 0x184e1ced0 Token: 0x6000051 Flags: 0x81
    void& SendConnectionSucceeded(string host, bool& isProxy);
    // RVA: 0x4e1cd60 VA: 0x184e1cd60 Token: 0x6000052 Flags: 0x81
    void& SendConnectionFailed(string host, bool& isProxy, string error);
    // RVA: 0x4e1d460 VA: 0x184e1d460 Token: 0x6000053 Flags: 0x881
    bool& get_NeedConnect();
    // RVA: 0x0 VA: 0x0 Token: 0x6000054 Flags: 0xdc4
    bool& get_NeedConnectSpecial();
    // RVA: 0x0 VA: 0x0 Token: 0x6000055 Flags: 0x5c4
    void& AuthorizeSucceeded();
    // RVA: 0x0 VA: 0x0 Token: 0x6000056 Flags: 0x5c4
    void& AuthorizeFailed();
    // RVA: 0x4e1d0f0 VA: 0x184e1d0f0 Token: 0x6000057 Flags: 0x81
    bool& <StartHost>b__25_0();
}

// TypeDefIndex: 35642 Token: 0x2000018
class Network.RegionConnectUpdater : Network.ConnectUpdater {
    GameStates.RoomConnectionInfo _userConnectionInfo; // 0xa0
    // RVA: 0x4e1dc90 VA: 0x184e1dc90 Token: 0x6000070 Flags: 0x1886
    void& .ctor(Network.ClientHost host, Network.Connection.IPeerConnection peerConnection, GameStates.ConnectionState connectionState, Network.Config.NetworkConfig networkConfig, GameStates.RoomConnectionInfo connectionInfo, Framework.Http.Dns.IDns dns, Framework.Http.Ping.IPing unityPing, Game.Global.Models.ConnectGameLoggerModel connectGameLoggerModel, Core.IScheduler scheduler, Network.Connection.ProxyAddressesModel proxyAddressesModel, bool& isProxyPreferredByCountry, Framework.Http.Selector.ISelector`1<...> addressSelector, Analytics.Providers.IFluentAnalyticsBatchProvider analyticsBatchProvider, string analyticsSessionId);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000071 Flags: 0xc4
    void& AuthorizeSucceeded();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000072 Flags: 0xc4
    void& AuthorizeFailed();
    // RVA: 0x4e1a730 VA: 0x184e1a730 Token: 0x6000073 Flags: 0x8c4
    bool& get_NeedConnectSpecial();
}

// TypeDefIndex: 35643 Token: 0x2000019
class Network.UserConnectUpdater : Network.ConnectUpdater {
    Network.Config.NetworkConfig _networkConfig; // 0xa0
    GameStates.ConnectionState _connectionState; // 0xa8
    // RVA: 0x4e26b80 VA: 0x184e26b80 Token: 0x6000074 Flags: 0x1886
    void& .ctor(Network.ClientHost host, Network.Connection.IPeerConnection peerConnection, GameStates.ConnectionState connectionState, Network.Config.NetworkConfig networkConfig, GameStates.RoomConnectionInfo connectionInfo, Framework.Http.Dns.IDns dns, Framework.Http.Ping.IPing unityPing, Game.Global.Models.ConnectGameLoggerModel connectGameLoggerModel, Core.IScheduler scheduler, Network.Connection.ProxyAddressesModel proxyAddressesModel, bool& isProxyPreferredByCountry, Framework.Http.Selector.ISelector`1<...> addressSelector, Analytics.Providers.IFluentAnalyticsBatchProvider analyticsBatchProvider, string analyticsSessionId);
    // RVA: 0x4e26b50 VA: 0x184e26b50 Token: 0x6000075 Flags: 0xc4
    void& AuthorizeSucceeded();
    // RVA: 0x4e26af0 VA: 0x184e26af0 Token: 0x6000076 Flags: 0xc4
    void& AuthorizeFailed();
    // RVA: 0x7d5050 VA: 0x1807d5050 Token: 0x6000077 Flags: 0x8c4
    bool& get_NeedConnectSpecial();
}

// TypeDefIndex: 35644 Token: 0x200001a
class Network.ClientHost : object {
    Framework.Network.Client.Host.IHost _host; // 0x10
    Network.Connection.IRoomConnection _roomConnection; // 0x18
    GameStates.RoomConnectionInfo _connectionInfo; // 0x20
    // RVA: 0x10b1f60 VA: 0x1810b1f60 Token: 0x6000078 Flags: 0x1886
    void& .ctor(Framework.Network.Client.Host.IHost host, Network.Connection.IRoomConnection roomConnection, GameStates.RoomConnectionInfo connectionInfo);
    // RVA: 0x4e1aac0 VA: 0x184e1aac0 Token: 0x6000079 Flags: 0x86
    bool& Start(System.Net.Sockets.AddressFamily& addressFamily);
    // RVA: 0x4e1abc0 VA: 0x184e1abc0 Token: 0x600007a Flags: 0x86
    void& Stop();
    // RVA: 0x4e1ac70 VA: 0x184e1ac70 Token: 0x600007b Flags: 0x1e6
    void& Update();
    // RVA: 0x4e1a750 VA: 0x184e1a750 Token: 0x600007c Flags: 0x81
    void& ProcessPacket(Framework.Network.Client.Host.HostPacket packet);
}

// TypeDefIndex: 35645 Token: 0x200001b
class Network.Connections.IRoomConnections {
    // RVA: 0x0 VA: 0x0 Token: 0x600007d Flags: 0xdc6
    Network.Connection.IRoomConnection get_User();
    // RVA: 0x0 VA: 0x0 Token: 0x600007e Flags: 0xdc6
    Network.Connection.IRoomConnection get_RegionUser();
    // RVA: 0x0 VA: 0x0 Token: 0x600007f Flags: 0xdc6
    Network.Connection.IRoomConnection get_Battle();
}

// TypeDefIndex: 35646 Token: 0x200001c
class Network.Connection.IPeerConnection {
    // RVA: 0x0 VA: 0x0 Token: 0x6000080 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Connect(System.Net.IPAddress address, int& port, int& rtt);
    // RVA: 0x0 VA: 0x0 Token: 0x6000081 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Authorize(string destination, string peer, string token);
}

// TypeDefIndex: 35647 Token: 0x200001d
class Network.Connection.IRoomConnection {
    // RVA: 0x0 VA: 0x0 Token: 0x6000082 Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> SendMessage(Framework.Ecs.Message.IMessage message);
    // RVA: 0x0 VA: 0x0 Token: 0x6000083 Flags: 0x5c6
    void& UnreliableSendMessage(Framework.Ecs.Message.IMessage message);
    // RVA: 0x0 VA: 0x0 Token: 0x6000084 Flags: 0x5c6
    bool& TryGetReceivedRequest(System.ValueTuple`2<...> result);
    // RVA: 0x0 VA: 0x0 Token: 0x6000085 Flags: 0x5c6
    void& Update();
    // RVA: 0x0 VA: 0x0 Token: 0x6000086 Flags: 0xdc6
    int& get_RoundTripTime();
    // RVA: 0x0 VA: 0x0 Token: 0x6000087 Flags: 0xdc6
    float& get_PacketLoss();
    // RVA: 0x0 VA: 0x0 Token: 0x6000088 Flags: 0xdc6
    int& get_Mtu();
    // RVA: 0x0 VA: 0x0 Token: 0x6000089 Flags: 0xdc6
    int& get_PacketsSent();
    // RVA: 0x0 VA: 0x0 Token: 0x600008a Flags: 0xdc6
    int& get_PacketsLost();
    // RVA: 0x0 VA: 0x0 Token: 0x600008b Flags: 0xdc6
    int& get_IncomingDataTotal();
    // RVA: 0x0 VA: 0x0 Token: 0x600008c Flags: 0xdc6
    int& get_OutgoingDataTotal();
    // RVA: 0x0 VA: 0x0 Token: 0x600008d Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Disconnect();
}

// TypeDefIndex: 35648 Token: 0x200001e
class Network.Connection.ProxyAddressesModel : object {
    System.Collections.Generic.IReadOnlyDictionary`2<...> <Addresses>k__BackingField; // 0x10
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600008e Flags: 0x886
    System.Collections.Generic.IReadOnlyDictionary`2<...> get_Addresses();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x600008f Flags: 0x886
    void& set_Addresses(System.Collections.Generic.IReadOnlyDictionary`2<...> value);
    // RVA: 0x4e1dc10 VA: 0x184e1dc10 Token: 0x6000090 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35649 Token: 0x2000020
class .<SendMessage>d__8 : System.ValueType {
    int& <>1__state; // 0x10
    Framework.Async.AsyncBuilder.AsyncBuilder`1<...> <>t__builder; // 0x18
    Network.Connection.RoomConnection <>4__this; // 0x20
    Framework.Ecs.Message.IMessage message; // 0x28
    object <>u__1; // 0x30
    // RVA: 0x4e25200 VA: 0x184e25200 Token: 0x60000a4 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x4e25530 VA: 0x184e25530 Token: 0x60000a5 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 35650 Token: 0x200001f
class Network.Connection.RoomConnection : object {
    Framework.Value.Values.IValue _error; // 0x0
    Framework.Network.Client.NetworkPeer.INetworkPeer _peer; // 0x10
    GameStates.RoomConnectionInfo _connectionInfo; // 0x18
    GameStates.ConnectionState _connectionState; // 0x20
    Framework.Ecs.MessageEncoder.IMessageEncoder _messageEncoder; // 0x28
    System.Collections.Generic.Queue`1<...> _receivedRequests; // 0x30
    Framework.Async.Awaiter.Awaiter`1<...> _disconnectDeferred; // 0x38
    // RVA: 0x4e1f270 VA: 0x184e1f270 Token: 0x6000091 Flags: 0x1886
    void& .ctor(Framework.Network.Client.NetworkPeer.INetworkPeer peer, GameStates.RoomConnectionInfo connectionInfo, GameStates.ConnectionState connectionState, Framework.Ecs.MessageEncoder.IMessageEncoder messageEncoder);
    // RVA: 0x4e1ecc0 VA: 0x184e1ecc0 Token: 0x6000092 Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> SendMessage(Framework.Ecs.Message.IMessage message);
    // RVA: 0x4e1efd0 VA: 0x184e1efd0 Token: 0x6000093 Flags: 0x1e6
    void& UnreliableSendMessage(Framework.Ecs.Message.IMessage message);
    // RVA: 0x4e1eda0 VA: 0x184e1eda0 Token: 0x6000094 Flags: 0x1e6
    bool& TryGetReceivedRequest(System.ValueTuple`2<...> result);
    // RVA: 0x4e1f0e0 VA: 0x184e1f0e0 Token: 0x6000095 Flags: 0x1e6
    void& Update();
    // RVA: 0x4e1e470 VA: 0x184e1e470 Token: 0x6000096 Flags: 0x81
    void& ProcessPackets();
    // RVA: 0x4e1de90 VA: 0x184e1de90 Token: 0x6000097 Flags: 0x81
    void& HandleLeftResponse(Framework.Ecs.Message.IMessage message, Framework.Core.Either.IEither`2<...> response);
    // RVA: 0x4e1ee40 VA: 0x184e1ee40 Token: 0x6000098 Flags: 0x81
    bool& TryParseLeftResponse(Framework.Value.Values.IValue response, string stringResponse);
    // RVA: 0x4e1e3f0 VA: 0x184e1e3f0 Token: 0x6000099 Flags: 0x1e1
    Framework.Async.Awaiter.IAwaiter`1<...> Network.Connection.IPeerConnection.Connect(System.Net.IPAddress address, int& port, int& rtt);
    // RVA: 0x4e1e370 VA: 0x184e1e370 Token: 0x600009a Flags: 0x1e1
    Framework.Async.Awaiter.IAwaiter`1<...> Network.Connection.IPeerConnection.Authorize(string destination, string peer, string token);
    // RVA: 0x4e1dde0 VA: 0x184e1dde0 Token: 0x600009b Flags: 0x1e6
    Framework.Async.Awaiter.IAwaiter`1<...> Disconnect();
    // RVA: 0x4e1f5b0 VA: 0x184e1f5b0 Token: 0x600009c Flags: 0x9e6
    int& get_RoundTripTime();
    // RVA: 0x4e1f450 VA: 0x184e1f450 Token: 0x600009d Flags: 0x9e6
    float& get_PacketLoss();
    // RVA: 0x4e1f3b0 VA: 0x184e1f3b0 Token: 0x600009e Flags: 0x9e6
    int& get_Mtu();
    // RVA: 0x4e1f560 VA: 0x184e1f560 Token: 0x600009f Flags: 0x9e6
    int& get_PacketsSent();
    // RVA: 0x4e1f510 VA: 0x184e1f510 Token: 0x60000a0 Flags: 0x9e6
    int& get_PacketsLost();
    // RVA: 0x4e1f360 VA: 0x184e1f360 Token: 0x60000a1 Flags: 0x9e6
    int& get_IncomingDataTotal();
    // RVA: 0x4e1f400 VA: 0x184e1f400 Token: 0x60000a2 Flags: 0x9e6
    int& get_OutgoingDataTotal();
    // RVA: 0x4e1f1e0 VA: 0x184e1f1e0 Token: 0x60000a3 Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 35651 Token: 0x2000022
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`2<...> <>9__9_0; // 0x8
    // RVA: 0x4e26930 VA: 0x184e26930 Token: 0x60000ac Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000ad Flags: 0x1886
    void& .ctor();
    // RVA: 0x4e266e0 VA: 0x184e266e0 Token: 0x60000ae Flags: 0x83
    Framework.Value.Stream.IStream <.ctor>b__9_0(System.Buffers.IBufferWriter`1<...> buffer);
}

// TypeDefIndex: 35652 Token: 0x2000021
class Network.Connection.RoomConnections : object {
    Network.Connection.IRoomConnection <User>k__BackingField; // 0x10
    Network.Connection.IRoomConnection <RegionUser>k__BackingField; // 0x18
    Network.Connection.IRoomConnection <Battle>k__BackingField; // 0x20
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60000a6 Flags: 0x9e6
    Network.Connection.IRoomConnection get_User();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000a7 Flags: 0x9e6
    Network.Connection.IRoomConnection get_RegionUser();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000a8 Flags: 0x9e6
    Network.Connection.IRoomConnection get_Battle();
    // RVA: 0x4e1f780 VA: 0x184e1f780 Token: 0x60000a9 Flags: 0x1886
    void& .ctor(Framework.Network.Client.Host.IHost userHost, Framework.Network.Client.Host.IHost regionHost, Framework.Network.Client.Host.IHost battleHost, Framework.Core.Now.INow now, Network.Config.NetworkConfig config, GameStates.ConnectionState connectionState);
    // RVA: 0x4e1f600 VA: 0x184e1f600 Token: 0x60000aa Flags: 0x81
    Framework.Network.Client.NetworkPeer.INetworkPeer BuildPeer(Framework.Network.Client.Host.IHost host, Framework.Network.Client.NetworkProtocol.INetworkProtocol networkProtocol, Framework.Value.Format.IFormat format, Framework.Core.Now.INow now, System.TimeSpan& timeout);
    // RVA: 0x4e1f700 VA: 0x184e1f700 Token: 0x60000ab Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 35653 Token: 0x2000023
class Network.Config.GameConfig : object {
    System.Collections.Generic.List`1<...> ServerUrls; // 0x10
    System.Collections.Generic.IReadOnlyDictionary`2<...> RegionUrls; // 0x18
    bool& IsMaintenance; // 0x20
    int& MinBuildNumber; // 0x24
    string PrivacyPolicyUrl; // 0x28
    string GameSupportUrl; // 0x30
    System.Collections.Generic.List`1<...> SteamOpsUrls; // 0x38
    System.Collections.Generic.List`1<...> ReferencesUrls; // 0x40
    string ReferencesHash; // 0x48
    bool& PerformanceMonitoring; // 0x50
    System.TimeSpan& TpmEkTimeout; // 0x58
    Network.Config.EosConfig EosConfig; // 0x60
    System.Collections.Generic.List`1<...> ProxyConfigUrls; // 0x68
    bool& DevMode; // 0x70
    // RVA: 0x4e1d680 VA: 0x184e1d680 Token: 0x60000af Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35654 Token: 0x2000024
class Network.Config.EosConfig : object {
    string ClientId; // 0x10
    string ClientSecret; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000b0 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35655 Token: 0x2000025
class Network.Config.NetworkConfig : object {
    System.TimeSpan& <HttpTimeout>k__BackingField; // 0x10
    System.TimeSpan& <NetworkPeerTimeout>k__BackingField; // 0x18
    System.TimeSpan& <AuthTokenAttemptDelay>k__BackingField; // 0x20
    System.TimeSpan& <SteamAuthTicketTimeout>k__BackingField; // 0x28
    System.TimeSpan& <DnsTimeout>k__BackingField; // 0x30
    int& <DnsAttemptsCount>k__BackingField; // 0x38
    System.TimeSpan& <DnsAttemptDelay>k__BackingField; // 0x40
    System.TimeSpan& <HostStopTimeout>k__BackingField; // 0x48
    int& <UdpDefaultPing>k__BackingField; // 0x50
    int& <UdpMaxConnections>k__BackingField; // 0x54
    System.TimeSpan& <UdpUpdateTime>k__BackingField; // 0x58
    System.TimeSpan& <UdpTimeoutMinimum>k__BackingField; // 0x60
    System.TimeSpan& <UdpTimeoutMaximum>k__BackingField; // 0x68
    System.TimeSpan& <UdpThrottleInterval>k__BackingField; // 0x70
    System.TimeSpan& <NonBattleUdpPingInterval>k__BackingField; // 0x78
    System.TimeSpan& <BattleUdpPingInterval>k__BackingField; // 0x80
    bool& <UdpIsChecksumEnabled>k__BackingField; // 0x88
    bool& <UdpIsCompressionEnabled>k__BackingField; // 0x89
    bool& <UdpIsStatisticEnabled>k__BackingField; // 0x8a
    System.TimeSpan& <UdpStatisticUpdateTime>k__BackingField; // 0x90
    int& <GameRequestAttemptsCount>k__BackingField; // 0x98
    System.TimeSpan& <GameRequestAttemptDelay>k__BackingField; // 0xa0
    int& <UdpConnectAttemptsCount>k__BackingField; // 0xa8
    System.TimeSpan& <UdpConnectAttemptDelay>k__BackingField; // 0xb0
    System.TimeSpan& <UdpUnstableDirectConnectionTime>k__BackingField; // 0xb8
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60000b1 Flags: 0x886
    System.TimeSpan& get_HttpTimeout();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000b2 Flags: 0x886
    System.TimeSpan& get_NetworkPeerTimeout();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000b3 Flags: 0x886
    System.TimeSpan& get_AuthTokenAttemptDelay();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60000b4 Flags: 0x886
    System.TimeSpan& get_SteamAuthTicketTimeout();
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60000b5 Flags: 0x886
    System.TimeSpan& get_DnsTimeout();
    // RVA: 0x7bb080 VA: 0x1807bb080 Token: 0x60000b6 Flags: 0x886
    int& get_DnsAttemptsCount();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60000b7 Flags: 0x886
    System.TimeSpan& get_DnsAttemptDelay();
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60000b8 Flags: 0x886
    System.TimeSpan& get_HostStopTimeout();
    // RVA: 0x8df770 VA: 0x1808df770 Token: 0x60000b9 Flags: 0x886
    int& get_UdpDefaultPing();
    // RVA: 0x8df7a0 VA: 0x1808df7a0 Token: 0x60000ba Flags: 0x886
    int& get_UdpMaxConnections();
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x60000bb Flags: 0x886
    System.TimeSpan& get_UdpUpdateTime();
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x60000bc Flags: 0x886
    System.TimeSpan& get_UdpTimeoutMinimum();
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x60000bd Flags: 0x886
    System.TimeSpan& get_UdpTimeoutMaximum();
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x60000be Flags: 0x886
    System.TimeSpan& get_UdpThrottleInterval();
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x60000bf Flags: 0x886
    System.TimeSpan& get_NonBattleUdpPingInterval();
    // RVA: 0x925800 VA: 0x180925800 Token: 0x60000c0 Flags: 0x886
    System.TimeSpan& get_BattleUdpPingInterval();
    // RVA: 0xe79b00 VA: 0x180e79b00 Token: 0x60000c1 Flags: 0x886
    bool& get_UdpIsChecksumEnabled();
    // RVA: 0x4e1d9e0 VA: 0x184e1d9e0 Token: 0x60000c2 Flags: 0x886
    bool& get_UdpIsCompressionEnabled();
    // RVA: 0x4e1d9f0 VA: 0x184e1d9f0 Token: 0x60000c3 Flags: 0x886
    bool& get_UdpIsStatisticEnabled();
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x60000c4 Flags: 0x886
    System.TimeSpan& get_UdpStatisticUpdateTime();
    // RVA: 0x7aafa0 VA: 0x1807aafa0 Token: 0x60000c5 Flags: 0x886
    int& get_GameRequestAttemptsCount();
    // RVA: 0x7aafc0 VA: 0x1807aafc0 Token: 0x60000c6 Flags: 0x886
    System.TimeSpan& get_GameRequestAttemptDelay();
    // RVA: 0xb5da80 VA: 0x180b5da80 Token: 0x60000c7 Flags: 0x886
    int& get_UdpConnectAttemptsCount();
    // RVA: 0x8e1ae0 VA: 0x1808e1ae0 Token: 0x60000c8 Flags: 0x886
    System.TimeSpan& get_UdpConnectAttemptDelay();
    // RVA: 0x926df0 VA: 0x180926df0 Token: 0x60000c9 Flags: 0x886
    System.TimeSpan& get_UdpUnstableDirectConnectionTime();
    // RVA: 0x4e1d7f0 VA: 0x184e1d7f0 Token: 0x60000ca Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35656 Token: 0x2000026
class Network.Analytics.NetworkUdpAnalyticsRules : object {
    // RVA: 0x4e1dad0 VA: 0x184e1dad0 Token: 0x60000cb Flags: 0x96
    void& SendUdpRequest(Analytics.Providers.IFluentAnalyticsBatchProvider analyticsBatchProvider, string sessionId, string host, bool& isProxy, string connectionId);
    // RVA: 0x4e1da00 VA: 0x184e1da00 Token: 0x60000cc Flags: 0x96
    void& SendUdpErrorRequest(Analytics.Providers.IFluentAnalyticsBatchProvider analyticsBatchProvider, string sessionId, string host, bool& isProxy, string connectionId, string error);
}

// TypeDefIndex: 35657 Token: 0x2000028
class .__StaticArrayInitTypeSize=669 : System.ValueType {
}

// TypeDefIndex: 35658 Token: 0x2000029
class .__StaticArrayInitTypeSize=1125 : System.ValueType {
}

// TypeDefIndex: 35659 Token: 0x2000027
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=1125& 41DAB79484CFEA75A485FCF7D7ACB429962AD7D88B0A4DD90884B5F5631B804B; // 0x0
    __StaticArrayInitTypeSize=669& 9910AD67B8577703D11AFA6AFC613571C3B7C026360A0DF3F5B87DBE1B344CBD; // 0x465
}
