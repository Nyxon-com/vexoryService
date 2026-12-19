#ifndef WM_H
#define WM_H

#include <ntddk.h>

/*
 * Shared transport contract.
 * Request numbers use ((type << 16) | (function << 2)) with METHOD_BUFFERED
 * and FILE_ANY_ACCESS.
 */

#define WM_TYPE        0x4CUL
#define WM_CTL(fn)     ((ULONG)((WM_TYPE << 16) | (((ULONG)(fn)) << 2)))

#define WM_IO_READ       WM_CTL(0x901) /* read target memory               */
#define WM_IO_WRITE      WM_CTL(0x902) /* write target memory              */
#define WM_IO_WRITE_PHYS WM_CTL(0x903) /* CoW-safe page-locked write       */
#define WM_IO_BASE       WM_CTL(0x904) /* image base of the target         */
#define WM_IO_PEB        WM_CTL(0x905) /* PEB of the target                */
#define WM_IO_BATCH      WM_CTL(0x906) /* up to 64 reads in one call       */
#define WM_IO_ALLOC      WM_CTL(0x907) /* allocate RW/RX in the target     */
#define WM_IO_THREAD     WM_CTL(0x908) /* start a thread in the target     */
#define WM_IO_PROTECT    WM_CTL(0x909) /* change non-RWX target protection */
#define WM_IO_FREE       WM_CTL(0x90A) /* release one target allocation    */
#define WM_IO_UNLOAD     WM_CTL(0x90B) /* drop device and driver objects   */
#define WM_IO_VQUERY     WM_CTL(0x90C) /* query virtual memory region      */

#define WM_BATCH_MAX      64
#define WM_MAX_TRANSFER   0x10000

#pragma pack(push, 1)

/* Common request for READ, WRITE, WRITE_PHYS, BASE, PEB and UNLOAD.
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

/* ALLOC request; the reply is a single ULONG64 address. */
typedef struct _WM_ALLOC_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     protect;
    ULONG     pad;
    ULONGLONG size;
} WM_ALLOC_REQ, *PWM_ALLOC_REQ;

/* THREAD request; the reply is a single ULONG thread id. */
typedef struct _WM_THREAD_REQ {
    ULONG     key;
    ULONG     pid;
    ULONGLONG start;
    ULONGLONG parameter;
    ULONG     flags;
    ULONG     pad;
} WM_THREAD_REQ, *PWM_THREAD_REQ;

/* PROTECT request; the reply is the previous protection as ULONG. */
typedef struct _WM_PROTECT_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     protect;
    ULONG     pad;
    ULONGLONG address;
    ULONGLONG size;
} WM_PROTECT_REQ, *PWM_PROTECT_REQ;

/* FREE request: release a MEM_RESERVE/MEM_COMMIT allocation previously made in pid. */
typedef struct _WM_FREE_REQ {
    ULONG     key;
    ULONG     pid;
    ULONG     pad;
    ULONG     pad2;
    ULONGLONG address;
} WM_FREE_REQ, *PWM_FREE_REQ;

/* VQUERY request and reply for VirtualQuery across EAC-stripped handles. */
typedef struct _WM_VQUERY_REQ {
    ULONG     key;
    ULONG     pid;
    ULONGLONG address;
} WM_VQUERY_REQ, *PWM_VQUERY_REQ;

typedef struct _WM_VQUERY_RESP {
    ULONGLONG base;
    ULONGLONG regionSize;
    ULONG     state;
    ULONG     protect;
    ULONG     type;
    ULONG     pad;
} WM_VQUERY_RESP, *PWM_VQUERY_RESP;

#pragma pack(pop)

#endif /* WM_H */
