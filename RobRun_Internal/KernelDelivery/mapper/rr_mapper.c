/* rr_mapper — in-game manual mapper.
 *
 * Entered from a one-shot Present vtable detour, on the game's render thread.
 * Maps RobRunInternal.dll without LoadLibrary and without ever registering it
 * in the PEB loader list, then runs the image entry point so the dynamic CRT
 * initialises before any C++ static is touched.
 *
 * Imports stay on KERNEL32 only: a LoadLibraryA from in here polls Sleep, and
 * the field notes are explicit that this path dies on recursion.
 */
#include <windows.h>
#include <intrin.h>
#include "rr_mapper.h"

// Flipped off only to bisect a fault: with the CRT entry running but no TLS
// block the image behaves differently, which names TLS as the cause.
#define RR_TLS_ENABLE 1

static void rr_copy(void* dst, const void* src, unsigned long n) {
    unsigned char* d = (unsigned char*)dst;
    const unsigned char* s = (const unsigned char*)src;
    while (n--) *d++ = *s++;
}

static void rr_zero(void* dst, unsigned long n) {
    unsigned char* d = (unsigned char*)dst;
    while (n--) *d++ = 0;
}

// Zero a page that may be mapped read-only. The mapper's own header page is
// RX once the stager maps it, so a plain store faults and takes the process
// with it; this is the difference between "headers erased" and "process dead".
static void rr_zero_readonly(void* dst, unsigned long n) {
    DWORD old = 0;
    if (!VirtualProtect(dst, n, PAGE_READWRITE, &old)) return;
    rr_zero(dst, n);
    DWORD ignored = 0;
    VirtualProtect(dst, n, old, &ignored);
}

// Header scrubbing is cosmetic. It must never be the reason a live process
// dies, so every store runs under a handler and a fault just reports itself.
static int rr_zero_guarded(void* dst, unsigned long n) {
    __try {
        rr_zero(dst, n);
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

static int rr_zero_readonly_guarded(void* dst, unsigned long n) {
    DWORD old = 0;
    __try {
        if (!VirtualProtect(dst, n, PAGE_READWRITE, &old)) return 0;
        rr_zero(dst, n);
        DWORD ignored = 0;
        VirtualProtect(dst, n, old, &ignored);
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

static int rr_equal_a(const char* a, const char* b) {
    while (*a && *b) {
        char x = *a++, y = *b++;
        if (x >= 'A' && x <= 'Z') x = (char)(x + 32);
        if (y >= 'A' && y <= 'Z') y = (char)(y + 32);
        if (x != y) return 0;
    }
    return *a == *b;
}

static IMAGE_NT_HEADERS64* rr_nt_headers(void* image) {
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)image;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return NULL;
    IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)((unsigned char*)image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return NULL;
    return nt;
}

static int rr_map_sections(void* blob, unsigned char* target, IMAGE_NT_HEADERS64* nt) {    IMAGE_SECTION_HEADER* sections =
        (IMAGE_SECTION_HEADER*)((unsigned char*)&nt->OptionalHeader +
                                nt->FileHeader.SizeOfOptionalHeader);
    rr_copy(target, blob, nt->OptionalHeader.SizeOfHeaders);

    for (unsigned short i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        IMAGE_SECTION_HEADER* section = &sections[i];
        if (section->SizeOfRawData == 0 || section->PointerToRawData == 0) continue;
        unsigned long size = section->SizeOfRawData;
        if (size > section->Misc.VirtualSize && section->Misc.VirtualSize)
            size = section->Misc.VirtualSize;
        rr_copy(target + section->VirtualAddress,
                (unsigned char*)blob + section->PointerToRawData, size);
    }
    return 1;
}

/* Resolve the IAT directly. Every DLL this image needs is already mapped in
 * the process by the time the game is rendering, so GetProcAddress is safe. */
static int rr_resolve_imports(unsigned char* target, IMAGE_NT_HEADERS64* nt) {
    IMAGE_DATA_DIRECTORY* dir =
        &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir->Size || !dir->VirtualAddress) return 1;

    IMAGE_IMPORT_DESCRIPTOR* imports =
        (IMAGE_IMPORT_DESCRIPTOR*)(target + dir->VirtualAddress);
    for (; imports->Name; ++imports) {
        const char* name = (const char*)(target + imports->Name);
        HMODULE module = GetModuleHandleA(name);
        if (!module) return 0;

        ULONG_PTR* thunk = (ULONG_PTR*)(target + imports->OriginalFirstThunk);
        ULONG_PTR* iat = (ULONG_PTR*)(target + imports->FirstThunk);
        if (!imports->OriginalFirstThunk) thunk = iat;

        for (; *thunk; ++thunk, ++iat) {
            if (*thunk & ((ULONG_PTR)1 << (sizeof(ULONG_PTR) * 8 - 1))) {
                *iat = (ULONG_PTR)GetProcAddress(module, (LPCSTR)(*thunk & 0xFFFF));
            } else {
                IMAGE_IMPORT_BY_NAME* entry = (IMAGE_IMPORT_BY_NAME*)(target + *thunk);
                *iat = (ULONG_PTR)GetProcAddress(module, entry->Name);
                // Scrub the import name string now that the IAT slot is filled:
                // the descriptor/name pool is prime string-scan surface.
                for (char* p = entry->Name; *p; ++p) *p = 0;
            }
            if (!*iat) return 0;
        }
        for (char* p = (char*)name; *p; ++p) *p = 0;
    }
    return 1;
}

static void rr_apply_relocations(unsigned char* target, IMAGE_NT_HEADERS64* nt,
                                 ULONG_PTR delta) {
    if (!delta) return;
    IMAGE_DATA_DIRECTORY* dir =
        &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    if (!dir->Size || !dir->VirtualAddress) return;

    IMAGE_BASE_RELOCATION* block =
        (IMAGE_BASE_RELOCATION*)(target + dir->VirtualAddress);
    unsigned char* end = (unsigned char*)block + dir->Size;

    while ((unsigned char*)block < end && block->SizeOfBlock >= sizeof(*block)) {
        unsigned long count = (block->SizeOfBlock - sizeof(*block)) / sizeof(unsigned short);
        unsigned short* entries = (unsigned short*)(block + 1);
        unsigned char* page = target + block->VirtualAddress;
        for (unsigned long i = 0; i < count; ++i) {
            unsigned short type = (unsigned short)(entries[i] >> 12);
            unsigned short offset = (unsigned short)(entries[i] & 0x0FFF);
            if (type == IMAGE_REL_BASED_DIR64) {
                ULONG_PTR* slot = (ULONG_PTR*)(page + offset);
                *slot += delta;
            } else if (type == IMAGE_REL_BASED_ABSOLUTE) {
                continue;
            }
        }
        block = (IMAGE_BASE_RELOCATION*)((unsigned char*)block + block->SizeOfBlock);
    }
}

static unsigned long rr_export_rva(unsigned char* image, IMAGE_NT_HEADERS64* nt,
                                   const char* wanted) {
    IMAGE_DATA_DIRECTORY* exports =
        &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!exports->Size || !exports->VirtualAddress) return 0;

    IMAGE_EXPORT_DIRECTORY* table = (IMAGE_EXPORT_DIRECTORY*)(image + exports->VirtualAddress);
    unsigned long* names = (unsigned long*)(image + table->AddressOfNames);
    unsigned short* ordinals = (unsigned short*)(image + table->AddressOfNameOrdinals);
    unsigned long* functions = (unsigned long*)(image + table->AddressOfFunctions);
    for (unsigned long i = 0; i < table->NumberOfNames; ++i) {
        const char* name = (const char*)(image + names[i]);
        if (rr_equal_a(name, wanted)) return functions[ordinals[i]];
    }
    return 0;
}

// Apply the protections the image asks for. A private allocation left RWX is
// the single most obvious thing a scanner can flag, so the mapped image ends
// up looking like a normal module: RX code, RW data, R read-only.
static void rr_apply_section_protections(unsigned char* image, IMAGE_NT_HEADERS64* nt) {
    IMAGE_SECTION_HEADER* sections =
        (IMAGE_SECTION_HEADER*)((unsigned char*)&nt->OptionalHeader +
                                nt->FileHeader.SizeOfOptionalHeader);
    for (unsigned short i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        IMAGE_SECTION_HEADER* section = &sections[i];
        const unsigned long size = section->Misc.VirtualSize
            ? section->Misc.VirtualSize : section->SizeOfRawData;
        if (!size) continue;

        const int exec = (section->Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
        const int write = (section->Characteristics & IMAGE_SCN_MEM_WRITE) != 0;
        DWORD protect = PAGE_READONLY;
        if (exec && write) protect = PAGE_EXECUTE_READWRITE;
        else if (exec) protect = PAGE_EXECUTE_READ;
        else if (write) protect = PAGE_READWRITE;

        DWORD old = 0;
        VirtualProtect(image + section->VirtualAddress, size, protect, &old);
    }

    DWORD old = 0;
    VirtualProtect(image, nt->OptionalHeader.SizeOfHeaders, PAGE_READONLY, &old);
}

// TLS. The static CRT keeps its per-thread state (`_getptd`, errno, the
// thread-safe-static guards) behind __declspec(thread), and a manual map never
// registers a TLS block with the loader. Without this the CRT allocator and
// every guarded static fault on first use, which looks exactly like a random
// access violation deep inside ordinary code.
//
// Only the calling thread is registered. That is deliberate: the whole
// delivery is threadless, so the thread that runs this entry point is the same
// thread that later runs Present and the menu.
typedef struct _RR_TLS64 {
    unsigned long long start;
    unsigned long long end;
    unsigned long long indexAddress;
    unsigned long long callbacks;
    unsigned long zeroFill;
    unsigned long characteristics;
} RR_TLS64;

static int rr_init_tls(unsigned char* image, IMAGE_NT_HEADERS64* nt,
                       volatile unsigned char* status,
                       unsigned long long* diagTemplate, unsigned long long* diagSlot) {
    #define RR_TLS_MARK(v) do { \
        if (status) *(volatile unsigned long*)(status + RR_STATUS_RESULT) = (v); \
    } while (0)
    *diagTemplate = 0;
    *diagSlot = 0;
    IMAGE_DATA_DIRECTORY* dir =
        &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
    if (!dir->Size || !dir->VirtualAddress) return 1;

    RR_TLS64* tls = (RR_TLS64*)(image + dir->VirtualAddress);
    const unsigned long long templateSize = tls->end - tls->start;
    *diagTemplate = templateSize;
    // Bound the template to the image it lives in: a relocated or corrupt
    // directory must not turn into a copy from an unmapped address.
    if (templateSize > 0x100000) return 0;
    if (tls->start < (unsigned long long)image ||
        tls->start + templateSize > (unsigned long long)image +
            nt->OptionalHeader.SizeOfImage) return 0;

    unsigned long long total = templateSize + tls->zeroFill;
    unsigned long alignment = tls->characteristics ? tls->characteristics : 16;
    if (alignment > 64) alignment = 64;
    total = (total + alignment - 1) & ~(unsigned long long)(alignment - 1);
    if (!total) total = alignment;

    RR_TLS_MARK(0x30);
    unsigned char* block = (unsigned char*)VirtualAlloc(
        NULL, (SIZE_T)total, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!block) return 0;
    RR_TLS_MARK(0x31);
    // Template copy is deliberate: the CRT reads its per-thread pointers from
    // this block, and they must start at their link-time values.
    if (templateSize) rr_copy(block, (void*)tls->start, (unsigned long)templateSize);
    RR_TLS_MARK(0x32);

    unsigned long long* teb = (unsigned long long*)__readgsqword(0x30);
    unsigned long long* slots = (unsigned long long*)((unsigned char*)teb + 0x1480);
    int slot = -1;
    for (int i = 63; i >= 0; --i) {
        if (!slots[i]) { slot = i; break; }
    }
    if (slot < 0) return 0;
    *diagSlot = (unsigned long long)(slot + 1);
    RR_TLS_MARK(0x33);

    slots[slot] = (unsigned long long)block;
    RR_TLS_MARK(0x34);
    if (tls->indexAddress) *(unsigned long*)tls->indexAddress = (unsigned long)slot;
    RR_TLS_MARK(0x35);

    // The callback list here is the CRT's __dyn_tls_init, which is written to
    // run after the loader has finished wiring the module up. Calling it from
    // a manual map faults inside CRT state that does not exist yet, and it is
    // not needed: the block above is the static TLS template, which is the
    // only thread-local storage this image uses.
    RR_TLS_MARK(0x36);
    #undef RR_TLS_MARK
    return 1;
}

typedef int (WINAPI* RR_INIT_FN)(void*);
typedef BOOL (WINAPI* RR_DLLMAIN_FN)(HINSTANCE, DWORD, LPVOID);

typedef struct _RR_EXCEPTION {
    unsigned long code;
    unsigned long long address;
    unsigned long long info;
} RR_EXCEPTION;

// SEH filter: records what the fault was, then resumes after the guarded call.
static int rr_capture_exception(struct _EXCEPTION_POINTERS* info, RR_EXCEPTION* out) {
    if (!info || !info->ExceptionRecord) return 1;
    out->code = info->ExceptionRecord->ExceptionCode;
    out->address = (unsigned long long)info->ExceptionRecord->ExceptionAddress;
    if (info->ExceptionRecord->NumberParameters > 1)
        out->info = info->ExceptionRecord->ExceptionInformation[1];
    else if (info->ExceptionRecord->NumberParameters > 0)
        out->info = info->ExceptionRecord->ExceptionInformation[0];
    return 1;
}

static int rr_guard_call(RR_EXCEPTION* out, RR_DLLMAIN_FN fn, HINSTANCE image,
                         DWORD reason, LPVOID reserved) {
    __try {
        fn(image, reason, reserved);
    } __except (rr_capture_exception(GetExceptionInformation(), out)) {
        return 0;
    }
    return 1;
}

void RR_MAPPER_API MapAndInit(PRR_HANDOFF h) {
    if (!h) return;

    // All progress goes through the status block in the stub page. The handoff
    // page is only trustworthy for what the stager wrote before the detour
    // ran; the stub page carries writes from both sides in every test.
    #define RR_STATUS ((volatile unsigned char*)(ULONG_PTR)h->initName)
    #define RR_SET_STATE(v) do { \
        if (h->initName) *(volatile unsigned long*)(RR_STATUS + RR_STATUS_STATE) = (v); \
    } while (0)
    #define RR_SET_RESULT(v) do { \
        if (h->initName) *(volatile unsigned long*)(RR_STATUS + RR_STATUS_RESULT) = (v); \
    } while (0)

    if (h->magic != RR_MAPPER_MAGIC) return;
    // One-shot. The detour that called us stays installed and re-enters on
    // every frame, so a second pass must be a no-op.
    if (h->state != RR_STATE_IDLE) return;
    h->state = RR_STATE_MAPPING;
    RR_SET_STATE(RR_STATE_MAPPING);
    RR_SET_RESULT(1);

    // Progress markers in the status block: the loader polls them, so the last
    // value it saw names the step that killed the process. The sleep-hook
    // restore is gone: the vtable delivery never touches Sleep.
    void* blob = (void*)h->internalImage;
    RR_SET_RESULT(0x11);
    IMAGE_NT_HEADERS64* sourceNt = rr_nt_headers(blob);
    if (!sourceNt) { RR_SET_RESULT(0x101); RR_SET_STATE(RR_STATE_FAILED); return; }
    RR_SET_RESULT(0x12);

    ULONG_PTR preferred = (ULONG_PTR)sourceNt->OptionalHeader.ImageBase;
    RR_SET_RESULT(0x13);
    unsigned char* image = (unsigned char*)VirtualAlloc((void*)preferred,
        sourceNt->OptionalHeader.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!image)
        image = (unsigned char*)VirtualAlloc(NULL,
            sourceNt->OptionalHeader.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!image) { RR_SET_RESULT(0x102); RR_SET_STATE(RR_STATE_FAILED); return; }
    RR_SET_RESULT(2);

    if (!rr_map_sections(blob, image, sourceNt)) {
        RR_SET_RESULT(0x103); RR_SET_STATE(RR_STATE_FAILED); return;
    }

    IMAGE_NT_HEADERS64* mappedNt = rr_nt_headers(image);
    if (!mappedNt) { RR_SET_RESULT(0x104); RR_SET_STATE(RR_STATE_FAILED); return; }
    // Cached before any header scrubbing: the blob's headers are zeroed below,
    // and reading SizeOfImage out of zeroed memory silently turned the image
    // into non-executable memory (VirtualProtect with size 0), which faults at
    // the entry point with no other evidence.
    const unsigned long imageSize = sourceNt->OptionalHeader.SizeOfImage;
    const unsigned long sourceHeaderBytes = sourceNt->OptionalHeader.SizeOfHeaders;
    RR_SET_RESULT(4);
    rr_apply_relocations(image, mappedNt, (ULONG_PTR)image - preferred);
    RR_SET_RESULT(5);
    if (!rr_resolve_imports(image, mappedNt)) {
        RR_SET_RESULT(0x105); RR_SET_STATE(RR_STATE_FAILED); return;
    }
    RR_SET_RESULT(6);

    const unsigned long initRva = rr_export_rva(image, mappedNt, "RobRunInternalInit");
    if (!initRva) { RR_SET_RESULT(0x106); RR_SET_STATE(RR_STATE_FAILED); return; }

    // Publish the handoff before the image entry point runs. DllMain reads it
    // to know it was mapped, not loaded, and must not create a thread.
    const unsigned long handoffSlot = rr_export_rva(image, mappedNt, "g_rrHandoff");
    if (handoffSlot) *(void**)(image + handoffSlot) = h;
    RR_SET_RESULT(7);

    // Scrub the raw blob and our own mapper headers before anything runs.
    // Both are dead weight once the image is mapped, and both are what a
    // memory scan looks for. The mapped image keeps its headers until its CRT
    // has finished with them.
    rr_zero_guarded(blob, sourceHeaderBytes);
    RR_SET_RESULT(0x22);
    if (h->mapperBase) rr_zero_readonly_guarded((void*)h->mapperBase, 0x1000);
    RR_SET_RESULT(0x23);

    // TLS goes up before the CRT entry: _DllMainCRTStartup and the dynamic CRT
    // init both touch __declspec(thread) state (per-thread data, errno, the
    // static guards), and a manual map never registered a TLS block with the
    // loader. Without this the first malloc faults inside _getptd.
    unsigned long long tlsTemplate = 0;
    unsigned long long tlsSlot = 0;
#if RR_TLS_ENABLE
    if (!rr_init_tls(image, mappedNt, RR_STATUS, &tlsTemplate, &tlsSlot)) {
        // Publish what the TLS directory looked like: a zero template size means
        // the directory was not relocated with the image, a zero slot means the
        // TEB slot table was full.
        if (h->initName) {
            *(volatile unsigned long long*)((ULONG_PTR)h->initName + 24) = tlsTemplate;
            *(volatile unsigned long*)((ULONG_PTR)h->initName + 32) = (unsigned long)tlsSlot;
        }
        RR_SET_RESULT(0x107); RR_SET_STATE(RR_STATE_FAILED); return;
    }
    RR_SET_RESULT(0x26);
#endif

    // Executable while the CRT runs: the image was mapped writable so the
    // relocations and IAT stores could land, but the entry point needs to run.
    // The declared protections are applied right after init.
    DWORD old = 0;
    VirtualProtect(image, imageSize,
                   PAGE_EXECUTE_READWRITE, &old);

    // The image entry point is _DllMainCRTStartup: it runs the dynamic CRT
    // init, the C++ static constructors and then DllMain. Without this every
    // std::mutex and std::string in the image is uninitialised memory. The
    // image is still writable here, which is what the CRT expects.
    const unsigned long entryRva = mappedNt->OptionalHeader.AddressOfEntryPoint;
    if (entryRva) {
        RR_DLLMAIN_FN entry = (RR_DLLMAIN_FN)(image + entryRva);
        RR_SET_RESULT(8);
        // An uncaught fault here kills the game with no evidence. Catching it
        // and publishing the exception address names the CRT routine that
        // cannot run in a mapped image, which a debugger cannot tell us under
        // EAC.
        RR_EXCEPTION captured = {0, 0, 0};
        rr_guard_call(&captured, entry, (HINSTANCE)image, DLL_PROCESS_ATTACH, h);
        if (captured.code) {
            if (h->initName) {
                *(volatile unsigned long long*)((ULONG_PTR)h->initName + 24) =
                    captured.address;
                *(volatile unsigned long*)((ULONG_PTR)h->initName + 32) =
                    captured.code;
            }
            RR_SET_RESULT(0x108); RR_SET_STATE(RR_STATE_FAILED); return;
        }
    }

    RR_INIT_FN init = (RR_INIT_FN)(image + initRva);
    RR_SET_RESULT(9);
    const int initResult = init(h);
    RR_SET_RESULT(10);

    // Deliberately do NOT call RtlAddFunctionTable here. A dynamic function
    // table entry with a base inside the private mapped image is trivial to
    // find from a VEH/exception-table walk. All payload fault recovery goes
    // through the stack-live VEH guard (g_guardInvokeFn), not SEH unwind, so
    // the mapped image needs no dynamic table.
    {
        // Scrub export name strings (needed up to the init lookup above).
        IMAGE_DATA_DIRECTORY* exports =
            &mappedNt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
        if (exports->Size && exports->VirtualAddress) {
            IMAGE_EXPORT_DIRECTORY* table =
                (IMAGE_EXPORT_DIRECTORY*)(image + exports->VirtualAddress);
            unsigned long* names = (unsigned long*)(image + table->AddressOfNames);
            for (unsigned long i = 0; i < table->NumberOfNames; ++i) {
                for (char* p = (char*)(image + names[i]); *p; ++p) *p = 0;
            }
            char* dllName = (char*)(image + table->Name);
            for (; *dllName; ++dllName) *dllName = 0;
        }
    }

    // Lock the image down to the protections it declares, then scrub the
    // headers. Order matters: the CRT needs the headers and the writable
    // image, so both happen only after it has run.
    rr_apply_section_protections(image, mappedNt);
    RR_SET_RESULT(0x24);
    // The headers are PAGE_READONLY by now, so the store needs a protection
    // change. rr_zero_guarded's __try cannot help here: a manually mapped
    // module has no unwind tables registered, so its SEH never runs.
    rr_zero_readonly_guarded(image, mappedNt->OptionalHeader.SizeOfHeaders);
    rr_zero_guarded(blob, sourceHeaderBytes);
    // The staged raw blob is a second full copy of the image (strings, code);
    // wipe the bytes the stager actually allocated for it (internalSize may be
    // smaller than SizeOfImage; zeroing SizeOfImage overran the allocation).
    rr_zero_guarded(blob, h->internalSize ? h->internalSize : sourceHeaderBytes);
    RR_SET_RESULT(0x25);

    RR_SET_RESULT((unsigned long)initResult);
    RR_SET_STATE(initResult ? RR_STATE_MAPPED : RR_STATE_FAILED);

    // Called as a thread entry point there is no return address on the stack.
    if (h->flags & RR_FLAG_EXIT_THREAD) ExitThread(0);
}
