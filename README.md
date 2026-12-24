# IT Ops door status lights: starter kit

Bluetooth-controlled red/yellow/green status lights for the shared frosted-glass door at the IT Ops entrance. One light per person (Person 1, Person 2, Person 3 from top to bottom), visible through the frost.

## Files
| Path | What it is |
|---|---|
| `PLAN.md` | Architecture, BLE approach, power, mounting, light isolation, buttons |
| `PARTS.md` | Parts list (no prices; nothing bought) |
| `WIRING.md`, `docs/wiring.svg`, `docs/wiring.png` | Wiring table and diagram |
| `cad/itops_status_housing.scad` | Parametric OpenSCAD design (3 printed parts) |
| `cad/baffle.stl`, `cad/plate.stl`, `cad/back.stl` | Exported printable parts |
| `cad/print_layout_all_parts.stl` | All 3 parts laid flat for slicing |
| `cad/preview_*.png` | Renders: assembled, exploded, glass side of the baffle, back cover |
| `firmware/` | PlatformIO project (ESP32-C3 SuperMini default, ESP32-S3 optional) |
| `web/index.html` | Web Bluetooth controller |

## 1. Measure the door first
All CAD dimensions are **estimates**. Measure and update the parameters at the top of the `.scad` file:
1. **Name pitch:** vertical centre-to-centre distance between neighbouring names (default `name_pitch = 45`).
2. **Name line height**, which limits `zone_h` (default 26).
3. **Clear glass beside the names** on the left and right, which limits the outer width (`zone_w` + 10 mm).
4. Distance from the names to the frame, and from the bottom of the glass to the nearest outlet (cable length).
5. Which side of the names has room for the unit.

Rule: `zone_h` must be smaller than `name_pitch - 3`, otherwise OpenSCAD stops with an error.

## 2. Print
- Print `baffle.stl` with its **glass face (the side with the 3 cells) down** on the bed, `plate.stl` and `back.stl` flat. Or slice `print_layout_all_parts.stl`, which is already arranged that way.
- Use **black or dark opaque** filament, 0.2 mm layers, 3 walls. No supports should be needed.
- Default estimated outer size: 54 x 126 x 34.4 mm.
- Re-export after changing parameters:
  `openscad -D 'part="baffle"' -o baffle.stl cad/itops_status_housing.scad` (same for `plate`, `back`, `print_plate`).
- Before printing the real thing, consider printing just the baffle as a fit test, or making a cardboard mock-up, to check alignment and bleed.

## 3. Flash the firmware
With PlatformIO (VS Code extension or CLI):
```
cd firmware
pio run -e esp32c3-supermini -t upload      # or: -e esp32s3-devkitc1
pio device monitor
```
Arduino IDE alternative: install the "esp32" boards package by Espressif, plus the **Adafruit NeoPixel** and **NimBLE-Arduino** (1.4.x) libraries. Copy `firmware/src/main.cpp` into a sketch folder named to match, pick "ESP32C3 Dev Module" (enable USB CDC On Boot) or "ESP32S3 Dev Module", and upload.

Bench test over serial (115200 baud): `s 0 1` sets Person 1 green, `s 1 3` sets Person 2 red, `all 0` turns everything off, `b 60` sets brightness, `?` shows the state.

## 4. Assemble and wire
Follow `WIRING.md`. Glue one LED to the center of the LED plate inside each cell, LED facing the glass. A diffuser (white paper or thin white acrylic) across each cell opening is recommended so a single LED doesn't show as a bright dot. Put the ESP32 in the bay behind the plate, run the USB-C cable out of the bottom slot, and screw on the back cover (with buttons soldered behind the button holes if used).

## 5. Mount
1. Hold the unit on the inside of the glass beside the names and line up each cell with its name. Mark the position with painter's tape.
2. Stick the foam/felt gasket into the rim groove.
3. Attach with removable adhesive strips on the rim.
4. Run the USB-C cable down to the frame, along the frame, and to the outlet, using cable clips.
5. From outside, check that each colour reads clearly and doesn't bleed into the neighbouring name. Adjust brightness or add a diffuser if needed.

## 6. Connect from a PC or Android phone
1. Open `web/index.html` in **Chrome or Edge**. If Connect does nothing, serve it locally: `cd web && python -m http.server 8000`, then open `http://localhost:8000`.
2. Click **Connect** and choose **ITOps-Status**.
3. Tap Green, Yellow, Red or Off for each person. Settings holds brightness, the button disable switch, and editable names for the page.
4. iPhones can't use Web Bluetooth.

## Status and limits
- Firmware compiled successfully for ESP32-C3 and ESP32-S3 with PlatformIO. It has not been flashed to or tested on hardware.
- The web page loads without errors in headless Chrome, as a local file and from localhost. The Bluetooth connection itself hasn't been tested with a real device.
- No pairing/PIN on BLE (see PLAN.md).

## License
MIT. See `LICENSE`.
