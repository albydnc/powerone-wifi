// Aurora Power One monitor: polls the inverter over RS485 and serves the dashboard.
// Arduino IDE: open this file (the folder must keep its name), copy config.h.example
// to config.h, then upload. See README.md.

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <time.h>

#include "config.h"
#include "inverter.h"
#include "web.h"

static bool gNetUp = false;
static uint32_t gLastNetAttempt = 0;

void setup() {
  Serial.begin(115200);
  Serial.printf("\n[powerone] %s\n", SITE_NAME);

  inverterBegin();

  WiFi.setHostname(HOSTNAME);  // before mode(), or DHCP gets the default name
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // modem sleep causes slow and dropped requests
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  webBegin();  // needs the network stack, so only after WiFi.mode()
}

void loop() {
  webHandle();

  uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (!gNetUp) {
      gNetUp = true;
      Serial.printf("[powerone] http://%s/  http://%s.local/\n",
                    WiFi.localIP().toString().c_str(), HOSTNAME);
      if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
      configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
    }
  } else if (gNetUp || (uint32_t)(now - gLastNetAttempt) > 10000) {
    gNetUp = false;
    gLastNetAttempt = now;
    WiFi.reconnect();
  }

  delay(2);
}
