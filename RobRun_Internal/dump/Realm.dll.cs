// TypeDefIndex: 30668 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 30669 Token: 0x2000002
class Microsoft.CodeAnalysis.EmbeddedAttribute : System.Attribute {
    // RVA: 0x7b6c60 VA: 0x1807b6c60 Token: 0x6000001 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30670 Token: 0x2000003
class System.Runtime.CompilerServices.NullableAttribute : System.Attribute {
    byte[] NullableFlags; // 0x10
    // RVA: 0x4f2cce0 VA: 0x184f2cce0 Token: 0x6000002 Flags: 0x1886
    void& .ctor(byte& );
    // RVA: 0x8e2a90 VA: 0x1808e2a90 Token: 0x6000003 Flags: 0x1886
    void& .ctor(byte[] );
}

// TypeDefIndex: 30671 Token: 0x2000004
class System.Runtime.CompilerServices.NullableContextAttribute : System.Attribute {
    byte& Flag; // 0x10
    // RVA: 0x8e2ad0 VA: 0x1808e2ad0 Token: 0x6000004 Flags: 0x1886
    void& .ctor(byte& );
}

// TypeDefIndex: 30672 Token: 0x2000006
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 30673 Token: 0x2000005
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x4f44e80 VA: 0x184f44e80 Token: 0x6000005 Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000006 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30674 Token: 0x2000007
class Utils.ColliderDesigner.Scripts.Realm.SectorUtils : object {
    float& OutlineUVOffset; // 0x0
    float& CellSize; // 0x0
    float& InnerRadiusScale; // 0x0
    float& OuterRadius; // 0x0
    float& InnerRadius; // 0x0
    UnityEngine.Vector2& GridScale; // 0x0
    // RVA: 0x4f437c0 VA: 0x184f437c0 Token: 0x6000007 Flags: 0x96
    UnityEngine.Vector2Int& PositionToCoords(UnityEngine.Vector3& position);
    // RVA: 0x4f43350 VA: 0x184f43350 Token: 0x6000008 Flags: 0x96
    UnityEngine.Vector3& CoordsToPosition(UnityEngine.Vector2Int& coords, float& y);
    // RVA: 0x4f43340 VA: 0x184f43340 Token: 0x6000009 Flags: 0x96
    int& CoordsToIndex(int& gridSizeX, UnityEngine.Vector2Int& coords);
    // RVA: 0x4f437a0 VA: 0x184f437a0 Token: 0x600000a Flags: 0x96
    UnityEngine.Vector2Int& IndexToCoords(int& gridSizeX, int& index);
    // RVA: 0x4f43310 VA: 0x184f43310 Token: 0x600000b Flags: 0x96
    bool& CheckCoordsOnGrid(int& gridSizeX, int& gridSizeZ, UnityEngine.Vector2Int& coords);
    // RVA: 0x4f43450 VA: 0x184f43450 Token: 0x600000c Flags: 0x96
    UnityEngine.Vector2Int& GetNeighborCoords(UnityEngine.Vector2Int& coords, Game.Realm.Sectors.HexSides& side);
    // RVA: 0x4f439c0 VA: 0x184f439c0 Token: 0x600000d Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 30675 Token: 0x2000008
class Game.MainMenu.KeyboardMouseRealmScreenContent : Game.Realm.ScreenContent.InputDeviceRealmScreenContent {
    UnityEngine.AddressableAssets.AssetReference _realmUiView; // 0x80
    UnityEngine.AddressableAssets.AssetReference _confiscationDialogView; // 0x88
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <RealmUiView>k__BackingField; // 0x90
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <ConfiscationDialogView>k__BackingField; // 0x98
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x600000e Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_RealmUiView();
    // RVA: 0x7aafd0 VA: 0x1807aafd0 Token: 0x600000f Flags: 0x881
    void& set_RealmUiView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x6000010 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_ConfiscationDialogView();
    // RVA: 0x9274e0 VA: 0x1809274e0 Token: 0x6000011 Flags: 0x881
    void& set_ConfiscationDialogView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x4f2bf00 VA: 0x184f2bf00 Token: 0x6000012 Flags: 0xc4
    void& InnerOnAfterDeserialize();
    // RVA: 0xb62ff0 VA: 0x180b62ff0 Token: 0x6000013 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30676 Token: 0x2000009
class Game.MainMenu.TouchRealmScreenContent : Game.Realm.ScreenContent.InputDeviceRealmScreenContent {
    UnityEngine.AddressableAssets.AssetReference _realmUiView; // 0x80
    UnityEngine.AddressableAssets.AssetReference _confiscationDialogView; // 0x88
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <RealmUiView>k__BackingField; // 0x90
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <ConfiscationDialogView>k__BackingField; // 0x98
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x6000014 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_RealmUiView();
    // RVA: 0x7aafd0 VA: 0x1807aafd0 Token: 0x6000015 Flags: 0x881
    void& set_RealmUiView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x6000016 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_ConfiscationDialogView();
    // RVA: 0x9274e0 VA: 0x1809274e0 Token: 0x6000017 Flags: 0x881
    void& set_ConfiscationDialogView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x4f44830 VA: 0x184f44830 Token: 0x6000018 Flags: 0xc4
    void& InnerOnAfterDeserialize();
    // RVA: 0xb62ff0 VA: 0x180b62ff0 Token: 0x6000019 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30677 Token: 0x200000a
class Game.Global.RealmScreenFactory : Game.Global.Models.Screens.ScreenFactory {
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Global.GlobalModel _globalModel; // 0x20
    InputActions _inputActions; // 0x28
    Inputs.InputHandlersManager _inputHandlersManager; // 0x30
    Game.Common.GlobalScreenContent _globalScreenContent; // 0x38
    Game.Global.BuiltInScreenContent _builtInScreenContent; // 0x40
    Game.Realm.RealmScreenContent _realmScreenContent; // 0x48
    UnityEngine.Transform _serverNotificationsContainer; // 0x50
    Game.Shared.NetworkStatusModel _networkStatusModel; // 0x58
    Network.Connections.IRoomConnections _roomConnections; // 0x60
    GameStates.RoomConnectionInfo _regionUserConnectionInfo; // 0x68
    Game.Global.UI.UiContainersView _uiContainersView; // 0x70
    Network.Config.GameConfig _gameConfig; // 0x78
    Game.Global.Inventory.InventoryItemViewDescriptions _inventoryItemViewDescriptions; // 0x80
    Game.Global.Inventory.InventoryItemTypeViewDescriptions _inventoryItemTypeViewDescriptions; // 0x88
    Game.Realm.Sectors.RealmGridView _realmGridView; // 0x90
    Game.Global.Codex.BuffAdapter _buffAdapter; // 0x98
    Core.Pool.UpdaterPool _updaterPool; // 0xa0
    // RVA: 0x4f356f0 VA: 0x184f356f0 Token: 0x600001a Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.GlobalModel globalModel, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Game.Common.GlobalScreenContent globalScreenContent, Game.Realm.RealmScreenContent realmScreenContent, Game.Global.BuiltInScreenContent builtInScreenContent, Game.Shared.NetworkStatusModel networkStatusModel, Network.Connections.IRoomConnections roomConnections, GameStates.RoomConnectionInfo regionUserConnectionInfo, Game.Global.UI.UiContainersView uiContainersView, Network.Config.GameConfig gameConfig, Game.Global.Inventory.InventoryItemViewDescriptions inventoryItemViewDescriptions, Game.Global.Inventory.InventoryItemTypeViewDescriptions inventoryItemTypeViewDescriptions, Game.Realm.Sectors.RealmGridView realmGridView, Core.Pool.UpdaterPool updaterPool);
    // RVA: 0x4f348a0 VA: 0x184f348a0 Token: 0x600001b Flags: 0x81
    System.ValueTuple`2<...>& CreateModalDialog();
    // RVA: 0x4f35030 VA: 0x184f35030 Token: 0x600001c Flags: 0x81
    System.ValueTuple`2<...>& CreateSettingDialog();
    // RVA: 0x4f351c0 VA: 0x184f351c0 Token: 0x600001d Flags: 0x81
    System.ValueTuple`2<...>& CreateSideMenuDialog();
    // RVA: 0x4f34c80 VA: 0x184f34c80 Token: 0x600001e Flags: 0x81
    System.ValueTuple`2<...>& CreatePopupNotificationDialog();
    // RVA: 0x4f349c0 VA: 0x184f349c0 Token: 0x600001f Flags: 0x81
    System.ValueTuple`2<...>& CreatePartyManagerDialog();
    // RVA: 0x4f34b20 VA: 0x184f34b20 Token: 0x6000020 Flags: 0x81
    System.ValueTuple`2<...>& CreatePopupClanDialogModel();
    // RVA: 0x4f33e10 VA: 0x184f33e10 Token: 0x6000021 Flags: 0x81
    System.ValueTuple`2<...>& CreateClanSettingsDialogModel();
    // RVA: 0x4f33f60 VA: 0x184f33f60 Token: 0x6000022 Flags: 0x81
    System.ValueTuple`2<...>& CreateCodexDialogModel();
    // RVA: 0x4f34530 VA: 0x184f34530 Token: 0x6000023 Flags: 0x81
    System.ValueTuple`2<...>& CreateMailDialog();
    // RVA: 0x4f33800 VA: 0x184f33800 Token: 0x6000024 Flags: 0x81
    System.ValueTuple`2<...>& CreateClanDialogModel();
    // RVA: 0x4f33c80 VA: 0x184f33c80 Token: 0x6000025 Flags: 0x81
    System.ValueTuple`2<...>& CreateClanSearchDialog();
    // RVA: 0x4f33b40 VA: 0x184f33b40 Token: 0x6000026 Flags: 0x81
    System.ValueTuple`2<...>& CreateClanRankDialog();
    // RVA: 0x4f33a00 VA: 0x184f33a00 Token: 0x6000027 Flags: 0x81
    System.ValueTuple`2<...>& CreateClanInvitePopupView();
    // RVA: 0x4f336c0 VA: 0x184f336c0 Token: 0x6000028 Flags: 0x81
    System.ValueTuple`2<...>& CreateClanBattleEnterDialog();
    // RVA: 0x4f34240 VA: 0x184f34240 Token: 0x6000029 Flags: 0x81
    System.ValueTuple`2<...>& CreateInfoPanelDialog();
    // RVA: 0x4f33370 VA: 0x184f33370 Token: 0x600002a Flags: 0x81
    System.ValueTuple`2<...>& CreateBuySettlementDialog();
    // RVA: 0x4f340c0 VA: 0x184f340c0 Token: 0x600002b Flags: 0x81
    System.ValueTuple`2<...>& CreateConquestSectorDialog();
    // RVA: 0x4f35360 VA: 0x184f35360 Token: 0x600002c Flags: 0x81
    System.ValueTuple`2<...>& CreateSkinCenterDialog();
    // RVA: 0x4f32f20 VA: 0x184f32f20 Token: 0x600002d Flags: 0x81
    System.ValueTuple`2<...>& CreateBattlePassPremiumDialog();
    // RVA: 0x4f34ef0 VA: 0x184f34ef0 Token: 0x600002e Flags: 0x81
    System.ValueTuple`2<...>& CreateReputationDialog();
    // RVA: 0x4f343e0 VA: 0x184f343e0 Token: 0x600002f Flags: 0x81
    System.ValueTuple`2<...>& CreateLandOwnershipDialog();
    // RVA: 0x4f34d90 VA: 0x184f34d90 Token: 0x6000030 Flags: 0x81
    System.ValueTuple`2<...>& CreatePopupRealmLifeDialog();
    // RVA: 0x4f33560 VA: 0x184f33560 Token: 0x6000031 Flags: 0x81
    System.ValueTuple`2<...>& CreateChatDialog();
    // RVA: 0x4f33240 VA: 0x184f33240 Token: 0x6000032 Flags: 0x81
    System.ValueTuple`2<...>& CreateBlackListDialog();
    // RVA: 0x4f35520 VA: 0x184f35520 Token: 0x6000033 Flags: 0x81
    System.ValueTuple`2<...>& CreateTutorialFinishDialog();
    // RVA: 0x4f356c0 VA: 0x184f356c0 Token: 0x6000034 Flags: 0x81
    bool& <CreateClanDialogModel>b__28_0();
    // RVA: 0x4f35630 VA: 0x184f35630 Token: 0x6000035 Flags: 0x81
    int& <CreateBattlePassPremiumDialog>b__37_0();
}

// TypeDefIndex: 30678 Token: 0x200000b
class Game.Realm.ConfiscationPopupInputHandler : object {
    Game.Global.ConfiscationModel _confiscationModel; // 0x10
    Game.Realm.ConfiscationPopupModel _confiscationPopupModel; // 0x18
    System.ValueTuple`2<...>[] <Handlers>k__BackingField; // 0x20
    // RVA: 0x4f2b130 VA: 0x184f2b130 Token: 0x6000036 Flags: 0x1886
    void& .ctor(Game.Global.ConfiscationModel confiscationModel, Game.Realm.ConfiscationPopupModel confiscationPopupModel, InputActions inputActions, UI.HoldPointerButtonView pointerButtonView);
    // RVA: 0x4f2b0e0 VA: 0x184f2b0e0 Token: 0x6000037 Flags: 0x81
    void& CloseDialog();
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000038 Flags: 0x9e6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x1256fe0 VA: 0x181256fe0 Token: 0x6000039 Flags: 0x9e6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 30679 Token: 0x200000c
class Game.Realm.ConfiscationPopupModel : Game.Shared.Models.Screens.ScreenModel {
    Game.Global.ModalDialog.Checkbox.ModalCheckboxModel <ModalCheckboxModel>k__BackingField; // 0x18
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600003a Flags: 0x886
    Game.Global.ModalDialog.Checkbox.ModalCheckboxModel get_ModalCheckboxModel();
    // RVA: 0x4f2b3a0 VA: 0x184f2b3a0 Token: 0x600003b Flags: 0x1886
    void& .ctor();
    // RVA: 0x3597220 VA: 0x183597220 Token: 0x600003c Flags: 0x86
    void& Open();
    // RVA: 0xc2db70 VA: 0x180c2db70 Token: 0x600003d Flags: 0x86
    void& Close();
}

// TypeDefIndex: 30680 Token: 0x200000d
class Game.Realm.ConfiscationPopupInfoUpdater : object {
    Game.Realm.ConfiscationPopupView _view; // 0x10
    Game.Global.ConfiscationDescription _confiscationDescription; // 0x18
    Framework.Core.Now.INow _now; // 0x20
    long& _realmLifetimeEndTs; // 0x28
    // RVA: 0x4f2b020 VA: 0x184f2b020 Token: 0x600003e Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.ConfiscationPopupView view, Game.Global.ConfiscationDescription confiscationDescription);
    // RVA: 0x4f2af30 VA: 0x184f2af30 Token: 0x600003f Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30681 Token: 0x200000e
class Game.Realm.ConfiscationPopupTriggerUpdater : object {
    Models.Models.RegionUserRealm.RegionUserRealmModel _realmModel; // 0x10
    Game.Realm.ConfiscationPopupModel _confiscationPopupModel; // 0x18
    Game.Global.ConfiscationDescription _confiscationDescription; // 0x20
    Game.Global.ConfiscationModel _confiscationModel; // 0x28
    long& _realmLifetimeEndTs; // 0x30
    Framework.Core.Now.INow _now; // 0x38
    // RVA: 0x4f2b5c0 VA: 0x184f2b5c0 Token: 0x6000040 Flags: 0x1886
    void& .ctor(Game.Realm.ConfiscationPopupModel confiscationPopupModel, Game.Global.ConfiscationDescription confiscationDescription, Game.Global.GlobalModel globalModel);
    // RVA: 0x4f2b420 VA: 0x184f2b420 Token: 0x6000041 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30682 Token: 0x2000010
class .<>c__DisplayClass1_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    Inputs.InputHandlersManager inputHandlersManager; // 0x18
    System.IDisposable disposableContent; // 0x20
    Inputs.IInputHandler handler; // 0x28
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000044 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f44a00 VA: 0x184f44a00 Token: 0x6000045 Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30683 Token: 0x200000f
class Game.Realm.ConfiscationPopupUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f2b700 VA: 0x184f2b700 Token: 0x6000042 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent realmScreenContent, Game.Common.GlobalScreenContent globalScreenContent, UnityEngine.Transform dialogContainer, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Core.Pool.UpdaterPool updaterPool, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f2b6b0 VA: 0x184f2b6b0 Token: 0x6000043 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30684 Token: 0x2000011
class Game.Realm.ConfiscationPopupView : UnityEngine.MonoBehaviour {
    UI.TextLabel`1<...> _time; // 0x20
    UnityEngine.GameObject <BlurGameObject>k__BackingField; // 0x28
    UI.HoldPointerButtonView <ButtonView>k__BackingField; // 0x30
    Utils.UiState.EnumStateElement`1<...> <TimeState>k__BackingField; // 0x38
    UI.ToggleStateView <ToggleView>k__BackingField; // 0x40
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000046 Flags: 0x886
    UnityEngine.GameObject get_BlurGameObject();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000047 Flags: 0x886
    void& set_BlurGameObject(UnityEngine.GameObject value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000048 Flags: 0x886
    UI.HoldPointerButtonView get_ButtonView();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000049 Flags: 0x881
    void& set_ButtonView(UI.HoldPointerButtonView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x600004a Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_TimeState();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x600004b Flags: 0x881
    void& set_TimeState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600004c Flags: 0x886
    UI.ToggleStateView get_ToggleView();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x600004d Flags: 0x881
    void& set_ToggleView(UI.ToggleStateView value);
    // RVA: 0x4f2bea0 VA: 0x184f2bea0 Token: 0x600004e Flags: 0x86
    void& SetResettingTime(long& time);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600004f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30685 Token: 0x2000012
class Game.Realm.TimeState : int& {
    int& value__; // 0x10
    Game.Realm.TimeState& Normal; // 0x0
    Game.Realm.TimeState& Ending; // 0x0
}

// TypeDefIndex: 30686 Token: 0x2000013
class Game.Realm.KeyboardConfiscationPopupView : Game.Realm.ConfiscationPopupView {
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000050 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30687 Token: 0x2000014
class Game.Realm.KeyboardRealmInputHandler : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.ConquestSector.Model.ConquestSectorDialogModel _conquestSectorDialogModel; // 0x18
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x20
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x28
    Game.Shared.Models.PersonalNotificationModel _personalNotificationModel; // 0x30
    Game.Global.Clan.ClanLocalization _clanLocalization; // 0x38
    System.ValueTuple`2<...>[] <Handlers>k__BackingField; // 0x40
    // RVA: 0x4f2c070 VA: 0x184f2c070 Token: 0x6000051 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, InputActions inputActions, Game.Realm.RealmModel realmModel, Game.Realm.Map.KeyboardRealmUiView uiView, Game.UI.ClickableItemsModel`1<...> markerItems, Game.Realm.RealmScreenView realmScreenView, Game.Realm.Sectors.RealmGridView realmGridView, Game.Realm.RealmScreenContent realmScreenContent, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f2bff0 VA: 0x184f2bff0 Token: 0x6000052 Flags: 0x81
    void& OnSelect(Models.References.Location.LocationDescription description);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000053 Flags: 0x9e6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x7e3ab0 VA: 0x1807e3ab0 Token: 0x6000054 Flags: 0x9e6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 30688 Token: 0x2000015
class Game.Realm.TouchRealmInputHandler : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    System.ValueTuple`2<...>[] <Handlers>k__BackingField; // 0x18
    // RVA: 0x4f43ff0 VA: 0x184f43ff0 Token: 0x6000055 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.TouchRealmUiView uiView, Game.UI.ClickableItemsModel`1<...> markerItems, BattleActions& actions, Game.Realm.RealmScreenView realmScreenView, Game.Realm.Sectors.RealmGridView realmGridView, Game.Realm.RealmScreenContent realmScreenContent, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f43f70 VA: 0x184f43f70 Token: 0x6000056 Flags: 0x81
    void& OnSelect(Models.References.Location.LocationDescription description);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000057 Flags: 0x9e6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x7e3ab0 VA: 0x1807e3ab0 Token: 0x6000058 Flags: 0x9e6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 30689 Token: 0x2000016
class Game.Realm.RealmChatRestrictionUpdater : object {
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x10
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x18
    Game.Global.ImprisonmentYears.IImprisonmentYearsReadonlyModel _imprisonmentYearsModel; // 0x20
    Game.Global.Chat.ChatRestrictionModel _chatRestrictionModel; // 0x28
    // RVA: 0x4f2f470 VA: 0x184f2f470 Token: 0x6000059 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel);
    // RVA: 0x4f2f3c0 VA: 0x184f2f3c0 Token: 0x600005a Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30690 Token: 0x2000017
class Game.Realm.RealmLoadingModelUpdater : object {
    Game.Shared.Models.LoadingModel _loadingModel; // 0x10
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x18
    bool& _initialized; // 0x20
    // RVA: 0x4f32070 VA: 0x184f32070 Token: 0x600005b Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel);
    // RVA: 0x4f32020 VA: 0x184f32020 Token: 0x600005c Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30691 Token: 0x2000018
class Game.Realm.RealmLocalizationKeys : UnityEngine.ScriptableObject {
    UnityEngine.Localization.LocalizedString <BattleSoloEntry>k__BackingField; // 0x18
    UnityEngine.Localization.LocalizedString <BattlePartyEntry>k__BackingField; // 0x20
    UnityEngine.Localization.LocalizedString <InfoPanelSellingBonus>k__BackingField; // 0x28
    UnityEngine.Localization.LocalizedString <StartPartyBattleNotFullDescription>k__BackingField; // 0x30
    UnityEngine.Localization.LocalizedString <PlayerHasNoHome>k__BackingField; // 0x38
    UnityEngine.Localization.LocalizedString <SectorCenterByHomeIsNotAvailable>k__BackingField; // 0x40
    UnityEngine.Localization.LocalizedString <SectorCenterIsNotAvailable>k__BackingField; // 0x48
    UnityEngine.Localization.LocalizedString <SectorCenterNotAvailableForPartyMembers>k__BackingField; // 0x50
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600005d Flags: 0x886
    UnityEngine.Localization.LocalizedString get_BattleSoloEntry();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x600005e Flags: 0x881
    void& set_BattleSoloEntry(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600005f Flags: 0x886
    UnityEngine.Localization.LocalizedString get_BattlePartyEntry();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000060 Flags: 0x881
    void& set_BattlePartyEntry(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000061 Flags: 0x886
    UnityEngine.Localization.LocalizedString get_InfoPanelSellingBonus();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000062 Flags: 0x881
    void& set_InfoPanelSellingBonus(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000063 Flags: 0x886
    UnityEngine.Localization.LocalizedString get_StartPartyBattleNotFullDescription();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000064 Flags: 0x881
    void& set_StartPartyBattleNotFullDescription(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000065 Flags: 0x886
    UnityEngine.Localization.LocalizedString get_PlayerHasNoHome();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000066 Flags: 0x881
    void& set_PlayerHasNoHome(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000067 Flags: 0x886
    UnityEngine.Localization.LocalizedString get_SectorCenterByHomeIsNotAvailable();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000068 Flags: 0x881
    void& set_SectorCenterByHomeIsNotAvailable(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000069 Flags: 0x886
    UnityEngine.Localization.LocalizedString get_SectorCenterIsNotAvailable();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x600006a Flags: 0x881
    void& set_SectorCenterIsNotAvailable(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x600006b Flags: 0x886
    UnityEngine.Localization.LocalizedString get_SectorCenterNotAvailableForPartyMembers();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x600006c Flags: 0x881
    void& set_SectorCenterNotAvailableForPartyMembers(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x600006d Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30692 Token: 0x2000019
class Game.Realm.RealmModel : object {
    Game.Realm.Map.Selection.RealmSelection <Selection>k__BackingField; // 0x10
    Game.Realm.Map.Selection.RealmSelection <QuickAccessSelection>k__BackingField; // 0x18
    Game.Realm.Map.Selection.RealmSelection <HoverSelection>k__BackingField; // 0x20
    Game.Realm.Map.Selection.RealmSelection <AttentionSelection>k__BackingField; // 0x28
    bool& <IsAttentionMarkerHighlighted>k__BackingField; // 0x30
    Game.Realm.Map.Selection.RealmSelection <NearestCameraSelection>k__BackingField; // 0x38
    Game.Battle.Inputs.InputModel <OpenSideMenuDialogInputModel>k__BackingField; // 0x40
    Game.Battle.Inputs.InputModel <OpenClanShowdownInputModel>k__BackingField; // 0x48
    Game.Battle.Inputs.InputModel <OpenChatInputModel>k__BackingField; // 0x50
    Game.Realm.Map.Selection.RealmSelection <TriggerSelection>k__BackingField; // 0x58
    bool& <IsTriggeredByQuickAccess>k__BackingField; // 0x60
    Game.Realm.Map.Camera.MapCameraModel <MapCameraModel>k__BackingField; // 0x68
    Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel <InfoPanelDialogModel>k__BackingField; // 0x70
    Game.Global.UI.Tooltip.TooltipModel <TooltipModel>k__BackingField; // 0x78
    Game.Realm.BuySettlement.BuySettlementDialogModel <BuySettlementDialogModel>k__BackingField; // 0x80
    Game.Realm.ConquestSector.Model.ConquestSectorDialogModel <ConquestSectorDialogModel>k__BackingField; // 0x88
    Game.Global.PopupNotificationDialog.IconNotificationModel <TaxesIconNotificationModel>k__BackingField; // 0x90
    Game.Realm.ConfiscationPopupModel <ConfiscationPopupModel>k__BackingField; // 0x98
    Game.Realm.Map.Ownership.RealmMapOwnershipChangesModel <OwnershipChangesModel>k__BackingField; // 0xa0
    Game.Realm.Map.HomeMarker.RealmMapMarkersModel <MarkersModel>k__BackingField; // 0xa8
    System.Collections.Generic.HashSet`1<...> <BurnedSectors>k__BackingField; // 0xb0
    System.Collections.Generic.HashSet`1<...> <BurnedSettlements>k__BackingField; // 0xb8
    Game.Realm.Detail.RealmDetailModel <GlobalRealmDetailModel>k__BackingField; // 0xc0
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600006e Flags: 0x886
    Game.Realm.Map.Selection.RealmSelection get_Selection();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x600006f Flags: 0x886
    void& set_Selection(Game.Realm.Map.Selection.RealmSelection value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000070 Flags: 0x886
    Game.Realm.Map.Selection.RealmSelection get_QuickAccessSelection();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000071 Flags: 0x886
    void& set_QuickAccessSelection(Game.Realm.Map.Selection.RealmSelection value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000072 Flags: 0x886
    Game.Realm.Map.Selection.RealmSelection get_HoverSelection();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000073 Flags: 0x886
    void& set_HoverSelection(Game.Realm.Map.Selection.RealmSelection value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000074 Flags: 0x886
    Game.Realm.Map.Selection.RealmSelection get_AttentionSelection();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000075 Flags: 0x886
    void& set_AttentionSelection(Game.Realm.Map.Selection.RealmSelection value);
    // RVA: 0x9afed0 VA: 0x1809afed0 Token: 0x6000076 Flags: 0x886
    bool& get_IsAttentionMarkerHighlighted();
    // RVA: 0xb03500 VA: 0x180b03500 Token: 0x6000077 Flags: 0x886
    void& set_IsAttentionMarkerHighlighted(bool& value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000078 Flags: 0x886
    Game.Realm.Map.Selection.RealmSelection get_NearestCameraSelection();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000079 Flags: 0x886
    void& set_NearestCameraSelection(Game.Realm.Map.Selection.RealmSelection value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600007a Flags: 0x886
    Game.Battle.Inputs.InputModel get_OpenSideMenuDialogInputModel();
    // RVA: 0x841560 VA: 0x180841560 Token: 0x600007b Flags: 0x886
    Game.Battle.Inputs.InputModel get_OpenClanShowdownInputModel();
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x600007c Flags: 0x886
    Game.Battle.Inputs.InputModel get_OpenChatInputModel();
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x600007d Flags: 0x886
    Game.Realm.Map.Selection.RealmSelection get_TriggerSelection();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x600007e Flags: 0x886
    void& set_TriggerSelection(Game.Realm.Map.Selection.RealmSelection value);
    // RVA: 0x9bd940 VA: 0x1809bd940 Token: 0x600007f Flags: 0x886
    bool& get_IsTriggeredByQuickAccess();
    // RVA: 0xabfb30 VA: 0x180abfb30 Token: 0x6000080 Flags: 0x886
    void& set_IsTriggeredByQuickAccess(bool& value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x6000081 Flags: 0x886
    Game.Realm.Map.Camera.MapCameraModel get_MapCameraModel();
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x6000082 Flags: 0x886
    Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel get_InfoPanelDialogModel();
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000083 Flags: 0x886
    Game.Global.UI.Tooltip.TooltipModel get_TooltipModel();
    // RVA: 0x925800 VA: 0x180925800 Token: 0x6000084 Flags: 0x886
    Game.Realm.BuySettlement.BuySettlementDialogModel get_BuySettlementDialogModel();
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x6000085 Flags: 0x886
    Game.Realm.ConquestSector.Model.ConquestSectorDialogModel get_ConquestSectorDialogModel();
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x6000086 Flags: 0x886
    Game.Global.PopupNotificationDialog.IconNotificationModel get_TaxesIconNotificationModel();
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x6000087 Flags: 0x886
    Game.Realm.ConfiscationPopupModel get_ConfiscationPopupModel();
    // RVA: 0x7aafc0 VA: 0x1807aafc0 Token: 0x6000088 Flags: 0x886
    Game.Realm.Map.Ownership.RealmMapOwnershipChangesModel get_OwnershipChangesModel();
    // RVA: 0x8e1bc0 VA: 0x1808e1bc0 Token: 0x6000089 Flags: 0x886
    Game.Realm.Map.HomeMarker.RealmMapMarkersModel get_MarkersModel();
    // RVA: 0x8e1ae0 VA: 0x1808e1ae0 Token: 0x600008a Flags: 0x886
    System.Collections.Generic.HashSet`1<...> get_BurnedSectors();
    // RVA: 0x926df0 VA: 0x180926df0 Token: 0x600008b Flags: 0x886
    System.Collections.Generic.HashSet`1<...> get_BurnedSettlements();
    // RVA: 0x8c46f0 VA: 0x1808c46f0 Token: 0x600008c Flags: 0x886
    Game.Realm.Detail.RealmDetailModel get_GlobalRealmDetailModel();
    // RVA: 0x4f320d0 VA: 0x184f320d0 Token: 0x600008d Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30693 Token: 0x200001a
class Game.Realm.RealmNotificationViewUpdater : object {
    Game.Shared.Models.GlobalUISoundModel _soundModel; // 0x10
    Game.Shared.Models.GlobalNotificationModel _globalNotificationModel; // 0x18
    Game.Realm.TopRealmUiView _topRealmUiView; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x600008e Flags: 0x1886
    void& .ctor(Game.Shared.Models.GlobalUISoundModel soundModel, Game.Shared.Models.GlobalNotificationModel globalNotificationModel, Game.Realm.TopRealmUiView topRealmUiView);
    // RVA: 0x4f32550 VA: 0x184f32550 Token: 0x600008f Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30694 Token: 0x200001c
class .<>c__DisplayClass1_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    System.Action`1<...> registerRealmModelForTesters; // 0x18
    Inputs.InputHandlersManager inputs; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000092 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f449a0 VA: 0x184f449a0 Token: 0x6000093 Flags: 0x83
    int& <.ctor>b__0();
    // RVA: 0x4f44b10 VA: 0x184f44b10 Token: 0x6000094 Flags: 0x83
    Game.Global.SkinCenter.SkinCenterModel <.ctor>b__1();
    // RVA: 0x4f44b30 VA: 0x184f44b30 Token: 0x6000095 Flags: 0x83
    int& <.ctor>b__2();
    // RVA: 0x4f44b10 VA: 0x184f44b10 Token: 0x6000096 Flags: 0x83
    Game.Global.SkinCenter.SkinCenterModel <.ctor>b__3();
    // RVA: 0x4f44b10 VA: 0x184f44b10 Token: 0x6000097 Flags: 0x83
    Game.Global.SkinCenter.SkinCenterModel <.ctor>b__4();
}

// TypeDefIndex: 30695 Token: 0x200001d
class .<>c__DisplayClass1_1 : object {
    Content.Disposable.IDisposableContent`1<...> topUiView; // 0x10
    System.IDisposable disposableContent; // 0x18
    Content.Disposable.IDisposableContent`1<...> realmGridViewContent; // 0x20
    Content.Disposable.IDisposableContent`1<...> partyContent; // 0x28
    Content.Disposable.IDisposableContent`1<...> currenciesContent; // 0x30
    Content.Disposable.IDisposableContent`1<...> tooltipMiniContent; // 0x38
    Content.Disposable.IDisposableContent`1<...> personalNotificationContent; // 0x40
    Content.Disposable.IDisposableContent`1<...> personalCodexNotificationContent; // 0x48
    Content.Disposable.IDisposableContent`1<...> personalShopPackNotificationContent; // 0x50
    Content.Disposable.IDisposableContent`1<...> percentBuffNotificationContent; // 0x58
    Inputs.IInputHandler inputHandler; // 0x60
    Game.Global.RealmScreenFactory realmScreenFactory; // 0x68
    <>c__DisplayClass1_0 CS$<>8__locals1; // 0x70
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000098 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f44c30 VA: 0x184f44c30 Token: 0x6000099 Flags: 0x83
    void& <.ctor>b__5();
}

// TypeDefIndex: 30696 Token: 0x200001b
class Game.Realm.RealmScreenUpdater : object {
    System.Collections.Generic.List`1<...> _updaters; // 0x10
    // RVA: 0x4f36120 VA: 0x184f36120 Token: 0x6000090 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent content, InputActions inputActions, Inputs.InputHandlersManager inputs, Game.Shared.NetworkStatusModel networkStatusModel, Game.Common.GlobalScreenContent globalScreenContent, Game.Global.BuiltInScreenContent builtInScreenContent, Network.Connections.IRoomConnections roomConnections, GameStates.RoomConnectionInfo regionUserConnectionInfo, Game.Global.UI.UiContainersView uiContainersView, Network.Config.GameConfig gameConfig, Game.Global.Inventory.InventoryItemViewDescriptions inventoryItemViewDescriptions, Game.Global.Inventory.InventoryItemTypeViewDescriptions inventoryItemTypeViewDescriptions, System.Action`1<...> registerRealmModelForTesters, Core.IRegisterDisposable disposable);
    // RVA: 0x9e52a0 VA: 0x1809e52a0 Token: 0x6000091 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30697 Token: 0x200001e
class Game.Realm.RealmScreenView : UnityEngine.MonoBehaviour {
    UnityEngine.GameObject <UiEventObject>k__BackingField; // 0x20
    UnityEngine.Camera <Camera>k__BackingField; // 0x28
    Game.Realm.Map.Camera.MapCameraView <MapCameraView>k__BackingField; // 0x30
    UnityEngine.Transform <RealmGridViewContainer>k__BackingField; // 0x38
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600009a Flags: 0x886
    UnityEngine.GameObject get_UiEventObject();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x600009b Flags: 0x881
    void& set_UiEventObject(UnityEngine.GameObject value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600009c Flags: 0x886
    UnityEngine.Camera get_Camera();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600009d Flags: 0x881
    void& set_Camera(UnityEngine.Camera value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x600009e Flags: 0x886
    Game.Realm.Map.Camera.MapCameraView get_MapCameraView();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x600009f Flags: 0x881
    void& set_MapCameraView(Game.Realm.Map.Camera.MapCameraView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60000a0 Flags: 0x886
    UnityEngine.Transform get_RealmGridViewContainer();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60000a1 Flags: 0x881
    void& set_RealmGridViewContainer(UnityEngine.Transform value);
    // RVA: 0x38a7540 VA: 0x1838a7540 Token: 0x60000a2 Flags: 0x86
    void& SetShow(bool& needShow);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60000a3 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30698 Token: 0x200001f
class Game.Realm.RealmSuicideTimerModelUpdater : object {
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x10
    Game.Global.SettingsDialog.SettingsDialogModel _model; // 0x18
    Framework.Core.Now.INow _now; // 0x20
    // RVA: 0x4f422e0 VA: 0x184f422e0 Token: 0x60000a4 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel);
    // RVA: 0x4f42240 VA: 0x184f42240 Token: 0x60000a5 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30699 Token: 0x2000020
class Game.Realm.RealmViewEnableUpdater : object {
    Game.Global.GlobalModel _globalModel; // 0x10
    Game.Realm.RealmScreenView _realmScreenView; // 0x18
    bool& _isEnabled; // 0x20
    // RVA: 0x4f43270 VA: 0x184f43270 Token: 0x60000a6 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenView realmScreenView);
    // RVA: 0x4f431f0 VA: 0x184f431f0 Token: 0x60000a7 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f43150 VA: 0x184f43150 Token: 0x60000a8 Flags: 0x81
    bool& IsMainCameraEnabled();
}

// TypeDefIndex: 30700 Token: 0x2000021
class Game.Realm.RealmScreenContent : UnityEngine.ScriptableObject {
    Game.MainMenu.KeyboardMouseRealmScreenContent <KeyboardMouse>k__BackingField; // 0x18
    Game.MainMenu.TouchRealmScreenContent <Touch>k__BackingField; // 0x20
    UnityEngine.AddressableAssets.AssetReference _scene; // 0x28
    UnityEngine.AddressableAssets.AssetReferenceT`1<...> _volumeProfile; // 0x30
    AK.Wwise.Bank _realmBank; // 0x38
    UnityEngine.AddressableAssets.AssetReferenceT`1<...> _membersMarkerView; // 0x40
    UnityEngine.AddressableAssets.AssetReferenceT`1<...> _sectorMarkerView; // 0x48
    UnityEngine.AddressableAssets.AssetReferenceT`1<...> _locationMarkerView; // 0x50
    UnityEngine.AddressableAssets.AssetReferenceT`1<...> _homeMarkerView; // 0x58
    Game.Realm.RealmLocalizationKeys <LocalizationKeys>k__BackingField; // 0x60
    Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions <SettlementBuildingViewDescriptions>k__BackingField; // 0x68
    Game.Realm.Sectors.RealmGridViewDescriptions <RealmGridViewDescriptions>k__BackingField; // 0x70
    Content.ContentWrappers.SceneContent`1<...> <Scene>k__BackingField; // 0x78
    Content.ContentWrappers.NotInstantiateLoadedContent`1<...> <VolumeProfile>k__BackingField; // 0x80
    Content.ContentWrappers.SoundBankContent <RealmBankContent>k__BackingField; // 0x88
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> <MembersMarkerView>k__BackingField; // 0x90
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> <SectorMarkerView>k__BackingField; // 0x98
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> <LocationMarkerView>k__BackingField; // 0xa0
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> <HomeMarkerView>k__BackingField; // 0xa8
    Game.Realm.BuySettlement.SettlementNameViewDescription <SettlementNameViewDescription>k__BackingField; // 0xb0
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60000a9 Flags: 0x886
    Game.MainMenu.KeyboardMouseRealmScreenContent get_KeyboardMouse();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60000aa Flags: 0x881
    void& set_KeyboardMouse(Game.MainMenu.KeyboardMouseRealmScreenContent value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000ab Flags: 0x886
    Game.MainMenu.TouchRealmScreenContent get_Touch();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60000ac Flags: 0x881
    void& set_Touch(Game.MainMenu.TouchRealmScreenContent value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x60000ad Flags: 0x886
    Game.Realm.RealmLocalizationKeys get_LocalizationKeys();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x60000ae Flags: 0x881
    void& set_LocalizationKeys(Game.Realm.RealmLocalizationKeys value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x60000af Flags: 0x886
    Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions get_SettlementBuildingViewDescriptions();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x60000b0 Flags: 0x881
    void& set_SettlementBuildingViewDescriptions(Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x60000b1 Flags: 0x886
    Game.Realm.Sectors.RealmGridViewDescriptions get_RealmGridViewDescriptions();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x60000b2 Flags: 0x881
    void& set_RealmGridViewDescriptions(Game.Realm.Sectors.RealmGridViewDescriptions value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x60000b3 Flags: 0x886
    Content.ContentWrappers.SceneContent`1<...> get_Scene();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x60000b4 Flags: 0x881
    void& set_Scene(Content.ContentWrappers.SceneContent`1<...> value);
    // RVA: 0x925800 VA: 0x180925800 Token: 0x60000b5 Flags: 0x886
    Content.ContentWrappers.NotInstantiateLoadedContent`1<...> get_VolumeProfile();
    // RVA: 0x9273d0 VA: 0x1809273d0 Token: 0x60000b6 Flags: 0x881
    void& set_VolumeProfile(Content.ContentWrappers.NotInstantiateLoadedContent`1<...> value);
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x60000b7 Flags: 0x886
    Content.ContentWrappers.SoundBankContent get_RealmBankContent();
    // RVA: 0x8e1d60 VA: 0x1808e1d60 Token: 0x60000b8 Flags: 0x881
    void& set_RealmBankContent(Content.ContentWrappers.SoundBankContent value);
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x60000b9 Flags: 0x886
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> get_MembersMarkerView();
    // RVA: 0x7aafd0 VA: 0x1807aafd0 Token: 0x60000ba Flags: 0x881
    void& set_MembersMarkerView(Content.ContentWrappers.PooledLoadedComponentContent`1<...> value);
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x60000bb Flags: 0x886
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> get_SectorMarkerView();
    // RVA: 0x9274e0 VA: 0x1809274e0 Token: 0x60000bc Flags: 0x881
    void& set_SectorMarkerView(Content.ContentWrappers.PooledLoadedComponentContent`1<...> value);
    // RVA: 0x7aafc0 VA: 0x1807aafc0 Token: 0x60000bd Flags: 0x886
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> get_LocationMarkerView();
    // RVA: 0x7ab010 VA: 0x1807ab010 Token: 0x60000be Flags: 0x881
    void& set_LocationMarkerView(Content.ContentWrappers.PooledLoadedComponentContent`1<...> value);
    // RVA: 0x8e1bc0 VA: 0x1808e1bc0 Token: 0x60000bf Flags: 0x886
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> get_HomeMarkerView();
    // RVA: 0x8e1d30 VA: 0x1808e1d30 Token: 0x60000c0 Flags: 0x881
    void& set_HomeMarkerView(Content.ContentWrappers.PooledLoadedComponentContent`1<...> value);
    // RVA: 0x8e1ae0 VA: 0x1808e1ae0 Token: 0x60000c1 Flags: 0x886
    Game.Realm.BuySettlement.SettlementNameViewDescription get_SettlementNameViewDescription();
    // RVA: 0x8e1c50 VA: 0x1808e1c50 Token: 0x60000c2 Flags: 0x881
    void& set_SettlementNameViewDescription(Game.Realm.BuySettlement.SettlementNameViewDescription value);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60000c3 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnBeforeSerialize();
    // RVA: 0x4f32bf0 VA: 0x184f32bf0 Token: 0x60000c4 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnAfterDeserialize();
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x60000c5 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30701 Token: 0x2000022
class Game.Realm.TopRealmUiView : UnityEngine.MonoBehaviour {
    Game.Global.UI.GlobalInputHoldView <HoldView>k__BackingField; // 0x20
    UI.GlobalNotificationView <GlobalNotificationView>k__BackingField; // 0x28
    Game.Global.UI.ConfiscationNotificationView <ConfiscationNotificationView>k__BackingField; // 0x30
    Game.Global.Clan.ClanShowdownNotificationView <ClanShowdownNotificationView>k__BackingField; // 0x38
    Game.Global.UI.AppointmentNotificationView <AppointmentResultGlobalNotification>k__BackingField; // 0x40
    UI.TaxPointGlobalNotificationView <TaxPointGlobalNotificationView>k__BackingField; // 0x48
    UI.TaxPointGlobalNotificationView <ConquestTaxPointGlobalNotificationView>k__BackingField; // 0x50
    Game.Realm.UI.TopRealmHudActiveView <HudActiveView>k__BackingField; // 0x58
    Game.Realm.Notifications.Views.RealmSectorConquestNotificationView <RealmSectorNotificationView>k__BackingField; // 0x60
    Game.Realm.Notifications.Views.NewSettlementsUnlockedNotificationView <NewSettlementsNotificationView>k__BackingField; // 0x68
    Game.Global.PlotAlarm.View.PlotAlarmNotificationView <PlotAlarmNotificationView>k__BackingField; // 0x70
    Game.Global.PlotAlarm.View.EvictedAlarmNotificationView <EvictedAlarmNotificationView>k__BackingField; // 0x78
    Game.Global.UI.WinnerNumberNotificationView <WinnerNumberNotificationView>k__BackingField; // 0x80
    Game.Global.UI.WinnersNotificationView <WinnersNotificationView>k__BackingField; // 0x88
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000c6 Flags: 0x886
    Game.Global.UI.GlobalInputHoldView get_HoldView();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60000c7 Flags: 0x881
    void& set_HoldView(Game.Global.UI.GlobalInputHoldView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60000c8 Flags: 0x886
    UI.GlobalNotificationView get_GlobalNotificationView();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60000c9 Flags: 0x881
    void& set_GlobalNotificationView(UI.GlobalNotificationView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60000ca Flags: 0x886
    Game.Global.UI.ConfiscationNotificationView get_ConfiscationNotificationView();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60000cb Flags: 0x881
    void& set_ConfiscationNotificationView(Game.Global.UI.ConfiscationNotificationView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60000cc Flags: 0x886
    Game.Global.Clan.ClanShowdownNotificationView get_ClanShowdownNotificationView();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60000cd Flags: 0x881
    void& set_ClanShowdownNotificationView(Game.Global.Clan.ClanShowdownNotificationView value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60000ce Flags: 0x886
    Game.Global.UI.AppointmentNotificationView get_AppointmentResultGlobalNotification();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x60000cf Flags: 0x881
    void& set_AppointmentResultGlobalNotification(Game.Global.UI.AppointmentNotificationView value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60000d0 Flags: 0x886
    UI.TaxPointGlobalNotificationView get_TaxPointGlobalNotificationView();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x60000d1 Flags: 0x881
    void& set_TaxPointGlobalNotificationView(UI.TaxPointGlobalNotificationView value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x60000d2 Flags: 0x886
    UI.TaxPointGlobalNotificationView get_ConquestTaxPointGlobalNotificationView();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x60000d3 Flags: 0x881
    void& set_ConquestTaxPointGlobalNotificationView(UI.TaxPointGlobalNotificationView value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x60000d4 Flags: 0x886
    Game.Realm.UI.TopRealmHudActiveView get_HudActiveView();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x60000d5 Flags: 0x881
    void& set_HudActiveView(Game.Realm.UI.TopRealmHudActiveView value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x60000d6 Flags: 0x886
    Game.Realm.Notifications.Views.RealmSectorConquestNotificationView get_RealmSectorNotificationView();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x60000d7 Flags: 0x881
    void& set_RealmSectorNotificationView(Game.Realm.Notifications.Views.RealmSectorConquestNotificationView value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x60000d8 Flags: 0x886
    Game.Realm.Notifications.Views.NewSettlementsUnlockedNotificationView get_NewSettlementsNotificationView();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x60000d9 Flags: 0x881
    void& set_NewSettlementsNotificationView(Game.Realm.Notifications.Views.NewSettlementsUnlockedNotificationView value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x60000da Flags: 0x886
    Game.Global.PlotAlarm.View.PlotAlarmNotificationView get_PlotAlarmNotificationView();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x60000db Flags: 0x881
    void& set_PlotAlarmNotificationView(Game.Global.PlotAlarm.View.PlotAlarmNotificationView value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x60000dc Flags: 0x886
    Game.Global.PlotAlarm.View.EvictedAlarmNotificationView get_EvictedAlarmNotificationView();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x60000dd Flags: 0x881
    void& set_EvictedAlarmNotificationView(Game.Global.PlotAlarm.View.EvictedAlarmNotificationView value);
    // RVA: 0x925800 VA: 0x180925800 Token: 0x60000de Flags: 0x886
    Game.Global.UI.WinnerNumberNotificationView get_WinnerNumberNotificationView();
    // RVA: 0x9273d0 VA: 0x1809273d0 Token: 0x60000df Flags: 0x881
    void& set_WinnerNumberNotificationView(Game.Global.UI.WinnerNumberNotificationView value);
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x60000e0 Flags: 0x886
    Game.Global.UI.WinnersNotificationView get_WinnersNotificationView();
    // RVA: 0x8e1d60 VA: 0x1808e1d60 Token: 0x60000e1 Flags: 0x881
    void& set_WinnersNotificationView(Game.Global.UI.WinnersNotificationView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60000e2 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30702 Token: 0x2000023
class Game.Realm.UI.RealmHudActiveView : UnityEngine.MonoBehaviour {
    UnityEngine.GameObject <ClanShowdownIconView>k__BackingField; // 0x20
    UnityEngine.GameObject <HudContainer>k__BackingField; // 0x28
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000e3 Flags: 0x886
    UnityEngine.GameObject get_ClanShowdownIconView();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60000e4 Flags: 0x881
    void& set_ClanShowdownIconView(UnityEngine.GameObject value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60000e5 Flags: 0x886
    UnityEngine.GameObject get_HudContainer();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60000e6 Flags: 0x881
    void& set_HudContainer(UnityEngine.GameObject value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60000e7 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30703 Token: 0x2000024
class Game.Realm.UI.RealmHudActiveViewUpdater : object {
    Game.Realm.UI.RealmHudActiveView _view; // 0x10
    Game.Realm.UI.TopRealmHudActiveView _topView; // 0x18
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x20
    Game.Shared.Models.GlobalNotificationModel _globalNotificationModel; // 0x28
    Framework.Core.Now.INow _now; // 0x30
    Game.Global.Checkers.ScreenOpenChecker _screensToHideHudChecker; // 0x38
    Game.Global.Checkers.ScreenOpenChecker _screensToHideNotificationChecker; // 0x40
    // RVA: 0x4f31c70 VA: 0x184f31c70 Token: 0x60000e8 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.UI.RealmHudActiveView view, Game.Realm.UI.TopRealmHudActiveView topView);
    // RVA: 0x4f31b10 VA: 0x184f31b10 Token: 0x60000e9 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30704 Token: 0x2000025
class Game.Realm.UI.TopRealmHudActiveView : UnityEngine.MonoBehaviour {
    UnityEngine.GameObject <GlobalNotifications>k__BackingField; // 0x20
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60000ea Flags: 0x886
    UnityEngine.GameObject get_GlobalNotifications();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60000eb Flags: 0x881
    void& set_GlobalNotifications(UnityEngine.GameObject value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60000ec Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30705 Token: 0x2000026
class Game.Realm.Tutorial.RealmTutorialUpdater : object {
    Game.Global.GlobalModel _globalModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Network.Connection.IRoomConnection _regionUserConnection; // 0x20
    Game.Common.GlobalScreenContent _globalScreenContent; // 0x28
    Game.Global.UI.Quests.QuestTutorialView _questTutorialView; // 0x30
    Game.Global.Localization.GlobalLocalizationKeys _globalLocalizationKeys; // 0x38
    Core.IRegisterDisposable _registerDisposable; // 0x40
    Core.Updater.IUpdater[] _updaters; // 0x48
    bool& _isInitialized; // 0x50
    // RVA: 0x947840 VA: 0x180947840 Token: 0x60000ed Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Network.Connection.IRoomConnection regionUserConnection, Game.Common.GlobalScreenContent globalScreenContent, Game.Global.UI.Quests.QuestTutorialView questTutorialView, Game.Global.Localization.GlobalLocalizationKeys globalLocalizationKeys, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f42840 VA: 0x184f42840 Token: 0x60000ee Flags: 0x1e6
    void& Update();
    // RVA: 0x4f42350 VA: 0x184f42350 Token: 0x60000ef Flags: 0x81
    void& InitializeStep();
}

// TypeDefIndex: 30706 Token: 0x2000027
class Game.Realm.Tutorial.RealmTutorialViewUpdater : object {
    Game.Global.Tutorial.TutorialModel _tutorialModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x20
    Game.Global.Tutorial.TutorialStepViewDescriptions _tutorialStepViewDescriptions; // 0x28
    Game.Global.UI.Quests.QuestTutorialView _questView; // 0x30
    Location _hubSelection; // 0x38
    Location _citySelection; // 0x40
    Models.References.TutorialStepDescription _tutorialStep; // 0x48
    Game.Global.Achievement.AchievementViewDescriptions _achievementViewDescriptions; // 0x50
    // RVA: 0x4f42e70 VA: 0x184f42e70 Token: 0x60000f0 Flags: 0x1886
    void& .ctor(Game.Global.Tutorial.TutorialModel tutorialModel, Game.Shared.Models.GlobalUISoundModel uiSoundModel, Game.Realm.RealmModel realmModel, Game.Common.GlobalScreenContent globalScreenContent, Game.Global.UI.Quests.QuestTutorialView questView, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f42cf0 VA: 0x184f42cf0 Token: 0x60000f1 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f428a0 VA: 0x184f428a0 Token: 0x60000f2 Flags: 0x81
    void& HideQuest();
    // RVA: 0x4f42970 VA: 0x184f42970 Token: 0x60000f3 Flags: 0x81
    void& UpdateAttentionView(Models.References.TutorialStepDescription tutorialStep);
    // RVA: 0x4f428e0 VA: 0x184f428e0 Token: 0x60000f4 Flags: 0x81
    void& SetAttentionView(Game.Realm.Map.Selection.RealmSelection selection, Models.References.TutorialStepDescription tutorialStep);
    // RVA: 0x4f42860 VA: 0x184f42860 Token: 0x60000f5 Flags: 0x81
    void& ClearAttentionView();
    // RVA: 0x4f429f0 VA: 0x184f429f0 Token: 0x60000f6 Flags: 0x81
    void& UpdateTutorialQuestView(Models.References.TutorialStepDescription tutorialStep);
}

// TypeDefIndex: 30707 Token: 0x2000028
class Game.Realm.StreamerMode.RealmStreamerModeRules : object {
    // RVA: 0x4f42200 VA: 0x184f42200 Token: 0x60000f7 Flags: 0x96
    bool& ShouldHideRealmSelectionInfo(Game.Global.Settings.GameSettingsModel settings, Game.Global.StreamerMode.StreamerModeModel streamerModeModel, Game.Realm.RealmModel realmModel);
}

// TypeDefIndex: 30708 Token: 0x2000029
class Game.Realm.StreamerMode.StreamerModeRealmUpdater : object {
    Game.Shared.Models.Screens.IScreenModel[] _fullScreenDialogs; // 0x10
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x18
    // RVA: 0x4f43b70 VA: 0x184f43b70 Token: 0x60000f8 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f43b40 VA: 0x184f43b40 Token: 0x60000f9 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f43a00 VA: 0x184f43a00 Token: 0x60000fa Flags: 0x81
    bool& IsAnyFullScreenDialogShownAndNotClosing();
    // RVA: 0xb92db0 VA: 0x180b92db0 Token: 0x60000fb Flags: 0x81
    void& <.ctor>b__2_0();
}

// TypeDefIndex: 30709 Token: 0x200002b
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`1<...> <>9__1_1; // 0x8
    // RVA: 0x4f44e10 VA: 0x184f44e10 Token: 0x60000fe Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60000ff Flags: 0x1886
    void& .ctor();
    // RVA: 0x7ec9f0 VA: 0x1807ec9f0 Token: 0x6000100 Flags: 0x83
    bool& <.ctor>b__1_1();
}

// TypeDefIndex: 30710 Token: 0x200002c
class .<>c__DisplayClass1_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    Framework.Core.Now.INow now; // 0x18
    Inputs.InputHandlersManager inputHandlersManager; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000101 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f44920 VA: 0x184f44920 Token: 0x6000102 Flags: 0x83
    int& <.ctor>b__0();
}

// TypeDefIndex: 30711 Token: 0x200002d
class .<>c__DisplayClass1_1 : object {
    Inputs.IInputHandler handler; // 0x10
    System.IDisposable disposableContent; // 0x18
    <>c__DisplayClass1_0 CS$<>8__locals1; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000103 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f44bc0 VA: 0x184f44bc0 Token: 0x6000104 Flags: 0x83
    void& <.ctor>b__2();
}

// TypeDefIndex: 30712 Token: 0x200002a
class Game.Realm.SkinCenter.RealmSkinCenterDialogUpdater : object {
    System.Collections.Generic.List`1<...> _updaters; // 0x10
    // RVA: 0x4f3fac0 VA: 0x184f3fac0 Token: 0x60000fc Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent screenContent, Game.Common.GlobalScreenContent globalScreenContent, UnityEngine.Transform dialogContainer, UnityEngine.Transform topDialogContainer, Network.Connections.IRoomConnections roomConnections, GameStates.RoomConnectionInfo regionUserConnectionInfo, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Framework.Core.Now.INow now, Core.Pool.UpdaterPool updaterPool, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x9e52a0 VA: 0x1809e52a0 Token: 0x60000fd Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30713 Token: 0x200002e
class Game.Realm.SettlementBuilding.RealmBuildingsMarkerView : UnityEngine.MonoBehaviour {
    int& _BaseMap; // 0x0
    int& _BaseColor; // 0x4
    UnityEngine.MeshRenderer _renderer; // 0x20
    UI.ColorStyleViewDescription _style; // 0x28
    Utils.TweenAnimation.TweenGroup <DetailAnimation>k__BackingField; // 0x30
    System.Nullable`1<...>& _burned; // 0x38
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000105 Flags: 0x886
    Utils.TweenAnimation.TweenGroup get_DetailAnimation();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000106 Flags: 0x881
    void& set_DetailAnimation(Utils.TweenAnimation.TweenGroup value);
    // RVA: 0x4f2d950 VA: 0x184f2d950 Token: 0x6000107 Flags: 0x86
    void& SetIcon(UnityEngine.Texture icon);
    // RVA: 0x4f2d800 VA: 0x184f2d800 Token: 0x6000108 Flags: 0x86
    void& SetBurned(bool& burned);
    // RVA: 0x4f2d790 VA: 0x184f2d790 Token: 0x6000109 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600010a Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f2d9e0 VA: 0x184f2d9e0 Token: 0x600010b Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 30714 Token: 0x200002f
class Game.Realm.Sectors.HexSides : int& {
    int& value__; // 0x10
    Game.Realm.Sectors.HexSides& TopRight; // 0x0
    Game.Realm.Sectors.HexSides& Right; // 0x0
    Game.Realm.Sectors.HexSides& BottomRight; // 0x0
    Game.Realm.Sectors.HexSides& BottomLeft; // 0x0
    Game.Realm.Sectors.HexSides& Left; // 0x0
    Game.Realm.Sectors.HexSides& TopLeft; // 0x0
}

// TypeDefIndex: 30715 Token: 0x2000030
class Game.Realm.Sectors.RealmCellViewModel : object {
    Models.References.SettlementDescription Description; // 0x10
    UnityEngine.Color& Color; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600010c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30716 Token: 0x2000031
class Game.Realm.Sectors.RealmAdditionalSelectionUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmAdditionalSelection _view; // 0x18
    Game.Realm.Sectors.RealmGridView _gridView; // 0x20
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x28
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x30
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x38
    System.Nullable`1<...>& _isSelected; // 0x40
    System.Nullable`1<...>& _isHovered; // 0x42
    float& _normalizedDistance; // 0x44
    // RVA: 0x4f2d250 VA: 0x184f2d250 Token: 0x600010d Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmAdditionalSelection view, Game.Realm.Sectors.RealmGridView gridView, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions);
    // RVA: 0x4f2cf20 VA: 0x184f2cf20 Token: 0x600010e Flags: 0x1e6
    void& Update();
    // RVA: 0x4f2cd60 VA: 0x184f2cd60 Token: 0x600010f Flags: 0x81
    bool& IsSelectionSelected(Game.Realm.Map.Selection.RealmSelection selection);
}

// TypeDefIndex: 30717 Token: 0x2000032
class Game.Realm.Sectors.RealmBuildingCellsUpdater : object {
    // RVA: 0x4f2d390 VA: 0x184f2d390 Token: 0x6000110 Flags: 0x1886
    void& .ctor(Game.Realm.Sectors.RealmGridView realmGridView, Game.Realm.RealmScreenContent content);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000111 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30718 Token: 0x2000033
class Game.Realm.Sectors.RealmBuildingsSizeByZoomUpdater : object {
    System.Collections.Generic.List`1<...> _buildings; // 0x10
    Game.Realm.Detail.RealmDetailModel _detailModel; // 0x18
    bool& _isDetailDistance; // 0x20
    // RVA: 0x4f2dbd0 VA: 0x184f2dbd0 Token: 0x6000112 Flags: 0x1886
    void& .ctor(Game.Realm.Detail.RealmDetailModel detailModel, System.Collections.Generic.List`1<...> buildings);
    // RVA: 0x4f2da60 VA: 0x184f2da60 Token: 0x6000113 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30719 Token: 0x2000034
class Game.Realm.Sectors.RealmBurningCellsUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f2e050 VA: 0x184f2e050 Token: 0x6000114 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView view, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions);
    // RVA: 0x4f2e000 VA: 0x184f2e000 Token: 0x6000115 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30720 Token: 0x2000035
class Game.Realm.Sectors.RealmBurningCellsViewUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmBurnCellsView _view; // 0x18
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x20
    bool& _isUpdated; // 0x28
    float& _normalizedDistance; // 0x2c
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x6000116 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmBurnCellsView view, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions);
    // RVA: 0x4f2e160 VA: 0x184f2e160 Token: 0x6000117 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30721 Token: 0x2000036
class Game.Realm.Sectors.RealmDottedLineViewUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x18
    Game.Realm.Sectors.RealmDottedLineView _view; // 0x20
    Models.References.Realm.SectorDescription _sectorDescription1; // 0x28
    Models.References.Realm.SectorDescription _sectorDescription2; // 0x30
    // RVA: 0x4f2f7b0 VA: 0x184f2f7b0 Token: 0x6000118 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions, Game.Realm.Sectors.RealmDottedLineView view);
    // RVA: 0x4f2f500 VA: 0x184f2f500 Token: 0x6000119 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30722 Token: 0x2000037
class Game.Realm.Sectors.RealmNearestCameraSectorModelUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmGridView _realmGridView; // 0x18
    UnityEngine.Camera _camera; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x600011a Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView realmGridView, UnityEngine.Camera camera);
    // RVA: 0x4f32500 VA: 0x184f32500 Token: 0x600011b Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30723 Token: 0x2000038
class Game.Realm.Sectors.RealmPopulationDetailAnimationUpdater : object {
    int& _BaseColor; // 0x0
    Game.Realm.Detail.RealmDetailModel _detailModel; // 0x10
    UnityEngine.Material _defaultPopulationMaterial; // 0x18
    UnityEngine.Material _selfPopulationMaterial; // 0x20
    UnityEngine.AnimationCurve _detailAlphaAnimation; // 0x28
    Game.Realm.Sectors.RealmGridView _realmSectorsView; // 0x30
    float& _maxProgress; // 0x38
    float& _progress; // 0x3c
    UnityEngine.Color& _selfPopulationColor; // 0x40
    UnityEngine.Color& _defaultPopulationColor; // 0x50
    // RVA: 0x4f32a50 VA: 0x184f32a50 Token: 0x600011c Flags: 0x1886
    void& .ctor(Game.Realm.Detail.RealmDetailModel detailModel, UnityEngine.Material defaultPopulationMaterial, UnityEngine.Material selfPopulationMaterial, UnityEngine.AnimationCurve detailAlphaAnimation, Game.Realm.Sectors.RealmGridView realmSectorsView);
    // RVA: 0x4f32930 VA: 0x184f32930 Token: 0x600011d Flags: 0x1e6
    void& Update();
    // RVA: 0x4f32710 VA: 0x184f32710 Token: 0x600011e Flags: 0x81
    void& SetByProgress(float& progress);
    // RVA: 0x4f32a00 VA: 0x184f32a00 Token: 0x600011f Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 30724 Token: 0x2000039
class Game.Realm.Sectors.RealmSectorCenterUpdater : object {
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Models.References.Realm.SectorDescription _sectorDescription; // 0x20
    Game.Realm.Sectors.RealmSectorCenterView _cellsView; // 0x28
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x30
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x38
    bool& _hasUnlockAnimation; // 0x40
    Game.Global.RealmInfoModel _realmInfoModel; // 0x48
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x50
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x58
    bool& _isUpdated; // 0x60
    bool& _isConquestSector; // 0x61
    bool& _isHovered; // 0x62
    UnityEngine.Color& _cellsColor; // 0x64
    bool& _isBurned; // 0x74
    bool& _hasAnyOwners; // 0x75
    // RVA: 0x4f3b9e0 VA: 0x184f3b9e0 Token: 0x6000120 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmSectorCenterView cellsView, Models.References.Realm.SectorDescription description, bool& isBurned, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions);
    // RVA: 0x4f3b7a0 VA: 0x184f3b7a0 Token: 0x6000121 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f3b2f0 VA: 0x184f3b2f0 Token: 0x6000122 Flags: 0x81
    void& GetOutlineParams(float outlineWidth, UnityEngine.Color outlineColor, UnityEngine.Color cellsColor, bool isHovered, bool isSelected);
    // RVA: 0x4f3b750 VA: 0x184f3b750 Token: 0x6000123 Flags: 0x81
    void& UpdateScrollSound(bool& isHovered);
}

// TypeDefIndex: 30725 Token: 0x200003a
class Game.Realm.Sectors.RealmSectorRoadViewUpdater : object {
    Game.Global.RealmInfoModel _realmInfoModel; // 0x10
    Game.Realm.Detail.RealmDetailModel _realmDetailModel; // 0x18
    Game.Realm.Sectors.RealmSectorRoadView _view; // 0x20
    Models.References.Realm.SectorDescription _fromSectorDescription; // 0x28
    Models.References.Realm.SectorDescription _toSectorDescription; // 0x30
    // RVA: 0x4f3bc60 VA: 0x184f3bc60 Token: 0x6000124 Flags: 0x1886
    void& .ctor(Game.Global.RealmInfoModel realmInfoModel, Game.Realm.Detail.RealmDetailModel realmDetailModel, Game.Realm.Sectors.RealmSectorRoadView view);
    // RVA: 0x4f3bb50 VA: 0x184f3bb50 Token: 0x6000125 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30726 Token: 0x200003b
class Game.Realm.Sectors.RealmSectorSettlementCellsUpdater : object {
    Models.References.Realm.SectorDescription _sectorDescription; // 0x10
    Game.Realm.Sectors.RealmCellsView _sectorView; // 0x18
    UnityEngine.Material _defaultPopulationMaterial; // 0x20
    UnityEngine.Material _selfPopulationMaterial; // 0x28
    Game.Global.IRealmInfoSourceModel _realmInfoSourceModel; // 0x30
    Game.Global.RealmInfoModel _realmInfoModel; // 0x38
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x40
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x48
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x50
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x58
    bool& _isInitialized; // 0x60
    bool& _isStreamerMode; // 0x61
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x64
    int& _settlementsCount; // 0x68
    // RVA: 0x4f3c070 VA: 0x184f3c070 Token: 0x6000126 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Models.References.Realm.SectorDescription sectorDescription, Game.Realm.Sectors.RealmCellsView sectorView, UnityEngine.Material defaultPopulationMaterial, UnityEngine.Material selfPopulationMaterial);
    // RVA: 0x4f3bdd0 VA: 0x184f3bdd0 Token: 0x6000127 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30727 Token: 0x200003c
class Game.Realm.Sectors.RealmSectorSettlementsUpdater : object {
    Models.References.Realm.SectorDescription _sectorDescription; // 0x10
    Game.Realm.Sectors.RealmCellsView _sectorView; // 0x18
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x20
    bool& _isUpdated; // 0x24
    // RVA: 0x4f3c4d0 VA: 0x184f3c4d0 Token: 0x6000128 Flags: 0x1886
    void& .ctor(Models.References.Realm.SectorDescription sectorDescription, Game.Realm.Sectors.RealmCellsView sectorView, Models.Models.Realm.RealmVersion& realmVersion);
    // RVA: 0x4f3c300 VA: 0x184f3c300 Token: 0x6000129 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30728 Token: 0x200003d
class Game.Realm.Sectors.RealmSectorUpdater : object {
    Game.Global.SettlementOwnersModel _settlementOwnersModel; // 0x10
    Game.Global.RealmInfoModel _realmInfoModel; // 0x18
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x20
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x28
    Game.Realm.RealmModel _realmModel; // 0x30
    Models.References.Realm.SectorDescription _sectorDescription; // 0x38
    Game.Realm.Sectors.RealmCellsView _cellsView; // 0x40
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x48
    Game.Realm.Sectors.RealmCellViewModel[] _cachedColors; // 0x50
    Game.Global.IRealmInfoSourceModel _realmInfoSourceModel; // 0x58
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x60
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x68
    int& _playerOwnedSettlementsAmount; // 0x70
    bool& _canBuySettlement; // 0x74
    bool& _isUpdated; // 0x75
    bool& _isStreamerMode; // 0x76
    bool& _isHovered; // 0x77
    float& _normalizedDistance; // 0x78
    // RVA: 0x4f3d5f0 VA: 0x184f3d5f0 Token: 0x600012a Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Models.References.Realm.SectorDescription sectorDescription, Game.Realm.Sectors.RealmCellsView cellsView, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f3cd50 VA: 0x184f3cd50 Token: 0x600012b Flags: 0x81
    void& OnChanged();
    // RVA: 0x4f3ce20 VA: 0x184f3ce20 Token: 0x600012c Flags: 0x1e6
    void& Update();
    // RVA: 0x4f3cbd0 VA: 0x184f3cbd0 Token: 0x600012d Flags: 0x81
    Game.Realm.Sectors.RealmCellViewModel[] GetSettlementColors();
    // RVA: 0x4f3ca10 VA: 0x184f3ca10 Token: 0x600012e Flags: 0x81
    UnityEngine.Color& GetSettlementColor(Models.References.SettlementDescription settlement);
    // RVA: 0x4f3c8d0 VA: 0x184f3c8d0 Token: 0x600012f Flags: 0x81
    UnityEngine.Color& GetSettlementColorNoAlpha(Models.References.SettlementDescription settlement);
    // RVA: 0x4f3c5e0 VA: 0x184f3c5e0 Token: 0x6000130 Flags: 0x81
    void& GetOutlineParams(float outlineWidth, UnityEngine.Color outlineColor, bool isHovered, bool isSelected, bool isSelectedByCamera);
    // RVA: 0x4f3c530 VA: 0x184f3c530 Token: 0x6000131 Flags: 0x81
    void& GetCellParams(float edgeWidth, UnityEngine.Color edgeColor);
    // RVA: 0x4f3cdd0 VA: 0x184f3cdd0 Token: 0x6000132 Flags: 0x81
    void& UpdateScrollSound(bool& isHovered);
    // RVA: 0x4f3cd60 VA: 0x184f3cd60 Token: 0x6000133 Flags: 0x81
    void& <.ctor>b__18_0();
}

// TypeDefIndex: 30729 Token: 0x200003f
class .<>c__DisplayClass1_0 : object {
    UnityEngine.Material defaultPopulationMaterial; // 0x10
    UnityEngine.Material selfPopulationMaterial; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000136 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f44aa0 VA: 0x184f44aa0 Token: 0x6000137 Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30730 Token: 0x200003e
class Game.Realm.Sectors.RealmSectorsUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f3da50 VA: 0x184f3da50 Token: 0x6000134 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView realmGridView, Game.Common.GlobalScreenContent globalScreenContent, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f3da00 VA: 0x184f3da00 Token: 0x6000135 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30731 Token: 0x2000040
class Game.Realm.Sectors.RealmSelectionCellUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmGridView _view; // 0x18
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x20
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x28
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x30
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x38
    Game.Realm.Map.Selection.RealmSelection _hoverSelection; // 0x40
    // RVA: 0x4f3fa00 VA: 0x184f3fa00 Token: 0x6000138 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView view, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions);
    // RVA: 0x4f3f820 VA: 0x184f3f820 Token: 0x6000139 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f3f690 VA: 0x184f3f690 Token: 0x600013a Flags: 0x81
    void& UpdateSelection(Game.Realm.Map.Selection.RealmSelection visibleSelection);
    // RVA: 0x4f3f3d0 VA: 0x184f3f3d0 Token: 0x600013b Flags: 0x81
    void& UpdateHover(Game.Realm.Map.Selection.RealmSelection visibleSelection);
    // RVA: 0x4f3f1e0 VA: 0x184f3f1e0 Token: 0x600013c Flags: 0x81
    bool& TryGetSelectionPosition(Game.Realm.Map.Selection.RealmSelection selection, UnityEngine.Vector3 position);
    // RVA: 0x4f3f620 VA: 0x184f3f620 Token: 0x600013d Flags: 0x81
    void& UpdateScrollSound(Game.Realm.Map.Selection.RealmSelection selection);
}

// TypeDefIndex: 30732 Token: 0x2000041
class Game.Realm.Sectors.RealmAdditionalSelection : object {
    Game.Realm.Sectors.RealmSelectionCellView Selection; // 0x10
    UnityEngine.Vector2Int& WorldCoords; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600013e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30733 Token: 0x2000042
class Game.Realm.Sectors.RealmBuildingCell : object {
    UnityEngine.Vector2Int& WorldCoords; // 0x10
    Game.Realm.SettlementBuilding.RealmBuildingsMarkerView Building; // 0x18
    bool& IsBurned; // 0x20
    int[] Verticles; // 0x28
    Core.IdentifiedProperty`1<...> Description; // 0x30
    // RVA: 0x4f2d310 VA: 0x184f2d310 Token: 0x600013f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30734 Token: 0x2000043
class Game.Realm.Sectors.RealmBurnCellsView : UnityEngine.MonoBehaviour {
    UnityEngine.MeshFilter <MeshFilter>k__BackingField; // 0x20
    UnityEngine.MeshRenderer <MeshRenderer>k__BackingField; // 0x28
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000140 Flags: 0x886
    UnityEngine.MeshFilter get_MeshFilter();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000141 Flags: 0x881
    void& set_MeshFilter(UnityEngine.MeshFilter value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000142 Flags: 0x886
    UnityEngine.MeshRenderer get_MeshRenderer();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000143 Flags: 0x881
    void& set_MeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x4f2df10 VA: 0x184f2df10 Token: 0x6000144 Flags: 0x86
    void& UpdateOutline(float& outlineWidth, UnityEngine.Color& outlineColor);
    // RVA: 0x4f2ddd0 VA: 0x184f2ddd0 Token: 0x6000145 Flags: 0x86
    void& UpdateCells(float& edgeWidth, UnityEngine.Color& edgeColor, UnityEngine.Color& cellsColor);
    // RVA: 0x4f2dd60 VA: 0x184f2dd60 Token: 0x6000146 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000147 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30735 Token: 0x2000044
class Game.Realm.Sectors.RealmCell : object {
    UnityEngine.Vector2Int& WorldCoords; // 0x10
    UnityEngine.Vector3& WorldPosition; // 0x18
    int[] Verticles; // 0x28
    int& SettlementIndex; // 0x30
    Game.Realm.Sectors.RealmCellView RealmCellView; // 0x38
    Game.Realm.Sectors.RealmPopulationView RealmPopulationView; // 0x40
    bool& IsBurned; // 0x48
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000148 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30736 Token: 0x2000045
class Game.Realm.Sectors.RealmCellView : UnityEngine.MonoBehaviour {
    TMPro.TextMeshProUGUI TextView; // 0x20
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000149 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30737 Token: 0x2000046
class Game.Realm.Sectors.RealmCellsView : UnityEngine.MonoBehaviour {
    Core.IdentifiedProperty`1<...> <Sector>k__BackingField; // 0x20
    UnityEngine.MeshFilter <MeshFilter>k__BackingField; // 0x28
    UnityEngine.MeshRenderer <MeshRenderer>k__BackingField; // 0x30
    UnityEngine.MeshRenderer <SelectionMeshRenderer>k__BackingField; // 0x38
    UnityEngine.Mesh <OriginalMesh>k__BackingField; // 0x40
    System.Collections.Generic.List`1<...> <Cells>k__BackingField; // 0x48
    System.Collections.Generic.List`1<...> <BuildingCells>k__BackingField; // 0x50
    Game.Realm.Sectors.RealmMapCanvas <DetailCanvas>k__BackingField; // 0x58
    UnityEngine.GameObject <PopulationContainer>k__BackingField; // 0x60
    bool& <IsBurned>k__BackingField; // 0x68
    System.Collections.Generic.Dictionary`2<...> _buildingsByWorldCoords; // 0x70
    System.Collections.Generic.Dictionary`2<...> _cellsByWorldCoords; // 0x78
    UnityEngine.Material _copyMaterial; // 0x80
    UnityEngine.Mesh _copyMesh; // 0x88
    System.Nullable`1<...>& _selectionEnabled; // 0x90
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600014a Flags: 0x886
    Core.IdentifiedProperty`1<...> get_Sector();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x600014b Flags: 0x881
    void& set_Sector(Core.IdentifiedProperty`1<...> value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600014c Flags: 0x886
    UnityEngine.MeshFilter get_MeshFilter();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600014d Flags: 0x881
    void& set_MeshFilter(UnityEngine.MeshFilter value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x600014e Flags: 0x886
    UnityEngine.MeshRenderer get_MeshRenderer();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x600014f Flags: 0x881
    void& set_MeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000150 Flags: 0x886
    UnityEngine.MeshRenderer get_SelectionMeshRenderer();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000151 Flags: 0x881
    void& set_SelectionMeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000152 Flags: 0x886
    UnityEngine.Mesh get_OriginalMesh();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000153 Flags: 0x881
    void& set_OriginalMesh(UnityEngine.Mesh value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000154 Flags: 0x886
    System.Collections.Generic.List`1<...> get_Cells();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x6000155 Flags: 0x881
    void& set_Cells(System.Collections.Generic.List`1<...> value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000156 Flags: 0x886
    System.Collections.Generic.List`1<...> get_BuildingCells();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x6000157 Flags: 0x881
    void& set_BuildingCells(System.Collections.Generic.List`1<...> value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000158 Flags: 0x886
    Game.Realm.Sectors.RealmMapCanvas get_DetailCanvas();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000159 Flags: 0x881
    void& set_DetailCanvas(Game.Realm.Sectors.RealmMapCanvas value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x600015a Flags: 0x886
    UnityEngine.GameObject get_PopulationContainer();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x600015b Flags: 0x881
    void& set_PopulationContainer(UnityEngine.GameObject value);
    // RVA: 0x9bd930 VA: 0x1809bd930 Token: 0x600015c Flags: 0x886
    bool& get_IsBurned();
    // RVA: 0x9bd960 VA: 0x1809bd960 Token: 0x600015d Flags: 0x881
    void& set_IsBurned(bool& value);
    // RVA: 0x4f2e5c0 VA: 0x184f2e5c0 Token: 0x600015e Flags: 0x86
    Game.Realm.Sectors.RealmCell GetCell(Models.References.SettlementDescription settlement);
    // RVA: 0x4f2ef50 VA: 0x184f2ef50 Token: 0x600015f Flags: 0x86
    bool& TryGetCell(UnityEngine.Vector2Int& worldCoords, Game.Realm.Sectors.RealmCell result);
    // RVA: 0x4f2eee0 VA: 0x184f2eee0 Token: 0x6000160 Flags: 0x86
    bool& TryGetBuilding(UnityEngine.Vector2Int& worldCoords, Game.Realm.Sectors.RealmBuildingCell result);
    // RVA: 0x4f2e540 VA: 0x184f2e540 Token: 0x6000161 Flags: 0x86
    UnityEngine.Vector3& GetCellWorldPosition(Models.References.SettlementDescription settlement);
    // RVA: 0x4f2eaf0 VA: 0x184f2eaf0 Token: 0x6000162 Flags: 0x86
    void& SetCellsColors(Game.Realm.Sectors.RealmCellViewModel[] realmCellViewModels, UnityEngine.Color& buildingsColor);
    // RVA: 0x4f2e480 VA: 0x184f2e480 Token: 0x6000163 Flags: 0x86
    void& EnableSelection(bool& enable);
    // RVA: 0x4f2f0b0 VA: 0x184f2f0b0 Token: 0x6000164 Flags: 0x86
    void& UpdateOutline(float& outlineWidth, UnityEngine.Color& outlineColor);
    // RVA: 0x4f2efc0 VA: 0x184f2efc0 Token: 0x6000165 Flags: 0x86
    void& UpdateCells(float& edgeWidth, UnityEngine.Color& edgeColor);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000166 Flags: 0x1e6
    void& OnBeforeSerialize();
    // RVA: 0x4f2e730 VA: 0x184f2e730 Token: 0x6000167 Flags: 0x1e6
    void& OnAfterDeserialize();
    // RVA: 0x4f2e620 VA: 0x184f2e620 Token: 0x6000168 Flags: 0x81
    UnityEngine.Mesh GetCopyMesh();
    // RVA: 0x4f2ea00 VA: 0x184f2ea00 Token: 0x6000169 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x4f2f230 VA: 0x184f2f230 Token: 0x600016a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30738 Token: 0x2000047
class Game.Realm.Sectors.RealmDottedLineView : UnityEngine.MonoBehaviour {
    int& <Sector1>k__BackingField; // 0x20
    int& <Sector2>k__BackingField; // 0x24
    UnityEngine.MeshRenderer <DotsRenderer>k__BackingField; // 0x28
    UnityEngine.MeshRenderer <SpacesRenderer>k__BackingField; // 0x30
    UnityEngine.Material <UnselectedMaterial>k__BackingField; // 0x38
    UnityEngine.Material <SelectedMaterial>k__BackingField; // 0x40
    UnityEngine.Material _unselectedMaterial; // 0x48
    UnityEngine.Material _selectedMaterial; // 0x50
    System.Nullable`1<...>& _isSelected; // 0x58
    // RVA: 0x7e8cd0 VA: 0x1807e8cd0 Token: 0x600016b Flags: 0x886
    int& get_Sector1();
    // RVA: 0x837df0 VA: 0x180837df0 Token: 0x600016c Flags: 0x881
    void& set_Sector1(int& value);
    // RVA: 0x83bc70 VA: 0x18083bc70 Token: 0x600016d Flags: 0x886
    int& get_Sector2();
    // RVA: 0x83bc80 VA: 0x18083bc80 Token: 0x600016e Flags: 0x881
    void& set_Sector2(int& value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600016f Flags: 0x886
    UnityEngine.MeshRenderer get_DotsRenderer();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000170 Flags: 0x881
    void& set_DotsRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000171 Flags: 0x886
    UnityEngine.MeshRenderer get_SpacesRenderer();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000172 Flags: 0x881
    void& set_SpacesRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000173 Flags: 0x886
    UnityEngine.Material get_UnselectedMaterial();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000174 Flags: 0x881
    void& set_UnselectedMaterial(UnityEngine.Material value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000175 Flags: 0x886
    UnityEngine.Material get_SelectedMaterial();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000176 Flags: 0x881
    void& set_SelectedMaterial(UnityEngine.Material value);
    // RVA: 0x4f2f9b0 VA: 0x184f2f9b0 Token: 0x6000177 Flags: 0x86
    void& UpdateSector(float& outlineWidth, UnityEngine.Color& outlineColor, bool& selected);
    // RVA: 0x4f2f920 VA: 0x184f2f920 Token: 0x6000178 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000179 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30739 Token: 0x2000048
class Game.Realm.Sectors.RealmGridView : UnityEngine.MonoBehaviour {
    Game.Realm.Sectors.RealmSelectionCellView <RealmSelectionCellView>k__BackingField; // 0x20
    Game.Realm.Sectors.RealmSelectionCellView <RealmHoverCellView>k__BackingField; // 0x28
    System.Collections.Generic.List`1<...> <RealmSectorViews>k__BackingField; // 0x30
    System.Collections.Generic.List`1<...> <RealmDottedLineViews>k__BackingField; // 0x38
    Game.Realm.Sectors.RealmBurnCellsView <BurnView>k__BackingField; // 0x40
    System.Collections.Generic.List`1<...> <AdditionalSelectionViews>k__BackingField; // 0x48
    UnityEngine.Transform <AlwaysVisibleCanvas>k__BackingField; // 0x50
    System.Collections.Generic.List`1<...> <Roads>k__BackingField; // 0x58
    float& <RightOffsetNormalized>k__BackingField; // 0x60
    System.Collections.Generic.List`1<...> <RealmLocations>k__BackingField; // 0x68
    System.Collections.Generic.List`1<...> <SectorCenterViews>k__BackingField; // 0x70
    System.Collections.Generic.List`1<...> <WorldCells>k__BackingField; // 0x78
    System.Collections.Generic.Dictionary`2<...> _worldZones; // 0x80
    System.Collections.Generic.Dictionary`2<...> _realmLocationViews; // 0x88
    System.Collections.Generic.Dictionary`2<...> _sectorCenterLocationViews; // 0x90
    System.Collections.Generic.Dictionary`2<...> _realmSectorViewsByDescription; // 0x98
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600017a Flags: 0x886
    Game.Realm.Sectors.RealmSelectionCellView get_RealmSelectionCellView();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x600017b Flags: 0x881
    void& set_RealmSelectionCellView(Game.Realm.Sectors.RealmSelectionCellView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600017c Flags: 0x886
    Game.Realm.Sectors.RealmSelectionCellView get_RealmHoverCellView();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600017d Flags: 0x881
    void& set_RealmHoverCellView(Game.Realm.Sectors.RealmSelectionCellView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x600017e Flags: 0x886
    System.Collections.Generic.List`1<...> get_RealmSectorViews();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x600017f Flags: 0x881
    void& set_RealmSectorViews(System.Collections.Generic.List`1<...> value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000180 Flags: 0x886
    System.Collections.Generic.List`1<...> get_RealmDottedLineViews();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000181 Flags: 0x881
    void& set_RealmDottedLineViews(System.Collections.Generic.List`1<...> value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000182 Flags: 0x886
    Game.Realm.Sectors.RealmBurnCellsView get_BurnView();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000183 Flags: 0x881
    void& set_BurnView(Game.Realm.Sectors.RealmBurnCellsView value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000184 Flags: 0x886
    System.Collections.Generic.List`1<...> get_AdditionalSelectionViews();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x6000185 Flags: 0x881
    void& set_AdditionalSelectionViews(System.Collections.Generic.List`1<...> value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000186 Flags: 0x886
    UnityEngine.Transform get_AlwaysVisibleCanvas();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x6000187 Flags: 0x881
    void& set_AlwaysVisibleCanvas(UnityEngine.Transform value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000188 Flags: 0x886
    System.Collections.Generic.List`1<...> get_Roads();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000189 Flags: 0x881
    void& set_Roads(System.Collections.Generic.List`1<...> value);
    // RVA: 0x900870 VA: 0x180900870 Token: 0x600018a Flags: 0x886
    float& get_RightOffsetNormalized();
    // RVA: 0x900900 VA: 0x180900900 Token: 0x600018b Flags: 0x881
    void& set_RightOffsetNormalized(float& value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x600018c Flags: 0x886
    System.Collections.Generic.List`1<...> get_RealmLocations();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x600018d Flags: 0x881
    void& set_RealmLocations(System.Collections.Generic.List`1<...> value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x600018e Flags: 0x886
    System.Collections.Generic.List`1<...> get_SectorCenterViews();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x600018f Flags: 0x881
    void& set_SectorCenterViews(System.Collections.Generic.List`1<...> value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000190 Flags: 0x886
    System.Collections.Generic.List`1<...> get_WorldCells();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x6000191 Flags: 0x881
    void& set_WorldCells(System.Collections.Generic.List`1<...> value);
    // RVA: 0x4f31ac0 VA: 0x184f31ac0 Token: 0x6000192 Flags: 0x881
    Framework.Replication.Enum.ReadOnlyEnum`1<...> get_SectorDescriptionsEnum();
    // RVA: 0x4f30110 VA: 0x184f30110 Token: 0x6000193 Flags: 0x86
    Game.Realm.Sectors.RealmCellsView GetSector(Models.References.Realm.SectorDescription description);
    // RVA: 0x4f31190 VA: 0x184f31190 Token: 0x6000194 Flags: 0x86
    bool& TryGetSector(Models.References.Realm.SectorDescription description, Game.Realm.Sectors.RealmCellsView view);
    // RVA: 0x4f300b0 VA: 0x184f300b0 Token: 0x6000195 Flags: 0x86
    Game.Realm.Sectors.RealmSectorCenterView GetSectorCenter(Models.References.Realm.SectorDescription description);
    // RVA: 0x4f31120 VA: 0x184f31120 Token: 0x6000196 Flags: 0x86
    bool& TryGetSectorCenter(Models.References.Realm.SectorDescription description, Game.Realm.Sectors.RealmSectorCenterView view);
    // RVA: 0x4f2fc90 VA: 0x184f2fc90 Token: 0x6000197 Flags: 0x86
    Game.Realm.Sectors.RealmLocationView GetLocation(Models.References.Location.LocationDescription description);
    // RVA: 0x4f2fce0 VA: 0x184f2fce0 Token: 0x6000198 Flags: 0x86
    Game.Realm.Map.Selection.RealmSelection GetNearestCameraSector(Game.Realm.Map.Selection.RealmSelection prioryRealmSelection, UnityEngine.Camera camera);
    // RVA: 0x4f31200 VA: 0x184f31200 Token: 0x6000199 Flags: 0x86
    bool& TryGetSelection(UnityEngine.Vector2& screenPosition, UnityEngine.Camera camera, Game.Realm.Map.Selection.RealmSelection selection);
    // RVA: 0x4f30170 VA: 0x184f30170 Token: 0x600019a Flags: 0x81
    void& OnEnable();
    // RVA: 0x4f30f10 VA: 0x184f30f10 Token: 0x600019b Flags: 0x81
    bool& TryGetSectorCenter(UnityEngine.Vector2Int& worldCoords, Models.References.Realm.SectorDescription sectorDescription);
    // RVA: 0x4f314b0 VA: 0x184f314b0 Token: 0x600019c Flags: 0x81
    bool& TryGetSettlement(UnityEngine.Vector2Int& worldCoords, Models.References.Realm.SectorDescription sectorDescription, Models.References.SettlementDescription settlementDescription);
    // RVA: 0x4f30cb0 VA: 0x184f30cb0 Token: 0x600019d Flags: 0x81
    bool& TryGetLocation(UnityEngine.Vector2Int& worldCoords, Models.References.Location.LocationDescription sectorDescription);
    // RVA: 0x4f30970 VA: 0x184f30970 Token: 0x600019e Flags: 0x81
    bool& TryGetBuilding(UnityEngine.Vector2Int& worldCoords, Models.References.SettlementBuilding.SettlementBuildingDescription buildingDescription, Models.References.Realm.SectorDescription sectorDescription);
    // RVA: 0x4f317b0 VA: 0x184f317b0 Token: 0x600019f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30740 Token: 0x2000049
class Game.Realm.Sectors.RealmGridViewDescriptions : UnityEngine.ScriptableObject {
    Game.Realm.Sectors.RealmGridViewDescription[] <Versions>k__BackingField; // 0x18
    Dictionary`2<...> _byRealmVersion; // 0x20
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60001a0 Flags: 0x881
    Game.Realm.Sectors.RealmGridViewDescription[] get_Versions();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60001a1 Flags: 0x881
    void& set_Versions(Game.Realm.Sectors.RealmGridViewDescription[] value);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60001a2 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnBeforeSerialize();
    // RVA: 0x4f4d810 VA: 0x184f4d810 Token: 0x60001a3 Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnAfterDeserialize();
    // RVA: 0x4f4d7b0 VA: 0x184f4d7b0 Token: 0x60001a4 Flags: 0x86
    Game.Realm.Sectors.RealmGridViewDescription Get(Models.Models.Realm.RealmVersion& realmVersion);
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x60001a5 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30741 Token: 0x200004a
class Game.Realm.Sectors.RealmGridViewDescription : object {
    int& _realmVersion; // 0x10
    UnityEngine.AddressableAssets.AssetReference <Prefab>k__BackingField; // 0x18
    Content.ContentWrappers.LoadedComponentContent`1<...> <Content>k__BackingField; // 0x20
    // RVA: 0x7aa080 VA: 0x1807aa080 Token: 0x60001a6 Flags: 0x886
    Models.Models.Realm.RealmVersion& get_RealmVersion();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60001a7 Flags: 0x881
    UnityEngine.AddressableAssets.AssetReference get_Prefab();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60001a8 Flags: 0x881
    void& set_Prefab(UnityEngine.AddressableAssets.AssetReference value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60001a9 Flags: 0x886
    Content.ContentWrappers.LoadedComponentContent`1<...> get_Content();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60001aa Flags: 0x881
    void& set_Content(Content.ContentWrappers.LoadedComponentContent`1<...> value);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60001ab Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnBeforeSerialize();
    // RVA: 0x4f4d720 VA: 0x184f4d720 Token: 0x60001ac Flags: 0x1e1
    void& UnityEngine.ISerializationCallbackReceiver.OnAfterDeserialize();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001ad Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30742 Token: 0x200004b
class Game.Realm.Sectors.RealmLocationView : UnityEngine.MonoBehaviour {
    Core.IdentifiedProperty`1<...> Location; // 0x20
    UnityEngine.Vector3& <MarkerWorldPosition>k__BackingField; // 0x28
    UnityEngine.MeshFilter <MeshFilter>k__BackingField; // 0x38
    UnityEngine.MeshRenderer <MeshRenderer>k__BackingField; // 0x40
    UnityEngine.MeshRenderer <SelectionMeshRenderer>k__BackingField; // 0x48
    UnityEngine.Mesh <OriginalMesh>k__BackingField; // 0x50
    System.Collections.Generic.List`1<...> <WorldCoords>k__BackingField; // 0x58
    System.Collections.Generic.HashSet`1<...> _worldCoordsHash; // 0x60
    System.Nullable`1<...>& _selectionEnabled; // 0x68
    UnityEngine.Mesh _copyMesh; // 0x70
    // RVA: 0x98bbb0 VA: 0x18098bbb0 Token: 0x60001ae Flags: 0x886
    UnityEngine.Vector3& get_MarkerWorldPosition();
    // RVA: 0x98bc20 VA: 0x18098bc20 Token: 0x60001af Flags: 0x881
    void& set_MarkerWorldPosition(UnityEngine.Vector3& value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60001b0 Flags: 0x886
    UnityEngine.MeshFilter get_MeshFilter();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60001b1 Flags: 0x881
    void& set_MeshFilter(UnityEngine.MeshFilter value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60001b2 Flags: 0x886
    UnityEngine.MeshRenderer get_MeshRenderer();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x60001b3 Flags: 0x881
    void& set_MeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60001b4 Flags: 0x886
    UnityEngine.MeshRenderer get_SelectionMeshRenderer();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x60001b5 Flags: 0x881
    void& set_SelectionMeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x60001b6 Flags: 0x886
    UnityEngine.Mesh get_OriginalMesh();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x60001b7 Flags: 0x881
    void& set_OriginalMesh(UnityEngine.Mesh value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x60001b8 Flags: 0x886
    System.Collections.Generic.List`1<...> get_WorldCoords();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x60001b9 Flags: 0x881
    void& set_WorldCoords(System.Collections.Generic.List`1<...> value);
    // RVA: 0x4f51180 VA: 0x184f51180 Token: 0x60001ba Flags: 0x86
    bool& Contains(UnityEngine.Vector2Int& value);
    // RVA: 0x4f511e0 VA: 0x184f511e0 Token: 0x60001bb Flags: 0x86
    void& EnableSelection(bool& enable);
    // RVA: 0x4f515d0 VA: 0x184f515d0 Token: 0x60001bc Flags: 0x86
    void& SetCellsColors(UnityEngine.Color& color);
    // RVA: 0x4f51810 VA: 0x184f51810 Token: 0x60001bd Flags: 0x86
    void& UpdateOutline(float& outlineWidth, UnityEngine.Color& outlineColor);
    // RVA: 0x4f51720 VA: 0x184f51720 Token: 0x60001be Flags: 0x86
    void& UpdateCells(float& edgeWidth, UnityEngine.Color& edgeColor);
    // RVA: 0x4f512a0 VA: 0x184f512a0 Token: 0x60001bf Flags: 0x81
    UnityEngine.Mesh GetCopyMesh();
    // RVA: 0x4f514e0 VA: 0x184f514e0 Token: 0x60001c0 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60001c1 Flags: 0x1e6
    void& OnBeforeSerialize();
    // RVA: 0x4f51390 VA: 0x184f51390 Token: 0x60001c2 Flags: 0x1e6
    void& OnAfterDeserialize();
    // RVA: 0x4f51990 VA: 0x184f51990 Token: 0x60001c3 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30743 Token: 0x200004c
class Game.Realm.Sectors.RealmMapCanvas : UnityEngine.MonoBehaviour {
    UnityEngine.Transform <Container>k__BackingField; // 0x20
    Utils.TweenAnimation.AlphaCanvasGroupTweenAnimation <AlphaTween>k__BackingField; // 0x28
    UnityEngine.CanvasGroup <CanvasGroup>k__BackingField; // 0x30
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60001c4 Flags: 0x886
    UnityEngine.Transform get_Container();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60001c5 Flags: 0x881
    void& set_Container(UnityEngine.Transform value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60001c6 Flags: 0x886
    Utils.TweenAnimation.AlphaCanvasGroupTweenAnimation get_AlphaTween();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60001c7 Flags: 0x881
    void& set_AlphaTween(Utils.TweenAnimation.AlphaCanvasGroupTweenAnimation value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60001c8 Flags: 0x886
    UnityEngine.CanvasGroup get_CanvasGroup();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60001c9 Flags: 0x881
    void& set_CanvasGroup(UnityEngine.CanvasGroup value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60001ca Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30744 Token: 0x200004d
class Game.Realm.Sectors.RealmPopulationView : UnityEngine.MonoBehaviour {
    UnityEngine.MeshRenderer[] _population; // 0x20
    int& _wasPopulationAmount; // 0x28
    UnityEngine.Material _defaultUser; // 0x30
    UnityEngine.Material _firstUser; // 0x38
    // RVA: 0x4f57710 VA: 0x184f57710 Token: 0x60001cb Flags: 0x86
    void& SetPopulation(int& populationAmount, UnityEngine.Material defaultUser, UnityEngine.Material firstUser);
    // RVA: 0xb02f90 VA: 0x180b02f90 Token: 0x60001cc Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30745 Token: 0x200004e
class Game.Realm.Sectors.RealmSector : object {
    int& ShaderEdgeWidth; // 0x0
    int& ShaderEdgeColor; // 0x4
    int& ShaderCellFillColor; // 0x8
    int& ShaderOutineWidth; // 0xc
    int& ShaderOutlineColor; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001cd Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f59a40 VA: 0x184f59a40 Token: 0x60001ce Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 30746 Token: 0x200004f
class Game.Realm.Sectors.RealmSectorCenterView : UnityEngine.MonoBehaviour {
    Core.IdentifiedProperty`1<...> <InsideSector>k__BackingField; // 0x20
    UnityEngine.MeshFilter <MeshFilter>k__BackingField; // 0x28
    UnityEngine.Vector3& <MarkerWorldPosition>k__BackingField; // 0x30
    UnityEngine.MeshRenderer <MeshRenderer>k__BackingField; // 0x40
    UnityEngine.MeshRenderer <SelectionMeshRenderer>k__BackingField; // 0x48
    UnityEngine.MeshRenderer <BurnedMeshRenderer>k__BackingField; // 0x50
    UnityEngine.Mesh <OriginalMesh>k__BackingField; // 0x58
    System.Collections.Generic.List`1<...> <WorldCoords>k__BackingField; // 0x60
    System.Collections.Generic.HashSet`1<...> _worldCoordsHash; // 0x68
    System.Nullable`1<...>& _selectionEnabled; // 0x70
    UnityEngine.Mesh _copyMesh; // 0x78
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60001cf Flags: 0x886
    Core.IdentifiedProperty`1<...> get_InsideSector();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60001d0 Flags: 0x881
    void& set_InsideSector(Core.IdentifiedProperty`1<...> value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60001d1 Flags: 0x886
    UnityEngine.MeshFilter get_MeshFilter();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60001d2 Flags: 0x881
    void& set_MeshFilter(UnityEngine.MeshFilter value);
    // RVA: 0xb85c80 VA: 0x180b85c80 Token: 0x60001d3 Flags: 0x886
    UnityEngine.Vector3& get_MarkerWorldPosition();
    // RVA: 0xb85ca0 VA: 0x180b85ca0 Token: 0x60001d4 Flags: 0x881
    void& set_MarkerWorldPosition(UnityEngine.Vector3& value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60001d5 Flags: 0x886
    UnityEngine.MeshRenderer get_MeshRenderer();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x60001d6 Flags: 0x881
    void& set_MeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60001d7 Flags: 0x886
    UnityEngine.MeshRenderer get_SelectionMeshRenderer();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x60001d8 Flags: 0x881
    void& set_SelectionMeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x60001d9 Flags: 0x886
    UnityEngine.MeshRenderer get_BurnedMeshRenderer();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x60001da Flags: 0x881
    void& set_BurnedMeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x60001db Flags: 0x886
    UnityEngine.Mesh get_OriginalMesh();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x60001dc Flags: 0x881
    void& set_OriginalMesh(UnityEngine.Mesh value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x60001dd Flags: 0x886
    System.Collections.Generic.List`1<...> get_WorldCoords();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x60001de Flags: 0x881
    void& set_WorldCoords(System.Collections.Generic.List`1<...> value);
    // RVA: 0x4f57fd0 VA: 0x184f57fd0 Token: 0x60001df Flags: 0x86
    bool& Contains(UnityEngine.Vector2Int& value);
    // RVA: 0x4f58030 VA: 0x184f58030 Token: 0x60001e0 Flags: 0x86
    void& EnableSelection(bool& enable);
    // RVA: 0x4f58500 VA: 0x184f58500 Token: 0x60001e1 Flags: 0x86
    void& SetCellsColors(UnityEngine.Color& color);
    // RVA: 0x4f58420 VA: 0x184f58420 Token: 0x60001e2 Flags: 0x86
    void& SetBurned(bool& burned, UnityEngine.Color& cellColor);
    // RVA: 0x4f58740 VA: 0x184f58740 Token: 0x60001e3 Flags: 0x86
    void& UpdateOutline(float& outlineWidth, UnityEngine.Color& outlineColor);
    // RVA: 0x4f58650 VA: 0x184f58650 Token: 0x60001e4 Flags: 0x86
    void& UpdateCells(float& edgeWidth, UnityEngine.Color& edgeColor);
    // RVA: 0x4f580f0 VA: 0x184f580f0 Token: 0x60001e5 Flags: 0x81
    UnityEngine.Mesh GetCopyMesh();
    // RVA: 0x4f58330 VA: 0x184f58330 Token: 0x60001e6 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60001e7 Flags: 0x1e6
    void& OnBeforeSerialize();
    // RVA: 0x4f581e0 VA: 0x184f581e0 Token: 0x60001e8 Flags: 0x1e6
    void& OnAfterDeserialize();
    // RVA: 0x4f588c0 VA: 0x184f588c0 Token: 0x60001e9 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30747 Token: 0x2000051
class .RoadConquestState : int& {
    int& value__; // 0x10
    RoadConquestState& Default; // 0x0
    RoadConquestState& Conquest; // 0x0
}

// TypeDefIndex: 30748 Token: 0x2000052
class .RoadZoomState : int& {
    int& value__; // 0x10
    RoadZoomState& ZoomIn; // 0x0
    RoadZoomState& ZoomOut; // 0x0
}

// TypeDefIndex: 30749 Token: 0x2000050
class Game.Realm.Sectors.RealmSectorRoadView : UnityEngine.MonoBehaviour {
    Core.IdentifiedProperty`1<...> <FromSector>k__BackingField; // 0x20
    Core.IdentifiedProperty`1<...> <ToSector>k__BackingField; // 0x28
    Utils.UiState.EnumStateElement`1<...> <ConquestState>k__BackingField; // 0x30
    Utils.UiState.EnumStateElement`1<...> <ZoomState>k__BackingField; // 0x38
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60001ea Flags: 0x886
    Core.IdentifiedProperty`1<...> get_FromSector();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60001eb Flags: 0x881
    void& set_FromSector(Core.IdentifiedProperty`1<...> value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60001ec Flags: 0x886
    Core.IdentifiedProperty`1<...> get_ToSector();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60001ed Flags: 0x881
    void& set_ToSector(Core.IdentifiedProperty`1<...> value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60001ee Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_ConquestState();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60001ef Flags: 0x881
    void& set_ConquestState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60001f0 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_ZoomState();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60001f1 Flags: 0x881
    void& set_ZoomState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60001f2 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30750 Token: 0x2000053
class Game.Realm.Sectors.RealmSelectionCellView : UnityEngine.MonoBehaviour {
    UnityEngine.MeshFilter <MeshFilter>k__BackingField; // 0x20
    UnityEngine.MeshRenderer <MeshRenderer>k__BackingField; // 0x28
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60001f3 Flags: 0x886
    UnityEngine.MeshFilter get_MeshFilter();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60001f4 Flags: 0x881
    void& set_MeshFilter(UnityEngine.MeshFilter value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60001f5 Flags: 0x886
    UnityEngine.MeshRenderer get_MeshRenderer();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60001f6 Flags: 0x881
    void& set_MeshRenderer(UnityEngine.MeshRenderer value);
    // RVA: 0xacafe0 VA: 0x180acafe0 Token: 0x60001f7 Flags: 0x86
    void& SetPosition(UnityEngine.Vector3& localPosition);
    // RVA: 0x4f59bb0 VA: 0x184f59bb0 Token: 0x60001f8 Flags: 0x86
    void& UpdateCell(float& outlineWidth, UnityEngine.Color& outlineColor);
    // RVA: 0x4f59b40 VA: 0x184f59b40 Token: 0x60001f9 Flags: 0x81
    void& OnDestroy();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60001fa Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30751 Token: 0x2000054
class Game.Realm.Sectors.RealmWorldCell : object {
    UnityEngine.Vector2Int& Coords; // 0x10
    int[] NearestSectors; // 0x18
    int[] NearestLocations; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60001fb Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30752 Token: 0x2000055
class Game.Realm.ScreenContent.InputDeviceRealmScreenContent : UnityEngine.ScriptableObject {
    UnityEngine.AddressableAssets.AssetReference _topRealmUiView; // 0x18
    UnityEngine.AddressableAssets.AssetReference _realmInfoPanelGlobalMapView; // 0x20
    UnityEngine.AddressableAssets.AssetReference _buySettlementDialogView; // 0x28
    UnityEngine.AddressableAssets.AssetReference _conquestSectorDialogView; // 0x30
    UnityEngine.AddressableAssets.AssetReference _conquestCentralSectorDialogView; // 0x38
    UnityEngine.AddressableAssets.AssetReference _protectionScheduleTimePanelView; // 0x40
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription <MapCameraSettingsViewDescription>k__BackingField; // 0x48
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <TopRealmUiView>k__BackingField; // 0x50
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <RealmInfoPanelView>k__BackingField; // 0x58
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <BuySettlementView>k__BackingField; // 0x60
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <ConquestSectorDialogView>k__BackingField; // 0x68
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> <ConquestCentralSectorDialogView>k__BackingField; // 0x70
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> <ProtectionScheduleTimePanelView>k__BackingField; // 0x78
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60001fc Flags: 0x886
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription get_MapCameraSettingsViewDescription();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x60001fd Flags: 0x881
    void& set_MapCameraSettingsViewDescription(Game.Realm.Map.Camera.MapCameraSettingsViewDescription value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x60001fe Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_TopRealmUiView();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x60001ff Flags: 0x881
    void& set_TopRealmUiView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000200 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_RealmInfoPanelView();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000201 Flags: 0x881
    void& set_RealmInfoPanelView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x6000202 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_BuySettlementView();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x6000203 Flags: 0x881
    void& set_BuySettlementView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x6000204 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_ConquestSectorDialogView();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x6000205 Flags: 0x881
    void& set_ConquestSectorDialogView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x6000206 Flags: 0x886
    Content.ContentWrappers.CachedLoadedComponentContent`1<...> get_ConquestCentralSectorDialogView();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x6000207 Flags: 0x881
    void& set_ConquestCentralSectorDialogView(Content.ContentWrappers.CachedLoadedComponentContent`1<...> value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000208 Flags: 0x886
    Content.ContentWrappers.PooledLoadedComponentContent`1<...> get_ProtectionScheduleTimePanelView();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x6000209 Flags: 0x881
    void& set_ProtectionScheduleTimePanelView(Content.ContentWrappers.PooledLoadedComponentContent`1<...> value);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x600020a Flags: 0x1e6
    void& OnBeforeSerialize();
    // RVA: 0x4f4a3b0 VA: 0x184f4a3b0 Token: 0x600020b Flags: 0x1e6
    void& OnAfterDeserialize();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x600020c Flags: 0x1c4
    void& InnerOnAfterDeserialize();
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x600020d Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 30753 Token: 0x2000057
class .<>c__DisplayClass1_0 : object {
    Inputs.InputHandlersManager inputHandlersManager; // 0x10
    Inputs.IInputHandler handler; // 0x18
    System.IDisposable disposableContent; // 0x20
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000210 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5be70 VA: 0x184f5be70 Token: 0x6000211 Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30754 Token: 0x2000056
class Game.Realm.Reputation.RealmReputationDialogUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f57950 VA: 0x184f57950 Token: 0x600020e Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent screenContent, Game.Common.GlobalScreenContent globalScreenContent, UnityEngine.Transform dialogContainer, Network.Connections.IRoomConnections roomConnections, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f57900 VA: 0x184f57900 Token: 0x600020f Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30755 Token: 0x2000058
class Game.Realm.PopupDialogNotification.RealmNotificationsUpdater : object {
    Core.Updater.IUpdater _updaters; // 0x10
    // RVA: 0x4f55e30 VA: 0x184f55e30 Token: 0x6000212 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Framework.Core.Now.INow now, Network.Connections.IRoomConnections roomConnections, Core.IRegisterDisposable registerDisposable, Game.Realm.TopRealmUiView topUiView, Game.Common.GlobalScreenContent globalScreenContent, Game.Global.Notification.PersonalNotificationView personalNotificationView, Game.Global.Notification.PersonalNotificationView personalCodexNotificationView, Game.Global.Notification.PersonalNotificationView personalShopPackNotificationView, Game.Global.UI.UiContainersView uiContainersView, Game.Global.Notification.PercentBuffNotificationView percentBuffNotificationView);
    // RVA: 0x4f55de0 VA: 0x184f55de0 Token: 0x6000213 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30756 Token: 0x2000059
class Game.Realm.Party.RealmPartyPanelUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    Game.Global.Party.PartyMemberPanelsView _view; // 0x18
    Game.Global.Party.PartyModel _partyModel; // 0x20
    bool& _isVisible; // 0x28
    // RVA: 0x4f56fa0 VA: 0x184f56fa0 Token: 0x6000214 Flags: 0x1886
    void& .ctor(Game.Global.Party.PartyModel partyModel, Game.Global.Party.PartyMemberPanelsView view, Game.Global.GlobalModel globalModel, Framework.Core.Now.INow now, Game.Common.GlobalScreenContent globalScreenContent);
    // RVA: 0x4f56ed0 VA: 0x184f56ed0 Token: 0x6000215 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30757 Token: 0x200005a
class Game.Realm.Party.RealmPartyUpdater : object {
    Core.Updater.IUpdater _inviteToPartyIntentionUpdater; // 0x10
    Core.Updater.IUpdater _inviteDeclinedNotificationUpdater; // 0x18
    Core.Updater.IUpdater _partyPanelUpdater; // 0x20
    // RVA: 0x4f57520 VA: 0x184f57520 Token: 0x6000216 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Network.Connections.IRoomConnections roomConnections, Game.Common.GlobalScreenContent globalScreenContent, Game.Global.Party.PartyMemberPanelsView partyView);
    // RVA: 0x4f574a0 VA: 0x184f574a0 Token: 0x6000217 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30758 Token: 0x200005b
class Game.Realm.Notifications.Views.NewSettlementsUnlockedNotificationView : UnityEngine.MonoBehaviour {
    Utils.TweenAnimation.TweenGroup _tweenGroup; // 0x20
    // RVA: 0x4f4b160 VA: 0x184f4b160 Token: 0x6000218 Flags: 0x9e6
    bool& get_IsActive();
    // RVA: 0x4f4b0a0 VA: 0x184f4b0a0 Token: 0x6000219 Flags: 0x86
    void& Show();
    // RVA: 0x4f4b0e0 VA: 0x184f4b0e0 Token: 0x600021a Flags: 0x81
    void& Update();
    // RVA: 0x4f4b060 VA: 0x184f4b060 Token: 0x600021b Flags: 0x1e6
    void& Reset();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600021c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30759 Token: 0x200005c
class Game.Realm.Notifications.Views.RealmSectorConquestNotificationView : UnityEngine.MonoBehaviour {
    UnityEngine.Animation _animation; // 0x20
    TMPro.TextMeshProUGUI _clanName; // 0x28
    Game.Global.Clan.ClanEmblemView _clanEmblem; // 0x30
    UI.TextLabel`1<...> _notificationText; // 0x38
    UnityEngine.GameObject _notificationDescription; // 0x40
    // RVA: 0x35c2e80 VA: 0x1835c2e80 Token: 0x600021d Flags: 0x9e6
    bool& get_IsActive();
    // RVA: 0x4f589d0 VA: 0x184f589d0 Token: 0x600021e Flags: 0x86
    void& Show(string clanName, UnityEngine.Sprite clanEmblem, string sectorName);
    // RVA: 0x368f170 VA: 0x18368f170 Token: 0x600021f Flags: 0x81
    void& Update();
    // RVA: 0x35ad6c0 VA: 0x1835ad6c0 Token: 0x6000220 Flags: 0x1e6
    void& Reset();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000221 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30760 Token: 0x200005e
class .<>c__DisplayClass4_0 : object {
    Game.Global.ICoinsReadonlyModel coinsModel; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000224 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5c0c0 VA: 0x184f5c0c0 Token: 0x6000225 Flags: 0x83
    System.ValueTuple`2<...>& <.ctor>b__0();
}

// TypeDefIndex: 30761 Token: 0x200005d
class Game.Realm.Money.RealmCryptoViewUpdater : object {
    Game.Global.Ui.MoneyView _moneyView; // 0x10
    Game.Global.MoneyViewUpdater _moneyUpdater; // 0x18
    Game.Global.Checkers.ScreenOpenChecker _screensToShowChecker; // 0x20
    bool& _isActive; // 0x28
    // RVA: 0x4f4d0d0 VA: 0x184f4d0d0 Token: 0x6000222 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Global.ICoinsReadonlyModel coinsModel, Game.Global.Ui.MoneyView moneyView, Content.IComponentInstantiateContent`1<...> popupContent, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f4d010 VA: 0x184f4d010 Token: 0x6000223 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30762 Token: 0x2000060
class .<>c__DisplayClass18_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    Game.Realm.Money.RealmMoneyViewUpdater <>4__this; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600022c Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5bd70 VA: 0x184f5bd70 Token: 0x600022d Flags: 0x83
    System.ValueTuple`2<...>& <.ctor>b__0();
    // RVA: 0x4f5be00 VA: 0x184f5be00 Token: 0x600022e Flags: 0x83
    void& <.ctor>b__1();
}

// TypeDefIndex: 30763 Token: 0x200005f
class Game.Realm.Money.RealmMoneyViewUpdater : object {
    Models.Models.Coins.CoinsAccessModel _coinsAccessModel; // 0x10
    Game.Global.Ui.MoneyView _view; // 0x18
    Game.Global.MoneyViewUpdater _cleanMoneyUpdater; // 0x20
    Game.Global.Ui.MoneyView _clanCashView; // 0x28
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x30
    UnityEngine.RectTransform _cleanMoneyRect; // 0x38
    UnityEngine.Transform _cleanMoneyParentContainer; // 0x40
    UnityEngine.Transform _clanCashParentContainer; // 0x48
    UnityEngine.RectTransform _notificationHudContainer; // 0x50
    Game.Global.UI.SkinCenter.SkinCenterDialogModel _skinCenterDialogModel; // 0x58
    Game.Global.Mail.Models.MailDialogModel _mailDialogModel; // 0x60
    Game.Global.Checkers.ScreenOpenChecker _checkerForCleanMoney; // 0x68
    Game.Global.Checkers.ScreenOpenChecker _checkerForClanCash; // 0x70
    bool& _cleanMoneyShown; // 0x78
    System.Nullable`1<...>& _cleanMoneyOnTop; // 0x79
    bool& _clanCashOnTop; // 0x7b
    // RVA: 0x4f55d10 VA: 0x184f55d10 Token: 0x6000226 Flags: 0x881
    bool& get_IsActiveBySkinCenterDialog();
    // RVA: 0x4f556f0 VA: 0x184f556f0 Token: 0x6000227 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Global.Ui.MoneyView view, Game.Global.Ui.MoneyView clanCashView, Content.IComponentInstantiateContent`1<...> popupContent, Game.Global.UI.UiContainersView uiContainersView, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f556d0 VA: 0x184f556d0 Token: 0x6000228 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f554f0 VA: 0x184f554f0 Token: 0x6000229 Flags: 0x81
    void& UpdateCleanMoney();
    // RVA: 0x4f552a0 VA: 0x184f552a0 Token: 0x600022a Flags: 0x81
    void& SetCleanMoneyOnTop(bool& onTop);
    // RVA: 0x4f55370 VA: 0x184f55370 Token: 0x600022b Flags: 0x81
    void& UpdateClanCash();
}

// TypeDefIndex: 30764 Token: 0x2000061
class Game.Realm.Map.RealmLocationPointerUpdater : object {
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Realm.Map.RealmUiView _uiView; // 0x20
    System.Collections.Generic.Dictionary`2<...> _locationButtons; // 0x28
    Game.Realm.Map.Selection.RealmSelection _attentionSelection; // 0x30
    bool& _isActive; // 0x38
    // RVA: 0x4f50f00 VA: 0x184f50f00 Token: 0x600022f Flags: 0x1886
    void& .ctor(Models.Models.RegionUserSettlement.RegionUserSettlementModel settlementModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.RealmUiView uiView, Core.IRegisterDisposable disposable);
    // RVA: 0x4f50de0 VA: 0x184f50de0 Token: 0x6000230 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f50af0 VA: 0x184f50af0 Token: 0x6000231 Flags: 0x81
    void& HidePointer();
    // RVA: 0x4f50be0 VA: 0x184f50be0 Token: 0x6000232 Flags: 0x81
    void& UpdatePointer(Game.Realm.Map.Selection.RealmSelection attentionSelection);
    // RVA: 0x4f50b20 VA: 0x184f50b20 Token: 0x6000233 Flags: 0x81
    void& ShowPointer(Game.Global.ModalDialog.Button.ButtonView buttonView);
}

// TypeDefIndex: 30765 Token: 0x2000062
class Game.Realm.Map.RealmStreamerModeMapResetUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x18
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x20
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x28
    bool& _isStreamerMode; // 0x30
    // RVA: 0x4f5a6d0 VA: 0x184f5a6d0 Token: 0x6000234 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f5a420 VA: 0x184f5a420 Token: 0x6000235 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f5a3a0 VA: 0x184f5a3a0 Token: 0x6000236 Flags: 0x81
    void& CloseDialogs();
    // RVA: 0x4f5a5d0 VA: 0x184f5a5d0 Token: 0x6000237 Flags: 0x81
    void& ZoomOut();
}

// TypeDefIndex: 30766 Token: 0x2000063
class Game.Realm.Map.KeyboardRealmUiView : UnityEngine.MonoBehaviour {
    Game.Global.UI.Camera.CameraHoverInputView <CameraHoverInput>k__BackingField; // 0x20
    Game.Realm.Map.RealmUiView <RealmUiView>k__BackingField; // 0x28
    UnityEngine.RectTransform <SafeZone>k__BackingField; // 0x30
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000238 Flags: 0x886
    Game.Global.UI.Camera.CameraHoverInputView get_CameraHoverInput();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000239 Flags: 0x881
    void& set_CameraHoverInput(Game.Global.UI.Camera.CameraHoverInputView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600023a Flags: 0x886
    Game.Realm.Map.RealmUiView get_RealmUiView();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600023b Flags: 0x881
    void& set_RealmUiView(Game.Realm.Map.RealmUiView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x600023c Flags: 0x886
    UnityEngine.RectTransform get_SafeZone();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x600023d Flags: 0x881
    void& set_SafeZone(UnityEngine.RectTransform value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600023e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30767 Token: 0x2000064
class Game.Realm.Map.RealmHasHomeStateUpdater : object {
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x10
    Utils.UiState.StateGroup _hasHomeState; // 0x18
    int& _lastState; // 0x20
    // RVA: 0x4f4d9a0 VA: 0x184f4d9a0 Token: 0x600023f Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.Map.RealmUiView uiView);
    // RVA: 0x4f4d940 VA: 0x184f4d940 Token: 0x6000240 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30768 Token: 0x2000065
class Game.Realm.Map.RealmUiView : UnityEngine.MonoBehaviour {
    Game.Realm.Map.Zoom.RealmZoomView <ZoomView>k__BackingField; // 0x20
    Game.Global.UI.Camera.CameraClickInputView <CameraClickInput>k__BackingField; // 0x28
    Game.Global.UI.Camera.CameraDragInputView <CameraDragInput>k__BackingField; // 0x30
    UnityEngine.RectTransform <LocationMarkersContainer>k__BackingField; // 0x38
    UnityEngine.RectTransform <AdditionalMarkersContainer>k__BackingField; // 0x40
    Game.Global.Clan.ClanShowdown.ClanShowdownIconUiView <ClanShowdownIconUiView>k__BackingField; // 0x48
    Game.Global.PopupNotificationDialog.IconNotificationView <TaxIconNotificationView>k__BackingField; // 0x50
    Game.Realm.UI.RealmHudActiveView <HudActiveView>k__BackingField; // 0x58
    Game.Realm.Sectors.RealmMapCanvas <ZoomInCanvas>k__BackingField; // 0x60
    Game.Realm.Map.RealmSectorNameUiView <SectorName>k__BackingField; // 0x68
    Game.Global.Chat.ChatHudView <ChatHudView>k__BackingField; // 0x70
    Game.Global.UI.Quests.QuestTutorialView <QuestView>k__BackingField; // 0x78
    Game.Realm.Map.ServerName.RealmInfoView <RealmInfoView>k__BackingField; // 0x80
    UnityEngine.GameObject <PlotAlarmView>k__BackingField; // 0x88
    Game.Global.ModalDialog.Button.ButtonView <HomeLocation>k__BackingField; // 0x90
    Game.Global.ModalDialog.Button.ButtonView <TradeLocation>k__BackingField; // 0x98
    Game.Global.ModalDialog.Button.ButtonView <HubLocation>k__BackingField; // 0xa0
    Game.Global.ModalDialog.Button.ButtonView <CityLocation>k__BackingField; // 0xa8
    UI.HighlightAnimationView <LocationHighlighter>k__BackingField; // 0xb0
    Utils.UiState.StateGroup <HasHomeState>k__BackingField; // 0xb8
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000241 Flags: 0x886
    Game.Realm.Map.Zoom.RealmZoomView get_ZoomView();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000242 Flags: 0x881
    void& set_ZoomView(Game.Realm.Map.Zoom.RealmZoomView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000243 Flags: 0x886
    Game.Global.UI.Camera.CameraClickInputView get_CameraClickInput();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000244 Flags: 0x881
    void& set_CameraClickInput(Game.Global.UI.Camera.CameraClickInputView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000245 Flags: 0x886
    Game.Global.UI.Camera.CameraDragInputView get_CameraDragInput();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000246 Flags: 0x881
    void& set_CameraDragInput(Game.Global.UI.Camera.CameraDragInputView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000247 Flags: 0x886
    UnityEngine.RectTransform get_LocationMarkersContainer();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000248 Flags: 0x881
    void& set_LocationMarkersContainer(UnityEngine.RectTransform value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000249 Flags: 0x886
    UnityEngine.RectTransform get_AdditionalMarkersContainer();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x600024a Flags: 0x881
    void& set_AdditionalMarkersContainer(UnityEngine.RectTransform value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x600024b Flags: 0x886
    Game.Global.Clan.ClanShowdown.ClanShowdownIconUiView get_ClanShowdownIconUiView();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x600024c Flags: 0x881
    void& set_ClanShowdownIconUiView(Game.Global.Clan.ClanShowdown.ClanShowdownIconUiView value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x600024d Flags: 0x886
    Game.Global.PopupNotificationDialog.IconNotificationView get_TaxIconNotificationView();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x600024e Flags: 0x881
    void& set_TaxIconNotificationView(Game.Global.PopupNotificationDialog.IconNotificationView value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x600024f Flags: 0x886
    Game.Realm.UI.RealmHudActiveView get_HudActiveView();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000250 Flags: 0x881
    void& set_HudActiveView(Game.Realm.UI.RealmHudActiveView value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x6000251 Flags: 0x886
    Game.Realm.Sectors.RealmMapCanvas get_ZoomInCanvas();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x6000252 Flags: 0x881
    void& set_ZoomInCanvas(Game.Realm.Sectors.RealmMapCanvas value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x6000253 Flags: 0x886
    Game.Realm.Map.RealmSectorNameUiView get_SectorName();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x6000254 Flags: 0x881
    void& set_SectorName(Game.Realm.Map.RealmSectorNameUiView value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x6000255 Flags: 0x886
    Game.Global.Chat.ChatHudView get_ChatHudView();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x6000256 Flags: 0x881
    void& set_ChatHudView(Game.Global.Chat.ChatHudView value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000257 Flags: 0x886
    Game.Global.UI.Quests.QuestTutorialView get_QuestView();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x6000258 Flags: 0x881
    void& set_QuestView(Game.Global.UI.Quests.QuestTutorialView value);
    // RVA: 0x925800 VA: 0x180925800 Token: 0x6000259 Flags: 0x886
    Game.Realm.Map.ServerName.RealmInfoView get_RealmInfoView();
    // RVA: 0x9273d0 VA: 0x1809273d0 Token: 0x600025a Flags: 0x881
    void& set_RealmInfoView(Game.Realm.Map.ServerName.RealmInfoView value);
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x600025b Flags: 0x886
    UnityEngine.GameObject get_PlotAlarmView();
    // RVA: 0x8e1d60 VA: 0x1808e1d60 Token: 0x600025c Flags: 0x881
    void& set_PlotAlarmView(UnityEngine.GameObject value);
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x600025d Flags: 0x886
    Game.Global.ModalDialog.Button.ButtonView get_HomeLocation();
    // RVA: 0x7aafd0 VA: 0x1807aafd0 Token: 0x600025e Flags: 0x881
    void& set_HomeLocation(Game.Global.ModalDialog.Button.ButtonView value);
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x600025f Flags: 0x886
    Game.Global.ModalDialog.Button.ButtonView get_TradeLocation();
    // RVA: 0x9274e0 VA: 0x1809274e0 Token: 0x6000260 Flags: 0x881
    void& set_TradeLocation(Game.Global.ModalDialog.Button.ButtonView value);
    // RVA: 0x7aafc0 VA: 0x1807aafc0 Token: 0x6000261 Flags: 0x886
    Game.Global.ModalDialog.Button.ButtonView get_HubLocation();
    // RVA: 0x7ab010 VA: 0x1807ab010 Token: 0x6000262 Flags: 0x881
    void& set_HubLocation(Game.Global.ModalDialog.Button.ButtonView value);
    // RVA: 0x8e1bc0 VA: 0x1808e1bc0 Token: 0x6000263 Flags: 0x886
    Game.Global.ModalDialog.Button.ButtonView get_CityLocation();
    // RVA: 0x8e1d30 VA: 0x1808e1d30 Token: 0x6000264 Flags: 0x881
    void& set_CityLocation(Game.Global.ModalDialog.Button.ButtonView value);
    // RVA: 0x8e1ae0 VA: 0x1808e1ae0 Token: 0x6000265 Flags: 0x886
    UI.HighlightAnimationView get_LocationHighlighter();
    // RVA: 0x8e1c50 VA: 0x1808e1c50 Token: 0x6000266 Flags: 0x881
    void& set_LocationHighlighter(UI.HighlightAnimationView value);
    // RVA: 0x926df0 VA: 0x180926df0 Token: 0x6000267 Flags: 0x886
    Utils.UiState.StateGroup get_HasHomeState();
    // RVA: 0x927500 VA: 0x180927500 Token: 0x6000268 Flags: 0x881
    void& set_HasHomeState(Utils.UiState.StateGroup value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000269 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30769 Token: 0x2000066
class Game.Realm.Map.TouchRealmUiView : UnityEngine.MonoBehaviour {
    Game.Realm.Map.RealmUiView <RealmUiView>k__BackingField; // 0x20
    UI.ClickButtonView <SideMenu>k__BackingField; // 0x28
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600026a Flags: 0x886
    Game.Realm.Map.RealmUiView get_RealmUiView();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x600026b Flags: 0x881
    void& set_RealmUiView(Game.Realm.Map.RealmUiView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600026c Flags: 0x886
    UI.ClickButtonView get_SideMenu();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600026d Flags: 0x881
    void& set_SideMenu(UI.ClickButtonView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600026e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30770 Token: 0x2000068
class .ClanType : int& {
    int& value__; // 0x10
    ClanType& HasNoClan; // 0x0
    ClanType& HasClan; // 0x0
}

// TypeDefIndex: 30771 Token: 0x2000069
class .ZoneType : int& {
    int& value__; // 0x10
    ZoneType& Sector; // 0x0
    ZoneType& Location; // 0x0
}

// TypeDefIndex: 30772 Token: 0x2000067
class Game.Realm.Map.RealmSectorNameUiView : UnityEngine.MonoBehaviour {
    Utils.UiState.EnumStateElement`1<...> <ZoneState>k__BackingField; // 0x20
    Utils.UiState.StateElementBase <TierState>k__BackingField; // 0x28
    UnityEngine.Localization.Components.LocalizeStringEvent <SectorName>k__BackingField; // 0x30
    UI.TextLabel`1<...> <LocationName>k__BackingField; // 0x38
    UI.ImageView <Emblem>k__BackingField; // 0x40
    Utils.UiState.EnumStateElement`1<...> <ClanState>k__BackingField; // 0x48
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600026f Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_ZoneState();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000270 Flags: 0x881
    void& set_ZoneState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000271 Flags: 0x886
    Utils.UiState.StateElementBase get_TierState();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000272 Flags: 0x881
    void& set_TierState(Utils.UiState.StateElementBase value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000273 Flags: 0x886
    UnityEngine.Localization.Components.LocalizeStringEvent get_SectorName();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000274 Flags: 0x881
    void& set_SectorName(UnityEngine.Localization.Components.LocalizeStringEvent value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000275 Flags: 0x886
    UI.TextLabel`1<...> get_LocationName();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000276 Flags: 0x881
    void& set_LocationName(UI.TextLabel`1<...> value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000277 Flags: 0x886
    UI.ImageView get_Emblem();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000278 Flags: 0x881
    void& set_Emblem(UI.ImageView value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000279 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_ClanState();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x600027a Flags: 0x881
    void& set_ClanState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600027b Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30773 Token: 0x200006a
class Game.Realm.Map.RealmSectorNameUiViewUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.RealmSectorNameUiView _view; // 0x18
    Game.Global.Sectors.SectorsViewDescription _sectorsViewDescription; // 0x20
    Game.Global.LocationNameViewDescriptions _locationNameViewDescriptions; // 0x28
    Game.Global.Clan.ClanEmblemViewDescriptions _clanEmblemViewDescriptions; // 0x30
    Game.Global.RealmInfoModel _realmInfoModel; // 0x38
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x40
    // RVA: 0x4f59930 VA: 0x184f59930 Token: 0x600027c Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.RealmSectorNameUiView view, Game.Global.Sectors.SectorsViewDescription sectorsViewDescription, Game.Global.LocationNameViewDescriptions locationNameViewDescriptions, Game.Global.Clan.ClanEmblemViewDescriptions clanEmblemViewDescriptions);
    // RVA: 0x4f594e0 VA: 0x184f594e0 Token: 0x600027d Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30774 Token: 0x200006b
class Game.Realm.Map.Zoom.RealmDetailCanvasUpdater : object {
    Game.Realm.Sectors.RealmMapCanvas _canvasView; // 0x10
    Game.Realm.Detail.RealmDetailModel _detailModel; // 0x18
    System.Nullable`1<...>& _needShow; // 0x20
    System.Nullable`1<...>& _isActive; // 0x22
    // RVA: 0x4f4d610 VA: 0x184f4d610 Token: 0x600027e Flags: 0x1886
    void& .ctor(Game.Realm.Sectors.RealmMapCanvas canvasView, Game.Realm.Detail.RealmDetailModel detailModel);
    // RVA: 0x4f4d450 VA: 0x184f4d450 Token: 0x600027f Flags: 0x1e6
    void& Update();
    // RVA: 0x4f4d390 VA: 0x184f4d390 Token: 0x6000280 Flags: 0x81
    void& Show(bool& value);
}

// TypeDefIndex: 30775 Token: 0x200006c
class Game.Realm.Map.Zoom.RealmZoomSliderHandleUpdater : object {
    Game.Realm.Map.Camera.MapCameraModel _model; // 0x10
    UnityEngine.RectTransform _handleView; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x6000281 Flags: 0x1886
    void& .ctor(Game.Realm.Map.Camera.MapCameraModel model, UnityEngine.RectTransform handleView);
    // RVA: 0x4f5a780 VA: 0x184f5a780 Token: 0x6000282 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30776 Token: 0x200006d
class Game.Realm.Map.Zoom.RealmZoomView : UnityEngine.MonoBehaviour {
    UnityEngine.RectTransform <ZoomSlidersHandle>k__BackingField; // 0x20
    UI.SliderView <ZoomSlider>k__BackingField; // 0x28
    UI.ClickButtonView <ZoomInButton>k__BackingField; // 0x30
    UI.ClickButtonView <ZoomOutButton>k__BackingField; // 0x38
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000283 Flags: 0x886
    UnityEngine.RectTransform get_ZoomSlidersHandle();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000284 Flags: 0x881
    void& set_ZoomSlidersHandle(UnityEngine.RectTransform value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000285 Flags: 0x886
    UI.SliderView get_ZoomSlider();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000286 Flags: 0x881
    void& set_ZoomSlider(UI.SliderView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000287 Flags: 0x886
    UI.ClickButtonView get_ZoomInButton();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000288 Flags: 0x881
    void& set_ZoomInButton(UI.ClickButtonView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000289 Flags: 0x886
    UI.ClickButtonView get_ZoomOutButton();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x600028a Flags: 0x881
    void& set_ZoomOutButton(UI.ClickButtonView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600028b Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30777 Token: 0x200006e
class Game.Realm.Map.Zoom.ZoomViewInputUpdater : object {
    Game.Realm.Map.Camera.MapCameraModel _mapCameraModel; // 0x10
    Game.Global.UI.Camera.CameraDragInputView _dragInputView; // 0x18
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x20
    Game.Realm.Map.Zoom.RealmZoomView _zoomView; // 0x28
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x30
    float& _wasValue; // 0x38
    // RVA: 0x4f5c4f0 VA: 0x184f5c4f0 Token: 0x600028c Flags: 0x1886
    void& .ctor(Game.Realm.Map.Camera.MapCameraModel mapCameraModel, Game.Global.UI.Camera.CameraDragInputView dragInputView, Game.Shared.Models.GlobalUISoundModel uiSoundModel, Game.Realm.Map.Zoom.RealmZoomView zoomView, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f5c1c0 VA: 0x184f5c1c0 Token: 0x600028d Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30778 Token: 0x2000070
class .Sector : Game.Realm.Map.Selection.RealmSelection {
    Models.References.Realm.SectorDescription <SectorDescription>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x600029a Flags: 0x1886
    void& .ctor(Models.References.Realm.SectorDescription SectorDescription);
    // RVA: 0x4f5b140 VA: 0x184f5b140 Token: 0x600029b Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x600029c Flags: 0x886
    Models.References.Realm.SectorDescription get_SectorDescription();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x600029d Flags: 0x886
    void& set_SectorDescription(Models.References.Realm.SectorDescription value);
    // RVA: 0x4f5afe0 VA: 0x184f5afe0 Token: 0x600029e Flags: 0xc6
    string ToString();
    // RVA: 0x4f5aee0 VA: 0x184f5aee0 Token: 0x600029f Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002a0 Flags: 0x896
    bool& op_Inequality(Sector left, Sector right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002a1 Flags: 0x896
    bool& op_Equality(Sector left, Sector right);
    // RVA: 0x4f5ae60 VA: 0x184f5ae60 Token: 0x60002a2 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f5add0 VA: 0x184f5add0 Token: 0x60002a3 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002a4 Flags: 0xe6
    bool& Equals(Game.Realm.Map.Selection.RealmSelection other);
    // RVA: 0x4f5acc0 VA: 0x184f5acc0 Token: 0x60002a5 Flags: 0x1c6
    bool& Equals(Sector other);
    // RVA: 0x4f5b0d0 VA: 0x184f5b0d0 Token: 0x60002a6 Flags: 0xc6
    Game.Realm.Map.Selection.RealmSelection <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60002a7 Flags: 0x1884
    void& .ctor(Sector original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60002a8 Flags: 0x86
    void& Deconstruct(Models.References.Realm.SectorDescription SectorDescription);
}

// TypeDefIndex: 30779 Token: 0x2000071
class .SectorCenter : Game.Realm.Map.Selection.RealmSelection {
    Models.References.Realm.SectorDescription <SectorDescription>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60002a9 Flags: 0x1886
    void& .ctor(Models.References.Realm.SectorDescription SectorDescription);
    // RVA: 0x4f5ac70 VA: 0x184f5ac70 Token: 0x60002aa Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60002ab Flags: 0x886
    Models.References.Realm.SectorDescription get_SectorDescription();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60002ac Flags: 0x886
    void& set_SectorDescription(Models.References.Realm.SectorDescription value);
    // RVA: 0x4f5ab10 VA: 0x184f5ab10 Token: 0x60002ad Flags: 0xc6
    string ToString();
    // RVA: 0x4f5aa10 VA: 0x184f5aa10 Token: 0x60002ae Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002af Flags: 0x896
    bool& op_Inequality(SectorCenter left, SectorCenter right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002b0 Flags: 0x896
    bool& op_Equality(SectorCenter left, SectorCenter right);
    // RVA: 0x4f5a990 VA: 0x184f5a990 Token: 0x60002b1 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f5a7f0 VA: 0x184f5a7f0 Token: 0x60002b2 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002b3 Flags: 0xe6
    bool& Equals(Game.Realm.Map.Selection.RealmSelection other);
    // RVA: 0x4f5a880 VA: 0x184f5a880 Token: 0x60002b4 Flags: 0x1c6
    bool& Equals(SectorCenter other);
    // RVA: 0x4f5ac00 VA: 0x184f5ac00 Token: 0x60002b5 Flags: 0xc6
    Game.Realm.Map.Selection.RealmSelection <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60002b6 Flags: 0x1884
    void& .ctor(SectorCenter original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60002b7 Flags: 0x86
    void& Deconstruct(Models.References.Realm.SectorDescription SectorDescription);
}

// TypeDefIndex: 30780 Token: 0x2000072
class .Settlement : Game.Realm.Map.Selection.RealmSelection {
    Models.References.Realm.SectorDescription <SectorDescription>k__BackingField; // 0x10
    Models.References.SettlementDescription <Description>k__BackingField; // 0x18
    // RVA: 0x90a5b0 VA: 0x18090a5b0 Token: 0x60002b8 Flags: 0x1886
    void& .ctor(Models.References.Realm.SectorDescription SectorDescription, Models.References.SettlementDescription Description);
    // RVA: 0x4f5b6e0 VA: 0x184f5b6e0 Token: 0x60002b9 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60002ba Flags: 0x886
    Models.References.Realm.SectorDescription get_SectorDescription();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60002bb Flags: 0x886
    void& set_SectorDescription(Models.References.Realm.SectorDescription value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60002bc Flags: 0x886
    Models.References.SettlementDescription get_Description();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60002bd Flags: 0x886
    void& set_Description(Models.References.SettlementDescription value);
    // RVA: 0x4f5b570 VA: 0x184f5b570 Token: 0x60002be Flags: 0xc6
    string ToString();
    // RVA: 0x4f5b440 VA: 0x184f5b440 Token: 0x60002bf Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002c0 Flags: 0x896
    bool& op_Inequality(Settlement left, Settlement right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002c1 Flags: 0x896
    bool& op_Equality(Settlement left, Settlement right);
    // RVA: 0x4f5b370 VA: 0x184f5b370 Token: 0x60002c2 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f5b2e0 VA: 0x184f5b2e0 Token: 0x60002c3 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002c4 Flags: 0xe6
    bool& Equals(Game.Realm.Map.Selection.RealmSelection other);
    // RVA: 0x4f5b190 VA: 0x184f5b190 Token: 0x60002c5 Flags: 0x1c6
    bool& Equals(Settlement other);
    // RVA: 0x4f5b660 VA: 0x184f5b660 Token: 0x60002c6 Flags: 0xc6
    Game.Realm.Map.Selection.RealmSelection <Clone>$();
    // RVA: 0x90a600 VA: 0x18090a600 Token: 0x60002c7 Flags: 0x1884
    void& .ctor(Settlement original);
    // RVA: 0x90a0a0 VA: 0x18090a0a0 Token: 0x60002c8 Flags: 0x86
    void& Deconstruct(Models.References.Realm.SectorDescription SectorDescription, Models.References.SettlementDescription Description);
}

// TypeDefIndex: 30781 Token: 0x2000073
class .Location : Game.Realm.Map.Selection.RealmSelection {
    Models.References.Location.LocationDescription <Description>k__BackingField; // 0x10
    // RVA: 0x9031a0 VA: 0x1809031a0 Token: 0x60002c9 Flags: 0x1886
    void& .ctor(Models.References.Location.LocationDescription Description);
    // RVA: 0x4f4af40 VA: 0x184f4af40 Token: 0x60002ca Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60002cb Flags: 0x886
    Models.References.Location.LocationDescription get_Description();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60002cc Flags: 0x886
    void& set_Description(Models.References.Location.LocationDescription value);
    // RVA: 0x4f4ab90 VA: 0x184f4ab90 Token: 0x60002cd Flags: 0xc6
    string ToString();
    // RVA: 0x4f4a9f0 VA: 0x184f4a9f0 Token: 0x60002ce Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002cf Flags: 0x896
    bool& op_Inequality(Location left, Location right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002d0 Flags: 0x896
    bool& op_Equality(Location left, Location right);
    // RVA: 0x4f4a970 VA: 0x184f4a970 Token: 0x60002d1 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f4a620 VA: 0x184f4a620 Token: 0x60002d2 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002d3 Flags: 0xe6
    bool& Equals(Game.Realm.Map.Selection.RealmSelection other);
    // RVA: 0x4f4a7e0 VA: 0x184f4a7e0 Token: 0x60002d4 Flags: 0x1c6
    bool& Equals(Location other);
    // RVA: 0x4f4ad70 VA: 0x184f4ad70 Token: 0x60002d5 Flags: 0xc6
    Game.Realm.Map.Selection.RealmSelection <Clone>$();
    // RVA: 0x903160 VA: 0x180903160 Token: 0x60002d6 Flags: 0x1884
    void& .ctor(Location original);
    // RVA: 0x902f00 VA: 0x180902f00 Token: 0x60002d7 Flags: 0x86
    void& Deconstruct(Models.References.Location.LocationDescription Description);
}

// TypeDefIndex: 30782 Token: 0x2000074
class .Building : Game.Realm.Map.Selection.RealmSelection {
    Models.References.SettlementBuilding.SettlementBuildingDescription <Description>k__BackingField; // 0x10
    Models.References.Realm.SectorDescription <SectorDescription>k__BackingField; // 0x18
    UnityEngine.Vector2Int& <Coords>k__BackingField; // 0x20
    // RVA: 0x4f456f0 VA: 0x184f456f0 Token: 0x60002d8 Flags: 0x1886
    void& .ctor(Models.References.SettlementBuilding.SettlementBuildingDescription Description, Models.References.Realm.SectorDescription SectorDescription, UnityEngine.Vector2Int& Coords);
    // RVA: 0x4f45750 VA: 0x184f45750 Token: 0x60002d9 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x60002da Flags: 0x886
    Models.References.SettlementBuilding.SettlementBuildingDescription get_Description();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x60002db Flags: 0x886
    void& set_Description(Models.References.SettlementBuilding.SettlementBuildingDescription value);
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x60002dc Flags: 0x886
    Models.References.Realm.SectorDescription get_SectorDescription();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x60002dd Flags: 0x886
    void& set_SectorDescription(Models.References.Realm.SectorDescription value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60002de Flags: 0x886
    UnityEngine.Vector2Int& get_Coords();
    // RVA: 0x9bcae0 VA: 0x1809bcae0 Token: 0x60002df Flags: 0x886
    void& set_Coords(UnityEngine.Vector2Int& value);
    // RVA: 0x4f45510 VA: 0x184f45510 Token: 0x60002e0 Flags: 0xc6
    string ToString();
    // RVA: 0x4f452f0 VA: 0x184f452f0 Token: 0x60002e1 Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x60002e2 Flags: 0x896
    bool& op_Inequality(Building left, Building right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x60002e3 Flags: 0x896
    bool& op_Equality(Building left, Building right);
    // RVA: 0x4f451d0 VA: 0x184f451d0 Token: 0x60002e4 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f45140 VA: 0x184f45140 Token: 0x60002e5 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x60002e6 Flags: 0xe6
    bool& Equals(Game.Realm.Map.Selection.RealmSelection other);
    // RVA: 0x4f44fb0 VA: 0x184f44fb0 Token: 0x60002e7 Flags: 0x1c6
    bool& Equals(Building other);
    // RVA: 0x4f45600 VA: 0x184f45600 Token: 0x60002e8 Flags: 0xc6
    Game.Realm.Map.Selection.RealmSelection <Clone>$();
    // RVA: 0x4f45690 VA: 0x184f45690 Token: 0x60002e9 Flags: 0x1884
    void& .ctor(Building original);
    // RVA: 0x4f44f60 VA: 0x184f44f60 Token: 0x60002ea Flags: 0x86
    void& Deconstruct(Models.References.SettlementBuilding.SettlementBuildingDescription Description, Models.References.Realm.SectorDescription SectorDescription, UnityEngine.Vector2Int Coords);
}

// TypeDefIndex: 30783 Token: 0x200006f
class Game.Realm.Map.Selection.RealmSelection : object {
    // RVA: 0x4f5a210 VA: 0x184f5a210 Token: 0x600028e Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x4f5a260 VA: 0x184f5a260 Token: 0x600028f Flags: 0x886
    bool& get_IsRobberyLocation();
    // RVA: 0x4f5a120 VA: 0x184f5a120 Token: 0x6000290 Flags: 0xc6
    string ToString();
    // RVA: 0x4f5a080 VA: 0x184f5a080 Token: 0x6000291 Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x6000292 Flags: 0x896
    bool& op_Inequality(Game.Realm.Map.Selection.RealmSelection left, Game.Realm.Map.Selection.RealmSelection right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000293 Flags: 0x896
    bool& op_Equality(Game.Realm.Map.Selection.RealmSelection left, Game.Realm.Map.Selection.RealmSelection right);
    // RVA: 0x4f5a000 VA: 0x184f5a000 Token: 0x6000294 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f59f70 VA: 0x184f59f70 Token: 0x6000295 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x908e80 VA: 0x180908e80 Token: 0x6000296 Flags: 0x1c6
    bool& Equals(Game.Realm.Map.Selection.RealmSelection other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000297 Flags: 0x5c6
    Game.Realm.Map.Selection.RealmSelection <Clone>$();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000298 Flags: 0x1884
    void& .ctor(Game.Realm.Map.Selection.RealmSelection original);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000299 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 30784 Token: 0x2000075
class Game.Realm.Map.ServerName.RealmInfoView : UnityEngine.MonoBehaviour {
    TMPro.TextMeshProUGUI <RealmIdLabel>k__BackingField; // 0x20
    TMPro.TextMeshProUGUI <RealmNameLabel>k__BackingField; // 0x28
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60002eb Flags: 0x886
    TMPro.TextMeshProUGUI get_RealmIdLabel();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60002ec Flags: 0x881
    void& set_RealmIdLabel(TMPro.TextMeshProUGUI value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60002ed Flags: 0x886
    TMPro.TextMeshProUGUI get_RealmNameLabel();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60002ee Flags: 0x881
    void& set_RealmNameLabel(TMPro.TextMeshProUGUI value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60002ef Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30785 Token: 0x2000076
class Game.Realm.Map.ServerName.RealmInfoViewUpdater : object {
    Game.Realm.Map.ServerName.RealmInfoView _view; // 0x10
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x18
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x20
    UI.Text _hiddenInfoLabel; // 0x28
    string _realmId; // 0x30
    string _realmName; // 0x38
    bool& _isStreamerMode; // 0x40
    // RVA: 0x4f4fbf0 VA: 0x184f4fbf0 Token: 0x60002f0 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.Map.ServerName.RealmInfoView view, Game.Common.GlobalScreenContent globalScreenContent);
    // RVA: 0x4f4fba0 VA: 0x184f4fba0 Token: 0x60002f1 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f4fae0 VA: 0x184f4fae0 Token: 0x60002f2 Flags: 0x81
    void& SetRealmInfo();
}

// TypeDefIndex: 30786 Token: 0x2000077
class Game.Realm.Map.Ownership.RealmMapOwnershipChangesModel : object {
    System.Collections.Generic.HashSet`1<...> NewSectorOwners; // 0x10
    System.Collections.Generic.Dictionary`2<...> NewSettlements; // 0x18
    // RVA: 0x4f52400 VA: 0x184f52400 Token: 0x60002f3 Flags: 0x886
    bool& get_HasChanges();
    // RVA: 0x4f52340 VA: 0x184f52340 Token: 0x60002f4 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30787 Token: 0x2000078
class Game.Realm.Map.Ownership.RealmMapOwnershipModelUpdater : object {
    Game.Global.PlayerPrefsFile.PlayerPrefsModel _playerPrefsModel; // 0x10
    Game.Realm.Map.Ownership.RealmMapOwnershipChangesModel _realmMapOwnershipChangesModel; // 0x18
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x20
    Game.Global.RealmInfoModel _realmInfoModel; // 0x28
    Game.Global.IRealmInfoSourceModel _realmInfoSourceModel; // 0x30
    bool& _initialCheckIsDone; // 0x38
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x3c
    // RVA: 0x4f52cf0 VA: 0x184f52cf0 Token: 0x60002f5 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel);
    // RVA: 0x4f52be0 VA: 0x184f52be0 Token: 0x60002f6 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f524b0 VA: 0x184f524b0 Token: 0x60002f7 Flags: 0x81
    void& ClearModel();
    // RVA: 0x4f525d0 VA: 0x184f525d0 Token: 0x60002f8 Flags: 0x81
    void& UpdateModel();
    // RVA: 0x4f52670 VA: 0x184f52670 Token: 0x60002f9 Flags: 0x81
    void& UpdateOwnership();
    // RVA: 0x4f52930 VA: 0x184f52930 Token: 0x60002fa Flags: 0x81
    void& UpdateSettlementOwnership(Models.References.Realm.SectorDescription sectorDescription);
    // RVA: 0x4f52800 VA: 0x184f52800 Token: 0x60002fb Flags: 0x81
    void& UpdateSectorOwnership(Models.References.Realm.SectorDescription sectorDescription);
    // RVA: 0x4f52550 VA: 0x184f52550 Token: 0x60002fc Flags: 0x81
    bool& HasSeenSector(Models.References.Realm.SectorDescription sectorDescription);
    // RVA: 0x4f52530 VA: 0x184f52530 Token: 0x60002fd Flags: 0x81
    bool& HasSeenSectorClan(Models.References.Realm.SectorDescription sectorDescription, string clanId);
    // RVA: 0x4f52470 VA: 0x184f52470 Token: 0x60002fe Flags: 0x81
    void& AddSector(Models.References.Realm.SectorDescription sectorDescription, string clanId);
    // RVA: 0x4f52590 VA: 0x184f52590 Token: 0x60002ff Flags: 0x81
    void& RemoveSector(Models.References.Realm.SectorDescription sectorDescription);
    // RVA: 0x4f52570 VA: 0x184f52570 Token: 0x6000300 Flags: 0x81
    bool& HasSeenSettlement(Models.References.Realm.SectorDescription sectorDescription, Models.References.SettlementDescription settlementDescription);
    // RVA: 0x4f52490 VA: 0x184f52490 Token: 0x6000301 Flags: 0x81
    void& AddSettlement(Models.References.Realm.SectorDescription sectorDescription, Models.References.SettlementDescription settlementDescription);
    // RVA: 0x4f525b0 VA: 0x184f525b0 Token: 0x6000302 Flags: 0x81
    void& RemoveSettlement(Models.References.Realm.SectorDescription sectorDescription, Models.References.SettlementDescription settlementDescription);
}

// TypeDefIndex: 30788 Token: 0x2000079
class Game.Realm.Map.Ownership.RealmMapOwnershipNotificationsUpdater : object {
    Game.Shared.Models.GlobalNotificationModel _globalNotificationModel; // 0x10
    Game.Realm.Map.Ownership.RealmMapOwnershipChangesModel _realmMapOwnershipChangesModel; // 0x18
    Game.Global.Clan.ClanEmblemViewDescriptions _clanEmblemViewDescriptions; // 0x20
    Game.Global.Sectors.SectorsViewDescription _sectorsViewDescription; // 0x28
    Game.Global.RealmInfoModel _realmInfoModel; // 0x30
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x38
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x40
    // RVA: 0x4f53440 VA: 0x184f53440 Token: 0x6000303 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Global.Clan.ClanEmblemViewDescriptions clanEmblemViewDescriptions, Game.Global.Sectors.SectorsViewDescription sectorsViewDescription);
    // RVA: 0x4f53350 VA: 0x184f53350 Token: 0x6000304 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f53020 VA: 0x184f53020 Token: 0x6000305 Flags: 0x81
    bool& ShowNewSectorNotifications();
    // RVA: 0x4f532d0 VA: 0x184f532d0 Token: 0x6000306 Flags: 0x81
    void& ShowNewSettlementNotification();
    // RVA: 0x4f52db0 VA: 0x184f52db0 Token: 0x6000307 Flags: 0x81
    bool& HasNewSettlementAboveCurrentTier();
}

// TypeDefIndex: 30789 Token: 0x200007b
class .MarkerCollection : object {
    System.Collections.Generic.List`1<...> Members; // 0x10
    bool& HasTax; // 0x18
    bool& HasPlot; // 0x19
    // RVA: 0x4f4b010 VA: 0x184f4b010 Token: 0x6000313 Flags: 0x886
    bool& get_HasMarker();
    // RVA: 0x4f4af90 VA: 0x184f4af90 Token: 0x6000314 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30790 Token: 0x200007a
class Game.Realm.Map.HomeMarker.RealmAdditionalMarkersUpdater : object {
    Game.Global.Party.PartyModel _partyModel; // 0x10
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x18
    Game.Realm.RealmModel _realmModel; // 0x20
    Models.Models.PublicId.PublicIdModel _publicIdModel; // 0x28
    Game.Realm.Sectors.RealmGridView _gridView; // 0x30
    UnityEngine.Camera _camera; // 0x38
    UnityEngine.RectTransform _rectCanvas; // 0x40
    UnityEngine.RectTransform _parent; // 0x48
    Content.IComponentInstantiateContent`1<...> _membersMarkerView; // 0x50
    Game.Global.SettlementOwnersModel _settlementOwnersModel; // 0x58
    Framework.Core.Now.ISetNow _now; // 0x60
    System.Collections.Concurrent.ConcurrentBag`1<...> _markersPool; // 0x68
    System.Collections.Generic.Dictionary`2<...> _sectorMarkers; // 0x70
    System.Collections.Generic.List`1<...> _markersContent; // 0x78
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x80
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x88
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x90
    // RVA: 0x4f4cbe0 VA: 0x184f4cbe0 Token: 0x6000308 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView gridView, UnityEngine.Camera camera, UnityEngine.RectTransform rectCanvas, UnityEngine.RectTransform parent, Content.IComponentInstantiateContent`1<...> membersMarkerView, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f4cb90 VA: 0x184f4cb90 Token: 0x6000309 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f4b180 VA: 0x184f4b180 Token: 0x600030a Flags: 0x81
    void& ClearData();
    // RVA: 0x4f4b720 VA: 0x184f4b720 Token: 0x600030b Flags: 0x81
    void& UpdateData();
    // RVA: 0x4f4c5e0 VA: 0x184f4c5e0 Token: 0x600030c Flags: 0x81
    void& UpdateView();
    // RVA: 0x4f4c0b0 VA: 0x184f4c0b0 Token: 0x600030d Flags: 0x81
    void& UpdateSectorMarker(Models.References.Realm.SectorDescription sector, Models.References.SettlementDescription settlement, int& index, Game.Realm.Map.HomeMarker.RealmAdditionalMarkersView view);
    // RVA: 0x4f4c5a0 VA: 0x184f4c5a0 Token: 0x600030e Flags: 0x81
    bool& UpdateTax(Game.Realm.Map.HomeMarker.RealmAdditionalMarkersView view, MarkerCollection markers);
    // RVA: 0x4f4bf50 VA: 0x184f4bf50 Token: 0x600030f Flags: 0x81
    bool& UpdatePartyMembers(Game.Realm.Map.HomeMarker.RealmAdditionalMarkersView view, MarkerCollection markers);
    // RVA: 0x4f4c500 VA: 0x184f4c500 Token: 0x6000310 Flags: 0x81
    void& UpdateSpacers(Game.Realm.Map.HomeMarker.RealmAdditionalMarkersView view, MarkerCollection markers, bool& hasTaxMarker, bool& hasMembersMarker);
    // RVA: 0x4f4b340 VA: 0x184f4b340 Token: 0x6000311 Flags: 0x81
    MarkerCollection GetMarkersInSettlement(System.ValueTuple`2<...>& settlementInSector);
    // RVA: 0x4f4b4f0 VA: 0x184f4b4f0 Token: 0x6000312 Flags: 0x81
    void& <.ctor>b__18_0();
}

// TypeDefIndex: 30791 Token: 0x200007d
class .<>c__DisplayClass18_0 : object {
    Game.Realm.Map.HomeMarker.RealmHomeMarkersUpdater <>4__this; // 0x10
    int& markerIndex; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600031d Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5bca0 VA: 0x184f5bca0 Token: 0x600031e Flags: 0x83
    void& <AddSelectUpdater>b__0();
}

// TypeDefIndex: 30792 Token: 0x200007c
class Game.Realm.Map.HomeMarker.RealmHomeMarkersUpdater : object {
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x10
    Game.Global.Party.PartyModel _partyModel; // 0x18
    Game.Realm.RealmModel _realmModel; // 0x20
    Game.Realm.Map.HomeMarker.RealmMapMarkersModel _markersModel; // 0x28
    Models.Models.PublicId.PublicIdModel _publicIdModel; // 0x30
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x38
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x40
    Game.Realm.Sectors.RealmGridView _gridView; // 0x48
    UnityEngine.Transform _markersParent; // 0x50
    Content.IComponentInstantiateContent`1<...> _homeMarkerView; // 0x58
    System.Collections.Generic.List`1<...> _selectUpdaters; // 0x60
    System.Collections.Generic.Dictionary`2<...> _markersData; // 0x68
    System.Collections.Generic.HashSet`1<...> _unusedMarkers; // 0x70
    // RVA: 0x4f4f760 VA: 0x184f4f760 Token: 0x6000315 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView gridView, UnityEngine.Transform markersParent, Content.IComponentInstantiateContent`1<...> homeMarkerView, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f4f730 VA: 0x184f4f730 Token: 0x6000316 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f4e670 VA: 0x184f4e670 Token: 0x6000317 Flags: 0x81
    void& UpdateData();
    // RVA: 0x4f4f0a0 VA: 0x184f4f0a0 Token: 0x6000318 Flags: 0x81
    void& UpdateView();
    // RVA: 0x4f4e010 VA: 0x184f4e010 Token: 0x6000319 Flags: 0x81
    Game.Realm.Map.HomeMarker.RealmHomeMarkerView GetMarkerView(Models.References.Realm.SectorDescription sectorDescription, Models.References.SettlementDescription settlementDescription, int& markerIndex);
    // RVA: 0x4f4dc50 VA: 0x184f4dc50 Token: 0x600031a Flags: 0x81
    void& AddSelectUpdater(int& markerIndex, Game.Realm.Map.HomeMarker.RealmHomeMarkerView markerView);
    // RVA: 0x4f4e5a0 VA: 0x184f4e5a0 Token: 0x600031b Flags: 0x81
    void& OnSelect(int& markerIndex);
    // RVA: 0x4f4ddd0 VA: 0x184f4ddd0 Token: 0x600031c Flags: 0x81
    void& Dispose();
}

// TypeDefIndex: 30793 Token: 0x200007e
class Game.Realm.Map.HomeMarker.RealmLocationMarkersUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.UI.ClickableItemsModel`1<...> _markerItems; // 0x18
    Game.Realm.Map.HomeMarker.RealmMapMarkersModel _markersModel; // 0x20
    Game.Shared.Models.LoadingModel _loadingModel; // 0x28
    bool& _isShowed; // 0x30
    // RVA: 0x4f50760 VA: 0x184f50760 Token: 0x600031f Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView realmGridView, Content.ContentWrappers.PooledLoadedComponentContent`1<...> iconMarkerInstantiate, UnityEngine.Transform parentUI, Game.Global.LocationNameViewDescriptions locationDescription, Game.UI.ClickableItemsModel`1<...> markerItems, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f50720 VA: 0x184f50720 Token: 0x6000320 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f502c0 VA: 0x184f502c0 Token: 0x6000321 Flags: 0x81
    void& UpdateView();
    // RVA: 0x4f4fe30 VA: 0x184f4fe30 Token: 0x6000322 Flags: 0x81
    void& CreateIconMarker(Content.ContentWrappers.PooledLoadedComponentContent`1<...> iconMarkerInstantiate, UnityEngine.Transform parentUI, Game.Global.LocationNameViewDescriptions locationDescription, Models.References.Location.LocationDescription description, Game.Realm.Sectors.RealmLocationView location);
    // RVA: 0x4f500a0 VA: 0x184f500a0 Token: 0x6000323 Flags: 0x81
    void& Dispose();
}

// TypeDefIndex: 30794 Token: 0x200007f
class Game.Realm.Map.HomeMarker.RealmMapMarkersModel : object {
    System.Collections.Generic.List`1<...> LocationMarkers; // 0x10
    System.Collections.Generic.List`1<...> HomeMarkers; // 0x18
    // RVA: 0x4f52280 VA: 0x184f52280 Token: 0x6000324 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30795 Token: 0x2000081
class .Location : Game.Realm.Map.HomeMarker.RealmMapMarker {
    Content.Disposable.IDisposableContent`1<...> <LocationContent>k__BackingField; // 0x28
    // RVA: 0x4f4ae80 VA: 0x184f4ae80 Token: 0x6000337 Flags: 0x1886
    void& .ctor(Content.Disposable.IDisposableContent`1<...> LocationContent, UnityEngine.Vector3& TargetWorldPosition);
    // RVA: 0x4f4aef0 VA: 0x184f4aef0 Token: 0x6000338 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000339 Flags: 0x886
    Content.Disposable.IDisposableContent`1<...> get_LocationContent();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600033a Flags: 0x886
    void& set_LocationContent(Content.Disposable.IDisposableContent`1<...> value);
    // RVA: 0x4f4ac80 VA: 0x184f4ac80 Token: 0x600033b Flags: 0xc6
    string ToString();
    // RVA: 0x4f4aaf0 VA: 0x184f4aaf0 Token: 0x600033c Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x600033d Flags: 0x896
    bool& op_Inequality(Location left, Location right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x600033e Flags: 0x896
    bool& op_Equality(Location left, Location right);
    // RVA: 0x4f4a8f0 VA: 0x184f4a8f0 Token: 0x600033f Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f4a750 VA: 0x184f4a750 Token: 0x6000340 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000341 Flags: 0xe6
    bool& Equals(Game.Realm.Map.HomeMarker.RealmMapMarker other);
    // RVA: 0x4f4a6b0 VA: 0x184f4a6b0 Token: 0x6000342 Flags: 0x1c6
    bool& Equals(Location other);
    // RVA: 0x4f4ade0 VA: 0x184f4ade0 Token: 0x6000343 Flags: 0xc6
    Game.Realm.Map.HomeMarker.RealmMapMarker <Clone>$();
    // RVA: 0x4f46490 VA: 0x184f46490 Token: 0x6000344 Flags: 0x1884
    void& .ctor(Location original);
    // RVA: 0x4f46070 VA: 0x184f46070 Token: 0x6000345 Flags: 0x86
    void& Deconstruct(Content.Disposable.IDisposableContent`1<...> LocationContent, UnityEngine.Vector3 TargetWorldPosition);
}

// TypeDefIndex: 30796 Token: 0x2000082
class .Home : Game.Realm.Map.HomeMarker.RealmMapMarker {
    Content.Disposable.IDisposableContent`1<...> <HomeContent>k__BackingField; // 0x28
    // RVA: 0x4f46500 VA: 0x184f46500 Token: 0x6000346 Flags: 0x1886
    void& .ctor(Content.Disposable.IDisposableContent`1<...> HomeContent, UnityEngine.Vector3& TargetWorldPosition);
    // RVA: 0x4f46570 VA: 0x184f46570 Token: 0x6000347 Flags: 0x8c4
    System.Type get_EqualityContract();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000348 Flags: 0x886
    Content.Disposable.IDisposableContent`1<...> get_HomeContent();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000349 Flags: 0x886
    void& set_HomeContent(Content.Disposable.IDisposableContent`1<...> value);
    // RVA: 0x4f46300 VA: 0x184f46300 Token: 0x600034a Flags: 0xc6
    string ToString();
    // RVA: 0x4f46260 VA: 0x184f46260 Token: 0x600034b Flags: 0xc4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x946210 VA: 0x180946210 Token: 0x600034c Flags: 0x896
    bool& op_Inequality(Home left, Home right);
    // RVA: 0x9461e0 VA: 0x1809461e0 Token: 0x600034d Flags: 0x896
    bool& op_Equality(Home left, Home right);
    // RVA: 0x4f461e0 VA: 0x184f461e0 Token: 0x600034e Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f46150 VA: 0x184f46150 Token: 0x600034f Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x902f20 VA: 0x180902f20 Token: 0x6000350 Flags: 0xe6
    bool& Equals(Game.Realm.Map.HomeMarker.RealmMapMarker other);
    // RVA: 0x4f460b0 VA: 0x184f460b0 Token: 0x6000351 Flags: 0x1c6
    bool& Equals(Home other);
    // RVA: 0x4f463f0 VA: 0x184f463f0 Token: 0x6000352 Flags: 0xc6
    Game.Realm.Map.HomeMarker.RealmMapMarker <Clone>$();
    // RVA: 0x4f46490 VA: 0x184f46490 Token: 0x6000353 Flags: 0x1884
    void& .ctor(Home original);
    // RVA: 0x4f46070 VA: 0x184f46070 Token: 0x6000354 Flags: 0x86
    void& Deconstruct(Content.Disposable.IDisposableContent`1<...> HomeContent, UnityEngine.Vector3 TargetWorldPosition);
}

// TypeDefIndex: 30797 Token: 0x2000080
class Game.Realm.Map.HomeMarker.RealmMapMarker : object {
    Content.Disposable.IDisposableContent`1<...> <Content>k__BackingField; // 0x10
    bool& <IsLocked>k__BackingField; // 0x18
    UnityEngine.Vector3& <TargetWorldPosition>k__BackingField; // 0x1c
    // RVA: 0x4f521d0 VA: 0x184f521d0 Token: 0x6000325 Flags: 0x1884
    void& .ctor(Content.Disposable.IDisposableContent`1<...> Content, UnityEngine.Vector3& TargetWorldPosition, bool& IsLocked);
    // RVA: 0x4f52230 VA: 0x184f52230 Token: 0x6000326 Flags: 0x9c4
    System.Type get_EqualityContract();
    // RVA: 0x7ec6b0 VA: 0x1807ec6b0 Token: 0x6000327 Flags: 0x886
    Content.Disposable.IDisposableContent`1<...> get_Content();
    // RVA: 0x7ec730 VA: 0x1807ec730 Token: 0x6000328 Flags: 0x886
    void& set_Content(Content.Disposable.IDisposableContent`1<...> value);
    // RVA: 0xa25f30 VA: 0x180a25f30 Token: 0x6000329 Flags: 0x886
    bool& get_IsLocked();
    // RVA: 0xa25f40 VA: 0x180a25f40 Token: 0x600032a Flags: 0x886
    void& set_IsLocked(bool& value);
    // RVA: 0x97e280 VA: 0x18097e280 Token: 0x600032b Flags: 0x886
    UnityEngine.Vector3& get_TargetWorldPosition();
    // RVA: 0x97e340 VA: 0x18097e340 Token: 0x600032c Flags: 0x886
    void& set_TargetWorldPosition(UnityEngine.Vector3& value);
    // RVA: 0x4f52080 VA: 0x184f52080 Token: 0x600032d Flags: 0xc6
    string ToString();
    // RVA: 0x4f51e70 VA: 0x184f51e70 Token: 0x600032e Flags: 0x1c4
    bool& PrintMembers(System.Text.StringBuilder builder);
    // RVA: 0x9541d0 VA: 0x1809541d0 Token: 0x600032f Flags: 0x896
    bool& op_Inequality(Game.Realm.Map.HomeMarker.RealmMapMarker left, Game.Realm.Map.HomeMarker.RealmMapMarker right);
    // RVA: 0x9541a0 VA: 0x1809541a0 Token: 0x6000330 Flags: 0x896
    bool& op_Equality(Game.Realm.Map.HomeMarker.RealmMapMarker left, Game.Realm.Map.HomeMarker.RealmMapMarker right);
    // RVA: 0x4f51cf0 VA: 0x184f51cf0 Token: 0x6000331 Flags: 0xc6
    int& GetHashCode();
    // RVA: 0x4f51aa0 VA: 0x184f51aa0 Token: 0x6000332 Flags: 0xc6
    bool& Equals(object obj);
    // RVA: 0x4f51b30 VA: 0x184f51b30 Token: 0x6000333 Flags: 0x1c6
    bool& Equals(Game.Realm.Map.HomeMarker.RealmMapMarker other);
    // RVA: 0x0 VA: 0x0 Token: 0x6000334 Flags: 0x5c6
    Game.Realm.Map.HomeMarker.RealmMapMarker <Clone>$();
    // RVA: 0x4f52170 VA: 0x184f52170 Token: 0x6000335 Flags: 0x1884
    void& .ctor(Game.Realm.Map.HomeMarker.RealmMapMarker original);
    // RVA: 0x4f51a50 VA: 0x184f51a50 Token: 0x6000336 Flags: 0x86
    void& Deconstruct(Content.Disposable.IDisposableContent`1<...> Content, UnityEngine.Vector3 TargetWorldPosition, bool IsLocked);
}

// TypeDefIndex: 30798 Token: 0x2000083
class Game.Realm.Map.HomeMarker.RealmMarkersPositionUpdater : object {
    int& _iterations; // 0x0
    float& _arrowBaseAngle; // 0x0
    float& _homeMarkerBaseAngle; // 0x0
    float& _homeMarkerSnapAngle; // 0x0
    float& _markerSize; // 0x0
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmGridView _realmGridView; // 0x18
    UnityEngine.RectTransform _screenParent; // 0x20
    UnityEngine.RectTransform _markersContainer; // 0x28
    bool& _needUseInfoPanelAsBorder; // 0x30
    UnityEngine.Camera _camera; // 0x38
    System.Collections.Generic.List`1<...> _activeMarkers; // 0x40
    System.Collections.Generic.Dictionary`2<...> _screenPositions; // 0x48
    System.Collections.Generic.Dictionary`2<...> _targetZoneStates; // 0x50
    UnityEngine.Vector2& _leftDownBorder; // 0x58
    UnityEngine.Vector2& _rightUpBorder; // 0x60
    bool& _isInfoPanelOpened; // 0x68
    // RVA: 0x4f54eb0 VA: 0x184f54eb0 Token: 0x6000355 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.RealmScreenView realmScreenView, Game.Realm.Sectors.RealmGridView realmGridView, UnityEngine.RectTransform screenParent, UnityEngine.RectTransform markersContainer, bool& needUseInfoPanelAsBorder);
    // RVA: 0x4f54940 VA: 0x184f54940 Token: 0x6000356 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f537f0 VA: 0x184f537f0 Token: 0x6000357 Flags: 0x81
    void& ClearMarkers();
    // RVA: 0x4f53890 VA: 0x184f53890 Token: 0x6000358 Flags: 0x81
    void& InitializeMarker(Game.Realm.Map.HomeMarker.RealmMapMarker marker);
    // RVA: 0x4f54530 VA: 0x184f54530 Token: 0x6000359 Flags: 0x81
    void& UpdateMarkerView(Game.Realm.Map.HomeMarker.RealmMapMarker marker);
    // RVA: 0x4f53e10 VA: 0x184f53e10 Token: 0x600035a Flags: 0x81
    void& ResolveCollisions();
    // RVA: 0x4f54e30 VA: 0x184f54e30 Token: 0x600035b Flags: 0x81
    UnityEngine.Vector2& WorldToScreenPosition(UnityEngine.Vector3& worldPosition);
    // RVA: 0x4f53d00 VA: 0x184f53d00 Token: 0x600035c Flags: 0x81
    UnityEngine.Vector2& ParentNormalizedToScreenPosition(UnityEngine.Vector2& parentNormalizedPosition);
    // RVA: 0x4f54410 VA: 0x184f54410 Token: 0x600035d Flags: 0x81
    UnityEngine.Vector2& ScreenToParentNormalizedPosition(UnityEngine.Vector2& screenPosition);
}

// TypeDefIndex: 30799 Token: 0x2000084
class Game.Realm.Map.HomeMarker.RealmSectorMarkerUpdater : object {
    Models.References.Realm.SectorDescription _sectorDescription; // 0x10
    Game.Realm.Map.HomeMarker.RealmSectorMarkerView _view; // 0x18
    Game.Realm.Map.Ownership.RealmMapOwnershipChangesModel _realmMapOwnershipChangesModel; // 0x20
    Game.Global.Clan.ClanEmblemViewDescriptions _clanEmblemViewDescriptions; // 0x28
    Game.Realm.Detail.RealmDetailModel _detailModel; // 0x30
    Game.Global.IRealmInfoSourceModel _realmInfoSourceModel; // 0x38
    Game.Global.RealmInfoModel _realmInfoModel; // 0x40
    bool& _isDetailDistance; // 0x48
    bool& _isInited; // 0x49
    // RVA: 0x4f58ca0 VA: 0x184f58ca0 Token: 0x600035e Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Models.References.Realm.SectorDescription sectorDescription, Game.Realm.Map.HomeMarker.RealmSectorMarkerView view, bool& isBurned, Game.Common.GlobalScreenContent globalScreenContent);
    // RVA: 0x4f58ab0 VA: 0x184f58ab0 Token: 0x600035f Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30800 Token: 0x2000086
class .<>c__DisplayClass1_0 : object {
    System.Collections.Generic.List`1<...> markersContents; // 0x10
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000362 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5bed0 VA: 0x184f5bed0 Token: 0x6000363 Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30801 Token: 0x2000085
class Game.Realm.Map.HomeMarker.RealmSectorMarkersUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f58f90 VA: 0x184f58f90 Token: 0x6000360 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView realmGridView, Game.Common.GlobalScreenContent globalScreenContent, Content.IComponentInstantiateContent`1<...> sectorMarkerContent, UnityEngine.Transform markersParent, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f58f40 VA: 0x184f58f40 Token: 0x6000361 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30802 Token: 0x2000087
class Game.Realm.Map.HomeMarker.RealmAdditionalMarkersView : UnityEngine.MonoBehaviour {
    UnityEngine.GameObject <TaxMarkerContainer>k__BackingField; // 0x20
    UnityEngine.GameObject <MembersContainer>k__BackingField; // 0x28
    System.Collections.Generic.List`1<...> <MemberMarkers>k__BackingField; // 0x30
    UnityEngine.GameObject <SmallSpacer>k__BackingField; // 0x38
    UnityEngine.GameObject <BigSpacer>k__BackingField; // 0x40
    UnityEngine.RectTransform _rectTransform; // 0x48
    UnityEngine.RectTransform _markersContainer; // 0x50
    float& _closeScale; // 0x58
    float& _farScale; // 0x5c
    float& _lastZoom; // 0x60
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000364 Flags: 0x886
    UnityEngine.GameObject get_TaxMarkerContainer();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000365 Flags: 0x881
    void& set_TaxMarkerContainer(UnityEngine.GameObject value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000366 Flags: 0x886
    UnityEngine.GameObject get_MembersContainer();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000367 Flags: 0x881
    void& set_MembersContainer(UnityEngine.GameObject value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000368 Flags: 0x886
    System.Collections.Generic.List`1<...> get_MemberMarkers();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000369 Flags: 0x881
    void& set_MemberMarkers(System.Collections.Generic.List`1<...> value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x600036a Flags: 0x886
    UnityEngine.GameObject get_SmallSpacer();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x600036b Flags: 0x881
    void& set_SmallSpacer(UnityEngine.GameObject value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600036c Flags: 0x886
    UnityEngine.GameObject get_BigSpacer();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x600036d Flags: 0x881
    void& set_BigSpacer(UnityEngine.GameObject value);
    // RVA: 0x4f4cf10 VA: 0x184f4cf10 Token: 0x600036e Flags: 0x86
    void& SetZoom(float& value);
    // RVA: 0x4f4cec0 VA: 0x184f4cec0 Token: 0x600036f Flags: 0x86
    void& SetPosition(UnityEngine.Vector2& position);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000370 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30803 Token: 0x2000088
class Game.Realm.Map.HomeMarker.RealmHomeMarkerView : Game.Realm.Map.HomeMarker.RealmMarkerView {
    UI.CompositeButtonView <CompositeButtonView>k__BackingField; // 0x48
    UnityEngine.RectTransform <HomeMarkersContainer>k__BackingField; // 0x50
    System.Collections.Generic.List`1<...> <HomeMarkers>k__BackingField; // 0x58
    Game.Realm.Map.HomeMarker.RealmMarkerSelectionView <SelectionView>k__BackingField; // 0x60
    Game.Realm.Map.HomeMarker.RealmMarkerAttentionView <AttentionView>k__BackingField; // 0x68
    UnityEngine.RectTransform _arrowTransform; // 0x70
    float& _lastAngle; // 0x78
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000371 Flags: 0x886
    UI.CompositeButtonView get_CompositeButtonView();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x6000372 Flags: 0x881
    void& set_CompositeButtonView(UI.CompositeButtonView value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000373 Flags: 0x886
    UnityEngine.RectTransform get_HomeMarkersContainer();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x6000374 Flags: 0x881
    void& set_HomeMarkersContainer(UnityEngine.RectTransform value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000375 Flags: 0x886
    System.Collections.Generic.List`1<...> get_HomeMarkers();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000376 Flags: 0x881
    void& set_HomeMarkers(System.Collections.Generic.List`1<...> value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x6000377 Flags: 0x886
    Game.Realm.Map.HomeMarker.RealmMarkerSelectionView get_SelectionView();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x6000378 Flags: 0x881
    void& set_SelectionView(Game.Realm.Map.HomeMarker.RealmMarkerSelectionView value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x6000379 Flags: 0x886
    Game.Realm.Map.HomeMarker.RealmMarkerAttentionView get_AttentionView();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x600037a Flags: 0x881
    void& set_AttentionView(Game.Realm.Map.HomeMarker.RealmMarkerAttentionView value);
    // RVA: 0x4f4da70 VA: 0x184f4da70 Token: 0x600037b Flags: 0x86
    void& SetHomeMarkersRotation(float& angle);
    // RVA: 0x4f4da10 VA: 0x184f4da10 Token: 0x600037c Flags: 0x86
    void& SetArrowRotation(float& angle);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600037d Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30804 Token: 0x2000089
class Game.Realm.Map.HomeMarker.RealmLocationMarkerView : Game.Realm.Map.HomeMarker.RealmMarkerView {
    UI.CompositeButtonView <CompositeButtonView>k__BackingField; // 0x48
    UI.ImageView <LocationIcon>k__BackingField; // 0x50
    Game.Realm.Map.HomeMarker.RealmMarkerSelectionView <SelectionView>k__BackingField; // 0x58
    Game.Realm.Map.HomeMarker.RealmMarkerAttentionView <AttentionView>k__BackingField; // 0x60
    // RVA: 0x841560 VA: 0x180841560 Token: 0x600037e Flags: 0x886
    UI.CompositeButtonView get_CompositeButtonView();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x600037f Flags: 0x881
    void& set_CompositeButtonView(UI.CompositeButtonView value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000380 Flags: 0x886
    UI.ImageView get_LocationIcon();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x6000381 Flags: 0x881
    void& set_LocationIcon(UI.ImageView value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000382 Flags: 0x886
    Game.Realm.Map.HomeMarker.RealmMarkerSelectionView get_SelectionView();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000383 Flags: 0x881
    void& set_SelectionView(Game.Realm.Map.HomeMarker.RealmMarkerSelectionView value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x6000384 Flags: 0x886
    Game.Realm.Map.HomeMarker.RealmMarkerAttentionView get_AttentionView();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x6000385 Flags: 0x881
    void& set_AttentionView(Game.Realm.Map.HomeMarker.RealmMarkerAttentionView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000386 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30805 Token: 0x200008a
class Game.Realm.Map.HomeMarker.RealmMarkerAttentionView : UnityEngine.MonoBehaviour {
    UnityEngine.Animation _attentionAnimation; // 0x20
    // RVA: 0x4f53520 VA: 0x184f53520 Token: 0x6000387 Flags: 0x86
    void& SetDrawAttention(bool& state);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000388 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30806 Token: 0x200008c
class .IconState : int& {
    int& value__; // 0x10
    IconState& None; // 0x0
    IconState& Hover; // 0x0
    IconState& Selected; // 0x0
}

// TypeDefIndex: 30807 Token: 0x200008b
class Game.Realm.Map.HomeMarker.RealmMarkerSelectionView : UnityEngine.MonoBehaviour {
    Utils.UiState.EnumStateElement`1<...> _selectionState; // 0x20
    bool& _isSelected; // 0x28
    // RVA: 0x4f535e0 VA: 0x184f535e0 Token: 0x6000389 Flags: 0x86
    void& SetSelectionState(IconState& state);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600038a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30808 Token: 0x200008d
class Game.Realm.Map.HomeMarker.RealmMarkerView : UnityEngine.MonoBehaviour {
    UnityEngine.RectTransform _rectTransform; // 0x20
    float& _closeScale; // 0x28
    float& _farScale; // 0x2c
    UnityEngine.Vector2& _closeOffset; // 0x30
    UnityEngine.Vector2& _farOffset; // 0x38
    float& _lastZoom; // 0x40
    // RVA: 0x4f53790 VA: 0x184f53790 Token: 0x600038b Flags: 0x886
    UnityEngine.Vector2& get_PointOffset();
    // RVA: 0x4f53640 VA: 0x184f53640 Token: 0x600038c Flags: 0x86
    void& SetPosition(UnityEngine.Vector2& viewportPosition);
    // RVA: 0x4f53690 VA: 0x184f53690 Token: 0x600038d Flags: 0x86
    void& SetZoom(float& normalizedValue);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600038e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30809 Token: 0x200008e
class Game.Realm.Map.HomeMarker.RealmMemberMarkerView : UnityEngine.MonoBehaviour {
    UnityEngine.RectTransform <RectTransform>k__BackingField; // 0x20
    UnityEngine.GameObject _gameObject; // 0x28
    ColorTheme.GraphicsPalette _imagePalette; // 0x30
    UnityEngine.UI.Image _image; // 0x38
    Game.Global.Party.ColorPartyViewDescription _colorPartyViewDescription; // 0x40
    System.Nullable`1<...>& _isActive; // 0x48
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x600038f Flags: 0x886
    UnityEngine.RectTransform get_RectTransform();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000390 Flags: 0x881
    void& set_RectTransform(UnityEngine.RectTransform value);
    // RVA: 0x4f550d0 VA: 0x184f550d0 Token: 0x6000391 Flags: 0x86
    void& SetActive(bool& value);
    // RVA: 0x4f55180 VA: 0x184f55180 Token: 0x6000392 Flags: 0x86
    void& SetPartyColor(int& partyIndex);
    // RVA: 0x4f55270 VA: 0x184f55270 Token: 0x6000393 Flags: 0x86
    void& SetSelfColor();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000394 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30810 Token: 0x2000090
class .HasClanState : int& {
    int& value__; // 0x10
    HasClanState& HasClan; // 0x0
    HasClanState& HasNoClan; // 0x0
}

// TypeDefIndex: 30811 Token: 0x2000091
class .BurningState : int& {
    int& value__; // 0x10
    BurningState& Default; // 0x0
    BurningState& Burned; // 0x0
}

// TypeDefIndex: 30812 Token: 0x200008f
class Game.Realm.Map.HomeMarker.RealmSectorMarkerView : UnityEngine.MonoBehaviour {
    Utils.UiState.EnumStateElement`1<...> <State>k__BackingField; // 0x20
    Utils.UiState.EnumStateElement`1<...> <Burn>k__BackingField; // 0x28
    UI.ImageView <Emblem>k__BackingField; // 0x30
    UnityEngine.Localization.Components.LocalizeStringEvent _name; // 0x38
    UI.TextLabel`1<...> <Tier>k__BackingField; // 0x40
    Utils.TweenAnimation.TweenGroup DetailAnimation; // 0x48
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000395 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_State();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000396 Flags: 0x881
    void& set_State(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000397 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_Burn();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000398 Flags: 0x881
    void& set_Burn(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000399 Flags: 0x886
    UI.ImageView get_Emblem();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x600039a Flags: 0x881
    void& set_Emblem(UI.ImageView value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600039b Flags: 0x886
    UI.TextLabel`1<...> get_Tier();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x600039c Flags: 0x881
    void& set_Tier(UI.TextLabel`1<...> value);
    // RVA: 0x4f58f20 VA: 0x184f58f20 Token: 0x600039d Flags: 0x86
    void& SetText(UnityEngine.Localization.LocalizedString name);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600039e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30813 Token: 0x2000092
class Game.Realm.Map.InfoPanel.RealmInfoPanelIntentionUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.Selection.RealmSelection _lastSelection; // 0x18
    // RVA: 0x7aa8b0 VA: 0x1807aa8b0 Token: 0x600039f Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel);
    // RVA: 0x4f4f9e0 VA: 0x184f4f9e0 Token: 0x60003a0 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30814 Token: 0x2000093
class Game.Realm.Map.InfoPanel.RealmSelectionSoundUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x18
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x20
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x28
    Game.Realm.Map.Selection.RealmSelection _selection; // 0x30
    bool& _hasQuickAccessSelection; // 0x38
    bool& _hasHiddenQuickAccessSelection; // 0x39
    // RVA: 0x4f59ee0 VA: 0x184f59ee0 Token: 0x60003a1 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel);
    // RVA: 0x4f59ca0 VA: 0x184f59ca0 Token: 0x60003a2 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30815 Token: 0x2000094
class Game.Realm.Map.InfoPanel.CloseMovableInfoPanelDialogInputUpdater : object {
    InputActions _inputActions; // 0x10
    Game.Global.Settings.InBattleSettingsModel _settingsModel; // 0x18
    Game.Realm.RealmModel _realmModel; // 0x20
    Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel _dialogModel; // 0x28
    // RVA: 0x4f45a90 VA: 0x184f45a90 Token: 0x60003a3 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, InputActions inputActions, Game.Global.Settings.InBattleSettingsModel settingsModel);
    // RVA: 0x4f457a0 VA: 0x184f457a0 Token: 0x60003a4 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30816 Token: 0x2000096
class .<>c__DisplayClass12_0 : object {
    Game.Realm.Map.InfoPanel.ConquestSectorClickInputUpdater <>4__this; // 0x10
    Models.References.Realm.SectorDescription sectorDescription; // 0x18
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60003a8 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5bbc0 VA: 0x184f5bbc0 Token: 0x60003a9 Flags: 0x83
    void& <Update>b__0();
}

// TypeDefIndex: 30817 Token: 0x2000097
class .<SendCancelBet>d__13 : System.ValueType {
    int& <>1__state; // 0x10
    System.Runtime.CompilerServices.AsyncVoidMethodBuilder& <>t__builder; // 0x18
    Game.Realm.Map.InfoPanel.ConquestSectorClickInputUpdater <>4__this; // 0x38
    Models.References.Realm.SectorDescription sectorDescription; // 0x40
    object <>u__1; // 0x48
    // RVA: 0x4f5b730 VA: 0x184f5b730 Token: 0x60003aa Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x8db5f0 VA: 0x1808db5f0 Token: 0x60003ab Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30818 Token: 0x2000095
class Game.Realm.Map.InfoPanel.ConquestSectorClickInputUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Network.Connection.IRoomConnection _regionUser; // 0x18
    Game.Global.Clan.ClanLocalization _clanLocalization; // 0x20
    UI.ClickButtonView _clickButtonView; // 0x28
    System.Action _onOpenConquestDialog; // 0x30
    InputActions _inputActions; // 0x38
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x40
    Game.Global.ModalDialog.ModalDialogModel _modalDialogModel; // 0x48
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x50
    Game.Shared.Models.PersonalNotificationModel _personalNotificationModel; // 0x58
    bool& _isInProgress; // 0x60
    // RVA: 0x4f45f70 VA: 0x184f45f70 Token: 0x60003a5 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Network.Connection.IRoomConnection regionUser, Game.Global.Clan.ClanLocalization clanLocalization, UI.ClickButtonView clickButtonView, System.Action onOpenConquestDialog, InputActions inputActions);
    // RVA: 0x4f45bf0 VA: 0x184f45bf0 Token: 0x60003a6 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f45b20 VA: 0x184f45b20 Token: 0x60003a7 Flags: 0x81
    void& SendCancelBet(Models.References.Realm.SectorDescription sectorDescription);
}

// TypeDefIndex: 30819 Token: 0x2000098
class Game.Realm.Map.InfoPanel.InfoPanelDialogInputHandler : object {
    Game.Global.GlobalModel _globalModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x20
    Game.Global.Party.PartyModel _partyModel; // 0x28
    Game.Shared.NetworkStatusModel _networkStatusModel; // 0x30
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x38
    Game.Global.Localization.GlobalLocalizationKeys _globalLocalizationKeys; // 0x40
    Game.Battle.Inputs.InputModel _surrenderToFedsInputModel; // 0x48
    Game.Global.FeatureToggles.FeatureTogglesScriptableObject _featureToggles; // 0x50
    Game.Global.ContextActions.GeneralContextActionRules _contextActionRules; // 0x58
    Game.Global.Notification.LocationConnectionLimitNotifier _connectionLimitNotifier; // 0x60
    bool& _isInProgress; // 0x68
    System.ValueTuple`2<...>[] <Handlers>k__BackingField; // 0x70
    // RVA: 0x4f47640 VA: 0x184f47640 Token: 0x60003ac Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, InputActions inputActions, Game.Shared.NetworkStatusModel networkStatusModel, Network.Connection.IRoomConnection regionUser, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view, Game.Global.Clan.ClanLocalization clanLocalization, bool& isMovableDialog, Game.Global.Localization.GlobalLocalizationKeys globalLocalizationKeys, Game.Global.FeatureToggles.FeatureTogglesScriptableObject featureToggles, Game.Global.ContextActions.GeneralContextActionRules contextActionRules);
    // RVA: 0x4f46f90 VA: 0x184f46f90 Token: 0x60003ad Flags: 0x81
    void& OnPrisonButtonClicked();
    // RVA: 0x4f47060 VA: 0x184f47060 Token: 0x60003ae Flags: 0x81
    void& OpenBuySettlementDialog();
    // RVA: 0x4f47120 VA: 0x184f47120 Token: 0x60003af Flags: 0x81
    void& ReportSettlementName();
    // RVA: 0x4f465c0 VA: 0x184f465c0 Token: 0x60003b0 Flags: 0x81
    void& CloseDialog();
    // RVA: 0x4f46bf0 VA: 0x184f46bf0 Token: 0x60003b1 Flags: 0x81
    void& OnEnterButtonClicked();
    // RVA: 0x4f473b0 VA: 0x184f473b0 Token: 0x60003b2 Flags: 0x81
    void& VisitLocation(Game.Global.FeatureToggles.PlaytestVisitCityMode& cityMode);
    // RVA: 0x4f46fc0 VA: 0x184f46fc0 Token: 0x60003b3 Flags: 0x81
    void& OnSoloButtonClicked();
    // RVA: 0x4f46da0 VA: 0x184f46da0 Token: 0x60003b4 Flags: 0x81
    void& OnPartyButtonClicked();
    // RVA: 0x4f47230 VA: 0x184f47230 Token: 0x60003b5 Flags: 0x81
    bool& TryNotifyConnectionLimit(bool& isPartyEnter);
    // RVA: 0x4f46b70 VA: 0x184f46b70 Token: 0x60003b6 Flags: 0x81
    bool& IsSelfSettlement(Models.References.Realm.SectorDescription sector, Models.References.SettlementDescription settlement);
    // RVA: 0x4f46610 VA: 0x184f46610 Token: 0x60003b7 Flags: 0x81
    void& EnterBattleWithParty();
    // RVA: 0x4f46770 VA: 0x184f46770 Token: 0x60003b8 Flags: 0x81
    void& EnterBattle(bool& isPartyButton);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x60003b9 Flags: 0x9e6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x7e3ab0 VA: 0x1807e3ab0 Token: 0x60003ba Flags: 0x9e6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 30820 Token: 0x2000099
class Game.Realm.Map.InfoPanel.InfoPanelDialogPointerUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x18
    System.Nullable`1<...>& _isEnterActive; // 0x20
    System.Nullable`1<...>& _isSoloActive; // 0x22
    System.Nullable`1<...>& _isPartyActive; // 0x24
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60003bb Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view);
    // RVA: 0x4f483f0 VA: 0x184f483f0 Token: 0x60003bc Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30821 Token: 0x200009a
class Game.Realm.Map.InfoPanel.InfoPanelDialogPositionUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmGridView _gridView; // 0x18
    UnityEngine.Camera _camera; // 0x20
    UnityEngine.RectTransform _view; // 0x28
    Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel _model; // 0x30
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x38
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x40
    Game.Realm.Map.Selection.RealmSelection _selection; // 0x48
    Game.Global.Ui.HorizontalAnchor& _horizontalAnchor; // 0x50
    bool& _wasInScreen; // 0x54
    // RVA: 0x4f48ee0 VA: 0x184f48ee0 Token: 0x60003bd Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view, Game.Realm.Sectors.RealmGridView gridView, UnityEngine.Camera camera, Game.Global.Settings.GameSettingsModel gameSettings, Game.Global.StreamerMode.StreamerModeModel streamerModeModel);
    // RVA: 0x4f48700 VA: 0x184f48700 Token: 0x60003be Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30822 Token: 0x200009c
class .<>c__DisplayClass5_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    Inputs.InputHandlersManager inputHandlersManager; // 0x18
    Content.Disposable.IDisposableContent`1<...> content; // 0x20
    Inputs.IInputHandler handler; // 0x28
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60003c1 Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f5c140 VA: 0x184f5c140 Token: 0x60003c2 Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30823 Token: 0x200009b
class Game.Realm.Map.InfoPanel.InfoPanelDialogUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel _dialogModel; // 0x18
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x20
    Game.Realm.RealmModel _realmModel; // 0x28
    Game.Global.FeatureToggles.FeatureTogglesScriptableObject _featureToggles; // 0x30
    // RVA: 0x4f491f0 VA: 0x184f491f0 Token: 0x60003bf Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent realmScreenContent, Game.Common.GlobalScreenContent globalScreenContent, Game.Realm.Sectors.RealmGridView realmGridView, UnityEngine.Transform dialogContainer, Core.IRegisterDisposable registerDisposable, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Game.Shared.NetworkStatusModel networkStatusModel, Network.Connections.IRoomConnections roomConnections);
    // RVA: 0x4f49000 VA: 0x184f49000 Token: 0x60003c0 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30824 Token: 0x200009d
class Game.Realm.Map.InfoPanel.InfoPanelEnableUpdater : object {
    Game.Global.GlobalModel _globalModel; // 0x10
    Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel _infoPanelDialogModel; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60003c3 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel infoPanelDialogModel);
    // RVA: 0x4f49b90 VA: 0x184f49b90 Token: 0x60003c4 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f49b40 VA: 0x184f49b40 Token: 0x60003c5 Flags: 0x81
    bool& IsEnabled();
}

// TypeDefIndex: 30825 Token: 0x200009e
class Game.Realm.Map.InfoPanel.InfoPanelLocationEnterUpdater : object {
    Game.Shared.NetworkStatusModel _networkStatusModel; // 0x10
    Game.Global.Party.PartyModel _partyModel; // 0x18
    Game.Global.GlobalModel _globalModel; // 0x20
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x28
    Game.Realm.RealmModel _realmModel; // 0x30
    Game.Realm.RealmLocalizationKeys _localizationKeys; // 0x38
    // RVA: 0x4f49e90 VA: 0x184f49e90 Token: 0x60003c6 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Shared.NetworkStatusModel networkStatusModel, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view, Game.Realm.RealmLocalizationKeys localizationKeys);
    // RVA: 0x4f49be0 VA: 0x184f49be0 Token: 0x60003c7 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30826 Token: 0x200009f
class Game.Realm.Map.InfoPanel.InfoPanelPartyBonusUpdater : object {
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Global.Party.PartyModel _partyModel; // 0x20
    Game.Global.Codex.CodexBuffsViewDescriptions _buffsViewDescriptions; // 0x28
    System.Nullable`1<...>& _partySize; // 0x30
    // RVA: 0x948e10 VA: 0x180948e10 Token: 0x60003c8 Flags: 0x1886
    void& .ctor(Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view, Game.Realm.RealmModel realmModel, Game.Global.Party.PartyModel partyModel, Game.Global.Codex.CodexBuffsViewDescriptions buffsViewDescriptions);
    // RVA: 0x4f4a040 VA: 0x184f4a040 Token: 0x60003c9 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f49f90 VA: 0x184f49f90 Token: 0x60003ca Flags: 0x81
    void& SetBuff(Game.Global.UI.PercentBuffView view, Game.Global.Codex.CodexBuffsDescription description, float& value, ModifierState& state);
}

// TypeDefIndex: 30827 Token: 0x20000a0
class Game.Realm.Map.InfoPanel.InfoPanelTwoButtonsEnterUpdater : object {
    Game.Shared.NetworkStatusModel _networkStatusModel; // 0x10
    Game.Global.GlobalModel _globalModel; // 0x18
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x20
    Game.Realm.RealmModel _realmModel; // 0x28
    Game.Realm.RealmLocalizationKeys _localizationKeys; // 0x30
    Game.Global.Party.PartyModel _partyModel; // 0x38
    Game.Global.RealmInfoModel _realmInfoModel; // 0x40
    // RVA: 0x4f65ed0 VA: 0x184f65ed0 Token: 0x60003cb Flags: 0x1886
    void& .ctor(Game.Shared.NetworkStatusModel networkStatusModel, Game.Global.GlobalModel globalModel, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view, Game.Realm.RealmModel realmModel, Game.Realm.RealmLocalizationKeys localizationKeys);
    // RVA: 0x4f65a90 VA: 0x184f65a90 Token: 0x60003cc Flags: 0x1e6
    void& Update();
    // RVA: 0x4f65a60 VA: 0x184f65a60 Token: 0x60003cd Flags: 0x81
    void& SetEnterButtonState(UI.ClickableButtonWithLoadingView buttonView, bool& isLoading);
    // RVA: 0x4f658b0 VA: 0x184f658b0 Token: 0x60003ce Flags: 0x81
    bool& HasAnyMemberInRealm();
}

// TypeDefIndex: 30828 Token: 0x20000a1
class Game.Realm.Map.InfoPanel.InfoPanelDialogPoliceUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoModuleView _view; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60003cf Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoModuleView view);
    // RVA: 0x4f63270 VA: 0x184f63270 Token: 0x60003d0 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30829 Token: 0x20000a2
class Game.Realm.Map.InfoPanel.InfoPanelDialogPrisonUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60003d1 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view);
    // RVA: 0x4f63320 VA: 0x184f63320 Token: 0x60003d2 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30830 Token: 0x20000a3
class Game.Realm.Map.InfoPanel.InfoPanelDialogSelectionsUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView _view; // 0x18
    Core.Updater.IUpdater _updater; // 0x20
    Game.Realm.Map.Selection.RealmSelection _lastSelection; // 0x28
    // RVA: 0x4f63550 VA: 0x184f63550 Token: 0x60003d3 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Shared.NetworkStatusModel networkStatusModel, Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView view, Game.Common.GlobalScreenContent globalScreenContent, Game.Realm.RealmScreenContent realmScreenContent);
    // RVA: 0x4f63460 VA: 0x184f63460 Token: 0x60003d4 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30831 Token: 0x20000a4
class Game.Realm.Map.InfoPanel.InfoPanelLocationViewUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoModuleView _view; // 0x18
    Models.References.Location.LocationDescription _locationDescription; // 0x20
    // RVA: 0x92afe0 VA: 0x18092afe0 Token: 0x60003d5 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoModuleView view, Models.References.Location.LocationDescription locationDescription);
    // RVA: 0x4f643d0 VA: 0x184f643d0 Token: 0x60003d6 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30832 Token: 0x20000a5
class Game.Realm.Map.InfoPanel.RealmInfoDescriptionView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    UnityEngine.Localization.Components.LocalizeStringEvent _description; // 0x30
    // RVA: 0x35b92f0 VA: 0x1835b92f0 Token: 0x60003d7 Flags: 0x86
    void& SetDescription(UnityEngine.Localization.LocalizedString description);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003d8 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30833 Token: 0x20000a6
class Game.Realm.Map.InfoPanel.RealmInfoPartyBonusView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    Utils.UiState.StateElementBase <BuffState>k__BackingField; // 0x30
    Game.Global.UI.PercentBuffView <AuthorityBonus>k__BackingField; // 0x38
    Game.Global.UI.PercentBuffView <LootBonus>k__BackingField; // 0x40
    Game.Global.UI.PercentBuffView <CargoBonus>k__BackingField; // 0x48
    Game.Global.UI.PercentBuffView <SellingItemBonus>k__BackingField; // 0x50
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60003d9 Flags: 0x886
    Utils.UiState.StateElementBase get_BuffState();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60003da Flags: 0x881
    void& set_BuffState(Utils.UiState.StateElementBase value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60003db Flags: 0x886
    Game.Global.UI.PercentBuffView get_AuthorityBonus();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60003dc Flags: 0x881
    void& set_AuthorityBonus(Game.Global.UI.PercentBuffView value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60003dd Flags: 0x886
    Game.Global.UI.PercentBuffView get_LootBonus();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x60003de Flags: 0x881
    void& set_LootBonus(Game.Global.UI.PercentBuffView value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60003df Flags: 0x886
    Game.Global.UI.PercentBuffView get_CargoBonus();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x60003e0 Flags: 0x881
    void& set_CargoBonus(Game.Global.UI.PercentBuffView value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x60003e1 Flags: 0x886
    Game.Global.UI.PercentBuffView get_SellingItemBonus();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x60003e2 Flags: 0x881
    void& set_SellingItemBonus(Game.Global.UI.PercentBuffView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003e3 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30834 Token: 0x20000a8
class .PopulationState : int& {
    int& value__; // 0x10
    PopulationState& NoOwner; // 0x0
    PopulationState& HasOwner; // 0x0
    PopulationState& Full; // 0x0
}

// TypeDefIndex: 30835 Token: 0x20000a7
class Game.Realm.Map.InfoPanel.RealmInfoPopulationView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    string _hiddenCount; // 0x0
    TMPro.TMP_Text _countText; // 0x30
    TMPro.TMP_Text _maxCountText; // 0x38
    Utils.UiState.EnumStateElement`1<...> _state; // 0x40
    // RVA: 0x4f68830 VA: 0x184f68830 Token: 0x60003e4 Flags: 0x86
    void& Set(int& count, int& maxCount, bool& hasOwner);
    // RVA: 0x4f68760 VA: 0x184f68760 Token: 0x60003e5 Flags: 0x86
    void& SetHidden(int& maxCount, bool& hasOwner);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003e6 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30836 Token: 0x20000aa
class .SettlementOwnerState : int& {
    int& value__; // 0x10
    SettlementOwnerState& HasNoOwner; // 0x0
    SettlementOwnerState& HasOwner; // 0x0
}

// TypeDefIndex: 30837 Token: 0x20000a9
class Game.Realm.Map.InfoPanel.RealmInfoSettlementOwnerView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    UI.CompositeButtonView <SettlementButton>k__BackingField; // 0x30
    UI.TextLabel`2<...> _settlementOwner; // 0x38
    Utils.UiState.EnumStateElement`1<...> <OwnerState>k__BackingField; // 0x40
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60003e7 Flags: 0x886
    UI.CompositeButtonView get_SettlementButton();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60003e8 Flags: 0x881
    void& set_SettlementButton(UI.CompositeButtonView value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60003e9 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_OwnerState();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x60003ea Flags: 0x881
    void& set_OwnerState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x4f68980 VA: 0x184f68980 Token: 0x60003eb Flags: 0x86
    void& SetSettlementOwner(string tag, string name);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003ec Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30838 Token: 0x20000ac
class .TitleType : int& {
    int& value__; // 0x10
    TitleType& Location; // 0x0
    TitleType& Settlement; // 0x0
    TitleType& Sector; // 0x0
    TitleType& Building; // 0x0
}

// TypeDefIndex: 30839 Token: 0x20000ad
class .SettlementNameType : int& {
    int& value__; // 0x10
    SettlementNameType& Default; // 0x0
    SettlementNameType& Custom; // 0x0
}

// TypeDefIndex: 30840 Token: 0x20000ab
class Game.Realm.Map.InfoPanel.RealmInfoTitleView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    UnityEngine.Localization.Components.LocalizeStringEvent _title; // 0x30
    UI.TextLabel`2<...> _settlementDefaultName; // 0x38
    TMPro.TMP_Text _settlementCustomName; // 0x40
    Utils.UiState.EnumStateElement`1<...> _titleTypeState; // 0x48
    Utils.UiState.EnumStateElement`1<...> _settlementNameType; // 0x50
    UnityEngine.UI.Image _buildingImage; // 0x58
    // RVA: 0x4f68a90 VA: 0x184f68a90 Token: 0x60003ed Flags: 0x86
    void& SetLocation(UnityEngine.Localization.LocalizedString name);
    // RVA: 0x4f68b00 VA: 0x184f68b00 Token: 0x60003ee Flags: 0x86
    void& SetSector(UnityEngine.Localization.LocalizedString name);
    // RVA: 0x4f68c20 VA: 0x184f68c20 Token: 0x60003ef Flags: 0x86
    void& SetSettlement(UnityEngine.Localization.LocalizedString name, string number);
    // RVA: 0x4f68b80 VA: 0x184f68b80 Token: 0x60003f0 Flags: 0x86
    void& SetSettlement(string settlementName);
    // RVA: 0x4f689f0 VA: 0x184f689f0 Token: 0x60003f1 Flags: 0x86
    void& SetBuilding(UnityEngine.Localization.LocalizedString name, UnityEngine.Sprite icon);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003f2 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30841 Token: 0x20000ae
class Game.Realm.Map.InfoPanel.RealmInfoTwoButtonsEnterView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    UI.ClickableButtonWithLoadingView <SoloButtonView>k__BackingField; // 0x30
    UI.ClickableButtonWithLoadingView <PartyButtonView>k__BackingField; // 0x38
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60003f3 Flags: 0x886
    UI.ClickableButtonWithLoadingView get_SoloButtonView();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60003f4 Flags: 0x881
    void& set_SoloButtonView(UI.ClickableButtonWithLoadingView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60003f5 Flags: 0x886
    UI.ClickableButtonWithLoadingView get_PartyButtonView();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60003f6 Flags: 0x881
    void& set_PartyButtonView(UI.ClickableButtonWithLoadingView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003f7 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30842 Token: 0x20000af
class Game.Realm.Map.InfoPanel.RealmInfoModuleView : UnityEngine.MonoBehaviour {
    UnityEngine.GameObject _content; // 0x20
    System.Nullable`1<...>& _isActive; // 0x28
    // RVA: 0x4f686b0 VA: 0x184f686b0 Token: 0x60003f8 Flags: 0x86
    void& SetActive(bool& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60003f9 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30843 Token: 0x20000b0
class Game.Realm.Map.InfoPanel.RealmInfoPanelDialogView : UnityEngine.MonoBehaviour {
    UI.CompositeButtonView <Close>k__BackingField; // 0x20
    Game.Realm.Map.InfoPanel.RealmInfoTitleView <Title>k__BackingField; // 0x28
    Game.Realm.Map.InfoPanel.RealmInfoPopulationView <PopulationView>k__BackingField; // 0x30
    Game.Realm.Map.InfoPanel.RealmInfoDescriptionView <Description>k__BackingField; // 0x38
    Game.Realm.Map.InfoPanel.View.Module.RealmInfoBonusView[] <BuildingBonusViews>k__BackingField; // 0x40
    Game.Realm.Map.InfoPanel.View.Module.RealmInfoProtectView <Protect>k__BackingField; // 0x48
    Game.Realm.Map.InfoPanel.RealmInfoSettlementOwnerView <InfoSettlementOwner>k__BackingField; // 0x50
    Game.Realm.Map.InfoPanel.RealmInfoTwoButtonsEnterView <TwoButtonsEnter>k__BackingField; // 0x58
    UI.ClickableButtonWithLoadingView <ButtonEnter>k__BackingField; // 0x60
    Utils.UiState.EnumStateElement`1<...> <ButtonEnterPlaytestState>k__BackingField; // 0x68
    UI.ClickableButtonWithLoadingView <ButtonEnterSolo>k__BackingField; // 0x70
    Game.Realm.Map.InfoPanel.RealmInfoPartyBonusView <PartyBonus>k__BackingField; // 0x78
    UI.ClickButtonView <PrisonEnter>k__BackingField; // 0x80
    Utils.UiState.EnumStateElement`1<...> <LocationCityDescription>k__BackingField; // 0x88
    Game.Realm.Map.InfoPanel.RealmInfoDescriptionView <AttentionPanel>k__BackingField; // 0x90
    UI.CompositeButtonView <ComplainButton>k__BackingField; // 0x98
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60003fa Flags: 0x886
    UI.CompositeButtonView get_Close();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60003fb Flags: 0x881
    void& set_Close(UI.CompositeButtonView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60003fc Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoTitleView get_Title();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60003fd Flags: 0x881
    void& set_Title(Game.Realm.Map.InfoPanel.RealmInfoTitleView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60003fe Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoPopulationView get_PopulationView();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60003ff Flags: 0x881
    void& set_PopulationView(Game.Realm.Map.InfoPanel.RealmInfoPopulationView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000400 Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoDescriptionView get_Description();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000401 Flags: 0x881
    void& set_Description(Game.Realm.Map.InfoPanel.RealmInfoDescriptionView value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000402 Flags: 0x886
    Game.Realm.Map.InfoPanel.View.Module.RealmInfoBonusView[] get_BuildingBonusViews();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000403 Flags: 0x881
    void& set_BuildingBonusViews(Game.Realm.Map.InfoPanel.View.Module.RealmInfoBonusView[] value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000404 Flags: 0x886
    Game.Realm.Map.InfoPanel.View.Module.RealmInfoProtectView get_Protect();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x6000405 Flags: 0x881
    void& set_Protect(Game.Realm.Map.InfoPanel.View.Module.RealmInfoProtectView value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000406 Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoSettlementOwnerView get_InfoSettlementOwner();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x6000407 Flags: 0x881
    void& set_InfoSettlementOwner(Game.Realm.Map.InfoPanel.RealmInfoSettlementOwnerView value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000408 Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoTwoButtonsEnterView get_TwoButtonsEnter();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000409 Flags: 0x881
    void& set_TwoButtonsEnter(Game.Realm.Map.InfoPanel.RealmInfoTwoButtonsEnterView value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x600040a Flags: 0x886
    UI.ClickableButtonWithLoadingView get_ButtonEnter();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x600040b Flags: 0x881
    void& set_ButtonEnter(UI.ClickableButtonWithLoadingView value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x600040c Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_ButtonEnterPlaytestState();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x600040d Flags: 0x881
    void& set_ButtonEnterPlaytestState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x600040e Flags: 0x886
    UI.ClickableButtonWithLoadingView get_ButtonEnterSolo();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x600040f Flags: 0x881
    void& set_ButtonEnterSolo(UI.ClickableButtonWithLoadingView value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x6000410 Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoPartyBonusView get_PartyBonus();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x6000411 Flags: 0x881
    void& set_PartyBonus(Game.Realm.Map.InfoPanel.RealmInfoPartyBonusView value);
    // RVA: 0x925800 VA: 0x180925800 Token: 0x6000412 Flags: 0x886
    UI.ClickButtonView get_PrisonEnter();
    // RVA: 0x9273d0 VA: 0x1809273d0 Token: 0x6000413 Flags: 0x881
    void& set_PrisonEnter(UI.ClickButtonView value);
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x6000414 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_LocationCityDescription();
    // RVA: 0x8e1d60 VA: 0x1808e1d60 Token: 0x6000415 Flags: 0x881
    void& set_LocationCityDescription(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x6000416 Flags: 0x886
    Game.Realm.Map.InfoPanel.RealmInfoDescriptionView get_AttentionPanel();
    // RVA: 0x7aafd0 VA: 0x1807aafd0 Token: 0x6000417 Flags: 0x881
    void& set_AttentionPanel(Game.Realm.Map.InfoPanel.RealmInfoDescriptionView value);
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x6000418 Flags: 0x886
    UI.CompositeButtonView get_ComplainButton();
    // RVA: 0x9274e0 VA: 0x1809274e0 Token: 0x6000419 Flags: 0x881
    void& set_ComplainButton(UI.CompositeButtonView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600041a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30844 Token: 0x20000b1
class Game.Realm.Map.InfoPanel.LocationTier : int& {
    int& value__; // 0x10
    Game.Realm.Map.InfoPanel.LocationTier& None; // 0x0
    Game.Realm.Map.InfoPanel.LocationTier& Tier1; // 0x0
    Game.Realm.Map.InfoPanel.LocationTier& Tier2; // 0x0
    Game.Realm.Map.InfoPanel.LocationTier& Tier3; // 0x0
}

// TypeDefIndex: 30845 Token: 0x20000b2
class Game.Realm.Map.InfoPanel.LocationCity : int& {
    int& value__; // 0x10
    Game.Realm.Map.InfoPanel.LocationCity& None; // 0x0
    Game.Realm.Map.InfoPanel.LocationCity& City; // 0x0
    Game.Realm.Map.InfoPanel.LocationCity& Hub; // 0x0
    Game.Realm.Map.InfoPanel.LocationCity& SectorCenter; // 0x0
    Game.Realm.Map.InfoPanel.LocationCity& Prison; // 0x0
}

// TypeDefIndex: 30846 Token: 0x20000b3
class Game.Realm.Map.InfoPanel.View.Module.RealmInfoBonusView : Game.Realm.Map.InfoPanel.RealmInfoModuleView {
    UnityEngine.Localization.Components.LocalizeStringEvent _settlerBonusLocalize; // 0x30
    UnityEngine.Localization.SmartFormat.PersistentVariables.Variable`1<...> _traderDiscount; // 0x38
    UnityEngine.Localization.SmartFormat.PersistentVariables.Variable`1<...> _bonusRewardProbability; // 0x40
    UnityEngine.Localization.SmartFormat.PersistentVariables.Variable`1<...> _sellingBonus; // 0x48
    bool& _localizationIsInitialized; // 0x50
    // RVA: 0x4f68520 VA: 0x184f68520 Token: 0x600041b Flags: 0x86
    void& SetLocalize(UnityEngine.Localization.LocalizedString localizedString);
    // RVA: 0x4f683f0 VA: 0x184f683f0 Token: 0x600041c Flags: 0x86
    void& SetBuilding(Game.Realm.SettlementBuilding.SettlementBuildingViewDescription buildingViewDescription, Models.References.SettlementBuilding.SettlementBuildingBonusDescription bonus);
    // RVA: 0x4f685b0 VA: 0x184f685b0 Token: 0x600041d Flags: 0x86
    void& SetSellingBonus(UnityEngine.Localization.LocalizedString localizedString, int& bonus);
    // RVA: 0x4f68260 VA: 0x184f68260 Token: 0x600041e Flags: 0x81
    void& InitLocalizationKeys();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600041f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30847 Token: 0x20000b5
class .ProtectorState : int& {
    int& value__; // 0x10
    ProtectorState& HasNoClan; // 0x0
    ProtectorState& HasClan; // 0x0
}

// TypeDefIndex: 30848 Token: 0x20000b6
class .ActiveState : int& {
    int& value__; // 0x10
    ActiveState& Active; // 0x0
    ActiveState& Inactive; // 0x0
}

// TypeDefIndex: 30849 Token: 0x20000b4
class Game.Realm.Map.InfoPanel.View.Module.RealmInfoProtectView : UnityEngine.MonoBehaviour {
    UI.TextLabel`2<...> <NameWithTag>k__BackingField; // 0x20
    UI.ClickButtonView <BetButton>k__BackingField; // 0x28
    UnityEngine.Localization.Components.LocalizeStringEvent <BetButtonText>k__BackingField; // 0x30
    Utils.UiState.EnumStateElement`1<...> <IsActiveState>k__BackingField; // 0x38
    UI.ImageView <Emblem>k__BackingField; // 0x40
    Utils.UiState.StateGroup _protectorStateGroup; // 0x48
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000420 Flags: 0x886
    UI.TextLabel`2<...> get_NameWithTag();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000421 Flags: 0x881
    void& set_NameWithTag(UI.TextLabel`2<...> value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000422 Flags: 0x886
    UI.ClickButtonView get_BetButton();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000423 Flags: 0x881
    void& set_BetButton(UI.ClickButtonView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000424 Flags: 0x886
    UnityEngine.Localization.Components.LocalizeStringEvent get_BetButtonText();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000425 Flags: 0x881
    void& set_BetButtonText(UnityEngine.Localization.Components.LocalizeStringEvent value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000426 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_IsActiveState();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x6000427 Flags: 0x881
    void& set_IsActiveState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x6000428 Flags: 0x886
    UI.ImageView get_Emblem();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000429 Flags: 0x881
    void& set_Emblem(UI.ImageView value);
    // RVA: 0x35769d0 VA: 0x1835769d0 Token: 0x600042a Flags: 0x86
    void& SetState(ProtectorState& protectorState);
    // RVA: 0x4f68920 VA: 0x184f68920 Token: 0x600042b Flags: 0x86
    void& SetActive(bool& value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x600042c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30850 Token: 0x20000b7
class Game.Realm.Map.InfoPanel.Module.InfoPanelSettlementNameReportUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.RealmInfoModel _realmInfoModel; // 0x18
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x20
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x28
    Game.Global.ContextActions.GeneralContextActionRules _contextActionRules; // 0x30
    UI.CompositeButtonView _button; // 0x38
    bool& _isVisible; // 0x40
    bool& _isInteractable; // 0x41
    // RVA: 0x4f64ac0 VA: 0x184f64ac0 Token: 0x600042d Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Global.ContextActions.GeneralContextActionRules contextActionRules, UI.CompositeButtonView button);
    // RVA: 0x4f64950 VA: 0x184f64950 Token: 0x600042e Flags: 0x1e6
    void& Update();
    // RVA: 0x4f64920 VA: 0x184f64920 Token: 0x600042f Flags: 0x81
    void& SetInteractable(bool& isInteractable);
}

// TypeDefIndex: 30851 Token: 0x20000b8
class Game.Realm.Map.InfoPanel.Module.InfoPanelTitleUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.RealmInfoModel _realmInfoModel; // 0x18
    Game.Realm.Map.InfoPanel.RealmInfoTitleView _view; // 0x20
    Game.Global.LocationNameViewDescriptions _locationNameViewDescriptions; // 0x28
    Game.Global.Sectors.SectorsViewDescription _sectorsViewDescription; // 0x30
    Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions _buildingViewDescriptions; // 0x38
    UI.Text`1<...> _sectorCenterHeader; // 0x40
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x48
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x50
    UI.Text _hiddenInfoLabel; // 0x58
    string _hiddenInfo; // 0x60
    // RVA: 0x4f65700 VA: 0x184f65700 Token: 0x6000430 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoTitleView view, Game.Common.GlobalScreenContent globalScreenContent, Game.Realm.RealmScreenContent realmScreenContent);
    // RVA: 0x4f65040 VA: 0x184f65040 Token: 0x6000431 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30852 Token: 0x20000b9
class Game.Realm.Map.InfoPanel.Updater.Module.InfoPanelBuildingBonusUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.View.Module.RealmInfoBonusView[] _views; // 0x18
    Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions _buildingViewDescriptions; // 0x20
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x28
    Game.Realm.RealmLocalizationKeys _localizationKeys; // 0x30
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x38
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x40
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x48
    // RVA: 0x4f62260 VA: 0x184f62260 Token: 0x6000432 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.View.Module.RealmInfoBonusView[] views, Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions buildingViewDescriptions, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions, Game.Realm.RealmLocalizationKeys localizationKeys);
    // RVA: 0x4f61930 VA: 0x184f61930 Token: 0x6000433 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30853 Token: 0x20000ba
class Game.Realm.Map.InfoPanel.Updater.Module.InfoPanelDefenderViewUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x18
    Game.Realm.Map.InfoPanel.View.Module.RealmInfoProtectView _view; // 0x20
    Game.Global.Clan.ClanLocalization _clanLocalization; // 0x28
    Game.Global.Clan.ClanEmblemViewDescriptions _clanEmblemViewDescriptions; // 0x30
    Game.Global.RealmInfoModel _realmInfoModel; // 0x38
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x40
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x48
    string _hiddenInfo; // 0x50
    Models.References.Realm.SectorDescription _lastSectorDescription; // 0x58
    Game.Global.Clan.Model.ClanBattleBetModel _betModel; // 0x60
    // RVA: 0x4f62b80 VA: 0x184f62b80 Token: 0x6000434 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Global.Clan.Model.ClanModel clanModel, Game.Realm.Map.InfoPanel.View.Module.RealmInfoProtectView view, Game.Common.GlobalScreenContent globalScreenContent);
    // RVA: 0x4f62560 VA: 0x184f62560 Token: 0x6000435 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f62400 VA: 0x184f62400 Token: 0x6000436 Flags: 0x81
    void& UpdateClan(Game.Global.RealmInfo.ClanConquestSectorModel& clanConquestSectorModel);
    // RVA: 0x4f62350 VA: 0x184f62350 Token: 0x6000437 Flags: 0x81
    void& HideClan();
}

// TypeDefIndex: 30854 Token: 0x20000bb
class Game.Realm.Map.InfoPanel.Updater.Module.InfoPanelDescriptionUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoDescriptionView _view; // 0x18
    Game.Realm.Map.InfoPanel.RealmInfoDescriptionView _attentionView; // 0x20
    Game.Global.LocationNameViewDescriptions _locationNameViewDescriptions; // 0x28
    Game.Global.Sectors.SectorsViewDescription _sectorsViewDescription; // 0x30
    Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions _buildingViewDescriptions; // 0x38
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x40
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x48
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _regionUserSettlementModel; // 0x50
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x58
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x60
    // RVA: 0x4f630b0 VA: 0x184f630b0 Token: 0x6000438 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoDescriptionView view, Game.Realm.Map.InfoPanel.RealmInfoDescriptionView attentionView, Game.Common.GlobalScreenContent globalScreenContent, Game.Realm.SettlementBuilding.SettlementBuildingViewDescriptions buildingViewDescriptions);
    // RVA: 0x4f62cc0 VA: 0x184f62cc0 Token: 0x6000439 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30855 Token: 0x20000bc
class Game.Realm.Map.InfoPanel.Updater.Module.InfoPanelLocationStateUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Utils.UiState.EnumStateElement`1<...> _location; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x600043a Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Utils.UiState.EnumStateElement`1<...> location);
    // RVA: 0x4f64210 VA: 0x184f64210 Token: 0x600043b Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30856 Token: 0x20000bd
class Game.Realm.Map.InfoPanel.Updater.Module.InfoPanelPopulationUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.InfoPanel.RealmInfoPopulationView _view; // 0x18
    Game.Global.IRealmInfoSourceModel _realmInfoSourceModel; // 0x20
    Game.Global.RealmInfoModel _realmInfoModel; // 0x28
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x30
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x38
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x40
    // RVA: 0x4f64840 VA: 0x184f64840 Token: 0x600043c Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoPopulationView view);
    // RVA: 0x4f64460 VA: 0x184f64460 Token: 0x600043d Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30857 Token: 0x20000be
class Game.Realm.Map.InfoPanel.Updater.Module.InfoPanelSettlementOwnerUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.GlobalModel _globalModel; // 0x18
    Game.Realm.Map.InfoPanel.RealmInfoSettlementOwnerView _ownerView; // 0x20
    Game.Shared.NetworkStatusModel _networkStatusModel; // 0x28
    Game.Global.RealmInfoModel _realmInfoModel; // 0x30
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x38
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x40
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x48
    string _hiddenInfo; // 0x50
    // RVA: 0x4f64f20 VA: 0x184f64f20 Token: 0x600043e Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Map.InfoPanel.RealmInfoSettlementOwnerView ownerView, Game.Shared.NetworkStatusModel networkStatusModel, UI.Text hiddenInfoLabel);
    // RVA: 0x4f64bb0 VA: 0x184f64bb0 Token: 0x600043f Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30858 Token: 0x20000bf
class Game.Realm.Map.InfoPanel.Model.InfoPanelDialogModel : Game.Shared.Models.Screens.ScreenModel {
    Game.Global.Ui.TooltipMarginModel <Margin>k__BackingField; // 0x18
    UnityEngine.Rect& <Rect>k__BackingField; // 0x20
    UnityEngine.Localization.LocalizedString <EnterNotification>k__BackingField; // 0x30
    System.Nullable`1<...>& <IsPartyEnterPressed>k__BackingField; // 0x38
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000440 Flags: 0x886
    Game.Global.Ui.TooltipMarginModel get_Margin();
    // RVA: 0xb06930 VA: 0x180b06930 Token: 0x6000441 Flags: 0x886
    UnityEngine.Rect& get_Rect();
    // RVA: 0xb06940 VA: 0x180b06940 Token: 0x6000442 Flags: 0x886
    void& set_Rect(UnityEngine.Rect& value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000443 Flags: 0x886
    UnityEngine.Localization.LocalizedString get_EnterNotification();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000444 Flags: 0x886
    void& set_EnterNotification(UnityEngine.Localization.LocalizedString value);
    // RVA: 0x4f63250 VA: 0x184f63250 Token: 0x6000445 Flags: 0x886
    System.Nullable`1<...>& get_IsPartyEnterPressed();
    // RVA: 0x4f63260 VA: 0x184f63260 Token: 0x6000446 Flags: 0x886
    void& set_IsPartyEnterPressed(System.Nullable`1<...>& value);
    // RVA: 0x4f631e0 VA: 0x184f631e0 Token: 0x6000447 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30859 Token: 0x20000c0
class Game.Realm.Map.Camera.KeyboardMapCameraModelZoomUpdater : object {
    Game.Realm.Map.Camera.MapCameraModel _mapCameraModel; // 0x10
    Game.Global.UI.Camera.CameraHoverInputView _hoverInputView; // 0x18
    BattleActions& _inputActions; // 0x20
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x28
    // RVA: 0x4f66140 VA: 0x184f66140 Token: 0x6000448 Flags: 0x1886
    void& .ctor(Game.Realm.Map.Camera.MapCameraModel mapCameraModel, Game.Global.UI.Camera.CameraHoverInputView hoverInputView, BattleActions& inputActions, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f65fa0 VA: 0x184f65fa0 Token: 0x6000449 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30860 Token: 0x20000c1
class Game.Realm.Map.Camera.MapCameraLastScreenPositionModel : object {
    UnityEngine.Vector2& <WasScreenPosition>k__BackingField; // 0x10
    // RVA: 0x9b7170 VA: 0x1809b7170 Token: 0x600044a Flags: 0x886
    UnityEngine.Vector2& get_WasScreenPosition();
    // RVA: 0x8bfd60 VA: 0x1808bfd60 Token: 0x600044b Flags: 0x886
    void& set_WasScreenPosition(UnityEngine.Vector2& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600044c Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30861 Token: 0x20000c2
class Game.Realm.Map.Camera.MapCameraModel : object {
    float& _positionSqrTollerance; // 0x0
    float& _distanceTollerance; // 0x0
    UnityEngine.Vector3& <CurrentPosition>k__BackingField; // 0x10
    UnityEngine.Vector3& <TargetPosition>k__BackingField; // 0x1c
    bool& <IsDragged>k__BackingField; // 0x28
    bool& <IsZoomSliderDragged>k__BackingField; // 0x29
    float& <CurrentDistance>k__BackingField; // 0x2c
    float& <TargetDistance>k__BackingField; // 0x30
    float& <PositionSpeed>k__BackingField; // 0x34
    float& <ZoomSpeed>k__BackingField; // 0x38
    UnityEngine.Vector2& <TargetDistanceScreenPosition>k__BackingField; // 0x3c
    float& <NormalizedZoom>k__BackingField; // 0x44
    float& <NormalizedDistance>k__BackingField; // 0x48
    // RVA: 0x97e9f0 VA: 0x18097e9f0 Token: 0x600044d Flags: 0x886
    UnityEngine.Vector3& get_CurrentPosition();
    // RVA: 0x97ea20 VA: 0x18097ea20 Token: 0x600044e Flags: 0x886
    void& set_CurrentPosition(UnityEngine.Vector3& value);
    // RVA: 0x97e280 VA: 0x18097e280 Token: 0x600044f Flags: 0x886
    UnityEngine.Vector3& get_TargetPosition();
    // RVA: 0x97e340 VA: 0x18097e340 Token: 0x6000450 Flags: 0x881
    void& set_TargetPosition(UnityEngine.Vector3& value);
    // RVA: 0x9293e0 VA: 0x1809293e0 Token: 0x6000451 Flags: 0x886
    bool& get_IsDragged();
    // RVA: 0x9293f0 VA: 0x1809293f0 Token: 0x6000452 Flags: 0x886
    void& set_IsDragged(bool& value);
    // RVA: 0x994840 VA: 0x180994840 Token: 0x6000453 Flags: 0x886
    bool& get_IsZoomSliderDragged();
    // RVA: 0xb1cb80 VA: 0x180b1cb80 Token: 0x6000454 Flags: 0x886
    void& set_IsZoomSliderDragged(bool& value);
    // RVA: 0x94b1e0 VA: 0x18094b1e0 Token: 0x6000455 Flags: 0x886
    float& get_CurrentDistance();
    // RVA: 0x94b200 VA: 0x18094b200 Token: 0x6000456 Flags: 0x881
    void& set_CurrentDistance(float& value);
    // RVA: 0x99ea30 VA: 0x18099ea30 Token: 0x6000457 Flags: 0x886
    float& get_TargetDistance();
    // RVA: 0x99eab0 VA: 0x18099eab0 Token: 0x6000458 Flags: 0x881
    void& set_TargetDistance(float& value);
    // RVA: 0x981cb0 VA: 0x180981cb0 Token: 0x6000459 Flags: 0x886
    float& get_PositionSpeed();
    // RVA: 0x981cd0 VA: 0x180981cd0 Token: 0x600045a Flags: 0x881
    void& set_PositionSpeed(float& value);
    // RVA: 0x8e1bb0 VA: 0x1808e1bb0 Token: 0x600045b Flags: 0x886
    float& get_ZoomSpeed();
    // RVA: 0x8e1d20 VA: 0x1808e1d20 Token: 0x600045c Flags: 0x881
    void& set_ZoomSpeed(float& value);
    // RVA: 0x4f66510 VA: 0x184f66510 Token: 0x600045d Flags: 0x886
    UnityEngine.Vector2& get_TargetDistanceScreenPosition();
    // RVA: 0x355c3f0 VA: 0x18355c3f0 Token: 0x600045e Flags: 0x881
    void& set_TargetDistanceScreenPosition(UnityEngine.Vector2& value);
    // RVA: 0x900860 VA: 0x180900860 Token: 0x600045f Flags: 0x886
    float& get_NormalizedZoom();
    // RVA: 0x9008f0 VA: 0x1809008f0 Token: 0x6000460 Flags: 0x881
    void& set_NormalizedZoom(float& value);
    // RVA: 0x900840 VA: 0x180900840 Token: 0x6000461 Flags: 0x886
    float& get_NormalizedDistance();
    // RVA: 0x9008d0 VA: 0x1809008d0 Token: 0x6000462 Flags: 0x881
    void& set_NormalizedDistance(float& value);
    // RVA: 0x4f664b0 VA: 0x184f664b0 Token: 0x6000463 Flags: 0x886
    bool& get_IsCurrentPositionOnTarget();
    // RVA: 0x4f66490 VA: 0x184f66490 Token: 0x6000464 Flags: 0x886
    bool& get_IsCurrentDistanceOnTarget();
    // RVA: 0x4f66460 VA: 0x184f66460 Token: 0x6000465 Flags: 0x86
    void& SetTargetDistance(float& distance, UnityEngine.Vector2& targetDistanceScreenPosition, float& speed);
    // RVA: 0x4f66450 VA: 0x184f66450 Token: 0x6000466 Flags: 0x86
    void& SetCurrentDistance(float& distance, float& normalizedZoom, float& normalizedDistance);
    // RVA: 0x4f66470 VA: 0x184f66470 Token: 0x6000467 Flags: 0x86
    void& SetTargetPosition(UnityEngine.Vector3& targetPosition, float& speed);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x6000468 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30862 Token: 0x20000c3
class Game.Realm.Map.Camera.MapCameraModelDragUpdater : object {
    Game.Realm.Map.Camera.MapCameraModel _mapCameraModel; // 0x10
    Game.Realm.Map.Camera.MapCameraLastScreenPositionModel _lastScreenPositionModel; // 0x18
    Game.Global.UI.Camera.CameraDragInputView _dragInputView; // 0x20
    UnityEngine.Camera _camera; // 0x28
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x30
    UnityEngine.Vector3& _lastVelocity; // 0x38
    // RVA: 0x8c2a00 VA: 0x1808c2a00 Token: 0x6000469 Flags: 0x1886
    void& .ctor(Game.Realm.Map.Camera.MapCameraModel mapCameraModel, Game.Realm.Map.Camera.MapCameraLastScreenPositionModel lastScreenPositionModel, Game.Global.UI.Camera.CameraDragInputView dragInputView, UnityEngine.Camera camera, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f661c0 VA: 0x184f661c0 Token: 0x600046a Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30863 Token: 0x20000c4
class Game.Realm.Map.Camera.MapCameraSettingsViewDescription : UnityEngine.ScriptableObject {
    float& <MinDistance>k__BackingField; // 0x18
    float& <MaxDistance>k__BackingField; // 0x1c
    float& <DetailDistance>k__BackingField; // 0x20
    float& <DragInertia>k__BackingField; // 0x24
    float& <ZoomSpeed>k__BackingField; // 0x28
    float& <ZoomLerpSpeed>k__BackingField; // 0x2c
    UnityEngine.Vector2& <BordersCenter>k__BackingField; // 0x30
    UnityEngine.Vector2& <BordersSize>k__BackingField; // 0x38
    float& <BorderRubberbandDrag>k__BackingField; // 0x40
    float& <StartDistance>k__BackingField; // 0x44
    UnityEngine.Vector3& <LookPositionStart>k__BackingField; // 0x48
    float& <LocationSpeed>k__BackingField; // 0x54
    float& <SectorDistance>k__BackingField; // 0x58
    float& <SectorSpeed>k__BackingField; // 0x5c
    float& <SectorZoomSpeed>k__BackingField; // 0x60
    UnityEngine.Vector2& <BordersMin>k__BackingField; // 0x64
    UnityEngine.Vector2& <BordersMax>k__BackingField; // 0x6c
    // RVA: 0x8341e0 VA: 0x1808341e0 Token: 0x600046b Flags: 0x886
    float& get_MinDistance();
    // RVA: 0x834240 VA: 0x180834240 Token: 0x600046c Flags: 0x881
    void& set_MinDistance(float& value);
    // RVA: 0x91d450 VA: 0x18091d450 Token: 0x600046d Flags: 0x886
    float& get_MaxDistance();
    // RVA: 0x91d460 VA: 0x18091d460 Token: 0x600046e Flags: 0x881
    void& set_MaxDistance(float& value);
    // RVA: 0x98bba0 VA: 0x18098bba0 Token: 0x600046f Flags: 0x886
    float& get_DetailDistance();
    // RVA: 0x98bc10 VA: 0x18098bc10 Token: 0x6000470 Flags: 0x881
    void& set_DetailDistance(float& value);
    // RVA: 0x97cf30 VA: 0x18097cf30 Token: 0x6000471 Flags: 0x886
    float& get_DragInertia();
    // RVA: 0x97cf40 VA: 0x18097cf40 Token: 0x6000472 Flags: 0x881
    void& set_DragInertia(float& value);
    // RVA: 0x94b1f0 VA: 0x18094b1f0 Token: 0x6000473 Flags: 0x886
    float& get_ZoomSpeed();
    // RVA: 0x94b210 VA: 0x18094b210 Token: 0x6000474 Flags: 0x881
    void& set_ZoomSpeed(float& value);
    // RVA: 0x94b1e0 VA: 0x18094b1e0 Token: 0x6000475 Flags: 0x886
    float& get_ZoomLerpSpeed();
    // RVA: 0x94b200 VA: 0x18094b200 Token: 0x6000476 Flags: 0x881
    void& set_ZoomLerpSpeed(float& value);
    // RVA: 0x929330 VA: 0x180929330 Token: 0x6000477 Flags: 0x886
    UnityEngine.Vector2& get_BordersCenter();
    // RVA: 0x929350 VA: 0x180929350 Token: 0x6000478 Flags: 0x881
    void& set_BordersCenter(UnityEngine.Vector2& value);
    // RVA: 0xa122c0 VA: 0x180a122c0 Token: 0x6000479 Flags: 0x886
    UnityEngine.Vector2& get_BordersSize();
    // RVA: 0x9947d0 VA: 0x1809947d0 Token: 0x600047a Flags: 0x881
    void& set_BordersSize(UnityEngine.Vector2& value);
    // RVA: 0x900850 VA: 0x180900850 Token: 0x600047b Flags: 0x886
    float& get_BorderRubberbandDrag();
    // RVA: 0x9008e0 VA: 0x1809008e0 Token: 0x600047c Flags: 0x881
    void& set_BorderRubberbandDrag(float& value);
    // RVA: 0x900860 VA: 0x180900860 Token: 0x600047d Flags: 0x886
    float& get_StartDistance();
    // RVA: 0x9008f0 VA: 0x1809008f0 Token: 0x600047e Flags: 0x881
    void& set_StartDistance(float& value);
    // RVA: 0xab7400 VA: 0x180ab7400 Token: 0x600047f Flags: 0x886
    UnityEngine.Vector3& get_LookPositionStart();
    // RVA: 0xab7470 VA: 0x180ab7470 Token: 0x6000480 Flags: 0x881
    void& set_LookPositionStart(UnityEngine.Vector3& value);
    // RVA: 0x8e1b70 VA: 0x1808e1b70 Token: 0x6000481 Flags: 0x886
    float& get_LocationSpeed();
    // RVA: 0x8e1ce0 VA: 0x1808e1ce0 Token: 0x6000482 Flags: 0x881
    void& set_LocationSpeed(float& value);
    // RVA: 0x843a30 VA: 0x180843a30 Token: 0x6000483 Flags: 0x886
    float& get_SectorDistance();
    // RVA: 0x900920 VA: 0x180900920 Token: 0x6000484 Flags: 0x881
    void& set_SectorDistance(float& value);
    // RVA: 0x8df790 VA: 0x1808df790 Token: 0x6000485 Flags: 0x886
    float& get_SectorSpeed();
    // RVA: 0x8df7d0 VA: 0x1808df7d0 Token: 0x6000486 Flags: 0x881
    void& set_SectorSpeed(float& value);
    // RVA: 0x900870 VA: 0x180900870 Token: 0x6000487 Flags: 0x886
    float& get_SectorZoomSpeed();
    // RVA: 0x900900 VA: 0x180900900 Token: 0x6000488 Flags: 0x881
    void& set_SectorZoomSpeed(float& value);
    // RVA: 0x4f666f0 VA: 0x184f666f0 Token: 0x6000489 Flags: 0x886
    UnityEngine.Vector2& get_BordersMin();
    // RVA: 0x4ebe250 VA: 0x184ebe250 Token: 0x600048a Flags: 0x881
    void& set_BordersMin(UnityEngine.Vector2& value);
    // RVA: 0x2535360 VA: 0x182535360 Token: 0x600048b Flags: 0x886
    UnityEngine.Vector2& get_BordersMax();
    // RVA: 0x25354b0 VA: 0x1825354b0 Token: 0x600048c Flags: 0x881
    void& set_BordersMax(UnityEngine.Vector2& value);
    // RVA: 0x4f66680 VA: 0x184f66680 Token: 0x600048d Flags: 0x86
    bool& IsDetailDistance(float& distance);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x600048e Flags: 0x1e6
    void& OnBeforeSerialize();
    // RVA: 0x4f66690 VA: 0x184f66690 Token: 0x600048f Flags: 0x1e6
    void& OnAfterDeserialize();
    // RVA: 0x4f66600 VA: 0x184f66600 Token: 0x6000490 Flags: 0x86
    float& GetNormalizedZoomByDistance(float& distanceValue);
    // RVA: 0x4f665f0 VA: 0x184f665f0 Token: 0x6000491 Flags: 0x86
    float& GetNormalizedDistance(float& distanceValue);
    // RVA: 0x4f665c0 VA: 0x184f665c0 Token: 0x6000492 Flags: 0x86
    float& GetDistanceByNormalizedValue(float& normalizedValue);
    // RVA: 0x4f66530 VA: 0x184f66530 Token: 0x6000493 Flags: 0x86
    UnityEngine.Vector3& ClampByBorders(UnityEngine.Vector3& value);
    // RVA: 0x4f665a0 VA: 0x184f665a0 Token: 0x6000494 Flags: 0x86
    float& ClampByDistance(float& value);
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x6000495 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30864 Token: 0x20000c5
class Game.Realm.Map.Camera.MapCameraUtils : object {
    UnityEngine.Plane& _dragPlane; // 0x0
    // RVA: 0x4f66710 VA: 0x184f66710 Token: 0x6000496 Flags: 0x96
    UnityEngine.Vector3& ScreenToScenePosition(UnityEngine.Camera camera, UnityEngine.Vector2& screenPoint);
    // RVA: 0x4f669e0 VA: 0x184f669e0 Token: 0x6000497 Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 30865 Token: 0x20000c6
class Game.Realm.Map.Camera.MapCameraView : UnityEngine.MonoBehaviour {
    UnityEngine.Transform _transform; // 0x20
    // RVA: 0x4f67340 VA: 0x184f67340 Token: 0x6000498 Flags: 0x86
    void& SetPosition(UnityEngine.Vector3& lookPosition, float& distance);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000499 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30866 Token: 0x20000c7
class Game.Realm.Map.Camera.MapCameraViewUpdater : object {
    Game.Realm.Map.Camera.MapCameraModel _mapCameraModel; // 0x10
    Game.Realm.Map.Camera.MapCameraView _mapCameraView; // 0x18
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x20
    UnityEngine.Camera _camera; // 0x28
    // RVA: 0x4f672b0 VA: 0x184f672b0 Token: 0x600049a Flags: 0x1886
    void& .ctor(Game.Realm.Map.Camera.MapCameraModel mapCameraModel, Game.Realm.Map.Camera.MapCameraView mapCameraView, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings, UnityEngine.Camera camera);
    // RVA: 0x4f67220 VA: 0x184f67220 Token: 0x600049b Flags: 0x1e6
    void& Update();
    // RVA: 0x4f67030 VA: 0x184f67030 Token: 0x600049c Flags: 0x81
    void& UpdatePositionByBorder();
    // RVA: 0x4f66c30 VA: 0x184f66c30 Token: 0x600049d Flags: 0x81
    void& UpdateMap(float& interpolatePosition, float& interpolateDistance);
    // RVA: 0x4f66bb0 VA: 0x184f66bb0 Token: 0x600049e Flags: 0x91
    float& BorderLerp(float& lookValue, float& borderValue, float& length);
}

// TypeDefIndex: 30867 Token: 0x20000c8
class Game.Realm.Map.Camera.MapSceneHoverInputUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.UI.Camera.CameraHoverInputView _cameraInput; // 0x18
    Game.Global.UI.Camera.CameraDragInputView _cameraDragInput; // 0x20
    Game.Realm.Sectors.RealmGridView _realmGridView; // 0x28
    UnityEngine.Camera _camera; // 0x30
    // RVA: 0x8c2a00 VA: 0x1808c2a00 Token: 0x600049f Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.UI.Camera.CameraHoverInputView cameraInput, Game.Global.UI.Camera.CameraDragInputView cameraDragInput, Game.Realm.Sectors.RealmGridView realmGridView, UnityEngine.Camera camera);
    // RVA: 0x4f67920 VA: 0x184f67920 Token: 0x60004a0 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f676b0 VA: 0x184f676b0 Token: 0x60004a1 Flags: 0x81
    Game.Realm.Map.Selection.RealmSelection GetHoverByLocationMarker();
    // RVA: 0x4f67410 VA: 0x184f67410 Token: 0x60004a2 Flags: 0x81
    Game.Realm.Map.Selection.RealmSelection GetHoverByHomeMarker();
}

// TypeDefIndex: 30868 Token: 0x20000c9
class Game.Realm.Map.Camera.MapScenePositionUpdater : object {
    Game.Global.PlayerPrefsFile.PlayerPrefsModel _playerPrefsModel; // 0x10
    Game.Realm.Map.Camera.MapCameraModel _mapCameraModel; // 0x18
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x20
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x28
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x30
    // RVA: 0x4f67e40 VA: 0x184f67e40 Token: 0x60004a3 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.Map.Camera.MapCameraModel mapCameraModel, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings, Core.IRegisterDisposable disposable);
    // RVA: 0x4f67c20 VA: 0x184f67c20 Token: 0x60004a4 Flags: 0x81
    void& Init();
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x60004a5 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f67de0 VA: 0x184f67de0 Token: 0x60004a6 Flags: 0x81
    void& <.ctor>b__5_0();
}

// TypeDefIndex: 30869 Token: 0x20000ca
class Game.Realm.Map.Camera.MapSceneSelectionInputUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Global.UI.Camera.CameraClickInputView _clickInputView; // 0x18
    Game.Realm.Sectors.RealmGridView _realmGridView; // 0x20
    UnityEngine.Camera _camera; // 0x28
    // RVA: 0x948e10 VA: 0x180948e10 Token: 0x60004a7 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.UI.Camera.CameraClickInputView clickInputView, Game.Realm.Sectors.RealmGridView realmGridView, UnityEngine.Camera camera);
    // RVA: 0x4f67f80 VA: 0x184f67f80 Token: 0x60004a8 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30870 Token: 0x20000cb
class Game.Realm.Map.Camera.TouchMapCameraModelZoomUpdater : object {
    Game.Realm.Map.Camera.MapCameraModel _mapCameraModel; // 0x10
    Game.Realm.Map.Camera.MapCameraLastScreenPositionModel _lastScreenPositionModel; // 0x18
    Game.Global.UI.Camera.CameraDragInputView _dragInputView; // 0x20
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x28
    bool& _wasZooming; // 0x30
    float& _wasFingersDistance; // 0x34
    // RVA: 0x948e10 VA: 0x180948e10 Token: 0x60004a9 Flags: 0x1886
    void& .ctor(Game.Realm.Map.Camera.MapCameraModel mapCameraModel, Game.Realm.Map.Camera.MapCameraLastScreenPositionModel lastScreenPositionModel, Game.Global.UI.Camera.CameraDragInputView dragInputView, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f6b600 VA: 0x184f6b600 Token: 0x60004aa Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30871 Token: 0x20000cc
class Game.Realm.MainMenu.RealmResidenceUpdater : object {
    Game.Global.PlayerPrefsFile.PlayerPrefsModel _playerPrefsModel; // 0x10
    Framework.Core.Now.INow _now; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60004ab Flags: 0x1886
    void& .ctor(Game.Global.PlayerPrefsFile.PlayerPrefsModel playerPrefsModel, Framework.Core.Now.INow now);
    // RVA: 0x4f6a4e0 VA: 0x184f6a4e0 Token: 0x60004ac Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30872 Token: 0x20000cd
class Game.Realm.Mail.RealmMailClaimAttachmentsStrategy : object {
    // RVA: 0x7ec9f0 VA: 0x1807ec9f0 Token: 0x60004ad Flags: 0x1e6
    bool& CanClaimAttachmentsHere();
    // RVA: 0x7d5050 VA: 0x1807d5050 Token: 0x60004ae Flags: 0x1e6
    bool& CanClaimAttachmentsNow();
    // RVA: 0x7ec9f0 VA: 0x1807ec9f0 Token: 0x60004af Flags: 0x1e6
    bool& InventoryChanged();
    // RVA: 0x4f69500 VA: 0x184f69500 Token: 0x60004b0 Flags: 0x1e6
    bool& BuildCommands(Models.Models.Mail.MailModel mail, System.Collections.Generic.IReadOnlyList`1<...> commands);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60004b1 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30873 Token: 0x20000ce
class Game.Realm.Locations.RealmLocationUpdater : object {
    Game.Shared.Models.GlobalUISoundModel _uiSoundModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Realm.Sectors.RealmLocationView _cellsView; // 0x20
    Models.References.Location.LocationDescription _locationDescription; // 0x28
    Game.Realm.Sectors.TierViewDescriptions _tierViewDescriptions; // 0x30
    bool& _isHovered; // 0x38
    UnityEngine.Color& _cellColor; // 0x3c
    // RVA: 0x4f69050 VA: 0x184f69050 Token: 0x60004b2 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmLocationView cellsView, Models.References.Location.LocationDescription description, Game.Realm.Sectors.TierViewDescriptions tierViewDescriptions, Core.IRegisterDisposable disposable);
    // RVA: 0x4f68cd0 VA: 0x184f68cd0 Token: 0x60004b3 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30874 Token: 0x20000cf
class Game.Realm.Locations.RealmLocationsUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f69170 VA: 0x184f69170 Token: 0x60004b4 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView realmGridView, Game.Common.GlobalScreenContent globalScreenContent, Core.IRegisterDisposable disposable);
    // RVA: 0x4f69120 VA: 0x184f69120 Token: 0x60004b5 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30875 Token: 0x20000d0
class Game.Realm.Inputs.RealmOpenInputDialogUpdater : object {
    Game.Global.GlobalModel _globalModel; // 0x10
    Game.Realm.RealmModel _realmModel; // 0x18
    Game.Global.UI.SideMenu.Dialog.Input.Rules.RealmLeaveGameDialogRules _realmLeaveGameDialogRules; // 0x20
    Game.Global.Localization.GlobalLocalizationKeys _globalLocalizationKeys; // 0x28
    // RVA: 0x4f6a3f0 VA: 0x184f6a3f0 Token: 0x60004b6 Flags: 0x1886
    void& .ctor(Game.Global.GlobalModel globalModel, Game.Realm.RealmModel realmModel, Game.Shared.NetworkStatusModel networkStatusModel, Game.Common.GlobalScreenContent globalScreenContent);
    // RVA: 0x4f69820 VA: 0x184f69820 Token: 0x60004b7 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f697b0 VA: 0x184f697b0 Token: 0x60004b8 Flags: 0x81
    void& OpenSideMenuOrClearSelection();
    // RVA: 0x4f695b0 VA: 0x184f695b0 Token: 0x60004b9 Flags: 0x81
    bool& IsAnyClanShowdownActive();
}

// TypeDefIndex: 30876 Token: 0x20000d1
class Game.Realm.Inputs.RealmTriggerredSelectionProcessUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Sectors.RealmGridView _gridView; // 0x18
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x20
    Game.Global.Settings.GameSettingsModel _gameSettings; // 0x28
    Game.Global.StreamerMode.StreamerModeModel _streamerModeModel; // 0x30
    // RVA: 0x8c2a00 VA: 0x1808c2a00 Token: 0x60004ba Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Sectors.RealmGridView gridView, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings, Game.Global.Settings.GameSettingsModel gameSettings, Game.Global.StreamerMode.StreamerModeModel streamerModeModel);
    // RVA: 0x4f6a580 VA: 0x184f6a580 Token: 0x60004bb Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30877 Token: 0x20000d2
class Game.Realm.Inputs.RealmUIViewInputLocationsUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.RealmUiView _uiView; // 0x18
    Game.Realm.RealmLocalizationKeys _localizationKeys; // 0x20
    Models.Models.RegionUserSettlement.RegionUserSettlementModel _settlementModel; // 0x28
    Game.Shared.Models.GlobalUISoundModel _soundModel; // 0x30
    Game.Shared.Models.PersonalNotificationModel _personalNotificationModel; // 0x38
    // RVA: 0x4f6b550 VA: 0x184f6b550 Token: 0x60004bc Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.RealmUiView uiView, Game.Global.GlobalModel globalModel, Game.Realm.RealmLocalizationKeys localizationKeys);
    // RVA: 0x4f6b250 VA: 0x184f6b250 Token: 0x60004bd Flags: 0x1e6
    void& Update();
    // RVA: 0x4f6ad80 VA: 0x184f6ad80 Token: 0x60004be Flags: 0x81
    void& OnHomeLocation();
    // RVA: 0x4f6b090 VA: 0x184f6b090 Token: 0x60004bf Flags: 0x81
    void& OnTradeLocation();
    // RVA: 0x4f6ac30 VA: 0x184f6ac30 Token: 0x60004c0 Flags: 0x81
    void& OnCityLocation();
    // RVA: 0x4f6af40 VA: 0x184f6af40 Token: 0x60004c1 Flags: 0x81
    void& OnHubLocation();
}

// TypeDefIndex: 30878 Token: 0x20000d3
class Game.Realm.Detail.RealmDetailModel : object {
    bool& <IsDetail>k__BackingField; // 0x10
    // RVA: 0x8bc3a0 VA: 0x1808bc3a0 Token: 0x60004c2 Flags: 0x886
    bool& get_IsDetail();
    // RVA: 0x8bc3b0 VA: 0x1808bc3b0 Token: 0x60004c3 Flags: 0x886
    void& set_IsDetail(bool& value);
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60004c4 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30879 Token: 0x20000d4
class Game.Realm.Detail.RealmDetailModelUpdater : object {
    Game.Realm.RealmModel _realmModel; // 0x10
    Game.Realm.Map.Camera.MapCameraSettingsViewDescription _cameraSettings; // 0x18
    // RVA: 0x7aa940 VA: 0x1807aa940 Token: 0x60004c5 Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Realm.Map.Camera.MapCameraSettingsViewDescription cameraSettings);
    // RVA: 0x4f68210 VA: 0x184f68210 Token: 0x60004c6 Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30880 Token: 0x20000d5
class Game.Realm.ConquestSector.View.ConquestSectorBetsPhaseState : int& {
    int& value__; // 0x10
    Game.Realm.ConquestSector.View.ConquestSectorBetsPhaseState& Started; // 0x0
    Game.Realm.ConquestSector.View.ConquestSectorBetsPhaseState& Cooldown; // 0x0
}

// TypeDefIndex: 30881 Token: 0x20000d6
class Game.Realm.ConquestSector.View.ConquestSectorConditionState : int& {
    int& value__; // 0x10
    Game.Realm.ConquestSector.View.ConquestSectorConditionState& Satisfied; // 0x0
    Game.Realm.ConquestSector.View.ConquestSectorConditionState& NotSatisfied; // 0x0
}

// TypeDefIndex: 30882 Token: 0x20000d8
class .ButtonState : int& {
    int& value__; // 0x10
    ButtonState& PlacingBet; // 0x0
    ButtonState& CancelBet; // 0x0
    ButtonState& Owned; // 0x0
}

// TypeDefIndex: 30883 Token: 0x20000d7
class Game.Realm.ConquestSector.View.ConquestSectorDialogView : UnityEngine.MonoBehaviour {
    UI.CompositeButtonView <Close>k__BackingField; // 0x20
    UI.ClickButtonView <BgClose>k__BackingField; // 0x28
    UI.ClickableButtonWithLoadingView <ConquestButton>k__BackingField; // 0x30
    UI.CompositeButtonView <CancelBetButton>k__BackingField; // 0x38
    Utils.UiState.EnumStateElement`1<...> ButtonsState; // 0x40
    UI.TextLabel`1<...> <SectorName>k__BackingField; // 0x48
    UI.TextLabel`1<...> <MinBetText>k__BackingField; // 0x50
    UI.TextLabel`1<...> <LaunderingBenefitText>k__BackingField; // 0x58
    UnityEngine.Localization.Components.LocalizeStringEvent <TaxBenefitEvent>k__BackingField; // 0x60
    UI.TextLabel`2<...> <TeamSizeText>k__BackingField; // 0x68
    Utils.UiState.EnumStateElement`1<...> <HasClan>k__BackingField; // 0x70
    Utils.UiState.EnumStateElement`1<...> <AvailableByRank>k__BackingField; // 0x78
    Utils.UiState.EnumStateElement`1<...> <HasConquestNeighbor>k__BackingField; // 0x80
    Utils.UiState.EnumStateElement`1<...> <MinBetCondition>k__BackingField; // 0x88
    UnityEngine.GameObject <ConquestNeighborConditionContainer>k__BackingField; // 0x90
    TMPro.TextMeshProUGUI <Timer>k__BackingField; // 0x98
    Game.Global.UI.ClanInfoProtectorView <ProtectorView>k__BackingField; // 0xa0
    Utils.UiState.EnumStateElement`1<...> <TimerState>k__BackingField; // 0xa8
    UI.PointerButtonView <ScheduleHintButton>k__BackingField; // 0xb0
    Game.Global.Clan.ProtectionSchedule.ProtectionScheduleTooltipView <ScheduleTooltipView>k__BackingField; // 0xb8
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x60004c7 Flags: 0x886
    UI.CompositeButtonView get_Close();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x60004c8 Flags: 0x881
    void& set_Close(UI.CompositeButtonView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x60004c9 Flags: 0x886
    UI.ClickButtonView get_BgClose();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x60004ca Flags: 0x881
    void& set_BgClose(UI.ClickButtonView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x60004cb Flags: 0x886
    UI.ClickableButtonWithLoadingView get_ConquestButton();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x60004cc Flags: 0x881
    void& set_ConquestButton(UI.ClickableButtonWithLoadingView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x60004cd Flags: 0x886
    UI.CompositeButtonView get_CancelBetButton();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x60004ce Flags: 0x881
    void& set_CancelBetButton(UI.CompositeButtonView value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x60004cf Flags: 0x886
    UI.TextLabel`1<...> get_SectorName();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x60004d0 Flags: 0x881
    void& set_SectorName(UI.TextLabel`1<...> value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x60004d1 Flags: 0x886
    UI.TextLabel`1<...> get_MinBetText();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x60004d2 Flags: 0x881
    void& set_MinBetText(UI.TextLabel`1<...> value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x60004d3 Flags: 0x886
    UI.TextLabel`1<...> get_LaunderingBenefitText();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x60004d4 Flags: 0x881
    void& set_LaunderingBenefitText(UI.TextLabel`1<...> value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x60004d5 Flags: 0x886
    UnityEngine.Localization.Components.LocalizeStringEvent get_TaxBenefitEvent();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x60004d6 Flags: 0x881
    void& set_TaxBenefitEvent(UnityEngine.Localization.Components.LocalizeStringEvent value);
    // RVA: 0x8e1b40 VA: 0x1808e1b40 Token: 0x60004d7 Flags: 0x886
    UI.TextLabel`2<...> get_TeamSizeText();
    // RVA: 0x8e1cb0 VA: 0x1808e1cb0 Token: 0x60004d8 Flags: 0x881
    void& set_TeamSizeText(UI.TextLabel`2<...> value);
    // RVA: 0x8e1c10 VA: 0x1808e1c10 Token: 0x60004d9 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_HasClan();
    // RVA: 0x8e1da0 VA: 0x1808e1da0 Token: 0x60004da Flags: 0x881
    void& set_HasClan(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x9161a0 VA: 0x1809161a0 Token: 0x60004db Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_AvailableByRank();
    // RVA: 0x927150 VA: 0x180927150 Token: 0x60004dc Flags: 0x881
    void& set_AvailableByRank(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x925800 VA: 0x180925800 Token: 0x60004dd Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_HasConquestNeighbor();
    // RVA: 0x9273d0 VA: 0x1809273d0 Token: 0x60004de Flags: 0x881
    void& set_HasConquestNeighbor(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x8e1be0 VA: 0x1808e1be0 Token: 0x60004df Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_MinBetCondition();
    // RVA: 0x8e1d60 VA: 0x1808e1d60 Token: 0x60004e0 Flags: 0x881
    void& set_MinBetCondition(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x7aaf90 VA: 0x1807aaf90 Token: 0x60004e1 Flags: 0x886
    UnityEngine.GameObject get_ConquestNeighborConditionContainer();
    // RVA: 0x7aafd0 VA: 0x1807aafd0 Token: 0x60004e2 Flags: 0x881
    void& set_ConquestNeighborConditionContainer(UnityEngine.GameObject value);
    // RVA: 0x9257f0 VA: 0x1809257f0 Token: 0x60004e3 Flags: 0x886
    TMPro.TextMeshProUGUI get_Timer();
    // RVA: 0x9274e0 VA: 0x1809274e0 Token: 0x60004e4 Flags: 0x881
    void& set_Timer(TMPro.TextMeshProUGUI value);
    // RVA: 0x7aafc0 VA: 0x1807aafc0 Token: 0x60004e5 Flags: 0x886
    Game.Global.UI.ClanInfoProtectorView get_ProtectorView();
    // RVA: 0x7ab010 VA: 0x1807ab010 Token: 0x60004e6 Flags: 0x881
    void& set_ProtectorView(Game.Global.UI.ClanInfoProtectorView value);
    // RVA: 0x8e1bc0 VA: 0x1808e1bc0 Token: 0x60004e7 Flags: 0x886
    Utils.UiState.EnumStateElement`1<...> get_TimerState();
    // RVA: 0x8e1d30 VA: 0x1808e1d30 Token: 0x60004e8 Flags: 0x881
    void& set_TimerState(Utils.UiState.EnumStateElement`1<...> value);
    // RVA: 0x8e1ae0 VA: 0x1808e1ae0 Token: 0x60004e9 Flags: 0x886
    UI.PointerButtonView get_ScheduleHintButton();
    // RVA: 0x8e1c50 VA: 0x1808e1c50 Token: 0x60004ea Flags: 0x881
    void& set_ScheduleHintButton(UI.PointerButtonView value);
    // RVA: 0x926df0 VA: 0x180926df0 Token: 0x60004eb Flags: 0x886
    Game.Global.Clan.ProtectionSchedule.ProtectionScheduleTooltipView get_ScheduleTooltipView();
    // RVA: 0x927500 VA: 0x180927500 Token: 0x60004ec Flags: 0x881
    void& set_ScheduleTooltipView(Game.Global.Clan.ProtectionSchedule.ProtectionScheduleTooltipView value);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x60004ed Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30884 Token: 0x20000d9
class Game.Realm.ConquestSector.Updater.ClanProtectorViewUpdater : object {
    Models.References.Realm.SectorDescription _objectType; // 0x10
    Game.Global.UI.ClanInfoProtectorView _protectorView; // 0x18
    Game.Global.IRealmInfoSourceModel _realmInfoSourceModel; // 0x20
    Game.Global.RealmInfoModel _realmInfoModel; // 0x28
    Game.Global.Clan.ClanEmblemViewDescriptions _clanEmblemViewDescriptions; // 0x30
    bool& _isInitialized; // 0x38
    // RVA: 0x8c2a00 VA: 0x1808c2a00 Token: 0x60004ee Flags: 0x1886
    void& .ctor(Models.References.Realm.SectorDescription objectType, Game.Global.UI.ClanInfoProtectorView protectorView, Game.Global.IRealmInfoSourceModel realmInfoSourceModel, Game.Global.RealmInfoModel realmInfoModel, Game.Global.Clan.ClanEmblemViewDescriptions clanEmblemViewDescriptions);
    // RVA: 0x4f5ef40 VA: 0x184f5ef40 Token: 0x60004ef Flags: 0x1e6
    void& Update();
    // RVA: 0x4f5ee10 VA: 0x184f5ee10 Token: 0x60004f0 Flags: 0x81
    void& UpdateProtectorView();
}

// TypeDefIndex: 30885 Token: 0x20000da
class Game.Realm.ConquestSector.Updater.ConquestSectorDialogInputHandler : object {
    Game.Realm.ConquestSector.Model.ConquestSectorDialogModel _model; // 0x10
    Game.Realm.ConquestSector.View.ConquestSectorDialogView _view; // 0x18
    Game.Global.Clan.ClanLocalization _clanLocalization; // 0x20
    Game.Shared.Models.PersonalNotificationModel _personalNotificationModel; // 0x28
    Game.Shared.Models.GlobalUISoundModel _soundModel; // 0x30
    Core.Updater.IUpdater _clanBetClickUpdater; // 0x38
    System.ValueTuple`2<...>[] <Handlers>k__BackingField; // 0x40
    // RVA: 0x4f5f1d0 VA: 0x184f5f1d0 Token: 0x60004f1 Flags: 0x1886
    void& .ctor(Game.Realm.ConquestSector.Model.ConquestSectorDialogModel model, Game.Global.GlobalModel globalModel, Network.Connections.IRoomConnections roomConnections, Game.Realm.ConquestSector.View.ConquestSectorDialogView view, InputActions inputActions, Game.Common.GlobalScreenContent globalScreenContent, TriggerMode& scheduleTooltipTriggerMode, Core.Pool.UpdaterPool updaterPool, Core.IRegisterDisposable disposable);
    // RVA: 0x4f5eff0 VA: 0x184f5eff0 Token: 0x60004f2 Flags: 0x81
    void& OnConquestClick();
    // RVA: 0x952750 VA: 0x180952750 Token: 0x60004f3 Flags: 0x81
    void& CloseDialog();
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x60004f4 Flags: 0x9e6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x7e5d90 VA: 0x1807e5d90 Token: 0x60004f5 Flags: 0x9e6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 30886 Token: 0x20000db
class Game.Realm.ConquestSector.Updater.ConquestSectorDialogModelUpdater : object {
    Game.Realm.ConquestSector.Model.ConquestSectorDialogModel _model; // 0x10
    Game.Global.Clan.Model.ClanModel _clanModel; // 0x18
    Framework.Core.Now.INow _now; // 0x20
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x28
    Game.Global.Clan.Model.ClanBattleBetModel _betModel; // 0x30
    // RVA: 0x4f605a0 VA: 0x184f605a0 Token: 0x60004f6 Flags: 0x1886
    void& .ctor(Game.Realm.ConquestSector.Model.ConquestSectorDialogModel model, Game.Global.Clan.Model.ClanModel clanModel, Framework.Core.Now.INow now, Models.Models.Realm.RealmVersion& realmVersion);
    // RVA: 0x4f60010 VA: 0x184f60010 Token: 0x60004f7 Flags: 0x1e6
    void& Update();
    // RVA: 0x4f5fa00 VA: 0x184f5fa00 Token: 0x60004f8 Flags: 0x81
    bool& GetAvailableByNeighbours();
    // RVA: 0x4f5fda0 VA: 0x184f5fda0 Token: 0x60004f9 Flags: 0x81
    bool& HasAnyBet();
}

// TypeDefIndex: 30887 Token: 0x20000dd
class .<>c__DisplayClass2_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    Inputs.InputHandlersManager inputHandlersManager; // 0x18
    Content.Disposable.IDisposableContent`1<...> content; // 0x20
    Inputs.IInputHandler handler; // 0x28
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x60004fc Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f6c5c0 VA: 0x184f6c5c0 Token: 0x60004fd Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30888 Token: 0x20000dc
class Game.Realm.ConquestSector.Updater.ConquestSectorDialogUpdater : object {
    int& _schedulesCount; // 0x0
    Core.Updater.CompositeUpdater _updater; // 0x10
    // RVA: 0x4f60750 VA: 0x184f60750 Token: 0x60004fa Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent realmScreenContent, Game.Common.GlobalScreenContent globalScreenContent, UnityEngine.RectTransform dialogContainer, Network.Connections.IRoomConnections roomConnections, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Core.Pool.UpdaterPool updaterPool, Core.RegisterDisposable registerDisposable);
    // RVA: 0x9b7840 VA: 0x1809b7840 Token: 0x60004fb Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30889 Token: 0x20000de
class Game.Realm.ConquestSector.Updater.ConquestSectorDialogViewUpdater : object {
    Game.Realm.ConquestSector.Model.ConquestSectorDialogModel _model; // 0x10
    Game.Realm.ConquestSector.View.ConquestSectorDialogView _view; // 0x18
    UI.Money& _money; // 0x20
    // RVA: 0x4f615d0 VA: 0x184f615d0 Token: 0x60004fe Flags: 0x1886
    void& .ctor(Game.Realm.ConquestSector.Model.ConquestSectorDialogModel model, Game.Realm.ConquestSector.View.ConquestSectorDialogView view, Game.Global.Sectors.SectorsViewDescription sectorsViewDescription, Game.Global.Localization.GlobalLocalizationKeys localizationKeys, Models.Models.Realm.RealmVersion& realmVersion);
    // RVA: 0x4f61160 VA: 0x184f61160 Token: 0x60004ff Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30890 Token: 0x20000df
class Game.Realm.ConquestSector.Model.ConquestSectorDialogModel : Game.Shared.Models.Screens.ScreenModel {
    Models.References.Realm.SectorDescription <Sector>k__BackingField; // 0x18
    Game.Battle.Inputs.InputModel <ScheduleTooltipInputModel>k__BackingField; // 0x20
    bool& <IsButtonLoading>k__BackingField; // 0x28
    long& <Timer>k__BackingField; // 0x30
    bool& <IsBetsPhaseActive>k__BackingField; // 0x38
    bool& <AvailableByClan>k__BackingField; // 0x39
    bool& <AvailableByRank>k__BackingField; // 0x3a
    bool& <AvailableByNeighbours>k__BackingField; // 0x3b
    bool& <AvailableByMoney>k__BackingField; // 0x3c
    bool& <CheckConditionByNeighbours>k__BackingField; // 0x3d
    bool& <AlreadyHasAnyBet>k__BackingField; // 0x3e
    bool& <ExpiringResource>k__BackingField; // 0x3f
    bool& <AlreadyOwned>k__BackingField; // 0x40
    bool& <AlreadyPlacedBet>k__BackingField; // 0x41
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000500 Flags: 0x886
    Models.References.Realm.SectorDescription get_Sector();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000501 Flags: 0x881
    void& set_Sector(Models.References.Realm.SectorDescription value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000502 Flags: 0x886
    Game.Battle.Inputs.InputModel get_ScheduleTooltipInputModel();
    // RVA: 0x9293e0 VA: 0x1809293e0 Token: 0x6000503 Flags: 0x886
    bool& get_IsButtonLoading();
    // RVA: 0x9293f0 VA: 0x1809293f0 Token: 0x6000504 Flags: 0x886
    void& set_IsButtonLoading(bool& value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000505 Flags: 0x886
    long& get_Timer();
    // RVA: 0x929350 VA: 0x180929350 Token: 0x6000506 Flags: 0x886
    void& set_Timer(long& value);
    // RVA: 0x8b60c0 VA: 0x1808b60c0 Token: 0x6000507 Flags: 0x886
    bool& get_IsBetsPhaseActive();
    // RVA: 0x8b60d0 VA: 0x1808b60d0 Token: 0x6000508 Flags: 0x886
    void& set_IsBetsPhaseActive(bool& value);
    // RVA: 0x972e00 VA: 0x180972e00 Token: 0x6000509 Flags: 0x886
    bool& get_AvailableByClan();
    // RVA: 0xd0e600 VA: 0x180d0e600 Token: 0x600050a Flags: 0x886
    void& set_AvailableByClan(bool& value);
    // RVA: 0xd1a030 VA: 0x180d1a030 Token: 0x600050b Flags: 0x886
    bool& get_AvailableByRank();
    // RVA: 0xd1a090 VA: 0x180d1a090 Token: 0x600050c Flags: 0x886
    void& set_AvailableByRank(bool& value);
    // RVA: 0xd1a020 VA: 0x180d1a020 Token: 0x600050d Flags: 0x886
    bool& get_AvailableByNeighbours();
    // RVA: 0xd1a080 VA: 0x180d1a080 Token: 0x600050e Flags: 0x886
    void& set_AvailableByNeighbours(bool& value);
    // RVA: 0x84a910 VA: 0x18084a910 Token: 0x600050f Flags: 0x886
    bool& get_AvailableByMoney();
    // RVA: 0x97e330 VA: 0x18097e330 Token: 0x6000510 Flags: 0x886
    void& set_AvailableByMoney(bool& value);
    // RVA: 0x4f60710 VA: 0x184f60710 Token: 0x6000511 Flags: 0x886
    bool& get_IsButtonInteractive();
    // RVA: 0x4f60740 VA: 0x184f60740 Token: 0x6000512 Flags: 0x886
    bool& get_IsCancelInteractive();
    // RVA: 0x3650c70 VA: 0x183650c70 Token: 0x6000513 Flags: 0x886
    bool& get_CheckConditionByNeighbours();
    // RVA: 0x3650f90 VA: 0x183650f90 Token: 0x6000514 Flags: 0x886
    void& set_CheckConditionByNeighbours(bool& value);
    // RVA: 0x3650c60 VA: 0x183650c60 Token: 0x6000515 Flags: 0x886
    bool& get_AlreadyHasAnyBet();
    // RVA: 0x3650f80 VA: 0x183650f80 Token: 0x6000516 Flags: 0x886
    void& set_AlreadyHasAnyBet(bool& value);
    // RVA: 0x37684a0 VA: 0x1837684a0 Token: 0x6000517 Flags: 0x886
    bool& get_ExpiringResource();
    // RVA: 0x37684b0 VA: 0x1837684b0 Token: 0x6000518 Flags: 0x886
    void& set_ExpiringResource(bool& value);
    // RVA: 0x8a8470 VA: 0x1808a8470 Token: 0x6000519 Flags: 0x886
    bool& get_AlreadyOwned();
    // RVA: 0x8a8540 VA: 0x1808a8540 Token: 0x600051a Flags: 0x886
    void& set_AlreadyOwned(bool& value);
    // RVA: 0xb3fe50 VA: 0x180b3fe50 Token: 0x600051b Flags: 0x886
    bool& get_AlreadyPlacedBet();
    // RVA: 0xb3fed0 VA: 0x180b3fed0 Token: 0x600051c Flags: 0x886
    void& set_AlreadyPlacedBet(bool& value);
    // RVA: 0xd19f70 VA: 0x180d19f70 Token: 0x600051d Flags: 0x86
    void& OpenDialog(Models.References.Realm.SectorDescription sector);
    // RVA: 0x4f606a0 VA: 0x184f606a0 Token: 0x600051e Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30891 Token: 0x20000e0
class Game.Realm.BuySettlement.BuySettlementDialogModel : Game.Shared.Models.Screens.ScreenModel {
    Settlement <Settlement>k__BackingField; // 0x18
    System.Collections.Generic.Dictionary`2<...> <ItemAmountsForSettlementPrice>k__BackingField; // 0x20
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600051f Flags: 0x886
    Settlement get_Settlement();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000520 Flags: 0x881
    void& set_Settlement(Settlement value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000521 Flags: 0x886
    System.Collections.Generic.Dictionary`2<...> get_ItemAmountsForSettlementPrice();
    // RVA: 0x9ffaa0 VA: 0x1809ffaa0 Token: 0x6000522 Flags: 0x86
    void& OpenDialog(Settlement settlement);
    // RVA: 0x10b0a10 VA: 0x1810b0a10 Token: 0x6000523 Flags: 0x86
    void& CloseDialog();
    // RVA: 0x4f5c620 VA: 0x184f5c620 Token: 0x6000524 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30892 Token: 0x20000e1
class Game.Realm.BuySettlement.SettlementNameViewDescription : UnityEngine.ScriptableObject {
    UI.Text <SettlementNameTitle>k__BackingField; // 0x18
    UI.Text <SettlementNameDescription>k__BackingField; // 0x20
    UI.Text <SettlementInputField>k__BackingField; // 0x28
    UI.Text <InvalidLength>k__BackingField; // 0x30
    UI.Text <ContainsOnlyNumbers>k__BackingField; // 0x38
    UI.Text <FirstOrLastCharAreSpace>k__BackingField; // 0x40
    UI.Text <MoreThanTwoSpacesInRow>k__BackingField; // 0x48
    UI.Text <ContainsSpecialSymbols>k__BackingField; // 0x50
    UI.Text <InternalError>k__BackingField; // 0x58
    UI.Text <AlreadyHasSameName>k__BackingField; // 0x60
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000525 Flags: 0x886
    UI.Text get_SettlementNameTitle();
    // RVA: 0x7ec720 VA: 0x1807ec720 Token: 0x6000526 Flags: 0x881
    void& set_SettlementNameTitle(UI.Text value);
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000527 Flags: 0x886
    UI.Text get_SettlementNameDescription();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000528 Flags: 0x881
    void& set_SettlementNameDescription(UI.Text value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000529 Flags: 0x886
    UI.Text get_SettlementInputField();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x600052a Flags: 0x881
    void& set_SettlementInputField(UI.Text value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x600052b Flags: 0x886
    UI.Text get_InvalidLength();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x600052c Flags: 0x881
    void& set_InvalidLength(UI.Text value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x600052d Flags: 0x886
    UI.Text get_ContainsOnlyNumbers();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x600052e Flags: 0x881
    void& set_ContainsOnlyNumbers(UI.Text value);
    // RVA: 0x7e9250 VA: 0x1807e9250 Token: 0x600052f Flags: 0x886
    UI.Text get_FirstOrLastCharAreSpace();
    // RVA: 0x856720 VA: 0x180856720 Token: 0x6000530 Flags: 0x881
    void& set_FirstOrLastCharAreSpace(UI.Text value);
    // RVA: 0x841560 VA: 0x180841560 Token: 0x6000531 Flags: 0x886
    UI.Text get_MoreThanTwoSpacesInRow();
    // RVA: 0x856710 VA: 0x180856710 Token: 0x6000532 Flags: 0x881
    void& set_MoreThanTwoSpacesInRow(UI.Text value);
    // RVA: 0x8b1a30 VA: 0x1808b1a30 Token: 0x6000533 Flags: 0x886
    UI.Text get_ContainsSpecialSymbols();
    // RVA: 0x927140 VA: 0x180927140 Token: 0x6000534 Flags: 0x881
    void& set_ContainsSpecialSymbols(UI.Text value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000535 Flags: 0x886
    UI.Text get_InternalError();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x6000536 Flags: 0x881
    void& set_InternalError(UI.Text value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x6000537 Flags: 0x886
    UI.Text get_AlreadyHasSameName();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x6000538 Flags: 0x881
    void& set_AlreadyHasSameName(UI.Text value);
    // RVA: 0x7baf70 VA: 0x1807baf70 Token: 0x6000539 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30893 Token: 0x20000e3
class .<>c__DisplayClass1_0 : object {
    Game.Global.GlobalModel globalModel; // 0x10
    Inputs.InputHandlersManager inputHandlersManager; // 0x18
    Content.Disposable.IDisposableContent`1<...> content; // 0x20
    Content.Disposable.IDisposableContent`1<...> validatorContent; // 0x28
    Inputs.IInputHandler handler; // 0x30
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600053c Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f6c500 VA: 0x184f6c500 Token: 0x600053d Flags: 0x83
    void& <.ctor>b__0();
}

// TypeDefIndex: 30894 Token: 0x20000e2
class Game.Realm.BuySettlement.BuySettlementDialogUpdater : object {
    Core.Updater.IUpdater _updater; // 0x10
    // RVA: 0x4f5c6f0 VA: 0x184f5c6f0 Token: 0x600053a Flags: 0x1886
    void& .ctor(Game.Realm.RealmModel realmModel, Game.Global.GlobalModel globalModel, Game.Realm.RealmScreenContent realmScreenContent, Game.Common.GlobalScreenContent globalScreenContent, UnityEngine.Transform dialogContainer, Network.Connections.IRoomConnections roomConnections, InputActions inputActions, Inputs.InputHandlersManager inputHandlersManager, Game.Global.Inventory.InventoryItemViewDescriptions inventoryItemViewDescriptions, Game.Global.Inventory.InventoryItemTypeViewDescriptions inventoryItemTypeViewDescriptions, Game.Shared.NetworkStatusModel networkStatusModel, Core.Pool.UpdaterPool updaterPool, Core.IRegisterDisposable registerDisposable);
    // RVA: 0x4f5c6a0 VA: 0x184f5c6a0 Token: 0x600053b Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30895 Token: 0x20000e4
class Game.Realm.BuySettlement.BuySettlementInfoUpdater : object {
    Game.Realm.BuySettlement.BuySettlementDialogModel _buySettlementDialogModel; // 0x10
    Game.Realm.BuySettlement.BuySettlementView _view; // 0x18
    Game.Global.Inventory.InventoryItemViewDescriptions _inventoryItemViewDescriptions; // 0x20
    Game.Global.SettlementOwnersModel _settlementOwnersModel; // 0x28
    Models.References.Realm.TierDescription _tier; // 0x30
    Models.References.Realm.SectorDescription _sector; // 0x38
    Models.References.SettlementDescription _settlement; // 0x40
    Models.Models.Realm.RealmVersion& _realmVersion; // 0x48
    bool& _isInitialized; // 0x4c
    Game.Global.UI.PointerButtonsItemModel _itemsForTooltipModel; // 0x50
    // RVA: 0x4f5d6f0 VA: 0x184f5d6f0 Token: 0x600053e Flags: 0x1886
    void& .ctor(Game.Realm.BuySettlement.BuySettlementDialogModel buySettlementDialogModel, Game.Global.GlobalModel globalModel, Game.Realm.BuySettlement.BuySettlementView view, Game.Common.GlobalScreenContent globalScreenContent, Game.Global.Inventory.InventoryItemViewDescriptions inventoryItemViewDescriptions, Game.Global.UI.PointerButtonsItemModel itemsForTooltipModel);
    // RVA: 0x4f5cfa0 VA: 0x184f5cfa0 Token: 0x600053f Flags: 0x1e6
    void& Update();
}

// TypeDefIndex: 30896 Token: 0x20000e6
class .<OnSettlementNameSubmit>d__12 : System.ValueType {
    int& <>1__state; // 0x10
    System.Runtime.CompilerServices.AsyncVoidMethodBuilder& <>t__builder; // 0x18
    Game.Realm.BuySettlement.BuySettlementInputHandler <>4__this; // 0x38
    object <>u__1; // 0x40
    // RVA: 0x4f6b7e0 VA: 0x184f6b7e0 Token: 0x6000548 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x8db5f0 VA: 0x1808db5f0 Token: 0x6000549 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30897 Token: 0x20000e5
class Game.Realm.BuySettlement.BuySettlementInputHandler : object {
    Game.Realm.BuySettlement.BuySettlementDialogModel _buySettlementDialogModel; // 0x10
    Game.Global.GlobalModel _globalModel; // 0x18
    Game.Realm.BuySettlement.BuySettlementView _view; // 0x20
    Game.Global.Localization.GlobalLocalizationKeys _globalLocalizationKeys; // 0x28
    Network.Connection.IRoomConnection _regionUserConnection; // 0x30
    bool& _isInProgress; // 0x38
    Game.Realm.BuySettlement.SettlementNameViewDescription _settlementNameViewDescription; // 0x40
    Game.Global.ModalDialog.ModalInputFieldModel _settlementNameInputField; // 0x48
    Game.Global.ModalDialog.ModalDialogData _editSettlementDataModel; // 0x50
    System.ValueTuple`2<...>[] <Handlers>k__BackingField; // 0x58
    // RVA: 0x4f5e140 VA: 0x184f5e140 Token: 0x6000540 Flags: 0x1886
    void& .ctor(Game.Realm.BuySettlement.BuySettlementDialogModel buySettlementDialogModel, Game.Global.GlobalModel globalModel, Game.Realm.BuySettlement.BuySettlementView view, InputActions inputActions, Network.Connections.IRoomConnections roomConnections, Game.Realm.RealmScreenContent realmScreenContent, Game.Common.GlobalScreenContent globalScreenContent, Game.Realm.RealmModel realmModel, Game.Global.UI.PointerButtonsItemModel itemsForTooltipModel, UI.InputValidators.WhitespacesTrimInputValidator inputValidator);
    // RVA: 0x4f5db10 VA: 0x184f5db10 Token: 0x6000541 Flags: 0x81
    void& CloseDialog();
    // RVA: 0x4f5ddb0 VA: 0x184f5ddb0 Token: 0x6000542 Flags: 0x81
    void& OnBuy();
    // RVA: 0x4f5e090 VA: 0x184f5e090 Token: 0x6000543 Flags: 0x81
    void& OnSettlementNameSubmit();
    // RVA: 0x4f5dd30 VA: 0x184f5dd30 Token: 0x6000544 Flags: 0x81
    bool& NotifyValidator(string name, UI.IText error);
    // RVA: 0x4f5db50 VA: 0x184f5db50 Token: 0x6000545 Flags: 0x81
    bool& FinalValidator(string name, UI.IText error);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x6000546 Flags: 0x9e6
    System.ValueTuple`2<...>[] get_Handlers();
    // RVA: 0x7e5d90 VA: 0x1807e5d90 Token: 0x6000547 Flags: 0x9e6
    Inputs.InputHandlerPriority& get_Priority();
}

// TypeDefIndex: 30898 Token: 0x20000e8
class .<>c : object {
    <>c <>9; // 0x0
    System.Func`2<...> <>9__10_0; // 0x8
    System.Func`2<...> <>9__10_1; // 0x10
    // RVA: 0x4f6c660 VA: 0x184f6c660 Token: 0x600054d Flags: 0x1891
    void& .cctor();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600054e Flags: 0x1886
    void& .ctor();
    // RVA: 0x4f6c460 VA: 0x184f6c460 Token: 0x600054f Flags: 0x83
    string <SendMessage>b__10_0(System.Collections.Generic.KeyValuePair`2<...>& item);
    // RVA: 0x4f6c4a0 VA: 0x184f6c4a0 Token: 0x6000550 Flags: 0x83
    int& <SendMessage>b__10_1(System.Collections.Generic.KeyValuePair`2<...>& item);
}

// TypeDefIndex: 30899 Token: 0x20000e9
class .<SendMessage>d__10 : System.ValueType {
    int& <>1__state; // 0x10
    System.Runtime.CompilerServices.AsyncVoidMethodBuilder& <>t__builder; // 0x18
    Game.Realm.BuySettlement.BuySettlementModelUpdater <>4__this; // 0x38
    Models.References.Realm.TierDescription <tier>5__2; // 0x40
    object <>u__1; // 0x48
    // RVA: 0x4f6bd80 VA: 0x184f6bd80 Token: 0x6000551 Flags: 0x1e1
    void& MoveNext();
    // RVA: 0x8db5f0 VA: 0x1808db5f0 Token: 0x6000552 Flags: 0x1e1
    void& SetStateMachine(System.Runtime.CompilerServices.IAsyncStateMachine stateMachine);
}

// TypeDefIndex: 30900 Token: 0x20000e7
class Game.Realm.BuySettlement.BuySettlementModelUpdater : object {
    Game.Realm.BuySettlement.BuySettlementDialogModel _model; // 0x10
    Network.Connection.IRoomConnection _regionUserConnection; // 0x18
    Game.Global.Models.RegionUserModel _regionUserModel; // 0x20
    Game.Shared.NetworkStatusModel _networkStatusModel; // 0x28
    Game.Global.GlobalModel _globalModel; // 0x30
    Game.Global.Localization.GlobalLocalizationKeys _localizationKeys; // 0x38
    bool& _isInProgress; // 0x40
    bool& _isInitialized; // 0x41
    // RVA: 0x4f5eba0 VA: 0x184f5eba0 Token: 0x600054a Flags: 0x1886
    void& .ctor(Game.Realm.BuySettlement.BuySettlementDialogModel model, Network.Connections.IRoomConnections roomConnections, Game.Global.GlobalModel globalModel, Game.Shared.NetworkStatusModel networkStatusModel, Game.Global.Localization.GlobalLocalizationKeys localizationKeys);
    // RVA: 0x4f5ea80 VA: 0x184f5ea80 Token: 0x600054b Flags: 0x1e6
    void& Update();
    // RVA: 0x4f5e9d0 VA: 0x184f5e9d0 Token: 0x600054c Flags: 0x81
    void& SendMessage();
}

// TypeDefIndex: 30901 Token: 0x20000ea
class Game.Realm.BuySettlement.BuySettlementView : UnityEngine.MonoBehaviour {
    UI.CompositeButtonView <Close>k__BackingField; // 0x20
    UI.ClickButtonView <BgClose>k__BackingField; // 0x28
    UI.ClickableButtonWithLoadingView <BuyButton>k__BackingField; // 0x30
    UnityEngine.Localization.Components.LocalizeStringEvent <TaxesBenefits>k__BackingField; // 0x38
    UI.TextLabel`2<...> _settlementName; // 0x40
    UI.TextLabel`2<...> _limitOfPurchases; // 0x48
    Utils.UiState.StateElementBase _limitOfPurchasesActive; // 0x50
    Game.Global.UI.ConditionDescriptionView[] <ConditionDescriptions>k__BackingField; // 0x58
    Game.Global.UI.ConditionItemView[] <ConditionItems>k__BackingField; // 0x60
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000553 Flags: 0x886
    UI.CompositeButtonView get_Close();
    // RVA: 0x7ab190 VA: 0x1807ab190 Token: 0x6000554 Flags: 0x881
    void& set_Close(UI.CompositeButtonView value);
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x6000555 Flags: 0x886
    UI.ClickButtonView get_BgClose();
    // RVA: 0x83a410 VA: 0x18083a410 Token: 0x6000556 Flags: 0x881
    void& set_BgClose(UI.ClickButtonView value);
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x6000557 Flags: 0x886
    UI.ClickableButtonWithLoadingView get_BuyButton();
    // RVA: 0x7bb160 VA: 0x1807bb160 Token: 0x6000558 Flags: 0x881
    void& set_BuyButton(UI.ClickableButtonWithLoadingView value);
    // RVA: 0x7e5bc0 VA: 0x1807e5bc0 Token: 0x6000559 Flags: 0x886
    UnityEngine.Localization.Components.LocalizeStringEvent get_TaxesBenefits();
    // RVA: 0x8df7f0 VA: 0x1808df7f0 Token: 0x600055a Flags: 0x881
    void& set_TaxesBenefits(UnityEngine.Localization.Components.LocalizeStringEvent value);
    // RVA: 0x8b1a20 VA: 0x1808b1a20 Token: 0x600055b Flags: 0x886
    Game.Global.UI.ConditionDescriptionView[] get_ConditionDescriptions();
    // RVA: 0x927300 VA: 0x180927300 Token: 0x600055c Flags: 0x881
    void& set_ConditionDescriptions(Game.Global.UI.ConditionDescriptionView[] value);
    // RVA: 0x8e1b30 VA: 0x1808e1b30 Token: 0x600055d Flags: 0x886
    Game.Global.UI.ConditionItemView[] get_ConditionItems();
    // RVA: 0x8e1140 VA: 0x1808e1140 Token: 0x600055e Flags: 0x881
    void& set_ConditionItems(Game.Global.UI.ConditionItemView[] value);
    // RVA: 0x4f5ec90 VA: 0x184f5ec90 Token: 0x600055f Flags: 0x86
    void& SetOwnCount(int& count, int& maxCount);
    // RVA: 0x4f5ed20 VA: 0x184f5ed20 Token: 0x6000560 Flags: 0x86
    void& SetSettlementName(string name, string number);
    // RVA: 0x4f5ed90 VA: 0x184f5ed90 Token: 0x6000561 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 30902 Token: 0x20000ec
class .__StaticArrayInitTypeSize=9151 : System.ValueType {
}

// TypeDefIndex: 30903 Token: 0x20000ed
class .__StaticArrayInitTypeSize=13674 : System.ValueType {
}

// TypeDefIndex: 30904 Token: 0x20000eb
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=9151& 84CCEEC6B8F2DD1619860EF534CE9A232E4DF31883114EB8AE63EE87993E8A59; // 0x0
    __StaticArrayInitTypeSize=13674& EA5E2F9EF7B81205F43FDAF8131B07493549B09A1E37FE639547035858A8F6C1; // 0x23bf
}
