#!/usr/bin/env python3
r"""Decode eac_emu.log FROM_SERVER / TO_SERVER hex dumps and compare two logs.

Usage:
    python tools\diff_frames.py <capture-log> <emulator-log>
    python tools\diff_frames.py <capture-log>          # timeline only

Transport frame (24-byte header, little-endian):
    u16 version, u16 flags, u64 server_id, u64 param/seq, u32 crc32c(@0x14), payload
Layer-2 record inside payload:
    u32 total_size, u32 inner_version, u32 crc32c(@0x08), body[group u32, msg_id u32, ...]
"""
import re
import struct
import sys

HEADER = 24
ENVELOPE = 12
FLAG_NAMES = [(0x0001, "First"), (0x0002, "Last"), (0x0004, "Ack"), (0x0008, "Syn"),
              (0x0010, "SynAck"), (0x0020, "SrvAck"), (0x0040, "Ready")]


def crc32c(data: bytes) -> int:
    crc = 0
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ (0x82F63B78 if crc & 1 else 0)
    return crc


def crc_ok(frame: bytes, off: int) -> bool:
    expected = struct.unpack_from("<I", frame, off)[0]
    zeroed = frame[:off] + b"\x00" * 4 + frame[off + 4:]
    return crc32c(zeroed) == expected


def parse_frames(text: str):
    frames = []
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        m = re.match(r"\[(?P<ts>[^\]]+)\]\[tid:\d+\]\[(?P<tag>FROM_SERVER|TO_SERVER)\] .*?\((?P<n>\d+) bytes.*?\):", lines[i])
        if not m:
            i += 1
            continue
        raw = bytearray()
        i += 1
        while i < len(lines) and re.match(r"\s+[0-9A-F]{4}: ", lines[i]):
            hexpart = lines[i].split(":", 1)[1].split("|")[0]
            raw += bytes(int(b, 16) for b in hexpart.split())
            i += 1
        frames.append((m.group("ts"), m.group("tag"), bytes(raw)))
    return frames


def describe(ts: str, tag: str, frame: bytes) -> str:
    if len(frame) < HEADER:
        return f"{ts} {tag:11s} len={len(frame)} (undersized)"
    ver, flags, sid, param = struct.unpack_from("<HHQQ", frame, 0)
    fnames = "+".join(n for bit, n in FLAG_NAMES if flags & bit) or "Data"
    out = (f"{ts} {tag:11s} len={len(frame):3d} ver={ver} flags=0x{flags:04X}({fnames}) "
           f"sid=0x{sid:X} param=0x{param:X} crc={'OK' if crc_ok(frame, 0x14) else 'BAD'}")
    payload = frame[HEADER:]
    off = 0
    while off + ENVELOPE <= len(payload):
        total, iver, icrc = struct.unpack_from("<III", payload, off)
        if total < ENVELOPE or off + total > len(payload):
            out += f"\n    layer2(off={off}): bad total={total}"
            break
        rec = payload[off:off + total]
        body = rec[ENVELOPE:]
        if len(body) >= 8:
            group, msg = struct.unpack_from("<II", body, 0)
            extra = body[8:20].hex(" ")
            out += (f"\n    layer2(off={off}): total={total} iver={iver} "
                    f"crc={'OK' if crc_ok(rec, 0x08) else 'BAD'} group={group} msg={msg} "
                    f"body[{len(body)}]={body[:8].hex(' ')}{' ...' if len(body) > 8 else ''}"
                    + (f" rest={extra}" if len(body) > 8 and set(body[8:]) != {0} else " rest=zeros"))
        else:
            out += f"\n    layer2(off={off}): total={total} body={body.hex(' ')}"
        off += total
    return out


def timeline(path: str):
    with open(path, encoding="utf-8", errors="replace") as f:
        frames = parse_frames(f.read())
    print(f"== {path}: {len(frames)} frames ==")
    for ts, tag, frame in frames:
        print(describe(ts, tag, frame))
    return frames


def main(argv):
    if len(argv) not in (2, 3):
        print(__doc__)
        return 2
    timeline(sys.argv[1])
    if len(argv) == 3:
        timeline(sys.argv[2])
        print("\nDiff checklist: first FROM_SERVER data record (group/msg/body), "
              "first TO_SERVER Layer-2 reply (group/msg/body length/counter field), "
              "flags on READY and on the reply frame, tx_seq numbering.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
