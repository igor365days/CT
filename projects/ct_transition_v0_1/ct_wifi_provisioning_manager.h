#pragma once

// COMMON Wi-Fi provisioning manager.
// All public calls and state-machine work run in the Arduino COMMON loop context.
// BLE callbacks must only enqueue data; they must not call this API directly.

#include <WiFi.h>
#include <string.h>
#include <stdio.h>

enum class CommonWiFiScanState : uint8_t
{
    IDLE,
    SCANNING,
    COMPLETE,
    FAILED
};

struct CommonWiFiNetworkInfo
{
    char ssid[33];
    int32_t rssi;
    uint8_t channel;
    uint8_t encryption;
};

enum class CommonProvisioningSubmitResult : uint8_t
{
    ACCEPTED,
    BUSY,
    INVALID_REQUEST,
    STORAGE_UNAVAILABLE,
    PROFILE_CAPACITY_REQUIRES_SELECTION
};

enum class CommonProvisioningState : uint8_t
{
    IDLE,
    VALIDATING,
    CONNECTING,
    COMMITTING,
    SUCCEEDED,
    FAILED,
    CANCELLED
};

enum CommonProvisioningError : int
{
    COMMON_PROVISIONING_ERROR_NONE = 0,
    COMMON_PROVISIONING_ERROR_INVALID_NETWORK_CONFIG = 1,
    COMMON_PROVISIONING_ERROR_AUTH_OR_ASSOCIATION = 2,
    COMMON_PROVISIONING_ERROR_NO_IP = 3,
    COMMON_PROVISIONING_ERROR_PROFILE_STORAGE = 4,
    COMMON_PROVISIONING_ERROR_INTERNAL = 5
};

struct CommonWiFiProvisioningRequest
{
    char ssid[33];
    char password[64];
    bool dhcp;
    char ip[16];
    char subnet[16];
    char gateway[16];
    char dns[16];
    int8_t replacementProfileIndex;
};

struct CommonProvisioningStatus
{
    uint32_t requestId;
    CommonProvisioningState state;
    int errorCode;
    bool profilePersisted;
};

static const uint8_t COMMON_WIFI_SCAN_RESULT_LIMIT = 8;
static const uint32_t COMMON_WIFI_PROVISIONING_TIMEOUT_MS = 25000;
static const uint32_t COMMON_WIFI_SCAN_TIMEOUT_MS = 20000;

static struct
{
    CommonWiFiScanState state = CommonWiFiScanState::IDLE;
    uint32_t id = 0;
    uint8_t count = 0;
    CommonWiFiNetworkInfo results[COMMON_WIFI_SCAN_RESULT_LIMIT];
    wifi_mode_t previousMode = WIFI_MODE_NULL;
    uint32_t startedAt = 0;
} commonWiFiScan;

static struct
{
    CommonProvisioningStatus status = {0, CommonProvisioningState::IDLE,
                                       COMMON_PROVISIONING_ERROR_NONE, false};
    uint32_t nextId = 1;
    uint32_t startedAt = 0;
    int8_t replacementIndex = -1;
    String previousSsid;
    String previousPassword;
    bool previousDhcp = true;
    String previousIp;
    String previousSubnet;
    String previousGateway;
    String previousDns;
    wifi_mode_t previousMode = WIFI_AP;
} commonWiFiProvisioning;

static bool commonWiFiProvisioningIsActive()
{
    return commonWiFiProvisioning.status.state == CommonProvisioningState::CONNECTING
        || commonWiFiProvisioning.status.state == CommonProvisioningState::COMMITTING;
}

static bool commonWiFiProvisioningIsSetupMode()
{
    return currentMode == "SETUP" || currentMode == "RECOVERY";
}

static void commonWiFiProvisioningRestoreSetupAP()
{
    // The provisioning API is accepted only while COMMON owns Setup/Recovery AP.
    // Switching AP+STA back to AP keeps the existing AP service alive.
    WiFi.disconnect(false, false);
    WiFi.mode(commonWiFiProvisioning.previousMode);
}

static void commonWiFiScanFinish(bool success)
{
    commonWiFiScan.count = 0;
    if (success)
    {
        const int found = WiFi.scanComplete();
        if (found >= 0)
        {
            // Consider all discovered networks and retain only the eight strongest.
            // Results remain sorted by RSSI, strongest first.
            for (int i = 0; i < found; ++i)
            {
                String ssid = WiFi.SSID(i);
                if (ssid.length() == 0 || ssid == deviceId) continue;

                CommonWiFiNetworkInfo candidate = {};
                size_t length = ssid.length();
                if (length > sizeof(candidate.ssid) - 1) length = sizeof(candidate.ssid) - 1;
                memcpy(candidate.ssid, ssid.c_str(), length);
                candidate.ssid[length] = '\0';
                candidate.rssi = WiFi.RSSI(i);
                candidate.channel = WiFi.channel(i);
                candidate.encryption = (uint8_t)WiFi.encryptionType(i);

                uint8_t insertAt = 0;
                while (insertAt < commonWiFiScan.count
                    && commonWiFiScan.results[insertAt].rssi >= candidate.rssi)
                {
                    ++insertAt;
                }

                if (insertAt >= COMMON_WIFI_SCAN_RESULT_LIMIT)
                    continue;

                uint8_t newCount = commonWiFiScan.count;
                if (newCount < COMMON_WIFI_SCAN_RESULT_LIMIT)
                    ++newCount;

                for (int move = (int)newCount - 1; move > (int)insertAt; --move)
                    commonWiFiScan.results[move] = commonWiFiScan.results[move - 1];

                commonWiFiScan.results[insertAt] = candidate;
                commonWiFiScan.count = newCount;
            }
        }
        else
        {
            success = false;
        }
    }

    WiFi.scanDelete();
    WiFi.mode(commonWiFiScan.previousMode);
    commonWiFiScan.state = success ? CommonWiFiScanState::COMPLETE : CommonWiFiScanState::FAILED;
}

bool commonWiFiScanStart(uint32_t& scanId)
{
    if (commonWiFiScan.state == CommonWiFiScanState::SCANNING
        || commonWiFiProvisioningIsActive()
        || !commonWiFiProvisioningIsSetupMode())
        return false;

    wifi_mode_t mode = WiFi.getMode();
    if (mode != WIFI_AP && mode != WIFI_AP_STA) return false;

    commonWiFiScan.previousMode = mode;
    commonWiFiScan.id = commonWiFiScan.id + 1;
    if (commonWiFiScan.id == 0) commonWiFiScan.id = 1;
    commonWiFiScan.count = 0;
    commonWiFiScan.state = CommonWiFiScanState::SCANNING;
    commonWiFiScan.startedAt = millis();
    scanId = commonWiFiScan.id;

    if (mode == WIFI_AP) WiFi.mode(WIFI_AP_STA);

    const int result = WiFi.scanNetworks(true, true);
    if (result == WIFI_SCAN_FAILED)
    {
        commonWiFiScanFinish(false);
        return false;
    }
    return true;
}

bool commonWiFiScanGetStatus(uint32_t scanId, CommonWiFiScanState& state)
{
    if (scanId == 0 || scanId != commonWiFiScan.id) return false;
    state = commonWiFiScan.state;
    return true;
}

bool commonWiFiScanGetResult(uint32_t scanId, uint8_t index, CommonWiFiNetworkInfo& network)
{
    if (scanId == 0 || scanId != commonWiFiScan.id
        || commonWiFiScan.state != CommonWiFiScanState::COMPLETE
        || index >= commonWiFiScan.count)
        return false;

    network = commonWiFiScan.results[index];
    return true;
}

CommonProvisioningSubmitResult commonWiFiProvisioningSubmit(
    const CommonWiFiProvisioningRequest& request,
    uint32_t& requestId)
{
    if (commonWiFiProvisioningIsActive()) return CommonProvisioningSubmitResult::BUSY;
    if (!wifiProfilesStorageReady) return CommonProvisioningSubmitResult::STORAGE_UNAVAILABLE;
    if (!commonWiFiProvisioningIsSetupMode()) return CommonProvisioningSubmitResult::INVALID_REQUEST;

    if (request.ssid[32] != '\0' || request.password[63] != '\0'
        || request.ip[15] != '\0' || request.subnet[15] != '\0'
        || request.gateway[15] != '\0' || request.dns[15] != '\0'
        || request.replacementProfileIndex < -1)
        return CommonProvisioningSubmitResult::INVALID_REQUEST;

    const size_t ssidLength = strlen(request.ssid);
    const size_t passwordLength = strlen(request.password);
    if (ssidLength == 0 || ssidLength > 32 || passwordLength > 63)
        return CommonProvisioningSubmitResult::INVALID_REQUEST;

    if (!request.dhcp)
    {
        IPAddress ip, mask, gatewayAddress, dnsAddress;
        if (!ip.fromString(request.ip) || !mask.fromString(request.subnet)
            || !gatewayAddress.fromString(request.gateway) || !dnsAddress.fromString(request.dns))
            return CommonProvisioningSubmitResult::INVALID_REQUEST;
    }

    const int existingIndex = findWiFiProfile(String(request.ssid));
    int8_t replacement = -1;
    if (existingIndex < 0 && savedWiFiProfileCount >= MAX_SAVED_WIFI_PROFILES)
    {
        if (request.replacementProfileIndex < 0
            || request.replacementProfileIndex >= (int8_t)savedWiFiProfileCount)
            return CommonProvisioningSubmitResult::PROFILE_CAPACITY_REQUIRES_SELECTION;
        replacement = request.replacementProfileIndex;
    }
    else if (request.replacementProfileIndex >= 0
        && request.replacementProfileIndex >= (int8_t)savedWiFiProfileCount)
    {
        return CommonProvisioningSubmitResult::INVALID_REQUEST;
    }

    if (commonWiFiScan.state == CommonWiFiScanState::SCANNING)
        return CommonProvisioningSubmitResult::BUSY;

    wifi_mode_t mode = WiFi.getMode();
    if (mode != WIFI_AP && mode != WIFI_AP_STA)
        return CommonProvisioningSubmitResult::INVALID_REQUEST;

    commonWiFiProvisioning.previousSsid = wifiSsid;
    commonWiFiProvisioning.previousPassword = wifiPassword;
    commonWiFiProvisioning.previousDhcp = dhcp;
    commonWiFiProvisioning.previousIp = staticIp;
    commonWiFiProvisioning.previousSubnet = subnetMask;
    commonWiFiProvisioning.previousGateway = gateway;
    commonWiFiProvisioning.previousDns = dns;
    commonWiFiProvisioning.previousMode = mode;

    wifiSsid = request.ssid;
    wifiPassword = request.password;
    dhcp = request.dhcp;
    staticIp = request.ip;
    subnetMask = request.subnet;
    gateway = request.gateway;
    dns = request.dns;

    // Start the STA interface before applying DHCP/static configuration.
    // In AP-only mode the STA netif may not yet be initialized.
    if (mode == WIFI_AP) WiFi.mode(WIFI_AP_STA);

    bool networkConfigAccepted = false;
    if (dhcp)
    {
        networkConfigAccepted = WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
    }
    else
    {
        IPAddress ip, mask, gatewayAddress, dnsAddress;
        ip.fromString(staticIp);
        mask.fromString(subnetMask);
        gatewayAddress.fromString(gateway);
        dnsAddress.fromString(dns);
        networkConfigAccepted = WiFi.config(ip, gatewayAddress, mask, dnsAddress);
    }

    if (!networkConfigAccepted)
    {
        WiFi.disconnect(false, false);
        WiFi.mode(mode);
        wifiSsid = commonWiFiProvisioning.previousSsid;
        wifiPassword = commonWiFiProvisioning.previousPassword;
        dhcp = commonWiFiProvisioning.previousDhcp;
        staticIp = commonWiFiProvisioning.previousIp;
        subnetMask = commonWiFiProvisioning.previousSubnet;
        gateway = commonWiFiProvisioning.previousGateway;
        dns = commonWiFiProvisioning.previousDns;
        return CommonProvisioningSubmitResult::INVALID_REQUEST;
    }

    commonWiFiProvisioning.replacementIndex = replacement;
    commonWiFiProvisioning.status.requestId = commonWiFiProvisioning.nextId++;
    if (commonWiFiProvisioning.nextId == 0) commonWiFiProvisioning.nextId = 1;
    commonWiFiProvisioning.status.state = CommonProvisioningState::CONNECTING;
    commonWiFiProvisioning.status.errorCode = COMMON_PROVISIONING_ERROR_NONE;
    commonWiFiProvisioning.status.profilePersisted = false;
    commonWiFiProvisioning.startedAt = millis();
    requestId = commonWiFiProvisioning.status.requestId;

    WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
    return CommonProvisioningSubmitResult::ACCEPTED;
}

bool commonWiFiProvisioningGetStatus(
    uint32_t requestId,
    CommonProvisioningStatus& status)
{
    if (requestId == 0 || requestId != commonWiFiProvisioning.status.requestId)
        return false;
    status = commonWiFiProvisioning.status;
    return true;
}

bool commonWiFiProvisioningCancel(uint32_t requestId)
{
    if (requestId == 0 || requestId != commonWiFiProvisioning.status.requestId
        || commonWiFiProvisioning.status.state != CommonProvisioningState::CONNECTING)
        return false;

    commonWiFiProvisioningRestoreSetupAP();
    wifiSsid = commonWiFiProvisioning.previousSsid;
    wifiPassword = commonWiFiProvisioning.previousPassword;
    dhcp = commonWiFiProvisioning.previousDhcp;
    staticIp = commonWiFiProvisioning.previousIp;
    subnetMask = commonWiFiProvisioning.previousSubnet;
    gateway = commonWiFiProvisioning.previousGateway;
    dns = commonWiFiProvisioning.previousDns;

    commonWiFiProvisioning.status.state = CommonProvisioningState::CANCELLED;
    commonWiFiProvisioning.status.errorCode = COMMON_PROVISIONING_ERROR_NONE;
    return true;
}

static void commonWiFiProvisioningFail(int errorCode, bool restoreConfiguration)
{
    commonWiFiProvisioningRestoreSetupAP();
    if (restoreConfiguration)
    {
        wifiSsid = commonWiFiProvisioning.previousSsid;
        wifiPassword = commonWiFiProvisioning.previousPassword;
        dhcp = commonWiFiProvisioning.previousDhcp;
        staticIp = commonWiFiProvisioning.previousIp;
        subnetMask = commonWiFiProvisioning.previousSubnet;
        gateway = commonWiFiProvisioning.previousGateway;
        dns = commonWiFiProvisioning.previousDns;
    }
    commonWiFiProvisioning.status.state = CommonProvisioningState::FAILED;
    commonWiFiProvisioning.status.errorCode = errorCode;
    commonWiFiProvisioning.status.profilePersisted = false;
}

void commonWiFiProvisioningLoop()
{
    if (commonWiFiScan.state == CommonWiFiScanState::SCANNING)
    {
        const int result = WiFi.scanComplete();
        if (result >= 0) commonWiFiScanFinish(true);
        else if (result == WIFI_SCAN_FAILED
            || (uint32_t)(millis() - commonWiFiScan.startedAt) >= COMMON_WIFI_SCAN_TIMEOUT_MS)
            commonWiFiScanFinish(false);
    }

    if (commonWiFiProvisioning.status.state != CommonProvisioningState::CONNECTING)
        return;

    if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0))
    {
        commonWiFiProvisioning.status.state = CommonProvisioningState::COMMITTING;
        if (!saveCurrentWiFiProfile(commonWiFiProvisioning.replacementIndex))
        {
            // Keep the live station connection. The profile manager's
            // transactional save routine restores the previously committed list.
            commonWiFiProvisioning.status.state = CommonProvisioningState::FAILED;
            commonWiFiProvisioning.status.errorCode = COMMON_PROVISIONING_ERROR_PROFILE_STORAGE;
            commonWiFiProvisioning.status.profilePersisted = false;
            return;
        }

        commonWiFiProvisioning.status.profilePersisted = true;
        commonConfigured = true;
        if (!saveCommonConfig())
            Serial.println("ERROR: Wi-Fi profile persisted, but COMMON configuration metadata could not be saved.");

        commonWiFiProvisioning.status.state = CommonProvisioningState::SUCCEEDED;
        commonWiFiProvisioning.status.errorCode = COMMON_PROVISIONING_ERROR_NONE;
        return;
    }

    if ((uint32_t)(millis() - commonWiFiProvisioning.startedAt)
        >= COMMON_WIFI_PROVISIONING_TIMEOUT_MS)
    {
        const wl_status_t finalStatus = WiFi.status();
        const int error = (finalStatus == WL_CONNECTED)
            ? COMMON_PROVISIONING_ERROR_NO_IP
            : COMMON_PROVISIONING_ERROR_AUTH_OR_ASSOCIATION;
        commonWiFiProvisioningFail(error, true);
    }
}
