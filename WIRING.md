# Wiring

Diagram: [wiring.svg](docs/wiring.svg) / [wiring.png](docs/wiring.png)

## Connections

| From | To | Notes |
|---|---|---|
| USB-C wall adapter | ESP32 USB-C port | Power. |
| ESP32 **5V** pin | **5V** of the first LED (top, Person 1) | Chain 5V on to the other LEDs. |
| ESP32 **GND** | **GND** of every LED, and one side of each button | Common ground. |
| ESP32 **GPIO4** | 330 ohm resistor, then **DIN** of the first LED (top, Person 1) | Keep this wire short. |
| DOUT of top LED | DIN of middle LED (Person 2) | Then middle DOUT to bottom DIN (Person 3). |
| ESP32 **GPIO5** | Button 1 (Person 1), other side to GND | Optional. |
| ESP32 **GPIO6** | Button 2 (Person 2), other side to GND | Optional. |
| ESP32 **GPIO7** | Button 3 (Person 3), other side to GND | Optional. |

## Notes
- Check the labels printed on your actual board. Clone pinouts vary, and the 5V pin may be labelled "5V" or "VBUS".
- LED strips have a direction: data goes into **DIN** and out of **DOUT**. Arrows printed on the strip show which way.
- Colour order: the firmware assumes GRB. If red and green come out swapped, change `NEO_GRB` to `NEO_RGB` in `firmware/src/main.cpp`.
- GPIO2, GPIO8 and GPIO9 are strapping pins on the ESP32-C3 (GPIO8 drives the on-board LED on most SuperMinis, and GPIO9 is the BOOT button), so the design avoids them.
- Glue one LED to the center of the LED plate inside its own cell, LED facing the glass. Cut single LEDs from the strip and join them DOUT to DIN, 5V to 5V, and GND to GND with short wires. The wires pass through the slot in the plate into the electronics bay behind it.
- Power the LEDs from 5 V only. Don't connect the LED 5V line to the ESP32's 3V3 pin.
