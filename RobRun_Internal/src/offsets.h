#pragma once
#include <cstdint>

// All RVAs and field offsets verified against ROB RUN (Dec 18 2026 build, Unity 6000.3.18f1 x64 IL2CPP)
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
    constexpr uintptr_t UnityEntry_Awake                              = 0x0EA85A0;
    constexpr uintptr_t UnityEntry_Update                             = 0x0EA8B20;
    constexpr uintptr_t UnityEntry_get_Game                           = 0x0708000;
    constexpr uintptr_t Game_Update                                   = 0x0E98F20;
    constexpr uintptr_t BuiltInUpdater_UpdateCursorLockMode           = 0x0E915C0;

    // Anti-Cheat / Telemetry / Error Handling
    constexpr uintptr_t EosInitializer_Initialize                     = 0x0EA9D40;
    constexpr uintptr_t EosPlatformInterfaces_Set                     = 0x2E290E0;
    constexpr uintptr_t StartGameProcessor_SendViolationType          = 0x0EB7800;
    constexpr uintptr_t StartGameProcessor_IntegrityCallback          = 0x0EB7A20; // <Process>b__14_0
    constexpr uintptr_t EOS_OnClientIntegrityViolated_EntryPoint      = 0x0E886A0;
    constexpr uintptr_t SecurityViolationCheckUpdater_Update          = 0x0EE5AC0;
    constexpr uintptr_t UserBanCheckUpdater_Update                    = 0x0EEA260;
    constexpr uintptr_t PlayerInfoReporter_Report                     = 0x0EE2390;
    constexpr uintptr_t AntiCheatBattleUpdater_Update                 = 0x0C9BF80;
    constexpr uintptr_t AntiCheatBattleUpdater_BeginSession           = 0x0C9B330;

    // Lazy P/Invoke cached pointers & runtime globals in GameAssembly.dll .data
    constexpr uintptr_t PInvoke_EOS_AddNotifyClientIntegrityViolated  = 0x78D2900;
    constexpr uintptr_t PInvoke_EOS_Platform_GetAntiCheatClientInterface = 0x78D33C0;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_GetModuleBuildId  = 0x78D2938;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_BeginSession      = 0x78D2928;
    constexpr uintptr_t PInvoke_EOS_AntiCheatClient_EndSession        = 0x78D2930;
    constexpr uintptr_t PInvoke_SteamAPI_RestartAppIfNecessary        = 0x78D06D0;
    constexpr uintptr_t Il2Cpp_DomainGlobal                           = 0x78F7388;

    // BroadPhase Physics Callbacks (IBroadPhaseCallback::HandleContact)
    constexpr uintptr_t ClientShooterBroadPhase_HandleContact         = 0x0D38880;
    constexpr uintptr_t ShooterBroadPhase_HandleContact               = 0x40E1B90;
    constexpr uintptr_t HubBroadPhase_HandleContact                   = 0x40BE0D0;
    constexpr uintptr_t PrisonBroadPhase_HandleContact                = 0x40C0280;
    constexpr uintptr_t DefaultBroadPhase_HandleContact               = 0x40BDE60;

    // Character, Physics & Prediction
    constexpr uintptr_t CharacterTransformModel_SetPosition_XYZ       = 0x4127030;
    constexpr uintptr_t CharacterTransformModel_SetPosition_Vec3      = 0x4133720;
    constexpr uintptr_t CharacterTransformModel_get_X                 = 0x0793110;
    constexpr uintptr_t CharacterTransformModel_get_Y                 = 0x0793120;
    constexpr uintptr_t CharacterTransformModel_get_Z                 = 0x0793130;
    constexpr uintptr_t TransformModel_SetPosition_XYZ                = 0x4145C70;
    constexpr uintptr_t TransformModel_SetPosition_Vec3               = 0x4145BD0;
    constexpr uintptr_t TransformModel_get_X                          = 0x4145F20;
    constexpr uintptr_t TransformModel_get_Y                          = 0x4145F70;
    constexpr uintptr_t TransformModel_get_Z                          = 0x4145FC0;
    constexpr uintptr_t CharacterTransformExt_SetPosition             = 0x313F7D0;
    constexpr uintptr_t PhysicsSceneModel_Warp                        = 0x41A6050;
    constexpr uintptr_t PhysicsSceneModel_SetLinearVelocity           = 0x41A5BF0;
    constexpr uintptr_t PhysicsSceneModel_SetEnabled                  = 0x41A5B00;
    constexpr uintptr_t PhysicsSceneModel_Awake                       = 0x41A08C0;
    constexpr uintptr_t BattleCharacterExt_IsDisabledNonStatic        = 0x31313E0;
    constexpr uintptr_t SimulatePreviousTicksUpdater_Update           = 0x0D2EDA0;
    constexpr uintptr_t SimulateNewTickUpdater_Update                 = 0x0D2ED00;
    constexpr uintptr_t PredictionSimulationModel_IsNeedRecon         = 0x0D29FA0;
    constexpr uintptr_t UpdateCharsRuntimeModelsUpdater_Update        = 0x0D32C50;
    constexpr uintptr_t UpdateCharsRuntimeModelsUpdater_NeedUpdate    = 0x0D32AA0;
    constexpr uintptr_t BattleCharPredictionPosUpdater_Update         = 0x0C059E0;
    constexpr uintptr_t MovementInterpolationUpdater_OnUpdate         = 0x0C0F3D0;
    constexpr uintptr_t DoorPhysicsStateSystem_Tick                   = 0x386A090;
    constexpr uintptr_t DoorPhysicsModel_SyncPhysicsWithState         = 0x4211740;
    constexpr uintptr_t LocationSafeDoorModel_get_IsUnlocked          = 0x41F34A0;
    constexpr uintptr_t LocationSafeDoorModel_set_IsUnlocked          = 0x41F3550;

    // UnityEngine.CoreModule (RVAs from Dec 18 installed build).
    constexpr uintptr_t UnityObject_FindObjectsOfType                 = 0x58A4E70;
    constexpr uintptr_t Camera_get_main                               = 0x57F8550;
    constexpr uintptr_t Transform_get_forward                         = 0x58B6F20;
    constexpr uintptr_t Transform_get_right                           = 0x58B78A0;
    constexpr uintptr_t Transform_get_position                        = 0x58B7800;
    constexpr uintptr_t Cursor_set_visible                            = 0x58689A0;
    constexpr uintptr_t Cursor_get_lockState                          = 0x5868930;
    constexpr uintptr_t Cursor_set_lockState                          = 0x5868960;
    constexpr uintptr_t Screen_get_width                              = 0x582BC40;
    constexpr uintptr_t Screen_get_height                             = 0x582BA90;
    constexpr uintptr_t Camera_WorldToScreenPoint                     = 0x57F6680;
    constexpr uintptr_t Camera_get_fieldOfView                        = 0x57F7E70;
    constexpr uintptr_t Camera_set_fieldOfView                        = 0x57FB3E0;

    // Combat, Entities, Rotation & Recoil
    constexpr uintptr_t PlayerRotationInput_SetRotation               = 0x0BA10B0;
    constexpr uintptr_t LookDirection_Set                             = 0x315F830;
    constexpr uintptr_t SpriteRecoilModelUpdater_Update               = 0x0A5E340;
    constexpr uintptr_t OpticsShootRecoilUpdater_Update               = 0x0BB3770;
    constexpr uintptr_t PlayerCamShotAnimUpdater_Update               = 0x0A57380;
    constexpr uintptr_t PlayerFakeSpreadModelUpdater_Update           = 0x0A57DA0;
    constexpr uintptr_t CrouchModel_get_IsCrouching                   = 0x4201D60;
    constexpr uintptr_t HealthModel_get_IsDead                        = 0x41DF5E0;
    constexpr uintptr_t HealthModel_get_Amount                        = 0x41DF540;
    constexpr uintptr_t HealthModel_get_MaxAmount                     = 0x0747C20;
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
}

} // namespace rr::offsets

