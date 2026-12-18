// robrun_eac_emu/eos_ac_hooks.cpp
#include "eos_ac_hooks.hpp"
#include "detour.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace robrun::emu {

namespace {

struct MessageListener {
    EOS_NotificationId id{EOS_INVALID_NOTIFICATIONID};
    EOS_AntiCheatClient_OnMessageToServerCallback fn{nullptr};
    void* client_data{nullptr};
};

struct HookEntry {
    const char* symbol{nullptr};
    void* detour{nullptr};
    void** original_slot{nullptr};
    bool optional{false};
    robrun::detour::InlineHook inline_hook{};
    robrun::detour::EatHook eat_hook{};
};

std::mutex g_notify_mutex;
uint64_t g_next_notification_id{1};
std::vector<MessageListener> g_msg_listeners;
std::vector<EOS_NotificationId> g_integrity_listeners;

std::atomic<bool> g_session_active{false};
std::atomic<bool> g_capture_mode{false};

// CaptureMode: hooks call through to the real EOS AntiCheat client and only log.
// Registered game callbacks are wrapped so outgoing client->server frames are logged too.
struct CaptureListenerCtx {
    EOS_AntiCheatClient_OnMessageToServerCallback fn{nullptr};
    void* client_data{nullptr};
};
std::mutex g_capture_mutex;
std::vector<CaptureListenerCtx*> g_capture_listeners;

void EOS_CALL capture_message_to_server_thunk(
    const EOS_AntiCheatClient_OnMessageToServerCallbackInfo* Data) {
    if (Data == nullptr) {
        return;
    }
    auto* ctx = static_cast<CaptureListenerCtx*>(Data->ClientData);
    if (Data->MessageData != nullptr && Data->MessageDataSizeBytes > 0 &&
        Data->MessageDataSizeBytes <= kMaxEosMessageBytes) {
        log_hex_dump("TO_SERVER", "Capture OnMessageToServer", Data->MessageData, Data->MessageDataSizeBytes);
    }
    if (ctx != nullptr && ctx->fn != nullptr) {
        EOS_AntiCheatClient_OnMessageToServerCallbackInfo copy = *Data;
        copy.ClientData = ctx->client_data;
        ctx->fn(&copy);
    }
}
std::atomic<bool> g_shutting_down{false};
std::atomic<bool> g_hooks_installed{false};
std::atomic<bool> g_steam_hooks_installed{false};
std::mutex g_hook_mutex;
std::vector<HookEntry> g_hooks;
std::vector<HookEntry> g_steam_hooks;
std::jthread g_init_thread;
HANDLE g_init_done_event{nullptr};

struct LoadGuardSlot {
    HMODULE module{nullptr};
    const wchar_t* module_name{nullptr};
    const char* func_name{nullptr};
    bool patched{false};
};

using FnLoadLibraryW = HMODULE(WINAPI*)(LPCWSTR);
using FnLoadLibraryExW = HMODULE(WINAPI*)(LPCWSTR, HANDLE, DWORD);
std::atomic<FnLoadLibraryW> g_orig_load_library_w{nullptr};
std::atomic<FnLoadLibraryExW> g_orig_load_library_ex_w{nullptr};
std::mutex g_load_guard_mutex;
std::vector<LoadGuardSlot> g_load_guard_slots;

using FnSteamInternalSteamAPIInit = int(__cdecl*)(const char*, char*);
using FnSteamAPIInitFlat = int(__cdecl*)(char*);
using FnSteamAPIInitSafe = bool(__cdecl*)();
using FnSteamAPIInit = bool(__cdecl*)();

FnSteamInternalSteamAPIInit g_orig_steam_internal_init{nullptr};
FnSteamAPIInitFlat g_orig_steam_init_flat{nullptr};
FnSteamAPIInitSafe g_orig_steam_init_safe{nullptr};
FnSteamAPIInit g_orig_steam_init{nullptr};

// Original function pointers populated by hook installation.
using FnGetAntiCheatClientInterface = EOS_HAntiCheatClient(EOS_CALL*)(EOS_HPlatform);
using FnBeginSession = EOS_EResult(EOS_CALL*)(EOS_HAntiCheatClient, const EOS_AntiCheatClient_BeginSessionOptions*);
using FnEndSession = EOS_EResult(EOS_CALL*)(EOS_HAntiCheatClient, const EOS_AntiCheatClient_EndSessionOptions*);
using FnAddNotifyMsg = EOS_NotificationId(EOS_CALL*)(
    EOS_HAntiCheatClient,
    const EOS_AntiCheatClient_AddNotifyMessageToServerOptions*,
    void*,
    EOS_AntiCheatClient_OnMessageToServerCallback);
using FnRemoveNotifyMsg = void(EOS_CALL*)(EOS_HAntiCheatClient, EOS_NotificationId);
using FnAddNotifyIntegrity = EOS_NotificationId(EOS_CALL*)(
    EOS_HAntiCheatClient,
    const EOS_AntiCheatClient_AddNotifyClientIntegrityViolatedOptions*,
    void*,
    EOS_AntiCheatClient_OnClientIntegrityViolatedCallback);
using FnRemoveNotifyIntegrity = void(EOS_CALL*)(EOS_HAntiCheatClient, EOS_NotificationId);
using FnReceiveMsgFromServer = EOS_EResult(EOS_CALL*)(
    EOS_HAntiCheatClient, const EOS_AntiCheatClient_ReceiveMessageFromServerOptions*);
using FnPollStatus = EOS_EResult(EOS_CALL*)(
    EOS_HAntiCheatClient,
    const EOS_AntiCheatClient_PollStatusOptions*,
    EOS_EAntiCheatClientViolationType*,
    char*);
using FnRegisterPeer = EOS_EResult(EOS_CALL*)(EOS_HAntiCheatClient, const EOS_AntiCheatClient_RegisterPeerOptions*);
using FnUnregisterPeer = EOS_EResult(EOS_CALL*)(
    EOS_HAntiCheatClient, const EOS_AntiCheatClient_UnregisterPeerOptions*);
using FnReceiveMsgFromPeer = EOS_EResult(EOS_CALL*)(
    EOS_HAntiCheatClient, const EOS_AntiCheatClient_ReceiveMessageFromPeerOptions*);

FnGetAntiCheatClientInterface g_orig_get_ac_iface{nullptr};
FnBeginSession g_orig_begin_session{nullptr};
FnEndSession g_orig_end_session{nullptr};
FnAddNotifyMsg g_orig_add_notify_msg{nullptr};
FnRemoveNotifyMsg g_orig_remove_notify_msg{nullptr};
FnAddNotifyIntegrity g_orig_add_notify_integrity{nullptr};
FnRemoveNotifyIntegrity g_orig_remove_notify_integrity{nullptr};
FnReceiveMsgFromServer g_orig_recv_msg_server{nullptr};
FnPollStatus g_orig_poll_status{nullptr};
FnRegisterPeer g_orig_register_peer{nullptr};
FnUnregisterPeer g_orig_unregister_peer{nullptr};
FnReceiveMsgFromPeer g_orig_recv_msg_peer{nullptr};

void* g_orig_extra_add_msg_peer{nullptr};
void* g_orig_extra_rem_msg_peer{nullptr};
void* g_orig_extra_add_peer_act{nullptr};
void* g_orig_extra_rem_peer_act{nullptr};
void* g_orig_extra_add_peer_auth{nullptr};
void* g_orig_extra_rem_peer_auth{nullptr};
void* g_orig_extra_add_ext_cat{nullptr};
void* g_orig_extra_get_prot_len{nullptr};
void* g_orig_extra_protect_msg{nullptr};
void* g_orig_extra_unprotect_msg{nullptr};
void* g_orig_extra_get_build_id{nullptr};
void* g_orig_extra_get_setting{nullptr};
void* g_orig_extra_set_setting{nullptr};
void* g_orig_extra_get_sys_cfg{nullptr};
void* g_orig_extra_get_sys_req{nullptr};
void* g_orig_extra_reserved02{nullptr};

bool install_eos_hooks(HMODULE eos_module, HMODULE game_asm_module) noexcept;
bool install_steam_hooks(HMODULE steam_module, HMODULE game_asm_module) noexcept;

bool is_ignored_helper_process() noexcept {
    std::array<wchar_t, MAX_PATH + 1> exe_path{};
    const DWORD len = ::GetModuleFileNameW(nullptr, exe_path.data(), MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return false;
    }

    const wchar_t* base = exe_path.data();
    for (const wchar_t* p = exe_path.data(); *p != L'\0'; ++p) {
        if (*p == L'\\' || *p == L'/') {
            base = p + 1;
        }
    }

    return ::_wcsicmp(base, L"crashpad_handler.exe") == 0 ||
           ::_wcsicmp(base, L"UnityCrashHandler64.exe") == 0 ||
           ::_wcsicmp(base, L"UnityCrashHandler32.exe") == 0 ||
           ::_wcsicmp(base, L"start_protected_game.exe") == 0 ||
           ::_wcsicmp(base, L"EasyAntiCheat_EOS_Setup.exe") == 0;
}

EOS_NotificationId alloc_notification_id() noexcept {
    std::lock_guard<std::mutex> lock(g_notify_mutex);
    if (g_next_notification_id == 0) {
        g_next_notification_id = 1;
    }
    return g_next_notification_id++;
}

void dispatch_message_to_server(const void* data, uint32_t size) noexcept {
    if (g_shutting_down.load(std::memory_order_acquire)) {
        return;
    }
    if (data == nullptr || size == 0 || size > kMaxEosMessageBytes) {
        return;
    }

    std::vector<MessageListener> listeners_copy;
    {
        std::lock_guard<std::mutex> lock(g_notify_mutex);
        listeners_copy = g_msg_listeners;
    }

    if (listeners_copy.empty()) {
        return;
    }

    log_hex_dump("TO_SERVER", "OnMessageToServer", data, size);

    for (const auto& listener : listeners_copy) {
        if (g_shutting_down.load(std::memory_order_acquire)) {
            break;
        }
        if (listener.fn != nullptr) {
            EOS_AntiCheatClient_OnMessageToServerCallbackInfo info{};
            info.ClientData = listener.client_data;
            info.MessageData = data;
            info.MessageDataSizeBytes = size;
            listener.fn(&info);
        }
    }
}

EOS_HAntiCheatClient EOS_CALL Hook_EOS_Platform_GetAntiCheatClientInterface(EOS_HPlatform Handle) {
    if (g_capture_mode.load(std::memory_order_acquire) && g_orig_get_ac_iface != nullptr) {
        EOS_HAntiCheatClient real = g_orig_get_ac_iface(Handle);
        log_trace("EOS_API", "CAPTURE GetAntiCheatClientInterface -> %p (real)", static_cast<const void*>(real));
        return real;
    }
    auto* sentinel = reinterpret_cast<EOS_HAntiCheatClient>(kSentinelAntiCheatHandleValue);
    log_trace(
        "EOS_API",
        "EOS_Platform_GetAntiCheatClientInterface(Handle=%p) -> %p",
        static_cast<const void*>(Handle),
        static_cast<const void*>(sentinel));
    return sentinel;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_BeginSession(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_BeginSessionOptions* Options) {
    if (Options == nullptr) {
        log_trace(
            "EOS_API",
            "EOS_AntiCheatClient_BeginSession(Handle=%p, Options=null) -> InvalidParameters",
            static_cast<const void*>(Handle));
        return EOS_InvalidParameters;
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_BeginSession(Handle=%p, ApiVersion=%d, LocalUserId=%p, Mode=%d) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        static_cast<const void*>(Options->LocalUserId),
        Options->Mode);

    if (g_capture_mode.load(std::memory_order_acquire) && g_orig_begin_session != nullptr) {
        const EOS_EResult r = g_orig_begin_session(Handle, Options);
        log_trace("EOS_API", "CAPTURE BeginSession -> %d (real)", static_cast<int>(r));
        return r;
    }

    g_session_active.store(true, std::memory_order_release);
    relay_begin_session(Options->LocalUserId, Options->Mode);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_EndSession(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_EndSessionOptions* Options) {
    const int32_t api_ver = (Options != nullptr) ? Options->ApiVersion : 0;
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_EndSession(Handle=%p, ApiVersion=%d) -> EOS_Success",
        static_cast<const void*>(Handle),
        api_ver);

    g_session_active.store(false, std::memory_order_release);
    relay_end_session(false);
    return EOS_Success;
}

EOS_NotificationId EOS_CALL Hook_EOS_AntiCheatClient_AddNotifyMessageToServer(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_AddNotifyMessageToServerOptions* Options,
    void* ClientData,
    EOS_AntiCheatClient_OnMessageToServerCallback NotificationFn) {
    if (NotificationFn == nullptr) {
        log_trace(
            "EOS_API",
            "EOS_AntiCheatClient_AddNotifyMessageToServer(Handle=%p, NotificationFn=null) -> 0",
            static_cast<const void*>(Handle));
        return EOS_INVALID_NOTIFICATIONID;
    }

    if (g_capture_mode.load(std::memory_order_acquire) && g_orig_add_notify_msg != nullptr) {
        auto* ctx = new CaptureListenerCtx{NotificationFn, ClientData};
        {
            std::lock_guard<std::mutex> lock(g_capture_mutex);
            g_capture_listeners.push_back(ctx);
        }
        const EOS_NotificationId id = g_orig_add_notify_msg(
            Handle, Options, static_cast<void*>(ctx), &capture_message_to_server_thunk);
        log_trace("EOS_API", "CAPTURE AddNotifyMessageToServer -> id=%llu (real, wrapped)", static_cast<unsigned long long>(id));
        return id;
    }

    EOS_NotificationId assigned_id = EOS_INVALID_NOTIFICATIONID;
    {
        std::lock_guard<std::mutex> lock(g_notify_mutex);
        if (g_next_notification_id == 0) {
            g_next_notification_id = 1;
        }
        assigned_id = g_next_notification_id++;
        g_msg_listeners.push_back(MessageListener{assigned_id, NotificationFn, ClientData});
    }

    const int32_t api_ver = (Options != nullptr) ? Options->ApiVersion : 0;
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_AddNotifyMessageToServer(Handle=%p, ApiVersion=%d, ClientData=%p, Fn=%p) -> id=%llu",
        static_cast<const void*>(Handle),
        api_ver,
        ClientData,
        reinterpret_cast<const void*>(NotificationFn),
        static_cast<unsigned long long>(assigned_id));
    return assigned_id;
}

void EOS_CALL Hook_EOS_AntiCheatClient_RemoveNotifyMessageToServer(
    EOS_HAntiCheatClient Handle,
    EOS_NotificationId NotificationId) {
    if (g_capture_mode.load(std::memory_order_acquire) && g_orig_remove_notify_msg != nullptr) {
        g_orig_remove_notify_msg(Handle, NotificationId);
        return;
    }
    bool removed = false;
    {
        std::lock_guard<std::mutex> lock(g_notify_mutex);
        for (auto it = g_msg_listeners.begin(); it != g_msg_listeners.end(); ++it) {
            if (it->id == NotificationId) {
                g_msg_listeners.erase(it);
                removed = true;
                break;
            }
        }
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_RemoveNotifyMessageToServer(Handle=%p, id=%llu) removed=%d",
        static_cast<const void*>(Handle),
        static_cast<unsigned long long>(NotificationId),
        removed ? 1 : 0);
}

EOS_NotificationId EOS_CALL Hook_EOS_AntiCheatClient_AddNotifyClientIntegrityViolated(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_AddNotifyClientIntegrityViolatedOptions* Options,
    void* ClientData,
    EOS_AntiCheatClient_OnClientIntegrityViolatedCallback NotificationFn) {
    if (NotificationFn == nullptr) {
        log_trace(
            "EOS_API",
            "EOS_AntiCheatClient_AddNotifyClientIntegrityViolated(Handle=%p, NotificationFn=null) -> 0",
            static_cast<const void*>(Handle));
        return EOS_INVALID_NOTIFICATIONID;
    }

    EOS_NotificationId assigned_id = EOS_INVALID_NOTIFICATIONID;
    {
        std::lock_guard<std::mutex> lock(g_notify_mutex);
        if (g_next_notification_id == 0) {
            g_next_notification_id = 1;
        }
        assigned_id = g_next_notification_id++;
        g_integrity_listeners.push_back(assigned_id);
    }

    const int32_t api_ver = (Options != nullptr) ? Options->ApiVersion : 0;
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_AddNotifyClientIntegrityViolated(Handle=%p, ApiVersion=%d, ClientData=%p) -> id=%llu [silenced]",
        static_cast<const void*>(Handle),
        api_ver,
        ClientData,
        static_cast<unsigned long long>(assigned_id));
    return assigned_id;
}

void EOS_CALL Hook_EOS_AntiCheatClient_RemoveNotifyClientIntegrityViolated(
    EOS_HAntiCheatClient Handle,
    EOS_NotificationId NotificationId) {
    bool removed = false;
    {
        std::lock_guard<std::mutex> lock(g_notify_mutex);
        for (auto it = g_integrity_listeners.begin(); it != g_integrity_listeners.end(); ++it) {
            if (*it == NotificationId) {
                g_integrity_listeners.erase(it);
                removed = true;
                break;
            }
        }
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_RemoveNotifyClientIntegrityViolated(Handle=%p, id=%llu) removed=%d",
        static_cast<const void*>(Handle),
        static_cast<unsigned long long>(NotificationId),
        removed ? 1 : 0);
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_ReceiveMessageFromServer(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_ReceiveMessageFromServerOptions* Options) {
    if (Options == nullptr) {
        log_trace(
            "EOS_API",
            "EOS_AntiCheatClient_ReceiveMessageFromServer(Handle=%p, Options=null) -> InvalidParameters",
            static_cast<const void*>(Handle));
        return EOS_InvalidParameters;
    }

    if ((Options->DataLengthBytes > 0 && Options->Data == nullptr) ||
        Options->DataLengthBytes > kMaxEosMessageBytes) {
        log_trace(
            "EOS_API",
            "EOS_AntiCheatClient_ReceiveMessageFromServer(Handle=%p, bad buffer len=%u) -> InvalidParameters",
            static_cast<const void*>(Handle),
            Options->DataLengthBytes);
        return EOS_InvalidParameters;
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_ReceiveMessageFromServer(Handle=%p, ApiVersion=%d, Len=%u)",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        Options->DataLengthBytes);

    if (Options->Data != nullptr && Options->DataLengthBytes > 0) {
        log_hex_dump("FROM_SERVER", "ReceiveMessageFromServer", Options->Data, Options->DataLengthBytes);
    }

    if (g_capture_mode.load(std::memory_order_acquire) && g_orig_recv_msg_server != nullptr) {
        const EOS_EResult r = g_orig_recv_msg_server(Handle, Options);
        log_trace("EOS_API", "CAPTURE ReceiveMessageFromServer -> %d (real)", static_cast<int>(r));
        return r;
    }
    return relay_handle_server_message(Options->Data, Options->DataLengthBytes);
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_PollStatus(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_PollStatusOptions* Options,
    EOS_EAntiCheatClientViolationType* OutViolationType,
    char* OutMessage) {
    if (OutViolationType != nullptr) {
        *OutViolationType = EOS_ACCVT_Invalid;
    }

    if (OutMessage != nullptr && Options != nullptr && Options->OutMessageLength > 0) {
        OutMessage[0] = '\0';
    }

    const int32_t api_ver = (Options != nullptr) ? Options->ApiVersion : 0;
    const uint32_t msg_cap = (Options != nullptr) ? Options->OutMessageLength : 0;
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_PollStatus(Handle=%p, ApiVersion=%d, OutMsgLen=%u) -> Violation=0 (Invalid)",
        static_cast<const void*>(Handle),
        api_ver,
        msg_cap);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_RegisterPeer(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_RegisterPeerOptions* Options) {
    if (Options == nullptr) {
        return EOS_InvalidParameters;
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_RegisterPeer(Handle=%p, ApiVersion=%d, PeerHandle=%p, ClientType=%d, Platform=%d) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        Options->PeerHandle,
        Options->ClientType,
        Options->ClientPlatform);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_UnregisterPeer(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_UnregisterPeerOptions* Options) {
    if (Options == nullptr) {
        return EOS_InvalidParameters;
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_UnregisterPeer(Handle=%p, ApiVersion=%d, PeerHandle=%p) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        Options->PeerHandle);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_ReceiveMessageFromPeer(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_ReceiveMessageFromPeerOptions* Options) {
    if (Options == nullptr) {
        return EOS_InvalidParameters;
    }

    if ((Options->DataLengthBytes > 0 && Options->Data == nullptr) ||
        Options->DataLengthBytes > kMaxEosMessageBytes) {
        return EOS_InvalidParameters;
    }

    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_ReceiveMessageFromPeer(Handle=%p, ApiVersion=%d, PeerHandle=%p, Len=%u) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        Options->PeerHandle,
        Options->DataLengthBytes);

    if (Options->Data != nullptr && Options->DataLengthBytes > 0) {
        log_hex_dump("FROM_PEER", "ReceiveMessageFromPeer", Options->Data, Options->DataLengthBytes);
    }

    return EOS_Success;
}

// Additional optional EOS_AntiCheatClient_* safety stubs so sentinel handle 0x1337BEEF00000001
// is never dereferenced inside EOSSDK-Win64-Shipping.dll.
EOS_NotificationId EOS_CALL Hook_EOS_AntiCheatClient_AddNotifyMessageToPeer(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_AddNotifyMessageToPeerOptions*,
    void*,
    void* NotificationFn) {
    if (NotificationFn == nullptr) {
        return EOS_INVALID_NOTIFICATIONID;
    }
    const EOS_NotificationId id = alloc_notification_id();
    log_trace("EOS_API", "EOS_AntiCheatClient_AddNotifyMessageToPeer(Handle=%p) -> id=%llu",
        static_cast<const void*>(Handle), static_cast<unsigned long long>(id));
    return id;
}

void EOS_CALL Hook_EOS_AntiCheatClient_RemoveNotifyMessageToPeer(
    EOS_HAntiCheatClient Handle,
    EOS_NotificationId NotificationId) {
    log_trace("EOS_API", "EOS_AntiCheatClient_RemoveNotifyMessageToPeer(Handle=%p, id=%llu)",
        static_cast<const void*>(Handle), static_cast<unsigned long long>(NotificationId));
}

EOS_NotificationId EOS_CALL Hook_EOS_AntiCheatClient_AddNotifyPeerActionRequired(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_AddNotifyPeerActionRequiredOptions*,
    void*,
    void* NotificationFn) {
    if (NotificationFn == nullptr) {
        return EOS_INVALID_NOTIFICATIONID;
    }
    const EOS_NotificationId id = alloc_notification_id();
    log_trace("EOS_API", "EOS_AntiCheatClient_AddNotifyPeerActionRequired(Handle=%p) -> id=%llu",
        static_cast<const void*>(Handle), static_cast<unsigned long long>(id));
    return id;
}

void EOS_CALL Hook_EOS_AntiCheatClient_RemoveNotifyPeerActionRequired(
    EOS_HAntiCheatClient Handle,
    EOS_NotificationId NotificationId) {
    log_trace("EOS_API", "EOS_AntiCheatClient_RemoveNotifyPeerActionRequired(Handle=%p, id=%llu)",
        static_cast<const void*>(Handle), static_cast<unsigned long long>(NotificationId));
}

EOS_NotificationId EOS_CALL Hook_EOS_AntiCheatClient_AddNotifyPeerAuthStatusChanged(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_AddNotifyPeerAuthStatusChangedOptions*,
    void*,
    void* NotificationFn) {
    if (NotificationFn == nullptr) {
        return EOS_INVALID_NOTIFICATIONID;
    }
    const EOS_NotificationId id = alloc_notification_id();
    log_trace("EOS_API", "EOS_AntiCheatClient_AddNotifyPeerAuthStatusChanged(Handle=%p) -> id=%llu",
        static_cast<const void*>(Handle), static_cast<unsigned long long>(id));
    return id;
}

void EOS_CALL Hook_EOS_AntiCheatClient_RemoveNotifyPeerAuthStatusChanged(
    EOS_HAntiCheatClient Handle,
    EOS_NotificationId NotificationId) {
    log_trace("EOS_API", "EOS_AntiCheatClient_RemoveNotifyPeerAuthStatusChanged(Handle=%p, id=%llu)",
        static_cast<const void*>(Handle), static_cast<unsigned long long>(NotificationId));
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_AddExternalIntegrityCatalog(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_AddExternalIntegrityCatalogOptions* Options) {
    if (Options == nullptr) {
        return EOS_InvalidParameters;
    }
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_AddExternalIntegrityCatalog(Handle=%p, Path=%s) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->PathToBinFile != nullptr ? Options->PathToBinFile : "<null>");
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_GetProtectMessageOutputLength(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_GetProtectMessageOutputLengthOptions* Options,
    uint32_t* OutBufferSizeBytes) {
    if (Options == nullptr || OutBufferSizeBytes == nullptr) {
        return EOS_InvalidParameters;
    }
    *OutBufferSizeBytes = Options->DataLengthBytes;
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_GetProtectMessageOutputLength(Handle=%p, InLen=%u) -> %u",
        static_cast<const void*>(Handle),
        Options->DataLengthBytes,
        *OutBufferSizeBytes);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_ProtectMessage(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_ProtectMessageOptions* Options,
    void* OutBuffer,
    uint32_t* OutBytesWritten) {
    if (Options == nullptr || OutBuffer == nullptr || OutBytesWritten == nullptr) {
        return EOS_InvalidParameters;
    }
    if ((Options->DataLengthBytes > 0 && Options->Data == nullptr) ||
        Options->OutBufferSizeBytes < Options->DataLengthBytes) {
        return EOS_InvalidParameters;
    }
    if (Options->DataLengthBytes > 0) {
        std::memcpy(OutBuffer, Options->Data, Options->DataLengthBytes);
    }
    *OutBytesWritten = Options->DataLengthBytes;
    log_trace("EOS_API", "EOS_AntiCheatClient_ProtectMessage(Handle=%p, Len=%u) -> EOS_Success",
        static_cast<const void*>(Handle), Options->DataLengthBytes);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_UnprotectMessage(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_UnprotectMessageOptions* Options,
    void* OutBuffer,
    uint32_t* OutBytesWritten) {
    if (Options == nullptr || OutBuffer == nullptr || OutBytesWritten == nullptr) {
        return EOS_InvalidParameters;
    }
    if ((Options->DataLengthBytes > 0 && Options->Data == nullptr) ||
        Options->OutBufferSizeBytes < Options->DataLengthBytes) {
        return EOS_InvalidParameters;
    }
    if (Options->DataLengthBytes > 0) {
        std::memcpy(OutBuffer, Options->Data, Options->DataLengthBytes);
    }
    *OutBytesWritten = Options->DataLengthBytes;
    log_trace("EOS_API", "EOS_AntiCheatClient_UnprotectMessage(Handle=%p, Len=%u) -> EOS_Success",
        static_cast<const void*>(Handle), Options->DataLengthBytes);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_GetModuleBuildId(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_GetModuleBuildIdOptions* Options,
    void* OutModuleBuildId) {
    if (Options == nullptr || OutModuleBuildId == nullptr) {
        return EOS_InvalidParameters;
    }
    *static_cast<uint32_t*>(OutModuleBuildId) = 1u;
    log_trace("EOS_API", "EOS_AntiCheatClient_GetModuleBuildId(Handle=%p) -> EOS_Success (1)",
        static_cast<const void*>(Handle));
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_GetPersistentSetting(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_GetPersistentSettingOptions* Options,
    int32_t* OutValue,
    char* OutValueStringBuffer) {
    if (Options == nullptr || OutValue == nullptr) {
        return EOS_InvalidParameters;
    }
    *OutValue = 0;
    if (OutValueStringBuffer != nullptr && Options->OutValueStringBufferLength > 0) {
        OutValueStringBuffer[0] = '\0';
    }
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_GetPersistentSetting(Handle=%p, ApiVersion=%d, Setting=%d, OutBufLen=%u) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        Options->Setting,
        Options->OutValueStringBufferLength);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_SetPersistentSetting(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_SetPersistentSettingOptions* Options) {
    if (Options == nullptr) {
        return EOS_InvalidParameters;
    }
    log_trace(
        "EOS_API",
        "EOS_AntiCheatClient_SetPersistentSetting(Handle=%p, ApiVersion=%d, Setting=%d, ValueType=%d) -> EOS_Success",
        static_cast<const void*>(Handle),
        Options->ApiVersion,
        Options->Setting,
        Options->ValueType);
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_GetSystemConfig(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_GetSystemConfigOptions* Options,
    uint32_t* OutSystemConfig) {
    if (Options == nullptr || OutSystemConfig == nullptr) {
        return EOS_InvalidParameters;
    }
    *OutSystemConfig = 0;
    log_trace("EOS_API", "EOS_AntiCheatClient_GetSystemConfig(Handle=%p) -> EOS_Success",
        static_cast<const void*>(Handle));
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_GetSystemRequirementStatus(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_GetSystemRequirementStatusOptions* Options,
    int32_t* OutRequirementStatus,
    char* OutReason) {
    if (Options == nullptr || OutRequirementStatus == nullptr) {
        return EOS_InvalidParameters;
    }
    *OutRequirementStatus = 0;
    if (OutReason != nullptr && Options->OutReasonLength > 0) {
        OutReason[0] = '\0';
    }
    log_trace("EOS_API", "EOS_AntiCheatClient_GetSystemRequirementStatus(Handle=%p) -> Satisfied",
        static_cast<const void*>(Handle));
    return EOS_Success;
}

EOS_EResult EOS_CALL Hook_EOS_AntiCheatClient_Reserved02(
    EOS_HAntiCheatClient Handle,
    const EOS_AntiCheatClient_Reserved02Options* Options) {
    if (Options == nullptr) {
        return EOS_InvalidParameters;
    }
    log_trace("EOS_API", "EOS_AntiCheatClient_Reserved02(Handle=%p) -> EOS_Success",
        static_cast<const void*>(Handle));
    return EOS_Success;
}

struct TargetSpec {
    const char* symbol;
    void* detour;
    void** original_slot;
    bool optional;
};

constexpr const char* kDefaultSteamAppId = "4262460";

bool path_exists_w(const std::wstring& path, bool expect_dir) noexcept {
    if (path.empty()) {
        return false;
    }
    const DWORD attrs = ::GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        return false;
    }
    const bool is_dir = (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    return expect_dir ? is_dir : !is_dir;
}

std::wstring join_path_w(std::wstring base, const wchar_t* tail) noexcept {
    if (!base.empty() && base.back() != L'\\' && base.back() != L'/') {
        base.push_back(L'\\');
    }
    if (tail != nullptr) {
        base.append(tail);
    }
    return base;
}

std::string trim_ascii_digits_or_text(std::string s) noexcept {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n')) {
        s.erase(s.begin());
    }
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
    return s;
}

std::string narrow_lossy(const std::wstring& ws) noexcept {
    std::string out;
    out.reserve(ws.size());
    for (wchar_t ch : ws) {
        out.push_back(ch >= 0x20 && ch <= 0x7E ? static_cast<char>(ch) : '?');
    }
    return out;
}

bool read_hkcu_dword(const wchar_t* subkey, const wchar_t* value_name, DWORD& out_val) noexcept {
    HKEY key = nullptr;
    if (::RegOpenKeyExW(HKEY_CURRENT_USER, subkey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD data = 0;
    DWORD size = sizeof(data);
    const LONG rc = ::RegQueryValueExW(
        key, value_name, nullptr, &type, reinterpret_cast<LPBYTE>(&data), &size);
    ::RegCloseKey(key);
    if (rc == ERROR_SUCCESS && type == REG_DWORD && size == sizeof(DWORD)) {
        out_val = data;
        return true;
    }
    return false;
}

bool read_hkcu_string(const wchar_t* subkey, const wchar_t* value_name, std::wstring& out_val) noexcept {
    HKEY key = nullptr;
    if (::RegOpenKeyExW(HKEY_CURRENT_USER, subkey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD bytes = 0;
    LONG rc = ::RegQueryValueExW(key, value_name, nullptr, &type, nullptr, &bytes);
    if (rc != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || bytes < sizeof(wchar_t)) {
        ::RegCloseKey(key);
        return false;
    }
    std::wstring buf(bytes / sizeof(wchar_t), L'\0');
    rc = ::RegQueryValueExW(
        key, value_name, nullptr, &type, reinterpret_cast<LPBYTE>(buf.data()), &bytes);
    ::RegCloseKey(key);
    if (rc != ERROR_SUCCESS) {
        return false;
    }
    while (!buf.empty() && buf.back() == L'\0') {
        buf.pop_back();
    }
    out_val = std::move(buf);
    return true;
}

int query_token_elevation(HANDLE process_handle, DWORD& out_error) noexcept {
    out_error = ERROR_SUCCESS;
    HANDLE token = nullptr;
    if (!::OpenProcessToken(process_handle, TOKEN_QUERY, &token)) {
        out_error = ::GetLastError();
        return -1;
    }
    TOKEN_ELEVATION elev{};
    DWORD ret_len = 0;
    const BOOL ok = ::GetTokenInformation(token, TokenElevation, &elev, sizeof(elev), &ret_len);
    if (!ok) {
        out_error = ::GetLastError();
    }
    ::CloseHandle(token);
    return ok ? (elev.TokenIsElevated != 0 ? 1 : 0) : -1;
}

std::string ensure_steam_appid_environment(bool create_file_if_missing, bool force_override_env) noexcept {
    const std::wstring exe_dir = get_module_directory(nullptr);
    const std::wstring appid_path = join_path_w(exe_dir, L"steam_appid.txt");

    std::string app_id;
    bool file_valid = false;
    if (path_exists_w(appid_path, false)) {
        std::ifstream in(appid_path, std::ios::binary);
        if (in.is_open()) {
            std::string line;
            std::getline(in, line);
            app_id = trim_ascii_digits_or_text(std::move(line));
            if (!app_id.empty()) {
                file_valid = true;
            }
        }
    }

    if (!file_valid) {
        app_id = kDefaultSteamAppId;
        if (create_file_if_missing) {
            std::ofstream out(appid_path, std::ios::binary | std::ios::trunc);
            if (out.is_open()) {
                out << app_id << "\r\n";
            }
        }
    }

    auto apply_env = [&](const char* name) noexcept {
        if (!force_override_env) {
            char existing[64]{};
            if (::GetEnvironmentVariableA(name, existing, static_cast<DWORD>(sizeof(existing))) > 0 &&
                existing[0] != '\0') {
                return;
            }
        }
        ::SetEnvironmentVariableA(name, app_id.c_str());
    };

    apply_env("SteamAppId");
    apply_env("SteamGameId");
    apply_env("SteamOverlayGameId");
    return app_id;
}

bool user_has_local_appid_entry(
    const std::wstring& steam_path,
    DWORD active_user,
    const std::string& app_id) noexcept {
    if (steam_path.empty() || active_user == 0 || app_id.empty()) {
        return true; // Unknown layout; avoid false-positive diagnosis.
    }
    const std::wstring userdata_root = join_path_w(steam_path, L"userdata");
    if (!path_exists_w(userdata_root, true)) {
        return true;
    }

    wchar_t uid_buf[32]{};
    std::swprintf(uid_buf, sizeof(uid_buf) / sizeof(uid_buf[0]), L"%lu", static_cast<unsigned long>(active_user));
    const std::wstring user_dir = join_path_w(userdata_root, uid_buf);
    if (!path_exists_w(user_dir, true)) {
        return false;
    }

    std::wstring app_w(app_id.begin(), app_id.end());
    if (path_exists_w(join_path_w(user_dir, app_w.c_str()), true)) {
        return true;
    }

    const std::wstring cfg_dir = join_path_w(user_dir, L"config");
    std::wstring lib_json = join_path_w(cfg_dir, (app_w + L".json").c_str());
    const std::wstring lib_cache_json = join_path_w(join_path_w(cfg_dir, L"librarycache"), (app_w + L".json").c_str());
    if (path_exists_w(lib_json, false) || path_exists_w(lib_cache_json, false)) {
        return true;
    }

    const std::wstring localcfg = join_path_w(cfg_dir, L"localconfig.vdf");
    if (path_exists_w(localcfg, false)) {
        std::ifstream in(localcfg, std::ios::binary);
        if (in.is_open()) {
            const std::string needle = "\"" + app_id + "\"";
            std::string line;
            while (std::getline(in, line)) {
                if (line.find(needle) != std::string::npos) {
                    return true;
                }
            }
        }
    }
    return false;
}

void log_and_diagnose_steam_failure(
    const char* api_name,
    int code,
    const char* err_msg,
    const std::string& app_id,
    bool after_retry) noexcept {
    DWORD steam_pid = 0;
    DWORD active_user = 0;
    (void)read_hkcu_dword(L"Software\\Valve\\Steam\\ActiveProcess", L"pid", steam_pid);
    (void)read_hkcu_dword(L"Software\\Valve\\Steam\\ActiveProcess", L"ActiveUser", active_user);

    std::wstring steam_client_dll64;
    (void)read_hkcu_string(L"Software\\Valve\\Steam\\ActiveProcess", L"SteamClientDll64", steam_client_dll64);
    std::wstring steam_path;
    (void)read_hkcu_string(L"Software\\Valve\\Steam", L"SteamPath", steam_path);
    if (steam_path.empty() && !steam_client_dll64.empty()) {
        const size_t sep = steam_client_dll64.find_last_of(L"\\/");
        if (sep != std::wstring::npos) {
            steam_path = steam_client_dll64.substr(0, sep);
        }
    }

    DWORD self_err = 0;
    const int self_elev = query_token_elevation(::GetCurrentProcess(), self_err);

    int steam_elev = -1;
    DWORD steam_proc_err = 0;
    if (steam_pid != 0) {
        HANDLE steam_proc = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, steam_pid);
        if (steam_proc != nullptr) {
            steam_elev = query_token_elevation(steam_proc, steam_proc_err);
            ::CloseHandle(steam_proc);
        } else {
            steam_proc_err = ::GetLastError();
        }
    }

    const bool elev_mismatch =
        (self_elev >= 0 && steam_elev >= 0 && self_elev != steam_elev) ||
        (steam_pid != 0 && self_elev == 0 && steam_proc_err == ERROR_ACCESS_DENIED);

    const std::string err_str = (err_msg != nullptr && err_msg[0] != '\0') ? std::string(err_msg) : std::string("<empty>");
    log_trace(
        "STEAM",
        "%s%s failed: code=%d, err=\"%s\", AppId=%s, pid=%lu, ActiveUser=%lu (0x%lX), self_elev=%d, steam_elev=%d (err=%lu), SteamClientDll64=\"%s\" (exists=%d)",
        api_name,
        after_retry ? " [retry]" : "",
        code,
        err_str.c_str(),
        app_id.c_str(),
        static_cast<unsigned long>(steam_pid),
        static_cast<unsigned long>(active_user),
        static_cast<unsigned long>(active_user),
        self_elev,
        steam_elev,
        static_cast<unsigned long>(steam_proc_err),
        steam_client_dll64.empty() ? "<unset>" : narrow_lossy(steam_client_dll64).c_str(),
        path_exists_w(steam_client_dll64, false) ? 1 : 0);

    if (steam_pid == 0 || active_user == 0) {
        log_trace(
            "STEAM",
            "ROOT CAUSE: Steam client is not running or not logged into an account (pid=%lu, ActiveUser=%lu).",
            static_cast<unsigned long>(steam_pid),
            static_cast<unsigned long>(active_user));
    } else if (elev_mismatch) {
        log_trace(
            "STEAM",
            "ROOT CAUSE: UAC elevation mismatch between game (elev=%d) and steam.exe (pid=%lu, elev=%d, err=%lu).",
            self_elev,
            static_cast<unsigned long>(steam_pid),
            steam_elev,
            static_cast<unsigned long>(steam_proc_err));
    } else if (err_str.find("ConnectToGlobalUser") != std::string::npos ||
               err_str.find("denied appID") != std::string::npos) {
        if (!user_has_local_appid_entry(steam_path, active_user, app_id)) {
            log_trace(
                "STEAM",
                "ROOT CAUSE: Active Steam account [U:1:%lu] lacks a local license/userdata entry for AppID %s; Steam ConnectToGlobalUser denied this AppID. Switch to the owning Steam account or claim the Free-on-Demand license for AppID %s in Steam.",
                static_cast<unsigned long>(active_user),
                app_id.c_str(),
                app_id.c_str());
        } else {
            log_trace(
                "STEAM",
                "ROOT CAUSE: Steam ConnectToGlobalUser failed for ActiveUser=%lu on AppID %s.",
                static_cast<unsigned long>(active_user),
                app_id.c_str());
        }
    } else if (err_str.find("appID") != std::string::npos || err_str.find("AppID") != std::string::npos) {
        log_trace(
            "STEAM",
            "ROOT CAUSE: Steam could not resolve AppID (ensure steam_appid.txt and SteamAppId env equal %s).",
            app_id.c_str());
    }
}

template <typename FnInvoke>
int execute_steam_init(const char* api_name, FnInvoke&& invoke_real, char* caller_err_msg) noexcept {
    const std::string app_id = ensure_steam_appid_environment(false, false);
    log_trace("STEAM", "Calling %s (AppId=%s)", api_name, app_id.c_str());

    char diag_buf[1024]{};
    int code = invoke_real(diag_buf);
    if (code == 0) {
        log_trace("STEAM", "%s succeeded (AppId=%s)", api_name, app_id.c_str());
        if (caller_err_msg != nullptr) {
            caller_err_msg[0] = '\0';
        }
        return 0;
    }

    log_and_diagnose_steam_failure(api_name, code, diag_buf, app_id, false);

    bool should_retry = false;
    std::string retry_app_id = app_id;

    if (std::strstr(diag_buf, "appID") != nullptr || std::strstr(diag_buf, "AppID") != nullptr) {
        retry_app_id = ensure_steam_appid_environment(true, true);
        log_trace("STEAM", "Applied AppID remediation (steam_appid.txt/env=%s); retrying %s...", retry_app_id.c_str(), api_name);
        should_retry = true;
    } else if ((code == 2 || std::strstr(diag_buf, "Steam client") != nullptr || std::strstr(diag_buf, "install directory") != nullptr) &&
               ::GetModuleHandleW(L"steamclient64.dll") == nullptr) {
        std::wstring steam_client_dll64;
        if (read_hkcu_string(L"Software\\Valve\\Steam\\ActiveProcess", L"SteamClientDll64", steam_client_dll64) &&
            path_exists_w(steam_client_dll64, false)) {
            if (::LoadLibraryExW(steam_client_dll64.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH) != nullptr) {
                log_trace(
                    "STEAM",
                    "Preloaded SteamClientDll64 (%s); retrying %s...",
                    narrow_lossy(steam_client_dll64).c_str(),
                    api_name);
                should_retry = true;
            }
        }
    }

    if (should_retry) {
        std::memset(diag_buf, 0, sizeof(diag_buf));
        code = invoke_real(diag_buf);
        if (code == 0) {
            log_trace("STEAM", "%s retry succeeded (AppId=%s)", api_name, retry_app_id.c_str());
            if (caller_err_msg != nullptr) {
                caller_err_msg[0] = '\0';
            }
            return 0;
        }
        log_and_diagnose_steam_failure(api_name, code, diag_buf, retry_app_id, true);
    }

    if (caller_err_msg != nullptr) {
        const size_t n = std::strlen(diag_buf);
        const size_t copy_len = n < 1023 ? n : 1023;
        if (copy_len > 0) {
            std::memcpy(caller_err_msg, diag_buf, copy_len);
        }
        caller_err_msg[copy_len] = '\0';
    }
    return code;
}

int __cdecl Hook_SteamInternal_SteamAPI_Init(
    const char* pszInternalCheckInterfaceVersions,
    char* pOutErrMsg) {
    if (g_orig_steam_internal_init == nullptr) {
        return 1;
    }
    return execute_steam_init(
        "SteamInternal_SteamAPI_Init",
        [&](char* err_buf) noexcept -> int {
            return g_orig_steam_internal_init(pszInternalCheckInterfaceVersions, err_buf);
        },
        pOutErrMsg);
}

int __cdecl Hook_SteamAPI_InitFlat(char* pOutErrMsg) {
    if (g_orig_steam_init_flat == nullptr) {
        return 1;
    }
    return execute_steam_init(
        "SteamAPI_InitFlat",
        [&](char* err_buf) noexcept -> int {
            return g_orig_steam_init_flat(err_buf);
        },
        pOutErrMsg);
}

bool __cdecl Hook_SteamAPI_InitSafe() {
    if (g_orig_steam_init_safe == nullptr) {
        return false;
    }
    const int code = execute_steam_init(
        "SteamAPI_InitSafe",
        [&](char*) noexcept -> int {
            return g_orig_steam_init_safe() ? 0 : 1;
        },
        nullptr);
    return code == 0;
}

bool __cdecl Hook_SteamAPI_Init() {
    if (g_orig_steam_init == nullptr) {
        return false;
    }
    const int code = execute_steam_init(
        "SteamAPI_Init",
        [&](char*) noexcept -> int {
            return g_orig_steam_init() ? 0 : 1;
        },
        nullptr);
    return code == 0;
}

void remove_hook_list(std::vector<HookEntry>& hooks) noexcept {
    for (auto it = hooks.rbegin(); it != hooks.rend(); ++it) {
        (void)it->inline_hook.remove();
        (void)it->eat_hook.remove();
    }
    hooks.clear();
}

void install_hook_specs(
    HMODULE target_module,
    const char* module_name,
    const char* iat_dll_name,
    HMODULE game_asm_module,
    const TargetSpec* specs,
    size_t spec_count,
    std::vector<HookEntry>& out_hooks,
    size_t& out_installed,
    size_t& out_required_failures) noexcept {
    std::vector<FARPROC> resolved_procs(spec_count, nullptr);
    for (size_t i = 0; i < spec_count; ++i) {
        resolved_procs[i] = ::GetProcAddress(target_module, specs[i].symbol);
    }

    auto count_occurrences = [&](FARPROC p) -> size_t {
        size_t cnt = 0;
        for (FARPROC item : resolved_procs) {
            if (item == p) {
                ++cnt;
            }
        }
        return cnt;
    };

    out_hooks.reserve(spec_count);
    out_installed = 0;
    out_required_failures = 0;
    HMODULE main_exe = ::GetModuleHandleW(nullptr);

    for (size_t i = 0; i < spec_count; ++i) {
        const auto& spec = specs[i];
        FARPROC proc = resolved_procs[i];
        if (proc == nullptr) {
            if (!spec.optional) {
                log_trace("HOOK", "%s not exported by %s (required)", spec.symbol, module_name);
                ++out_required_failures;
            }
            continue;
        }

        HookEntry entry{};
        entry.symbol = spec.symbol;
        entry.detour = spec.detour;
        entry.original_slot = spec.original_slot;
        entry.optional = spec.optional;

        const bool icf_folded = (count_occurrences(proc) > 1);
        bool hooked = false;

        if (!icf_folded &&
            entry.inline_hook.install(reinterpret_cast<void*>(proc), spec.detour, spec.original_slot)) {
            log_trace(
                "HOOK",
                "Installed inline hook %s @ %p (trampoline=%p)",
                spec.symbol,
                reinterpret_cast<const void*>(proc),
                entry.inline_hook.trampoline());
            hooked = true;
        } else {
            const char* inline_reason = icf_folded
                                            ? "ICF folded across multiple exports"
                                            : entry.inline_hook.last_error();
            if (entry.eat_hook.install(target_module, spec.symbol, spec.detour, spec.original_slot)) {
                if (game_asm_module != nullptr) {
                    (void)robrun::detour::patch_iat(
                        game_asm_module, iat_dll_name, spec.symbol, spec.detour, nullptr);
                }
                if (main_exe != nullptr) {
                    (void)robrun::detour::patch_iat(
                        main_exe, iat_dll_name, spec.symbol, spec.detour, nullptr);
                }
                log_trace(
                    "HOOK",
                    "Installed EAT/IAT hook %s @ %p (relay=%p; inline bypassed: %s)",
                    spec.symbol,
                    reinterpret_cast<const void*>(proc),
                    entry.eat_hook.relay(),
                    inline_reason);
                hooked = true;
            } else {
                log_trace(
                    "HOOK",
                    "FAILED hook %s @ %p: inline=[%s], eat=[%s]",
                    spec.symbol,
                    reinterpret_cast<const void*>(proc),
                    inline_reason,
                    entry.eat_hook.last_error());
            }
        }

        if (hooked) {
            out_hooks.push_back(std::move(entry));
            ++out_installed;
        } else if (!spec.optional) {
            ++out_required_failures;
        }
    }
}

bool install_steam_hooks(HMODULE steam_module, HMODULE game_asm_module) noexcept {
    if (steam_module == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(g_hook_mutex);
    if (g_steam_hooks_installed.load(std::memory_order_acquire) || !g_steam_hooks.empty()) {
        return true;
    }

    const TargetSpec specs[] = {
        {"SteamInternal_SteamAPI_Init",
         reinterpret_cast<void*>(&Hook_SteamInternal_SteamAPI_Init),
         reinterpret_cast<void**>(&g_orig_steam_internal_init),
         true},
        {"SteamAPI_InitFlat",
         reinterpret_cast<void*>(&Hook_SteamAPI_InitFlat),
         reinterpret_cast<void**>(&g_orig_steam_init_flat),
         true},
        {"SteamAPI_InitSafe",
         reinterpret_cast<void*>(&Hook_SteamAPI_InitSafe),
         reinterpret_cast<void**>(&g_orig_steam_init_safe),
         true},
        {"SteamAPI_Init",
         reinterpret_cast<void*>(&Hook_SteamAPI_Init),
         reinterpret_cast<void**>(&g_orig_steam_init),
         true},
    };

    size_t installed_count = 0;
    size_t required_failures = 0;
    install_hook_specs(
        steam_module,
        "steam_api64.dll",
        "steam_api64.dll",
        game_asm_module,
        specs,
        sizeof(specs) / sizeof(specs[0]),
        g_steam_hooks,
        installed_count,
        required_failures);

    log_trace(
        "HOOK",
        "Steam diagnostic hook installation summary: installed=%zu",
        installed_count);

    g_steam_hooks_installed.store(true, std::memory_order_release);
    return installed_count > 0;
}

void on_sync_module_loaded(HMODULE loaded) noexcept {
    if (loaded == nullptr || g_shutting_down.load(std::memory_order_acquire)) {
        return;
    }
    thread_local bool in_hook = false;
    if (in_hook) {
        return;
    }
    in_hook = true;
    HMODULE asm_mod = ::GetModuleHandleW(L"GameAssembly.dll");
    if (!g_steam_hooks_installed.load(std::memory_order_acquire)) {
        HMODULE steam_mod = ::GetModuleHandleW(L"steam_api64.dll");
        if (steam_mod != nullptr) {
            (void)install_steam_hooks(steam_mod, asm_mod);
        }
    }
    if (!g_hooks_installed.load(std::memory_order_acquire)) {
        HMODULE eos_mod = ::GetModuleHandleW(L"EOSSDK-Win64-Shipping.dll");
        if (eos_mod != nullptr && asm_mod != nullptr) {
            (void)install_eos_hooks(eos_mod, asm_mod);
        }
    }
    in_hook = false;
}

HMODULE WINAPI Hook_Sync_LoadLibraryW(LPCWSTR lpLibFileName) {
    const FnLoadLibraryW orig = g_orig_load_library_w.load(std::memory_order_acquire);
    HMODULE loaded = orig != nullptr ? orig(lpLibFileName) : ::LoadLibraryW(lpLibFileName);
    on_sync_module_loaded(loaded);
    return loaded;
}

HMODULE WINAPI Hook_Sync_LoadLibraryExW(
    LPCWSTR lpLibFileName,
    HANDLE hFile,
    DWORD dwFlags) {
    const FnLoadLibraryExW orig = g_orig_load_library_ex_w.load(std::memory_order_acquire);
    HMODULE loaded = orig != nullptr
                         ? orig(lpLibFileName, hFile, dwFlags)
                         : ::LoadLibraryExW(lpLibFileName, hFile, dwFlags);
    on_sync_module_loaded(loaded);
    return loaded;
}

bool install_eos_hooks(HMODULE eos_module, HMODULE game_asm_module) noexcept {
    std::lock_guard<std::mutex> lock(g_hook_mutex);
    if (g_hooks_installed.load(std::memory_order_acquire) || !g_hooks.empty()) {
        return true;
    }

    const TargetSpec specs[] = {
        {"EOS_Platform_GetAntiCheatClientInterface",
         reinterpret_cast<void*>(&Hook_EOS_Platform_GetAntiCheatClientInterface),
         reinterpret_cast<void**>(&g_orig_get_ac_iface),
         false},
        {"EOS_AntiCheatClient_BeginSession",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_BeginSession),
         reinterpret_cast<void**>(&g_orig_begin_session),
         false},
        {"EOS_AntiCheatClient_EndSession",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_EndSession),
         reinterpret_cast<void**>(&g_orig_end_session),
         false},
        {"EOS_AntiCheatClient_AddNotifyMessageToServer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_AddNotifyMessageToServer),
         reinterpret_cast<void**>(&g_orig_add_notify_msg),
         false},
        {"EOS_AntiCheatClient_RemoveNotifyMessageToServer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_RemoveNotifyMessageToServer),
         reinterpret_cast<void**>(&g_orig_remove_notify_msg),
         false},
        {"EOS_AntiCheatClient_AddNotifyClientIntegrityViolated",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_AddNotifyClientIntegrityViolated),
         reinterpret_cast<void**>(&g_orig_add_notify_integrity),
         false},
        {"EOS_AntiCheatClient_RemoveNotifyClientIntegrityViolated",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_RemoveNotifyClientIntegrityViolated),
         reinterpret_cast<void**>(&g_orig_remove_notify_integrity),
         false},
        {"EOS_AntiCheatClient_ReceiveMessageFromServer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_ReceiveMessageFromServer),
         reinterpret_cast<void**>(&g_orig_recv_msg_server),
         false},
        {"EOS_AntiCheatClient_PollStatus",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_PollStatus),
         reinterpret_cast<void**>(&g_orig_poll_status),
         false},
        {"EOS_AntiCheatClient_RegisterPeer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_RegisterPeer),
         reinterpret_cast<void**>(&g_orig_register_peer),
         true},
        {"EOS_AntiCheatClient_UnregisterPeer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_UnregisterPeer),
         reinterpret_cast<void**>(&g_orig_unregister_peer),
         true},
        {"EOS_AntiCheatClient_ReceiveMessageFromPeer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_ReceiveMessageFromPeer),
         reinterpret_cast<void**>(&g_orig_recv_msg_peer),
         true},
        {"EOS_AntiCheatClient_AddNotifyMessageToPeer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_AddNotifyMessageToPeer),
         &g_orig_extra_add_msg_peer,
         true},
        {"EOS_AntiCheatClient_RemoveNotifyMessageToPeer",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_RemoveNotifyMessageToPeer),
         &g_orig_extra_rem_msg_peer,
         true},
        {"EOS_AntiCheatClient_AddNotifyPeerActionRequired",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_AddNotifyPeerActionRequired),
         &g_orig_extra_add_peer_act,
         true},
        {"EOS_AntiCheatClient_RemoveNotifyPeerActionRequired",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_RemoveNotifyPeerActionRequired),
         &g_orig_extra_rem_peer_act,
         true},
        {"EOS_AntiCheatClient_AddNotifyPeerAuthStatusChanged",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_AddNotifyPeerAuthStatusChanged),
         &g_orig_extra_add_peer_auth,
         true},
        {"EOS_AntiCheatClient_RemoveNotifyPeerAuthStatusChanged",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_RemoveNotifyPeerAuthStatusChanged),
         &g_orig_extra_rem_peer_auth,
         true},
        {"EOS_AntiCheatClient_AddExternalIntegrityCatalog",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_AddExternalIntegrityCatalog),
         &g_orig_extra_add_ext_cat,
         true},
        {"EOS_AntiCheatClient_GetProtectMessageOutputLength",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_GetProtectMessageOutputLength),
         &g_orig_extra_get_prot_len,
         true},
        {"EOS_AntiCheatClient_ProtectMessage",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_ProtectMessage),
         &g_orig_extra_protect_msg,
         true},
        {"EOS_AntiCheatClient_UnprotectMessage",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_UnprotectMessage),
         &g_orig_extra_unprotect_msg,
         true},
        {"EOS_AntiCheatClient_GetModuleBuildId",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_GetModuleBuildId),
         &g_orig_extra_get_build_id,
         true},
        {"EOS_AntiCheatClient_GetPersistentSetting",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_GetPersistentSetting),
         &g_orig_extra_get_setting,
         true},
        {"EOS_AntiCheatClient_SetPersistentSetting",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_SetPersistentSetting),
         &g_orig_extra_set_setting,
         true},
        {"EOS_AntiCheatClient_GetSystemConfig",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_GetSystemConfig),
         &g_orig_extra_get_sys_cfg,
         true},
        {"EOS_AntiCheatClient_GetSystemRequirementStatus",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_GetSystemRequirementStatus),
         &g_orig_extra_get_sys_req,
         true},
        {"EOS_AntiCheatClient_Reserved02",
         reinterpret_cast<void*>(&Hook_EOS_AntiCheatClient_Reserved02),
         &g_orig_extra_reserved02,
         true},
    };

    constexpr size_t kSpecCount = sizeof(specs) / sizeof(specs[0]);
    size_t installed_count = 0;
    size_t required_failures = 0;

    // CaptureMode: hook only the passthrough/logging points. Everything else stays
    // on the real EOS implementation so a legit session is observed, not altered.
    std::vector<TargetSpec> capture_specs;
    const TargetSpec* active_specs = specs;
    size_t active_count = kSpecCount;
    if (g_capture_mode.load(std::memory_order_acquire)) {
        static const char* const kCaptureWhitelist[] = {
            "EOS_Platform_GetAntiCheatClientInterface",
            "EOS_AntiCheatClient_BeginSession",
            "EOS_AntiCheatClient_AddNotifyMessageToServer",
            "EOS_AntiCheatClient_RemoveNotifyMessageToServer",
            "EOS_AntiCheatClient_ReceiveMessageFromServer",
        };
        for (const auto& spec : specs) {
            for (const char* name : kCaptureWhitelist) {
                if (std::strcmp(spec.symbol, name) == 0) {
                    capture_specs.push_back(spec);
                    break;
                }
            }
        }
        active_specs = capture_specs.data();
        active_count = capture_specs.size();
        log_trace("HOOK", "CaptureMode: installing %zu passthrough hooks only", active_count);
    }

    install_hook_specs(
        eos_module,
        "EOSSDK-Win64-Shipping.dll",
        "EOSSDK-Win64-Shipping.dll",
        game_asm_module,
        active_specs,
        active_count,
        g_hooks,
        installed_count,
        required_failures);

    log_trace(
        "HOOK",
        "Hook installation summary: installed=%zu, required_failures=%zu",
        installed_count,
        required_failures);

    g_hooks_installed.store(true, std::memory_order_release);
    return required_failures == 0;
}

void arm_load_guard_slot(
    HMODULE mod,
    const wchar_t* mod_name,
    const char* func_name,
    void* detour_fn,
    void* real_fn) noexcept {
    if (mod == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_load_guard_mutex);
    for (const auto& existing : g_load_guard_slots) {
        if (existing.module == mod && std::strcmp(existing.func_name, func_name) == 0) {
            return;
        }
    }
    void* prev = nullptr;
    const bool ok = robrun::detour::patch_iat(mod, "KERNEL32.dll", func_name, detour_fn, &prev);
    g_load_guard_slots.push_back(LoadGuardSlot{mod, mod_name, func_name, ok});
    if (ok) {
        void* baseline = prev != nullptr ? prev : real_fn;
        if (std::strcmp(func_name, "LoadLibraryW") == 0) {
            g_orig_load_library_w.store(reinterpret_cast<FnLoadLibraryW>(baseline), std::memory_order_release);
        } else {
            g_orig_load_library_ex_w.store(reinterpret_cast<FnLoadLibraryExW>(baseline), std::memory_order_release);
        }
        const std::string label = mod_name != nullptr ? narrow_lossy(mod_name) : std::string("main_exe");
        log_trace("HOOK", "Armed synchronous %s IAT guard on %s", func_name, label.c_str());
    }
}

void install_module_load_guards() noexcept {
    HMODULE k32 = ::GetModuleHandleW(L"KERNEL32.dll");
    if (k32 == nullptr) {
        return;
    }
    void* real_llw = reinterpret_cast<void*>(::GetProcAddress(k32, "LoadLibraryW"));
    void* real_llexw = reinterpret_cast<void*>(::GetProcAddress(k32, "LoadLibraryExW"));
    if (real_llw != nullptr) {
        FnLoadLibraryW expected = nullptr;
        (void)g_orig_load_library_w.compare_exchange_strong(
            expected, reinterpret_cast<FnLoadLibraryW>(real_llw), std::memory_order_acq_rel);
    }
    if (real_llexw != nullptr) {
        FnLoadLibraryExW expected = nullptr;
        (void)g_orig_load_library_ex_w.compare_exchange_strong(
            expected, reinterpret_cast<FnLoadLibraryExW>(real_llexw), std::memory_order_acq_rel);
    }

    const wchar_t* const target_modules[] = {
        L"GameAssembly.dll",
        L"baselib.dll",
        L"UnityPlayer.dll",
    };

    for (const wchar_t* mod_name : target_modules) {
        HMODULE mod = ::GetModuleHandleW(mod_name);
        if (mod == nullptr) {
            continue;
        }
        if (real_llexw != nullptr) {
            arm_load_guard_slot(
                mod, mod_name, "LoadLibraryExW", reinterpret_cast<void*>(&Hook_Sync_LoadLibraryExW), real_llexw);
        }
        if (real_llw != nullptr) {
            arm_load_guard_slot(
                mod, mod_name, "LoadLibraryW", reinterpret_cast<void*>(&Hook_Sync_LoadLibraryW), real_llw);
        }
    }

    HMODULE main_exe = ::GetModuleHandleW(nullptr);
    if (main_exe != nullptr) {
        if (real_llexw != nullptr) {
            arm_load_guard_slot(
                main_exe, nullptr, "LoadLibraryExW", reinterpret_cast<void*>(&Hook_Sync_LoadLibraryExW), real_llexw);
        }
        if (real_llw != nullptr) {
            arm_load_guard_slot(
                main_exe, nullptr, "LoadLibraryW", reinterpret_cast<void*>(&Hook_Sync_LoadLibraryW), real_llw);
        }
    }
}

void init_worker(std::stop_token st, HMODULE self_module) noexcept {
    struct DoneGuard {
        HANDLE ev;
        ~DoneGuard() {
            if (ev != nullptr) {
                ::SetEvent(ev);
            }
        }
    } done_guard{g_init_done_event};

    robrun::proxy::preload_real_version();

    const std::wstring base_dir = get_module_directory(self_module);
    const EmuConfig cfg = load_config(self_module);

    std::wstring log_path = base_dir;
    if (!log_path.empty() && log_path.back() != L'\\' && log_path.back() != L'/') {
        log_path.push_back(L'\\');
    }
    log_path.append(L"eac_emu.log");

    g_capture_mode.store(cfg.capture_mode, std::memory_order_release);

    logger_init(log_path, cfg.enable_file_log);
    log_trace(
        "INIT",
        "robrun_eac_emu initialized (HeartbeatIntervalMs=%u, SendSyntheticHeartbeat=%d, UseExternalRelay=%d, Relay=%s:%u, TimeoutMs=%u, WaitTimeoutMs=%u, CaptureMode=%d)",
        cfg.heartbeat_interval_ms,
        cfg.send_synthetic_heartbeat ? 1 : 0,
        cfg.use_external_relay ? 1 : 0,
        cfg.relay_host.c_str(),
        static_cast<unsigned>(cfg.relay_port),
        cfg.relay_timeout_ms,
        cfg.module_wait_timeout_ms,
        cfg.capture_mode ? 1 : 0);

    relay_init(cfg, &dispatch_message_to_server);

    const auto start_tp = std::chrono::steady_clock::now();
    const auto timeout = std::chrono::milliseconds(cfg.module_wait_timeout_ms);

    HMODULE eos_mod = nullptr;
    HMODULE asm_mod = nullptr;
    bool logged_wait = false;

    while (!st.stop_requested() && !g_shutting_down.load(std::memory_order_acquire)) {
        if (g_hooks_installed.load(std::memory_order_acquire)) {
            return;
        }

        install_module_load_guards();
        asm_mod = ::GetModuleHandleW(L"GameAssembly.dll");

        if (!g_steam_hooks_installed.load(std::memory_order_acquire)) {
            HMODULE steam_mod = ::GetModuleHandleW(L"steam_api64.dll");
            if (steam_mod != nullptr) {
                (void)install_steam_hooks(steam_mod, asm_mod);
            }
        }

        eos_mod = ::GetModuleHandleW(L"EOSSDK-Win64-Shipping.dll");
        if (eos_mod != nullptr && asm_mod != nullptr) {
            break;
        }

        if (!logged_wait) {
            log_trace(
                "INIT",
                "Polling for EOSSDK-Win64-Shipping.dll (%p) and GameAssembly.dll (%p)...",
                static_cast<const void*>(eos_mod),
                static_cast<const void*>(asm_mod));
            logged_wait = true;
        }

        if (cfg.module_wait_timeout_ms > 0 &&
            (std::chrono::steady_clock::now() - start_tp) >= timeout) {
            log_trace(
                "INIT",
                "Timed out after %u ms waiting for target modules (EOSSDK=%p, GameAssembly=%p). Aborting hook install cleanly.",
                cfg.module_wait_timeout_ms,
                static_cast<const void*>(eos_mod),
                static_cast<const void*>(asm_mod));
            return;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    if (st.stop_requested() || g_shutting_down.load(std::memory_order_acquire)) {
        log_trace("INIT", "Shutdown requested while waiting for target modules; aborting cleanly.");
        return;
    }

    log_trace(
        "INIT",
        "Detected target modules: EOSSDK-Win64-Shipping.dll=%p, GameAssembly.dll=%p",
        static_cast<const void*>(eos_mod),
        static_cast<const void*>(asm_mod));

    (void)install_eos_hooks(eos_mod, asm_mod);
}

} // namespace

bool initialize_runtime(HMODULE self_module) noexcept {
    if (is_ignored_helper_process()) {
        return true;
    }
    g_shutting_down.store(false, std::memory_order_release);
    g_hooks_installed.store(false, std::memory_order_release);
    g_steam_hooks_installed.store(false, std::memory_order_release);
    if (g_init_done_event == nullptr) {
        g_init_done_event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
    } else {
        ::ResetEvent(g_init_done_event);
    }
    try {
        g_init_thread = std::jthread([self_module](std::stop_token st) {
            init_worker(std::move(st), self_module);
        });
        return true;
    } catch (...) {
        if (g_init_done_event != nullptr) {
            ::SetEvent(g_init_done_event);
        }
        return false;
    }
}

void shutdown_runtime(bool process_terminating) noexcept {
    if (g_shutting_down.exchange(true, std::memory_order_acq_rel)) {
        return;
    }

    g_session_active.store(false, std::memory_order_release);

    if (g_init_thread.joinable()) {
        g_init_thread.request_stop();
        if (!process_terminating && g_init_done_event != nullptr) {
            ::WaitForSingleObject(g_init_done_event, 500);
        }
        g_init_thread.detach();
    }
    if (g_init_done_event != nullptr) {
        ::CloseHandle(g_init_done_event);
        g_init_done_event = nullptr;
    }

    if (!process_terminating) {
        {
            std::lock_guard<std::mutex> guard_lock(g_load_guard_mutex);
            HMODULE main_exe = ::GetModuleHandleW(nullptr);
            for (const auto& slot : g_load_guard_slots) {
                if (!slot.patched) {
                    continue;
                }
                const bool still_valid =
                    (slot.module_name == nullptr && slot.module == main_exe) ||
                    (slot.module_name != nullptr && ::GetModuleHandleW(slot.module_name) == slot.module);
                if (!still_valid) {
                    continue;
                }
                void* orig_ptr = std::strcmp(slot.func_name, "LoadLibraryW") == 0
                                     ? reinterpret_cast<void*>(g_orig_load_library_w.load(std::memory_order_acquire))
                                     : reinterpret_cast<void*>(g_orig_load_library_ex_w.load(std::memory_order_acquire));
                if (orig_ptr != nullptr) {
                    (void)robrun::detour::patch_iat(
                        slot.module, "KERNEL32.dll", slot.func_name, orig_ptr, nullptr);
                }
            }
            g_load_guard_slots.clear();
        }

        std::lock_guard<std::mutex> lock(g_hook_mutex);
        remove_hook_list(g_hooks);
        remove_hook_list(g_steam_hooks);
        g_hooks_installed.store(false, std::memory_order_release);
        g_steam_hooks_installed.store(false, std::memory_order_release);
        g_orig_steam_internal_init = nullptr;
        g_orig_steam_init_flat = nullptr;
        g_orig_steam_init_safe = nullptr;
        g_orig_steam_init = nullptr;
    }

    relay_shutdown(process_terminating);

    if (!process_terminating) {
        std::lock_guard<std::mutex> lock(g_notify_mutex);
        g_msg_listeners.clear();
        g_integrity_listeners.clear();
    }

    logger_shutdown(process_terminating);
}

} // namespace robrun::emu
