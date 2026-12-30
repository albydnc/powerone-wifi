// Aurora Power One monitor: polls the inverter over RS485 and serves the dashboard.
// Arduino IDE: open this file (the folder must keep its name), copy config.h.example
// to config.h, then upload. See README.md.

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <time.h>

#include "config.h"
#include "inverter.h"
#include "settings.h"
#include "web.h"

static bool gNetUp = false;
static uint32_t gLastNetAttempt = 0;
static uint32_t gDownSince = 0;  // 0 while STA is connected
static bool gApUp = false;
static uint32_t gLastApTry = 0;
static constexpr uint32_t AP_FALLBACK_MS = 60000;  // wrong credentials must not brick the device

void setup() {
  Serial.begin(115200);
  Serial.printf("\n[powerone] %s\n", SITE_NAME);

  settingsLoad();  // must run before inverterBegin: the poll task reads the periods
  inverterBegin();

  WiFi.setHostname(HOSTNAME);  // before mode(), or DHCP gets the default name
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // modem sleep causes slow and dropped requests
  WiFi.begin(gSettings.ssid, gSettings.pass);
  webBegin();  // needs the network stack, so only after WiFi.mode()
}

void loop() {
  webHandle();

  if (gWifiDirty) {  // the settings page changed the credentials
    gWifiDirty = false;
    gDownSince = millis();
    gNetUp = false;
    gLastNetAttempt = millis();  // do not let the loop below reconnect() over our begin()
    delay(150);                  // let lwIP flush the saved-response out
    Serial.println("[powerone] Wi-Fi credentials changed, reconnecting");
    WiFi.disconnect();
    WiFi.begin(gSettings.ssid, gSettings.pass);
  }

  uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    gDownSince = 0;
    if (gApUp) {
      if (WiFi.softAPdisconnect(true)) {
        gApUp = false;
        Serial.println("[powerone] setup AP off");
      }
    }
    if (!gNetUp) {
      gNetUp = true;
      Serial.printf("[powerone] http://%s/  http://%s.local/\n",
                    WiFi.localIP().toString().c_str(), HOSTNAME);
      if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
      configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
    }
  } else {
    bool wasUp = gNetUp;
    gNetUp = false;
    if (gDownSince == 0) gDownSince = now;
    if (!gApUp && (uint32_t)(now - gDownSince) > AP_FALLBACK_MS && (uint32_t)(now - gLastApTry) > 10000) {
      gLastApTry = now;
      if (WiFi.softAP(String(HOSTNAME) + "-setup")) {
        gApUp = true;
        Serial.println("[powerone] Wi-Fi unreachable for 60 s, open setup AP '" HOSTNAME
                       "-setup' at http://192.168.4.1/settings");
      }
      // On failure gApUp stays false, so this retries on the next timeout.
    }
    if (wasUp || (uint32_t)(now - gLastNetAttempt) > 10000) {
      gLastNetAttempt = now;
      WiFi.reconnect();
    }
  }

  delay(2);
}
