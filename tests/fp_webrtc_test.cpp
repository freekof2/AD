#include "fp_webrtc.h"
#include "fp_browser_config.h"
#include "fp_browser_preferences.h"
#include "fp_cookies.h"
#include "fp_cdp_protocol.h"
#include "fp_json.h"
#include "singbox_config.h"
#include <iostream>

static int Check(bool condition, int line) {
    if (condition) return 0;
    std::cerr << "WebRTC mapping failed at line " << line << "\n";
    return line;
}

#define CHECK(condition) do { int rc = Check((condition), __LINE__); if (rc) return rc; } while (0)

int main() {
    WSADATA wsa{};
    if (::WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    CHECK(FpCdpOriginFromUrl("https://Example.COM:443/path?q=1") == "https://example.com");
    CHECK(FpCdpOriginFromUrl("http://127.0.0.1:8080/path") == "http://127.0.0.1:8080");
    CHECK(FpCdpOriginFromUrl("https://[ABCD::1]:443/path") == "https://[abcd::1]");
    CHECK(FpCdpOriginFromUrl("about:blank").empty());
    CHECK(FpCdpOriginFromUrl("https://user@example.com/").empty());
    CHECK(FpCdpOriginFromUrl("https://example.com:99999/").empty());
    CHECK(FpCdpWebSocketPath("ws://127.0.0.1:9222/devtools/page/abc", 9222) ==
        "/devtools/page/abc");
    CHECK(FpCdpWebSocketPath("ws://example.com:9222/devtools/page/abc", 9222).empty());
    CHECK(FpCdpWebSocketPath("ws://127.0.0.1:9223/devtools/page/abc", 9222).empty());
    CHECK(FpIsAdsPowerHost("start.adspower.net"));
    CHECK(FpIsAdsPowerHost("UPDATES.ADSPOWER.NET."));
    CHECK(FpIsAdsPowerUrl("https://start.adspower.net:443/path"));
    CHECK(FpIsAdsPowerUrl("https://api.adspower.com/v1"));
    CHECK(!FpIsAdsPowerUrl("https://start.adspower.net.attacker.invalid/path"));
    CHECK(FpIsAdsPowerUrl("https://start%2Eadspower.net/path"));
    CHECK(FpResolveStartUrl("") == "https://api.ipapi.is");
    CHECK(FpResolveStartUrl("https://api.ipapi.is") == "https://api.ipapi.is");
    CHECK(FpResolveStartUrl("https://start.adspower.net") == "https://api.ipapi.is");
    CHECK(FpResolveStartUrl("https://start.adspower.net.attacker.invalid") ==
        "https://start.adspower.net.attacker.invalid");
    CHECK(FpResolveStartUrl("https://start%2Eadspower.net") == "https://api.ipapi.is");
    CHECK(FpResolveStartUrl("file:///start.adspower.net") == "https://api.ipapi.is");
    std::string secureDnsLocalState;
    CHECK(FpBuildSecureDnsOffLocalState(
        "{\"profile\":{\"last_used\":\"Default\"},"
        "\"dns_over_https\":{\"mode\":\"secure\",\"templates\":\"https://resolver.invalid/dns-query\"}}",
        secureDnsLocalState));
    CHECK(FpJsonGet(secureDnsLocalState, "profile") == "{\"last_used\":\"Default\"}");
    const std::string dnsPrefs = FpJsonGet(secureDnsLocalState, "dns_over_https");
    CHECK(FpJsonGet(dnsPrefs, "mode") == "\"off\"");
    CHECK(FpJsonGet(dnsPrefs, "templates") == "\"\"");
    std::string newSecureDnsLocalState;
    CHECK(FpBuildSecureDnsOffLocalState("{}", newSecureDnsLocalState));
    CHECK(FpJsonGet(FpJsonGet(newSecureDnsLocalState, "dns_over_https"), "mode") == "\"off\"");

    std::string hiddenBookmarkPreferences;
    CHECK(FpBuildHiddenBookmarkBarPreferences(
        "{\"profile\":{\"exit_type\":\"Normal\"},"
        "\"bookmark_bar\":{\"show_on_all_tabs\":true,\"visibility_state\":0,"
        "\"show_only_on_ntp\":true}}", hiddenBookmarkPreferences));
    CHECK(FpJsonGet(hiddenBookmarkPreferences, "profile") == "{\"exit_type\":\"Normal\"}");
    const std::string bookmarkPrefs = FpJsonGet(hiddenBookmarkPreferences, "bookmark_bar");
    CHECK(FpJsonGet(bookmarkPrefs, "show_on_all_tabs") == "false");
    CHECK(FpJsonGet(bookmarkPrefs, "visibility_state") == "2");
    CHECK(FpJsonGet(bookmarkPrefs, "show_only_on_ntp") == "false");
    std::string newBookmarkPreferences;
    CHECK(FpBuildHiddenBookmarkBarPreferences("{}", newBookmarkPreferences));
    CHECK(FpJsonGet(FpJsonGet(newBookmarkPreferences, "bookmark_bar"), "visibility_state") == "2");
    CHECK(FpContainsAdsPowerEndpoint("--proxy-bypass-list=*.adspower.net"));
    CHECK(FpHasUnsafeBrowserNetworkArgs("--proxy-bypass-list=localhost"));
    CHECK(FpHasUnsafeBrowserNetworkArgs("--host-resolver-rules=MAP * 1.2.3.4"));
    CHECK(FpHasUnsafeBrowserNetworkArgs("--app=https://start.adspower.net"));
    CHECK(!FpHasUnsafeBrowserNetworkArgs("--window-size=1280,800"));
    CHECK(FpBuildAdsPowerHostResolverRules().find("MAP *.adspower.net ~NOTFOUND") !=
        std::string::npos);
    CHECK(FpBuildAdsPowerHostResolverRules().find("MAP *.adspower.com ~NOTFOUND") !=
        std::string::npos);
    const std::string blockAdsPower = FpCdpBuildAdsPowerUrlBlockCommand(22);
    CHECK(blockAdsPower.find("Network.setBlockedURLs") != std::string::npos);
    CHECK(blockAdsPower.find("*://adspower.net/*") != std::string::npos);
    CHECK(blockAdsPower.find("*://adspower.net:*/*") != std::string::npos);
    CHECK(blockAdsPower.find("*://*.adspower.net/*") != std::string::npos);
    CHECK(blockAdsPower.find("*://*.adspower.net:*/*") != std::string::npos);
    CHECK(FpBuildAdsPowerPacBlockRule().find("dnsDomainIs(host, '.adspower.net')") !=
        std::string::npos);

    CHECK(FpCdpPermissionSettingForMode("allow") == "granted");
    CHECK(FpCdpPermissionSettingForMode("ask").empty());
    CHECK(FpCdpPermissionSettingForMode("block") == "denied");
    CHECK(FpCdpPermissionSettingForMode("invalid").empty());
    CHECK(FpCdpBuildPermissionCommand(4, "https://example.com", "granted") ==
        "{\"id\":4,\"method\":\"Browser.setPermission\",\"params\":{\"permission\":{\"name\":\"geolocation\"},\"setting\":\"granted\",\"origin\":\"https://example.com\"}}");
    CHECK(FpCdpBuildPermissionCommand(4, "https://example.com", "denied") ==
        "{\"id\":4,\"method\":\"Browser.setPermission\",\"params\":{\"permission\":{\"name\":\"geolocation\"},\"setting\":\"denied\",\"origin\":\"https://example.com\"}}");
    CHECK(FpCdpBuildPermissionCommand(4, "https://example.com", "allow").empty());
    CHECK(FpCdpBuildPermissionCommand(4, "https://example.com", "prompt").empty());
    CHECK(FpCdpBuildGeolocationCommand(5, "31.2304,121.4737,1000") ==
        "{\"id\":5,\"method\":\"Emulation.setGeolocationOverride\",\"params\":{\"latitude\":31.2304,\"longitude\":121.4737,\"accuracy\":1000}}");
    CHECK(FpCdpBuildGeolocationCommand(5, "+1,01,.5") ==
        "{\"id\":5,\"method\":\"Emulation.setGeolocationOverride\",\"params\":{\"latitude\":1,\"longitude\":1,\"accuracy\":0.5}}");
    CHECK(FpCdpBuildGeolocationCommand(5, "1.,-0,1.0") ==
        "{\"id\":5,\"method\":\"Emulation.setGeolocationOverride\",\"params\":{\"latitude\":1,\"longitude\":-0,\"accuracy\":1}}");
    CHECK(FpCdpBuildGeolocationCommand(5, "91,0,100").empty());

    const FpWebRtcResolution forward = FpResolveWebRtc(L"forward", L"104.28.152.166");
    // official setWebRTC：["proxy","forward"] 共用 t.ip -> ext WebRTCAddress（转发也覆盖候选地址）
    CHECK(!forward.disableWebRtc && !forward.disableUdp && forward.address == L"104.28.152.166");
    CHECK(!forward.proxyIpMissing && !forward.proxyIpIgnored);
    CHECK(FpBuildWebRtcSunParams(forward) ==
        "{\"DisableWebRTC\":false,\"WebRTCAddress\":\"104.28.152.166\"}");
    // 转发不填 IP：保持不禁用（见 fp_webrtc.h 注释里的有意差异）
    const FpWebRtcResolution forwardEmpty = FpResolveWebRtc(L"forward", L"");
    CHECK(!forwardEmpty.disableWebRtc && forwardEmpty.address.empty());
    CHECK(FpBuildWebRtcSunParams(forwardEmpty) == "{\"DisableWebRTC\":false}");
    // 转发填了非法 IP：忽略该值但不关 WebRTC
    const FpWebRtcResolution forwardBad = FpResolveWebRtc(L"forward", L"192.0.2.999");
    CHECK(!forwardBad.disableWebRtc && forwardBad.address.empty() && forwardBad.proxyIpIgnored);
    // forward 独有的 STUN/TURN 常量（official main.min.js 133639；两个都是 stun: 不是 turn:）
    CHECK(std::string(FpWebRtcStunServer()) == "stun:stun.l.google.com:19302");

    // disable_udp 官方二选一的判定（main.min.js setWebRTC 的三个条件）
    CHECK(FpBrowserKernelFromDirLeaf("chrome_152") == 152);
    CHECK(FpBrowserKernelFromDirLeaf("flower_100") == 100);
    CHECK(FpBrowserKernelFromDirLeaf("chrome") == 0);
    CHECK(FpBrowserKernelFromDirLeaf("152.0.7977.54") == 0);
    CHECK(FpUdpSocks5PathApplies(true, 152, 20260831));  // 实测环境：chrome_152 + 20260831
    CHECK(!FpUdpSocks5PathApplies(false, 152, 20260831)); // 非 chrome（flower/firefox）
    CHECK(!FpUdpSocks5PathApplies(true, 144, 20260831));  // 内核 < 145
    CHECK(!FpUdpSocks5PathApplies(true, 152, 20260401));  // browserVersion < 20260422

    const FpWebRtcResolution disabled = FpResolveWebRtc(L"disabled", L"");
    CHECK(disabled.disableWebRtc && disabled.address.empty());
    CHECK(!disabled.proxyIpMissing);
    CHECK(FpBuildWebRtcSunParams(disabled) == "{\"DisableWebRTC\":true}");

    const FpWebRtcResolution proxy4 = FpResolveWebRtc(L"proxy", L"203.0.113.8");
    CHECK(!proxy4.disableWebRtc && proxy4.address == L"203.0.113.8");
    CHECK(!proxy4.proxyIpMissing);
    CHECK(FpBuildWebRtcSunParams(proxy4) ==
        "{\"DisableWebRTC\":false,\"WebRTCAddress\":\"203.0.113.8\"}");

    const FpWebRtcResolution proxyTrimmed = FpResolveWebRtc(L"proxy", L" 203.0.113.8 \r\n");
    CHECK(!proxyTrimmed.disableWebRtc && proxyTrimmed.address == L"203.0.113.8");

    const FpWebRtcResolution proxy6 = FpResolveWebRtc(L"proxy", L"2001:db8::8");
    CHECK(!proxy6.disableWebRtc && proxy6.address == L"2001:db8::8");
    CHECK(FpBuildWebRtcSunParams(proxy6) ==
        "{\"DisableWebRTC\":false,\"WebRTCAddress\":\"2001:db8::8\"}");

    const FpWebRtcResolution missing = FpResolveWebRtc(L"proxy", L"  ");
    CHECK(missing.disableWebRtc && missing.address.empty() && missing.proxyIpMissing);
    CHECK(FpBuildWebRtcSunParams(missing) == "{\"DisableWebRTC\":true}");

    const FpWebRtcResolution invalid = FpResolveWebRtc(L"proxy", L"192.0.2.999");
    CHECK(invalid.disableWebRtc && invalid.address.empty() && invalid.proxyIpMissing);

    const FpWebRtcResolution disableUdp = FpResolveWebRtc(L"disable_udp", L"");
    CHECK(!disableUdp.disableWebRtc && disableUdp.disableUdp);

    CHECK(FpNormalizeTimezone("America/Los Angeles") == "America/Los_Angeles");
    CHECK(FpBuildTimeZoneSunParam("America/Los Angeles") ==
        "\"TimeZone\":\"America/Los_Angeles\"");
    CHECK(FpBuildTimeZoneSunParam("").empty());
    CHECK(FpBrowserPlatformTag("Win32") == "Other");
    CHECK(FpBrowserPlatformTag("MacIntel") == "MacOS");
    CHECK(FpBrowserPlatformTag("iPhone") == "iPhone");
    CHECK(FpBrowserPlatformTag("Linux armv8I") == "Android");
    CHECK(FpBuildWebGlConfigJson("Google Inc.", "ANGLE Renderer", "0", "", "") ==
        "{\"UNMASKED_VENDOR_WEBGL\":\"Google Inc.\",\"UNMASKED_RENDERER_WEBGL\":\"ANGLE Renderer\",\"SUPPORTED_EXTENSIONS\":[]}");
    CHECK(FpBuildWebGlConfigJson("Google Inc.", "ANGLE Renderer", "1", "amd", "gcn-5") ==
        "{\"UNMASKED_VENDOR_WEBGL\":\"Google Inc.\",\"UNMASKED_RENDERER_WEBGL\":\"ANGLE Renderer\",\"GPUAdapterInfo\":{\"vendor\":\"amd\",\"architecture\":\"gcn-5\"},\"SUPPORTED_EXTENSIONS\":[]}");
    CHECK(FpBuildWebGlConfigJson("", "ANGLE Renderer", "1", "amd", "gcn-5").empty());

    const auto fullProfile = FpResolveImportSourcePath(
        L"F:\\.ADSPOWER_GLOBAL\\cache\\k1ds12lu_hyg6dd\\",
        L"1111_local", true, true);
    CHECK(fullProfile.directProfilePath);
    CHECK(fullProfile.profilePath == L"F:\\.ADSPOWER_GLOBAL\\cache\\k1ds12lu_hyg6dd");

    const auto parentWithUnderscore = FpResolveImportSourcePath(
        L"F:\\user_cache", L"1111_local", true, false);
    CHECK(!parentWithUnderscore.directProfilePath);
    CHECK(parentWithUnderscore.profilePath == L"F:\\user_cache\\1111_local");

    const auto currentProfilePath = FpResolveImportSourcePath(
        L"F:\\cache\\1111_local", L"1111_local", true, false);
    CHECK(currentProfilePath.directProfilePath);
    CHECK(currentProfilePath.profilePath == L"F:\\cache\\1111_local");

    // 噪声开关真值优先级：ui > static 低位键 > official 种子存在性
    CHECK(FpResolveNoiseSwitch("\"0\"", "\"1\"", true) == "0");
    CHECK(FpResolveNoiseSwitch("", "\"1\"", false) == "1");
    CHECK(FpResolveNoiseSwitch("\"0\"", "", true) == "0");
    CHECK(FpResolveNoiseSwitch("", "", true) == "1");
    CHECK(FpResolveNoiseSwitch("", "", false) == "0");
    CHECK(FpBuildNoiseSunParams(true, true, true, true, "fbcc", "21", "3063") ==
        "{\"CanvasMark\":\"fbcc\",\"WebGLMark\":\"fbcc\",\"AudioFp\":21,\"ClientRectFp\":3063}");
    CHECK(FpBuildNoiseSunParams(true, false, false, false, "fbcc", "21", "3063") ==
        "{\"CanvasMark\":\"fbcc\"}");
    CHECK(FpBuildNoiseSunParams(false, false, false, false, "fbcc", "21", "3063").empty());

    // 系统门控（与指纹页 F_OS 一致）
    CHECK(FpOsSupportsFlash("win"));
    CHECK(FpOsSupportsFlash("mac"));
    CHECK(!FpOsSupportsFlash("linux"));
    CHECK(!FpOsSupportsFlash("ios"));
    CHECK(FpOsSupportsMobileExtras("android"));
    CHECK(FpOsSupportsMobileExtras("ios"));
    CHECK(!FpOsSupportsMobileExtras("win"));
    CHECK(FpOsIsAndroid("android") && FpOsIsIos("ios") && !FpOsIsIos("linux"));

    // 网络类型（official normalize/get/apply）
    CHECK(FpNormalizeNetworkInformationType("3") == "0");
    CHECK(FpNormalizeNetworkInformationType(" 2 ") == "2");
    CHECK(FpNetworkChromeType("1") == "wifi");
    CHECK(FpNetworkChromeType("0").empty());
    CHECK(FpBuildNetworkInformationStatic("1") == "{\"enabled\":true,\"type\":\"wifi\"}");
    CHECK(FpBuildNetworkInformationStatic("0").empty());
    CHECK(FpBuildAndroidBlinkFeatureValue() == "\"NetworkInformation,NetInfoDownlinkMax\"");

    // 陀螺仪 / 设备方向 / DeviceMotion（official setGyroscope）
    CHECK(FpBuildGyroscopeStaticJson().find("0.15") != std::string::npos);
    CHECK(FpBuildDeviceOrientationStaticJson("fbcc").find("absolute\":false") != std::string::npos);
    CHECK(FpBuildDeviceMotionStaticJson().find("9.78") != std::string::npos);

    // Offline profile data remains authoritative and is applied to the browser
    // without fetching AdsPower data.
    CHECK(FpBuildGeopositionValue(" 31.2304 ", "121.4737", "1000") ==
        "31.2304,121.4737,1000");
    CHECK(FpBuildGeopositionValue("-90", "-180", "0") == "-90,-180,0");
    CHECK(FpBuildGeopositionValue("91", "0", "100").empty());
    CHECK(FpBuildGeopositionValue("0", "181", "100").empty());
    CHECK(FpBuildGeopositionValue("0", "0", "nan").empty());
    CHECK(FpNormalizeGeoposition("31.2304,121.4737,1000") ==
        "31.2304,121.4737,1000");
    CHECK(FpNormalizeGeoposition("invalid,121.4737,1000").empty());
    CHECK(FpResolveGeoposition("31.2304", "121.4737", "1000",
        "0,0,10", "1,1,10") == "31.2304,121.4737,1000");
    CHECK(FpResolveGeoposition("", "", "", "31.2304,121.4737,1000",
        "1,1,10") == "31.2304,121.4737,1000");
    CHECK(FpResolveGeoposition("", "", "", "invalid", "1,1,10") == "1,1,10");
    CHECK(FpResolveGeolocationSetting("allow", "block", "ask") == "allow");
    CHECK(FpResolveGeolocationSetting("invalid", "block", "ask") == "block");
    CHECK(FpResolveGeolocationSetting("", "invalid", "ask") == "ask");
    CHECK(FpResolveGeolocationSetting("", "invalid", "unset").empty());

    const std::wstring ua = L"Mozilla/5.0 (Windows NT 10.0; Win64; x64)";
    CHECK(FpBuildUserAgentArg(ua) == L"\"--user-agent=Mozilla/5.0 (Windows NT 10.0; Win64; x64)\"");
    CHECK(FpBuildUserAgentArg(L"").empty());
    CHECK(FpBuildUserAgentArg(L"ua \"quoted\"") == L"\"--user-agent=ua \\\"quoted\\\"\"");
    CHECK(FpExtractUserAgentVersion(
        "Mozilla/5.0 Chrome/139.0.7258.155 Safari/537.36") == "139");
    CHECK(FpExtractUserAgentVersion("Mozilla/5.0 CriOS/128.0.6613.98 Mobile") == "128");
    CHECK(FpExtractUserAgentVersion("Mozilla/5.0 Firefox/128.0") == "128");
    CHECK(FpExtractUserAgentVersion("Mozilla/5.0 Chrome/x.y").empty());
    const std::string profileUa =
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/157.0.8103.15 Safari/537.36";
    const std::string profileUaRaw = FpBrowserConfigJsonQuote(profileUa);
    const std::string persistedUa = FpJsonSet("{}", "ua", profileUaRaw);
    CHECK(FpJsonGet(persistedUa, "ua") == profileUaRaw);
    CHECK(FpExtractUserAgentVersion(profileUa) == "157");

    CHECK(FpNormalizeBrowserDirectory(L"  C:\\profiles\\SunBrowser.exe  ") ==
        L"C:\\profiles");
    CHECK(FpResolveProfileBrowserDirectory(L"D:\\profile\\chrome_121",
        L"E:\\configured\\chrome_152", L"F:\\global\\chrome_152") ==
        L"D:\\profile\\chrome_121");
    CHECK(FpResolveProfileBrowserDirectory(L"", L"E:\\configured\\chrome_152",
        L"F:\\global\\chrome_152") == L"E:\\configured\\chrome_152");
    CHECK(FpResolveProfileBrowserDirectory(L"", L"", L"F:\\global\\chrome_152") ==
        L"F:\\global\\chrome_152");
    CHECK(FpBrowserFamilyFromDirectory(L"D:\\profile\\flower_100") == "flower");
    CHECK(FpBrowserFamilyFromDirectory(L"D:\\profile\\chrome_121") == "sun");
    CHECK(FpBrowserFamilyFromDirectory(L"D:\\profile\\chrome_121\\121.0.6167.0") == "sun");
    CHECK(FpBrowserPackageDirectoryLeaf(L"D:\\profile\\chrome_121\\121.0.6167.0") ==
        L"chrome_121");
    CHECK(FpBrowserKernelLabelFromDirectory(L"D:\\profile\\flower_100") == "firefox128");
    CHECK(FpBrowserKernelLabelFromDirectory(L"D:\\profile\\chrome_121") == "chrome121");
    CHECK(FpBrowserKernelLabelFromDirectory(L"D:\\profile\\chrome_121\\121.0.6167.0") == "chrome121");

    CHECK(!FpShouldUseDeviceOrientationRanges(147, 20260831));
    CHECK(!FpShouldUseDeviceOrientationRanges(148, 20260701));
    CHECK(FpShouldUseDeviceOrientationRanges(148, 20260702));
    CHECK(FpBuildDeviceOrientationStaticJson(1.24, -2.34, 3.56) ==
        "{\"alpha\":1.2,\"beta\":-2.3,\"gamma\":3.6,\"absolute\":false}");
    CHECK(FpBuildDeviceOrientationRangeJson(10.2, 10.0, -3.0, -4.0, 2.0, 1.0) ==
        "{\"alpha\":[10.0,10.2],\"beta\":[-4.0,-3.0],"
        "\"gamma\":[1.0,2.0],\"absolute\":false}");

    const std::string cachedMedia = "[{\"kind\":\"audioinput\",\"label\":\"preset mic\"}]";
    const std::string generatedMedia = "[{\"kind\":\"audioinput\",\"label\":\"fallback mic\"}]";
    CHECK(FpBuildEmptyMediaDevicesJson() ==
        "[{\"kind\":\"audioinput\",\"label\":\"\"},"
        "{\"kind\":\"videoinput\",\"label\":\"\"},"
        "{\"kind\":\"audiooutput\",\"label\":\"\"}]");
    CHECK(FpSelectMediaDevicesPreset("0", cachedMedia, generatedMedia) == cachedMedia);
    CHECK(FpSelectMediaDevicesPreset("2", cachedMedia, generatedMedia) == cachedMedia);
    CHECK(FpSelectMediaDevicesPreset("0", "", generatedMedia).empty());
    CHECK(FpSelectMediaDevicesPreset("1", "[]", generatedMedia) == generatedMedia);
    CHECK(FpSelectMediaDevicesPreset("1", "", generatedMedia) == generatedMedia);

    const std::string cachedVoices =
        "[{\"voiceURI\":\"voice-en\",\"lang\":\"en-US\",\"default\":true,\"localService\":true},"
        "{\"voiceURI\":\"voice-fr\",\"lang\":\"fr-FR\",\"default\":true,\"localService\":true}]";
    CHECK(FpBuildSpeechVoicesJson(cachedVoices, "en-US,en", false) ==
        "[{\"voiceURI\":\"voice-en\",\"lang\":\"en-US\",\"default\":true,\"localService\":true},"
        "{\"voiceURI\":\"voice-fr\",\"lang\":\"fr-FR\",\"default\":false,\"localService\":false}]");
    CHECK(FpBuildSpeechVoicesJson(cachedVoices, "en-AU,en", false) ==
        "[{\"voiceURI\":\"voice-en\",\"lang\":\"en-US\",\"default\":true,\"localService\":true},"
        "{\"voiceURI\":\"voice-fr\",\"lang\":\"fr-FR\",\"default\":false,\"localService\":false}]");
    CHECK(FpBuildSpeechVoicesJson(cachedVoices, "zh-CN", true) == "[]");
    CHECK(FpBuildSpeechVoicesJson(cachedVoices, "zh-CN", false) ==
        "[{\"voiceURI\":\"voice-en\",\"lang\":\"en-US\",\"default\":false,\"localService\":false},"
        "{\"voiceURI\":\"voice-fr\",\"lang\":\"fr-FR\",\"default\":false,\"localService\":false}]");
    CHECK(FpBuildSpeechVoicesJson("", "en-US", true) == "[]");
    CHECK(FpBuildSpeechVoicesJson("invalid", "en-US", false).empty());

    // ClientHints -> UserAgentMetadata（official setClientHints）
    CHECK(FpBuildUserAgentMetadataJson("Windows", "10.0.0", "x86", "", "0", "", "") ==
        "{\"platform\":\"Windows\",\"platformVersion\":\"10.0.0\",\"architecture\":\"x86\","
        "\"model\":\"\",\"mobile\":false}");
    CHECK(FpBuildUserAgentMetadataJson("Linux armv8I", "10", "arm", "Pixel", "1", "64", "1") ==
        "{\"platform\":\"Linux armv8I\",\"platformVersion\":\"10\",\"architecture\":\"arm\","
        "\"model\":\"Pixel\",\"mobile\":true,\"bitness\":\"64\",\"wow64\":true}");

    // Flash / MaxTouchPoints / 种子
    CHECK(FpBuildFlashSettingSunParam("block") == "\"FlashPluginSetting\":\"block\"");
    CHECK(FpBuildFlashSettingSunParam("allow") == "\"FlashPluginSetting\":\"allow\"");
    CHECK(FpBuildFlashSettingSunParam("off").empty());
    CHECK(FpNormalizeMaxTouchPoints("12") == "12");
    CHECK(FpNormalizeMaxTouchPoints("x") == "0");
    CHECK(FpNormalizeMaxTouchPoints("0123") == "0");
    CHECK(FpSeedFromFbcc("abc", 1, 9999) >= 1);
    CHECK(FpSeedFromFbcc("abc", 1, 9999) <= 9999);
    CHECK(FpSeedFromFbcc("abc", -10000, 9999) >= -10000);
    CHECK(FpSeedFromFbcc("abc", -10000, 9999) <= 9999);

    // 系统 -> official 取值集：initBrowser.platform 与 clientHints.platform 是两张表
    CHECK(FpOsToOfficialPlatform("win") == "Win32");
    CHECK(FpOsToOfficialPlatform("mac") == "MacIntel");
    CHECK(FpOsToOfficialPlatform("linux") == "Linux x86_64");
    CHECK(FpOsToOfficialPlatform("android") == "Linux armv8I");
    CHECK(FpOsToOfficialPlatform("ios") == "iPhone");
    CHECK(FpOsToChPlatform("win") == "Windows");
    CHECK(FpOsToChPlatform("mac") == "macOS");
    CHECK(FpOsToChPlatform("linux") == "Linux");
    CHECK(FpOsToChPlatform("android") == "Android");
    CHECK(FpOsToChPlatform("ios") == "iPhone");
    CHECK(FpOsToChArchitecture("win") == "x86");
    CHECK(FpOsToChArchitecture("android") == "arm");
    CHECK(FpOsToChArchitecture("ios") == "arm");
    CHECK(FpOsToChPlatformVersion("win") == "10.0.0");
    CHECK(FpOsToChPlatformVersion("mac") == "10.15.7");
    CHECK(FpOsToChPlatformVersion("android") == "14.0.0");
    CHECK(FpOsToChPlatformVersion("linux").empty());
    CHECK(FpOsToChModel("android") == "Pixel 8");  // 与 UA 预设机型一致
    CHECK(FpOsToChModel("win").empty());
    CHECK(FpOsToChMobile("android") == "1");
    CHECK(FpOsToChMobile("ios") == "1");
    CHECK(FpOsToChMobile("mac") == "0");
    CHECK(FpChMatchesOs("win", "Windows"));
    CHECK(FpChMatchesOs("mac", "macOS"));
    CHECK(!FpChMatchesOs("win", "Android"));
    CHECK(!FpChMatchesOs("win", ""));

    // ---- Cookie：规范化 / 明文转换 / Chrome 时间 / sameSite（fp_cookies.h 纯函数）----
    CHECK(FpNormalizeCookiesJson("not json").empty());
    CHECK(FpNormalizeCookiesJson("[{}]") == "[]");           // 无效元素丢弃
    CHECK(FpNormalizeCookiesJson("[]") == "[]");
    {
        int dropped = 0;
        const std::string n = FpNormalizeCookiesJson(
            "[{\"name\":\"a\",\"value\":\"b\"}]", &dropped);
        CHECK(dropped == 0);
        auto p = FpCookieArraySplit(n);
        CHECK(p.size() == 1);
        CHECK(FpCookieGetStr(p[0], "name") == "a");
        CHECK(FpCookieGetStr(p[0], "path") == "/");
        CHECK(FpCookieGetBool(p[0], "session", false) == true);
        CHECK(FpCookieGetBool(p[0], "httpOnly", true) == false);
        CHECK(FpCookieGetStr(p[0], "sameSite") == "unspecified");
    }
    {
        const std::string n = FpNormalizeCookiesJson(
            "[{\"name\":\"a\",\"value\":\"v\",\"domain\":\".x.com\",\"expires\":1700000000,"
            "\"secure\":true,\"httpOnly\":true}]");
        auto p = FpCookieArraySplit(n);
        CHECK(p.size() == 1);
        CHECK(FpCookieGetStr(p[0], "domain") == ".x.com");
        CHECK(FpCookieGetBool(p[0], "hostOnly", true) == false); // .开头 = 域 cookie
        CHECK(FpCookieGetInt(p[0], "expires", 0) == 1700000000);
        CHECK(FpCookieGetBool(p[0], "session", true) == false);
        CHECK(FpCookieGetBool(p[0], "secure", false) == true);
    }
    {
        const std::string n = FpNormalizeCookiesJson(
            "[{\"name\":\"a\",\"value\":\"v\",\"domain\":\"x.com\"}]");
        CHECK(FpCookieGetBool(FpCookieArraySplit(n)[0], "hostOnly", false) == true);
    }
    // value 含 } / 引号时不得截断
    {
        const std::string n = FpNormalizeCookiesJson("[{\"name\":\"a\",\"value\":\"x}y\\\"z\"}]");
        auto p = FpCookieArraySplit(n);
        CHECK(p.size() == 1);
        CHECK(FpCookieGetStr(p[0], "value") == "x}y\"z");
    }
    // 明文 -> JSON：逐行 Name=Value
    {
        int cnt = 0;
        const std::string n = FpCookiesTextToJson("sid=abc123\nfoo=bar\n", &cnt);
        CHECK(cnt == 2);
        auto p = FpCookieArraySplit(n);
        if (p.size() != 2)
            std::cerr << "cookie debug parts=" << p.size() << " n=[" << n << "]\n";
        CHECK(p.size() == 2);
        CHECK(FpCookieGetStr(p[0], "name") == "sid");
        CHECK(FpCookieGetStr(p[0], "value") == "abc123");
        CHECK(FpCookieGetStr(p[1], "name") == "foo");
        CHECK(FpCookieGetStr(p[1], "value") == "bar");
    }
    // 明文 -> JSON：Cookie 头
    {
        int cnt = 0;
        const std::string n = FpCookiesTextToJson("Cookie: a=1; b=2", &cnt);
        CHECK(cnt == 2);
        auto p = FpCookieArraySplit(n);
        CHECK(FpCookieGetStr(p[0], "name") == "a");
        CHECK(FpCookieGetStr(p[0], "value") == "1");
        CHECK(FpCookieGetStr(p[1], "name") == "b");
    }
    // 明文 -> JSON：Netscape 七列（secure 在第 4 列，过期在第 5 列）
    {
        int cnt = 0;
        const std::string n = FpCookiesTextToJson(
            ".example.com\tTRUE\t/\tTRUE\t1893456000\tsid\txyz", &cnt);
        CHECK(cnt == 1);
        auto p = FpCookieArraySplit(n);
        CHECK(FpCookieGetStr(p[0], "domain") == ".example.com");
        CHECK(FpCookieGetStr(p[0], "name") == "sid");
        CHECK(FpCookieGetBool(p[0], "secure", false) == true);
        CHECK(FpCookieGetInt(p[0], "expires", 0) == 1893456000);
    }
    // 明文 -> JSON：#HttpOnly 行，'#' 注释行跳过
    {
        int cnt = 0;
        const std::string n = FpCookiesTextToJson(
            "# Netscape HTTP Cookie File\n#HttpOnly\t.ex.com\tFALSE\t/\tFALSE\t100\tk\tv", &cnt);
        CHECK(cnt == 1);
        auto p = FpCookieArraySplit(n);
        CHECK(FpCookieGetStr(p[0], "domain") == ".ex.com");
        CHECK(FpCookieGetBool(p[0], "httpOnly", false) == true);
        CHECK(FpCookieGetInt(p[0], "expires", 0) == 100);
    }
    // 已是 JSON 数组则透传
    CHECK(FpCookieArraySplit(FpCookiesTextToJson("[{\"name\":\"a\",\"value\":\"b\"}]")).size() == 1);
    CHECK(FpCookiesTextToJson("") == "[]");

    // Chrome 时间（µs since 1601-01-01）与 unix 秒互转：1970 = 1601 + 11644473600s
    CHECK(FpCookiesChromeFromUnixSec(0) == 0);
    CHECK(FpCookiesUnixFromChromeUs(0) == 0);
    CHECK(FpCookiesChromeFromUnixSec(1700000000LL) == 13344473600LL * 1000000LL);
    CHECK(FpCookiesChromeFromUnixSec(1700000000LL) > 0);
    CHECK(FpCookiesUnixFromChromeUs(FpCookiesChromeFromUnixSec(1700000000LL)) == 1700000000LL);
    CHECK(FpCookiesUnixFromChromeUs(1000) == 0); // 1601 年附近的值归 0
    // sameSite 双向（main.min.js h={"-1":"unspecified",0:"no_restriction",1:"lax",2:"strict"}）
    CHECK(FpCookiesSameSiteToStr(0) == "no_restriction");
    CHECK(FpCookiesSameSiteToStr(1) == "lax");
    CHECK(FpCookiesSameSiteToStr(2) == "strict");
    CHECK(FpCookiesSameSiteToStr(-1) == "unspecified");
    CHECK(FpCookiesSameSiteToInt("lax") == 1);
    CHECK(FpCookiesSameSiteToInt("Strict") == 2);
    CHECK(FpCookiesSameSiteToInt("none") == 0);
    CHECK(FpCookiesSameSiteToInt("Unspecified") == -1);
    CHECK(FpCookiesSameSiteToInt("") == -1);

    // sing-box runtime transformation keeps the source input intact after path normalization.
    const std::string mixedConfig = R"json({
      "inbounds": [{"type":"mixed","tag":"socks","listen":"0.0.0.0","listen_port":1208}],
      "outbounds": [{"type":"direct","tag":"proxy"}],
      "experimental": {
        "cache_file": {"enabled":true,"path":"shared-cache.db","store_fakeip":false},
        "clash_api": {"external_controller":"127.0.0.1:1210"}
      }
    })json";
    SingBoxConfigInfo sbInfo{};
    std::string sbError;
    CHECK(SbParseConfig(mixedConfig, sbInfo, sbError));
    CHECK(sbInfo.inboundType == "mixed" && sbInfo.inboundListen == "0.0.0.0");
    CHECK(sbInfo.listenPort == 1208 && sbInfo.controller == "127.0.0.1:1210");
    CHECK(sbInfo.cachePath == "shared-cache.db");

    std::string portUpdatedConfig;
    uint16_t requestedListenPort = 0;
    bool listenPortChanged = false;
    CHECK(SbUpdateListenPortConfig(mixedConfig, "1308", portUpdatedConfig,
        requestedListenPort, listenPortChanged, sbError));
    CHECK(requestedListenPort == 1308 && listenPortChanged);
    SingBoxConfigInfo portUpdatedInfo{};
    CHECK(SbParseConfig(portUpdatedConfig, portUpdatedInfo, sbError));
    CHECK(portUpdatedInfo.listenPort == 1308 && portUpdatedInfo.inboundListen == "0.0.0.0");
    CHECK(portUpdatedInfo.controller == "127.0.0.1:1210");
    CHECK(portUpdatedInfo.cachePath == "shared-cache.db");
    CHECK(portUpdatedConfig.find("\"tag\":\"proxy\"") != std::string::npos);
    CHECK(sbInfo.listenPort == 1208 && mixedConfig.find("\"listen_port\":1208") != std::string::npos);
    CHECK(SbUpdateListenPortConfig(mixedConfig, "1208", portUpdatedConfig,
        requestedListenPort, listenPortChanged, sbError));
    CHECK(requestedListenPort == 1208 && !listenPortChanged && portUpdatedConfig == mixedConfig);

    const char* invalidListenPorts[] = { "", "0", "65536", "-1", "12x", " 1208" };
    for (const char* invalidPort : invalidListenPorts) {
        std::string rejectedConfig;
        requestedListenPort = 99;
        listenPortChanged = true;
        CHECK(!SbUpdateListenPortConfig(mixedConfig, invalidPort, rejectedConfig,
            requestedListenPort, listenPortChanged, sbError));
        CHECK(rejectedConfig == mixedConfig && requestedListenPort == 0 && !listenPortChanged);
    }
    CHECK(!SbUpdateListenPortConfig("not-json", "1308", portUpdatedConfig,
        requestedListenPort, listenPortChanged, sbError));
    CHECK(!SbUpdateListenPortConfig(
        R"json({"inbounds":[],"outbounds":[{"type":"direct"}]})json", "1308",
        portUpdatedConfig, requestedListenPort, listenPortChanged, sbError));
    CHECK(!SbUpdateListenPortConfig(
        R"json({"inbounds":[{"type":"mixed","listen_port":1208},{"type":"socks","listen_port":1080}]})json",
        "1308", portUpdatedConfig, requestedListenPort, listenPortChanged, sbError));

    // An external cache path is repaired into the profile config directory and JSON-escaped.
    const std::string cachePathConfig = R"json({
      "inbounds":[{"type":"mixed","listen":"0.0.0.0","listen_port":1208}],
      "experimental":{"cache_file":{"enabled":true,"path":"F:\\软件\\v2rayN\\bin\\cache.db"}}
    })json";
    const std::string profileConfigPath = R"(F:\AD\cache\profile\config.json)";
    std::string repairedJson, repairedCachePath;
    bool cachePathChanged = false;
    CHECK(SbNormalizeCacheFilePath(cachePathConfig, profileConfigPath,
        repairedJson, repairedCachePath, cachePathChanged, sbError));
    CHECK(cachePathChanged);
    CHECK(repairedCachePath == R"(F:\AD\cache\profile\cache.db)");
    CHECK(repairedJson.find(R"("path":"F:\\AD\\cache\\profile\\cache.db")") != std::string::npos);
    SingBoxConfigInfo repairedInfo{};
    CHECK(SbParseConfig(repairedJson, repairedInfo, sbError));
    CHECK(repairedInfo.cachePath == repairedCachePath);
    std::string alreadyLocalJson, alreadyLocalPath;
    cachePathChanged = true;
    CHECK(SbNormalizeCacheFilePath(repairedJson, profileConfigPath,
        alreadyLocalJson, alreadyLocalPath, cachePathChanged, sbError));
    CHECK(!cachePathChanged && alreadyLocalJson == repairedJson);
    const std::string relativeCacheConfig = R"json({
      "inbounds":[{"type":"socks","listen_port":1080}],
      "experimental":{"cache_file":{"enabled":true,"path":"cache.db"}}
    })json";
    CHECK(SbNormalizeCacheFilePath(relativeCacheConfig, profileConfigPath,
        alreadyLocalJson, alreadyLocalPath, cachePathChanged, sbError));
    CHECK(!cachePathChanged && alreadyLocalPath == "cache.db");

    std::string sbRuntime;
    CHECK(SbBuildRuntimeConfig(mixedConfig, 1308, 1310,
        "F:\\AD\\cache\\profile\\sing-box-cache.db", "test-secret",
        sbRuntime, sbError));
    SingBoxConfigInfo sbRuntimeInfo{};
    CHECK(SbParseConfig(sbRuntime, sbRuntimeInfo, sbError));
    CHECK(sbRuntimeInfo.inboundType == "mixed");
    CHECK(sbRuntimeInfo.inboundListen == "127.0.0.1" && sbRuntimeInfo.listenPort == 1308);
    CHECK(sbRuntimeInfo.controller == "127.0.0.1:1310");
    CHECK(sbRuntimeInfo.apiSecret == "test-secret");
    CHECK(sbRuntimeInfo.cachePath == "F:\\AD\\cache\\profile\\sing-box-cache.db");
    CHECK(sbRuntime.find("\"tag\":\"proxy\"") != std::string::npos);
    CHECK(sbInfo.listenPort == 1208 && sbInfo.controller == "127.0.0.1:1210");

    const std::string socksConfig = R"json({
      "inbounds":[{"type":"socks","listen":"127.0.0.1","listen_port":1080}],
      "outbounds":[{"type":"direct"}]
    })json";
    CHECK(SbParseConfig(socksConfig, sbInfo, sbError));
    CHECK(sbInfo.inboundType == "socks" && sbInfo.listenPort == 1080);
    CHECK(SbUpdateListenPortConfig(socksConfig, "2080", portUpdatedConfig,
        requestedListenPort, listenPortChanged, sbError));
    CHECK(requestedListenPort == 2080 && listenPortChanged);
    CHECK(SbParseConfig(portUpdatedConfig, portUpdatedInfo, sbError));
    CHECK(portUpdatedInfo.inboundType == "socks" && portUpdatedInfo.listenPort == 2080);
    CHECK(SbBuildRuntimeConfig(socksConfig, 1081, 1311,
        "F:\\AD\\cache\\profile2\\sing-box-cache.db", "second-secret",
        sbRuntime, sbError));
    CHECK(SbParseConfig(sbRuntime, sbRuntimeInfo, sbError));
    CHECK(sbRuntimeInfo.listenPort == 1081 && sbRuntimeInfo.controller == "127.0.0.1:1311");
    CHECK(sbRuntimeInfo.apiSecret == "second-secret");

    CHECK(!SbParseConfig("not-json", sbInfo, sbError));
    CHECK(!SbParseConfig(R"json({"inbounds":[],"outbounds":[{"type":"direct"}]})json", sbInfo, sbError));
    CHECK(!SbParseConfig(R"json({"inbounds":[{"type":"mixed","listen_port":1080},{"type":"socks","listen_port":1081}]})json", sbInfo, sbError));

    // Save Proxy persists only the proxy fields and static ProxyChain immediately.
    const std::string priorUi =
        R"json({"remark":"keep remark","ua":"keep ua","proxyType":"http","proxyHost":"old","proxyPort":"80"})json";
    const std::string priorStatic =
        R"json({"UserId":123,"DeviceName":"keep device","ProxyChain":[{"scheme":"http"}]})json";
    FpProxyJsonPair proxySaved{};
    std::string proxySaveError;
    CHECK(FpBuildProxySaveJson(priorUi, priorStatic, "sing-box", "127.0.0.1",
        "1208", "", "", proxySaved, proxySaveError));
    CHECK(FpJsonGet(proxySaved.uiJson, "proxyType") == "\"sing-box\"");
    CHECK(FpJsonGet(proxySaved.uiJson, "proxyHost") == "\"127.0.0.1\"");
    CHECK(FpJsonGet(proxySaved.uiJson, "proxyPort") == "\"1208\"");
    CHECK(FpJsonGet(proxySaved.uiJson, "remark") == "\"keep remark\"");
    CHECK(FpJsonGet(proxySaved.uiJson, "ua") == "\"keep ua\"");
    CHECK(FpJsonGet(proxySaved.staticJson, "DeviceName") == "\"keep device\"");
    const std::string savedChain = FpJsonGet(proxySaved.staticJson, "ProxyChain");
    CHECK(savedChain.find("\"scheme\":\"socks5\"") != std::string::npos);
    CHECK(savedChain.find("\"host\":\"127.0.0.1\"") != std::string::npos);
    CHECK(savedChain.find("\"port\":\"1208\"") != std::string::npos);

    CHECK(FpBuildProxySaveJson(proxySaved.uiJson, proxySaved.staticJson, "http",
        "198.51.100.2", "3128", "ali\"ce", "p\\ass", proxySaved, proxySaveError));
    CHECK(FpJsonGet(proxySaved.uiJson, "proxyType") == "\"http\"");
    CHECK(FpJsonGet(proxySaved.uiJson, "proxyUser") == R"("ali\"ce")");
    CHECK(FpJsonGet(proxySaved.uiJson, "proxyPass") == R"("p\\ass")");
    const std::string httpChain = FpJsonGet(proxySaved.staticJson, "ProxyChain");
    CHECK(httpChain.find("\"scheme\":\"http\"") != std::string::npos);
    CHECK(httpChain.find(R"("account":"ali\"ce")") != std::string::npos);
    CHECK(httpChain.find(R"("password":"p\\ass")") != std::string::npos);
    CHECK(!FpBuildProxySaveJson("broken", priorStatic, "http", "host", "80", "", "",
        proxySaved, proxySaveError));

    ::WSACleanup();
    return 0;
}
