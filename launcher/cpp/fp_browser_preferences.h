#pragma once

#include "fp_json.h"

#include <string>
#include <utility>

namespace FpBrowserPreferencesInternal {

inline bool GetOrCreateObject(const std::string& json, const char* key,
    std::string& objectOut) {
    const size_t first = json.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || json[first] != '{') return false;
    const std::string value = FpJsonGet(json, key);
    if (value.empty()) {
        objectOut = "{}";
        return true;
    }
    const size_t valueFirst = value.find_first_not_of(" \t\r\n");
    if (valueFirst == std::string::npos || value[valueFirst] != '{') return false;
    objectOut = value;
    return true;
}

inline bool SetObjectValue(std::string& object, const char* key, const char* rawValue) {
    const std::string updated = FpJsonSet(object, key, rawValue);
    if (updated.empty()) return false;
    object = updated;
    return true;
}

inline bool SetNestedObjectValue(std::string& root, const char* objectKey,
    const char* memberKey, const char* rawValue) {
    std::string object;
    if (!GetOrCreateObject(root, objectKey, object) ||
        !SetObjectValue(object, memberKey, rawValue)) return false;
    const std::string updatedRoot = FpJsonSet(root, objectKey, object);
    if (updatedRoot.empty()) return false;
    root = updatedRoot;
    return true;
}

} // namespace FpBrowserPreferencesInternal

// Build Chromium Local State with Secure DNS explicitly disabled. Existing
// settings outside dns_over_https are preserved.
inline bool FpBuildSecureDnsOffLocalState(const std::string& currentJson,
    std::string& updatedJson) {
    std::string root = currentJson.empty() ? "{}" : currentJson;
    if (!FpBrowserPreferencesInternal::SetNestedObjectValue(
            root, "dns_over_https", "mode", "\"off\"") ||
        !FpBrowserPreferencesInternal::SetNestedObjectValue(
            root, "dns_over_https", "templates", "\"\"")) return false;
    updatedJson = std::move(root);
    return true;
}

// Build Chromium profile Preferences with the bookmark bar hidden everywhere.
// Existing preferences outside bookmark_bar are preserved.
inline bool FpBuildHiddenBookmarkBarPreferences(const std::string& currentJson,
    std::string& updatedJson) {
    std::string root = currentJson.empty() ? "{}" : currentJson;
    // Chromium's persisted BookmarkBarVisibilityState::kAlwaysHide is 2.
    if (!FpBrowserPreferencesInternal::SetNestedObjectValue(
            root, "bookmark_bar", "show_on_all_tabs", "false") ||
        !FpBrowserPreferencesInternal::SetNestedObjectValue(
            root, "bookmark_bar", "visibility_state", "2") ||
        !FpBrowserPreferencesInternal::SetNestedObjectValue(
            root, "bookmark_bar", "show_only_on_ntp", "false")) return false;
    updatedJson = std::move(root);
    return true;
}

// Apply the launcher-enforced Secure DNS/bookmark visibility defaults before
// every browser process is created. Only local files in the selected profile
// directory are read or written.
bool FpApplyOfflineBrowserPreferences(const std::wstring& profileDir,
    std::string& errorOut);
