#pragma once

#include <cstddef>
#include <cstdint>

namespace rr::obf {

// Trivial zero-initialized barrier in .data forces /O2 to emit runtime XOR
// loads instead of constant-folding encrypted blobs back into plaintext .rdata.
inline volatile uint32_t g_runtimeZeroMask = 0;

constexpr uint64_t Mix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

template <typename CharT>
constexpr uint64_t HashLit(const CharT* s, size_t n) {
    uint64_t h = 0xCBF29CE484222325ULL;
    for (size_t i = 0; i < n; ++i) {
        h ^= static_cast<uint64_t>(s[i]);
        h *= 0x100000001B3ULL;
    }
    return h;
}

template <typename CharT>
constexpr CharT KeyByte(uint64_t seed, size_t idx) {
    const uint64_t mixed = Mix64(seed ^ (static_cast<uint64_t>(idx) * 0x9E3779B97F4A7C15ULL));
    if constexpr (sizeof(CharT) == 1) {
        return static_cast<CharT>(static_cast<uint8_t>((mixed >> 24) & 0xFFu) ^ 0xA5u);
    } else {
        return static_cast<CharT>(static_cast<uint16_t>((mixed >> 16) & 0xFFFFu) ^ 0xA55Au);
    }
}

template <typename CharT, size_t N>
class StackStr {
public:
    CharT buf[N]{};

    StackStr() = default;
    StackStr(const StackStr&) = delete;
    StackStr& operator=(const StackStr&) = delete;
    StackStr(StackStr&&) = default;

    ~StackStr() {
        volatile CharT* p = buf;
        for (size_t i = 0; i < N; ++i) p[i] = CharT{0};
    }

    const CharT* c_str() const { return buf; }
    operator const CharT*() const { return buf; }
};

template <typename CharT, size_t N, uint64_t Seed>
struct Blob {
    CharT data[N]{};

    consteval Blob(const CharT (&lit)[N]) {
        for (size_t i = 0; i < N; ++i) {
            data[i] = static_cast<CharT>(lit[i] ^ KeyByte<CharT>(Seed, i));
        }
    }

    StackStr<CharT, N> Dec() const {
        StackStr<CharT, N> out;
        const CharT zero = static_cast<CharT>(g_runtimeZeroMask);
        volatile CharT* dst = out.buf;
        for (size_t i = 0; i < N; ++i) {
            dst[i] = static_cast<CharT>(data[i] ^ KeyByte<CharT>(Seed, i) ^ zero);
        }
        return out;
    }
};

template <typename CharT, size_t Cap>
struct FixedBlob {
    uint64_t seed = 0;
    size_t len = 0;
    CharT data[Cap]{};

    template <size_t N>
    consteval FixedBlob(const CharT (&lit)[N], uint64_t s)
        : seed(s ^ HashLit(lit, N) ^ (N * 0x517CC1B727220A95ULL)), len(N) {
        static_assert(N <= Cap, "FixedBlob capacity exceeded");
        for (size_t i = 0; i < N; ++i) {
            data[i] = static_cast<CharT>(lit[i] ^ KeyByte<CharT>(seed, i));
        }
        for (size_t i = N; i < Cap; ++i) {
            data[i] = KeyByte<CharT>(seed, i);
        }
    }

    StackStr<CharT, Cap> Dec() const {
        StackStr<CharT, Cap> out;
        const CharT zero = static_cast<CharT>(g_runtimeZeroMask);
        volatile CharT* dst = out.buf;
        const size_t limit = len < Cap ? len : Cap;
        for (size_t i = 0; i < limit; ++i) {
            dst[i] = static_cast<CharT>(data[i] ^ KeyByte<CharT>(seed, i) ^ zero);
        }
        if constexpr (Cap > 0) dst[limit > 0 ? limit - 1 : 0] = CharT{0};
        return out;
    }
};

template <typename CharT, size_t N, uint64_t Seed>
consteval auto MakeBlob(const CharT (&lit)[N]) {
    return Blob<CharT, N, Seed>(lit);
}

} // namespace rr::obf

#define RR_OBF_SEED(salt) \
    (::rr::obf::Mix64(static_cast<uint64_t>(__LINE__) * 0x9E3779B97F4A7C15ULL ^ \
                       static_cast<uint64_t>(__COUNTER__) * 0xBF58476D1CE4E5B9ULL ^ \
                       static_cast<uint64_t>(salt)))

#define RR_S(lit) \
    ([&]() { \
        static constexpr auto s_enc = ::rr::obf::MakeBlob<char, sizeof(lit), RR_OBF_SEED(0x41534349u)>(lit); \
        return s_enc.Dec(); \
    }())

#define RR_WS(lit) \
    ([&]() { \
        static constexpr auto s_enc = ::rr::obf::MakeBlob<wchar_t, sizeof(lit) / sizeof(wchar_t), RR_OBF_SEED(0x57494445u)>(lit); \
        return s_enc.Dec(); \
    }())

#define RR_TBL(lit) ::rr::obf::FixedBlob<char, 64>(lit, RR_OBF_SEED(sizeof(lit)))
#define RR_WTBL(lit) ::rr::obf::FixedBlob<wchar_t, 64>(lit, RR_OBF_SEED(sizeof(lit)))
