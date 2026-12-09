#pragma once

// COMMON hardware profiles. Physical peripheral pins are owned by COMMON,
// never by APPLICATION.

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define CT_HW_UART1_SUPPORTED 1
  // ESP32-C3 SuperMini: MAX3232 TXD -> GPIO4 (UART RX),
  // MAX3232 RXD <- GPIO3 (UART TX).
  #define CT_HW_UART1_RX_PIN 4
  #define CT_HW_UART1_TX_PIN 3
#elif defined(CONFIG_IDF_TARGET_ESP32)
  #define CT_HW_UART1_SUPPORTED 1
  // Classic ESP32 DevKit 30-pin (ESP32-WROOM-32):
  // UART1 default mapping. Pins remain configurable in COMMON settings.
  #define CT_HW_UART1_RX_PIN 16
  #define CT_HW_UART1_TX_PIN 17
#else
  #define CT_HW_UART1_SUPPORTED 0
  #define CT_HW_UART1_RX_PIN 0
  #define CT_HW_UART1_TX_PIN 0
#endif
