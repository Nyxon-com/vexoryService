// ndis_oid.hpp — OID_802_3_CURRENT/PERMANENT_ADDRESS straight off a miniport.
//
// A registry NetworkAddress only moves OID_802_3_CURRENT_ADDRESS. Every checker
// worth worrying about reads the permanent one as well, so any verdict about a
// MAC has to be built from both OIDs, not from the registry alone.
#pragma once

#include <Windows.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace aegis::ndis_oid
{
    constexpr ULONG kPermanentAddress = 0x01010101UL; // OID_802_3_PERMANENT_ADDRESS
    constexpr ULONG kCurrentAddress = 0x01010102UL;   // OID_802_3_CURRENT_ADDRESS
    constexpr DWORD kQueryGlobalStats = 0x00170002UL; // IOCTL_NDIS_QUERY_GLOBAL_STATS

    // adapter_guid is the braced NetCfgInstanceId, e.g. "{EB3F0E44-...}".
    inline bool query(const char* adapter_guid, ULONG oid, uint8_t out[6])
    {
        if (!adapter_guid || !*adapter_guid || !out)
            return false;
        const std::string dev = std::string("\\\\.\\") + adapter_guid;
        HANDLE h = CreateFileA(dev.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        ULONG code = oid;
        DWORD bytes = 0;
        const BOOL ok = DeviceIoControl(h, kQueryGlobalStats, &code, sizeof(code),
                                        out, 6, &bytes, nullptr);
        CloseHandle(h);
        return ok && bytes == 6;
    }

    // Live PhysicalAddress as GetAdaptersAddresses (iphlpapi / NDIS NSI ROD)
    // reports it, loaded dynamically so this header stays winsock-free.
    inline bool query_live_nsi(const char* adapter_guid, uint8_t out[6])
    {
        if (!adapter_guid || !*adapter_guid || !out)
            return false;
        HMODULE hMod = GetModuleHandleW(L"iphlpapi.dll");
        const bool loaded = (hMod == nullptr);
        if (!hMod)
            hMod = LoadLibraryW(L"iphlpapi.dll");
        if (!hMod)
            return false;

        using FnGetAdaptersAddresses = ULONG(WINAPI*)(ULONG, ULONG, PVOID, PVOID, PULONG);
        auto fn = reinterpret_cast<FnGetAdaptersAddresses>(GetProcAddress(hMod, "GetAdaptersAddresses"));
        if (!fn)
        {
            if (loaded) FreeLibrary(hMod);
            return false;
        }

        // Fixed x64 prefix of IP_ADAPTER_ADDRESSES_LH up through PhysicalAddressLength.
        struct AdapterPrefix64
        {
            ULONG Length;
            DWORD IfIndex;
            AdapterPrefix64* Next;
            PCHAR AdapterName;
            void* FirstUnicastAddress;
            void* FirstAnycastAddress;
            void* FirstMulticastAddress;
            void* FirstDnsServerAddress;
            PWCHAR DnsSuffix;
            PWCHAR Description;
            PWCHAR FriendlyName;
            BYTE PhysicalAddress[8];
            DWORD PhysicalAddressLength;
        };
        static_assert(offsetof(AdapterPrefix64, Next) == 0x08 &&
                      offsetof(AdapterPrefix64, AdapterName) == 0x10 &&
                      offsetof(AdapterPrefix64, PhysicalAddress) == 0x50 &&
                      offsetof(AdapterPrefix64, PhysicalAddressLength) == 0x58,
                      "IP_ADAPTER_ADDRESSES_LH x64 prefix layout mismatch");

        ULONG sz = 32768;
        std::vector<uint8_t> buf(sz);
        ULONG ret = fn(0 /*AF_UNSPEC*/, 0, nullptr, buf.data(), &sz);
        if (ret == ERROR_BUFFER_OVERFLOW && sz > 0 && sz <= (4u << 20))
        {
            buf.resize(sz);
            ret = fn(0, 0, nullptr, buf.data(), &sz);
        }

        bool found = false;
        if (ret == ERROR_SUCCESS)
        {
            for (const auto* a = reinterpret_cast<const AdapterPrefix64*>(buf.data()); a; a = a->Next)
            {
                if (a->PhysicalAddressLength != 6 || !a->AdapterName)
                    continue;
                if (_stricmp(a->AdapterName, adapter_guid) == 0)
                {
                    std::memcpy(out, a->PhysicalAddress, 6);
                    found = true;
                    break;
                }
            }
        }
        if (loaded)
            FreeLibrary(hMod);
        return found;
    }

    inline std::string to_text(const uint8_t m[6])
    {
        char buf[24]{};
        std::snprintf(buf, sizeof(buf), "%02X%02X%02X%02X%02X%02X",
                      m[0], m[1], m[2], m[3], m[4], m[5]);
        return std::string(buf);
    }

    inline bool from_text(const std::string& hex12, uint8_t out[6])
    {
        if (hex12.size() != 12 || !out)
            return false;
        for (int i = 0; i < 6; ++i)
        {
            const std::string byte = hex12.substr(static_cast<size_t>(i) * 2, 2);
            char* end = nullptr;
            const unsigned long v = std::strtoul(byte.c_str(), &end, 16);
            if (!end || *end != '\0')
                return false;
            out[i] = static_cast<uint8_t>(v);
        }
        return true;
    }

    // NetCfgInstanceId of one numbered key under the network class.
    inline bool instance_id(const wchar_t* sub_key, std::string& out_guid)
    {
        HKEY k = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, sub_key, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS)
            return false;
        wchar_t buf[64]{};
        DWORD cb = sizeof(buf), type = 0;
        const bool ok = RegQueryValueExW(k, L"NetCfgInstanceId", nullptr, &type,
                                         reinterpret_cast<LPBYTE>(buf), &cb) == ERROR_SUCCESS &&
                        type == REG_SZ && buf[0] != L'\0';
        RegCloseKey(k);
        if (!ok)
            return false;
        out_guid.clear();
        for (size_t i = 0; buf[i]; ++i)
            out_guid.push_back(buf[i] < 128 ? static_cast<char>(buf[i]) : '?');
        return true;
    }
}
