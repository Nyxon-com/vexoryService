#pragma once
#include <windows.h>

// Handoff contract between the usermode stager and the in-game mapper.
// The magic is deliberately odd-sized: an older 40-byte InjectParams blob
// used to be consumed as if it were a handoff, so the first branch lost its
// flags. A wrong magic must never be treated as a handoff.
#define RR_MAPPER_MAGIC 0x524D70314B434B55ULL  // "RRMp1KCKU"

// Flags.
#define RR_FLAG_RESTORE_SLEEP 0x1u  // restore kernel32!Sleep before mapping
#define RR_FLAG_EXIT_THREAD   0x2u  // entry was a thread start; ExitThread when done

// State, written by the mapper and polled by the stager.
#define RR_STATE_IDLE    0u
#define RR_STATE_MAPPING 1u
#define RR_STATE_MAPPED  2u
#define RR_STATE_FAILED  3u

// Status block. Lives in the stub page the stager allocates, because that page
// is proven to carry writes in both directions. The handoff page is only
// reliable for what the stager writes before the detour ever runs; anything
// the mapper or the internal reports afterwards goes here.
//
// The mapper receives the block address in RR_HANDOFF::initName.
#define RR_STATUS_STATE       0u   // u32, RR_STATE_*
#define RR_STATUS_RESULT      4u   // u32, progress marker / init return
#define RR_STATUS_HOOKPRESENT 8u   // u64, filled by the internal
#define RR_STATUS_HOOKRESIZE  16u  // u64, filled by the internal
#define RR_STATUS_SIZE        24u

#pragma pack(push, 1)
typedef struct _RR_HANDOFF {
    unsigned long long magic;
    unsigned long long internalImage;   // address of raw internal.dll bytes in target
    unsigned long     internalSize;
    unsigned long long pathAddress;     // wide DLL path, for diagnostics only
    unsigned long long initName;        // RR_STATUS block address (stub page)
    unsigned long long sleepAddress;    // kernel32!Sleep
    unsigned char     sleepOriginal[16];
    unsigned long     sleepLength;
    unsigned long     flags;
    unsigned long long mapperBase;      // our own image base, so we can zero our headers
    unsigned long long realPresent;     // IDXGISwapChain::Present before the patch
    unsigned long long vtableSlot;      // &vtable[8] in the target
    unsigned long long hookPresent;     // filled by the internal: its Present detour
    unsigned long long hookResize;      // filled by the internal: its ResizeBuffers detour
    unsigned long     state;            // RR_STATE_*
    unsigned long     result;           // mapper return value
} RR_HANDOFF, *PRR_HANDOFF;
#pragma pack(pop)

#define RR_MAPPER_API __declspec(dllexport)

RR_MAPPER_API void MapAndInit(PRR_HANDOFF handoff);
