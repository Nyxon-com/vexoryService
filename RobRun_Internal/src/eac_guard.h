#pragma once

namespace rr::eac_guard {

bool Initialize();
void EnsureEosPInvokeGuard();
void MaintainStartupGuard(void* unityEntry);

} // namespace rr::eac_guard
