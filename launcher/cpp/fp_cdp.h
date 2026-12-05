#pragma once

#include <windows.h>
#include <string>

// Starts a loopback-only profile CDP worker. It blocks AdsPower domains on
// page targets and optionally applies the profile's fixed geolocation.
void FpStartProfileCdpWorker(const std::wstring& profileDir,
    const std::string& geoposition, const std::string& permissionMode,
    HANDLE browserProcess);
