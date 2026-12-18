// robrun_eac_emu/eos_ac_hooks.hpp
#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>

#ifndef EOS_CALL
#define EOS_CALL __stdcall
#endif

// ============================================================================
// Epic Online Services (EOS) SDK C ABI Types & Anti-Cheat Client Structures
// ============================================================================
#pragma pack(push, 8)

using EOS_EResult = int32_t;
using EOS_Bool = int32_t;
using EOS_NotificationId = uint64_t;
using EOS_EAntiCheatClientMode = int32_t;
using EOS_EAntiCheatClientViolationType = int32_t;
using EOS_EAntiCheatCommonClientType = int32_t;
using EOS_EAntiCheatCommonClientPlatform = int32_t;
using EOS_AntiCheatCommon_ClientHandle = void*;

struct EOS_PlatformHandle;
struct EOS_AntiCheatClientHandle;
struct EOS_ProductUserIdDetails;

using EOS_HPlatform = EOS_PlatformHandle*;
using EOS_HAntiCheatClient = EOS_AntiCheatClientHandle*;
using EOS_ProductUserId = EOS_ProductUserIdDetails*;

inline constexpr EOS_EResult EOS_Success = 0;
inline constexpr EOS_EResult EOS_InvalidParameters = 3;
inline constexpr EOS_EResult EOS_InvalidState = 5;
inline constexpr EOS_NotificationId EOS_INVALID_NOTIFICATIONID = 0ULL;

inline constexpr EOS_EAntiCheatClientMode EOS_ACCM_Invalid = 0;
inline constexpr EOS_EAntiCheatClientMode EOS_ACCM_ClientServer = 1;
inline constexpr EOS_EAntiCheatClientMode EOS_ACCM_PeerToPeer = 2;

inline constexpr EOS_EAntiCheatClientViolationType EOS_ACCVT_Invalid = 0;

inline constexpr uintptr_t kSentinelAntiCheatHandleValue = 0x1337BEEF00000001ULL;

struct EOS_AntiCheatClient_BeginSessionOptions {
    int32_t ApiVersion;
    EOS_ProductUserId LocalUserId;
    EOS_EAntiCheatClientMode Mode;
};

struct EOS_AntiCheatClient_EndSessionOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_AddNotifyMessageToServerOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_OnMessageToServerCallbackInfo {
    void* ClientData;
    const void* MessageData;
    uint32_t MessageDataSizeBytes;
};

using EOS_AntiCheatClient_OnMessageToServerCallback =
    void(EOS_CALL*)(const EOS_AntiCheatClient_OnMessageToServerCallbackInfo* Data);

struct EOS_AntiCheatClient_AddNotifyClientIntegrityViolatedOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_OnClientIntegrityViolatedCallbackInfo {
    void* ClientData;
    EOS_EAntiCheatClientViolationType ViolationType;
    const char* ViolationMessage;
};

using EOS_AntiCheatClient_OnClientIntegrityViolatedCallback =
    void(EOS_CALL*)(const EOS_AntiCheatClient_OnClientIntegrityViolatedCallbackInfo* Data);

struct EOS_AntiCheatClient_ReceiveMessageFromServerOptions {
    int32_t ApiVersion;
    uint32_t DataLengthBytes;
    const void* Data;
};

static_assert(sizeof(EOS_AntiCheatClient_ReceiveMessageFromServerOptions) == 16,
    "EOS_AntiCheatClient_ReceiveMessageFromServerOptions must be 16 bytes");
static_assert(offsetof(EOS_AntiCheatClient_ReceiveMessageFromServerOptions, ApiVersion) == 0,
    "ApiVersion offset mismatch");
static_assert(offsetof(EOS_AntiCheatClient_ReceiveMessageFromServerOptions, DataLengthBytes) == 4,
    "DataLengthBytes must be at +0x04 per EOS C SDK ABI");
static_assert(offsetof(EOS_AntiCheatClient_ReceiveMessageFromServerOptions, Data) == 8,
    "Data must be at +0x08 per EOS C SDK ABI");

struct EOS_AntiCheatClient_PollStatusOptions {
    int32_t ApiVersion;
    uint32_t OutMessageLength;
};

struct EOS_AntiCheatClient_RegisterPeerOptions {
    int32_t ApiVersion;
    EOS_AntiCheatCommon_ClientHandle PeerHandle;
    EOS_EAntiCheatCommonClientType ClientType;
    EOS_EAntiCheatCommonClientPlatform ClientPlatform;
    uint32_t AuthenticationTimeout;
    EOS_ProductUserId AccountId_DEPRECATED;
    const char* IpAddress;
    EOS_ProductUserId PeerProductUserId;
};

struct EOS_AntiCheatClient_UnregisterPeerOptions {
    int32_t ApiVersion;
    EOS_AntiCheatCommon_ClientHandle PeerHandle;
};

struct EOS_AntiCheatClient_ReceiveMessageFromPeerOptions {
    int32_t ApiVersion;
    EOS_AntiCheatCommon_ClientHandle PeerHandle;
    uint32_t DataLengthBytes;
    const void* Data;
};

static_assert(sizeof(EOS_AntiCheatClient_ReceiveMessageFromPeerOptions) == 32,
    "EOS_AntiCheatClient_ReceiveMessageFromPeerOptions must be 32 bytes");
static_assert(offsetof(EOS_AntiCheatClient_ReceiveMessageFromPeerOptions, PeerHandle) == 8,
    "PeerHandle offset mismatch");
static_assert(offsetof(EOS_AntiCheatClient_ReceiveMessageFromPeerOptions, DataLengthBytes) == 16,
    "DataLengthBytes must be at +0x10 per EOS C SDK ABI");
static_assert(offsetof(EOS_AntiCheatClient_ReceiveMessageFromPeerOptions, Data) == 24,
    "Data must be at +0x18 per EOS C SDK ABI");

struct EOS_AntiCheatClient_AddNotifyMessageToPeerOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_AddNotifyPeerActionRequiredOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_AddNotifyPeerAuthStatusChangedOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_AddExternalIntegrityCatalogOptions {
    int32_t ApiVersion;
    const char* PathToBinFile;
};

struct EOS_AntiCheatClient_GetProtectMessageOutputLengthOptions {
    int32_t ApiVersion;
    uint32_t DataLengthBytes;
};

struct EOS_AntiCheatClient_ProtectMessageOptions {
    int32_t ApiVersion;
    uint32_t DataLengthBytes;
    const void* Data;
    uint32_t OutBufferSizeBytes;
};

static_assert(sizeof(EOS_AntiCheatClient_ProtectMessageOptions) == 24,
    "EOS_AntiCheatClient_ProtectMessageOptions must be 24 bytes");
static_assert(offsetof(EOS_AntiCheatClient_ProtectMessageOptions, DataLengthBytes) == 4,
    "ProtectMessageOptions.DataLengthBytes must be at +0x04");
static_assert(offsetof(EOS_AntiCheatClient_ProtectMessageOptions, Data) == 8,
    "ProtectMessageOptions.Data must be at +0x08");
static_assert(offsetof(EOS_AntiCheatClient_ProtectMessageOptions, OutBufferSizeBytes) == 16,
    "ProtectMessageOptions.OutBufferSizeBytes must be at +0x10");

struct EOS_AntiCheatClient_UnprotectMessageOptions {
    int32_t ApiVersion;
    uint32_t DataLengthBytes;
    const void* Data;
    uint32_t OutBufferSizeBytes;
};

static_assert(sizeof(EOS_AntiCheatClient_UnprotectMessageOptions) == 24,
    "EOS_AntiCheatClient_UnprotectMessageOptions must be 24 bytes");
static_assert(offsetof(EOS_AntiCheatClient_UnprotectMessageOptions, DataLengthBytes) == 4,
    "UnprotectMessageOptions.DataLengthBytes must be at +0x04");
static_assert(offsetof(EOS_AntiCheatClient_UnprotectMessageOptions, Data) == 8,
    "UnprotectMessageOptions.Data must be at +0x08");
static_assert(offsetof(EOS_AntiCheatClient_UnprotectMessageOptions, OutBufferSizeBytes) == 16,
    "UnprotectMessageOptions.OutBufferSizeBytes must be at +0x10");

struct EOS_AntiCheatClient_GetModuleBuildIdOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_GetPersistentSettingOptions {
    int32_t ApiVersion;
    int32_t Setting;
    uint32_t OutValueStringBufferLength;
};

static_assert(sizeof(EOS_AntiCheatClient_GetPersistentSettingOptions) == 12,
    "EOS_AntiCheatClient_GetPersistentSettingOptions must be 12 bytes");
static_assert(offsetof(EOS_AntiCheatClient_GetPersistentSettingOptions, Setting) == 4,
    "GetPersistentSettingOptions.Setting must be at +0x04");
static_assert(offsetof(EOS_AntiCheatClient_GetPersistentSettingOptions, OutValueStringBufferLength) == 8,
    "GetPersistentSettingOptions.OutValueStringBufferLength must be at +0x08");

struct EOS_AntiCheatClient_SetPersistentSettingOptions {
    int32_t ApiVersion;
    int32_t Setting;
    int32_t ValueType;
    union {
        int32_t AsInt32;
        const char* AsString;
    } Value;
};

static_assert(sizeof(EOS_AntiCheatClient_SetPersistentSettingOptions) == 24,
    "EOS_AntiCheatClient_SetPersistentSettingOptions must be 24 bytes");
static_assert(offsetof(EOS_AntiCheatClient_SetPersistentSettingOptions, Setting) == 4,
    "SetPersistentSettingOptions.Setting must be at +0x04");
static_assert(offsetof(EOS_AntiCheatClient_SetPersistentSettingOptions, ValueType) == 8,
    "SetPersistentSettingOptions.ValueType must be at +0x08");
static_assert(offsetof(EOS_AntiCheatClient_SetPersistentSettingOptions, Value) == 16,
    "SetPersistentSettingOptions.Value must be at +0x10");

static_assert(offsetof(EOS_AntiCheatClient_OnMessageToServerCallbackInfo, ClientData) == 0,
    "OnMessageToServerCallbackInfo.ClientData must be at +0x00");
static_assert(offsetof(EOS_AntiCheatClient_OnMessageToServerCallbackInfo, MessageData) == 8,
    "OnMessageToServerCallbackInfo.MessageData must be at +0x08");
static_assert(offsetof(EOS_AntiCheatClient_OnMessageToServerCallbackInfo, MessageDataSizeBytes) == 16,
    "OnMessageToServerCallbackInfo.MessageDataSizeBytes must be at +0x10");
static_assert(offsetof(EOS_AntiCheatClient_BeginSessionOptions, LocalUserId) == 8,
    "BeginSessionOptions.LocalUserId must be at +0x08");
static_assert(offsetof(EOS_AntiCheatClient_BeginSessionOptions, Mode) == 16,
    "BeginSessionOptions.Mode must be at +0x10");
static_assert(offsetof(EOS_AntiCheatClient_PollStatusOptions, OutMessageLength) == 4,
    "PollStatusOptions.OutMessageLength must be at +0x04");

struct EOS_AntiCheatClient_GetSystemConfigOptions {
    int32_t ApiVersion;
};

struct EOS_AntiCheatClient_GetSystemRequirementStatusOptions {
    int32_t ApiVersion;
    uint32_t ClientSystemConfig;
    uint32_t OutReasonLength;
};

struct EOS_AntiCheatClient_Reserved02Options {
    int32_t ApiVersion;
};

#pragma pack(pop)

// ============================================================================
// Emulator Runtime, Logging, Config & Heartbeat/Relay Interfaces
// ============================================================================
namespace robrun::proxy {
void preload_real_version() noexcept;
void unload_real_version(bool process_terminating) noexcept;
} // namespace robrun::proxy

namespace robrun::emu {

inline constexpr uint32_t kMaxEosMessageBytes = 64u * 1024u;

struct EmuConfig {
    uint32_t heartbeat_interval_ms{5000};
    bool send_synthetic_heartbeat{false};
    bool enable_challenge_responder{true};
    bool use_external_relay{false};
    std::string relay_host{"127.0.0.1"};
    uint16_t relay_port{27099};
    uint32_t relay_timeout_ms{150};
    uint32_t module_wait_timeout_ms{60000};
    bool enable_file_log{true};
    // CaptureMode=1: passthrough hooks. Real EOS AntiCheat client stays in charge;
    // every server/client message is only logged to eac_emu.log. Use with a legit
    // (protected) launch to record ground-truth frames for comparison.
    bool capture_mode{false};
};

std::wstring get_module_directory(HMODULE module) noexcept;
EmuConfig load_config(HMODULE self_module) noexcept;

void logger_init(const std::wstring& log_path, bool enabled) noexcept;
void logger_shutdown(bool process_terminating) noexcept;
void log_trace(const char* tag, const char* fmt, ...) noexcept;
void log_hex_dump(const char* tag, const char* label, const void* data, uint32_t size) noexcept;

using MessageToServerDispatchFn = void (*)(const void* data, uint32_t size) noexcept;

void relay_init(const EmuConfig& config, MessageToServerDispatchFn dispatch_fn) noexcept;
void relay_shutdown(bool process_terminating) noexcept;
void relay_begin_session(EOS_ProductUserId local_user_id, EOS_EAntiCheatClientMode mode) noexcept;
void relay_end_session(bool process_terminating = false) noexcept;
EOS_EResult relay_handle_server_message(const void* data, uint32_t size) noexcept;

bool initialize_runtime(HMODULE self_module) noexcept;
void shutdown_runtime(bool process_terminating) noexcept;

} // namespace robrun::emu
