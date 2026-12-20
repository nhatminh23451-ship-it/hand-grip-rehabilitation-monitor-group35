#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_random.h>

static char setupKey[21] = {};
static bool setupApReady = false;

// Call after enabling Wi-Fi so the ESP32 hardware RNG has RF entropy.
static bool startSetupAccessPoint(const char* ssid) {
  Preferences storage;
  if (!storage.begin("luctay-ap-v2", false)) {
    return false;
  }

  constexpr size_t keyLength = sizeof(setupKey) - 1;
  const size_t length = storage.getString("key", setupKey, sizeof(setupKey));
  if (length != keyLength + 1 || strspn(setupKey, "0123456789abcdef") != keyLength) {
    uint8_t randomBytes[keyLength / 2];
    constexpr char hex[] = "0123456789abcdef";
    esp_fill_random(randomBytes, sizeof(randomBytes));
    for (size_t i = 0; i < sizeof(randomBytes); ++i) {
      setupKey[2 * i] = hex[randomBytes[i] >> 4];
      setupKey[2 * i + 1] = hex[randomBytes[i] & 0x0f];
    }
    setupKey[keyLength] = '\0';
    if (storage.putString("key", setupKey) != keyLength) {
      storage.end();
      return false;
    }
  }
  storage.end();
  setupApReady = WiFi.softAP(ssid, setupKey);
  if (setupApReady) {
    Serial.println("Setup Wi-Fi ready. Send ? over USB to view the device key.");
  }
  return setupApReady;
}

// No credential is printed during startup or ordinary measurement logging.
static void handleSetupAccessPointSerial() {
  if (Serial.available() > 0 && Serial.read() == '?' && setupApReady) {
    Serial.print("Setup Wi-Fi key: ");
    Serial.println(setupKey);
  }
}
