#include "SunLauncher.h"
#include "fp_browser_preferences.h"
#include "fingerprint.h"

#include <string>

namespace {

static bool ReadJsonOrEmpty(const std::wstring& path, std::string& jsonOut,
    std::string& errorOut) {
    const DWORD attributes = ::GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD error = ::GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) {
            jsonOut = "{}";
            return true;
        }
        errorOut = "cannot inspect preference file";
        return false;
    }
    if (!FpReadTextFile(path, jsonOut) || jsonOut.empty()) {
        errorOut = "cannot read preference file";
        return false;
    }
    return true;
}

static bool WriteJsonAtomically(const std::wstring& path, const std::string& json,
    std::string& errorOut) {
    std::wstring tempPath;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (unsigned attempt = 0; attempt < 8; ++attempt) {
        tempPath = path + L".sunlauncher." + std::to_wstring(::GetCurrentProcessId()) +
            L"." + std::to_wstring(::GetTickCount64()) + L"." + std::to_wstring(attempt) + L".tmp";
        file = ::CreateFileW(tempPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_NEW,
            FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE) break;
        if (::GetLastError() != ERROR_FILE_EXISTS && ::GetLastError() != ERROR_ALREADY_EXISTS) {
            errorOut = "cannot create temporary preference file";
            return false;
        }
    }
    if (file == INVALID_HANDLE_VALUE) {
        errorOut = "cannot allocate temporary preference file";
        return false;
    }

    bool ok = true;
    size_t offset = 0;
    while (offset < json.size()) {
        const DWORD requested = static_cast<DWORD>((std::min)(
            json.size() - offset, static_cast<size_t>(1U << 20)));
        DWORD written = 0;
        if (!::WriteFile(file, json.data() + offset, requested, &written, NULL) ||
            written == 0) {
            ok = false;
            errorOut = "cannot write temporary preference file";
            break;
        }
        offset += written;
    }
    if (ok && !::FlushFileBuffers(file)) {
        ok = false;
        errorOut = "cannot flush temporary preference file";
    }
    ::CloseHandle(file);
    if (ok && !::MoveFileExW(tempPath.c_str(), path.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        ok = false;
        errorOut = "cannot replace browser preference file";
    }
    if (!ok) ::DeleteFileW(tempPath.c_str());
    return ok;
}

static bool UpdatePreferenceFile(const std::wstring& path,
    bool (*build)(const std::string&, std::string&), bool& changed,
    std::string& errorOut) {
    std::string current, updated;
    if (!ReadJsonOrEmpty(path, current, errorOut)) return false;
    if (!build(current, updated)) {
        errorOut = "invalid JSON in browser preference file";
        return false;
    }
    changed = updated != current;
    return !changed || WriteJsonAtomically(path, updated, errorOut);
}

} // namespace

bool FpApplyOfflineBrowserPreferences(const std::wstring& profileDir,
    std::string& errorOut) {
    errorOut.clear();
    if (profileDir.empty()) {
        errorOut = "profile directory is empty";
        return false;
    }
    bool dnsChanged = false;
    if (!UpdatePreferenceFile(profileDir + L"\\Local State",
            FpBuildSecureDnsOffLocalState, dnsChanged, errorOut)) return false;
    bool bookmarksChanged = false;
    if (!UpdatePreferenceFile(profileDir + L"\\Default\\Preferences",
            FpBuildHiddenBookmarkBarPreferences, bookmarksChanged, errorOut)) return false;
    LOG(std::wstring(L"diag browser defaults secureDns=off bookmarkBar=hidden changed=") +
        (dnsChanged || bookmarksChanged ? L"yes" : L"no"));
    return true;
}
