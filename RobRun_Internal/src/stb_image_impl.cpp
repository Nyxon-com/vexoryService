// stb_image implementation (public domain, github.com/nothings/stb).
// JPEG-only, memory-input-only build; the third-party header is compiled at
// warning level 0 so /W4 stays clean for our translation units.
#pragma warning(push, 0)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
// Keep stb_image state in plain statics: thread_local storage emits a .tls
// directory, which the manual mapper would wire into the TEB TLS slot array.
#define STBI_NO_THREAD_LOCALS
#include "third_party/stb_image.h"
#pragma warning(pop)
