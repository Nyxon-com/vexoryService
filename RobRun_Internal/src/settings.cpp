#include "settings.h"
#include "config.h"
#include "obf_str.h"
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace rr::settings {
namespace {

constexpr size_t kMaxProfileBytes = 64 * 1024;
constexpr size_t kMaxLineBytes = 1024;
constexpr size_t kMaxLines = 512;
constexpr const char* kSlotNames[kSlotCount] = {"Default", "Profile1", "Profile2", "Profile3"};
constexpr std::array<obf::FixedBlob<wchar_t, 64>, kSlotCount> kSlotFilesEnc{
    RR_WTBL(L"settings.ini"), RR_WTBL(L"settings2.ini"), RR_WTBL(L"settings3.ini"), RR_WTBL(L"settings4.ini")
};
std::mutex g_mutex;
std::wstring g_directory;
Status g_status{true, "Profiles not initialized."};
bool g_initialized = false;
unsigned int g_tempSequence = 0;

enum class Kind { Boolean, Integer, Number, Hotkey };
struct Field {
    std::string section;
    std::string key;
    Kind kind = Kind::Boolean;
    bool Config::* boolean = nullptr;
    int Config::* integer = nullptr;
    float Config::* number = nullptr;
    double minimum = 0.0;
    double maximum = 1.0;
};

// Section/key names live in the image XOR-encoded (rolling 0x5A ^ 13*i) and
// are decoded exactly once into owned strings by BuildFields() below, so no
// profile field name exists as a plaintext literal in .rdata. The format on
// disk is unchanged. Blob pair order must match BuildFields() call order.
constexpr uint8_t kFieldBlobEnc[] = {
0x32, 0x38, 0x34, 0x16, 0x0B, 0x62, 0x67, 0x01, 0x46, 0x40, 0xBF, 0xB2, 0xAA, 0x96, 0xA1, 0xFC,
        0xE4, 0xF2, 0xFB, 0xC8, 0x27, 0x4B, 0x2C, 0x1E, 0x16, 0x74, 0x6D, 0x7C, 0x45, 0x23, 0xA8, 0xA6,
        0x9D, 0x90, 0x8C, 0xF8, 0xC0, 0xD4, 0xD7, 0xCD, 0x3B, 0x3F, 0x33, 0x10, 0x1F, 0x13, 0x64, 0x56,
        0x5E, 0x4C, 0xB5, 0xB4, 0x8D, 0xEB, 0x97, 0xF0, 0xF4, 0xDA, 0xE9, 0xCB, 0x35, 0x2B, 0x13, 0x1B,
        0x51, 0x72, 0x79, 0x3D, 0x46, 0xB4, 0xA0, 0xAA, 0x97, 0x96, 0xEB, 0x95, 0xF4, 0xD6, 0xD8, 0x2C,
        0x38, 0x29, 0x31, 0x03, 0x7D, 0x63, 0x6B, 0x43, 0x69, 0xBA, 0xB1, 0xC5, 0x9E, 0x8C, 0xE8, 0xE2,
        0xDF, 0xCE, 0xD3, 0x5D, 0x3B, 0x15, 0x18, 0x0E, 0x73, 0x6B, 0x73, 0x50, 0x5F, 0xD3, 0xA4, 0x96,
        0x9E, 0x8C, 0xF5, 0xF4, 0xCD, 0xAB, 0xC5, 0x38, 0x2F, 0x34, 0x0D, 0x1C, 0x16, 0x62, 0x55, 0x44,
        0xDA, 0xB6, 0xA9, 0x90, 0x8C, 0xF4, 0xE0, 0xC4, 0xDC, 0xCE, 0x3A, 0x39, 0x23, 0x17, 0x6C, 0x78,
        0x63, 0x6A, 0x30, 0x4C, 0xB7, 0xA6, 0x96, 0x94, 0x93, 0xEA, 0xE1, 0xF7, 0xD3, 0xE8, 0x39, 0x30,
        0x7A, 0x16, 0x09, 0x70, 0x0E, 0x5A, 0x5D, 0x4C, 0x81, 0xA7, 0x97, 0x82, 0xA0, 0xFC, 0xFA, 0xB9,
        0xCB, 0xCE, 0x3D, 0x4D, 0x1F, 0x02, 0x09, 0x45, 0x67, 0x5E, 0x45, 0x66, 0xBE, 0xA6, 0x9F, 0x82,
        0x9A, 0xF6, 0xE9, 0xD0, 0xAE, 0x3A, 0x3D, 0x2C, 0x3B, 0x08, 0x76, 0x7A, 0x74, 0x56, 0x6F, 0xB0,
        0xBC, 0xAE, 0x9C, 0x84, 0xFF, 0xE5, 0xF7, 0xB1, 0xC3, 0x36, 0x25, 0x45, 0x17, 0x0A, 0x71, 0x40,
        0x5D, 0x59, 0x4F, 0xAF, 0xAB, 0xBF, 0x91, 0x80, 0xF6, 0x8F, 0xD9, 0xDC, 0xCB, 0x53, 0x2D, 0x10,
        0x07, 0x2E, 0x77, 0x63, 0x51, 0x59, 0x41, 0x93, 0xA7, 0x97, 0x81, 0x8B, 0xF2, 0xD4, 0xDD, 0xC5,
        0x36, 0x24, 0x40, 0x1C, 0x07, 0x76, 0x14, 0x60, 0x5B, 0x42, 0x95, 0xB4, 0xBE, 0xB7, 0x85, 0xEA,
        0xFE, 0xE6, 0xDE, 0xCE, 0x3B, 0x4B, 0x25, 0x18, 0x0F, 0x1F, 0x69, 0x6C, 0x5B, 0x61, 0xB3, 0xA7,
        0x9F, 0xF7, 0x81, 0xF4, 0xE3, 0xBB, 0xD5, 0xC8, 0x3F, 0x09, 0x17, 0x03, 0x36, 0x6B, 0x0C, 0x58,
        0x43, 0x4A, 0xD0, 0xAC, 0x97, 0x86, 0xB7, 0xFC, 0xED, 0xD0, 0xDC, 0xCD, 0x56, 0x22, 0x15, 0x04,
        0x1A, 0x79, 0x6F, 0x6F, 0x4B, 0xB8, 0xBB, 0xA8, 0x9E, 0xEF, 0xF9, 0xFC, 0xEB, 0xB3, 0xC2, 0x36,
        0x19, 0x37, 0x02, 0x08, 0x7F, 0x6F, 0x04, 0x50, 0x4B, 0xB2, 0xC8, 0xA6, 0x83, 0x90, 0xE8, 0xE6,
        0xD7, 0xF1, 0xCF, 0x2B, 0x0B, 0x15, 0x15, 0x03, 0x7E, 0x6A, 0x5C, 0x35, 0x47, 0xBA, 0xA1, 0xF9,
        0x89, 0x92, 0xE3, 0xF9, 0xD1, 0xC6, 0xE2, 0x3E, 0x34, 0x7F, 0x1B, 0x0C, 0x7A, 0x66, 0x52, 0x5D,
        0x85, 0xB6, 0xA9, 0x90, 0xEE, 0xE8, 0xFD, 0xED, 0xD7, 0xC1, 0x2C, 0x14, 0x2F, 0x1E, 0x29, 0x77,
        0x6B, 0x65, 0x5C, 0x48, 0xBA, 0xCB, 0xB7, 0x98, 0x8E, 0xFA, 0xE6, 0xF1, 0xE9, 0xC2, 0x35, 0x24,
        0x7A, 0x04, 0x09, 0x71, 0x6B, 0x55, 0x40, 0x60, 0xBB, 0xA2, 0xAD, 0x86, 0x83, 0xD5, 0xE3, 0xCF,
        0xAA, 0xD4, 0x39, 0x21, 0x1B, 0x05, 0x10, 0x4E, 0x63, 0x56, 0x45, 0x25, 0xA5, 0xAA, 0x90, 0x8C,
        0xF4, 0xE3, 0xC1, 0xD4, 0xC3, 0x0F, 0x31, 0x20, 0x1F, 0x2C, 0x70, 0x70, 0x65, 0x58, 0x2C, 0xAA,
        0xA3, 0xAB, 0x95, 0x83, 0xEA, 0xD4, 0xE5, 0xD8, 0xCF, 0x5F, 0x3B, 0x2C, 0x1A, 0x06, 0x72, 0x7D,
        0x7B, 0x5E, 0x4D, 0x94, 0xA9, 0x95, 0x9B, 0x93, 0xF7, 0xCC, 0xD1, 0xC3, 0xCF, 0x3F, 0x25, 0x18,
        0x04, 0x14, 0x10, 0x7E, 0x57, 0x47, 0x41, 0xBF, 0xB6, 0xA0, 0x89, 0x8C, 0xFB, 0x83, 0xCF, 0xC0,
        0x36, 0x32, 0x2E, 0x09, 0x2F, 0x72, 0x79, 0x48, 0x55, 0x41, 0xB7, 0xA7, 0xA3, 0xB7, 0x89, 0xF8,
        0xEE, 0x87, 0xC3, 0xC4, 0x32, 0x2E, 0x2A, 0x05, 0x3D, 0x7E, 0x61, 0x68, 0x36, 0x50, 0xB5, 0xA5,
        0x9F, 0x99, 0x94, 0xDC, 0xE7, 0xD6, 0xE7, 0xC9, 0x3D, 0x38, 0x3E, 0x1A, 0x10, 0x13, 0x7F, 0x50,
        0x46, 0x42, 0xBE, 0xB9, 0xA1, 0x8A, 0x8D, 0xFC, 0x82, 0xCC, 0xC1, 0xC9, 0x33, 0x2D, 0x08, 0x28,
        0x73, 0x7A, 0x49, 0x5A, 0x40, 0xB4, 0xA6, 0xA4, 0xB0, 0x8A, 0xF0, 0xFC, 0xE8, 0xD7, 0xFB, 0x38,
        0x26, 0x2B, 0x03, 0x6D, 0x6D, 0x62, 0x68, 0x54, 0x4C, 0xAB, 0x97, 0xA4, 0x9F, 0x8E, 0x9C, 0xFA,
        0xD3, 0xDB, 0xC5, 0x33, 0x3A, 0x3A, 0x1D, 0x0C, 0x50, 0x60, 0x56, 0x50, 0x26, 0xA0, 0xA5, 0x95,
        0x8F, 0x89, 0xE4, 0xD2, 0xDF, 0xC2, 0xC9, 0x51, 0x31, 0x16, 0x04, 0x00, 0x78, 0x77, 0x7D, 0x40,
        0xB7, 0x91, 0xAF, 0x8B, 0xBE, 0xE3, 0x94, 0xF2, 0xDB, 0xC3, 0x3D, 0x3B, 0x32, 0x2C, 0x0D, 0x70,
        0x67, 0x07, 0x43, 0x44, 0xB2, 0xAE, 0xAA, 0x85, 0xA3, 0xF6, 0xE5, 0xC8, 0xD7, 0xDB, 0x18, 0x20,
        0x09, 0x03, 0x01, 0x73, 0x6D, 0x5E, 0x34, 0x55, 0xBD, 0xA0, 0x94, 0x86, 0xE6, 0xFA, 0xE2, 0xCA,
        0xDE, 0xC6, 0x3E, 0x39, 0x32, 0x04, 0x0B, 0x65, 0x50, 0x5A, 0x5E, 0x40, 0xB7, 0xAF, 0xFC, 0x8C,
        0xE9, 0xE7, 0x80, 0xD8, 0xDD, 0x2B, 0x11, 0x2F, 0x13, 0x0D, 0x74, 0x70, 0x62, 0x33, 0x49, 0xAA,
        0xBA, 0xC7, 0x95, 0x9E, 0xEE, 0xD8, 0xEF, 0xD4, 0xCE, 0x3A, 0x3C, 0x2A, 0x18, 0x63, 0x79, 0x7A,
        0x4A, 0x37, 0x45, 0xAE, 0xBE, 0xA8, 0x99, 0x8E, 0xFD, 0xFB, 0xD0, 0xB5, 0xC3, 0x20, 0x3C, 0x79,
        0x0F, 0x14, 0x60, 0x4F, 0x51, 0x53, 0x41, 0xA2, 0xC2, 0x9A, 0x9B, 0x95, 0x96, 0xE6, 0xCF, 0xD9,
        0x19, 0x38, 0x32, 0x13, 0x0B, 0x69, 0x56, 0x6E, 0x4A, 0x2F, 0xBD, 0xA6, 0xB6, 0xF3, 0x89, 0xEA,
        0xFA, 0xCF, 0xD5, 0xCC, 0x32, 0x3F, 0x2C, 0x33, 0x03, 0x6D, 0x08, 0x60, 0x45, 0x53, 0xDC, 0xAC,
        0x89, 0x87, 0xA8, 0xF8, 0xEF, 0xDF, 0xF0, 0xCE, 0x26, 0x4F, 0x1D, 0x06, 0x16, 0x13, 0x69, 0x4A,
        0x5A, 0x74, 0xBE, 0xAC, 0x8E, 0x87, 0x8D, 0xFF, 0xE7, 0xCC, 0xA8, 0xC0, 0x25, 0x33, 0x7C, 0x0C,
        0x69, 0x67, 0x44, 0x54, 0x5D, 0xAF, 0xB5, 0xAF, 0x91, 0x8A, 0x98, 0xF0, 0xF5, 0xC3, 0xAC, 0x3C,
        0x39, 0x37, 0x22, 0x02, 0x72, 0x6E, 0x50, 0x50, 0x45, 0xDF, 0xAD, 0xB6, 0x86, 0xE3, 0xF9, 0xFA,
        0xCA, 0xFF, 0xC9, 0x39, 0x2B, 0x2F, 0x11, 0x00, 0x7F, 0x62, 0x59, 0x41, 0x43, 0xA0, 0xCC, 0x9C,
        0x99, 0x97, 0x90, 0xE9, 0xCC, 0xCA, 0xD3, 0x12, 0x30, 0x10, 0x1B, 0x16, 0x7E, 0x62, 0x55, 0x5B,
        0xDA, 0xB2, 0xB3, 0x8D, 0xEE, 0xFE, 0xE7, 0xF1, 0xE5, 0xCA, 0x39, 0x25, 0x29, 0x1D, 0x22, 0x78,
        0x67, 0x62, 0x30, 0x48, 0xAD, 0xBB, 0xC4, 0x94, 0x91, 0xEF, 0xDF, 0xE0, 0xD7, 0xD3, 0x33, 0x27,
        0x33, 0x14, 0x0F, 0x73, 0x0E, 0x5E, 0x47, 0x51, 0xD2, 0xAA, 0x8B, 0x85, 0xB1, 0xF6, 0xED, 0xC9,
        0xC5, 0xC9, 0x04, 0x24, 0x1B, 0x19, 0x64, 0x74, 0x71, 0x4F, 0x28, 0x40, 0xA5, 0xB3, 0xB3, 0x9C,
        0xEE, 0xFB, 0xE9, 0xD3, 0xCB, 0x5B, 0x31, 0x32, 0x02, 0x6F, 0x7D, 0x66, 0x76, 0x77, 0x49, 0xBA,
        0xA6, 0xB2, 0x84, 0x99, 0xFB, 0xF9, 0x84, 0xD4, 0xD1, 0x2F, 0x48, 0x20, 0x05, 0x13, 0x54, 0x6C,
        0x5B, 0x5B, 0x54, 0xB5, 0x80, 0x8E, 0x99, 0x83, 0xF7, 0xFD, 0xCB, 0xB5, 0xC3, 0x20, 0x3C, 0x79,
        0x0F, 0x14, 0x60, 0x45, 0x57, 0x4F, 0x41, 0x95, 0xA7, 0x9E, 0x8C, 0xE5, 0xF3, 0xF0, 0xCC, 0xA9,
        0x3F, 0x24, 0x30, 0x30, 0x0F, 0x63, 0x50, 0x68, 0x41, 0x5B, 0xB9, 0xBB, 0xA5, 0x96, 0xEC, 0xFC,
        0xF9, 0xF7, 0xB0, 0xC8, 0x2D, 0x3B, 0x08, 0x18, 0x0C, 0x7A, 0x5C, 0x6D, 0x5F, 0x40, 0xB7, 0xA7,
        0x9F, 0x84, 0x93, 0x9D, 0xEB, 0xC8, 0xC4, 0xA1, 0x37, 0x3C, 0x08, 0x21, 0x03, 0x6B, 0x78, 0x6A,
        0x49, 0x46, 0xBC, 0xA8, 0xFE, 0x8E, 0x97, 0xE1, 0x82, 0xDA, 0xDB, 0xD5, 0x15, 0x36, 0x0F, 0x1D,
        0x75, 0x7A, 0x43, 0x52, 0x42, 0xB4, 0xA6, 0xB2, 0xF2, 0x8A, 0xEB, 0xE5, 0x86, 0xD6, 0xDF, 0x29,
        0x08, 0x28, 0x08, 0x39, 0x76, 0x62, 0x67, 0x5A, 0x4C, 0xBA, 0xBB, 0xB6, 0xF6, 0x86, 0xEF, 0xF9,
        0xBA, 0xD2, 0xD3, 0x2D, 0x19, 0x1E, 0x15, 0x11, 0x7D, 0x61, 0x6B, 0x56, 0x47, 0xBF, 0xA9, 0xF9,
        0x8F, 0x94, 0xE0, 0x8D, 0xDB, 0xD8, 0xD4, 0x02, 0x29, 0x1A, 0x04, 0x00, 0x62, 0x6C, 0x52, 0x66,
        0xAA, 0xB6, 0xA3, 0x94, 0x9A, 0xE2, 0x94, 0xE4, 0xC1, 0xDF, 0x58, 0x30, 0x35, 0x03, 0x20, 0x78,
        0x68, 0x62, 0x5C, 0x62, 0xAE, 0xAA, 0xA7, 0x98, 0x96, 0xE6, 0x88, 0xE0, 0xC5, 0xD3, 0x5C, 0x2C,
        0x09, 0x07, 0x2E, 0x78, 0x7B, 0x4F, 0x46, 0x40, 0xBE, 0x87, 0x8D, 0x90, 0xE6, 0xF6, 0xFF, 0xC9,
        0xAA, 0xC2, 0x23, 0x3D, 0x3F, 0x07, 0x08, 0x68, 0x4A, 0x4A, 0x4D, 0x25, 0xB3, 0xB0, 0x8C, 0xE9,
        0xFF, 0xE4, 0xF0, 0xED, 0xC1, 0x37, 0x3D, 0x22, 0x17, 0x27, 0x6D, 0x70, 0x06, 0x56, 0x5F, 0xA9,
        0xCA, 0xA2, 0x83, 0x9D, 0xDD, 0xF9, 0xED, 0xDC, 0xCB, 0x31, 0x29, 0x29, 0x3E, 0x16, 0x79, 0x09,
        0x57, 0x58, 0x56, 0xB8, 0xA3, 0x9E, 0x9A, 0x95, 0x92, 0xE1, 0xD7, 0xD6, 0xCA, 0x3A, 0x3C, 0x3C,
        0x04, 0x06, 0x72, 0x61, 0x5B, 0x4F, 0x24, 0xBC, 0xAD, 0x89, 0x8D, 0x88, 0xF3, 0xED, 0xC8, 0xA9,
        0x34, 0x38, 0x23, 0x11, 0x07, 0x6B, 0x40, 0x69, 0x40, 0x40, 0xAD, 0xB2, 0xAE, 0xA4, 0x8D, 0xF5,
        0xE6, 0xF4, 0xB0, 0xC0, 0x31, 0x3D, 0x21, 0x1C, 0x07, 0x71, 0x7C, 0x05, 0x58, 0x4C, 0xBF, 0xA5,
        0x93, 0x87, 0xB4, 0xF5, 0xFC, 0xD4, 0xC1, 0xC6, 0x3A, 0x0B, 0x17, 0x1A, 0x14, 0x60, 0x0C, 0x54,
        0x45, 0x51, 0xB5, 0xA0, 0x9B, 0x85, 0x90, 0x91, 0xE6, 0xD6, 0xDB, 0xC4, 0x34, 0x2F, 0x19, 0x3D,
        0x68, 0x7E, 0x67, 0x5A, 0x4B, 0xA9, 0x97, 0xAE, 0x9C, 0x9B, 0xF9, 0xF6, 0xF2, 0xC0, 0xAC, 0x34,
        0x25, 0x31, 0x15, 0x00, 0x7B, 0x65, 0x70, 0x31, 0x4C, 0xB0, 0xAB, 0xA9, 0x9F, 0x93, 0xDA, 0xE5,
        0xC3, 0xFA, 0xCF, 0x39, 0x2B, 0x7B, 0x19, 0x0E, 0x64, 0x6A, 0x55, 0x50, 0x48, 0xA7, 0xCC, 0x8A,
        0x9F, 0x97, 0xE0, 0xFF, 0xDB, 0xD8, 0xD7, 0x03, 0x27, 0x1C, 0x07, 0x0B, 0x75, 0x6A, 0x50, 0x40,
        0xBB, 0xA3, 0xA9, 0x92, 0x80, 0x9B, 0xF9, 0xEE, 0xC4, 0xCA, 0x35, 0x30, 0x28, 0x07, 0x6C, 0x6A,
        0x7F, 0x77, 0x40, 0x5F, 0xBB, 0xB8, 0xB7, 0xA1, 0x8D, 0xEC, 0xE1, 0xF1, 0xDF, 0xCC, 0x32, 0x06,
        0x1C, 0x11, 0x13, 0x78, 0x7A, 0x77, 0x51, 0x53, 0xA2, 0xCF, 0x95, 0x9A, 0x90, 0xF6, 0xE1, 0xDC,
        0xC4, 0xD3, 0x50, 0x37, 0x1B, 0x19, 0x0B, 0x56, 0x70, 0x5E, 0x5E, 0x4C, 0xA2, 0xBA, 0xB5, 0x87,
        0xD4, 0xF8, 0xE3, 0xD1, 0xC7, 0x2B, 0x54, 0x2C, 0x1D, 0x19, 0x7D, 0x78, 0x63, 0x5D, 0x58, 0xD9,
        0xA4, 0xA8, 0x93, 0x81, 0xF7, 0xFB, 0xD7, 0xD4, 0xD0, 0x29, 0x2D, 0x37, 0x25, 0x1A, 0x72, 0x6A,
        0x3A, 0x5A, 0x4F, 0xAB, 0xAB, 0x96, 0x91, 0x8F, 0xE6, 0x8F, 0xD6, 0xDA, 0xC5, 0x3F, 0x25, 0x09,
        0x39, 0x1E, 0x7E, 0x6E, 0x71, 0x45, 0x60, 0xB8, 0xB1, 0x9E, 0x8A, 0x89, 0xF3, 0x83, 0xD1, 0xC6,
        0x2C, 0x32, 0x2D, 0x18, 0x00, 0x6F, 0x14, 0x6D, 0x5D, 0x4C, 0xB9, 0xB9, 0x95, 0x92, 0x8A, 0xFC,
        0xCE, 0xE8, 0xDF, 0xDF, 0x0E, 0x39, 0x21, 0x07, 0x0B, 0x7A, 0x7F, 0x05, 0x5B, 0x4C, 0xAA, 0xAC,
        0x97, 0x92, 0x8E, 0xE9, 0x8E, 0xDD, 0xD8, 0xD8, 0x01, 0x3F, 0x1D, 0x10, 0x02, 0x13, 0x61, 0x56,
        0x5C, 0x42, 0xBD, 0xA8, 0x90, 0x9F, 0xE4, 0xF7, 0xE3, 0xCC, 0xDC, 0xE8, 0x23, 0x2F, 0x08, 0x00,
        0x6A, 0x7B, 0x69, 0x58, 0x5C, 0xDB, 0xA1, 0xA8, 0xF2, 0x9C, 0xF0, 0xFA, 0xF1, 0xFB, 0xD9, 0x3D,
        0x1D, 0x26, 0x04, 0x08, 0x6C, 0x66, 0x65, 0x43, 0x49, 0xDF, 0xBD, 0xAC, 0xF6, 0x96, 0xF5, 0xDD,
        0xD2, 0xD2, 0xCD, 0x38, 0x4E, 0x0E, 0x1D, 0x61, 0x67, 0x66, 0x79, 0x56, 0x45, 0xB6, 0xA2, 0x8D,
        0xBA, 0x95, 0xF5, 0xFE, 0xDB, 0xDF, 0xA4, 0x24, 0x2B, 0x7F, 0x1D, 0x0C, 0x57, 0x60, 0x5F, 0x4C,
        0xB4, 0xA3, 0x88, 0x88, 0x8B, 0x9B, 0xE1, 0xE8, 0xB2, 0xDA, 0x31, 0x14, 0x25, 0x10, 0x09, 0x77,
        0x7E, 0x54, 0x51, 0x59, 0xAB, 0xB9, 0xA5, 0x85, 0x8B, 0xF0, 0xE6, 0x85, 0xC3, 0xCA, 0x5C, 0x3C,
        0x13, 0x36, 0x03, 0x7E, 0x6B, 0x55, 0x40, 0x77, 0xB3, 0xA3, 0x8D, 0x90, 0xE6, 0xE6, 0xE5, 0xB9,
        0xDF, 0xCE, 0x1F, 0x3D, 0x1F, 0x08, 0x0D, 0x65, 0x7B, 0x3F, 0x5D, 0x4C, 0xD6, 0xB6, 0x95, 0xBA,
        0xF9, 0xF6, 0xEC, 0xD8, 0xAE, 0x2E, 0x3D, 0x41, 0x07, 0x06, 0x5B, 0x7A, 0x74, 0x5D, 0x49, 0xAB,
        0x98, 0xA6, 0x94, 0x84, 0xEB, 0xF8, 0x84
};

std::vector<Field> BuildFields() {
    std::string raw;
    raw.resize(sizeof(kFieldBlobEnc));
    for (size_t i = 0; i < sizeof(kFieldBlobEnc); ++i)
        raw[i] = static_cast<char>(kFieldBlobEnc[i] ^ 0x5A ^ static_cast<uint8_t>((i * 13) & 0xFF));
    std::vector<std::string> parts;
    for (size_t pos = 0; pos < raw.size();) {
        const size_t sep = raw.find(char(0), pos);
        if (sep == std::string::npos) break;
        parts.push_back(raw.substr(pos, sep - pos));
        pos = sep + 1;
    }
    SecureZeroMemory(raw.data(), raw.size());
    std::vector<Field> fields;
    fields.reserve(parts.size() / 2);
    size_t idx = 0;
    const auto nextPair = [&]() {
        Field field;
        field.section = parts[idx++];
        field.key = parts[idx++];
        return field;
    };
    const auto addBool = [&](bool Config::* member) {
        Field field = nextPair();
        field.kind = Kind::Boolean;
        field.boolean = member;
        fields.push_back(std::move(field));
    };
    const auto addInt = [&](int Config::* member, double lo, double hi) {
        Field field = nextPair();
        field.kind = Kind::Integer;
        field.integer = member;
        field.minimum = lo;
        field.maximum = hi;
        fields.push_back(std::move(field));
    };
    const auto addFloat = [&](float Config::* member, double lo, double hi) {
        Field field = nextPair();
        field.kind = Kind::Number;
        field.number = member;
        field.minimum = lo;
        field.maximum = hi;
        fields.push_back(std::move(field));
    };
    const auto addHotkey = [&](int Config::* member) {
        Field field = nextPair();
        field.kind = Kind::Hotkey;
        field.integer = member;
        field.minimum = 1.0;
        field.maximum = 254.0;
        fields.push_back(std::move(field));
    };

    addHotkey(&Config::toggleMenuKey); addHotkey(&Config::toggleNoclipKey);
    addHotkey(&Config::saveAnchorKey); addHotkey(&Config::returnAnchorKey);
    addHotkey(&Config::unloadKey); addHotkey(&Config::aimKey);

    addBool(&Config::aimbotEnabled); addBool(&Config::aimRequireKey);
    addBool(&Config::aimShowFov); addBool(&Config::aimTeamCheck);
    addBool(&Config::aimIgnoreCivilians); addBool(&Config::aimIgnoreDead);
    addBool(&Config::aimIgnoreBehindWalls);
    addFloat(&Config::aimMaxDistance, 10, 500); addInt(&Config::aimBone, 0, 2);
    addFloat(&Config::aimFovPx, 30, 1200); addFloat(&Config::aimSmooth, 1, 20);
    addBool(&Config::noRecoil); addBool(&Config::noSpread);
    fields.push_back(Field{RR_S("weapon").c_str(), RR_S("rapidFire").c_str(), Kind::Boolean, &Config::rapidFire});
    addBool(&Config::customFovEnabled); addFloat(&Config::customFov, 60, 120);

    addBool(&Config::silentAimEnabled); addBool(&Config::silentAimUseFov);
    addBool(&Config::silentAimTeamCheck); addBool(&Config::silentAimIgnoreCivilians);
    addBool(&Config::silentAimIgnoreDead); addBool(&Config::silentAimShowFov);
    addBool(&Config::silentAimIgnoreBehindWalls);
    addInt(&Config::silentAimBone, 0, 2);
    addFloat(&Config::silentAimFovPx, 30, 800);
    addFloat(&Config::silentAimMaxDistance, 30, 500);

    addBool(&Config::instantLootReveal);
    fields.push_back(Field{RR_S("tools").c_str(), RR_S("revealShowItemValue").c_str(), Kind::Boolean, &Config::revealShowItemValue});
    fields.push_back(Field{RR_S("tools").c_str(), RR_S("characterModelSpin").c_str(), Kind::Boolean, &Config::characterModelSpin});
    fields.push_back({RR_S("tools").c_str(), RR_S("characterModelSpinSpeed").c_str(), Kind::Number, nullptr, nullptr, &Config::characterModelSpinSpeed, 0.1, 5.0});
    fields.push_back({RR_S("appearance").c_str(), RR_S("characterModel").c_str(), Kind::Integer, nullptr, &Config::characterModel, nullptr, 0, 2});
    {
        const auto scSec = RR_S("skinchanger");
        fields.push_back({scSec.c_str(), RR_S("enabled").c_str(), Kind::Boolean, &Config::skinChangerEnabled});
        fields.push_back({scSec.c_str(), RR_S("maskIndex").c_str(), Kind::Integer, nullptr, &Config::skinMaskIndex, nullptr, -1, 1024});
        fields.push_back({scSec.c_str(), RR_S("bodyIndex").c_str(), Kind::Integer, nullptr, &Config::skinBodyIndex, nullptr, -1, 1024});
        fields.push_back({scSec.c_str(), RR_S("fBodyIndex").c_str(), Kind::Integer, nullptr, &Config::skinFBodyIndex, nullptr, -1, 1024});
        fields.push_back({scSec.c_str(), RR_S("bagIndex").c_str(), Kind::Integer, nullptr, &Config::skinBagIndex, nullptr, -1, 1024});
        fields.push_back({scSec.c_str(), RR_S("forceShowMask").c_str(), Kind::Boolean, &Config::skinForceShowMask});
        fields.push_back({scSec.c_str(), RR_S("forceShowBag").c_str(), Kind::Boolean, &Config::skinForceShowBag});
        fields.push_back({scSec.c_str(), RR_S("pairCostumes").c_str(), Kind::Boolean, &Config::skinPairCostumes});
    }

    addBool(&Config::espEnabled); addBool(&Config::espSkeleton);
    addBool(&Config::espSmooth); addBool(&Config::espBoxes);
    addBool(&Config::espCornerBox); addBool(&Config::espHealthBar);
    {
        // Keep this pair out of the plaintext .rdata string table while
        // preserving the on-disk [esp] espArmorBar profile format.
        constexpr uint8_t secEnc[] = {'e' ^ 0x5A, 's' ^ 0x5A, 'p' ^ 0x5A};
        constexpr uint8_t keyEnc[] = {
            'e' ^ 0x5A, 's' ^ 0x5A, 'p' ^ 0x5A, 'A' ^ 0x5A, 'r' ^ 0x5A, 'm' ^ 0x5A,
            'o' ^ 0x5A, 'r' ^ 0x5A, 'B' ^ 0x5A, 'a' ^ 0x5A, 'r' ^ 0x5A
        };
        char sec[sizeof(secEnc) + 1]{};
        char key[sizeof(keyEnc) + 1]{};
        for (size_t i = 0; i < sizeof(secEnc); ++i) sec[i] = static_cast<char>(secEnc[i] ^ 0x5A);
        for (size_t i = 0; i < sizeof(keyEnc); ++i) key[i] = static_cast<char>(keyEnc[i] ^ 0x5A);
        fields.push_back(Field{sec, key, Kind::Boolean, &Config::espArmorBar});
    }
    addBool(&Config::espHeadDot); addBool(&Config::espSnaplines);
    addBool(&Config::espDistance); addBool(&Config::espRoleTag);
    addBool(&Config::espHideTeammates); addBool(&Config::drawCrosshair);
    addBool(&Config::espWeaponName); addBool(&Config::espWeaponIcon);
    addBool(&Config::espWeaponTier); addBool(&Config::espOutline);
    addBool(&Config::espDeclutter); addBool(&Config::espHealthNumbers);
    addBool(&Config::espHideDead);
    addFloat(&Config::espMaxDistance, 30, kEspDistanceLimitM);
    addFloat(&Config::espLineThickness, 0.5, 5); addFloat(&Config::espTextScale, 0.5, 1.5);
    addBool(&Config::espCustomColors);
    addFloat(&Config::espBoxThickness, 0.5, 3); addFloat(&Config::espWeaponScale, 0.5, 1.5);
    addFloat(&Config::espSkeletonOpacity, 0.1, 1); addFloat(&Config::espLabelOpacity, 0, 1);
    addFloat(&Config::espNeutralHue, 0, 360); addFloat(&Config::espAllyHue, 0, 360);
    addFloat(&Config::espPoliceHue, 0, 360); addFloat(&Config::espCriminalHue, 0, 360);

    addBool(&Config::noclipEnabled); addBool(&Config::noclipThroughWalls);
    addBool(&Config::noclipThroughDoors); addBool(&Config::disableTriggerContacts);
    addBool(&Config::noclipFlyMode); addBool(&Config::suppressReconciliation);
    addBool(&Config::suppressPositionOffsetLerp); addBool(&Config::zeroGravityInNoclip);
    addBool(&Config::noclipServerSync); addBool(&Config::noclipSyncOnDisable);
    addBool(&Config::localSafeDoorPreview);
    addFloat(&Config::flySpeed, 2, 60); addFloat(&Config::fastMultiplier, 1, 5);

    addBool(&Config::showHudWatermark);
    addInt(&Config::uiTheme, 0, 2); addInt(&Config::uiAccentPreset, 0, 5);
    addFloat(&Config::uiAccentHue, 0, 360); addFloat(&Config::uiAccentSaturation, 0, 1);
    addFloat(&Config::uiAccentValue, 0, 1); addFloat(&Config::uiOpacity, 0.4, 1);
    addFloat(&Config::uiScale, 0.7, 1.6); addFloat(&Config::uiCornerRadius, 0, 20);
    fields.push_back({RR_S("tracers").c_str(), RR_S("enabled").c_str(), Kind::Boolean, &Config::tracerEnabled});
    fields.push_back({RR_S("tracers").c_str(), RR_S("repeat").c_str(), Kind::Boolean, &Config::tracerRepeat});
    fields.push_back({RR_S("tracers").c_str(), RR_S("colorMode").c_str(), Kind::Integer, nullptr, &Config::tracerColorMode, nullptr, 0, 2});
    fields.push_back({RR_S("tracers").c_str(), RR_S("origin").c_str(), Kind::Integer, nullptr, &Config::tracerOrigin, nullptr, 0, 2});
    const auto tracerNumber = [&](const char* key, float Config::* member, double low, double high) {
        fields.push_back({RR_S("tracers").c_str(), key, Kind::Number, nullptr, nullptr, member, low, high});
    };
    tracerNumber(RR_S("hue"), &Config::tracerHue, 0, 360);
    tracerNumber(RR_S("colorSpeed"), &Config::tracerColorSpeed, 0, 3);
    tracerNumber(RR_S("width"), &Config::tracerWidth, 1, 8);
    tracerNumber(RR_S("lifetimeMs"), &Config::tracerLifetimeMs, 150, 2000);
    tracerNumber(RR_S("glow"), &Config::tracerGlow, 0, 100);
    tracerNumber(RR_S("intervalMs"), &Config::tracerIntervalMs, 60, 600);
    fields.push_back({RR_S("esp").c_str(), RR_S("inventoryValue").c_str(), Kind::Boolean, &Config::espInventoryValue});
    {
        const auto wSec = RR_S("world");
        fields.push_back({wSec.c_str(), RR_S("espItems").c_str(), Kind::Boolean, &Config::espItems});
        fields.push_back({wSec.c_str(), RR_S("espItemIcons").c_str(), Kind::Boolean, &Config::espItemIcons});
        fields.push_back({wSec.c_str(), RR_S("espItemMinValue").c_str(), Kind::Number, nullptr, nullptr, &Config::espItemMinValue, 0, 50000});
        fields.push_back({wSec.c_str(), RR_S("espCargo").c_str(), Kind::Boolean, &Config::espCargo});
        fields.push_back({wSec.c_str(), RR_S("espCargoIcons").c_str(), Kind::Boolean, &Config::espCargoIcons});
        fields.push_back({wSec.c_str(), RR_S("espCargoShowEventSpawns").c_str(), Kind::Boolean, &Config::espCargoShowEventSpawns});
        fields.push_back({wSec.c_str(), RR_S("espCargoFilterMask0").c_str(), Kind::Integer, nullptr, &Config::espCargoFilterMask0, nullptr, 0, 0x3FFFFFFF});
        fields.push_back({wSec.c_str(), RR_S("espCargoFilterMask1").c_str(), Kind::Integer, nullptr, &Config::espCargoFilterMask1, nullptr, 0, 0x3FFFFFFF});
        fields.push_back({wSec.c_str(), RR_S("espCargoFilterMask2").c_str(), Kind::Integer, nullptr, &Config::espCargoFilterMask2, nullptr, 0, 0x3FFFFFFF});
        fields.push_back({wSec.c_str(), RR_S("espBases").c_str(), Kind::Boolean, &Config::espBases});
        fields.push_back({wSec.c_str(), RR_S("espBasesHideEmpty").c_str(), Kind::Boolean, &Config::espBasesHideEmpty});
        fields.push_back({wSec.c_str(), RR_S("espWorldMaxDistance").c_str(), Kind::Number, nullptr, nullptr, &Config::espWorldMaxDistance, 50, kEspDistanceLimitM});
        fields.push_back({wSec.c_str(), RR_S("espBaseMaxDistance").c_str(), Kind::Number, nullptr, nullptr, &Config::espBaseMaxDistance, 100, kEspDistanceLimitM});
    }
    return fields;
}

// Plain function-local static: this image is manually mapped (no TLS init
// guard), and the target compile line already disables thread-safe statics.
const std::vector<Field>& Fields() {
    static const std::vector<Field> fields = BuildFields();
    return fields;
}

bool Report(bool success, const std::string& message) {
    g_status = {success, message};
    return success;
}

bool Win32Error(const char* operation, int slot, DWORD error) {
    char message[192]{};
    std::snprintf(message, sizeof(message), "%s %s failed (Win32 %lu).", operation,
        slot >= 0 && slot < kSlotCount ? kSlotNames[slot] : "profile", static_cast<unsigned long>(error));
    return Report(false, message);
}

bool ValidSlot(int slot) {
    return slot >= 0 && slot < kSlotCount;
}

bool ResolveDirectory() {
    if (!g_directory.empty()) return true;
    std::array<wchar_t, 32768> local{};
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", local.data(), static_cast<DWORD>(local.size()));
    if (length == 0 || length >= local.size())
        return Report(false, "Profile directory unavailable: LOCALAPPDATA is missing or too long.");
    // Folder names assembled from char arrays: no wide plaintext literals
    // in the mapped image, and a bland on-disk name under LOCALAPPDATA.
    wchar_t cacheDir[] = {'S', 'y', 's', 'C', 'a', 'c', 'h', 'e', 0};
    wchar_t profilesDir[] = {'p', 'r', 'o', 'f', 'i', 'l', 'e', 's', 0};
    g_directory = (std::filesystem::path(local.data()) / cacheDir / profilesDir).wstring();
    return true;
}

std::wstring ProfilePath(int slot) {
    if (!ValidSlot(slot) || !ResolveDirectory()) return std::wstring{};
    const auto fileName = kSlotFilesEnc[slot].Dec();
    return (std::filesystem::path(g_directory) / fileName.c_str()).wstring();
}

std::string_view Trim(std::string_view value) {
    constexpr std::string_view space = " \t\r\n";
    const auto begin = value.find_first_not_of(space);
    if (begin == std::string_view::npos) return {};
    const auto end = value.find_last_not_of(space);
    return value.substr(begin, end - begin + 1);
}

bool Equal(std::string_view first, std::string_view second) {
    if (first.size() != second.size()) return false;
    for (size_t i = 0; i < first.size(); ++i) {
        const auto lower = [](unsigned char ch) {
            return ch >= 'A' && ch <= 'Z' ? static_cast<unsigned char>(ch + ('a' - 'A')) : ch;
        };
        if (lower(static_cast<unsigned char>(first[i])) != lower(static_cast<unsigned char>(second[i]))) return false;
    }
    return true;
}

bool ValidHotkey(int key) {
    return key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON ||
        key == VK_XBUTTON1 || key == VK_XBUTTON2 || key == VK_BACK || key == VK_TAB ||
        key == VK_CLEAR || key == VK_RETURN || (key >= VK_SHIFT && key <= VK_CAPITAL) ||
        key == VK_ESCAPE || (key >= VK_SPACE && key <= VK_DOWN) ||
        (key >= VK_SNAPSHOT && key <= VK_DELETE) || (key >= '0' && key <= '9') ||
        (key >= 'A' && key <= 'Z') || (key >= VK_LWIN && key <= VK_APPS) ||
        (key >= VK_NUMPAD0 && key <= VK_DIVIDE) || (key >= VK_F1 && key <= VK_F24) ||
        key == VK_NUMLOCK || key == VK_SCROLL || (key >= VK_LSHIFT && key <= VK_LAUNCH_APP2) ||
        (key >= VK_OEM_1 && key <= VK_OEM_3) || (key >= VK_OEM_4 && key <= VK_OEM_8) ||
        key == VK_OEM_102;
}

bool ValidValue(const Field& field, const Config& config) {
    if (field.kind == Kind::Boolean) return true;
    if (field.number) {
        const float value = config.*field.number;
        return std::isfinite(value) && value >= static_cast<float>(field.minimum) &&
            value <= static_cast<float>(field.maximum);
    }
    const int integer = config.*field.integer;
    const bool keyboardOnly = field.integer == &Config::toggleMenuKey || field.integer == &Config::unloadKey;
    const double value = static_cast<double>(integer);
    return std::isfinite(value) && value >= field.minimum && value <= field.maximum &&
        (field.kind != Kind::Hotkey || (ValidHotkey(integer) && (!keyboardOnly || integer > VK_XBUTTON2)));
}

void CopyWhitelisted(Config& destination, const Config& source) {
    for (const auto& field : Fields()) {
        if (field.boolean) destination.*field.boolean = source.*field.boolean;
        else if (field.integer) destination.*field.integer = source.*field.integer;
        else destination.*field.number = source.*field.number;
    }
}

bool ParseValue(const Field& field, std::string_view text, Config& config) {
    text = Trim(text);
    if (field.kind == Kind::Boolean) {
        if (Equal(text, "true") || text == "1") config.*field.boolean = true;
        else if (Equal(text, "false") || text == "0") config.*field.boolean = false;
        else return false;
    } else if (field.number) {
        float value = 0.0f;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, std::chars_format::general);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
        config.*field.number = value;
    } else {
        int value = 0;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 10);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
        config.*field.integer = value;
    }
    return ValidValue(field, config);
}

bool Parse(std::string_view text, Config& config, std::string& error) {
    if (text.empty() || text.find('\0') != std::string_view::npos) {
        error = "empty profile or embedded NUL";
        return false;
    }
    if (text.size() >= 3 && text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    std::vector<char> seen(Fields().size(), 0);
    bool versionSeen = false;
    std::string section;
    size_t lines = 0;
    while (!text.empty()) {
        if (++lines > kMaxLines) { error = "too many lines"; return false; }
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        if (line.size() > kMaxLineBytes) { error = "line exceeds size limit"; return false; }
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        line = Trim(line);
        if (line.empty() || line.front() == ';' || line.front() == '#') continue;
        if (line.front() == '[') {
            if (line.back() != ']' || line.size() < 3 || line.find(']') != line.size() - 1) {
                error = "malformed section"; return false;
            }
            section.assign(Trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string_view::npos || Trim(line.substr(0, equals)).empty()) {
            error = "malformed assignment"; return false;
        }
        const auto key = Trim(line.substr(0, equals));
        const auto value = Trim(line.substr(equals + 1));
        if (Equal(section, "profile") && Equal(key, "version")) {
            if (versionSeen || value != "1") { error = "unsupported or duplicate profile version"; return false; }
            versionSeen = true;
            continue;
        }
        const auto& fields = Fields();
        for (size_t i = 0; i < fields.size(); ++i) {
            const auto& field = fields[i];
            if (!Equal(section, field.section) || !Equal(key, field.key)) continue;
            if (seen[i] || !ParseValue(field, value, config)) {
                error = std::string("invalid or duplicate ") + field.section + "." + field.key;
                return false;
            }
            seen[i] = true;
            break;
        }
    }
    if (!versionSeen) { error = "missing profile version"; return false; }
    return true;
}

bool Serialize(const Config& config, std::string& text) {
    text = "; saved profile. Unknown fields are ignored.\r\n[profile]\r\nversion=1\r\n";
    std::string section;
    bool haveSection = false;
    for (const auto& field : Fields()) {
        if (!ValidValue(field, config))
            return Report(false, std::string("Save rejected invalid ") + field.section + "." + field.key + ".");
        if (!haveSection || section != field.section) {
            text += std::string("\r\n[") + field.section + "]\r\n";
            section = field.section;
            haveSection = true;
        }
        char value[64]{};
        if (field.boolean) std::snprintf(value, sizeof(value), "%d", config.*field.boolean ? 1 : 0);
        else if (field.integer) std::snprintf(value, sizeof(value), "%d", config.*field.integer);
        else {
            const auto result = std::to_chars(value, value + sizeof(value), config.*field.number,
                std::chars_format::general, 9);
            if (result.ec != std::errc{}) return Report(false, "Save failed to encode a numeric setting.");
            *result.ptr = '\0';
        }
        text += std::string(field.key) + "=" + value + "\r\n";
    }
    return text.size() <= kMaxProfileBytes;
}

bool ReadFileText(const std::wstring& path, int slot, std::string& text) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return Win32Error("Load", slot, GetLastError());
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size)) {
        const DWORD error = GetLastError(); CloseHandle(file);
        return Win32Error("Read", slot, error);
    }
    if (size.QuadPart <= 0 || size.QuadPart > static_cast<LONGLONG>(kMaxProfileBytes)) {
        CloseHandle(file);
        return Report(false, "Load rejected an empty or oversized profile.");
    }
    text.resize(static_cast<size_t>(size.QuadPart));
    DWORD received = 0;
    const bool read = ReadFile(file, text.data(), static_cast<DWORD>(text.size()), &received, nullptr) != FALSE;
    const DWORD error = read ? ERROR_HANDLE_EOF : GetLastError();
    CloseHandle(file);
    return read && received == text.size() ? true : Win32Error("Read", slot, error);
}

bool LoadLocked(int slot) {
    if (!ValidSlot(slot)) return Report(false, "Profile slot must be Default, Profile1, Profile2 or Profile3.");
    const auto path = ProfilePath(slot);
    if (path.empty()) return false;
    std::string text;
    if (!ReadFileText(path, slot, text)) return false;
    Config candidate = g_cfg;
    CopyWhitelisted(candidate, Config{});
    std::string error;
    if (!Parse(text, candidate, error))
        return Report(false, std::string("Load ") + kSlotNames[slot] + " rejected: " + error + ".");
    CopyWhitelisted(g_cfg, candidate);
    return Report(true, std::string("Loaded ") + kSlotNames[slot] + ".");
}

} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initialized) return true;
    const auto path = ProfilePath(0);
    if (path.empty()) return false;
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
            return Win32Error("Initialize", 0, error);
        g_initialized = true;
        return Report(true, "No Default profile saved yet.");
    }
    if (attributes & FILE_ATTRIBUTE_DIRECTORY) return Report(false, "Default profile is a directory.");
    if (!LoadLocked(0)) return false;
    g_initialized = true;
    return true;
}

bool Save(int slot) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!ValidSlot(slot)) return Report(false, "Profile slot must be Default, Profile1, Profile2 or Profile3.");
    const auto path = ProfilePath(slot);
    if (path.empty()) return false;
    std::string text;
    if (!Serialize(g_cfg, text)) return false;
    std::error_code directoryError;
    std::filesystem::create_directories(std::filesystem::path(g_directory), directoryError);
    if (directoryError) return Report(false, "Save failed to create the profile directory.");

    HANDLE file = INVALID_HANDLE_VALUE;
    std::wstring temporary;
    for (int attempt = 0; attempt < 8; ++attempt) {
        temporary = path + L".tmp~" + std::to_wstring(++g_tempSequence) + L".dat";
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) break;
        if (GetLastError() != ERROR_FILE_EXISTS) return Win32Error("Save", slot, GetLastError());
    }
    if (file == INVALID_HANDLE_VALUE) return Win32Error("Save", slot, ERROR_FILE_EXISTS);
    DWORD written = 0;
    bool complete = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) != FALSE;
    DWORD error = complete ? ERROR_WRITE_FAULT : GetLastError();
    complete = complete && written == text.size();
    if (complete && !FlushFileBuffers(file)) { complete = false; error = GetLastError(); }
    if (!CloseHandle(file) && complete) { complete = false; error = GetLastError(); }
    if (!complete) {
        DeleteFileW(temporary.c_str());
        return Win32Error("Write", slot, error);
    }
    if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = GetLastError();
        DeleteFileW(temporary.c_str());
        return Win32Error("Replace", slot, error);
    }
    return Report(true, std::string("Saved ") + kSlotNames[slot] + ".");
}

bool Load(int slot) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return LoadLocked(slot);
}

void ResetToDefaults() {
    std::lock_guard<std::mutex> lock(g_mutex);
    CopyWhitelisted(g_cfg, Config{});
    Report(true, "Defaults restored (not saved).");
}

Status GetStatus() {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_status;
}

const char* GetSlotName(int slot) {
    return ValidSlot(slot) ? kSlotNames[slot] : "Invalid";
}

std::wstring GetProfilePath(int slot) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return ProfilePath(slot);
}

#ifdef RR_SETTINGS_TESTING
namespace testing {
void SetProfileDirectory(const std::wstring& directory) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_directory = directory;
    g_initialized = false;
    g_status = {true, "Test profile directory selected."};
}
}
#endif

} // namespace rr::settings
