// TypeDefIndex: 35990 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 35991 Token: 0x2000002
class Microsoft.CodeAnalysis.EmbeddedAttribute : System.Attribute {
    // RVA: 0x7b6c60 VA: 0x1807b6c60 Token: 0x6000001 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35992 Token: 0x2000003
class System.Runtime.CompilerServices.NullableAttribute : System.Attribute {
    byte[] NullableFlags; // 0x10
    // RVA: 0x908900 VA: 0x180908900 Token: 0x6000002 Flags: 0x1886
    void& .ctor(byte& );
    // RVA: 0x8e2a90 VA: 0x1808e2a90 Token: 0x6000003 Flags: 0x1886
    void& .ctor(byte[] );
}

// TypeDefIndex: 35993 Token: 0x2000004
class System.Runtime.CompilerServices.NullableContextAttribute : System.Attribute {
    byte& Flag; // 0x10
    // RVA: 0x8e2ad0 VA: 0x1808e2ad0 Token: 0x6000004 Flags: 0x1886
    void& .ctor(byte& );
}

// TypeDefIndex: 35994 Token: 0x2000006
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 35995 Token: 0x2000005
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x90a6b0 VA: 0x18090a6b0 Token: 0x6000005 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000006 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 35996 Token: 0x2000008
class .Error : Game.Start.StartGameError {
    string <Reason>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000013 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x906660 VA: 0x180906660 Token: 0x6000014 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000015 Flags: 0x886
    string get_Reason();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000016 Flags: 0x886
    void& set_Reason(string value);
    // RVA: 0x906650 VA: 0x180906650 Token: 0x6000017 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9064f0 VA: 0x1809064f0 Token: 0x6000018 Flags: 0xc6
    string ToString();
    // RVA: 0x906450 VA: 0x180906450 Token: 0x6000019 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600001a Flags: 0x896
    bool& op_Inequality(Error left, Error right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600001b Flags: 0x896
    bool& op_Equality(Error left, Error right);
    // RVA: 0x9063d0 VA: 0x1809063d0 Token: 0x600001c Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x906230 VA: 0x180906230 Token: 0x600001d Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600001e Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x9062c0 VA: 0x1809062c0 Token: 0x600001f Flags: 0x1c6
    bool& Equals(Error other);
    // RVA: 0x9065e0 VA: 0x1809065e0 Token: 0x6000020 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000021 Flags: 0x1884
    void& .ctor(Error original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000022 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 35997 Token: 0x2000009
class .HttpErrors : Game.Start.StartGameError {
    System.Collections.Generic.IEnumerable`1<...> <Reasons>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000023 Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> Reasons);
    // RVA: 0x907890 VA: 0x180907890 Token: 0x6000024 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000025 Flags: 0x886
    System.Collections.Generic.IEnumerable`1<...> get_Reasons();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000026 Flags: 0x886
    void& set_Reasons(System.Collections.Generic.IEnumerable`1<...> value);
    // RVA: 0x906af0 VA: 0x180906af0 Token: 0x6000027 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x907660 VA: 0x180907660 Token: 0x6000028 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x907730 VA: 0x180907730 Token: 0x6000029 Flags: 0xc6
    string ToString();
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600002a Flags: 0x896
    bool& op_Inequality(HttpErrors left, HttpErrors right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600002b Flags: 0x896
    bool& op_Equality(HttpErrors left, HttpErrors right);
    // RVA: 0x9075e0 VA: 0x1809075e0 Token: 0x600002c Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x907440 VA: 0x180907440 Token: 0x600002d Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600002e Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x9074d0 VA: 0x1809074d0 Token: 0x600002f Flags: 0x1c6
    bool& Equals(HttpErrors other);
    // RVA: 0x907820 VA: 0x180907820 Token: 0x6000030 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000031 Flags: 0x1884
    void& .ctor(HttpErrors original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000032 Flags: 0x86
    void& Deconstruct(System.Collections.Generic.IEnumerable`1<...> Reasons);
}

// TypeDefIndex: 35998 Token: 0x200000a
class .Errors : Game.Start.StartGameError {
    System.Collections.Generic.IEnumerable`1<...> <Reasons>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000033 Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> Reasons);
    // RVA: 0x906b00 VA: 0x180906b00 Token: 0x6000034 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000035 Flags: 0x886
    System.Collections.Generic.IEnumerable`1<...> get_Reasons();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000036 Flags: 0x886
    void& set_Reasons(System.Collections.Generic.IEnumerable`1<...> value);
    // RVA: 0x906af0 VA: 0x180906af0 Token: 0x6000037 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9068d0 VA: 0x1809068d0 Token: 0x6000038 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x906990 VA: 0x180906990 Token: 0x6000039 Flags: 0xc6
    string ToString();
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600003a Flags: 0x896
    bool& op_Inequality(Errors left, Errors right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600003b Flags: 0x896
    bool& op_Equality(Errors left, Errors right);
    // RVA: 0x906850 VA: 0x180906850 Token: 0x600003c Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9067c0 VA: 0x1809067c0 Token: 0x600003d Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600003e Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x9066b0 VA: 0x1809066b0 Token: 0x600003f Flags: 0x1c6
    bool& Equals(Errors other);
    // RVA: 0x906a80 VA: 0x180906a80 Token: 0x6000040 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000041 Flags: 0x1884
    void& .ctor(Errors original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000042 Flags: 0x86
    void& Deconstruct(System.Collections.Generic.IEnumerable`1<...> Reasons);
}

// TypeDefIndex: 35999 Token: 0x200000b
class .CompositeStartGameError : Game.Start.StartGameError {
    System.Collections.Generic.IEnumerable`1<...> <StartGameErrors>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000043 Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> StartGameErrors);
    // RVA: 0x9048e0 VA: 0x1809048e0 Token: 0x6000044 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000045 Flags: 0x886
    System.Collections.Generic.IEnumerable`1<...> get_StartGameErrors();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000046 Flags: 0x886
    void& set_StartGameErrors(System.Collections.Generic.IEnumerable`1<...> value);
    // RVA: 0x904820 VA: 0x180904820 Token: 0x6000047 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9045f0 VA: 0x1809045f0 Token: 0x6000048 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9046c0 VA: 0x1809046c0 Token: 0x6000049 Flags: 0xc6
    string ToString();
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600004a Flags: 0x896
    bool& op_Inequality(CompositeStartGameError left, CompositeStartGameError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600004b Flags: 0x896
    bool& op_Equality(CompositeStartGameError left, CompositeStartGameError right);
    // RVA: 0x904570 VA: 0x180904570 Token: 0x600004c Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9044e0 VA: 0x1809044e0 Token: 0x600004d Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600004e Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x9043d0 VA: 0x1809043d0 Token: 0x600004f Flags: 0x1c6
    bool& Equals(CompositeStartGameError other);
    // RVA: 0x9047b0 VA: 0x1809047b0 Token: 0x6000050 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000051 Flags: 0x1884
    void& .ctor(CompositeStartGameError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000052 Flags: 0x86
    void& Deconstruct(System.Collections.Generic.IEnumerable`1<...> StartGameErrors);
}

// TypeDefIndex: 36000 Token: 0x200000c
class .AddressableDownloadingFailedContentError : Error {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000053 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x9031e0 VA: 0x1809031e0 Token: 0x6000054 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x9031d0 VA: 0x1809031d0 Token: 0x6000055 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x903000 VA: 0x180903000 Token: 0x6000056 Flags: 0xc6
    string ToString();
    // RVA: 0x902ff0 VA: 0x180902ff0 Token: 0x6000057 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x6000058 Flags: 0x896
    bool& op_Inequality(AddressableDownloadingFailedContentError left, AddressableDownloadingFailedContentError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x6000059 Flags: 0x896
    bool& op_Equality(AddressableDownloadingFailedContentError left, AddressableDownloadingFailedContentError right);
    // RVA: 0x902fe0 VA: 0x180902fe0 Token: 0x600005a Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x902f40 VA: 0x180902f40 Token: 0x600005b Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600005c Flags: 0xe6
    bool& Equals(Error other);
    // RVA: 0x902fd0 VA: 0x180902fd0 Token: 0x600005d Flags: 0x1c6
    bool& Equals(AddressableDownloadingFailedContentError other);
    // RVA: 0x9030f0 VA: 0x1809030f0 Token: 0x600005e Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x600005f Flags: 0x1884
    void& .ctor(AddressableDownloadingFailedContentError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000060 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36001 Token: 0x200000d
class .AntiCheatViolationError : Game.Start.StartGameError {
    string <ViolationMessage>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000061 Flags: 0x1886
    void& .ctor(string ViolationMessage);
    // RVA: 0x9036d0 VA: 0x1809036d0 Token: 0x6000062 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000063 Flags: 0x886
    string get_ViolationMessage();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000064 Flags: 0x886
    void& set_ViolationMessage(string value);
    // RVA: 0x9036c0 VA: 0x1809036c0 Token: 0x6000065 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x903560 VA: 0x180903560 Token: 0x6000066 Flags: 0xc6
    string ToString();
    // RVA: 0x9034c0 VA: 0x1809034c0 Token: 0x6000067 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x6000068 Flags: 0x896
    bool& op_Inequality(AntiCheatViolationError left, AntiCheatViolationError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x6000069 Flags: 0x896
    bool& op_Equality(AntiCheatViolationError left, AntiCheatViolationError right);
    // RVA: 0x903440 VA: 0x180903440 Token: 0x600006a Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9032a0 VA: 0x1809032a0 Token: 0x600006b Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600006c Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903330 VA: 0x180903330 Token: 0x600006d Flags: 0x1c6
    bool& Equals(AntiCheatViolationError other);
    // RVA: 0x903650 VA: 0x180903650 Token: 0x600006e Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x600006f Flags: 0x1884
    void& .ctor(AntiCheatViolationError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000070 Flags: 0x86
    void& Deconstruct(string ViolationMessage);
}

// TypeDefIndex: 36002 Token: 0x200000e
class .BanError : Game.Start.StartGameError {
    long& <TimeLeft>k__BackingField; // 0x10
    Models.References.Ban.BanReasonDescription <Reason>k__BackingField; // 0x18
    string <GameSupportUrl>k__BackingField; // 0x20
    // RVA: 0x903e00 VA: 0x180903e00 Token: 0x6000071 Flags: 0x1886
    void& .ctor(long& TimeLeft, Models.References.Ban.BanReasonDescription Reason, string GameSupportUrl);
    // RVA: 0x903e50 VA: 0x180903e50 Token: 0x6000072 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000073 Flags: 0x886
    long& get_TimeLeft();
    // RVA: 0x8bfd60 VA: 0x1808bfd60 Token: 0x6000074 Flags: 0x886
    void& set_TimeLeft(long& value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000075 Flags: 0x886
    Models.References.Ban.BanReasonDescription get_Reason();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000076 Flags: 0x886
    void& set_Reason(Models.References.Ban.BanReasonDescription value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000077 Flags: 0x886
    string get_GameSupportUrl();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000078 Flags: 0x886
    void& set_GameSupportUrl(string value);
    // RVA: 0x7e3ab0 VA: 0x1807e3ab0 Token: 0x6000079 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x903c20 VA: 0x180903c20 Token: 0x600007a Flags: 0xc6
    string ToString();
    // RVA: 0x903b10 VA: 0x180903b10 Token: 0x600007b Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600007c Flags: 0x896
    bool& op_Inequality(BanError left, BanError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600007d Flags: 0x896
    bool& op_Equality(BanError left, BanError right);
    // RVA: 0x9039f0 VA: 0x1809039f0 Token: 0x600007e Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9037d0 VA: 0x1809037d0 Token: 0x600007f Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000080 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903860 VA: 0x180903860 Token: 0x6000081 Flags: 0x1c6
    bool& Equals(BanError other);
    // RVA: 0x903d10 VA: 0x180903d10 Token: 0x6000082 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903da0 VA: 0x180903da0 Token: 0x6000083 Flags: 0x1884
    void& .ctor(BanError original);
    // RVA: 0x903790 VA: 0x180903790 Token: 0x6000084 Flags: 0x86
    void& Deconstruct(long TimeLeft, Models.References.Ban.BanReasonDescription Reason, string GameSupportUrl);
}

// TypeDefIndex: 36003 Token: 0x200000f
class .BuildNumberStartGameError : Game.Start.StartGameError {
    // RVA: 0x904130 VA: 0x180904130 Token: 0x6000085 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x904120 VA: 0x180904120 Token: 0x6000086 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x903fe0 VA: 0x180903fe0 Token: 0x6000087 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x6000088 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x6000089 Flags: 0x896
    bool& op_Inequality(BuildNumberStartGameError left, BuildNumberStartGameError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600008a Flags: 0x896
    bool& op_Equality(BuildNumberStartGameError left, BuildNumberStartGameError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x600008b Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x903f30 VA: 0x180903f30 Token: 0x600008c Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600008d Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x600008e Flags: 0x1c6
    bool& Equals(BuildNumberStartGameError other);
    // RVA: 0x9040d0 VA: 0x1809040d0 Token: 0x600008f Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000090 Flags: 0x1884
    void& .ctor(BuildNumberStartGameError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000091 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36004 Token: 0x2000010
class .CheckForCatalogUpdatesFailedError : Error {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000092 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x904380 VA: 0x180904380 Token: 0x6000093 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x904370 VA: 0x180904370 Token: 0x6000094 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x904210 VA: 0x180904210 Token: 0x6000095 Flags: 0xc6
    string ToString();
    // RVA: 0x902ff0 VA: 0x180902ff0 Token: 0x6000096 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x6000097 Flags: 0x896
    bool& op_Inequality(CheckForCatalogUpdatesFailedError left, CheckForCatalogUpdatesFailedError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x6000098 Flags: 0x896
    bool& op_Equality(CheckForCatalogUpdatesFailedError left, CheckForCatalogUpdatesFailedError right);
    // RVA: 0x902fe0 VA: 0x180902fe0 Token: 0x6000099 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x904180 VA: 0x180904180 Token: 0x600009a Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600009b Flags: 0xe6
    bool& Equals(Error other);
    // RVA: 0x902fd0 VA: 0x180902fd0 Token: 0x600009c Flags: 0x1c6
    bool& Equals(CheckForCatalogUpdatesFailedError other);
    // RVA: 0x904300 VA: 0x180904300 Token: 0x600009d Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x600009e Flags: 0x1884
    void& .ctor(CheckForCatalogUpdatesFailedError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x600009f Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36005 Token: 0x2000011
class .DecodeFailedConfigError : Game.Start.StartGameError {
    string <Url>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60000a0 Flags: 0x1886
    void& .ctor(string Url);
    // RVA: 0x904f90 VA: 0x180904f90 Token: 0x60000a1 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60000a2 Flags: 0x886
    string get_Url();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60000a3 Flags: 0x886
    void& set_Url(string value);
    // RVA: 0x904f80 VA: 0x180904f80 Token: 0x60000a4 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x904e20 VA: 0x180904e20 Token: 0x60000a5 Flags: 0xc6
    string ToString();
    // RVA: 0x904d80 VA: 0x180904d80 Token: 0x60000a6 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60000a7 Flags: 0x896
    bool& op_Inequality(DecodeFailedConfigError left, DecodeFailedConfigError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60000a8 Flags: 0x896
    bool& op_Equality(DecodeFailedConfigError left, DecodeFailedConfigError right);
    // RVA: 0x904d00 VA: 0x180904d00 Token: 0x60000a9 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x904b60 VA: 0x180904b60 Token: 0x60000aa Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60000ab Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x904bf0 VA: 0x180904bf0 Token: 0x60000ac Flags: 0x1c6
    bool& Equals(DecodeFailedConfigError other);
    // RVA: 0x904f10 VA: 0x180904f10 Token: 0x60000ad Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60000ae Flags: 0x1884
    void& .ctor(DecodeFailedConfigError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60000af Flags: 0x86
    void& Deconstruct(string Url);
}

// TypeDefIndex: 36006 Token: 0x2000012
class .DecodeFailedReferencesError : Game.Start.StartGameError {
    string <Url>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60000b0 Flags: 0x1886
    void& .ctor(string Url);
    // RVA: 0x905410 VA: 0x180905410 Token: 0x60000b1 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60000b2 Flags: 0x886
    string get_Url();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60000b3 Flags: 0x886
    void& set_Url(string value);
    // RVA: 0x905400 VA: 0x180905400 Token: 0x60000b4 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9052a0 VA: 0x1809052a0 Token: 0x60000b5 Flags: 0xc6
    string ToString();
    // RVA: 0x905200 VA: 0x180905200 Token: 0x60000b6 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60000b7 Flags: 0x896
    bool& op_Inequality(DecodeFailedReferencesError left, DecodeFailedReferencesError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60000b8 Flags: 0x896
    bool& op_Equality(DecodeFailedReferencesError left, DecodeFailedReferencesError right);
    // RVA: 0x905180 VA: 0x180905180 Token: 0x60000b9 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9050f0 VA: 0x1809050f0 Token: 0x60000ba Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60000bb Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x904fe0 VA: 0x180904fe0 Token: 0x60000bc Flags: 0x1c6
    bool& Equals(DecodeFailedReferencesError other);
    // RVA: 0x905390 VA: 0x180905390 Token: 0x60000bd Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60000be Flags: 0x1884
    void& .ctor(DecodeFailedReferencesError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60000bf Flags: 0x86
    void& Deconstruct(string Url);
}

// TypeDefIndex: 36007 Token: 0x2000013
class .EosAntiCheatInitializationError : Game.Start.StartGameError {
    // RVA: 0x905640 VA: 0x180905640 Token: 0x60000c0 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x905630 VA: 0x180905630 Token: 0x60000c1 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9054f0 VA: 0x1809054f0 Token: 0x60000c2 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x60000c3 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60000c4 Flags: 0x896
    bool& op_Inequality(EosAntiCheatInitializationError left, EosAntiCheatInitializationError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60000c5 Flags: 0x896
    bool& op_Equality(EosAntiCheatInitializationError left, EosAntiCheatInitializationError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x60000c6 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x905460 VA: 0x180905460 Token: 0x60000c7 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60000c8 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x60000c9 Flags: 0x1c6
    bool& Equals(EosAntiCheatInitializationError other);
    // RVA: 0x9055e0 VA: 0x1809055e0 Token: 0x60000ca Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000cb Flags: 0x1884
    void& .ctor(EosAntiCheatInitializationError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000cc Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36008 Token: 0x2000014
class .EosAntiCheatModuleNotLoadedError : Game.Start.StartGameError {
    int& <ErrorCode>k__BackingField; // 0x10
    // RVA: 0x905b10 VA: 0x180905b10 Token: 0x60000cd Flags: 0x1886
    void& .ctor(int& ErrorCode);
    // RVA: 0x905b30 VA: 0x180905b30 Token: 0x60000ce Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7aa080 VA: 0x1807aa080 Token: 0x60000cf Flags: 0x886
    int& get_ErrorCode();
    // RVA: 0x7ab1a0 VA: 0x1807ab1a0 Token: 0x60000d0 Flags: 0x886
    void& set_ErrorCode(int& value);
    // RVA: 0x905b20 VA: 0x180905b20 Token: 0x60000d1 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x905970 VA: 0x180905970 Token: 0x60000d2 Flags: 0xc6
    string ToString();
    // RVA: 0x9058c0 VA: 0x1809058c0 Token: 0x60000d3 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60000d4 Flags: 0x896
    bool& op_Inequality(EosAntiCheatModuleNotLoadedError left, EosAntiCheatModuleNotLoadedError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60000d5 Flags: 0x896
    bool& op_Equality(EosAntiCheatModuleNotLoadedError left, EosAntiCheatModuleNotLoadedError right);
    // RVA: 0x905840 VA: 0x180905840 Token: 0x60000d6 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9056a0 VA: 0x1809056a0 Token: 0x60000d7 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60000d8 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x905730 VA: 0x180905730 Token: 0x60000d9 Flags: 0x1c6
    bool& Equals(EosAntiCheatModuleNotLoadedError other);
    // RVA: 0x905a60 VA: 0x180905a60 Token: 0x60000da Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x905ad0 VA: 0x180905ad0 Token: 0x60000db Flags: 0x1884
    void& .ctor(EosAntiCheatModuleNotLoadedError original);
    // RVA: 0x905690 VA: 0x180905690 Token: 0x60000dc Flags: 0x86
    void& Deconstruct(int ErrorCode);
}

// TypeDefIndex: 36009 Token: 0x2000015
class .EosAuthorizationError : Game.Start.StartGameError {
    string <Reason>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60000dd Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x905fb0 VA: 0x180905fb0 Token: 0x60000de Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60000df Flags: 0x886
    string get_Reason();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60000e0 Flags: 0x886
    void& set_Reason(string value);
    // RVA: 0x905fa0 VA: 0x180905fa0 Token: 0x60000e1 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x905e40 VA: 0x180905e40 Token: 0x60000e2 Flags: 0xc6
    string ToString();
    // RVA: 0x905da0 VA: 0x180905da0 Token: 0x60000e3 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60000e4 Flags: 0x896
    bool& op_Inequality(EosAuthorizationError left, EosAuthorizationError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60000e5 Flags: 0x896
    bool& op_Equality(EosAuthorizationError left, EosAuthorizationError right);
    // RVA: 0x905d20 VA: 0x180905d20 Token: 0x60000e6 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x905b80 VA: 0x180905b80 Token: 0x60000e7 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60000e8 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x905c10 VA: 0x180905c10 Token: 0x60000e9 Flags: 0x1c6
    bool& Equals(EosAuthorizationError other);
    // RVA: 0x905f30 VA: 0x180905f30 Token: 0x60000ea Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60000eb Flags: 0x1884
    void& .ctor(EosAuthorizationError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60000ec Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36010 Token: 0x2000016
class .EosPlatformInitializationError : Game.Start.StartGameError {
    // RVA: 0x9061e0 VA: 0x1809061e0 Token: 0x60000ed Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x9061d0 VA: 0x1809061d0 Token: 0x60000ee Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x906090 VA: 0x180906090 Token: 0x60000ef Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x60000f0 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60000f1 Flags: 0x896
    bool& op_Inequality(EosPlatformInitializationError left, EosPlatformInitializationError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60000f2 Flags: 0x896
    bool& op_Equality(EosPlatformInitializationError left, EosPlatformInitializationError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x60000f3 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x906000 VA: 0x180906000 Token: 0x60000f4 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60000f5 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x60000f6 Flags: 0x1c6
    bool& Equals(EosPlatformInitializationError other);
    // RVA: 0x906180 VA: 0x180906180 Token: 0x60000f7 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000f8 Flags: 0x1884
    void& .ctor(EosPlatformInitializationError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000f9 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36011 Token: 0x2000017
class .GameTokenError : Error {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60000fa Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x906d50 VA: 0x180906d50 Token: 0x60000fb Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x906d40 VA: 0x180906d40 Token: 0x60000fc Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x906be0 VA: 0x180906be0 Token: 0x60000fd Flags: 0xc6
    string ToString();
    // RVA: 0x902ff0 VA: 0x180902ff0 Token: 0x60000fe Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x60000ff Flags: 0x896
    bool& op_Inequality(GameTokenError left, GameTokenError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x6000100 Flags: 0x896
    bool& op_Equality(GameTokenError left, GameTokenError right);
    // RVA: 0x902fe0 VA: 0x180902fe0 Token: 0x6000101 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x906b50 VA: 0x180906b50 Token: 0x6000102 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000103 Flags: 0xe6
    bool& Equals(Error other);
    // RVA: 0x902fd0 VA: 0x180902fd0 Token: 0x6000104 Flags: 0x1c6
    bool& Equals(GameTokenError other);
    // RVA: 0x906cd0 VA: 0x180906cd0 Token: 0x6000105 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000106 Flags: 0x1884
    void& .ctor(GameTokenError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000107 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36012 Token: 0x2000018
class .HardwareWarningQuitError : Game.Start.StartGameError {
    // RVA: 0x906f70 VA: 0x180906f70 Token: 0x6000108 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7e3ab0 VA: 0x1807e3ab0 Token: 0x6000109 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x906e30 VA: 0x180906e30 Token: 0x600010a Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x600010b Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600010c Flags: 0x896
    bool& op_Inequality(HardwareWarningQuitError left, HardwareWarningQuitError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600010d Flags: 0x896
    bool& op_Equality(HardwareWarningQuitError left, HardwareWarningQuitError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x600010e Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x906da0 VA: 0x180906da0 Token: 0x600010f Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000110 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x6000111 Flags: 0x1c6
    bool& Equals(HardwareWarningQuitError other);
    // RVA: 0x906f20 VA: 0x180906f20 Token: 0x6000112 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000113 Flags: 0x1884
    void& .ctor(HardwareWarningQuitError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000114 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36013 Token: 0x2000019
class .HashFailedReferencesError : Game.Start.StartGameError {
    string <Url>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000115 Flags: 0x1886
    void& .ctor(string Url);
    // RVA: 0x9073f0 VA: 0x1809073f0 Token: 0x6000116 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000117 Flags: 0x886
    string get_Url();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000118 Flags: 0x886
    void& set_Url(string value);
    // RVA: 0x9073e0 VA: 0x1809073e0 Token: 0x6000119 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x907280 VA: 0x180907280 Token: 0x600011a Flags: 0xc6
    string ToString();
    // RVA: 0x9071e0 VA: 0x1809071e0 Token: 0x600011b Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600011c Flags: 0x896
    bool& op_Inequality(HashFailedReferencesError left, HashFailedReferencesError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600011d Flags: 0x896
    bool& op_Equality(HashFailedReferencesError left, HashFailedReferencesError right);
    // RVA: 0x907160 VA: 0x180907160 Token: 0x600011e Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x906fc0 VA: 0x180906fc0 Token: 0x600011f Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000120 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x907050 VA: 0x180907050 Token: 0x6000121 Flags: 0x1c6
    bool& Equals(HashFailedReferencesError other);
    // RVA: 0x907370 VA: 0x180907370 Token: 0x6000122 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000123 Flags: 0x1884
    void& .ctor(HashFailedReferencesError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000124 Flags: 0x86
    void& Deconstruct(string Url);
}

// TypeDefIndex: 36014 Token: 0x200001a
class .LoadingFailedConfigError : HttpErrors {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000125 Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> Reasons);
    // RVA: 0x907b10 VA: 0x180907b10 Token: 0x6000126 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x907b00 VA: 0x180907b00 Token: 0x6000127 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9079a0 VA: 0x1809079a0 Token: 0x6000128 Flags: 0xc6
    string ToString();
    // RVA: 0x907990 VA: 0x180907990 Token: 0x6000129 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x600012a Flags: 0x896
    bool& op_Inequality(LoadingFailedConfigError left, LoadingFailedConfigError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x600012b Flags: 0x896
    bool& op_Equality(LoadingFailedConfigError left, LoadingFailedConfigError right);
    // RVA: 0x907980 VA: 0x180907980 Token: 0x600012c Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9078e0 VA: 0x1809078e0 Token: 0x600012d Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600012e Flags: 0xe6
    bool& Equals(HttpErrors other);
    // RVA: 0x907970 VA: 0x180907970 Token: 0x600012f Flags: 0x1c6
    bool& Equals(LoadingFailedConfigError other);
    // RVA: 0x907a90 VA: 0x180907a90 Token: 0x6000130 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000131 Flags: 0x1884
    void& .ctor(LoadingFailedConfigError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000132 Flags: 0x86
    void& Deconstruct(System.Collections.Generic.IEnumerable`1<...> Reasons);
}

// TypeDefIndex: 36015 Token: 0x200001b
class .LoadingFailedContentError : Game.Start.StartGameError {
    // RVA: 0x907d40 VA: 0x180907d40 Token: 0x6000133 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x907d30 VA: 0x180907d30 Token: 0x6000134 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x907bf0 VA: 0x180907bf0 Token: 0x6000135 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x6000136 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x6000137 Flags: 0x896
    bool& op_Inequality(LoadingFailedContentError left, LoadingFailedContentError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x6000138 Flags: 0x896
    bool& op_Equality(LoadingFailedContentError left, LoadingFailedContentError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x6000139 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x907b60 VA: 0x180907b60 Token: 0x600013a Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600013b Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x600013c Flags: 0x1c6
    bool& Equals(LoadingFailedContentError other);
    // RVA: 0x907ce0 VA: 0x180907ce0 Token: 0x600013d Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600013e Flags: 0x1884
    void& .ctor(LoadingFailedContentError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600013f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36016 Token: 0x200001c
class .LoadingFailedReferencesError : HttpErrors {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000140 Flags: 0x1886
    void& .ctor(System.Collections.Generic.IEnumerable`1<...> Reasons);
    // RVA: 0x907f90 VA: 0x180907f90 Token: 0x6000141 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x907f80 VA: 0x180907f80 Token: 0x6000142 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x907e20 VA: 0x180907e20 Token: 0x6000143 Flags: 0xc6
    string ToString();
    // RVA: 0x907990 VA: 0x180907990 Token: 0x6000144 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x6000145 Flags: 0x896
    bool& op_Inequality(LoadingFailedReferencesError left, LoadingFailedReferencesError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x6000146 Flags: 0x896
    bool& op_Equality(LoadingFailedReferencesError left, LoadingFailedReferencesError right);
    // RVA: 0x907980 VA: 0x180907980 Token: 0x6000147 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x907d90 VA: 0x180907d90 Token: 0x6000148 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000149 Flags: 0xe6
    bool& Equals(HttpErrors other);
    // RVA: 0x907970 VA: 0x180907970 Token: 0x600014a Flags: 0x1c6
    bool& Equals(LoadingFailedReferencesError other);
    // RVA: 0x907f10 VA: 0x180907f10 Token: 0x600014b Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x600014c Flags: 0x1884
    void& .ctor(LoadingFailedReferencesError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x600014d Flags: 0x86
    void& Deconstruct(System.Collections.Generic.IEnumerable`1<...> Reasons);
}

// TypeDefIndex: 36017 Token: 0x200001d
class .LoginRequestError : Game.Start.StartGameError {
    ClientCore.Http.HttpFail <Fail>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x600014e Flags: 0x1886
    void& .ctor(ClientCore.Http.HttpFail Fail);
    // RVA: 0x908460 VA: 0x180908460 Token: 0x600014f Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000150 Flags: 0x886
    ClientCore.Http.HttpFail get_Fail();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000151 Flags: 0x886
    void& set_Fail(ClientCore.Http.HttpFail value);
    // RVA: 0x908400 VA: 0x180908400 Token: 0x6000152 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9082a0 VA: 0x1809082a0 Token: 0x6000153 Flags: 0xc6
    string ToString();
    // RVA: 0x908200 VA: 0x180908200 Token: 0x6000154 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x6000155 Flags: 0x896
    bool& op_Inequality(LoginRequestError left, LoginRequestError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x6000156 Flags: 0x896
    bool& op_Equality(LoginRequestError left, LoginRequestError right);
    // RVA: 0x908180 VA: 0x180908180 Token: 0x6000157 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9080f0 VA: 0x1809080f0 Token: 0x6000158 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000159 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x907fe0 VA: 0x180907fe0 Token: 0x600015a Flags: 0x1c6
    bool& Equals(LoginRequestError other);
    // RVA: 0x908390 VA: 0x180908390 Token: 0x600015b Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x600015c Flags: 0x1884
    void& .ctor(LoginRequestError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x600015d Flags: 0x86
    void& Deconstruct(ClientCore.Http.HttpFail Fail);
}

// TypeDefIndex: 36018 Token: 0x200001e
class .MaintenanceServerStartGameError : Game.Start.StartGameError {
    // RVA: 0x908680 VA: 0x180908680 Token: 0x600015e Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7e3ab0 VA: 0x1807e3ab0 Token: 0x600015f Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x908540 VA: 0x180908540 Token: 0x6000160 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x6000161 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x6000162 Flags: 0x896
    bool& op_Inequality(MaintenanceServerStartGameError left, MaintenanceServerStartGameError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x6000163 Flags: 0x896
    bool& op_Equality(MaintenanceServerStartGameError left, MaintenanceServerStartGameError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x6000164 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9084b0 VA: 0x1809084b0 Token: 0x6000165 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000166 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x6000167 Flags: 0x1c6
    bool& Equals(MaintenanceServerStartGameError other);
    // RVA: 0x908630 VA: 0x180908630 Token: 0x6000168 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000169 Flags: 0x1884
    void& .ctor(MaintenanceServerStartGameError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600016a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36019 Token: 0x200001f
class .NotResolvedInputDevice : Game.Start.StartGameError {
    // RVA: 0x9088b0 VA: 0x1809088b0 Token: 0x600016b Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x9088a0 VA: 0x1809088a0 Token: 0x600016c Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x908760 VA: 0x180908760 Token: 0x600016d Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x600016e Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600016f Flags: 0x896
    bool& op_Inequality(NotResolvedInputDevice left, NotResolvedInputDevice right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x6000170 Flags: 0x896
    bool& op_Equality(NotResolvedInputDevice left, NotResolvedInputDevice right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x6000171 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9086d0 VA: 0x1809086d0 Token: 0x6000172 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000173 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x6000174 Flags: 0x1c6
    bool& Equals(NotResolvedInputDevice other);
    // RVA: 0x908850 VA: 0x180908850 Token: 0x6000175 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000176 Flags: 0x1884
    void& .ctor(NotResolvedInputDevice original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000177 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36020 Token: 0x2000020
class .ResourceManagerError : Error {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000178 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x908b80 VA: 0x180908b80 Token: 0x6000179 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x908b70 VA: 0x180908b70 Token: 0x600017a Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x908a10 VA: 0x180908a10 Token: 0x600017b Flags: 0xc6
    string ToString();
    // RVA: 0x902ff0 VA: 0x180902ff0 Token: 0x600017c Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x600017d Flags: 0x896
    bool& op_Inequality(ResourceManagerError left, ResourceManagerError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x600017e Flags: 0x896
    bool& op_Equality(ResourceManagerError left, ResourceManagerError right);
    // RVA: 0x902fe0 VA: 0x180902fe0 Token: 0x600017f Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x908980 VA: 0x180908980 Token: 0x6000180 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000181 Flags: 0xe6
    bool& Equals(Error other);
    // RVA: 0x902fd0 VA: 0x180902fd0 Token: 0x6000182 Flags: 0x1c6
    bool& Equals(ResourceManagerError other);
    // RVA: 0x908b00 VA: 0x180908b00 Token: 0x6000183 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000184 Flags: 0x1884
    void& .ctor(ResourceManagerError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000185 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36021 Token: 0x2000021
class .SteamInitializationError : Error {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x6000186 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x90a050 VA: 0x18090a050 Token: 0x6000187 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x90a040 VA: 0x18090a040 Token: 0x6000188 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x909ee0 VA: 0x180909ee0 Token: 0x6000189 Flags: 0xc6
    string ToString();
    // RVA: 0x902ff0 VA: 0x180902ff0 Token: 0x600018a Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x600018b Flags: 0x896
    bool& op_Inequality(SteamInitializationError left, SteamInitializationError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x600018c Flags: 0x896
    bool& op_Equality(SteamInitializationError left, SteamInitializationError right);
    // RVA: 0x902fe0 VA: 0x180902fe0 Token: 0x600018d Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x909e50 VA: 0x180909e50 Token: 0x600018e Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600018f Flags: 0xe6
    bool& Equals(Error other);
    // RVA: 0x902fd0 VA: 0x180902fd0 Token: 0x6000190 Flags: 0x1c6
    bool& Equals(SteamInitializationError other);
    // RVA: 0x909fd0 VA: 0x180909fd0 Token: 0x6000191 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x6000192 Flags: 0x1884
    void& .ctor(SteamInitializationError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x6000193 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36022 Token: 0x2000022
class .SteamAuthTicketInvalidError : Game.Start.StartGameError {
    bool& <LoggedOn>k__BackingField; // 0x10
    // RVA: 0x909bb0 VA: 0x180909bb0 Token: 0x6000194 Flags: 0x1886
    void& .ctor(bool& LoggedOn);
    // RVA: 0x909bd0 VA: 0x180909bd0 Token: 0x6000195 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x6000196 Flags: 0x886
    bool& get_LoggedOn();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x6000197 Flags: 0x886
    void& set_LoggedOn(bool& value);
    // RVA: 0x909bc0 VA: 0x180909bc0 Token: 0x6000198 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x909a10 VA: 0x180909a10 Token: 0x6000199 Flags: 0xc6
    string ToString();
    // RVA: 0x909940 VA: 0x180909940 Token: 0x600019a Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x600019b Flags: 0x896
    bool& op_Inequality(SteamAuthTicketInvalidError left, SteamAuthTicketInvalidError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x600019c Flags: 0x896
    bool& op_Equality(SteamAuthTicketInvalidError left, SteamAuthTicketInvalidError right);
    // RVA: 0x9098c0 VA: 0x1809098c0 Token: 0x600019d Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x909720 VA: 0x180909720 Token: 0x600019e Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x600019f Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x9097b0 VA: 0x1809097b0 Token: 0x60001a0 Flags: 0x1c6
    bool& Equals(SteamAuthTicketInvalidError other);
    // RVA: 0x909b00 VA: 0x180909b00 Token: 0x60001a1 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x909b70 VA: 0x180909b70 Token: 0x60001a2 Flags: 0x1884
    void& .ctor(SteamAuthTicketInvalidError original);
    // RVA: 0x909710 VA: 0x180909710 Token: 0x60001a3 Flags: 0x86
    void& Deconstruct(bool LoggedOn);
}

// TypeDefIndex: 36023 Token: 0x2000023
class .SteamAuthTicketFailedError : Game.Start.StartGameError {
    string <Result>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60001a4 Flags: 0x1886
    void& .ctor(string Result);
    // RVA: 0x9096c0 VA: 0x1809096c0 Token: 0x60001a5 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60001a6 Flags: 0x886
    string get_Result();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60001a7 Flags: 0x886
    void& set_Result(string value);
    // RVA: 0x9096b0 VA: 0x1809096b0 Token: 0x60001a8 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x909550 VA: 0x180909550 Token: 0x60001a9 Flags: 0xc6
    string ToString();
    // RVA: 0x9094b0 VA: 0x1809094b0 Token: 0x60001aa Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60001ab Flags: 0x896
    bool& op_Inequality(SteamAuthTicketFailedError left, SteamAuthTicketFailedError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60001ac Flags: 0x896
    bool& op_Equality(SteamAuthTicketFailedError left, SteamAuthTicketFailedError right);
    // RVA: 0x909430 VA: 0x180909430 Token: 0x60001ad Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x9093a0 VA: 0x1809093a0 Token: 0x60001ae Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60001af Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x909290 VA: 0x180909290 Token: 0x60001b0 Flags: 0x1c6
    bool& Equals(SteamAuthTicketFailedError other);
    // RVA: 0x909640 VA: 0x180909640 Token: 0x60001b1 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60001b2 Flags: 0x1884
    void& .ctor(SteamAuthTicketFailedError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60001b3 Flags: 0x86
    void& Deconstruct(string Result);
}

// TypeDefIndex: 36024 Token: 0x2000024
class .SteamAuthTicketTimeoutError : Game.Start.StartGameError {
    // RVA: 0x909e00 VA: 0x180909e00 Token: 0x60001b4 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x909df0 VA: 0x180909df0 Token: 0x60001b5 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x909cb0 VA: 0x180909cb0 Token: 0x60001b6 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x60001b7 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60001b8 Flags: 0x896
    bool& op_Inequality(SteamAuthTicketTimeoutError left, SteamAuthTicketTimeoutError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60001b9 Flags: 0x896
    bool& op_Equality(SteamAuthTicketTimeoutError left, SteamAuthTicketTimeoutError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x60001ba Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x909c20 VA: 0x180909c20 Token: 0x60001bb Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60001bc Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x60001bd Flags: 0x1c6
    bool& Equals(SteamAuthTicketTimeoutError other);
    // RVA: 0x909da0 VA: 0x180909da0 Token: 0x60001be Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001bf Flags: 0x1884
    void& .ctor(SteamAuthTicketTimeoutError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001c0 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36025 Token: 0x2000025
class .UnhandledException : Game.Start.StartGameError {
    string <Condition>k__BackingField; // 0x10
    string <StackTrace>k__BackingField; // 0x18
    // RVA: 0x90a5b0 VA: 0x18090a5b0 Token: 0x60001c1 Flags: 0x1886
    void& .ctor(string Condition, string StackTrace);
    // RVA: 0x90a660 VA: 0x18090a660 Token: 0x60001c2 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60001c3 Flags: 0x886
    string get_Condition();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60001c4 Flags: 0x886
    void& set_Condition(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60001c5 Flags: 0x886
    string get_StackTrace();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60001c6 Flags: 0x886
    void& set_StackTrace(string value);
    // RVA: 0x90a650 VA: 0x18090a650 Token: 0x60001c7 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x90a440 VA: 0x18090a440 Token: 0x60001c8 Flags: 0xc6
    string ToString();
    // RVA: 0x90a370 VA: 0x18090a370 Token: 0x60001c9 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60001ca Flags: 0x896
    bool& op_Inequality(UnhandledException left, UnhandledException right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60001cb Flags: 0x896
    bool& op_Equality(UnhandledException left, UnhandledException right);
    // RVA: 0x90a2b0 VA: 0x18090a2b0 Token: 0x60001cc Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x90a220 VA: 0x18090a220 Token: 0x60001cd Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60001ce Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x90a0e0 VA: 0x18090a0e0 Token: 0x60001cf Flags: 0x1c6
    bool& Equals(UnhandledException other);
    // RVA: 0x90a530 VA: 0x18090a530 Token: 0x60001d0 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x60001d1 Flags: 0x1884
    void& .ctor(UnhandledException original);
    // RVA: 0x90a0a0 VA: 0x18090a0a0 Token: 0x60001d2 Flags: 0x86
    void& Deconstruct(string Condition, string StackTrace);
}

// TypeDefIndex: 36026 Token: 0x2000026
class .UpdateCatalogsFailedError : Error {
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60001d3 Flags: 0x1886
    void& .ctor(string Reason);
    // RVA: 0x90a990 VA: 0x18090a990 Token: 0x60001d4 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x90a980 VA: 0x18090a980 Token: 0x60001d5 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x90a820 VA: 0x18090a820 Token: 0x60001d6 Flags: 0xc6
    string ToString();
    // RVA: 0x902ff0 VA: 0x180902ff0 Token: 0x60001d7 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903260 VA: 0x180903260 Token: 0x60001d8 Flags: 0x896
    bool& op_Inequality(UpdateCatalogsFailedError left, UpdateCatalogsFailedError right);
    // RVA: 0x903230 VA: 0x180903230 Token: 0x60001d9 Flags: 0x896
    bool& op_Equality(UpdateCatalogsFailedError left, UpdateCatalogsFailedError right);
    // RVA: 0x902fe0 VA: 0x180902fe0 Token: 0x60001da Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x90a790 VA: 0x18090a790 Token: 0x60001db Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60001dc Flags: 0xe6
    bool& Equals(Error other);
    // RVA: 0x902fd0 VA: 0x180902fd0 Token: 0x60001dd Flags: 0x1c6
    bool& Equals(UpdateCatalogsFailedError other);
    // RVA: 0x90a910 VA: 0x18090a910 Token: 0x60001de Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60001df Flags: 0x1884
    void& .ctor(UpdateCatalogsFailedError original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60001e0 Flags: 0x86
    void& Deconstruct(string Reason);
}

// TypeDefIndex: 36027 Token: 0x2000027
class .VersionNotFoundConfigError : Game.Start.StartGameError {
    string <Version>k__BackingField; // 0x10
    string <Url>k__BackingField; // 0x18
    // RVA: 0x90a5b0 VA: 0x18090a5b0 Token: 0x60001e1 Flags: 0x1886
    void& .ctor(string Version, string Url);
    // RVA: 0x90aec0 VA: 0x18090aec0 Token: 0x60001e2 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60001e3 Flags: 0x886
    string get_Version();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60001e4 Flags: 0x886
    void& set_Version(string value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60001e5 Flags: 0x886
    string get_Url();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60001e6 Flags: 0x886
    void& set_Url(string value);
    // RVA: 0x90aeb0 VA: 0x18090aeb0 Token: 0x60001e7 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x90ad40 VA: 0x18090ad40 Token: 0x60001e8 Flags: 0xc6
    string ToString();
    // RVA: 0x90ac70 VA: 0x18090ac70 Token: 0x60001e9 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60001ea Flags: 0x896
    bool& op_Inequality(VersionNotFoundConfigError left, VersionNotFoundConfigError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60001eb Flags: 0x896
    bool& op_Equality(VersionNotFoundConfigError left, VersionNotFoundConfigError right);
    // RVA: 0x90abb0 VA: 0x18090abb0 Token: 0x60001ec Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x90a9e0 VA: 0x18090a9e0 Token: 0x60001ed Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60001ee Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x90aa70 VA: 0x18090aa70 Token: 0x60001ef Flags: 0x1c6
    bool& Equals(VersionNotFoundConfigError other);
    // RVA: 0x90ae30 VA: 0x18090ae30 Token: 0x60001f0 Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x60001f1 Flags: 0x1884
    void& .ctor(VersionNotFoundConfigError original);
    // RVA: 0x90a0a0 VA: 0x18090a0a0 Token: 0x60001f2 Flags: 0x86
    void& Deconstruct(string Version, string Url);
}

// TypeDefIndex: 36028 Token: 0x2000028
class .ConnectionLostError : Game.Start.StartGameError {
    // RVA: 0x904b10 VA: 0x180904b10 Token: 0x60001f3 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x904b00 VA: 0x180904b00 Token: 0x60001f4 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9049c0 VA: 0x1809049c0 Token: 0x60001f5 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x60001f6 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x60001f7 Flags: 0x896
    bool& op_Inequality(ConnectionLostError left, ConnectionLostError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x60001f8 Flags: 0x896
    bool& op_Equality(ConnectionLostError left, ConnectionLostError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x60001f9 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x904930 VA: 0x180904930 Token: 0x60001fa Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60001fb Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x60001fc Flags: 0x1c6
    bool& Equals(ConnectionLostError other);
    // RVA: 0x904ab0 VA: 0x180904ab0 Token: 0x60001fd Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001fe Flags: 0x1884
    void& .ctor(ConnectionLostError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001ff Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36029 Token: 0x2000029
class .SecurityViolationError : Game.Start.StartGameError {
    // RVA: 0x908db0 VA: 0x180908db0 Token: 0x6000200 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x908da0 VA: 0x180908da0 Token: 0x6000201 Flags: 0x8c6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x908c60 VA: 0x180908c60 Token: 0x6000202 Flags: 0xc6
    string ToString();
    // RVA: 0x903fd0 VA: 0x180903fd0 Token: 0x6000203 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x903750 VA: 0x180903750 Token: 0x6000204 Flags: 0x896
    bool& op_Inequality(SecurityViolationError left, SecurityViolationError right);
    // RVA: 0x903720 VA: 0x180903720 Token: 0x6000205 Flags: 0x896
    bool& op_Equality(SecurityViolationError left, SecurityViolationError right);
    // RVA: 0x903fc0 VA: 0x180903fc0 Token: 0x6000206 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x908bd0 VA: 0x180908bd0 Token: 0x6000207 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000208 Flags: 0xe6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x903ea0 VA: 0x180903ea0 Token: 0x6000209 Flags: 0x1c6
    bool& Equals(SecurityViolationError other);
    // RVA: 0x908d50 VA: 0x180908d50 Token: 0x600020a Flags: 0xc6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600020b Flags: 0x1884
    void& .ctor(SecurityViolationError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600020c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 36030 Token: 0x2000007
class Game.Start.StartGameError : object {
    // RVA: 0x9091d0 VA: 0x1809091d0 Token: 0x6000007 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x0 VA: 0x0 Token: 0x6000008 Flags: 0xdc6
    Game.Start.StartGameErrorCode& get_Code();
    // RVA: 0x9090e0 VA: 0x1809090e0 Token: 0x6000009 Flags: 0xc6
    string ToString();
    // RVA: 0x909020 VA: 0x180909020 Token: 0x600000a Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x909250 VA: 0x180909250 Token: 0x600000b Flags: 0x896
    bool& op_Inequality(Game.Start.StartGameError left, Game.Start.StartGameError right);
    // RVA: 0x909220 VA: 0x180909220 Token: 0x600000c Flags: 0x896
    bool& op_Equality(Game.Start.StartGameError left, Game.Start.StartGameError right);
    // RVA: 0x908fa0 VA: 0x180908fa0 Token: 0x600000d Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x908f10 VA: 0x180908f10 Token: 0x600000e Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x908e80 VA: 0x180908e80 Token: 0x600000f Flags: 0x1c6
    bool& Equals(Game.Start.StartGameError other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000010 Flags: 0x5c6
    Game.Start.StartGameError <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000011 Flags: 0x1884
    void& .ctor(Game.Start.StartGameError original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000012 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 36031 Token: 0x200002a
class Game.Start.StartGameErrorCategory : int& {
    int& value__; // 0x10
    Game.Start.StartGameErrorCategory& None; // 0x0
    Game.Start.StartGameErrorCategory& Content; // 0x0
    Game.Start.StartGameErrorCategory& Network; // 0x0
    Game.Start.StartGameErrorCategory& Version; // 0x0
    Game.Start.StartGameErrorCategory& Account; // 0x0
    Game.Start.StartGameErrorCategory& Security; // 0x0
    Game.Start.StartGameErrorCategory& Device; // 0x0
    Game.Start.StartGameErrorCategory& Unknown; // 0x0
}

// TypeDefIndex: 36032 Token: 0x200002b
class Game.Start.StartGameErrorCode : int& {
    int& value__; // 0x10
    Game.Start.StartGameErrorCode& None; // 0x0
    Game.Start.StartGameErrorCode& ConfigLoadingFailed; // 0x0
    Game.Start.StartGameErrorCode& ConfigDecodeFailed; // 0x0
    Game.Start.StartGameErrorCode& ReferencesLoadingFailed; // 0x0
    Game.Start.StartGameErrorCode& ContentLoadingFailed; // 0x0
    Game.Start.StartGameErrorCode& ContentDownloadingFailed; // 0x0
    Game.Start.StartGameErrorCode& CatalogUpdatesCheckFailed; // 0x0
    Game.Start.StartGameErrorCode& CatalogsUpdateFailed; // 0x0
    Game.Start.StartGameErrorCode& ResourceManagerFailed; // 0x0
    Game.Start.StartGameErrorCode& ConnectionLost; // 0x0
    Game.Start.StartGameErrorCode& LoginUnavailable; // 0x0
    Game.Start.StartGameErrorCode& VersionNotFound; // 0x0
    Game.Start.StartGameErrorCode& BuildNumberMismatch; // 0x0
    Game.Start.StartGameErrorCode& ReferencesHashFailed; // 0x0
    Game.Start.StartGameErrorCode& ReferencesDecodeFailed; // 0x0
    Game.Start.StartGameErrorCode& LoginFailed; // 0x0
    Game.Start.StartGameErrorCode& GameTokenFailed; // 0x0
    Game.Start.StartGameErrorCode& EosAuthorizationFailed; // 0x0
    Game.Start.StartGameErrorCode& EosPlatformInitializationFailed; // 0x0
    Game.Start.StartGameErrorCode& SteamInitializationFailed; // 0x0
    Game.Start.StartGameErrorCode& SteamAuthTicketInvalid; // 0x0
    Game.Start.StartGameErrorCode& SteamAuthTicketFailed; // 0x0
    Game.Start.StartGameErrorCode& SteamAuthTicketTimeout; // 0x0
    Game.Start.StartGameErrorCode& AntiCheatInitializationFailed; // 0x0
    Game.Start.StartGameErrorCode& AntiCheatModuleNotLoaded; // 0x0
    Game.Start.StartGameErrorCode& SecurityViolation; // 0x0
    Game.Start.StartGameErrorCode& AntiCheatViolation; // 0x0
    Game.Start.StartGameErrorCode& InputDeviceNotResolved; // 0x0
    Game.Start.StartGameErrorCode& Unknown; // 0x0
    Game.Start.StartGameErrorCode& UnknownMultiple; // 0x0
    Game.Start.StartGameErrorCode& Composite; // 0x0
    Game.Start.StartGameErrorCode& UnhandledException; // 0x0
}

// TypeDefIndex: 36033 Token: 0x200002c
class Game.Start.StartGameErrorCodeUtils : object {
    // RVA: 0x908e00 VA: 0x180908e00 Token: 0x600020d Flags: 0x96
    Game.Start.StartGameErrorCategory& GetCategory(Game.Start.StartGameErrorCode& code);
    // RVA: 0x908e20 VA: 0x180908e20 Token: 0x600020e Flags: 0x96
    string ToDisplayText(Game.Start.StartGameErrorCode& code);
}

// TypeDefIndex: 36034 Token: 0x200002d
class Game.Start.GameTokenProvider.ITokenProvider {
    // RVA: 0x0 VA: 0x0 Token: 0x600020f Flags: 0x5c6
    Framework.Async.Awaiter.IAwaiter`1<...> Provide();
}

// TypeDefIndex: 36035 Token: 0x200002f
class .__StaticArrayInitTypeSize=87 : System.ValueType {
}

// TypeDefIndex: 36036 Token: 0x2000030
class .__StaticArrayInitTypeSize=106 : System.ValueType {
}

// TypeDefIndex: 36037 Token: 0x200002e
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=87& 4C44E1F390F25929CB5EFB05D38DD3881969F3CC0EA2E81189FFE66E5EE5129B; // 0x0
    __StaticArrayInitTypeSize=106& 4C83CB49770E10DFCABBA97F1713F070163FC4F96337234E17CFC015A3EAFD24; // 0x57
}
