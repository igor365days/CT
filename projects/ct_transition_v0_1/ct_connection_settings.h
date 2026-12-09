#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <stdio.h>
#include <string.h>
#include "ct_hardware_profile.h"

// COMMON-owned peripheral connection settings, separate from controller Wi-Fi.
struct CommonConnectionSettings
{
    uint32_t uartBaud;
    uint8_t uartRxPin;
    uint8_t uartTxPin;
    IPAddress printerAddress;
    uint16_t printerPort;
};

static CommonConnectionSettings commonConnectionSettings = {
    9600, CT_HW_UART1_RX_PIN, CT_HW_UART1_TX_PIN, IPAddress(192, 168, 1, 100), 9100
};
static bool commonConnectionSettingsLoaded = false;

inline bool commonParseIPv4(const char* text, IPAddress& address)
{
    unsigned int a, b, c, d;
    char tail;
    if (text == nullptr ||
        sscanf(text, "%u.%u.%u.%u%c", &a, &b, &c, &d, &tail) != 4 ||
        a > 255 || b > 255 || c > 255 || d > 255) return false;
    address = IPAddress(static_cast<uint8_t>(a), static_cast<uint8_t>(b),
                        static_cast<uint8_t>(c), static_cast<uint8_t>(d));
    return true;
}

inline bool commonLoadConnectionSettings()
{
    if (commonConnectionSettingsLoaded) return true;
    Preferences storage;
    if (!storage.begin("common", true)) return false;

    const uint32_t baud = storage.getUInt("uartBaud", 9600);
    const uint8_t rxPin = static_cast<uint8_t>(storage.getUShort("uartRx", CT_HW_UART1_RX_PIN));
    const uint8_t txPin = static_cast<uint8_t>(storage.getUShort("uartTx", CT_HW_UART1_TX_PIN));
    char printerIp[16] = "192.168.1.100";
    storage.getString("printerIp", printerIp, sizeof(printerIp));
    const uint16_t printerPort = storage.getUShort("printerPort", 9100);
    storage.end();

    IPAddress parsedAddress;
    if (baud < 300 || baud > 115200 || rxPin > 21 || txPin > 21 ||
        rxPin == txPin || !commonParseIPv4(printerIp, parsedAddress) ||
        printerPort == 0)
        return false;

    commonConnectionSettings.uartBaud = baud;
    commonConnectionSettings.uartRxPin = rxPin;
    commonConnectionSettings.uartTxPin = txPin;
    commonConnectionSettings.printerAddress = parsedAddress;
    commonConnectionSettings.printerPort = printerPort;
    commonConnectionSettingsLoaded = true;
    return true;
}

inline bool commonSaveConnectionSettings(const CommonConnectionSettings& settings,
                                        const char* printerIp)
{
    IPAddress parsedAddress;
    if (settings.uartBaud < 300 || settings.uartBaud > 115200 ||
        settings.printerPort == 0 || !commonParseIPv4(printerIp, parsedAddress) ||
        (parsedAddress[0] != settings.printerAddress[0] || parsedAddress[1] != settings.printerAddress[1] || parsedAddress[2] != settings.printerAddress[2] || parsedAddress[3] != settings.printerAddress[3])) return false;

    Preferences storage;
    if (!storage.begin("common", false)) return false;
    bool ok = storage.putUInt("uartBaud", settings.uartBaud) == sizeof(uint32_t);
    ok = storage.putUShort("uartRx", settings.uartRxPin) == sizeof(uint16_t) && ok;
    ok = storage.putUShort("uartTx", settings.uartTxPin) == sizeof(uint16_t) && ok;
    const size_t ipLength = strlen(printerIp);
    ok = storage.putString("printerIp", printerIp) == ipLength && ok;
    ok = storage.putUShort("printerPort", settings.printerPort) == sizeof(uint16_t) && ok;
    storage.end();
    if (!ok) return false;

    commonConnectionSettings = settings;
    commonConnectionSettingsLoaded = true;
    return true;
}

inline const CommonConnectionSettings* commonGetConnectionSettings()
{
    return commonLoadConnectionSettings() ? &commonConnectionSettings : nullptr;
}
