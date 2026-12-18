// TypeDefIndex: 26916 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 26917 Token: 0x2000003
class .UIActions : System.ValueType {
    InputActions m_Wrapper; // 0x10
    // RVA: 0x9e0780 VA: 0x1809e0780 Token: 0x6000019 Flags: 0x1886
    void& .ctor(InputActions wrapper);
    // RVA: 0x37fd850 VA: 0x1837fd850 Token: 0x600001a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Navigate();
    // RVA: 0x37fd930 VA: 0x1837fd930 Token: 0x600001b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Submit();
    // RVA: 0x37fd910 VA: 0x1837fd910 Token: 0x600001c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_SubmitHold();
    // RVA: 0x37fd7b0 VA: 0x1837fd7b0 Token: 0x600001d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Cancel();
    // RVA: 0x37fd890 VA: 0x1837fd890 Token: 0x600001e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Point();
    // RVA: 0x37fd7f0 VA: 0x1837fd7f0 Token: 0x600001f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Click();
    // RVA: 0x37fd7d0 VA: 0x1837fd7d0 Token: 0x6000020 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ClickRelease();
    // RVA: 0x37fd8d0 VA: 0x1837fd8d0 Token: 0x6000021 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ScrollWheel();
    // RVA: 0x37fd830 VA: 0x1837fd830 Token: 0x6000022 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MiddleClick();
    // RVA: 0x37fd8b0 VA: 0x1837fd8b0 Token: 0x6000023 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RightClick();
    // RVA: 0x37fd990 VA: 0x1837fd990 Token: 0x6000024 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TrackedDevicePosition();
    // RVA: 0x37fd970 VA: 0x1837fd970 Token: 0x6000025 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TrackedDeviceOrientation();
    // RVA: 0x37fd790 VA: 0x1837fd790 Token: 0x6000026 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_AnyKey();
    // RVA: 0x37fd870 VA: 0x1837fd870 Token: 0x6000027 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_NextTab();
    // RVA: 0x37fd8f0 VA: 0x1837fd8f0 Token: 0x6000028 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ShiftModifier();
    // RVA: 0x37fd770 VA: 0x1837fd770 Token: 0x6000029 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_AnyAction();
    // RVA: 0x37fd950 VA: 0x1837fd950 Token: 0x600002a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Tap();
    // RVA: 0x37fd810 VA: 0x1837fd810 Token: 0x600002b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ClientBuildInspector();
    // RVA: 0x37fac10 VA: 0x1837fac10 Token: 0x600002c Flags: 0x86
    UnityEngine.InputSystem.InputActionMap Get();
    // RVA: 0x37fabe0 VA: 0x1837fabe0 Token: 0x600002d Flags: 0x86
    void& Enable();
    // RVA: 0x37fabb0 VA: 0x1837fabb0 Token: 0x600002e Flags: 0x86
    void& Disable();
    // RVA: 0x37fd9b0 VA: 0x1837fd9b0 Token: 0x600002f Flags: 0x886
    bool& get_enabled();
    // RVA: 0x270fcb0 VA: 0x18270fcb0 Token: 0x6000030 Flags: 0x896
    UnityEngine.InputSystem.InputActionMap op_Implicit(UIActions& set);
    // RVA: 0x37f81d0 VA: 0x1837f81d0 Token: 0x6000031 Flags: 0x86
    void& AddCallbacks(IUIActions instance);
    // RVA: 0x37fae50 VA: 0x1837fae50 Token: 0x6000032 Flags: 0x81
    void& UnregisterCallbacks(IUIActions instance);
    // RVA: 0x37fac30 VA: 0x1837fac30 Token: 0x6000033 Flags: 0x86
    void& RemoveCallbacks(IUIActions instance);
    // RVA: 0x37faca0 VA: 0x1837faca0 Token: 0x6000034 Flags: 0x86
    void& SetCallbacks(IUIActions instance);
}

// TypeDefIndex: 26918 Token: 0x2000004
class .BattleActions : System.ValueType {
    InputActions m_Wrapper; // 0x10
    // RVA: 0x9e0780 VA: 0x1809e0780 Token: 0x6000035 Flags: 0x1886
    void& .ctor(InputActions wrapper);
    // RVA: 0x37e6320 VA: 0x1837e6320 Token: 0x6000036 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Back();
    // RVA: 0x37e6340 VA: 0x1837e6340 Token: 0x6000037 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_BecomeRobber();
    // RVA: 0x37e6360 VA: 0x1837e6360 Token: 0x6000038 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CarSkinZoomInOut();
    // RVA: 0x37e6400 VA: 0x1837e6400 Token: 0x6000039 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Clan();
    // RVA: 0x37e66a0 VA: 0x1837e66a0 Token: 0x600003a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RevokeAllBets();
    // RVA: 0x37e63e0 VA: 0x1837e63e0 Token: 0x600003b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ClanShowdown();
    // RVA: 0x37e6380 VA: 0x1837e6380 Token: 0x600003c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Chat();
    // RVA: 0x37e6a00 VA: 0x1837e6a00 Token: 0x600003d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_VoiceChat();
    // RVA: 0x37e63a0 VA: 0x1837e63a0 Token: 0x600003e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CheatUiVisual();
    // RVA: 0x37e63c0 VA: 0x1837e63c0 Token: 0x600003f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ClanEdit();
    // RVA: 0x37e6420 VA: 0x1837e6420 Token: 0x6000040 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CloseLaptop();
    // RVA: 0x37e6440 VA: 0x1837e6440 Token: 0x6000041 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ClosePartyManager();
    // RVA: 0x37e6460 VA: 0x1837e6460 Token: 0x6000042 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Codex();
    // RVA: 0x37e65e0 VA: 0x1837e65e0 Token: 0x6000043 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_OpenBuff();
    // RVA: 0x37e6580 VA: 0x1837e6580 Token: 0x6000044 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Mail();
    // RVA: 0x37e69e0 VA: 0x1837e69e0 Token: 0x6000045 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_VendorTree();
    // RVA: 0x37e64c0 VA: 0x1837e64c0 Token: 0x6000046 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_FastMoveInventory();
    // RVA: 0x37e64a0 VA: 0x1837e64a0 Token: 0x6000047 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Emotion();
    // RVA: 0x37e64e0 VA: 0x1837e64e0 Token: 0x6000048 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ForceKnockoutEnd();
    // RVA: 0x37e6500 VA: 0x1837e6500 Token: 0x6000049 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HintNext();
    // RVA: 0x37e6520 VA: 0x1837e6520 Token: 0x600004a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HintPrev();
    // RVA: 0x37e6540 VA: 0x1837e6540 Token: 0x600004b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Inventory();
    // RVA: 0x37e6560 VA: 0x1837e6560 Token: 0x600004c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Look();
    // RVA: 0x37e65a0 VA: 0x1837e65a0 Token: 0x600004d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Map();
    // RVA: 0x37e6600 VA: 0x1837e6600 Token: 0x600004e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PartyManager();
    // RVA: 0x37e6620 VA: 0x1837e6620 Token: 0x600004f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PointerPosition();
    // RVA: 0x37e6640 VA: 0x1837e6640 Token: 0x6000050 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PopupConfirm();
    // RVA: 0x37e6660 VA: 0x1837e6660 Token: 0x6000051 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PopupDecline();
    // RVA: 0x37e6680 VA: 0x1837e6680 Token: 0x6000052 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ResetSettings();
    // RVA: 0x37e66c0 VA: 0x1837e66c0 Token: 0x6000053 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Scroll();
    // RVA: 0x37e6700 VA: 0x1837e6700 Token: 0x6000054 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_SideMenu();
    // RVA: 0x37e6720 VA: 0x1837e6720 Token: 0x6000055 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot1();
    // RVA: 0x37e6740 VA: 0x1837e6740 Token: 0x6000056 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot2();
    // RVA: 0x37e6760 VA: 0x1837e6760 Token: 0x6000057 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot3();
    // RVA: 0x37e6780 VA: 0x1837e6780 Token: 0x6000058 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot4();
    // RVA: 0x37e67a0 VA: 0x1837e67a0 Token: 0x6000059 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot5();
    // RVA: 0x37e67c0 VA: 0x1837e67c0 Token: 0x600005a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot6();
    // RVA: 0x37e67e0 VA: 0x1837e67e0 Token: 0x600005b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot7();
    // RVA: 0x37e6800 VA: 0x1837e6800 Token: 0x600005c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Slot8();
    // RVA: 0x37e6820 VA: 0x1837e6820 Token: 0x600005d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_SplitOnDrop();
    // RVA: 0x37e66e0 VA: 0x1837e66e0 Token: 0x600005e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ShowCursor();
    // RVA: 0x37e6840 VA: 0x1837e6840 Token: 0x600005f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Submit();
    // RVA: 0x37e65c0 VA: 0x1837e65c0 Token: 0x6000060 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_OfferBribe();
    // RVA: 0x37e6480 VA: 0x1837e6480 Token: 0x6000061 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_DeleteHold();
    // RVA: 0x37e6980 VA: 0x1837e6980 Token: 0x6000062 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TransferHold();
    // RVA: 0x37e6860 VA: 0x1837e6860 Token: 0x6000063 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_SurrenderArresting();
    // RVA: 0x37e6880 VA: 0x1837e6880 Token: 0x6000064 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_SurrenderOrder();
    // RVA: 0x37e68a0 VA: 0x1837e68a0 Token: 0x6000065 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TalkDown();
    // RVA: 0x37e68c0 VA: 0x1837e68c0 Token: 0x6000066 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TalkSkip();
    // RVA: 0x37e68e0 VA: 0x1837e68e0 Token: 0x6000067 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TalkUp();
    // RVA: 0x37e6900 VA: 0x1837e6900 Token: 0x6000068 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TouchFirstPosition();
    // RVA: 0x37e6920 VA: 0x1837e6920 Token: 0x6000069 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TouchSecondContactPress();
    // RVA: 0x37e6940 VA: 0x1837e6940 Token: 0x600006a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TouchSecondContactRelease();
    // RVA: 0x37e6960 VA: 0x1837e6960 Token: 0x600006b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TouchSecondPosition();
    // RVA: 0x37e69a0 VA: 0x1837e69a0 Token: 0x600006c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_UseHold();
    // RVA: 0x37e69c0 VA: 0x1837e69c0 Token: 0x600006d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Use();
    // RVA: 0x37e6a20 VA: 0x1837e6a20 Token: 0x600006e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ZoomIn();
    // RVA: 0x37e6a40 VA: 0x1837e6a40 Token: 0x600006f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ZoomOut();
    // RVA: 0x37e0fc0 VA: 0x1837e0fc0 Token: 0x6000070 Flags: 0x86
    UnityEngine.InputSystem.InputActionMap Get();
    // RVA: 0x37e0f90 VA: 0x1837e0f90 Token: 0x6000071 Flags: 0x86
    void& Enable();
    // RVA: 0x37e0f60 VA: 0x1837e0f60 Token: 0x6000072 Flags: 0x86
    void& Disable();
    // RVA: 0x37e6a60 VA: 0x1837e6a60 Token: 0x6000073 Flags: 0x886
    bool& get_enabled();
    // RVA: 0x37e6a90 VA: 0x1837e6a90 Token: 0x6000074 Flags: 0x896
    UnityEngine.InputSystem.InputActionMap op_Implicit(BattleActions& set);
    // RVA: 0x37dbeb0 VA: 0x1837dbeb0 Token: 0x6000075 Flags: 0x86
    void& AddCallbacks(IBattleActions instance);
    // RVA: 0x37e1210 VA: 0x1837e1210 Token: 0x6000076 Flags: 0x81
    void& UnregisterCallbacks(IBattleActions instance);
    // RVA: 0x37e0fe0 VA: 0x1837e0fe0 Token: 0x6000077 Flags: 0x86
    void& RemoveCallbacks(IBattleActions instance);
    // RVA: 0x37e1060 VA: 0x1837e1060 Token: 0x6000078 Flags: 0x86
    void& SetCallbacks(IBattleActions instance);
}

// TypeDefIndex: 26919 Token: 0x2000005
class .ObserverActions : System.ValueType {
    InputActions m_Wrapper; // 0x10
    // RVA: 0x9e0780 VA: 0x1809e0780 Token: 0x6000079 Flags: 0x1886
    void& .ctor(InputActions wrapper);
    // RVA: 0x37f80e0 VA: 0x1837f80e0 Token: 0x600007a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Move();
    // RVA: 0x37f7fa0 VA: 0x1837f7fa0 Token: 0x600007b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Look();
    // RVA: 0x37f8040 VA: 0x1837f8040 Token: 0x600007c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveDown();
    // RVA: 0x37f80a0 VA: 0x1837f80a0 Token: 0x600007d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveUp();
    // RVA: 0x37f80c0 VA: 0x1837f80c0 Token: 0x600007e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveXZToggle();
    // RVA: 0x37f8020 VA: 0x1837f8020 Token: 0x600007f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveAcceleration();
    // RVA: 0x37f7fc0 VA: 0x1837f7fc0 Token: 0x6000080 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MouseVisibleToggle();
    // RVA: 0x37f8080 VA: 0x1837f8080 Token: 0x6000081 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveSpeedUp();
    // RVA: 0x37f8060 VA: 0x1837f8060 Token: 0x6000082 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveSpeedDown();
    // RVA: 0x37f8000 VA: 0x1837f8000 Token: 0x6000083 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveAccelerationUp();
    // RVA: 0x37f7fe0 VA: 0x1837f7fe0 Token: 0x6000084 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MoveAccelerationDown();
    // RVA: 0x37f8160 VA: 0x1837f8160 Token: 0x6000085 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RotateSpeedUp();
    // RVA: 0x37f8140 VA: 0x1837f8140 Token: 0x6000086 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RotateSpeedDown();
    // RVA: 0x37f8120 VA: 0x1837f8120 Token: 0x6000087 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RotateAccelerationUp();
    // RVA: 0x37f8100 VA: 0x1837f8100 Token: 0x6000088 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RotateAccelerationDown();
    // RVA: 0x37f7f80 VA: 0x1837f7f80 Token: 0x6000089 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_FovUp();
    // RVA: 0x37f7f60 VA: 0x1837f7f60 Token: 0x600008a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_FovDown();
    // RVA: 0x37f7f40 VA: 0x1837f7f40 Token: 0x600008b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_FovAccelerationUp();
    // RVA: 0x37f7f20 VA: 0x1837f7f20 Token: 0x600008c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_FovAccelerationDown();
    // RVA: 0x37f5140 VA: 0x1837f5140 Token: 0x600008d Flags: 0x86
    UnityEngine.InputSystem.InputActionMap Get();
    // RVA: 0x37f5110 VA: 0x1837f5110 Token: 0x600008e Flags: 0x86
    void& Enable();
    // RVA: 0x37f50e0 VA: 0x1837f50e0 Token: 0x600008f Flags: 0x86
    void& Disable();
    // RVA: 0x37f8180 VA: 0x1837f8180 Token: 0x6000090 Flags: 0x886
    bool& get_enabled();
    // RVA: 0x37f81b0 VA: 0x1837f81b0 Token: 0x6000091 Flags: 0x896
    UnityEngine.InputSystem.InputActionMap op_Implicit(ObserverActions& set);
    // RVA: 0x37f2480 VA: 0x1837f2480 Token: 0x6000092 Flags: 0x86
    void& AddCallbacks(IObserverActions instance);
    // RVA: 0x37f5390 VA: 0x1837f5390 Token: 0x6000093 Flags: 0x81
    void& UnregisterCallbacks(IObserverActions instance);
    // RVA: 0x37f5160 VA: 0x1837f5160 Token: 0x6000094 Flags: 0x86
    void& RemoveCallbacks(IObserverActions instance);
    // RVA: 0x37f51e0 VA: 0x1837f51e0 Token: 0x6000095 Flags: 0x86
    void& SetCallbacks(IObserverActions instance);
}

// TypeDefIndex: 26920 Token: 0x2000006
class .CharacterControlActions : System.ValueType {
    InputActions m_Wrapper; // 0x10
    // RVA: 0x9e0780 VA: 0x1809e0780 Token: 0x6000096 Flags: 0x1886
    void& .ctor(InputActions wrapper);
    // RVA: 0x37eecd0 VA: 0x1837eecd0 Token: 0x6000097 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ActiveBollard();
    // RVA: 0x37eecf0 VA: 0x1837eecf0 Token: 0x6000098 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Aim();
    // RVA: 0x37eed10 VA: 0x1837eed10 Token: 0x6000099 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CarBurnout();
    // RVA: 0x37eed30 VA: 0x1837eed30 Token: 0x600009a Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CarHandBrake();
    // RVA: 0x37eed50 VA: 0x1837eed50 Token: 0x600009b Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CarHorn();
    // RVA: 0x37eed70 VA: 0x1837eed70 Token: 0x600009c Flags: 0x886
    UnityEngine.InputSystem.InputAction get_CarMove();
    // RVA: 0x37eed90 VA: 0x1837eed90 Token: 0x600009d Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Crouch();
    // RVA: 0x37eedb0 VA: 0x1837eedb0 Token: 0x600009e Flags: 0x886
    UnityEngine.InputSystem.InputAction get_DropCargo();
    // RVA: 0x37eedf0 VA: 0x1837eedf0 Token: 0x600009f Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterPitchRollCod();
    // RVA: 0x37eee70 VA: 0x1837eee70 Token: 0x60000a0 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterThrustCoD();
    // RVA: 0x37eee10 VA: 0x1837eee10 Token: 0x60000a1 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterPitchRollGTA();
    // RVA: 0x37eee30 VA: 0x1837eee30 Token: 0x60000a2 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterRMBCoD();
    // RVA: 0x37eee90 VA: 0x1837eee90 Token: 0x60000a3 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterThrustGTA();
    // RVA: 0x37eeeb0 VA: 0x1837eeeb0 Token: 0x60000a4 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterYawGTA();
    // RVA: 0x37eee50 VA: 0x1837eee50 Token: 0x60000a5 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterRMBGTA();
    // RVA: 0x37eedd0 VA: 0x1837eedd0 Token: 0x60000a6 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_HelicopterDeltaMouse();
    // RVA: 0x37eeed0 VA: 0x1837eeed0 Token: 0x60000a7 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Jump();
    // RVA: 0x37eef10 VA: 0x1837eef10 Token: 0x60000a8 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Move();
    // RVA: 0x37eeef0 VA: 0x1837eeef0 Token: 0x60000a9 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_MeleeAttack();
    // RVA: 0x37eef50 VA: 0x1837eef50 Token: 0x60000aa Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PingMark();
    // RVA: 0x37eef70 VA: 0x1837eef70 Token: 0x60000ab Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PocketQuickSlot0();
    // RVA: 0x37eef90 VA: 0x1837eef90 Token: 0x60000ac Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PocketQuickSlot1();
    // RVA: 0x37eefb0 VA: 0x1837eefb0 Token: 0x60000ad Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PocketQuickSlot2();
    // RVA: 0x37eefd0 VA: 0x1837eefd0 Token: 0x60000ae Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PocketQuickSlot3();
    // RVA: 0x37ef010 VA: 0x1837ef010 Token: 0x60000af Flags: 0x886
    UnityEngine.InputSystem.InputAction get_RadioNextStation();
    // RVA: 0x37ef050 VA: 0x1837ef050 Token: 0x60000b0 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Siren();
    // RVA: 0x37ef070 VA: 0x1837ef070 Token: 0x60000b1 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Sprint();
    // RVA: 0x37ef030 VA: 0x1837ef030 Token: 0x60000b2 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Shot();
    // RVA: 0x37ef090 VA: 0x1837ef090 Token: 0x60000b3 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_Surrender();
    // RVA: 0x37ef0b0 VA: 0x1837ef0b0 Token: 0x60000b4 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_SwitchAimShoulder();
    // RVA: 0x37ef0f0 VA: 0x1837ef0f0 Token: 0x60000b5 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_TurnAimMode();
    // RVA: 0x37ef150 VA: 0x1837ef150 Token: 0x60000b6 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_WeaponReload();
    // RVA: 0x37ef110 VA: 0x1837ef110 Token: 0x60000b7 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_WeaponQuickSlot0();
    // RVA: 0x37ef130 VA: 0x1837ef130 Token: 0x60000b8 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_WeaponQuickSlot1();
    // RVA: 0x37ef0d0 VA: 0x1837ef0d0 Token: 0x60000b9 Flags: 0x886
    UnityEngine.InputSystem.InputAction get_ToggleSelectedItem();
    // RVA: 0x37eef30 VA: 0x1837eef30 Token: 0x60000ba Flags: 0x886
    UnityEngine.InputSystem.InputAction get_NextItem();
    // RVA: 0x37eeff0 VA: 0x1837eeff0 Token: 0x60000bb Flags: 0x886
    UnityEngine.InputSystem.InputAction get_PrevItem();
    // RVA: 0x37eab70 VA: 0x1837eab70 Token: 0x60000bc Flags: 0x86
    UnityEngine.InputSystem.InputActionMap Get();
    // RVA: 0x37eab40 VA: 0x1837eab40 Token: 0x60000bd Flags: 0x86
    void& Enable();
    // RVA: 0x37eab10 VA: 0x1837eab10 Token: 0x60000be Flags: 0x86
    void& Disable();
    // RVA: 0x37ef170 VA: 0x1837ef170 Token: 0x60000bf Flags: 0x886
    bool& get_enabled();
    // RVA: 0x37ef1a0 VA: 0x1837ef1a0 Token: 0x60000c0 Flags: 0x896
    UnityEngine.InputSystem.InputActionMap op_Implicit(CharacterControlActions& set);
    // RVA: 0x37e6c70 VA: 0x1837e6c70 Token: 0x60000c1 Flags: 0x86
    void& AddCallbacks(ICharacterControlActions instance);
    // RVA: 0x37eadc0 VA: 0x1837eadc0 Token: 0x60000c2 Flags: 0x81
    void& UnregisterCallbacks(ICharacterControlActions instance);
    // RVA: 0x37eab90 VA: 0x1837eab90 Token: 0x60000c3 Flags: 0x86
    void& RemoveCallbacks(ICharacterControlActions instance);
    // RVA: 0x37eac10 VA: 0x1837eac10 Token: 0x60000c4 Flags: 0x86
    void& SetCallbacks(ICharacterControlActions instance);
}

// TypeDefIndex: 26921 Token: 0x2000007
class .IUIActions {
    // RVA: 0x0 VA: 0x0 Token: 0x60000c5 Flags: 0x5c6
    void& OnNavigate(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000c6 Flags: 0x5c6
    void& OnSubmit(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000c7 Flags: 0x5c6
    void& OnSubmitHold(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000c8 Flags: 0x5c6
    void& OnCancel(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000c9 Flags: 0x5c6
    void& OnPoint(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ca Flags: 0x5c6
    void& OnClick(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cb Flags: 0x5c6
    void& OnClickRelease(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cc Flags: 0x5c6
    void& OnScrollWheel(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cd Flags: 0x5c6
    void& OnMiddleClick(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ce Flags: 0x5c6
    void& OnRightClick(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000cf Flags: 0x5c6
    void& OnTrackedDevicePosition(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d0 Flags: 0x5c6
    void& OnTrackedDeviceOrientation(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d1 Flags: 0x5c6
    void& OnAnyKey(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d2 Flags: 0x5c6
    void& OnNextTab(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d3 Flags: 0x5c6
    void& OnShiftModifier(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d4 Flags: 0x5c6
    void& OnAnyAction(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d5 Flags: 0x5c6
    void& OnTap(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d6 Flags: 0x5c6
    void& OnClientBuildInspector(CallbackContext& context);
}

// TypeDefIndex: 26922 Token: 0x2000008
class .IBattleActions {
    // RVA: 0x0 VA: 0x0 Token: 0x60000d7 Flags: 0x5c6
    void& OnBack(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d8 Flags: 0x5c6
    void& OnBecomeRobber(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000d9 Flags: 0x5c6
    void& OnCarSkinZoomInOut(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000da Flags: 0x5c6
    void& OnClan(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000db Flags: 0x5c6
    void& OnRevokeAllBets(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000dc Flags: 0x5c6
    void& OnClanShowdown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000dd Flags: 0x5c6
    void& OnChat(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000de Flags: 0x5c6
    void& OnVoiceChat(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000df Flags: 0x5c6
    void& OnCheatUiVisual(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e0 Flags: 0x5c6
    void& OnClanEdit(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e1 Flags: 0x5c6
    void& OnCloseLaptop(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e2 Flags: 0x5c6
    void& OnClosePartyManager(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e3 Flags: 0x5c6
    void& OnCodex(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e4 Flags: 0x5c6
    void& OnOpenBuff(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e5 Flags: 0x5c6
    void& OnMail(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e6 Flags: 0x5c6
    void& OnVendorTree(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e7 Flags: 0x5c6
    void& OnFastMoveInventory(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e8 Flags: 0x5c6
    void& OnEmotion(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000e9 Flags: 0x5c6
    void& OnForceKnockoutEnd(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ea Flags: 0x5c6
    void& OnHintNext(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000eb Flags: 0x5c6
    void& OnHintPrev(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ec Flags: 0x5c6
    void& OnInventory(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ed Flags: 0x5c6
    void& OnLook(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ee Flags: 0x5c6
    void& OnMap(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ef Flags: 0x5c6
    void& OnPartyManager(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f0 Flags: 0x5c6
    void& OnPointerPosition(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f1 Flags: 0x5c6
    void& OnPopupConfirm(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f2 Flags: 0x5c6
    void& OnPopupDecline(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f3 Flags: 0x5c6
    void& OnResetSettings(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f4 Flags: 0x5c6
    void& OnScroll(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f5 Flags: 0x5c6
    void& OnSideMenu(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f6 Flags: 0x5c6
    void& OnSlot1(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f7 Flags: 0x5c6
    void& OnSlot2(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f8 Flags: 0x5c6
    void& OnSlot3(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000f9 Flags: 0x5c6
    void& OnSlot4(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000fa Flags: 0x5c6
    void& OnSlot5(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000fb Flags: 0x5c6
    void& OnSlot6(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000fc Flags: 0x5c6
    void& OnSlot7(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000fd Flags: 0x5c6
    void& OnSlot8(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000fe Flags: 0x5c6
    void& OnSplitOnDrop(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x60000ff Flags: 0x5c6
    void& OnShowCursor(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000100 Flags: 0x5c6
    void& OnSubmit(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000101 Flags: 0x5c6
    void& OnOfferBribe(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000102 Flags: 0x5c6
    void& OnDeleteHold(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000103 Flags: 0x5c6
    void& OnTransferHold(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000104 Flags: 0x5c6
    void& OnSurrenderArresting(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000105 Flags: 0x5c6
    void& OnSurrenderOrder(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000106 Flags: 0x5c6
    void& OnTalkDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000107 Flags: 0x5c6
    void& OnTalkSkip(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000108 Flags: 0x5c6
    void& OnTalkUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000109 Flags: 0x5c6
    void& OnTouchFirstPosition(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600010a Flags: 0x5c6
    void& OnTouchSecondContactPress(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600010b Flags: 0x5c6
    void& OnTouchSecondContactRelease(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600010c Flags: 0x5c6
    void& OnTouchSecondPosition(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600010d Flags: 0x5c6
    void& OnUseHold(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600010e Flags: 0x5c6
    void& OnUse(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600010f Flags: 0x5c6
    void& OnZoomIn(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000110 Flags: 0x5c6
    void& OnZoomOut(CallbackContext& context);
}

// TypeDefIndex: 26923 Token: 0x2000009
class .IObserverActions {
    // RVA: 0x0 VA: 0x0 Token: 0x6000111 Flags: 0x5c6
    void& OnMove(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000112 Flags: 0x5c6
    void& OnLook(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000113 Flags: 0x5c6
    void& OnMoveDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000114 Flags: 0x5c6
    void& OnMoveUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000115 Flags: 0x5c6
    void& OnMoveXZToggle(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000116 Flags: 0x5c6
    void& OnMoveAcceleration(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000117 Flags: 0x5c6
    void& OnMouseVisibleToggle(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000118 Flags: 0x5c6
    void& OnMoveSpeedUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000119 Flags: 0x5c6
    void& OnMoveSpeedDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600011a Flags: 0x5c6
    void& OnMoveAccelerationUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600011b Flags: 0x5c6
    void& OnMoveAccelerationDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600011c Flags: 0x5c6
    void& OnRotateSpeedUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600011d Flags: 0x5c6
    void& OnRotateSpeedDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600011e Flags: 0x5c6
    void& OnRotateAccelerationUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600011f Flags: 0x5c6
    void& OnRotateAccelerationDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000120 Flags: 0x5c6
    void& OnFovUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000121 Flags: 0x5c6
    void& OnFovDown(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000122 Flags: 0x5c6
    void& OnFovAccelerationUp(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000123 Flags: 0x5c6
    void& OnFovAccelerationDown(CallbackContext& context);
}

// TypeDefIndex: 26924 Token: 0x200000a
class .ICharacterControlActions {
    // RVA: 0x0 VA: 0x0 Token: 0x6000124 Flags: 0x5c6
    void& OnActiveBollard(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000125 Flags: 0x5c6
    void& OnAim(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000126 Flags: 0x5c6
    void& OnCarBurnout(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000127 Flags: 0x5c6
    void& OnCarHandBrake(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000128 Flags: 0x5c6
    void& OnCarHorn(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000129 Flags: 0x5c6
    void& OnCarMove(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600012a Flags: 0x5c6
    void& OnCrouch(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600012b Flags: 0x5c6
    void& OnDropCargo(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600012c Flags: 0x5c6
    void& OnHelicopterPitchRollCod(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600012d Flags: 0x5c6
    void& OnHelicopterThrustCoD(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600012e Flags: 0x5c6
    void& OnHelicopterPitchRollGTA(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600012f Flags: 0x5c6
    void& OnHelicopterRMBCoD(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000130 Flags: 0x5c6
    void& OnHelicopterThrustGTA(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000131 Flags: 0x5c6
    void& OnHelicopterYawGTA(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000132 Flags: 0x5c6
    void& OnHelicopterRMBGTA(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000133 Flags: 0x5c6
    void& OnHelicopterDeltaMouse(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000134 Flags: 0x5c6
    void& OnJump(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000135 Flags: 0x5c6
    void& OnMove(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000136 Flags: 0x5c6
    void& OnMeleeAttack(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000137 Flags: 0x5c6
    void& OnPingMark(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000138 Flags: 0x5c6
    void& OnPocketQuickSlot0(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000139 Flags: 0x5c6
    void& OnPocketQuickSlot1(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600013a Flags: 0x5c6
    void& OnPocketQuickSlot2(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600013b Flags: 0x5c6
    void& OnPocketQuickSlot3(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600013c Flags: 0x5c6
    void& OnRadioNextStation(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600013d Flags: 0x5c6
    void& OnSiren(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600013e Flags: 0x5c6
    void& OnSprint(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x600013f Flags: 0x5c6
    void& OnShot(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000140 Flags: 0x5c6
    void& OnSurrender(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000141 Flags: 0x5c6
    void& OnSwitchAimShoulder(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000142 Flags: 0x5c6
    void& OnTurnAimMode(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000143 Flags: 0x5c6
    void& OnWeaponReload(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000144 Flags: 0x5c6
    void& OnWeaponQuickSlot0(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000145 Flags: 0x5c6
    void& OnWeaponQuickSlot1(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000146 Flags: 0x5c6
    void& OnToggleSelectedItem(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000147 Flags: 0x5c6
    void& OnNextItem(CallbackContext& context);
    // RVA: 0x0 VA: 0x0 Token: 0x6000148 Flags: 0x5c6
    void& OnPrevItem(CallbackContext& context);
}

// TypeDefIndex: 26925 Token: 0x2000002
class .InputActions : object {
    UnityEngine.InputSystem.InputActionAsset <asset>k__BackingField; // 0x10
    UnityEngine.InputSystem.InputActionMap m_UI; // 0x18
    System.Collections.Generic.List`1<...> m_UIActionsCallbackInterfaces; // 0x20
    UnityEngine.InputSystem.InputAction m_UI_Navigate; // 0x28
    UnityEngine.InputSystem.InputAction m_UI_Submit; // 0x30
    UnityEngine.InputSystem.InputAction m_UI_SubmitHold; // 0x38
    UnityEngine.InputSystem.InputAction m_UI_Cancel; // 0x40
    UnityEngine.InputSystem.InputAction m_UI_Point; // 0x48
    UnityEngine.InputSystem.InputAction m_UI_Click; // 0x50
    UnityEngine.InputSystem.InputAction m_UI_ClickRelease; // 0x58
    UnityEngine.InputSystem.InputAction m_UI_ScrollWheel; // 0x60
    UnityEngine.InputSystem.InputAction m_UI_MiddleClick; // 0x68
    UnityEngine.InputSystem.InputAction m_UI_RightClick; // 0x70
    UnityEngine.InputSystem.InputAction m_UI_TrackedDevicePosition; // 0x78
    UnityEngine.InputSystem.InputAction m_UI_TrackedDeviceOrientation; // 0x80
    UnityEngine.InputSystem.InputAction m_UI_AnyKey; // 0x88
    UnityEngine.InputSystem.InputAction m_UI_NextTab; // 0x90
    UnityEngine.InputSystem.InputAction m_UI_ShiftModifier; // 0x98
    UnityEngine.InputSystem.InputAction m_UI_AnyAction; // 0xa0
    UnityEngine.InputSystem.InputAction m_UI_Tap; // 0xa8
    UnityEngine.InputSystem.InputAction m_UI_ClientBuildInspector; // 0xb0
    UnityEngine.InputSystem.InputActionMap m_Battle; // 0xb8
    System.Collections.Generic.List`1<...> m_BattleActionsCallbackInterfaces; // 0xc0
    UnityEngine.InputSystem.InputAction m_Battle_Back; // 0xc8
    UnityEngine.InputSystem.InputAction m_Battle_BecomeRobber; // 0xd0
    UnityEngine.InputSystem.InputAction m_Battle_CarSkinZoomInOut; // 0xd8
    UnityEngine.InputSystem.InputAction m_Battle_Clan; // 0xe0
    UnityEngine.InputSystem.InputAction m_Battle_RevokeAllBets; // 0xe8
    UnityEngine.InputSystem.InputAction m_Battle_ClanShowdown; // 0xf0
    UnityEngine.InputSystem.InputAction m_Battle_Chat; // 0xf8
    UnityEngine.InputSystem.InputAction m_Battle_VoiceChat; // 0x100
    UnityEngine.InputSystem.InputAction m_Battle_CheatUiVisual; // 0x108
    UnityEngine.InputSystem.InputAction m_Battle_ClanEdit; // 0x110
    UnityEngine.InputSystem.InputAction m_Battle_CloseLaptop; // 0x118
    UnityEngine.InputSystem.InputAction m_Battle_ClosePartyManager; // 0x120
    UnityEngine.InputSystem.InputAction m_Battle_Codex; // 0x128
    UnityEngine.InputSystem.InputAction m_Battle_OpenBuff; // 0x130
    UnityEngine.InputSystem.InputAction m_Battle_Mail; // 0x138
    UnityEngine.InputSystem.InputAction m_Battle_VendorTree; // 0x140
    UnityEngine.InputSystem.InputAction m_Battle_FastMoveInventory; // 0x148
    UnityEngine.InputSystem.InputAction m_Battle_Emotion; // 0x150
    UnityEngine.InputSystem.InputAction m_Battle_ForceKnockoutEnd; // 0x158
    UnityEngine.InputSystem.InputAction m_Battle_HintNext; // 0x160
    UnityEngine.InputSystem.InputAction m_Battle_HintPrev; // 0x168
    UnityEngine.InputSystem.InputAction m_Battle_Inventory; // 0x170
    UnityEngine.InputSystem.InputAction m_Battle_Look; // 0x178
    UnityEngine.InputSystem.InputAction m_Battle_Map; // 0x180
    UnityEngine.InputSystem.InputAction m_Battle_PartyManager; // 0x188
    UnityEngine.InputSystem.InputAction m_Battle_PointerPosition; // 0x190
    UnityEngine.InputSystem.InputAction m_Battle_PopupConfirm; // 0x198
    UnityEngine.InputSystem.InputAction m_Battle_PopupDecline; // 0x1a0
    UnityEngine.InputSystem.InputAction m_Battle_ResetSettings; // 0x1a8
    UnityEngine.InputSystem.InputAction m_Battle_Scroll; // 0x1b0
    UnityEngine.InputSystem.InputAction m_Battle_SideMenu; // 0x1b8
    UnityEngine.InputSystem.InputAction m_Battle_Slot1; // 0x1c0
    UnityEngine.InputSystem.InputAction m_Battle_Slot2; // 0x1c8
    UnityEngine.InputSystem.InputAction m_Battle_Slot3; // 0x1d0
    UnityEngine.InputSystem.InputAction m_Battle_Slot4; // 0x1d8
    UnityEngine.InputSystem.InputAction m_Battle_Slot5; // 0x1e0
    UnityEngine.InputSystem.InputAction m_Battle_Slot6; // 0x1e8
    UnityEngine.InputSystem.InputAction m_Battle_Slot7; // 0x1f0
    UnityEngine.InputSystem.InputAction m_Battle_Slot8; // 0x1f8
    UnityEngine.InputSystem.InputAction m_Battle_SplitOnDrop; // 0x200
    UnityEngine.InputSystem.InputAction m_Battle_ShowCursor; // 0x208
    UnityEngine.InputSystem.InputAction m_Battle_Submit; // 0x210
    UnityEngine.InputSystem.InputAction m_Battle_OfferBribe; // 0x218
    UnityEngine.InputSystem.InputAction m_Battle_DeleteHold; // 0x220
    UnityEngine.InputSystem.InputAction m_Battle_TransferHold; // 0x228
    UnityEngine.InputSystem.InputAction m_Battle_SurrenderArresting; // 0x230
    UnityEngine.InputSystem.InputAction m_Battle_SurrenderOrder; // 0x238
    UnityEngine.InputSystem.InputAction m_Battle_TalkDown; // 0x240
    UnityEngine.InputSystem.InputAction m_Battle_TalkSkip; // 0x248
    UnityEngine.InputSystem.InputAction m_Battle_TalkUp; // 0x250
    UnityEngine.InputSystem.InputAction m_Battle_TouchFirstPosition; // 0x258
    UnityEngine.InputSystem.InputAction m_Battle_TouchSecondContactPress; // 0x260
    UnityEngine.InputSystem.InputAction m_Battle_TouchSecondContactRelease; // 0x268
    UnityEngine.InputSystem.InputAction m_Battle_TouchSecondPosition; // 0x270
    UnityEngine.InputSystem.InputAction m_Battle_UseHold; // 0x278
    UnityEngine.InputSystem.InputAction m_Battle_Use; // 0x280
    UnityEngine.InputSystem.InputAction m_Battle_ZoomIn; // 0x288
    UnityEngine.InputSystem.InputAction m_Battle_ZoomOut; // 0x290
    UnityEngine.InputSystem.InputActionMap m_Observer; // 0x298
    System.Collections.Generic.List`1<...> m_ObserverActionsCallbackInterfaces; // 0x2a0
    UnityEngine.InputSystem.InputAction m_Observer_Move; // 0x2a8
    UnityEngine.InputSystem.InputAction m_Observer_Look; // 0x2b0
    UnityEngine.InputSystem.InputAction m_Observer_MoveDown; // 0x2b8
    UnityEngine.InputSystem.InputAction m_Observer_MoveUp; // 0x2c0
    UnityEngine.InputSystem.InputAction m_Observer_MoveXZToggle; // 0x2c8
    UnityEngine.InputSystem.InputAction m_Observer_MoveAcceleration; // 0x2d0
    UnityEngine.InputSystem.InputAction m_Observer_MouseVisibleToggle; // 0x2d8
    UnityEngine.InputSystem.InputAction m_Observer_MoveSpeedUp; // 0x2e0
    UnityEngine.InputSystem.InputAction m_Observer_MoveSpeedDown; // 0x2e8
    UnityEngine.InputSystem.InputAction m_Observer_MoveAccelerationUp; // 0x2f0
    UnityEngine.InputSystem.InputAction m_Observer_MoveAccelerationDown; // 0x2f8
    UnityEngine.InputSystem.InputAction m_Observer_RotateSpeedUp; // 0x300
    UnityEngine.InputSystem.InputAction m_Observer_RotateSpeedDown; // 0x308
    UnityEngine.InputSystem.InputAction m_Observer_RotateAccelerationUp; // 0x310
    UnityEngine.InputSystem.InputAction m_Observer_RotateAccelerationDown; // 0x318
    UnityEngine.InputSystem.InputAction m_Observer_FovUp; // 0x320
    UnityEngine.InputSystem.InputAction m_Observer_FovDown; // 0x328
    UnityEngine.InputSystem.InputAction m_Observer_FovAccelerationUp; // 0x330
    UnityEngine.InputSystem.InputAction m_Observer_FovAccelerationDown; // 0x338
    UnityEngine.InputSystem.InputActionMap m_CharacterControl; // 0x340
    System.Collections.Generic.List`1<...> m_CharacterControlActionsCallbackInterfaces; // 0x348
    UnityEngine.InputSystem.InputAction m_CharacterControl_ActiveBollard; // 0x350
    UnityEngine.InputSystem.InputAction m_CharacterControl_Aim; // 0x358
    UnityEngine.InputSystem.InputAction m_CharacterControl_CarBurnout; // 0x360
    UnityEngine.InputSystem.InputAction m_CharacterControl_CarHandBrake; // 0x368
    UnityEngine.InputSystem.InputAction m_CharacterControl_CarHorn; // 0x370
    UnityEngine.InputSystem.InputAction m_CharacterControl_CarMove; // 0x378
    UnityEngine.InputSystem.InputAction m_CharacterControl_Crouch; // 0x380
    UnityEngine.InputSystem.InputAction m_CharacterControl_DropCargo; // 0x388
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterPitchRollCod; // 0x390
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterThrustCoD; // 0x398
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterPitchRollGTA; // 0x3a0
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterRMBCoD; // 0x3a8
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterThrustGTA; // 0x3b0
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterYawGTA; // 0x3b8
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterRMBGTA; // 0x3c0
    UnityEngine.InputSystem.InputAction m_CharacterControl_HelicopterDeltaMouse; // 0x3c8
    UnityEngine.InputSystem.InputAction m_CharacterControl_Jump; // 0x3d0
    UnityEngine.InputSystem.InputAction m_CharacterControl_Move; // 0x3d8
    UnityEngine.InputSystem.InputAction m_CharacterControl_MeleeAttack; // 0x3e0
    UnityEngine.InputSystem.InputAction m_CharacterControl_PingMark; // 0x3e8
    UnityEngine.InputSystem.InputAction m_CharacterControl_PocketQuickSlot0; // 0x3f0
    UnityEngine.InputSystem.InputAction m_CharacterControl_PocketQuickSlot1; // 0x3f8
    UnityEngine.InputSystem.InputAction m_CharacterControl_PocketQuickSlot2; // 0x400
    UnityEngine.InputSystem.InputAction m_CharacterControl_PocketQuickSlot3; // 0x408
    UnityEngine.InputSystem.InputAction m_CharacterControl_RadioNextStation; // 0x410
    UnityEngine.InputSystem.InputAction m_CharacterControl_Siren; // 0x418
    UnityEngine.InputSystem.InputAction m_CharacterControl_Sprint; // 0x420
    UnityEngine.InputSystem.InputAction m_CharacterControl_Shot; // 0x428
    UnityEngine.InputSystem.InputAction m_CharacterControl_Surrender; // 0x430
    UnityEngine.InputSystem.InputAction m_CharacterControl_SwitchAimShoulder; // 0x438
    UnityEngine.InputSystem.InputAction m_CharacterControl_TurnAimMode; // 0x440
    UnityEngine.InputSystem.InputAction m_CharacterControl_WeaponReload; // 0x448
    UnityEngine.InputSystem.InputAction m_CharacterControl_WeaponQuickSlot0; // 0x450
    UnityEngine.InputSystem.InputAction m_CharacterControl_WeaponQuickSlot1; // 0x458
    UnityEngine.InputSystem.InputAction m_CharacterControl_ToggleSelectedItem; // 0x460
    UnityEngine.InputSystem.InputAction m_CharacterControl_NextItem; // 0x468
    UnityEngine.InputSystem.InputAction m_CharacterControl_PrevItem; // 0x470
    int& m_KeyboardMouseSchemeIndex; // 0x478
    int& m_TouchSchemeIndex; // 0x47c
    int& m_EditorTouchSchemeIndex; // 0x480
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000001 Flags: 0x886
    UnityEngine.InputSystem.InputActionAsset get_asset();
    // RVA: 0x37ef360 VA: 0x1837ef360 Token: 0x6000002 Flags: 0x1886
    void& .ctor();
    // RVA: 0x37ef280 VA: 0x1837ef280 Token: 0x6000003 Flags: 0xc4
    void& Finalize();
    // RVA: 0x37ef210 VA: 0x1837ef210 Token: 0x6000004 Flags: 0x1e6
    void& Dispose();
    // RVA: 0x37f1b10 VA: 0x1837f1b10 Token: 0x6000005 Flags: 0x9e6
    System.Nullable`1<...>& get_bindingMask();
    // RVA: 0x37f1c00 VA: 0x1837f1c00 Token: 0x6000006 Flags: 0x9e6
    void& set_bindingMask(System.Nullable`1<...>& value);
    // RVA: 0x37f1bc0 VA: 0x1837f1bc0 Token: 0x6000007 Flags: 0x9e6
    System.Nullable`1<...>& get_devices();
    // RVA: 0x37f1c60 VA: 0x1837f1c60 Token: 0x6000008 Flags: 0x9e6
    void& set_devices(System.Nullable`1<...>& value);
    // RVA: 0x37f1b80 VA: 0x1837f1b80 Token: 0x6000009 Flags: 0x9e6
    UnityEngine.InputSystem.Utilities.ReadOnlyArray`1<...>& get_controlSchemes();
    // RVA: 0x37ef1d0 VA: 0x1837ef1d0 Token: 0x600000a Flags: 0x1e6
    bool& Contains(UnityEngine.InputSystem.InputAction action);
    // RVA: 0x37ef340 VA: 0x1837ef340 Token: 0x600000b Flags: 0x1e6
    System.Collections.Generic.IEnumerator`1<...> GetEnumerator();
    // RVA: 0x37ef340 VA: 0x1837ef340 Token: 0x600000c Flags: 0x1e1
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator();
    // RVA: 0x37ef260 VA: 0x1837ef260 Token: 0x600000d Flags: 0x1e6
    void& Enable();
    // RVA: 0x37ef1f0 VA: 0x1837ef1f0 Token: 0x600000e Flags: 0x1e6
    void& Disable();
    // RVA: 0x37f1b60 VA: 0x1837f1b60 Token: 0x600000f Flags: 0x9e6
    System.Collections.Generic.IEnumerable`1<...> get_bindings();
    // RVA: 0x37ef2c0 VA: 0x1837ef2c0 Token: 0x6000010 Flags: 0x1e6
    UnityEngine.InputSystem.InputAction FindAction(string actionNameOrId, bool& throwIfNotFound);
    // RVA: 0x37ef2e0 VA: 0x1837ef2e0 Token: 0x6000011 Flags: 0x1e6
    int& FindBinding(UnityEngine.InputSystem.InputBinding& bindingMask, UnityEngine.InputSystem.InputAction action);
    // RVA: 0x37f1880 VA: 0x1837f1880 Token: 0x6000012 Flags: 0x886
    UIActions& get_UI();
    // RVA: 0x37f1880 VA: 0x1837f1880 Token: 0x6000013 Flags: 0x886
    BattleActions& get_Battle();
    // RVA: 0x37f1880 VA: 0x1837f1880 Token: 0x6000014 Flags: 0x886
    ObserverActions& get_Observer();
    // RVA: 0x37f1880 VA: 0x1837f1880 Token: 0x6000015 Flags: 0x886
    CharacterControlActions& get_CharacterControl();
    // RVA: 0x37f1970 VA: 0x1837f1970 Token: 0x6000016 Flags: 0x886
    UnityEngine.InputSystem.InputControlScheme& get_KeyboardMouseScheme();
    // RVA: 0x37f1a40 VA: 0x1837f1a40 Token: 0x6000017 Flags: 0x886
    UnityEngine.InputSystem.InputControlScheme& get_TouchScheme();
    // RVA: 0x37f18a0 VA: 0x1837f18a0 Token: 0x6000018 Flags: 0x886
    UnityEngine.InputSystem.InputControlScheme& get_EditorTouchScheme();
}

// TypeDefIndex: 26926 Token: 0x200000c
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 26927 Token: 0x200000b
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x37fd9e0 VA: 0x1837fd9e0 Token: 0x6000149 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600014a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26928 Token: 0x200000d
class Inputs.DeviceModel : object {
    Inputs.DeviceId& <CurrentDeviceId>k__BackingField; // 0x10
    // RVA: 0x7aa080 VA: 0x1807aa080 Token: 0x600014b Flags: 0x886
    Inputs.DeviceId& get_CurrentDeviceId();
    // RVA: 0x7ab1a0 VA: 0x1807ab1a0 Token: 0x600014c Flags: 0x886
    void& set_CurrentDeviceId(Inputs.DeviceId& value);
    // RVA: 0x37ef1c0 VA: 0x1837ef1c0 Token: 0x600014d Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26929 Token: 0x200000e
class Inputs.DeviceId : int& {
    int& value__; // 0x10
    Inputs.DeviceId& KeyboardMouse; // 0x0
    Inputs.DeviceId& Touch; // 0x0
    Inputs.DeviceId& None; // 0x0
}

// TypeDefIndex: 26930 Token: 0x200000f
class Inputs.IInputHandler {
    // RVA: 0x0 VA: 0x0 Token: 0x600014e Flags: 0xdc6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x0 VA: 0x0 Token: 0x600014f Flags: 0xdc6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 26931 Token: 0x2000010
class Inputs.InputHandlerPriority : int& {
    int& value__; // 0x10
    Inputs.InputHandlerPriority& Common; // 0x0
    Inputs.InputHandlerPriority& OverCommon; // 0x0
    Inputs.InputHandlerPriority& Dialog; // 0x0
    Inputs.InputHandlerPriority& ModalDialog; // 0x0
    Inputs.InputHandlerPriority& Popup; // 0x0
    Inputs.InputHandlerPriority& Chat; // 0x0
    Inputs.InputHandlerPriority& AlertPopup; // 0x0
    Inputs.InputHandlerPriority& ReconnectDialog; // 0x0
    Inputs.InputHandlerPriority& LoadingScreen; // 0x0
}

// TypeDefIndex: 26932 Token: 0x2000011
class Inputs.InputHandlersManager : object {
    System.Collections.Generic.LinkedList`1<...> _handlers; // 0x10
    // RVA: 0x37f20e0 VA: 0x1837f20e0 Token: 0x6000150 Flags: 0x1886
    void& .ctor(System.Collections.Generic.LinkedList`1<...> handlers);
    // RVA: 0x37f1ca0 VA: 0x1837f1ca0 Token: 0x6000151 Flags: 0x86
    void& Add(Inputs.IInputHandler handler);
    // RVA: 0x37f2080 VA: 0x1837f2080 Token: 0x6000152 Flags: 0x86
    void& Remove(Inputs.IInputHandler handler);
    // RVA: 0x37f1ea0 VA: 0x1837f1ea0 Token: 0x6000153 Flags: 0x86
    bool& HasHandlerAbove(Inputs.InputHandlerPriority& priority);
    // RVA: 0x37f1f50 VA: 0x1837f1f50 Token: 0x6000154 Flags: 0x86
    bool& IsMaskBlockedAbove(Inputs.InputMask& mask, Inputs.InputHandlerPriority& priority);
}

// TypeDefIndex: 26933 Token: 0x2000012
class Inputs.InputMask : int& {
    int& value__; // 0x10
    Inputs.InputMask& MainAction; // 0x0
    Inputs.InputMask& MainLook; // 0x0
    Inputs.InputMask& Main; // 0x0
    Inputs.InputMask& Movement; // 0x0
    Inputs.InputMask& Back; // 0x0
    Inputs.InputMask& Interact; // 0x0
    Inputs.InputMask& Notification; // 0x0
    Inputs.InputMask& VoiceChat; // 0x0
    Inputs.InputMask& ModalScreen; // 0x0
    Inputs.InputMask& FullScreen; // 0x0
    Inputs.InputMask& All; // 0x0
}

// TypeDefIndex: 26934 Token: 0x2000013
class Inputs.InputHandlersUpdater : object {
    System.Collections.Generic.LinkedList`1<...> _handlers; // 0x10
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x6000155 Flags: 0x1886
    void& .ctor(System.Collections.Generic.LinkedList`1<...> handlers);
    // RVA: 0x37f2180 VA: 0x1837f2180 Token: 0x6000156 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 26935 Token: 0x2000014
class Inputs.InputManager : object {
    // RVA: 0x37f2390 VA: 0x1837f2390 Token: 0x6000157 Flags: 0x96
    void& TryRegisterBindingComposite();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000158 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26936 Token: 0x2000016
class .Mode : int& {
    int& value__; // 0x10
    Mode& Analog; // 0x0
    Mode& DigitalNormalized; // 0x0
    Mode& Digital; // 0x0
}

// TypeDefIndex: 26937 Token: 0x2000015
class Inputs.Vector2WithModifier : UnityEngine.InputSystem.InputBindingComposite`1<...> {
    int& Modifier; // 0x10
    int& up; // 0x14
    int& down; // 0x18
    int& left; // 0x1c
    int& right; // 0x20
    Mode& _mode; // 0x24
    // RVA: 0x37fdb50 VA: 0x1837fdb50 Token: 0x6000159 Flags: 0xc6
    UnityEngine.Vector2& ReadValue(UnityEngine.InputSystem.InputBindingCompositeContext context);
    // RVA: 0x37fdac0 VA: 0x1837fdac0 Token: 0x600015a Flags: 0xc6
    float& EvaluateMagnitude(UnityEngine.InputSystem.InputBindingCompositeContext context);
    // RVA: 0x37fdd30 VA: 0x1837fdd30 Token: 0x600015b Flags: 0x1891
    void& .cctor();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x600015c Flags: 0x91
    void& Init();
    // RVA: 0x37fdd90 VA: 0x1837fdd90 Token: 0x600015d Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26938 Token: 0x2000017
class Game.ButtonWithIgnoreButtonModifier : UnityEngine.InputSystem.InputBindingComposite`1<...> {
    int& modifier; // 0x10
    int& button; // 0x14
    // RVA: 0x37e6af0 VA: 0x1837e6af0 Token: 0x600015e Flags: 0xc6
    float& ReadValue(UnityEngine.InputSystem.InputBindingCompositeContext context);
    // RVA: 0x37e6ad0 VA: 0x1837e6ad0 Token: 0x600015f Flags: 0x81
    bool& ModifierIsPressed(UnityEngine.InputSystem.InputBindingCompositeContext context);
    // RVA: 0x37e6ab0 VA: 0x1837e6ab0 Token: 0x6000160 Flags: 0xc6
    float& EvaluateMagnitude(UnityEngine.InputSystem.InputBindingCompositeContext context);
    // RVA: 0x37e6b60 VA: 0x1837e6b60 Token: 0x6000161 Flags: 0x96
    void& TryRegisterBindingComposite();
    // RVA: 0x37e6c20 VA: 0x1837e6c20 Token: 0x6000162 Flags: 0x1891
    void& .cctor();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000163 Flags: 0x91
    void& Init();
    // RVA: 0x37e6c30 VA: 0x1837e6c30 Token: 0x6000164 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26939 Token: 0x2000018
class Game.Battle.Inputs.InputHoldModel : object {
    float& _progress; // 0x10
    bool& <IsActive>k__BackingField; // 0x14
    // RVA: 0x8564c0 VA: 0x1808564c0 Token: 0x6000165 Flags: 0x886
    bool& get_IsActive();
    // RVA: 0x8564e0 VA: 0x1808564e0 Token: 0x6000166 Flags: 0x886
    void& set_IsActive(bool& value);
    // RVA: 0x37f2380 VA: 0x1837f2380 Token: 0x6000167 Flags: 0x886
    float& get_Progress();
    // RVA: 0x834220 VA: 0x180834220 Token: 0x6000168 Flags: 0x886
    void& set_Progress(float& value);
    // RVA: 0x37f2370 VA: 0x1837f2370 Token: 0x6000169 Flags: 0x86
    void& Reset();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600016a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26940 Token: 0x200001a
class .InputMode : int& {
    int& value__; // 0x10
    InputMode& Holding; // 0x0
    InputMode& Press; // 0x0
    InputMode& PressAndHolding; // 0x0
}

// TypeDefIndex: 26941 Token: 0x2000019
class Game.Battle.Inputs.InputModel : object {
    bool& _isTriggered; // 0x10
    int& _frameCount; // 0x14
    InputMode& <Mode>k__BackingField; // 0x18
    // RVA: 0x7ab140 VA: 0x1807ab140 Token: 0x600016b Flags: 0x886
    InputMode& get_Mode();
    // RVA: 0x7ab180 VA: 0x1807ab180 Token: 0x600016c Flags: 0x886
    void& set_Mode(InputMode& value);
    // RVA: 0x37f23d0 VA: 0x1837f23d0 Token: 0x600016d Flags: 0x886
    bool& get_IsTriggered();
    // RVA: 0x37f2440 VA: 0x1837f2440 Token: 0x600016e Flags: 0x886
    void& set_IsTriggered(bool& value);
    // RVA: 0x37f2420 VA: 0x1837f2420 Token: 0x600016f Flags: 0x886
    bool& get_WasTriggeredLastFrame();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000170 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 26942 Token: 0x200001c
class .__StaticArrayInitTypeSize=501 : System.ValueType {
}

// TypeDefIndex: 26943 Token: 0x200001d
class .__StaticArrayInitTypeSize=574 : System.ValueType {
}

// TypeDefIndex: 26944 Token: 0x200001b
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=501& 26A180D4843E51DCDAD743A980B08FBE5EBD7A8684C403559AE303BAE53E8A03; // 0x0
    __StaticArrayInitTypeSize=574& A7C70B764FF911870A9C28A0827327773D7E095559948C75F2FFC4F5D3326061; // 0x1f5
}
