#ifndef WM_H
#define WM_H

#include <ntddk.h>

/*
 * Wire contract for the WmPort transport.
 *
 * Request numbers use ((type << 16) | (function << 2)) with METHOD_BUFFERED
 * and FILE_ANY_ACCESS. Keep this file, 2_src_port/rr_mem.c and
 * 2_src_port/aio_launcher.c in step: a mismatch shows up as rejected requests
 * or misinterpreted fields, and a successful call alone does not prove
 * compatibility.
 *
 * The field order of every structure below intentionally differs from the
 * earlier transport so an old client and this driver cannot silently agree.
 */

#define WM_TYPE        0x29UL
#define WM_CTL(fn)     ((ULONG)((WM_TYPE << 16) | (((ULONG)(fn)) << 2)))

#define WM_IO_READ     WM_CTL(0x8A1)   /* read target memory                */
#define WM_IO_BASE     WM_CTL(0x8A2)   /* image base of the target          */
#define WM_IO_UNLOAD   WM_CTL(0x8A3)   /* drop the DOS link                 */
#define WM_IO_WRITE    WM_CTL(0x8A4)   /* write target memory               */
#define WM_IO_PEB      WM_CTL(0x8A5)   /* PEB of the target                 */
#define WM_IO_REGION   WM_CTL(0x8A6)   /* one region descriptor             */
#define WM_IO_BATCH    WM_CTL(0x8A7)   /* up to 64 reads in one call        */
#define WM_IO_VEIL     WM_CTL(0x8A8)   /* unlink / relink a process         */
#define WM_IO_ALLOC    WM_CTL(0x8A9)   /* allocate in the target            */
#define WM_IO_CONTEXT  WM_CTL(0x8AD)   /* thread register snapshot          */
#define WM_IO_THREAD   WM_CTL(0x8AE)   /* start a thread in the target      */
#define WM_IO_HIJACK   WM_CTL(0x8AF)   /* redirect an existing thread once   */
#define WM_IO_PROTECT  WM_CTL(0x8B0)   /* change target page protection      */
#define WM_IO_ALLOC_AT WM_CTL(0x8B1)   /* allocate at a caller-supplied base */
#define WM_IO_WRITE_PHYS WM_CTL(0x8B2) /* write through the physical page   */
#define WM_IO_FREE     WM_CTL(0x8B3)   /* release one target allocation     */

#define WM_BATCH_MAX      64
#define WM_MAX_TRANSFER   0x10000
#define WM_VEIL_MAX       16

#pragma pack(push, 1)

/* Common request for READ, WRITE, BASE, PEB, REGION and UNLOAD.
 * Order: key, size, pid, pad, address. */
typedef struct _WM_PACKET {
    ULONG     key;
    ULONG     size;
    ULONG     pid;
    ULONG     pad;
    ULONGLONG address;
} WM_PACKET, *PWM_PACKET;

/* One batch item: offset in the reply, byte count, target address. */
typedef struct _WM_ITEM {
    ULONG     offset;
    ULONG     size;
    ULONGLONG address;
} WM_ITEM, *PWM_ITEM;

typedef struct _WM_BATCH {
    ULONG   key;
    ULONG   count;
    ULONG   total;                  /* reply data bytes from buffer offset 0 */
    ULONG   pid;
    WM_ITEM items[WM_BATCH_MAX];
    /* The reply is `total` data bytes followed by `count` status bytes.
     * The reply overwrites the request; this header is not retained. */
} WM_BATCH, *PWM_BATCH;

/* REGION reply: order state, protect, type, pad, base, size. */
typedef struct _WM_REGION {
    ULONG     state;
    ULONG     protect;
    ULONG     type;
    ULONG     pad;
    ULONGLONG base;
    ULONGLONG size;
} WM_REGION, *PWM_REGION;

/* CONTEXT request and reply. */
typedef struct _WM_CTX_REQ {
    ULONG key;
    ULONG tid;
} WM_CTX_REQ, *PWM_CTX_REQ;

typedef struct _WM_REGS {
    ULONG     tid;
    ULONG     ok;
    ULONGLONG rflags;
    ULONGLONG rbp;
    ULONGLONG rsp;
    ULONGLONG rip;
} WM_REGS, *PWM_REGS;

/* VEIL request: action != 0 unlinks, action == 0 relinks. */
typedef struct _WM_VEIL_REQ {
    ULONG key;
    ULONG pid;
    ULONG action;
    ULONG pad;
} WM_VEIL_REQ, *PWM_VEIL_REQ;

/* ALLOC request; the reply is a single ULONG64 address. */
typedef struct _WM_ALLOC_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     protect;
    ULONG     pad;
    ULONGLONG size;
} WM_ALLOC_REQ, *PWM_ALLOC_REQ;

/* THREAD request; the reply is a single ULONG thread id.
 *
 * `start` is the address the new thread begins executing at inside the target.
 * A value inside a loaded module (LoadLibraryW, for example) keeps the thread
 * start module-backed. `parameter` becomes the thread argument (RCX on x64). */
typedef struct _WM_THREAD_REQ {
    ULONG     key;
    ULONG     pid;
    ULONGLONG start;
    ULONGLONG parameter;
    ULONG     flags;
    ULONG     pad;
} WM_THREAD_REQ, *PWM_THREAD_REQ;

/* HIJACK request: suspend one existing thread, point RIP at `start` and RCX at
 * `parameter`, then resume. No new thread object is created. The stub at
 * `start` must save and restore the volatile registers and jump back to the
 * original RIP, which the caller read through WM_IO_CONTEXT beforehand. */
typedef struct _WM_HIJACK_REQ {
    ULONG     key;
    ULONG     tid;
    ULONGLONG start;
    ULONGLONG parameter;
    ULONG     flags;
    ULONG     pad;
} WM_HIJACK_REQ, *PWM_HIJACK_REQ;

/* PROTECT request; the reply is the previous protection as ULONG. */
typedef struct _WM_PROTECT_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     protect;
    ULONG     pad;
    ULONGLONG address;
    ULONGLONG size;
} WM_PROTECT_REQ, *PWM_PROTECT_REQ;

/* ALLOC_AT request; reply is the resulting address. */
typedef struct _WM_ALLOC_AT_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     protect;
    ULONG     pad;
    ULONGLONG address;
    ULONGLONG size;
} WM_ALLOC_AT_REQ, *PWM_ALLOC_AT_REQ;

/* FREE request: release a MEM_RESERVE allocation previously made in pid. */
typedef struct _WM_FREE_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     pad;
    ULONG     pad2;
    ULONGLONG address;
} WM_FREE_REQ, *PWM_FREE_REQ;

#pragma pack(pop)

#endif /* WM_H */
