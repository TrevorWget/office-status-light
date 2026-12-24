# Parts list

Nothing has been bought. Prices are left out because they weren't checked.

| Qty | Part | Notes |
|---|---|---|
| 1 | **ESP32-C3 SuperMini** dev board, USB-C | Default target. Small (about 22.5 x 18 mm), fits the electronics bay. Alternative: **ESP32-S3 DevKitC-1** (USB-C), about 63 x 26 mm; enlarge the bay in the CAD if you use it. |
| 1 | **WS2812B (NeoPixel) LED strip, 60 LEDs/m**, at least 3 LEDs | One LED per person. Cut 3 single LEDs from the strip and chain them with short wires. Three individual WS2812B breakout boards also work. To use more than one LED per person, change `LEDS_PER_ZONE` in `firmware/src/main.cpp`. |
| 1 | **USB-C 5 V wall adapter**, 1 A or more | Use a reputable adapter. |
| 1 | **USB-C cable**, long enough to reach from the outlet to the door | A thin or flat cable hides better along the frame. |
| 1 | 330 ohm resistor, 1/4 W | In series with the LED data line. |
| 0-1 | 470-1000 uF electrolytic capacitor, 6.3 V or higher | Optional, across 5 V and GND at the LED input. |
| 0-1 | 74AHCT125 level shifter | Optional, only if the LEDs flicker or show wrong colours. |
| 3 | 6x6 mm tactile push buttons | Optional backup controls. |
| - | Hookup wire, 26-28 AWG stranded, 3-4 colours | For LEDs and buttons. |
| - | Solder, heat-shrink tubing | |
| - | Black or other **opaque dark** PLA/PETG filament | For the baffle and housing, so light doesn't pass through the walls. |
| 4 | M3 x 8 mm self-tapping screws | Hold the back cover on. |
| - | **Removable** adhesive: Command strips or 3M removable double-sided tape | Removable and safe for glass. |
| - | Thin black foam or felt sheet, 1-2 mm | Light-seal gasket in the rim groove. |
| - | Adhesive cable clips | For the cable along the frame. |
| - | White paper or thin white acrylic | Optional diffuser inside each cell. |

Tools: soldering iron, wire cutters, tape measure, a computer with Chrome or Edge, and a USB-C **data** cable for flashing.
