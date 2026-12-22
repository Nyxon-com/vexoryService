// stb_image implementation (public domain, github.com/nothings/stb).
// JPEG + PNG, memory-input-only build; the third-party header is compiled at
// warning level 0 so /W4 stays clean for our translation units.
#include <windows.h>
#pragma warning(push, 0)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
// The DLL is manually mapped without loader TLS registration for every game
// thread; stb's default __declspec(thread) state can fault or alias another
// module's slot on a thread other than the mapper's. Decode is main/render
// thread only and non-reentrant, so plain globals are safe here.
#define STBI_NO_THREAD_LOCALS
#define STBI_MAX_DIMENSIONS 4096
// Use the process heap directly instead of the statically linked CRT allocator,
// which carries its own per-thread state under the same manual-map TLS gap.
static void* rr_stbi_malloc(size_t size) {
    return HeapAlloc(GetProcessHeap(), 0, size ? size : 1);
}
static void* rr_stbi_realloc(void* pointer, size_t size) {
    if (!pointer) return rr_stbi_malloc(size);
    return HeapReAlloc(GetProcessHeap(), 0, pointer, size ? size : 1);
}
static void rr_stbi_free(void* pointer) {
    if (pointer) HeapFree(GetProcessHeap(), 0, pointer);
}
#define STBI_MALLOC(sz) rr_stbi_malloc(sz)
#define STBI_REALLOC(p, newsz) rr_stbi_realloc(p, newsz)
#define STBI_FREE(p) rr_stbi_free(p)
#include "third_party/stb_image.h"
#pragma warning(pop)
