#pragma once
#include <cstdint>

// All RVAs and field offsets verified against ROB RUN (Dec 22 2026 build, Unity 6000.3.18f1 x64 IL2CPP)
// GameAssembly.dll ImageBase = 0x180000000

namespace rr::offsets {

// IL2CPP runtime internal struct offsets (Metadata v39 / GameAssembly.dll)
namespace il2cpp {
    constexpr uint32_t MethodInfo_MethodPointer        = 0x00;
    constexpr uint32_t MethodInfo_VirtualMethodPointer = 0x08;
    constexpr uint32_t MethodInfo_InvokerMethod        = 0x10;
    constexpr uint32_t MethodInfo_Klass                = 0x20;

    constexpr uint32_t Class_InterfaceOffsets          = 0xB0; // Il2CppRuntimeInterfaceOffsetPair* (16 bytes each)
    constexpr uint32_t Class_Initialized               = 0xE4;
    constexpr uint32_t Class_InterfaceOffsetsCount     = 0x12E; // uint16_t
    constexpr uint32_t Class_Vtable                    = 0x138; // VirtualInvokeData[] (16 bytes each: methodPtr, method)
}

// Verified GameAssembly.dll RVAs
namespace rva {
    // Unity Entry & Core Game
    constexpr uintptr_t UnityEntry_Awake                              = 0x0EA85E0;
    constexpr uintptr_t UnityEntry_Update                             = 0x0EA8B60;
    constexpr uintptr_t UnityEntry_get_Game                           = 0x0708000;
    constexpr uintptr_t Game_Update                                   = 0x0E98F60;
    constexpr uintptr_t BuiltInUpdater_UpdateCursorLockMode           = 0x0E915C0;

    // Anti-Cheat / Telemetry / Error Handling
    constexpr uintptr_t EosInitializer_Initialize                     = 0x0EA9D80;
    constexpr uintptr_t EosPlatformInterfaces_Set                     = 0x2E2A010;
    constexpr uintptr_t StartGameProcessor_SendViolationType          = 0x0EB7900;
    constexpr uintptr_t StartGameProcessor_IntegrityCallback          = 0x0EB7B20; // <Process>b__14_0
    constexpr uintptr_t EOS_OnClientIntegrityViolated_EntryPoint      = 0x0E886A0;
    constexpr uintptr_t SecurityViolationCheckUpdater_Update          = 0x0EE6180;
    constexpr uintptr_t UserBanCheckUpdater_Update                    = 0x0EEA920;
    constexpr uintptr_t PlayerInfoReporter_Report                     = 0x0EE2A50;
    constexpr uintptr_t AntiCheatBattleUpdater_Update                 = 0x0C9BF80;
    constexpr uintptr_t AntiCheatBattleUpdater_BeginSession           = 0x0C9B330;

    // Lazy P/Invoke cached pointers & runtime globals in GameAssembly.dll .data
    constexpr uintptr_t PInvoke_EOS_AddNotifyClientIntegrityViolated  = 0x78D8D80;
    constexpr uintptr_t PInvoke_EOS_Platform_GetAntiCheatClientInterface = 0x78D9840;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_GetModuleBuildId  = 0x78D8DB8;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_BeginSession      = 0x78D8DA8;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_EndSession        = 0x78D8DB0;
    constexpr uintptr_t PInvoke_SteamAPI_RestartAppIfNecessary        = 0x78D6B48;
    constexpr uintptr_t Il2Cpp_DomainGlobal                           = 0x78FD828;

    // BroadPhase Physics Callbacks (IBroadPhaseCallback::HandleContact)
    constexpr uintptr_t ClientShooterBroadPhase_HandleContact         = 0x0D38880;
    constexpr uintptr_t ShooterBroadPhase_HandleContact               = 0x40E3560;
    constexpr uintptr_t HubBroadPhase_HandleContact                   = 0x40BFAA0;
    constexpr uintptr_t PrisonBroadPhase_HandleContact                = 0x40C1C50;
    constexpr uintptr_t DefaultBroadPhase_HandleContact               = 0x40BF830;

    // Character, Physics & Prediction
    constexpr uintptr_t CharacterTransformModel_SetPosition_XYZ       = 0x4128A00;
    constexpr uintptr_t CharacterTransformModel_SetPosition_Vec3      = 0x41350F0;
    constexpr uintptr_t CharacterTransformModel_get_X                 = 0x0793110;
    constexpr uintptr_t CharacterTransformModel_get_Y                 = 0x0793120;
    constexpr uintptr_t CharacterTransformModel_get_Z                 = 0x0793130;
    constexpr uintptr_t TransformModel_SetPosition_XYZ                = 0x4147640;
    constexpr uintptr_t TransformModel_SetPosition_Vec3               = 0x41475A0;
    constexpr uintptr_t TransformModel_get_X                          = 0x41478F0;
    constexpr uintptr_t TransformModel_get_Y                          = 0x4147940;
    constexpr uintptr_t TransformModel_get_Z                          = 0x4147990;
    constexpr uintptr_t CharacterTransformExt_SetPosition             = 0x31411A0;
    constexpr uintptr_t PhysicsSceneModel_Warp                        = 0x41A7A20;
    constexpr uintptr_t PhysicsSceneModel_SetLinearVelocity           = 0x41A75C0;
    constexpr uintptr_t PhysicsSceneModel_SetEnabled                  = 0x41A74D0;
    constexpr uintptr_t PhysicsSceneModel_Awake                       = 0x41A2290;
    constexpr uintptr_t BattleCharacterExt_IsDisabledNonStatic        = 0x3132DB0;
    constexpr uintptr_t SimulatePreviousTicksUpdater_Update           = 0x0D2EDA0;
    constexpr uintptr_t SimulateNewTickUpdater_Update                 = 0x0D2ED00;
    constexpr uintptr_t PredictionSimulationModel_IsNeedRecon         = 0x0D29FA0;
    constexpr uintptr_t UpdateCharsRuntimeModelsUpdater_Update        = 0x0D32C50;
    constexpr uintptr_t UpdateCharsRuntimeModelsUpdater_NeedUpdate    = 0x0D32AA0;
    constexpr uintptr_t BattleCharPredictionPosUpdater_Update         = 0x0C059E0;
    constexpr uintptr_t MovementInterpolationUpdater_OnUpdate         = 0x0C0F3D0;
    constexpr uintptr_t DoorPhysicsStateSystem_Tick                   = 0x386BA60;
    constexpr uintptr_t DoorPhysicsModel_SyncPhysicsWithState         = 0x4213110;
    constexpr uintptr_t LocationSafeDoorModel_get_IsUnlocked          = 0x41F4E70;
    constexpr uintptr_t LocationSafeDoorModel_set_IsUnlocked          = 0x41F4F20;

    // UnityEngine.CoreModule / UIModule (RVAs from Dec 22 installed build).
    constexpr uintptr_t UnityObject_FindObjectsOfType                 = 0x58A9780;
    constexpr uintptr_t Camera_get_main                               = 0x57FCE60;
    constexpr uintptr_t Transform_get_forward                         = 0x58BB830;
    constexpr uintptr_t Transform_get_right                           = 0x58BC1B0;
    constexpr uintptr_t Transform_get_position                        = 0x58BC110;
    constexpr uintptr_t Cursor_set_visible                            = 0x586D2B0;
    constexpr uintptr_t Cursor_get_lockState                          = 0x586D240;
    constexpr uintptr_t Cursor_set_lockState                          = 0x586D270;
    constexpr uintptr_t Screen_get_width                              = 0x5830550;
    constexpr uintptr_t Screen_get_height                             = 0x58303A0;
    constexpr uintptr_t Camera_WorldToScreenPoint                     = 0x57FAF90;
    constexpr uintptr_t Camera_get_fieldOfView                        = 0x57FC780;
    constexpr uintptr_t Camera_set_fieldOfView                        = 0x57FFCF0;
    constexpr uintptr_t Behaviour_set_enabled                         = 0x5898200;
    constexpr uintptr_t RectTransform_GetWorldCorners                 = 0x58ACC80;
    constexpr uintptr_t Component_GetComponentInParent                = 0x58987D0;
    constexpr uintptr_t Canvas_get_renderMode                         = 0x5C58500;
    constexpr uintptr_t Canvas_get_worldCamera                        = 0x5C58EE0;
    constexpr uintptr_t Canvas_get_rootCanvas                         = 0x5C58760;

    // Combat, Entities, Rotation & Recoil
    constexpr uintptr_t PlayerRotationInput_SetRotation               = 0x0BA10B0;
    constexpr uintptr_t LookDirection_Set                             = 0x3161200;
    constexpr uintptr_t SpriteRecoilModelUpdater_Update               = 0x0A5E340;
    constexpr uintptr_t OpticsShootRecoilUpdater_Update               = 0x0BB3770;
    constexpr uintptr_t PlayerCamShotAnimUpdater_Update               = 0x0A57380;
    constexpr uintptr_t PlayerFakeSpreadModelUpdater_Update           = 0x0A57DA0;
    constexpr uintptr_t CrouchModel_get_IsCrouching                   = 0x4203730;
    constexpr uintptr_t HealthModel_get_IsDead                        = 0x41E0FB0;
    constexpr uintptr_t HealthModel_get_Amount                        = 0x41E0F10;
    constexpr uintptr_t HealthModel_get_MaxAmount                     = 0x0747C20;
    constexpr uintptr_t PlayerRoleDesc_get_IsCop                      = 0x3DD7380;
    constexpr uintptr_t PlayerRoleDesc_get_IsCitizen                  = 0x3DD7280;
    constexpr uintptr_t PlayerRoleDesc_get_IsPrisoner                 = 0x3DD74E0;
    constexpr uintptr_t PlayerRoleDesc_get_IsRobber                   = 0x3DD7560;
    constexpr uintptr_t PlayerRoleDesc_get_IsSettler                  = 0x3DD75E0;
    constexpr uintptr_t PlayerRoleDesc_get_IsClanBattleMember         = 0x3DD7300;
    constexpr uintptr_t PlayerRoleDesc_get_IsHubber                   = 0x3DD7400;

    // Economy, World Entities, Base Assets & Reveal
    constexpr uintptr_t TraderDescription_CountBaseSellPrice          = 0x37FE5B0;
    constexpr uintptr_t DefenseBlockExt_CalculatePlotDefensePoints    = 0x314C130;
    constexpr uintptr_t CollectionTableExt_GetAssetsValue             = 0x3142860;
    constexpr uintptr_t MoneyWorkbench_get_DirtyAmount                = 0x41948B0;
    constexpr uintptr_t MoneyWorkbench_get_CleanAmount                = 0x4194860;
    constexpr uintptr_t StaticLootObject_get_Item                     = 0x41FB6E0;
    constexpr uintptr_t RandomLootObject_get_Item                    = 0x41FB3F0;
    constexpr uintptr_t RandomLootObject_get_IsEmpty                 = 0x41FB3A0;
    constexpr uintptr_t RealmAssetsValue_GetInvItemAssetsValue       = 0x316BCD0;
    constexpr uintptr_t RealmAssetsValue_GetItemAssetsValue          = 0x316BD80;
    constexpr uintptr_t RealmAssetsValue_GetInvAssetsValue           = 0x316B550;
    constexpr uintptr_t WeaponDescExt_GetItem                        = 0x31773C0;
    constexpr uintptr_t MainBuildingExt_GetBreachedStorages          = 0x33F4910;
    constexpr uintptr_t OutbuildingExt_GetBreachedStorages           = 0x33FD150;
}

// Verified managed object field offsets
namespace field {
    // Start.UnityEntry & Startup Options / EOS
    constexpr uint32_t UnityEntry_ViewContainer            = 0x20;
    constexpr uint32_t UnityEntry_Game                     = 0x28;
    constexpr uint32_t ViewContainer_Options               = 0xB0;
    constexpr uint32_t Options_EosOptions                  = 0x98;
    constexpr uint32_t EosOptions_HasAntiCheat             = 0x28;
    constexpr uint32_t EosOptions_HasVoiceChat             = 0x29;
    constexpr uint32_t EosInitializer_Model                = 0x10;
    constexpr uint32_t EosGlobalModel_HasAntiCheat         = 0x10;
    constexpr uint32_t EosGlobalModel_HasVoiceChat         = 0x11;
    constexpr uint32_t EosGlobalModel_PlatformInterfaces   = 0x20;
    constexpr uint32_t EosPlatformInterfaces_AntiCheat     = 0x20;

    // Game.Game
    constexpr uint32_t Game_BuiltInModel                   = 0xD8;
    constexpr uint32_t Game_GameModel                      = 0xE0;

    // Game.BuiltInModel & Game.BuiltInUpdater
    constexpr uint32_t BuiltInModel_CursorLockModel        = 0x18;
    constexpr uint32_t BuiltInModel_EosGlobalModel         = 0x68;
    constexpr uint32_t BuiltInUpdater_LastCursorLockMode   = 0x44;

    // Game.GameModel
    constexpr uint32_t GameModel_BattleModel               = 0x10;

    // Game.Battle.BattleModel
    constexpr uint32_t BattleModel_LocationSafeDoorModel   = 0x28;
    constexpr uint32_t BattleModel_Time                    = 0x38;
    constexpr uint32_t BattleModel_PlayerRotationInput     = 0x40;
    constexpr uint32_t BattleModel_PlayerMovementInput     = 0x48;
    constexpr uint32_t BattleModel_BattleInputModel        = 0x50;
    constexpr uint32_t BattleModel_BattleEntitiesModel     = 0x90;
    constexpr uint32_t BattleModel_InventoryDialogModel    = 0x178;
    constexpr uint32_t BattleModel_InventoryModels         = 0x180;
    constexpr uint32_t BattleModel_LocationPlotSpotsModel  = 0x3B0;

    // Game.Battle.EntityModel.Player.PlayerRotationInputModel (angles in radians)
    constexpr uint32_t RotInput_Yaw                        = 0x10;
    constexpr uint32_t RotInput_Pitch                      = 0x14;
    constexpr uint32_t RotInput_Roll                       = 0x18;
    constexpr uint32_t RotInput_Rotation                   = 0x1C;
    constexpr uint32_t RotInput_Look                       = 0x2C;

    // Game.Battle.BattleEntitiesModel & SettlementModel
    constexpr uint32_t BattleEntities_PhysicsSceneModel    = 0x10;
    constexpr uint32_t BattleEntities_SettlementModel      = 0x38;
    constexpr uint32_t BattleEntities_PhysicsBodiesModel   = 0x40;
    constexpr uint32_t BattleEntities_ModelsDict           = 0x50;
    constexpr uint32_t BattleEntities_PlotsModels          = 0x58;
    constexpr uint32_t BattleEntities_WorldEntitiesModel   = 0x60;
    constexpr uint32_t BattleEntities_LocationPlotSpots    = 0x90;
    constexpr uint32_t BattleEntities_Player               = 0xD0;
    constexpr uint32_t BattleEntities_EntityModels         = 0xE0;
    constexpr uint32_t BattleModel_SettlementModel         = 0x378;
    constexpr uint32_t SettlementModel_Slots               = 0x18;

    // Game.Battle.EntityModel.Player.PlayerEntityModel
    constexpr uint32_t PlayerEntity_ClientModel            = 0x18;
    constexpr uint32_t PlayerEntity_ServerModel            = 0x20;
    constexpr uint32_t PlayerEntity_PublicId               = 0x28;

    // Game.Battle.EntityModel.BattleCharacter.CharacterClientModel
    constexpr uint32_t ClientChar_Movement                 = 0x28;
    constexpr uint32_t ClientChar_SetMovement              = 0x30;
    constexpr uint32_t MovementModel_Transform             = 0x10;
    constexpr uint32_t SetMovementModel_X                  = 0x10;
    constexpr uint32_t SetMovementModel_Y                  = 0x14;
    constexpr uint32_t SetMovementModel_Z                  = 0x18;
    constexpr uint32_t SetMovementModel_Vx                 = 0x1C;
    constexpr uint32_t SetMovementModel_Vz                 = 0x20;

    // Models.Models.BattleCharacter.BattleCharacterModel
    constexpr uint32_t BattleChar_Id                       = 0x38;
    constexpr uint32_t BattleChar_BodyIdModel              = 0x50;
    constexpr uint32_t BattleChar_Transform                = 0x58;
    constexpr uint32_t BattleChar_ReplicatedTransform      = 0x60;
    constexpr uint32_t BattleChar_LastPosition             = 0x68;
    constexpr uint32_t BattleChar_Velocity                 = 0xB8;
    constexpr uint32_t BattleChar_ControllerState          = 0xC8;
    constexpr uint32_t BattleChar_GroundModel              = 0xD0;
    constexpr uint32_t BattleChar_IsDead                   = 0xF0;
    constexpr uint32_t BattleChar_StateModel               = 0x1E8;
    constexpr uint32_t BattleChar_KnockoutModel            = 0x2A0;
    constexpr uint32_t BattleChar_KnockdownModel           = 0x2D8;
    constexpr uint32_t BattleChar_ProlongedInteraction     = 0x348;
    constexpr uint32_t BattleChar_TimeFalling              = 0x350;

    // Models.Prediction.BattleInput.BattleInputModel & MoveShooterKeyboardInputUpdater
    constexpr uint32_t BattleInput_MoveDirection           = 0x10;
    constexpr uint32_t BattleInput_SprintInput             = 0x48;
    constexpr uint32_t MoveShooterInput_BattleInput        = 0x18;
    constexpr uint32_t MoveShooterInput_PlayerMovement     = 0x28;
    constexpr uint32_t PlayerMovementInput_Move            = 0x10;
    constexpr uint32_t ReplicatedTransform_Position        = 0x10;

    // Models.Models.CharacterControllerGround.CharacterControllerGroundModel
    constexpr uint32_t CharGround_Found                    = 0x18;
    constexpr uint32_t CharGround_Point                    = 0x1C;
    constexpr uint32_t CharGround_Normal                   = 0x28;

    // Models.Models.BodyId.BodyIdModel -> boxed or inline PhysicsBodyId
    constexpr uint32_t BodyIdModel_Value                   = 0x10; // int32 Value at +0x10, uint8 Type at +0x14

    // Models.Models.TransformModel.CharacterTransformModel
    constexpr uint32_t CharTransform_X                     = 0x10;
    constexpr uint32_t CharTransform_Y                     = 0x14;
    constexpr uint32_t CharTransform_Z                     = 0x18;

    // Models.Models.LastPosition.LastPositionModel
    constexpr uint32_t LastPosition_X                      = 0x10;

    // Framework.Replication.EnumItem.EnumItem / MyEnumItem
    constexpr uint32_t EnumItem_Id                         = 0x10;
    constexpr uint32_t EnumItem_Index                      = 0x18;

    // Models.Models.CharacterVelocity.CharacterVelocityModel
    constexpr uint32_t CharVelocity_X                      = 0x10;
    constexpr uint32_t CharVelocity_Y                      = 0x14;
    constexpr uint32_t CharVelocity_Z                      = 0x18;

    // Models.Physics.BroadPhase.Utils.BroadPhaseContactInfo
    constexpr uint32_t ContactInfo_IsShouldContact         = 0x10;
    constexpr uint32_t ContactInfo_IsTriggerContact        = 0x11;
    constexpr uint32_t ContactInfo_UsePCM                  = 0x12;

    // Models.Physics.Scene.PhysicsData & PhysicsSceneModel
    constexpr uint32_t PhysicsSceneModel_Data              = 0x10;
    constexpr uint32_t PhysicsSceneModel_Scene             = 0x20;

    // System.Collections.Generic.Dictionary<int, IEntityModel> (verified via Dictionary.Enumerator.MoveNext)
    constexpr uint32_t Dict_Entries                        = 0x18;
    constexpr uint32_t Dict_Count                          = 0x20;
    constexpr uint32_t Array_Length                        = 0x18;
    constexpr uint32_t Array_Data                          = 0x20;
    constexpr uint32_t DictIntObj_Stride                   = 0x18;
    constexpr uint32_t DictIntObj_EntryHash                = 0x00;
    constexpr uint32_t DictIntObj_EntryKey                 = 0x08;
    constexpr uint32_t DictIntObj_EntryValue               = 0x10;

    // BattleCharacterEntityModel, BattleCharacterModel & Weapon Spread/Recoil
    constexpr uint32_t BattleCharEntity_ClientModel        = 0x20;
    constexpr uint32_t BattleCharEntity_ServerModel        = 0x28;
    constexpr uint32_t BattleCharEntity_SimulatedModel     = 0x30;
    constexpr uint32_t BattleChar_PrivateModel             = 0x10;
    constexpr uint32_t BattleChar_LookDirection            = 0x70;
    constexpr uint32_t BattleChar_CrouchModel              = 0x160;
    constexpr uint32_t BattleChar_Role                     = 0x210;
    constexpr uint32_t PrivateChar_Health                  = 0x1B0;
    constexpr uint32_t PrivateChar_WeaponSpreadArgs        = 0x220;
    constexpr uint32_t WeaponSpreadArgs_HasSpread          = 0x10;
    constexpr uint32_t WeaponSpreadArgs_Spread             = 0x14;
    constexpr uint32_t WeaponSpreadArgs_OffsetX            = 0x20;
    constexpr uint32_t WeaponSpreadArgs_OffsetY            = 0x24;
    constexpr uint32_t SpriteRecoil_RecoilModel            = 0x30;
    constexpr uint32_t SpriteRecoil_Target                 = 0x38;
    constexpr uint32_t SpriteRecoil_Current                = 0x48;
    constexpr uint32_t RecoilModel_Offset                  = 0x10;
    constexpr uint32_t FakeSpreadUpdater_Model             = 0x10;
    constexpr uint32_t FakeSpreadModel_Spread              = 0x10;
    constexpr uint32_t FakeSpreadModel_Air                 = 0x14;
    constexpr uint32_t FakeSpreadModel_Move                = 0x18;
    constexpr uint32_t PhysicsData_RuntimeDynamicBodies    = 0x68;

    // BattleCharacterPhysicsPredictionPositionUpdater
    constexpr uint32_t PredPosUpdater_OffsetVec            = 0x30;

    // MovementInterpolationUpdater (remote characters) & PlayerMovementInterpolationUpdater (local player)
    constexpr uint32_t MovementInterp_Transform            = 0x28;
    constexpr uint32_t MovementInterp_SetMovement          = 0x30;
    constexpr uint32_t PlayerMovementInterp_Transform      = 0x18;
    constexpr uint32_t PlayerMovementInterp_SetMovement    = 0x20;

    // UpdateCharactersRuntimeModelsUpdater
    constexpr uint32_t UpdateCharsUpdater_PlayerEntityId   = 0x20;

    // Additional BattleCharacter, PrivateModel & Held/Equip Item fields
    constexpr uint32_t BattleChar_Data                     = 0x40;
    constexpr uint32_t BattleChar_Weapon                   = 0x150;
    constexpr uint32_t BattleChar_ItemInHands              = 0x170;
    constexpr uint32_t BattleChar_UsableItem               = 0x1A0;
    constexpr uint32_t BattleChar_ThrowableItem            = 0x1A8;
    constexpr uint32_t BattleChar_HasArmor                 = 0x1B8;
    constexpr uint32_t BattleChar_Nickname                 = 0x1C0;
    constexpr uint32_t BattleChar_CustomizationModel       = 0x238;
    constexpr uint32_t BattleChar_RobberInventoryCostModel = 0x270;
    constexpr uint32_t BattleChar_CargoModel               = 0x2F0;
    constexpr uint32_t BattleChar_BribeModel               = 0x340;
    // BribeModel._coinsAmount (+0x10) is an IPrimitiveData<int>* heap pointer, NOT a raw int32_t!
    constexpr uint32_t BribeModel_CoinsAmount              = 0x10;
    constexpr uint32_t BribeModel_CoinsAmountData          = 0x10;
    constexpr uint32_t BattleCharData_CommonData         = 0x20;
    constexpr uint32_t BattleCharData_PrivateData        = 0x28;
    constexpr uint32_t BattleCharPrivate_Inventory         = 0x150;
    constexpr uint32_t BattleCharPrivate_EquipSlots        = 0x158;
    constexpr uint32_t BattleCharPrivate_EquipAmmo         = 0x160;
    constexpr uint32_t BattleCharPrivate_Pockets           = 0x170;
    constexpr uint32_t BattleCharPrivateData_InvItems      = 0x20;
    constexpr uint32_t InvItemsData_Inventory              = 0x20;
    constexpr uint32_t InvItemsData_EquipSlots             = 0x28;
    constexpr uint32_t InvItemsData_EquipAmmo              = 0x30;
    constexpr uint32_t InvItemsData_Pockets                = 0x38;
    constexpr uint32_t EquipSlotModel_ItemModel            = 0x18;
    constexpr uint32_t EquipSlotModel_DurabilityModel      = 0x20;
    constexpr uint32_t PocketsModel_BeltItem               = 0x10;
    constexpr uint32_t PocketsModel_Slots                  = 0x20;
    constexpr uint32_t ItemInHands_Current                 = 0x10;
    constexpr uint32_t CharacterCargo_Data                 = 0x10;
    constexpr uint32_t CharacterCargoData_Prop             = 0x20;

    // Models.Models.RobberInventoryCost.RobberInventoryCostModel
    constexpr uint32_t RobberInvCost_CharacterEquip        = 0x10;
    constexpr uint32_t RobberInvCost_CharacterInventoryCash  = 0x14;
    constexpr uint32_t RobberInvCost_CharacterInventoryItems = 0x18;
    constexpr uint32_t RobberInvCost_VehicleInventoryCash  = 0x1C;
    constexpr uint32_t RobberInvCost_VehicleInventoryItems = 0x20;

    // Models.Models.WorldEntities.WorldEntitiesModel
    constexpr uint32_t WorldEntities_Loots                 = 0x38;
    constexpr uint32_t WorldEntities_VehicleLoots          = 0x40;
    constexpr uint32_t WorldEntities_StaticLootObjects     = 0x98;
    constexpr uint32_t WorldEntities_RandomLootObjects     = 0xA0;
    constexpr uint32_t WorldEntities_InteractEntities      = 0xA8;
    constexpr uint32_t WorldEntities_LootNodes             = 0xB0;
    constexpr uint32_t WorldEntities_Cargos                = 0xC8;
    constexpr uint32_t WorldEntities_CollectionCargos      = 0xD0;
    constexpr uint32_t WorldEntities_Collections           = 0xD8;
    constexpr uint32_t WorldEntities_CargoOpenWorkbenches  = 0xE0;
    constexpr uint32_t WorldEntities_CargoOpenWBSlots      = 0xE8;
    constexpr uint32_t WorldEntities_CargoExchangeWorkbenches = 0xF0;
    constexpr uint32_t WorldEntities_CargoExchangeWBSlots  = 0xF8;
    constexpr uint32_t WorldEntities_BuildingCargos        = 0x100;
    constexpr uint32_t WorldEntities_Storages              = 0x128;
    constexpr uint32_t WorldEntities_StorageInventories    = 0x130;
    constexpr uint32_t WorldEntities_PlotContainerInventories = 0x138;
    constexpr uint32_t WorldEntities_PlotContainers        = 0x140;
    constexpr uint32_t WorldEntities_Shelvings             = 0x148;
    constexpr uint32_t WorldEntities_Plots                 = 0x150;
    constexpr uint32_t WorldEntities_MoneyWorkbenches      = 0x158;
    constexpr uint32_t WorldEntities_LootInventories       = 0x160;
    constexpr uint32_t WorldEntities_ContainerInventories  = 0x168;
    constexpr uint32_t WorldEntities_VehicleLootInventories = 0x170;
    constexpr uint32_t WorldEntities_CargoOpenWBSlotInventories = 0x178;
    constexpr uint32_t WorldEntities_PlotCars              = 0x1D8;
    constexpr uint32_t WorldEntities_PlotHelicopters       = 0x1E0;
    constexpr uint32_t WorldEntities_PlotVehicleTrunks     = 0x1E8;
    constexpr uint32_t WorldEntities_VehicleTrunkInventories = 0x1F0;
    constexpr uint32_t WorldEntities_FurnitureLoots        = 0x220;
    constexpr uint32_t WorldEntities_FurnitureLootEntityInventories = 0x228;
    constexpr uint32_t WorldEntities_FurnitureLootInventories = 0x230;
    constexpr uint32_t WorldEntities_BuildingLoots         = 0x238;
    constexpr uint32_t WorldEntities_BuilderLootEntityInventories = 0x240;
    constexpr uint32_t WorldEntities_BuilderLootInventories = 0x248;
    constexpr uint32_t WorldEntities_LocationEventCargoSpawnPoints = 0x260;
    constexpr uint32_t WorldEntities_CashLootNodes         = 0x268;
    constexpr uint32_t WorldEntities_DefenseBlockPublicModels  = 0x278;
    constexpr uint32_t WorldEntities_DefenseBlockPrivateModels = 0x280;
    constexpr uint32_t WorldEntities_CargoProdWorkbenches  = 0x2C0;
    constexpr uint32_t WorldEntities_CargoProdResultSlots  = 0x2C8;
    constexpr uint32_t WorldEntities_CargoChargeWorkbenches = 0x2D0;
    constexpr uint32_t WorldEntities_PlotLoots             = 0x2F0;
    constexpr uint32_t WorldEntities_Bots                  = 0x318;
    constexpr uint32_t WorldEntities_BuildingsByCumulativeChargers = 0x350;
    constexpr uint32_t WorldEntities_CargoBuildings        = 0x360;
    constexpr uint32_t WorldEntities_SlotPlotModels        = 0x380;
    constexpr uint32_t WorldEntities_CargoOpenWBSlotByInv  = 0x3B0;
    constexpr uint32_t WorldEntities_StorageByInventory    = 0x3B8;
    constexpr uint32_t WorldEntities_PlotContainerByInventory = 0x3C0;
    constexpr uint32_t WorldEntities_CargoOpenWBBySlot     = 0x3C8;
    constexpr uint32_t WorldEntities_OutbuildingByPlotCar  = 0x400;
    constexpr uint32_t WorldEntities_OutbuildingByPlotHeli = 0x408;
    constexpr uint32_t WorldEntities_OutbuildingByCargoProdWB = 0x410;
    constexpr uint32_t WorldEntities_BuildingLootByInventory = 0x438;
    constexpr uint32_t WorldEntities_CargoProdWBByResultSlot = 0x480;

    // HashSet<int> & WorldEntitiesSetModel
    constexpr uint32_t WorldEntitiesSet_HashSet            = 0x10;
    constexpr uint32_t HashSet_Buckets                     = 0x10;
    constexpr uint32_t HashSet_Slots                       = 0x18;

    // InteractEntityModel & PositionModel
    constexpr uint32_t InteractEntity_Position             = 0x10;
    constexpr uint32_t PositionModel_Vec3                  = 0x10;

    // Plots, Buildings, Defense, Workbenches & Containers
    constexpr uint32_t PlotModel_Data                      = 0x10;
    constexpr uint32_t PlotModel_Id                        = 0x18;
    constexpr uint32_t PlotModel_PlotSlotDescription       = 0x20;
    constexpr uint32_t PlotModel_PlotDescription           = 0x28;
    constexpr uint32_t PlotModel_MainBuildingSlot          = 0x50;
    constexpr uint32_t PlotModel_MainBuilding              = 0x58;
    constexpr uint32_t PlotModel_CompoundWallSlot          = 0x60;
    constexpr uint32_t PlotModel_CompoundWall              = 0x68;
    constexpr uint32_t PlotModel_OutbuildingSlots          = 0x70;
    constexpr uint32_t PlotModel_Outbuildings              = 0x78;
    constexpr uint32_t PlotModel_OutbuildingList           = 0x80;
    constexpr uint32_t PlotModel_MainBuildingLoot          = 0x88;
    constexpr uint32_t PlotModel_CompoundWallLoot          = 0x90;
    constexpr uint32_t PlotModel_OutbuildingLoots          = 0x98;
    constexpr uint32_t PlotData_OwnerPublicId              = 0x28;

    constexpr uint32_t PlotDesc_Position                   = 0x10;
    constexpr uint32_t PlotDesc_Aabb                       = 0x38;
    constexpr uint32_t PlotDesc_MainBuildingSlot           = 0xA0;
    constexpr uint32_t PlotDesc_CompoundWallSlot           = 0xB0;
    constexpr uint32_t PlotDesc_OutbuildingSlots           = 0xC0;

    constexpr uint32_t PlotSlot_CommonPartData             = 0x30;
    constexpr uint32_t PlotSlot_ClientPartData             = 0x38;
    constexpr uint32_t PlotSlot_SlotDescription            = 0x40;
    constexpr uint32_t PlotCommon_SpotIndex                = 0x20;
    constexpr uint32_t PlotCommon_IsLocked                 = 0x28;
    constexpr uint32_t PlotCommon_IsReservedForMove        = 0x30;
    constexpr uint32_t PlotCommon_OwnerPublicId            = 0x38;
    constexpr uint32_t PlotCommon_OwnerNickname            = 0x40;
    constexpr uint32_t PlotCommon_OwnerClanId              = 0x48;
    constexpr uint32_t PlotCommon_OwnerClanName            = 0x50;
    constexpr uint32_t PlotCommon_OwnerClanTag             = 0x58;
    constexpr uint32_t PlotClient_LockedSpotIndex          = 0x20;
    constexpr uint32_t PlotClient_IsUnderConstruction      = 0x28;

    constexpr uint32_t MainBuilding_DescriptionModel       = 0x10;
    constexpr uint32_t MainBuilding_InitializeModel        = 0x18;
    constexpr uint32_t MainBuilding_CollectionTable        = 0x30;
    constexpr uint32_t MainBuilding_StorageSlots           = 0x38;
    constexpr uint32_t MainBuilding_Storages               = 0x40;
    constexpr uint32_t MainBuilding_ShelvingSlots          = 0x48;
    constexpr uint32_t MainBuilding_Shelvings              = 0x50;
    constexpr uint32_t MainBuilding_CarGarage              = 0x58;
    constexpr uint32_t MainBuilding_MoneyWorkbench         = 0x60;
    constexpr uint32_t MainBuilding_PlotContainers         = 0x90;
    constexpr uint32_t MainBuilding_DefenseBlockPublic     = 0xA8;
    constexpr uint32_t MainBuilding_CargoOpenWB            = 0xC0;
    constexpr uint32_t MainBuilding_CargoExchangeWB        = 0xC8;

    constexpr uint32_t Outbuilding_DescriptionModel        = 0x10;
    constexpr uint32_t Outbuilding_InitializeModel         = 0x18;
    constexpr uint32_t Outbuilding_CollectionTable         = 0x30;
    constexpr uint32_t Outbuilding_CarGarage               = 0x38;
    constexpr uint32_t Outbuilding_HelicopterGarage        = 0x40;
    constexpr uint32_t Outbuilding_StorageSlots            = 0x48;
    constexpr uint32_t Outbuilding_Storages                = 0x50;
    constexpr uint32_t Outbuilding_ShelvingSlots           = 0x58;
    constexpr uint32_t Outbuilding_Shelvings               = 0x60;
    constexpr uint32_t Outbuilding_DefenseBlockPublic      = 0x98;
    constexpr uint32_t Outbuilding_CargoOpenWB             = 0xB0;
    constexpr uint32_t Outbuilding_CargoExchangeWB         = 0xB8;
    constexpr uint32_t Outbuilding_CargoProdWB             = 0xC8;
    constexpr uint32_t Outbuilding_CargoChargeWB           = 0xD0;

    constexpr uint32_t CompoundWall_DescriptionModel       = 0x10;
    constexpr uint32_t CompoundWall_InitializeModel        = 0x18;
    constexpr uint32_t CompoundWall_DefenseBlockPublic     = 0x68;

    constexpr uint32_t InitializeMainBuilding_SlotModel    = 0x18;
    constexpr uint32_t InitializeOutbuilding_SlotDesc      = 0x18;
    constexpr uint32_t InitializeCompoundWall_SlotModel    = 0x18;

    constexpr uint32_t CompoundWallDesc_DefenseBlock       = 0x38;
    constexpr uint32_t OutbuildingDesc_DefenseBlock        = 0x68;
    constexpr uint32_t MainBuildingDesc_DefenseBlock       = 0x88;
    constexpr uint32_t LocCompoundWallDesc_Aabb            = 0x20;
    constexpr uint32_t LocCompoundWallDesc_DefenseBlock    = 0x38;
    constexpr uint32_t LocOutbuildingDesc_StoragePoints    = 0x40;
    constexpr uint32_t LocOutbuildingDesc_ShelvingPoints   = 0x48;
    constexpr uint32_t LocOutbuildingDesc_Aabb             = 0x60;
    constexpr uint32_t LocOutbuildingDesc_DefenseBlock     = 0x78;
    constexpr uint32_t LocMainBuildingDesc_StoragePoints   = 0x38;
    constexpr uint32_t LocMainBuildingDesc_ShelvingPoints  = 0x48;
    constexpr uint32_t LocMainBuildingDesc_Aabb            = 0x98;
    constexpr uint32_t LocMainBuildingDesc_DefenseBlock    = 0xB0;
    constexpr uint32_t LocStorageDesc_EntityIds            = 0x10;
    constexpr uint32_t LocPlotContainerDesc_EntityIds      = 0x18;
    constexpr uint32_t StorageEntityIds_ModelEntityId      = 0x10;
    constexpr uint32_t StorageEntityIds_InventoryEntityId  = 0x14;
    constexpr uint32_t PlotContainer_Description           = 0x10;
    constexpr uint32_t BuildingLoot_Description            = 0x10;
    constexpr uint32_t StorageBox_DescriptionModel         = 0x20;
    constexpr uint32_t ShelvingModel_DescriptionModel      = 0x18;

    constexpr uint32_t DefenseBlockPublic_DescModel        = 0x10;
    constexpr uint32_t DefenseBlockPublic_IsRaided         = 0x20;
    constexpr uint32_t DefenseBlockPrivate_Id              = 0x10;
    constexpr uint32_t DefenseBlockPrivate_BasePoints      = 0x14;
    constexpr uint32_t DefenseBlockPrivate_DefensePoints   = 0x28;
    constexpr uint32_t DefenseBlockDesc_BasePoints         = 0x20;

    constexpr uint32_t PrimitiveModel_Data                 = 0x10;
    constexpr uint32_t BasePrimitiveData_Value             = 0x18;
    constexpr uint32_t StorageBox_BreachState              = 0x40;
    constexpr uint32_t BreachState_Data                    = 0x10;

    constexpr uint32_t MoneyWorkbench_Data                 = 0x10;
    constexpr uint32_t MoneyWorkbenchData_DirtyAmount      = 0x20;
    constexpr uint32_t MoneyWorkbenchData_CleanAmount      = 0x28;

    // World Items, Cargo & Inventory UI Reveal
    constexpr uint32_t InventoryDialog_CurrentInventory    = 0x18;
    constexpr uint32_t InventoryModel_Description          = 0x10;
    constexpr uint32_t InventoryModel_Slots                = 0x18;
    constexpr uint32_t InventorySlot_Description           = 0x10;
    constexpr uint32_t InventorySlot_ItemModel             = 0x18;
    constexpr uint32_t InventorySlot_StackModel            = 0x20;
    constexpr uint32_t InventorySlot_AmmoModel             = 0x28;
    constexpr uint32_t InventorySlot_DurabilityModel       = 0x30;
    constexpr uint32_t InventoryItemDesc_Rarity            = 0x30;
    constexpr uint32_t InventoryItemDesc_Durability        = 0x90;
    constexpr uint32_t InventoryItemDesc_HasDurability     = 0x94;

    constexpr uint32_t RevealSlotUpdater_Model             = 0x20;
    constexpr uint32_t RevealSlotUpdater_InventoryView     = 0x30;
    constexpr uint32_t RevealSlotUpdater_SlotModel         = 0x50;
    constexpr uint32_t RevealSlotUpdater_SlotIndex         = 0x58;
    constexpr uint32_t RevealSlotUpdater_Content           = 0x70;
    constexpr uint32_t RevealSlotUpdater_CurrentItem       = 0x78;
    constexpr uint32_t RevealSlotUpdater_State             = 0x80;
    constexpr uint32_t RevealView_SelfRectTransform        = 0x20;
    constexpr uint32_t RevealView_Background               = 0x28;
    constexpr uint32_t RevealView_ScanFxView               = 0x30;
    constexpr uint32_t RevealView_IconRevealFxView         = 0x38;
    constexpr uint32_t RevealView_ShineFxView              = 0x40;

    constexpr uint32_t CellsSlotUpdater_View               = 0x100;
    constexpr uint32_t CellsSlotUpdater_Inventory          = 0x120;
    constexpr uint32_t CellsSlotUpdater_SlotModel          = 0x128;
    constexpr uint32_t CellsSlotUpdater_CurrentItem        = 0x130;
    constexpr uint32_t CellsSlotUpdater_DisposableContent  = 0x138;
    constexpr uint32_t CellsItemView_Transform             = 0x58;

    constexpr uint32_t CargoModel_Id                       = 0x18;
    constexpr uint32_t CargoModel_Description              = 0x28;
    constexpr uint32_t CargoModel_Transform                = 0x30;
    constexpr uint32_t CargoModel_InteractPos              = 0x38;
    constexpr uint32_t CargoModel_CumulativePoints         = 0x58;
    constexpr uint32_t CargoDesc_Rare                      = 0x20;
    constexpr uint32_t CargoDesc_ExchangeCoinsReward       = 0x34;
    constexpr uint32_t CargoDesc_ExchangeCargoFunc         = 0x58;
    constexpr uint32_t CargoDesc_ImprovedExchangeCargoFunc = 0x60;
    constexpr uint32_t CargoDesc_ProductionRecipeFunc      = 0x70;
    constexpr uint32_t CargoDesc_ChargedCollectRewardFunc  = 0x80;
    constexpr uint32_t ChargedReward_RewardItemFunc        = 0x28;
    constexpr uint32_t ChargedReward_MinItems              = 0x30;
    constexpr uint32_t EventCargoSpawn_IsActive            = 0x10;
    constexpr uint32_t EventCargoSpawn_IsOpened            = 0x18;
    constexpr uint32_t EventCargoSpawn_Desc                = 0x20;
    constexpr uint32_t EventCargoDesc_Position             = 0x24;
    constexpr uint32_t BuildingCargo_StateOrCargo          = 0x10;
    constexpr uint32_t BuildingCargo_Description           = 0x18;
    constexpr uint32_t BuildingCargoDesc_Position          = 0x24;
    constexpr uint32_t CargoSlotData_CargoProp             = 0x20;
    constexpr uint32_t ShelvingModel_CargoInventory        = 0x20;
    constexpr uint32_t CargoOpenWB_LocationDesc            = 0x20;
    constexpr uint32_t CargoOpenWB_Slots                   = 0x28;
    constexpr uint32_t CargoOpenSlot_Data                  = 0x10;
    constexpr uint32_t CargoOpenSlot_InteractPos           = 0x20;
    constexpr uint32_t CargoOpenSlotInv_Inventory          = 0x18;
    constexpr uint32_t CargoExchangeWB_LocationDesc        = 0x20;
    constexpr uint32_t CargoExchangeWB_Slots               = 0x40;
    constexpr uint32_t CargoExchangeSlot_Data              = 0x10;
    constexpr uint32_t CargoExchangeSlotData_Cargo         = 0x20;
    constexpr uint32_t CargoProdWB_LocationDesc            = 0x20;
    constexpr uint32_t CargoProdWB_Recipe                  = 0x40;
    constexpr uint32_t CargoProdWB_ResultCountLeft         = 0x50;
    constexpr uint32_t CargoProdWB_ResultSlots             = 0x60;
    constexpr uint32_t LocCargoProdWBDesc_Position         = 0x20;
    constexpr uint32_t LocCargoProdWBDesc_LootSpawnPos     = 0x58;
    constexpr uint32_t CargoChargeWB_LocationDesc          = 0x20;
    constexpr uint32_t CargoChargeWB_CargoInventory        = 0x40;
    constexpr uint32_t LocCargoChargeWBDesc_Position       = 0x20;
    constexpr uint32_t LocCargoChargeWBDesc_LootSpawnPos   = 0x50;
    constexpr uint32_t InventoryPages_Inventories          = 0x20;
    constexpr uint32_t CargoInvPages_Inventories           = 0x28;
    constexpr uint32_t FurnitureLoot_PositionModel         = 0x18;
    constexpr uint32_t FurnitureLoot_InteractPositionModel = 0x20;
    constexpr uint32_t FurnitureLootInv_InvPages           = 0x28;
    constexpr uint32_t FurnitureLootInv_CargoPages         = 0x30;
    constexpr uint32_t BuildingLoot_PositionModel          = 0x18;
    constexpr uint32_t PlotLoot_PositionModel              = 0x18;
    constexpr uint32_t VehicleLoot_Transform               = 0x20;
    constexpr uint32_t VehicleLoot_InteractPos             = 0x28;
    constexpr uint32_t BuilderLootInv_InvPages             = 0x20;
    constexpr uint32_t BuilderLootInv_CargoPages           = 0x28;
    constexpr uint32_t PlotVehicle_Data                    = 0x10;
    constexpr uint32_t PlotVehicle_DescModel               = 0x20;
    constexpr uint32_t PlotVehicleData_IsSpawned           = 0x20;
    constexpr uint32_t PlotVehicleData_Description         = 0x28;
    constexpr uint32_t PlotVehicleTrunk_Inventory          = 0x20;
    constexpr uint32_t PlotVehicleTrunk_CargoInventory     = 0x38;
    constexpr uint32_t VehicleLootInv_Inventory            = 0x18;
    constexpr uint32_t VehicleLootInv_CargoInventory       = 0x28;
    constexpr uint32_t LocPlotSpots_Preset                 = 0x38;
    constexpr uint32_t CargoProdResultSlot_Cargo           = 0x18;
    constexpr uint32_t CargoProdWB_Description             = 0x18;
    constexpr uint32_t CargoProdWBDesc_SpawnLootPoint      = 0x50;
    constexpr uint32_t CollectionTable_DescModel           = 0x10;
    constexpr uint32_t CollectionTable_RewardModel         = 0x30;
    constexpr uint32_t CollectionTable_SlotModels          = 0x38;
    constexpr uint32_t CollectionTableSlot_Data            = 0x18;
    constexpr uint32_t CollectionTableSlotData_Items       = 0x28;
    constexpr uint32_t CollectionTableDesc_Position        = 0x3C;
    constexpr uint32_t CollectionTableDesc_RewardPos       = 0x50;

    constexpr uint32_t LootModel_Id                        = 0x10;
    constexpr uint32_t LootModel_Transform                 = 0x20;
    constexpr uint32_t LootModel_InteractPos               = 0x28;
    constexpr uint32_t LootEntityInv_Inventory             = 0x30;
    constexpr uint32_t StaticLoot_IsTaken                  = 0x10;
    constexpr uint32_t StaticLoot_Desc                     = 0x18;
    constexpr uint32_t StaticLootDesc_Position             = 0x30;
    constexpr uint32_t RandomLoot_IsTaken                  = 0x10;
    constexpr uint32_t RandomLoot_Item                     = 0x18;
    constexpr uint32_t RandomLoot_Desc                     = 0x20;
    constexpr uint32_t RandomLootDesc_Position             = 0x24;
}

} // namespace rr::offsets

