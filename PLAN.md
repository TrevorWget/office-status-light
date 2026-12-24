# IT Ops door status lights: plan

## Goal
Three people (top to bottom on the door: **Person 1, Person 2, Person 3**) share a frosted-glass door. Each person gets a coloured light that lines up with their name and shines through the frost, so visitors can see availability before walking in:
**green = available, yellow = busy / ask first, red = do not disturb, off = not set / away.**

Decisions already made: update over **Bluetooth Low Energy (BLE)** from work PCs or Android phones (not company Wi-Fi, no iPhone needed), **USB-C wall power** with the cable run along the frame, and a **3D-printed** housing and light baffle.

## Architecture
- **Door unit:** one ESP32-C3 SuperMini (USB-C, BLE) driving 3 WS2812B RGB LEDs in one chain, 1 per person. The board and wiring sit in a printed housing on the **inside** of the frosted glass, beside the names. Nothing connects to any network; Wi-Fi is never started.
- **Light baffle:** the front of the housing is split into 3 separate cells, one per name. Each cell's rim presses against the glass, so light from one person's LEDs can't spill into the next person's area.
- **Controllers:** a static web page using **Web Bluetooth** in Chrome or Edge, plus optional physical buttons on the back of the unit.
- **State:** each person's last status, the brightness, the names and the button setting are saved in the ESP32's flash (NVS), so the lights come back the same after a power cut.

## BLE approach
- The ESP32 advertises as **ITOps-Status** with one custom GATT service:
  - **Status** (read / write / notify): 3 bytes, one per person. 0 = off, 1 = green, 2 = yellow, 3 = red. A write can be 2 bytes (person, value) or all 3 bytes.
  - **Names** (read / write): "Person 1|Person 2|Person 3", so labels can be changed later.
  - **Config** (read / write): brightness, plus a flag to disable the buttons.
- **Web Bluetooth** works in Chrome and Edge on Windows, macOS, Linux, ChromeOS and Android. Click Connect, pick ITOps-Status in the browser's device chooser, then tap a colour. Changes appear on every connected controller because the status characteristic sends notifications.
- **iOS limitation:** Safari and all iPhone browsers don't support Web Bluetooth. That fits the decision made. If an iPhone ever needs to work, the options are a native BLE app (nRF Connect can write raw bytes) or turning on the ESP32's own Wi-Fi access point with a small web page. Neither is built.
- **Where the page runs:** Web Bluetooth needs a secure context. `localhost` counts. Chrome generally treats `file://` as secure too, but this wasn't tested against real Bluetooth hardware. If Connect does nothing when the page is opened as a local file, run `python -m http.server 8000` in the `web` folder and open `http://localhost:8000`. The page is not published anywhere.
- **Security note:** as built, any BLE device in range can connect and change statuses; there is no pairing or PIN. For an office door that's low risk, but BLE bonding with a passkey could be added later. Some company-managed Chrome installs turn off Web Bluetooth by policy; if the device chooser never appears, check that first.

## Power
- A 5 V USB-C wall adapter (1 A or more is plenty) plugs into the ESP32's USB-C port. The LEDs run from the board's 5V pin.
- Current estimate: a WS2812B draws up to about 60 mA at full white, but each zone shows a single colour at reduced brightness (default 96/255). Real LED draw should be well under 200 mA, plus roughly 100 mA for the ESP32 with BLE. These are typical figures, not measurements.
- Cable route: out of the slot in the bottom of the housing, down to the black frame under the glass, along the frame, then down the side rail to the outlet. Use adhesive cable clips that suit the frame surface. A USB power bank works short-term if no outlet is reachable.

## Mounting
- Mount on the **inside** face of the frosted glass, to the left or right of the names, whichever side has more clear glass, with each lit cell level with its name.
- Attach with **removable** adhesive: Command picture-hanging strips or 3M removable double-sided tape on the flat rim around the cells. Don't use permanent glue or drill into office glass or frames unless facilities approves.
- A thin black foam or felt gasket in the rim groove seals the rim to the glass and stops light leaking sideways.

## Keeping colours from bleeding through the frost
Frosted glass scatters light, so a bare LED makes a wide, fuzzy glow. To keep three distinct spots:
1. **Separate cells:** opaque walls between the three cells (19 mm with the default estimates). Print the baffle in **black or another opaque dark filament**; white or light filament lets light pass through thin walls.
2. **Contact with the glass:** the cell rims must sit flush on the glass, because any gap lets light leak sideways. The gasket helps on slightly uneven glass.
3. **Cell depth:** the LEDs sit about 14 mm behind the glass (adjustable), which spreads the single LED's light into an even patch instead of a bright dot.
4. **Diffuser (recommended with one LED per cell):** white paper or thin white acrylic across each cell opening softens the bright spot from a single LED.
5. **Brightness:** lower brightness means less halo. Adjust it from Settings on the web page.
6. Test with a quick print or a cardboard mock-up before the final print.

## Physical backup buttons (optional)
Three 6x6 mm tactile buttons on the back cover, one per person, each lined up with that person's cell. Each press cycles green, yellow, red, off. They use the ESP32's internal pull-ups, so each button needs only two wires. They can be disabled from the web page.

## Built so far
See `README.md` for the file list and steps. The firmware compiles for ESP32-C3 and ESP32-S3 but hasn't been run on real hardware yet.
