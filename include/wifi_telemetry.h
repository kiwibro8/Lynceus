#pragma once
#include <Arduino.h>
#include "radar_types.h"

class WifiTelemetry {
public:
  void begin();
  void update(const CODSharedState &state, bool connected, bool isCqb);
  char pollCommand();

private:
  unsigned long _lastSendMs = 0;
  bool _announcedIp = false;
};
