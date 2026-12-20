// stb_image implementation (public domain, github.com/nothings/stb).
// JPEG + PNG, memory-input-only build; the third-party header is compiled at
// warning level 0 so /W4 stays clean for our translation units.
#pragma warning(push, 0)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "third_party/stb_image.h"
#pragma warning(pop)
