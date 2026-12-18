#pragma once
#include <cstdint>

// All RVAs and field offsets verified directly against ROB RUN (Unity 6000.3.18f1 x64 IL2CPP)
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
    constexpr uintptr_t UnityEntry_Awake                              = 0x10A9690;
    constexpr uintptr_t UnityEntry_Update                             = 0x10A9C10;
    constexpr uintptr_t UnityEntry_get_Game                           = 0x07AC000;
    constexpr uintptr_t Game_Update                                   = 0x1098E90;
    constexpr uintptr_t BuiltInUpdater_UpdateCursorLockMode           = 0x1092900;

    // Anti-Cheat / Telemetry / Error Handling
    constexpr uintptr_t EosInitializer_Initialize                     = 0x10AAE00;
    constexpr uintptr_t EosPlatformInterfaces_Set                     = 0x35DA270;
    constexpr uintptr_t StartGameProcessor_SendViolationType          = 0x10B9190;
    constexpr uintptr_t StartGameProcessor_IntegrityCallback          = 0x10B93B0; // <Process>b__14_0
    constexpr uintptr_t EOS_OnClientIntegrityViolated_EntryPoint      = 0x10899E0;
    constexpr uintptr_t SecurityViolationCheckUpdater_Update          = 0x10E5110;
    constexpr uintptr_t UserBanCheckUpdater_Update                    = 0x10E7AE0;
    constexpr uintptr_t PlayerInfoReporter_Report                     = 0x10E2390;
    constexpr uintptr_t AntiCheatBattleUpdater_Update                 = 0x0D4DB90;
    constexpr uintptr_t AntiCheatBattleUpdater_BeginSession           = 0x0D4CF40;

    // Lazy P/Invoke cached pointers & runtime globals in GameAssembly.dll .data
    constexpr uintptr_t PInvoke_EOS_AddNotifyClientIntegrityViolated  = 0x86B20F8;
    constexpr uintptr_t PInvoke_EOS_Platform_GetAntiCheatClientInterface = 0x86B2BB8;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_GetModuleBuildId  = 0x86B2130;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_BeginSession      = 0x86B2120;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_EndSession        = 0x86B2128;
    constexpr uintptr_t PInvoke_SteamAPI_RestartAppIfNecessary        = 0x86AF648;
    constexpr uintptr_t Il2Cpp_DomainGlobal                           = 0x86D9608;

    // BroadPhase Physics Callbacks (IBroadPhaseCallback::HandleContact)
    constexpr uintptr_t ClientShooterBroadPhase_HandleContact         = 0x0E82620;
    constexpr uintptr_t ShooterBroadPhase_HandleContact               = 0x465C500;
    constexpr uintptr_t HubBroadPhase_HandleContact                   = 0x4638E80;
    constexpr uintptr_t PrisonBroadPhase_HandleContact                = 0x463B030;
    constexpr uintptr_t DefaultBroadPhase_HandleContact               = 0x4638C10;

    // Character, Physics & Prediction
    constexpr uintptr_t CharacterTransformModel_SetPosition_XYZ       = 0x48CF250;
    constexpr uintptr_t CharacterTransformModel_SetPosition_Vec3      = 0x48DBA20;
    constexpr uintptr_t CharacterTransformModel_get_X                 = 0x08361C0;
    constexpr uintptr_t CharacterTransformModel_get_Y                 = 0x08361D0;
    constexpr uintptr_t CharacterTransformModel_get_Z                 = 0x08361E0;
    constexpr uintptr_t TransformModel_SetPosition_XYZ                = 0x48ED500;
    constexpr uintptr_t TransformModel_SetPosition_Vec3               = 0x48ED460;
    constexpr uintptr_t TransformModel_get_X                          = 0x48ED7B0;
    constexpr uintptr_t TransformModel_get_Y                          = 0x48ED800;
    constexpr uintptr_t TransformModel_get_Z                          = 0x48ED850;
    constexpr uintptr_t CharacterTransformExt_SetPosition             = 0x39642D0;
    constexpr uintptr_t PhysicsSceneModel_Warp                        = 0x494B670;
    constexpr uintptr_t PhysicsSceneModel_SetLinearVelocity           = 0x494B210;
    constexpr uintptr_t PhysicsSceneModel_SetEnabled                  = 0x494B120;
    constexpr uintptr_t PhysicsSceneModel_Awake                       = 0x4945FF0;
    constexpr uintptr_t BattleCharacterExt_IsDisabledNonStatic        = 0x3955050;
    constexpr uintptr_t SimulatePreviousTicksUpdater_Update           = 0x0E77440;
    constexpr uintptr_t SimulateNewTickUpdater_Update                 = 0x0E773A0;
    constexpr uintptr_t PredictionSimulationModel_IsNeedRecon         = 0x0E72460;
    constexpr uintptr_t UpdateCharsRuntimeModelsUpdater_Update        = 0x0E7B3F0;
    constexpr uintptr_t UpdateCharsRuntimeModelsUpdater_NeedUpdate    = 0x0E7B0B0;
    constexpr uintptr_t BattleCharPredictionPosUpdater_Update         = 0x0CD4BF0;
    constexpr uintptr_t MovementInterpolationUpdater_OnUpdate         = 0x0CDD320;
    constexpr uintptr_t DoorPhysicsStateSystem_Tick                   = 0x41195B0;
    constexpr uintptr_t DoorPhysicsModel_SyncPhysicsWithState         = 0x4984B90;
    constexpr uintptr_t LocationSafeDoorModel_get_IsUnlocked          = 0x4965CA0;
    constexpr uintptr_t LocationSafeDoorModel_set_IsUnlocked          = 0x4965D50;

    // UnityEngine.CoreModule (RVAs from installed-build dump; the previous
    // block was stale by ~0x25800 and made every RVA fallback call the wrong
    // function, corrupting camera FOV and camera-basis reads).
    constexpr uintptr_t UnityObject_FindObjectsOfType                 = 0x62EA960;
    constexpr uintptr_t Camera_get_main                               = 0x623CA00;
    constexpr uintptr_t Transform_get_forward                         = 0x632C050;
    constexpr uintptr_t Transform_get_right                           = 0x632C9E0;
    constexpr uintptr_t Transform_get_position                        = 0x632C940;
    constexpr uintptr_t Cursor_set_visible                            = 0x62AE0A0;
    constexpr uintptr_t Cursor_get_lockState                          = 0x62AE030;
    constexpr uintptr_t Cursor_set_lockState                          = 0x62AE060;
    constexpr uintptr_t Screen_get_width                              = 0x6271270;
    constexpr uintptr_t Screen_get_height                             = 0x62710C0;
    constexpr uintptr_t Camera_WorldToScreenPoint                     = 0x623AB30;
    constexpr uintptr_t Camera_get_fieldOfView                        = 0x623C320;
    constexpr uintptr_t Camera_set_fieldOfView                        = 0x623F890;

    // Combat, Entities, Rotation & Recoil
    constexpr uintptr_t PlayerRotationInput_SetRotation               = 0x0C3B9C0;
    constexpr uintptr_t LookDirection_Set                             = 0x4966FE0;
    constexpr uintptr_t SpriteRecoilModelUpdater_Update               = 0x0B2F6A0;
    constexpr uintptr_t OpticsShootRecoilUpdater_Update               = 0x0C83DE0;
    constexpr uintptr_t PlayerCamShotAnimUpdater_Update               = 0x0B2A350;
    constexpr uintptr_t PlayerFakeSpreadModelUpdater_Update           = 0x0B2AD00;
    constexpr uintptr_t CrouchModel_get_IsCrouching                   = 0x49756B0;
    constexpr uintptr_t HealthModel_get_IsDead                        = 0x4989A00;
    constexpr uintptr_t HealthModel_get_Amount                        = 0x4989960;
    constexpr uintptr_t HealthModel_get_MaxAmount                     = 0x07EACD0;
    constexpr uintptr_t PlayerRoleDesc_get_IsCop                      = 0x45732E0;
    constexpr uintptr_t PlayerRoleDesc_get_IsCitizen                  = 0x45731E0;
    constexpr uintptr_t PlayerRoleDesc_get_IsPrisoner                 = 0x4573440;
    constexpr uintptr_t PlayerRoleDesc_get_IsRobber                   = 0x45734C0;
    constexpr uintptr_t PlayerRoleDesc_get_IsSettler                  = 0x4573540;
    constexpr uintptr_t PlayerRoleDesc_get_IsClanBattleMember         = 0x4573260;
    constexpr uintptr_t PlayerRoleDesc_get_IsHubber                   = 0x4573360;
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

    // Game.Battle.EntityModel.Player.PlayerRotationInputModel (angles in radians)
    constexpr uint32_t RotInput_Yaw                        = 0x10;
    constexpr uint32_t RotInput_Pitch                      = 0x14;
    constexpr uint32_t RotInput_Roll                       = 0x18;
    constexpr uint32_t RotInput_Rotation                   = 0x1C;
    constexpr uint32_t RotInput_Look                       = 0x2C;

    // Game.Battle.BattleEntitiesModel
    constexpr uint32_t BattleEntities_PhysicsSceneModel    = 0x10;
    constexpr uint32_t BattleEntities_PhysicsBodiesModel   = 0x40;
    constexpr uint32_t BattleEntities_ModelsDict           = 0x50;
    constexpr uint32_t BattleEntities_Player               = 0xD0;
    constexpr uint32_t BattleEntities_EntityModels         = 0xE0;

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
    constexpr uint32_t BattleChar_StateModel               = 0x1E0;
    constexpr uint32_t BattleChar_KnockoutModel            = 0x298;
    constexpr uint32_t BattleChar_KnockdownModel           = 0x2D0;
    constexpr uint32_t BattleChar_ProlongedInteraction     = 0x340;
    constexpr uint32_t BattleChar_TimeFalling              = 0x348;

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
    constexpr uint32_t BattleChar_Role                     = 0x208;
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
}

} // namespace rr::offsets

