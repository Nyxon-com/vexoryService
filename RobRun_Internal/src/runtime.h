#pragma once

namespace rr::runtime {

// First-frame adoption of the handoff the kernel stager published. Idempotent
// and cheap after the first call. Runs on the render thread because the whole
// delivery is threadless under EOS.
void Adopt();

// Diagnostic breadcrumb: writes `value` into the status block the stager
// polls. Used to prove the detour was entered at all when the process dies
// before the log file is created.
void Mark(unsigned long value);

// One frame of runtime work. Under EOS AntiCheat this runs on the game's
// render thread from inside the Present detour; no worker thread exists, so
// the thread-start scan has nothing to look at. Internally throttled.
void Tick();

} // namespace rr::runtime
