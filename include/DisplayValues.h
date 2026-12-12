#ifndef DISPLAY_VALUES_H
#define DISPLAY_VALUES_H

/*
 * Settings of the clock + values layout (HH MM, seconds on display 5, two values on display 6).
 * Changed from Home Assistant, stored in NVS namespace "dispvals".
 * The clock itself only shows the values it receives on <root>/<device>/values/set; the two entity names are
 * stored here so that a Home Assistant automation can read them (see docs/VALUES_LAYOUT.md).
 */

#include <Arduino.h>

struct DisplayValuesSettings
{
  bool enabled = false;     // layout on/off (off by default: the classic six digit clock)
  char topEntity[100] = ""; // Home Assistant entity shown in the top half of display 6 (used by the HA automation)
  char bottomEntity[100] = "";

  void load();
  void save();
};

extern DisplayValuesSettings dispvals;

#endif // DISPLAY_VALUES_H
