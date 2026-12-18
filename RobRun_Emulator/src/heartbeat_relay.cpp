// robrun_eac_emu/heartbeat_relay.cpp
#include <winsock2.h>
#include <ws2tcpip.h>

#include "eos_ac_hooks.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace robrun::emu {

namespace {

// ============================================================================
// String & INI Parsing Helpers
// ============================================================================
std::string trim_ascii(std::string s) {
    auto is_ws = [](unsigned char c) { return std::isspace(c) != 0; };
    while (!s.empty() && is_ws(static_cast<unsigned char>(s.front()))) {
        s.erase(s.begin());
    }
    while (!s.empty() && is_ws(static_cast<unsigned char>(s.back()))) {
        s.pop_back();
    }
    return s;
}

std::string to_lower_ascii(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

bool parse_u32(const std::string& val, uint32_t& out) noexcept {
    if (val.empty()) {
        return false;
    }
    char* end = nullptr;
    const unsigned long parsed = std::strtoul(val.c_str(), &end, 10);
    if (end == val.c_str() || *end != '\0') {
        return false;
    }
    out = static_cast<uint32_t>(parsed);
    return true;
}

// ============================================================================
// Buffered Mutex-Guarded File Logger
// ============================================================================
struct LoggerState {
    std::mutex mutex;
    std::string buffer;
    std::ofstream file;
    std::atomic<bool> enabled{false};
    std::atomic<bool> shutting_down{false};
    static constexpr size_t kFlushThresholdBytes = 4096;
    static constexpr size_t kMaxBufferBytes = 256u * 1024u;
};

LoggerState g_logger{};

std::string format_timestamp_prefix(const char* tag) {
    SYSTEMTIME st{};
    ::GetLocalTime(&st);
    const DWORD tid = ::GetCurrentThreadId();
    char buf[96]{};
    std::snprintf(
        buf,
        sizeof(buf),
        "[%04u-%02u-%02u %02u:%02u:%02u.%03u][tid:%lu][%s] ",
        static_cast<unsigned>(st.wYear),
        static_cast<unsigned>(st.wMonth),
        static_cast<unsigned>(st.wDay),
        static_cast<unsigned>(st.wHour),
        static_cast<unsigned>(st.wMinute),
        static_cast<unsigned>(st.wSecond),
        static_cast<unsigned>(st.wMilliseconds),
        static_cast<unsigned long>(tid),
        tag != nullptr ? tag : "LOG");
    return std::string(buf);
}

void flush_logger_locked() noexcept {
    if (g_logger.file.is_open() && !g_logger.buffer.empty()) {
        g_logger.file.write(
            g_logger.buffer.data(), static_cast<std::streamsize>(g_logger.buffer.size()));
        g_logger.file.flush();
        g_logger.buffer.clear();
    }
}

void append_log_entry(const std::string& entry, bool flush_now) noexcept {
    std::lock_guard<std::mutex> lock(g_logger.mutex);
    if (!g_logger.file.is_open()) {
        return;
    }
    if (g_logger.buffer.size() + entry.size() + 1 > LoggerState::kMaxBufferBytes) {
        flush_logger_locked();
    }
    g_logger.buffer.append(entry);
    g_logger.buffer.push_back('\n');
    if (flush_now || g_logger.buffer.size() >= LoggerState::kFlushThresholdBytes) {
        flush_logger_locked();
    }
}

// ============================================================================
// Optional IL2CPP Thread Attachment Guard (for worker-dispatched callbacks)
// ============================================================================
class ScopedIl2CppThreadAttach {
public:
    ScopedIl2CppThreadAttach() noexcept {
        HMODULE game_asm = ::GetModuleHandleW(L"GameAssembly.dll");
        if (game_asm == nullptr) {
            return;
        }
        using FnDomainGet = void* (*)();
        using FnThreadAttach = void* (*)(void*);
        using FnThreadDetach = void (*)(void*);

        auto domain_get = reinterpret_cast<FnDomainGet>(::GetProcAddress(game_asm, "il2cpp_domain_get"));
        auto thread_attach = reinterpret_cast<FnThreadAttach>(::GetProcAddress(game_asm, "il2cpp_thread_attach"));
        auto thread_detach = reinterpret_cast<FnThreadDetach>(::GetProcAddress(game_asm, "il2cpp_thread_detach"));

        if (domain_get != nullptr && thread_attach != nullptr && thread_detach != nullptr) {
            void* domain = domain_get();
            if (domain != nullptr) {
                attached_thread_ = thread_attach(domain);
                detach_fn_ = reinterpret_cast<void*>(thread_detach);
            }
        }
    }

    void detach_now(bool process_terminating) noexcept {
        if (attached_thread_ != nullptr && detach_fn_ != nullptr && !process_terminating) {
            using FnThreadDetach = void (*)(void*);
            reinterpret_cast<FnThreadDetach>(detach_fn_)(attached_thread_);
        }
        attached_thread_ = nullptr;
        detach_fn_ = nullptr;
    }

    ~ScopedIl2CppThreadAttach() {
        detach_now(false);
    }

    ScopedIl2CppThreadAttach(const ScopedIl2CppThreadAttach&) = delete;
    ScopedIl2CppThreadAttach& operator=(const ScopedIl2CppThreadAttach&) = delete;

private:
    void* attached_thread_{nullptr};
    void* detach_fn_{nullptr};
};

// ============================================================================
// EOS Anti-Cheat Wire Protocol Codec & Handshake State Machine
// ============================================================================
namespace eos_proto {

constexpr uint16_t kTransportVersion = 2;
constexpr size_t kTransportHeaderBytes = 24;
constexpr size_t kEnvelopeHeaderBytes = 12;
constexpr uint32_t kInnerVersion = 1;
constexpr size_t kNullClientBodyBytes = 80;
constexpr size_t kNullClientRecordBytes = kEnvelopeHeaderBytes + kNullClientBodyBytes; // 92 bytes
constexpr size_t kMaxReassemblyBytes = 256u * 1024u;
constexpr uint32_t kMaxNullClientRetransmits = 6;
constexpr uint64_t kRetransmitIntervalMs = 2000;

constexpr uint16_t kFlagBitFirst   = 0x0001;
constexpr uint16_t kFlagBitLast    = 0x0002;
constexpr uint16_t kFlagBitAck     = 0x0004;
constexpr uint16_t kFlagBitSyn     = 0x0008;
constexpr uint16_t kFlagBitSynAck  = 0x0010;
constexpr uint16_t kFlagBitSrvAck  = 0x0020;
constexpr uint16_t kFlagBitReady   = 0x0040;
constexpr uint16_t kControlMask    = kFlagBitSyn | kFlagBitSynAck | kFlagBitSrvAck | kFlagBitReady;

constexpr uint16_t kFlagsClientSynAck = 0x0013; // 0x10 | 0x02 | 0x01
constexpr uint16_t kFlagsClientReady  = 0x0047; // 0x40 | 0x04 | 0x02 | 0x01
constexpr uint16_t kFlagsDataAck      = 0x0007; // 0x04 | 0x02 | 0x01
constexpr uint16_t kFlagsSingleData   = 0x0003; // 0x02 | 0x01 (no 0x04 ACK bit)

uint16_t read_u16_le(const uint8_t* p) noexcept {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

uint32_t read_u32_le(const uint8_t* p) noexcept {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t read_u64_le(const uint8_t* p) noexcept {
    return static_cast<uint64_t>(read_u32_le(p)) |
           (static_cast<uint64_t>(read_u32_le(p + 4)) << 32);
}

void write_u16_le(uint8_t* p, uint16_t v) noexcept {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
}

void write_u32_le(uint8_t* p, uint32_t v) noexcept {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

void write_u64_le(uint8_t* p, uint64_t v) noexcept {
    write_u32_le(p, static_cast<uint32_t>(v & 0xFFFFFFFFu));
    write_u32_le(p + 4, static_cast<uint32_t>(v >> 32));
}

// Reflected CRC-32C (Castagnoli, poly 0x82F63B78, init 0, xorout 0)
uint32_t crc32c_update(uint32_t crc, const uint8_t* data, size_t len) noexcept {
    static constexpr auto kTable = []() constexpr {
        std::array<uint32_t, 256> tbl{};
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int bit = 0; bit < 8; ++bit) {
                c = (c & 1u) ? ((c >> 1) ^ 0x82F63B78u) : (c >> 1);
            }
            tbl[i] = c;
        }
        return tbl;
    }();

    for (size_t i = 0; i < len; ++i) {
        crc = kTable[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc;
}

uint32_t crc32c_raw(const uint8_t* data, size_t len) noexcept {
    return crc32c_update(0u, data, len);
}

bool verify_crc32c_with_zeroed_field(
    const uint8_t* data,
    size_t len,
    size_t crc_offset,
    uint32_t expected_crc) noexcept {
    if (data == nullptr || crc_offset + 4 > len) {
        return false;
    }
    static constexpr std::array<uint8_t, 4> kZero4{};
    uint32_t crc = crc32c_update(0u, data, crc_offset);
    crc = crc32c_update(crc, kZero4.data(), kZero4.size());
    crc = crc32c_update(crc, data + crc_offset + 4, len - (crc_offset + 4));
    return crc == expected_crc;
}

std::vector<uint8_t> build_transport_frame(
    uint16_t flags,
    uint64_t server_id,
    uint64_t param_or_seq,
    const uint8_t* payload = nullptr,
    size_t payload_len = 0) {
    std::vector<uint8_t> frame(kTransportHeaderBytes + payload_len, 0);
    write_u16_le(frame.data() + 0x00, kTransportVersion);
    write_u16_le(frame.data() + 0x02, flags);
    write_u64_le(frame.data() + 0x04, server_id);
    write_u64_le(frame.data() + 0x0C, param_or_seq);
    if (payload != nullptr && payload_len > 0) {
        std::memcpy(frame.data() + kTransportHeaderBytes, payload, payload_len);
    }
    const uint32_t c = crc32c_raw(frame.data(), frame.size());
    write_u32_le(frame.data() + 0x14, c);
    return frame;
}

std::vector<uint8_t> build_null_client_record(uint64_t heartbeat_counter) {
    std::vector<uint8_t> rec(kNullClientRecordBytes, 0);
    write_u32_le(rec.data() + 0x00, static_cast<uint32_t>(kNullClientRecordBytes));
    write_u32_le(rec.data() + 0x04, kInnerVersion);
    // Body at +0x0C (80 bytes): [u32=5, u32=8 (NullClient MessageId), u64=heartbeat counter, zeros]
    // First response keeps the historic value 1; later challenges increment instead of
    // replaying 1 or staying silent (silence after a heartbeat challenge is a kick).
    write_u32_le(rec.data() + 0x0C + 0x00, 5u);
    write_u32_le(rec.data() + 0x0C + 0x04, 8u);
    write_u64_le(rec.data() + 0x0C + 0x08, heartbeat_counter);
    const uint32_t c = crc32c_raw(rec.data(), rec.size());
    write_u32_le(rec.data() + 0x08, c);
    return rec;
}

struct SessionProtocolState {
    enum class Phase : uint8_t {
        Idle = 0,
        SynAckSent = 1,
        Ready = 2
    };

    Phase phase{Phase::Idle};
    uint64_t server_id{0};
    uint64_t client_nonce{0};
    uint64_t next_tx_seq{0};
    uint64_t null_client_seq{0};
    bool null_client_sent{false};
    bool null_client_acked{false};
    std::vector<uint8_t> cached_null_client_frame;
    uint64_t last_null_tx_tick_ms{0};
    uint32_t null_retransmit_count{0};
    uint64_t heartbeat_counter{0};
    uint64_t last_answered_rx_seq{0};
    bool has_answered_rx_seq{false};

    std::vector<uint8_t> rx_reasm;
    bool rx_in_progress{false};
    uint64_t rx_expected_next_seq{0};
    bool has_completed_rx_seq{false};
    uint64_t highest_completed_rx_seq{0};
    uint32_t prng_state{0x5A17D39Bu};

    void reset() noexcept {
        phase = Phase::Idle;
        server_id = 0;
        client_nonce = 0;
        next_tx_seq = 0;
        null_client_seq = 0;
        null_client_sent = false;
        null_client_acked = false;
        cached_null_client_frame.clear();
        last_null_tx_tick_ms = 0;
        null_retransmit_count = 0;
        heartbeat_counter = 0;
        last_answered_rx_seq = 0;
        has_answered_rx_seq = false;
        rx_reasm.clear();
        rx_in_progress = false;
        rx_expected_next_seq = 0;
        has_completed_rx_seq = false;
        highest_completed_rx_seq = 0;
    }

    uint64_t generate_client_nonce() noexcept {
        const uint64_t tick = ::GetTickCount64();
        prng_state ^= static_cast<uint32_t>(tick ^ (tick >> 32) ^ ::GetCurrentProcessId());
        prng_state = prng_state * 1664525u + 1013904223u;
        int32_t signed_val = static_cast<int32_t>(prng_state);
        if (signed_val == 0) {
            signed_val = 0x1A2B3C4D;
        }
        return static_cast<uint64_t>(static_cast<int64_t>(signed_val));
    }
};

} // namespace eos_proto

// ============================================================================
// Heartbeat & UDP Relay State
// ============================================================================
struct RelayState {
    EmuConfig config{};
    MessageToServerDispatchFn dispatch_fn{nullptr};

    std::mutex sock_mutex;
    bool wsa_initialized{false};
    SOCKET udp_sock{INVALID_SOCKET};
    sockaddr_storage remote_addr{};
    int remote_addr_len{0};

    std::mutex proto_mutex;
    eos_proto::SessionProtocolState eos_state{};

    std::mutex session_mutex;
    std::jthread worker;
    HANDLE worker_done_event{nullptr};
    std::atomic<bool> shutting_down{false};
    std::atomic<bool> session_active{false};
    std::atomic<uint64_t> heartbeat_seq{0};
    EOS_ProductUserId local_user_id{nullptr};
    EOS_EAntiCheatClientMode mode{EOS_ACCM_Invalid};
};

RelayState g_relay{};

void close_udp_socket_locked() noexcept {
    if (g_relay.udp_sock != INVALID_SOCKET) {
        ::closesocket(g_relay.udp_sock);
        g_relay.udp_sock = INVALID_SOCKET;
    }
    g_relay.remote_addr = {};
    g_relay.remote_addr_len = 0;
}

bool ensure_udp_socket_locked() noexcept {
    if (g_relay.udp_sock != INVALID_SOCKET) {
        return true;
    }

    if (!g_relay.wsa_initialized) {
        WSADATA wsa{};
        if (::WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            log_trace("RELAY", "WSAStartup failed: err=%d", ::WSAGetLastError());
            return false;
        }
        g_relay.wsa_initialized = true;
    }

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;

    char port_str[16]{};
    std::snprintf(port_str, sizeof(port_str), "%u", static_cast<unsigned>(g_relay.config.relay_port));

    addrinfo* res = nullptr;
    const int gai_rc = ::getaddrinfo(g_relay.config.relay_host.c_str(), port_str, &hints, &res);
    if (gai_rc != 0 || res == nullptr) {
        log_trace(
            "RELAY",
            "getaddrinfo(%s:%s) failed: %d",
            g_relay.config.relay_host.c_str(),
            port_str,
            gai_rc);
        return false;
    }

    SOCKET s = INVALID_SOCKET;
    for (addrinfo* rp = res; rp != nullptr; rp = rp->ai_next) {
        s = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (s == INVALID_SOCKET) {
            continue;
        }
        if (rp->ai_addrlen <= sizeof(g_relay.remote_addr)) {
            std::memcpy(&g_relay.remote_addr, rp->ai_addr, rp->ai_addrlen);
            g_relay.remote_addr_len = static_cast<int>(rp->ai_addrlen);
            break;
        }
        ::closesocket(s);
        s = INVALID_SOCKET;
    }
    ::freeaddrinfo(res);

    if (s == INVALID_SOCKET) {
        log_trace("RELAY", "Failed to create UDP socket: err=%d", ::WSAGetLastError());
        return false;
    }

    u_long non_blocking = 1;
    (void)::ioctlsocket(s, FIONBIO, &non_blocking);

    g_relay.udp_sock = s;
    log_trace(
        "RELAY",
        "UDP relay socket ready -> %s:%u",
        g_relay.config.relay_host.c_str(),
        static_cast<unsigned>(g_relay.config.relay_port));
    return true;
}

uint32_t fnv1a_32(const uint8_t* data, size_t len) noexcept {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < len; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

std::array<uint8_t, 32> build_synthetic_heartbeat_frame(
    uint64_t seq,
    EOS_ProductUserId user_id,
    EOS_EAntiCheatClientMode mode) noexcept {
    std::array<uint8_t, 32> frame{};
    frame[0] = 'E';
    frame[1] = 'A';
    frame[2] = 'C';
    frame[3] = 'H';
    frame[4] = 0x01; // Protocol version
    frame[5] = 0x01; // Frame kind: heartbeat

    const uint16_t mode_u16 = static_cast<uint16_t>(mode & 0xFFFF);
    std::memcpy(frame.data() + 6, &mode_u16, sizeof(mode_u16));
    std::memcpy(frame.data() + 8, &seq, sizeof(seq));

    const uint64_t tick = ::GetTickCount64();
    std::memcpy(frame.data() + 16, &tick, sizeof(tick));

    const uint32_t digest = fnv1a_32(frame.data(), 24) ^
                            static_cast<uint32_t>(reinterpret_cast<uintptr_t>(user_id) & 0xFFFFFFFFULL);
    std::memcpy(frame.data() + 24, &digest, sizeof(digest));
    return frame;
}

void poll_udp_relay_once(uint32_t wait_ms, std::vector<uint8_t>& rx_buf) noexcept {
    SOCKET sock_fd = INVALID_SOCKET;
    {
        std::lock_guard<std::mutex> lock(g_relay.sock_mutex);
        sock_fd = g_relay.udp_sock;
    }
    if (sock_fd == INVALID_SOCKET) {
        return;
    }

    WSAPOLLFD pfd{};
    pfd.fd = sock_fd;
    pfd.events = POLLRDNORM;
    const int ready = ::WSAPoll(&pfd, 1, static_cast<INT>(wait_ms));
    if (ready <= 0 || (pfd.revents & POLLRDNORM) == 0) {
        return;
    }

    while (!g_relay.shutting_down.load(std::memory_order_acquire)) {
        int received = 0;
        {
            std::lock_guard<std::mutex> lock(g_relay.sock_mutex);
            if (g_relay.udp_sock == INVALID_SOCKET) {
                break;
            }
            sockaddr_storage sender{};
            int sender_len = sizeof(sender);
            received = ::recvfrom(
                g_relay.udp_sock,
                reinterpret_cast<char*>(rx_buf.data()),
                static_cast<int>(rx_buf.size()),
                0,
                reinterpret_cast<sockaddr*>(&sender),
                &sender_len);
        }
        if (received <= 0) {
            break;
        }
        log_trace("RELAY", "Received %d byte(s) from UDP relay", received);
        if (g_relay.dispatch_fn != nullptr) {
            g_relay.dispatch_fn(rx_buf.data(), static_cast<uint32_t>(received));
        }
    }
}

void session_worker_loop(std::stop_token st) noexcept {
    struct DoneGuard {
        HANDLE ev;
        ~DoneGuard() {
            if (ev != nullptr) {
                ::SetEvent(ev);
            }
        }
    } done_guard{g_relay.worker_done_event};

    ScopedIl2CppThreadAttach il2cpp_attach;
    std::vector<uint8_t> rx_buf(kMaxEosMessageBytes);

    const uint32_t interval_ms = g_relay.config.heartbeat_interval_ms > 0
                                     ? g_relay.config.heartbeat_interval_ms
                                     : 5000;

    auto last_hb = std::chrono::steady_clock::now();

    log_trace(
        "HEARTBEAT",
        "Worker started (interval=%u ms, send_synthetic=%d, external_relay=%d)",
        interval_ms,
        g_relay.config.send_synthetic_heartbeat ? 1 : 0,
        g_relay.config.use_external_relay ? 1 : 0);

    while (!st.stop_requested() &&
           g_relay.session_active.load(std::memory_order_acquire) &&
           !g_relay.shutting_down.load(std::memory_order_acquire)) {
        if (g_relay.config.use_external_relay) {
            poll_udp_relay_once(50, rx_buf);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        if (st.stop_requested() ||
            !g_relay.session_active.load(std::memory_order_acquire) ||
            g_relay.shutting_down.load(std::memory_order_acquire)) {
            break;
        }

        const auto now = std::chrono::steady_clock::now();
        bool proto_active = false;
        if (!g_relay.config.use_external_relay && g_relay.config.enable_challenge_responder) {
            std::vector<uint8_t> retransmit_frame;
            uint64_t retry_seq = 0;
            uint32_t retry_num = 0;
            {
                std::lock_guard<std::mutex> lock(g_relay.proto_mutex);
                proto_active = (g_relay.eos_state.server_id != 0);
                if (g_relay.eos_state.null_client_sent &&
                    !g_relay.eos_state.null_client_acked &&
                    !g_relay.eos_state.cached_null_client_frame.empty() &&
                    g_relay.eos_state.null_retransmit_count < eos_proto::kMaxNullClientRetransmits) {
                    const uint64_t now_ms = ::GetTickCount64();
                    if (now_ms >= g_relay.eos_state.last_null_tx_tick_ms &&
                        (now_ms - g_relay.eos_state.last_null_tx_tick_ms) >= eos_proto::kRetransmitIntervalMs) {
                        g_relay.eos_state.last_null_tx_tick_ms = now_ms;
                        ++g_relay.eos_state.null_retransmit_count;
                        retransmit_frame = g_relay.eos_state.cached_null_client_frame;
                        retry_seq = g_relay.eos_state.null_client_seq;
                        retry_num = g_relay.eos_state.null_retransmit_count;
                    }
                }
            }
            if (!retransmit_frame.empty() && g_relay.dispatch_fn != nullptr) {
                log_trace(
                    "CHALLENGE",
                    "Retransmitting unacked NullClient frame (seq=%llu, attempt=%u/%u)",
                    static_cast<unsigned long long>(retry_seq),
                    retry_num,
                    eos_proto::kMaxNullClientRetransmits);
                g_relay.dispatch_fn(
                    retransmit_frame.data(),
                    static_cast<uint32_t>(retransmit_frame.size()));
            }
        }

        if (!g_relay.config.use_external_relay &&
            !proto_active &&
            g_relay.config.send_synthetic_heartbeat &&
            (now - last_hb) >= std::chrono::milliseconds(interval_ms)) {
            last_hb = now;
            const uint64_t seq = g_relay.heartbeat_seq.fetch_add(1, std::memory_order_relaxed) + 1;
            const auto frame = build_synthetic_heartbeat_frame(
                seq, g_relay.local_user_id, g_relay.mode);
            log_trace("HEARTBEAT", "Emitting synthetic heartbeat frame seq=%llu (32 bytes)",
                static_cast<unsigned long long>(seq));
            if (g_relay.dispatch_fn != nullptr) {
                g_relay.dispatch_fn(frame.data(), static_cast<uint32_t>(frame.size()));
            }
        }
    }

    log_trace("HEARTBEAT", "Worker exiting cleanly");
    il2cpp_attach.detach_now(g_relay.shutting_down.load(std::memory_order_acquire));
}

} // namespace

// ============================================================================
// Public Helpers
// ============================================================================
std::wstring get_module_directory(HMODULE module) noexcept {
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD copied = ::GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
        if (copied == 0) {
            return L".";
        }
        if (copied < path.size() - 1) {
            path.resize(copied);
            break;
        }
        if (path.size() >= 32768) {
            path.resize(copied);
            break;
        }
        path.resize(path.size() * 2);
    }

    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) {
        return L".";
    }
    return path.substr(0, slash);
}

EmuConfig load_config(HMODULE self_module) noexcept {
    EmuConfig cfg{};
    std::wstring ini_path = get_module_directory(self_module);
    if (!ini_path.empty() && ini_path.back() != L'\\' && ini_path.back() != L'/') {
        ini_path.push_back(L'\\');
    }
    ini_path.append(L"emu_config.ini");

    std::ifstream in(ini_path);
    if (!in.is_open()) {
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        const size_t comment_pos = line.find_first_of(";#");
        if (comment_pos != std::string::npos) {
            line.resize(comment_pos);
        }
        line = trim_ascii(std::move(line));
        if (line.empty() || (line.front() == '[' && line.back() == ']')) {
            continue;
        }

        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }

        const std::string key = to_lower_ascii(trim_ascii(line.substr(0, eq)));
        const std::string val = trim_ascii(line.substr(eq + 1));

        uint32_t num = 0;
        if (key == "heartbeatintervalms") {
            if (parse_u32(val, num)) {
                cfg.heartbeat_interval_ms = num;
            }
        } else if (key == "sendsyntheticheartbeat") {
            if (parse_u32(val, num)) {
                cfg.send_synthetic_heartbeat = (num != 0);
            }
        } else if (key == "enablechallengeresponder") {
            if (parse_u32(val, num)) {
                cfg.enable_challenge_responder = (num != 0);
            }
        } else if (key == "useexternalrelay") {
            if (parse_u32(val, num)) {
                cfg.use_external_relay = (num != 0);
            }
        } else if (key == "relayhost") {
            if (!val.empty()) {
                cfg.relay_host = val;
            }
        } else if (key == "relayport") {
            if (parse_u32(val, num) && num > 0 && num <= 65535u) {
                cfg.relay_port = static_cast<uint16_t>(num);
            }
        } else if (key == "relaytimeoutms") {
            if (parse_u32(val, num)) {
                cfg.relay_timeout_ms = num;
            }
        } else if (key == "modulewaittimeoutms") {
            if (parse_u32(val, num)) {
                cfg.module_wait_timeout_ms = num;
            }
        } else if (key == "enablefilelog") {
            if (parse_u32(val, num)) {
                cfg.enable_file_log = (num != 0);
            }
        } else if (key == "capturemode") {
            if (parse_u32(val, num)) {
                cfg.capture_mode = (num != 0);
            }
        }
    }

    return cfg;
}

void logger_init(const std::wstring& log_path, bool enabled) noexcept {
    g_logger.shutting_down.store(false, std::memory_order_release);
    g_logger.enabled.store(enabled, std::memory_order_release);
    if (!enabled) {
        return;
    }

    std::lock_guard<std::mutex> lock(g_logger.mutex);
    g_logger.buffer.clear();
    g_logger.buffer.reserve(LoggerState::kFlushThresholdBytes * 2);
    g_logger.file.open(log_path, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!g_logger.file.is_open()) {
        g_logger.enabled.store(false, std::memory_order_release);
    }
}

void logger_shutdown(bool process_terminating) noexcept {
    g_logger.enabled.store(false, std::memory_order_release);
    g_logger.shutting_down.store(true, std::memory_order_release);

    if (process_terminating) {
        std::unique_lock<std::mutex> lock(g_logger.mutex, std::try_to_lock);
        if (lock.owns_lock()) {
            flush_logger_locked();
            if (g_logger.file.is_open()) {
                g_logger.file.close();
            }
        }
        return;
    }

    std::lock_guard<std::mutex> lock(g_logger.mutex);
    flush_logger_locked();
    if (g_logger.file.is_open()) {
        g_logger.file.close();
    }
}

void log_trace(const char* tag, const char* fmt, ...) noexcept {
    if (!g_logger.enabled.load(std::memory_order_acquire) ||
        g_logger.shutting_down.load(std::memory_order_acquire)) {
        return;
    }

    char msg_buf[1024]{};
    va_list args;
    va_start(args, fmt);
    const int n = std::vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
    va_end(args);
    if (n < 0) {
        return;
    }

    std::string line = format_timestamp_prefix(tag);
    line.append(msg_buf);

    const bool flush_now =
        (tag != nullptr && (std::strcmp(tag, "INIT") == 0 ||
                            std::strcmp(tag, "HOOK") == 0 ||
                            std::strcmp(tag, "STEAM") == 0 ||
                            std::strcmp(tag, "CHALLENGE") == 0));
    append_log_entry(line, flush_now);
}

void log_hex_dump(const char* tag, const char* label, const void* data, uint32_t size) noexcept {
    if (!g_logger.enabled.load(std::memory_order_acquire) ||
        g_logger.shutting_down.load(std::memory_order_acquire)) {
        return;
    }
    if (data == nullptr || size == 0) {
        return;
    }

    constexpr uint32_t kMaxDumpBytes = 4096;
    const uint32_t dump_len = (std::min)(size, kMaxDumpBytes);
    const auto* bytes = reinterpret_cast<const uint8_t*>(data);

    std::string block = format_timestamp_prefix(tag);
    char header[128]{};
    std::snprintf(
        header,
        sizeof(header),
        "%s (%u bytes%s):",
        label != nullptr ? label : "Payload",
        size,
        dump_len < size ? ", truncated" : "");
    block.append(header);

    for (uint32_t off = 0; off < dump_len; off += 16) {
        block.push_back('\n');
        char row_head[16]{};
        std::snprintf(row_head, sizeof(row_head), "  %04X: ", off);
        block.append(row_head);

        char ascii[17]{};
        for (uint32_t col = 0; col < 16; ++col) {
            if (off + col < dump_len) {
                const uint8_t b = bytes[off + col];
                char hex[4]{};
                std::snprintf(hex, sizeof(hex), "%02X ", b);
                block.append(hex);
                ascii[col] = (b >= 0x20 && b <= 0x7E) ? static_cast<char>(b) : '.';
            } else {
                block.append("   ");
                ascii[col] = ' ';
            }
            if (col == 7) {
                block.push_back(' ');
            }
        }
        block.append(" |");
        block.append(ascii, 16);
        block.push_back('|');
    }

    const bool flush_now =
        (tag != nullptr && (std::strcmp(tag, "FROM_SERVER") == 0 ||
                            std::strcmp(tag, "TO_SERVER") == 0 ||
                            std::strcmp(tag, "FROM_PEER") == 0));
    append_log_entry(block, flush_now);
}

void relay_init(const EmuConfig& config, MessageToServerDispatchFn dispatch_fn) noexcept {
    g_relay.shutting_down.store(false, std::memory_order_release);
    g_relay.config = config;
    g_relay.dispatch_fn = dispatch_fn;
    g_relay.heartbeat_seq.store(0, std::memory_order_release);
    {
        std::lock_guard<std::mutex> lock(g_relay.proto_mutex);
        g_relay.eos_state.reset();
    }

    if (config.use_external_relay) {
        std::lock_guard<std::mutex> lock(g_relay.sock_mutex);
        (void)ensure_udp_socket_locked();
    }
}

void relay_shutdown(bool process_terminating) noexcept {
    g_relay.shutting_down.store(true, std::memory_order_release);
    g_relay.session_active.store(false, std::memory_order_release);

    std::jthread old_worker;
    {
        std::lock_guard<std::mutex> lock(g_relay.session_mutex);
        old_worker = std::move(g_relay.worker);
    }

    if (old_worker.joinable()) {
        old_worker.request_stop();
        if (!process_terminating && g_relay.worker_done_event != nullptr) {
            ::WaitForSingleObject(g_relay.worker_done_event, 500);
        }
        old_worker.detach();
    }

    if (g_relay.worker_done_event != nullptr) {
        ::CloseHandle(g_relay.worker_done_event);
        g_relay.worker_done_event = nullptr;
    }

    if (!process_terminating) {
        std::lock_guard<std::mutex> lock(g_relay.sock_mutex);
        close_udp_socket_locked();
        if (g_relay.wsa_initialized) {
            ::WSACleanup();
            g_relay.wsa_initialized = false;
        }
    }
}

void relay_begin_session(EOS_ProductUserId local_user_id, EOS_EAntiCheatClientMode mode) noexcept {
    relay_end_session(false);

    std::lock_guard<std::mutex> lock(g_relay.session_mutex);
    if (g_relay.shutting_down.load(std::memory_order_acquire)) {
        return;
    }

    if (g_relay.worker_done_event == nullptr) {
        g_relay.worker_done_event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
    } else {
        ::ResetEvent(g_relay.worker_done_event);
    }

    g_relay.local_user_id = local_user_id;
    g_relay.mode = mode;
    g_relay.heartbeat_seq.store(0, std::memory_order_release);
    {
        std::lock_guard<std::mutex> proto_lock(g_relay.proto_mutex);
        g_relay.eos_state.reset();
    }
    g_relay.session_active.store(true, std::memory_order_release);

    try {
        g_relay.worker = std::jthread([](std::stop_token st) {
            session_worker_loop(std::move(st));
        });
    } catch (...) {
        g_relay.session_active.store(false, std::memory_order_release);
        if (g_relay.worker_done_event != nullptr) {
            ::SetEvent(g_relay.worker_done_event);
        }
    }
}

void relay_end_session(bool process_terminating) noexcept {
    g_relay.session_active.store(false, std::memory_order_release);

    std::jthread old_worker;
    {
        std::lock_guard<std::mutex> lock(g_relay.session_mutex);
        old_worker = std::move(g_relay.worker);
    }

    if (old_worker.joinable()) {
        old_worker.request_stop();
        if (process_terminating) {
            old_worker.detach();
        } else {
            old_worker.join();
        }
    }

    if (!process_terminating) {
        std::lock_guard<std::mutex> lock(g_relay.proto_mutex);
        g_relay.eos_state.reset();
    }
}

EOS_EResult relay_handle_server_message(const void* data, uint32_t size) noexcept {
    if (data == nullptr && size > 0) {
        return EOS_InvalidParameters;
    }
    if (size > kMaxEosMessageBytes) {
        return EOS_InvalidParameters;
    }

    if (!g_relay.config.use_external_relay) {
        if (data == nullptr || size == 0) {
            log_trace("CHALLENGE", "Ignored empty server message (len=0)");
            return EOS_Success;
        }

        const auto* bytes = reinterpret_cast<const uint8_t*>(data);
        if (!g_relay.config.enable_challenge_responder) {
            log_trace("CHALLENGE", "Challenge responder disabled; consumed %u byte(s) locally", size);
            return EOS_Success;
        }

        if (size < eos_proto::kTransportHeaderBytes) {
            log_trace("CHALLENGE", "Ignoring undersized server packet (len=%u)", size);
            return EOS_Success;
        }

        const uint16_t ver = eos_proto::read_u16_le(bytes + 0x00);
        const uint16_t flags = eos_proto::read_u16_le(bytes + 0x02);
        const uint64_t sid = eos_proto::read_u64_le(bytes + 0x04);
        const uint64_t param = eos_proto::read_u64_le(bytes + 0x0C);
        const uint32_t pkt_crc = eos_proto::read_u32_le(bytes + 0x14);

        if (ver == 0 || sid == 0 ||
            !eos_proto::verify_crc32c_with_zeroed_field(bytes, size, 0x14, pkt_crc)) {
            log_trace(
                "CHALLENGE",
                "Rejected invalid transport frame (len=%u, ver=%u, flags=0x%04X, sid=0x%llX, crc=0x%08X)",
                size,
                static_cast<unsigned>(ver),
                static_cast<unsigned>(flags),
                static_cast<unsigned long long>(sid),
                pkt_crc);
            return EOS_Success;
        }

        std::vector<std::vector<uint8_t>> outgoing_frames;
        {
            std::lock_guard<std::mutex> lock(g_relay.proto_mutex);
            auto& st = g_relay.eos_state;
            const uint16_t ctrl = flags & eos_proto::kControlMask;

            if (ctrl == eos_proto::kFlagBitSyn) {
                if (st.phase == eos_proto::SessionProtocolState::Phase::SynAckSent &&
                    st.server_id == sid &&
                    st.client_nonce != 0) {
                    // Server retransmitted SYN while waiting for SYN-ACK; resend same nonce.
                    log_trace(
                        "CHALLENGE",
                        "Server retransmitted SYN (sid=0x%llX); resending Client SYN-ACK (nonce=0x%llX)",
                        static_cast<unsigned long long>(sid),
                        static_cast<unsigned long long>(st.client_nonce));
                } else {
                    st.reset();
                    st.server_id = sid;
                    st.client_nonce = st.generate_client_nonce();
                    st.phase = eos_proto::SessionProtocolState::Phase::SynAckSent;
                    log_trace(
                        "CHALLENGE",
                        "Server SYN received (sid=0x%llX, flags=0x%04X); sending Client SYN-ACK (nonce=0x%llX)",
                        static_cast<unsigned long long>(sid),
                        static_cast<unsigned>(flags),
                        static_cast<unsigned long long>(st.client_nonce));
                }
                outgoing_frames.push_back(
                    eos_proto::build_transport_frame(eos_proto::kFlagsClientSynAck, st.server_id, st.client_nonce));
            } else if (ctrl == eos_proto::kFlagBitSrvAck) {
                if (st.server_id == 0 || st.server_id != sid) {
                    log_trace(
                        "CHALLENGE",
                        "Ignoring Server SYN-ACK for unknown server_id=0x%llX (active=0x%llX)",
                        static_cast<unsigned long long>(sid),
                        static_cast<unsigned long long>(st.server_id));
                } else if (st.client_nonce != 0 && param != st.client_nonce) {
                    log_trace(
                        "CHALLENGE",
                        "Server SYN-ACK nonce mismatch (got=0x%llX, expected=0x%llX); resending SYN-ACK",
                        static_cast<unsigned long long>(param),
                        static_cast<unsigned long long>(st.client_nonce));
                    outgoing_frames.push_back(
                        eos_proto::build_transport_frame(eos_proto::kFlagsClientSynAck, st.server_id, st.client_nonce));
                } else {
                    if (st.client_nonce == 0) {
                        st.client_nonce = param;
                    }
                    st.phase = eos_proto::SessionProtocolState::Phase::Ready;
                    log_trace(
                        "CHALLENGE",
                        "Server SYN-ACK verified (sid=0x%llX, nonce=0x%llX); sending Client READY (0x0047)",
                        static_cast<unsigned long long>(sid),
                        static_cast<unsigned long long>(param));
                    outgoing_frames.push_back(
                        eos_proto::build_transport_frame(eos_proto::kFlagsClientReady, st.server_id, 0));
                }
            } else if (ctrl != 0) {
                log_trace(
                    "CHALLENGE",
                    "Ignoring unsupported control frame (flags=0x%04X, sid=0x%llX)",
                    static_cast<unsigned>(flags),
                    static_cast<unsigned long long>(sid));
            } else if (st.server_id == 0 || st.server_id != sid) {
                log_trace(
                    "CHALLENGE",
                    "Ignoring data/ACK frame before handshake (sid=0x%llX, active=0x%llX)",
                    static_cast<unsigned long long>(sid),
                    static_cast<unsigned long long>(st.server_id));
            } else {
                // A frame may piggyback an ACK on a data payload (Ack bit + payload).
                // Record the ACK, then fall through and decode the payload instead of
                // dropping it, which the old else-if chain did.
                if ((flags & eos_proto::kFlagBitAck) != 0) {
                    if (st.null_client_sent && param == st.null_client_seq) {
                        st.null_client_acked = true;
                    }
                    log_trace(
                        "CHALLENGE",
                        "Server ACK received (sid=0x%llX, ack_seq=%llu, null_acked=%d)",
                        static_cast<unsigned long long>(sid),
                        static_cast<unsigned long long>(param),
                        st.null_client_acked ? 1 : 0);
                }
                // Server data frame: acknowledge its sequence — but ONLY when this frame
                // actually carries data. A pure ACK frame (header only) must never be
                // ACKed back: echoing the server's ACK (seen in the 21:25 log as an
                // identical TO_SERVER frame) is a protocol divergence a real client
                // does not make, and it stalls the server's answer state machine.
                if (size > eos_proto::kTransportHeaderBytes) {
                    outgoing_frames.push_back(
                        eos_proto::build_transport_frame(eos_proto::kFlagsDataAck, st.server_id, param));
                }

                if (size > eos_proto::kTransportHeaderBytes) {
                    const uint8_t* payload = bytes + eos_proto::kTransportHeaderBytes;
                    const size_t payload_len = size - eos_proto::kTransportHeaderBytes;
                    const bool is_first = (flags & eos_proto::kFlagBitFirst) != 0;
                    const bool is_last = (flags & eos_proto::kFlagBitLast) != 0;

                    if (is_first) {
                        if (st.has_completed_rx_seq && param <= st.highest_completed_rx_seq) {
                            log_trace(
                                "CHALLENGE",
                                "Duplicate server data seq=%llu already decoded; ACK-only reply",
                                static_cast<unsigned long long>(param));
                        } else {
                            st.rx_reasm.assign(payload, payload + payload_len);
                            st.rx_in_progress = true;
                            st.rx_expected_next_seq = param + 1;
                        }
                    } else if (st.rx_in_progress && param == st.rx_expected_next_seq) {
                        if (st.rx_reasm.size() + payload_len <= eos_proto::kMaxReassemblyBytes) {
                            st.rx_reasm.insert(st.rx_reasm.end(), payload, payload + payload_len);
                            ++st.rx_expected_next_seq;
                        } else {
                            log_trace("CHALLENGE", "Reassembly buffer limit reached; dropping frame");
                            st.rx_reasm.clear();
                            st.rx_in_progress = false;
                        }
                    }

                    if (is_last && st.rx_in_progress && param + 1 == st.rx_expected_next_seq) {
                        st.rx_in_progress = false;
                        st.has_completed_rx_seq = true;
                        if (param > st.highest_completed_rx_seq) {
                            st.highest_completed_rx_seq = param;
                        }

                        bool valid_record_decoded = false;
                        size_t offset = 0;
                        while (offset + eos_proto::kEnvelopeHeaderBytes <= st.rx_reasm.size()) {
                            const uint8_t* rec = st.rx_reasm.data() + offset;
                            const uint32_t total_sz = eos_proto::read_u32_le(rec + 0x00);
                            const uint32_t inner_ver = eos_proto::read_u32_le(rec + 0x04);
                            const uint32_t inner_crc = eos_proto::read_u32_le(rec + 0x08);
                            if (total_sz < eos_proto::kEnvelopeHeaderBytes ||
                                offset + total_sz > st.rx_reasm.size() ||
                                inner_ver != eos_proto::kInnerVersion ||
                                !eos_proto::verify_crc32c_with_zeroed_field(rec, total_sz, 0x08, inner_crc)) {
                                log_trace(
                                    "CHALLENGE",
                                    "Invalid Layer-2 record at off=%zu (sz=%u, ver=%u, avail=%zu)",
                                    offset,
                                    total_sz,
                                    inner_ver,
                                    st.rx_reasm.size() - offset);
                                break;
                            }

                            valid_record_decoded = true;
                            const uint32_t body_sz = total_sz - static_cast<uint32_t>(eos_proto::kEnvelopeHeaderBytes);
                            const uint32_t msg_group = body_sz >= 4 ? eos_proto::read_u32_le(rec + 0x0C) : 0;
                            const uint32_t msg_id = body_sz >= 8 ? eos_proto::read_u32_le(rec + 0x10) : 0;
                            log_trace(
                                "CHALLENGE",
                                "Decoded server Layer-2 record (rx_seq=%llu, total=%u, group=%u, msg_id=%u)",
                                static_cast<unsigned long long>(param),
                                total_sz,
                                msg_group,
                                msg_id);
                            offset += total_sz;
                        }
                        st.rx_reasm.clear();

                        // Answer every NEW server record, not just the session's first.
                        // The old !null_client_sent gate ACKed later heartbeat challenges
                        // at transport level but never replied at Layer-2: silence after
                        // a challenge is exactly what gets this client kicked (403).
                        // Retransmitted server data (same rx seq) is ACK-only, no re-answer.
                        if (valid_record_decoded &&
                            (!st.has_answered_rx_seq || param != st.last_answered_rx_seq)) {
                            const uint64_t hb_counter = ++st.heartbeat_counter;
                            const auto record = eos_proto::build_null_client_record(hb_counter);
                            const uint64_t tx_seq = ++st.next_tx_seq;
                            st.last_answered_rx_seq = param;
                            st.has_answered_rx_seq = true;
                            auto reply = eos_proto::build_transport_frame(
                                eos_proto::kFlagsSingleData,
                                st.server_id,
                                tx_seq,
                                record.data(),
                                record.size());
                            st.null_client_seq = tx_seq;
                            st.null_client_sent = true;
                            st.null_client_acked = false;
                            st.cached_null_client_frame = reply;
                            st.last_null_tx_tick_ms = ::GetTickCount64();
                            st.null_retransmit_count = 0;
                            log_trace(
                                "CHALLENGE",
                                "Queueing NullClient response [5, 8, %llu] (rx_seq=%llu, tx_seq=%llu, len=%zu)",
                                static_cast<unsigned long long>(hb_counter),
                                static_cast<unsigned long long>(param),
                                static_cast<unsigned long long>(tx_seq),
                                reply.size());
                            outgoing_frames.push_back(std::move(reply));
                        }
                    }
                }
            }
        }

        if (g_relay.dispatch_fn != nullptr) {
            for (const auto& frame : outgoing_frames) {
                if (g_relay.shutting_down.load(std::memory_order_acquire)) {
                    break;
                }
                g_relay.dispatch_fn(frame.data(), static_cast<uint32_t>(frame.size()));
            }
        }
        return EOS_Success;
    }

    if (data == nullptr || size == 0) {
        return EOS_Success;
    }

    bool sent = false;
    {
        std::lock_guard<std::mutex> lock(g_relay.sock_mutex);
        if (ensure_udp_socket_locked()) {
            const int rc = ::sendto(
                g_relay.udp_sock,
                reinterpret_cast<const char*>(data),
                static_cast<int>(size),
                0,
                reinterpret_cast<const sockaddr*>(&g_relay.remote_addr),
                g_relay.remote_addr_len);
            if (rc == static_cast<int>(size)) {
                sent = true;
            } else {
                log_trace("RELAY", "sendto failed (len=%u, err=%d)", size, ::WSAGetLastError());
            }
        }
    }

    if (sent && g_relay.config.relay_timeout_ms > 0) {
        std::vector<uint8_t> rx_buf(kMaxEosMessageBytes);
        poll_udp_relay_once(g_relay.config.relay_timeout_ms, rx_buf);
    }

    return EOS_Success;
}

} // namespace robrun::emu
