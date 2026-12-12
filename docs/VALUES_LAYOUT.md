# Clock + values layout and web OTA update

## Clock + values layout

An optional layout that shows two values from Home Assistant next to the time:

![MarvelTubes Mini with the clock + values layout](ImagesMD/MarvelTubesMini_values_layout.jpg)

| Display | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- |
| Shows | hours tens | hours ones | minutes tens | minutes ones | seconds: tens (top) / ones (bottom) | top value / bottom value |

* Values are drawn with **scaled-down digit images of the active clock face**; the decimal point and minus sign use
  the face's accent color (taken automatically from the digit "8"), so every clock face keeps its look.

  ![The layout with all seven clock faces of the MarvelTubes Mini](ImagesMD/values_layout_all_faces.png)
* One decimal place, -99.9 … 999.9. A missing value, or no update for 2 hours, is shown as `--`.
* The ten seconds digits are pre-scaled once per clock face and kept in RAM, so redrawing display 5 every second is cheap
  (after a clock face change, display 5 can pause for about a second while they are prepared).

### Home Assistant entities

The clock adds these entities to its device (MQTT discovery):

| Entity | Type | Purpose |
| --- | --- | --- |
| Values layout | switch | layout on/off (stored in the clock, NVS namespace `dispvals`) |
| Value 1 (top) entity | text (configuration) | entity id for the top half, e.g. `sensor.outdoor_temperature` |
| Value 2 (bottom) entity | text (configuration) | entity id for the bottom half |

The clock cannot read Home Assistant states itself. It shows what it receives on:

```
<root>/<device>/values/set     e.g. elekstubehax/marveltubes_mini-302a54/values/set
payload: {"top": 4.1, "bottom": "23.9"}     numbers or numeric strings; anything else is shown as "--"
an empty payload clears the values
```

The two text entities only store *which* entities should be shown, so the automation below never has to be edited:
change the entity on the device page and the display follows within seconds.

### Home Assistant setup (once)

Replace `marveltubes_mini_ips_tube_clock_302a54` and `marveltubes_mini-302a54` with your clock's entity / device names
(see *MQTT INFO* of any clock entity).

1. **Template sensor** (Settings → Devices & services → Helpers → Create helper → Template → Template a sensor),
   name `Clock display values`, state template:

   ```jinja
   {{ states(states('text.marveltubes_mini_ips_tube_clock_302a54_value_1_top_entity')) }}|{{ states(states('text.marveltubes_mini_ips_tube_clock_302a54_value_2_bottom_entity')) }}
   ```

   It changes whenever one of the selected entities - or the selection itself - changes.

2. **Automation**:

   ```yaml
   alias: Clock - values on the last display
   mode: queued
   triggers:
     - trigger: state
       entity_id: sensor.clock_display_values
     - trigger: time_pattern
       minutes: "/15"
     - trigger: homeassistant
       event: start
     - trigger: mqtt
       topic: elekstubehax/marveltubes_mini-302a54/status
       payload: online
   actions:
     - action: mqtt.publish
       data:
         topic: elekstubehax/marveltubes_mini-302a54/values/set
         retain: true
         payload: >-
           {"top": "{{ states(states('text.marveltubes_mini_ips_tube_clock_302a54_value_1_top_entity')) }}",
            "bottom": "{{ states(states('text.marveltubes_mini_ips_tube_clock_302a54_value_2_bottom_entity')) }}"}
   ```

## Web OTA update

On clocks whose partition table has two app slots (currently **MarvelTubes Mini**, `partition_4MB_ota.csv`), the clock
serves an update page once it is connected to WiFi:

* `http://<clock IP>/update` - choose the application image (e.g. `.pio/build/MarvelTubesMini/MarvelTubesMini_v1.3.17.bin`,
  **not** the combined `FW_*.bin`), the clock writes it to the other slot and restarts.
* Protected with HTTP basic auth: user `admin`, password = the MQTT password from the web setup (no MQTT password = no protection).
* The displays show `Update...` / `Update OK`. A failed or interrupted upload leaves the running firmware untouched.

**Switching an existing MarvelTubes Mini to the new partition table needs one flash over USB** with the combined
`FW_MarvelTubesMini_*.bin` at `0x0`. This erases the stored WiFi/MQTT settings, so the web setup has to be done again.
After that, updates can be done over WiFi. The clock faces use < 1 MB, so the file system was reduced from 2.7 MB to 1.4 MB.
