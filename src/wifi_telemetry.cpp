#include "wifi_telemetry.h"

#if __has_include("wifi_secrets.h") && !defined(LYNCEUS_NO_WIFI)
#include <WiFi.h>
#include <WiFiUdp.h>
#include "wifi_secrets.h"

static WiFiUDP lynceusUdp;

void WifiTelemetry::begin() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(LYNCEUS_WIFI_SSID, LYNCEUS_WIFI_PASS);
  lynceusUdp.begin(LYNCEUS_UDP_CMD_PORT);
  Serial.printf("Pornire Wi-Fi UDP -> %s:%d (cmd port %d)...\n",
                PANOPTES_HOST_IP, PANOPTES_UDP_PORT, LYNCEUS_UDP_CMD_PORT);
}

void WifiTelemetry::update(const CODSharedState &state, bool connected, bool isCqb) {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }
  if (!_announcedIp) {
    _announcedIp = true;
    Serial.print("Wi-Fi conectat! IP local: ");
    Serial.println(WiFi.localIP());
  }

  unsigned long now = millis();
  if (now - _lastSendMs < 100) {
    return; // 10 Hz
  }
  _lastSendMs = now;

  const char *fltStr = (state.filterMode == GHOST_FILTER_AGGRESSIVE) ? "AGRESIV" :
                       (state.filterMode == GHOST_FILTER_OFF) ? "RAW" : "ECHILIBRAT";

  char buf[256];
  int pos = snprintf(buf, sizeof(buf), "{\"c\":%d,\"r\":%d,\"f\":\"%s\",\"t\":[",
                     connected ? 1 : 0, isCqb ? 3 : 6, fltStr);
  if (pos < 0 || pos >= (int)sizeof(buf)) return;

  bool first = true;
  for (int i = 0; i < MAX_TARGETS; i++) {
    if (!state.targets[i].valid) continue;
    const auto &t = state.targets[i];
    int written = snprintf(buf + pos, sizeof(buf) - pos, "%s[%d,%d,%d]",
                           first ? "" : ",", t.x, t.y, t.speed);
    if (written < 0 || pos + written >= (int)sizeof(buf) - 2) break;
    pos += written;
    first = false;
  }

  if (pos + 2 < (int)sizeof(buf)) {
    buf[pos++] = ']';
    buf[pos++] = '}';
    buf[pos] = '\0';
    lynceusUdp.beginPacket(PANOPTES_HOST_IP, PANOPTES_UDP_PORT);
    lynceusUdp.write((const uint8_t *)buf, pos);
    lynceusUdp.endPacket();
  }
}

char WifiTelemetry::pollCommand() {
  if (WiFi.status() != WL_CONNECTED) {
    return 0;
  }
  int pktSize = lynceusUdp.parsePacket();
  if (pktSize <= 0) {
    return 0;
  }
  char cmd = 0;
  while (lynceusUdp.available() > 0) {
    char c = (char)lynceusUdp.read();
    if (cmd == 0 && c > ' ') {
      cmd = (char)toupper((unsigned char)c);
    }
  }
  return cmd;
}

#else

void WifiTelemetry::begin() {}
void WifiTelemetry::update(const CODSharedState &, bool, bool) {}
char WifiTelemetry::pollCommand() { return 0; }

#endif
