#pragma once

// COMMON BLE GATT provisioning transport.
// Stack: NimBLE-Arduino 2.5.2.
// Protocol source: COMMON v0.33 BLE_WIFI.
// BLE callbacks only copy bounded command bytes; all Wi-Fi work is
// delegated to the asynchronous COMMON Wi-Fi provisioning manager.

#include <NimBLEDevice.h>
#include <string.h>
#include <stdio.h>
#include <string>

static const char* COMMON_BLE_DEVICE_NAME = "COMMON-BLE-TEST";
static const char* COMMON_BLE_SERVICE_UUID  = "12345678-1234-1234-1234-1234567890ab";
static const char* COMMON_BLE_STATUS_UUID   = "12345678-1234-1234-1234-1234567890ac";
static const char* COMMON_BLE_COMMAND_UUID  = "12345678-1234-1234-1234-1234567890ad";
static const char* COMMON_BLE_RESPONSE_UUID = "12345678-1234-1234-1234-1234567890ae";

static NimBLEServer* commonBleProvisioningServer = nullptr;
static NimBLECharacteristic* commonBleProvisioningStatus = nullptr;
static NimBLECharacteristic* commonBleProvisioningCommand = nullptr;
static NimBLECharacteristic* commonBleProvisioningResponse = nullptr;
static volatile bool commonBleProvisioningClientConnected = false;
static volatile bool commonBleProvisioningNotificationsEnabled = false;
static uint16_t commonBleProvisioningConnectionHandle = 0xFFFF;
static bool commonBleProvisioningStarted = false;
static char commonBleProvisioningPendingCommand[161] = {0};
static volatile bool commonBleProvisioningCommandPending = false;
static portMUX_TYPE commonBleProvisioningMux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t commonBleProvisioningRequestId = 0;
static uint32_t commonBleProvisioningScanId = 0;
static bool commonBleProvisioningScanReported = false;
static bool commonBleProvisioningResultReported = false;

class CommonBleProvisioningServerCallbacks : public NimBLEServerCallbacks
{
    void onConnect(NimBLEServer*, NimBLEConnInfo& info) override
    {
        commonBleProvisioningConnectionHandle = info.getConnHandle();
        commonBleProvisioningClientConnected = true;
    }

    void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override
    {
        commonBleProvisioningClientConnected = false;
        commonBleProvisioningNotificationsEnabled = false;
        commonBleProvisioningConnectionHandle = 0xFFFF;
        NimBLEDevice::startAdvertising();
    }
};

class CommonBleProvisioningResponseCallbacks : public NimBLECharacteristicCallbacks
{
    void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo&, uint16_t subValue) override
    {
        commonBleProvisioningNotificationsEnabled = (subValue & 0x0001) != 0;
    }
};

class CommonBleProvisioningCommandCallbacks : public NimBLECharacteristicCallbacks
{
    void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo&) override
    {
        const std::string raw = characteristic->getValue();
        const size_t length = raw.length();
        if (length == 0 || length > 160) return;

        portENTER_CRITICAL(&commonBleProvisioningMux);
        memcpy(commonBleProvisioningPendingCommand, raw.data(), length);
        commonBleProvisioningPendingCommand[length] = '\0';
        commonBleProvisioningCommandPending = true;
        portEXIT_CRITICAL(&commonBleProvisioningMux);
    }
};

static String commonBleProvisioningBuildStatus()
{
    String result = "DeviceID=" + commonGetDeviceId() + ";WiFi=";
    if (commonWiFiConnected())
        result += "connected;IP=" + commonGetIPAddress().toString();
    else
        result += "disconnected";

    if (commonBleProvisioningRequestId != 0)
    {
        CommonProvisioningStatus status;
        if (commonWiFiProvisioningGetStatus(commonBleProvisioningRequestId, status))
        {
            result += ";Provisioning=";
            switch (status.state)
            {
                case CommonProvisioningState::CONNECTING: result += "CONNECTING"; break;
                case CommonProvisioningState::COMMITTING: result += "COMMITTING"; break;
                case CommonProvisioningState::SUCCEEDED: result += "SUCCEEDED"; break;
                case CommonProvisioningState::FAILED: result += "FAILED"; break;
                case CommonProvisioningState::CANCELLED: result += "CANCELLED"; break;
                default: result += "IDLE"; break;
            }
            result += ";RequestID=" + String(status.requestId);
            result += ";ProfilePersisted=" + String(status.profilePersisted ? "YES" : "NO");
            result += ";Error=" + String(status.errorCode);
        }
    }
    return result;
}

static String commonBleProvisioningBuildScanResult()
{
    CommonWiFiScanState state;
    if (!commonWiFiScanGetStatus(commonBleProvisioningScanId, state))
        return "ERROR: scan result expired";
    if (state == CommonWiFiScanState::SCANNING) return "SCAN_PENDING";
    if (state != CommonWiFiScanState::COMPLETE) return "ERROR: scan failed";

    // Reserve once for the maximum eight-network response. Build entries
    // directly to avoid repeated temporary String concatenations/substring().
    String result;
    result.reserve(420);
    result = "Networks=";

    const uint8_t networkCount = commonWiFiScan.count;
    char header[8];
    snprintf(header, sizeof(header), "%u", (unsigned)networkCount);
    result += header;

    if (networkCount == 0)
    {
        result += ";none";
        return result;
    }

    result += "|";
    uint8_t shown = 0;
    for (uint8_t i = 0; i < networkCount && i < COMMON_WIFI_SCAN_RESULT_LIMIT; ++i)
    {
        CommonWiFiNetworkInfo network;
        if (!commonWiFiScanGetResult(commonBleProvisioningScanId, i, network)) break;

        if (shown) result += "|";

        char entry[64];
        snprintf(
            entry,
            sizeof(entry),
            "%u:%s,%ddBm,ch%u",
            (unsigned)(shown + 1),
            network.ssid,
            (int)network.rssi,
            (unsigned)network.channel
        );
        result += entry;
        ++shown;
    }

    return result;
}

static String commonBleProvisioningProcessCommand(const String& command)
{
    if (command.equalsIgnoreCase("PING")) return "PONG";
    if (command.equalsIgnoreCase("STATUS") || command.equalsIgnoreCase("WIFI?"))
        return commonBleProvisioningBuildStatus();

    if (command.equalsIgnoreCase("SCAN"))
    {
        uint32_t scanId = 0;
        if (!commonWiFiScanStart(scanId)) return "ERROR: scan unavailable or busy";
        commonBleProvisioningScanId = scanId;
        commonBleProvisioningScanReported = false;
        return "SCAN_STARTED;ID=" + String(scanId);
    }

    if (command.startsWith("JOIN:"))
    {
        const int separator = command.indexOf(':', 5);
        if (separator < 0) return "ERROR: use JOIN:SSID:PASS";
        String ssid = command.substring(5, separator);
        String password = command.substring(separator + 1);
        ssid.trim();
        if (ssid.length() == 0 || ssid.length() > 32 || password.length() > 63)
            return "ERROR: invalid SSID or password length";

        CommonWiFiProvisioningRequest request = {};
        memcpy(request.ssid, ssid.c_str(), ssid.length());
        memcpy(request.password, password.c_str(), password.length());
        request.dhcp = true;
        request.replacementProfileIndex = -1;

        uint32_t requestId = 0;
        const CommonProvisioningSubmitResult submitted =
            commonWiFiProvisioningSubmit(request, requestId);
        if (submitted == CommonProvisioningSubmitResult::ACCEPTED)
        {
            commonBleProvisioningRequestId = requestId;
            commonBleProvisioningResultReported = false;
            return "PROVISIONING_STARTED;ID=" + String(requestId);
        }
        if (submitted == CommonProvisioningSubmitResult::PROFILE_CAPACITY_REQUIRES_SELECTION)
            return "ERROR: profile replacement selection required";
        if (submitted == CommonProvisioningSubmitResult::BUSY)
            return "ERROR: provisioning busy";
        if (submitted == CommonProvisioningSubmitResult::STORAGE_UNAVAILABLE)
            return "ERROR: profile storage unavailable";
        return "ERROR: invalid request or provisioning not available";
    }

    if (command.startsWith("CANCEL"))
    {
        uint32_t requestId = commonBleProvisioningRequestId;
        const int separator = command.indexOf(':');
        if (separator >= 0) requestId = (uint32_t)command.substring(separator + 1).toInt();
        return commonWiFiProvisioningCancel(requestId) ? "PROVISIONING_CANCELLED" : "ERROR: cancel unavailable";
    }

    return "ERROR: use WIFI?, SCAN, JOIN:SSID:PASS, CANCEL, PING, STATUS";
}

static void commonBleProvisioningPublish(const String& response)
{
    if (commonBleProvisioningStatus)
    {
        const String status = commonBleProvisioningBuildStatus();
        commonBleProvisioningStatus->setValue(std::string(status.c_str()));
    }

    if (commonBleProvisioningResponse && commonBleProvisioningClientConnected
        && commonBleProvisioningNotificationsEnabled
        && commonBleProvisioningConnectionHandle != 0xFFFF)
    {
        const uint16_t mtu = commonBleProvisioningServer
            ? commonBleProvisioningServer->getPeerMTU(commonBleProvisioningConnectionHandle) : 23;
        const size_t maxPayload = mtu > 3 ? mtu - 3 : 20;

        if (response.length() <= maxPayload)
        {
            commonBleProvisioningResponse->setValue(std::string(response.c_str()));
            commonBleProvisioningResponse->notify();
        }
        else
        {
            // Fragment envelope: F:<zero-based-index>:<fragment-count>:<data>
            // The phone reassembles all fragments with matching count and index.
            size_t offset = 0;
            uint16_t fragmentCount = 0;
            while (offset < response.length())
            {
                char prefix[20];
                snprintf(prefix, sizeof(prefix), "F:%04u:%04u:", 9999U, 9999U);
                const size_t dataCapacity = maxPayload > strlen(prefix)
                    ? maxPayload - strlen(prefix) : 1;
                offset += dataCapacity;
                ++fragmentCount;
            }

            offset = 0;
            for (uint16_t index = 0; index < fragmentCount; ++index)
            {
                char prefix[20];
                snprintf(prefix, sizeof(prefix), "F:%04u:%04u:", index, fragmentCount);
                const size_t prefixLength = strlen(prefix);
                const size_t dataCapacity = maxPayload > prefixLength
                    ? maxPayload - prefixLength : 1;
                const size_t remaining = response.length() - offset;
                const size_t partLength = remaining < dataCapacity ? remaining : dataCapacity;
                String frame;
                frame.reserve(maxPayload);
                frame = prefix;
                frame.concat(response.c_str() + offset, partLength);
                commonBleProvisioningResponse->setValue(std::string(frame.c_str()));
                if (!commonBleProvisioningResponse->notify()) break;
                offset += partLength;
                delay(8);
            }
        }
    }
    Serial.println(response);
}

void commonBleProvisioningSetup()
{
    if (currentMode != "SETUP" && currentMode != "RECOVERY")
    {
        Serial.println("COMMON BLE provisioning not started: normal Wi-Fi mode.");
        return;
    }

    // The Android provisioning client requests MTU 185 before enabling the UI.
    // The negotiated peer MTU is still checked for every notification below.
    NimBLEDevice::setMTU(185);
    NimBLEDevice::init(COMMON_BLE_DEVICE_NAME);
    commonBleProvisioningServer = NimBLEDevice::createServer();
    if (!commonBleProvisioningServer) return;
    commonBleProvisioningServer->setCallbacks(new CommonBleProvisioningServerCallbacks());
    commonBleProvisioningServer->advertiseOnDisconnect(true);

    NimBLEService* service = commonBleProvisioningServer->createService(COMMON_BLE_SERVICE_UUID);
    if (!service) return;

    commonBleProvisioningStatus = service->createCharacteristic(
        COMMON_BLE_STATUS_UUID, NIMBLE_PROPERTY::READ);
    const String initialStatus = commonBleProvisioningBuildStatus();
    commonBleProvisioningStatus->setValue(std::string(initialStatus.c_str()));

    commonBleProvisioningCommand = service->createCharacteristic(
        COMMON_BLE_COMMAND_UUID, NIMBLE_PROPERTY::WRITE);
    commonBleProvisioningCommand->setCallbacks(new CommonBleProvisioningCommandCallbacks());

    commonBleProvisioningResponse = service->createCharacteristic(
        COMMON_BLE_RESPONSE_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    commonBleProvisioningResponse->setValue("Ready");
    commonBleProvisioningResponse->setCallbacks(new CommonBleProvisioningResponseCallbacks());

    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    if (!advertising) return;
    advertising->addServiceUUID(COMMON_BLE_SERVICE_UUID);
    advertising->enableScanResponse(true);
    NimBLEDevice::startAdvertising();
    commonBleProvisioningStarted = true;
    Serial.println("COMMON BLE GATT provisioning server started (NimBLE).");
}

void commonBleProvisioningLoop()
{
    if (!commonBleProvisioningStarted) return;

    char commandBuffer[161] = {0};
    bool pending = false;
    portENTER_CRITICAL(&commonBleProvisioningMux);
    if (commonBleProvisioningCommandPending)
    {
        memcpy(commandBuffer, commonBleProvisioningPendingCommand, sizeof(commandBuffer));
        commonBleProvisioningPendingCommand[0] = '\0';
        commonBleProvisioningCommandPending = false;
        pending = true;
    }
    portEXIT_CRITICAL(&commonBleProvisioningMux);

    if (pending)
    {
        String command(commandBuffer);
        command.trim();
        String response = commonBleProvisioningProcessCommand(command);
        commonBleProvisioningPublish(response);
    }

    if (commonBleProvisioningScanId && !commonBleProvisioningScanReported)
    {
        CommonWiFiScanState state;
        if (commonWiFiScanGetStatus(commonBleProvisioningScanId, state)
            && state != CommonWiFiScanState::SCANNING)
        {
            commonBleProvisioningPublish(commonBleProvisioningBuildScanResult());
            commonBleProvisioningScanReported = true;
        }
    }

    if (commonBleProvisioningRequestId && !commonBleProvisioningResultReported)
    {
        CommonProvisioningStatus status;
        if (commonWiFiProvisioningGetStatus(commonBleProvisioningRequestId, status)
            && status.state != CommonProvisioningState::CONNECTING
            && status.state != CommonProvisioningState::COMMITTING
            && status.state != CommonProvisioningState::IDLE)
        {
            commonBleProvisioningPublish(commonBleProvisioningBuildStatus());
            commonBleProvisioningResultReported = true;
        }
    }
}
