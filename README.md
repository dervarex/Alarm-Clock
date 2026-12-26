# Alarm Clock
This is my self built alarm clock :)

It's a WiFi alarm clock with a 7 segment display made from WS2812B LEDs on a custom PCB and a "sunrise" light that slowly fades in before the alarm goes off, and a website hosted by it so I don't have to press tiny buttons just to set an alarm.

![](images/front-digit.jpeg)
![](images/back-digit.jpeg)
![](images/digit-with-led.jpg)
![](images/led.png)

## Why I built it
Well so my current alarm clock was off by ~1.5h (don't ask me how that happened), and I didn't change it for half a year. When I tried to change it, the tiny buttons annoyed me. I would have bought a new, modern one from amazon, but those don't have the sunrise light my current one has. So i just built my own.

## Build status
**Not fully built yet.** What exists already (I'm not finished!!):
- the firmware, running on an ESP32 devkit on a perfboard (just moved over from the breadboard) with the buttons, a piezo and a LED standing in for the sunrise light I want to add later (photos above)
- 3D printed test digits with 7 WS2812B LEDs each, two wired correctly, one doesn't work :(
- the display PCB is designed, and is ready to order from JLCPCB (my budget isn't ready for that though ._.)

Finishing the whole clock needs the assembled PCBs (or a few weeks of hand soldering), so it won't be done before the deadline.

> **Demo video of the prototype:** TODO add link

## Features
- 4 digit + colon display, every segment is a WS2812B LED (30 LEDs), colour and brightness can be changed from the web app
- up to 10 alarms, each one repeats on chosen weekdays or rings only once
- sunrise light: starts fading in up to X minutes before the alarm (you set X per alarm) so you wake up more gently
- snooze, stop, and a light button for using the sunrise light as a lamp
- gets the time over WiFi (NTP) with timezone and summer/winter time handled automatically
- no WiFi? It opens its own hotspot and you can set the clock to your phone's time
- settings are saved in flash, so they survive a power cut

## How it works

```
 phone (web app) ──WiFi──┐
                         ▼
 3 buttons ──────► ESP32-WROOM-32D ──GPIO18──► 74AHCT1G125 ──► WS2812B chain (display PCB)
                     │      │          3.3V      level shift    5V
                     │      └──GPIO19 (PWM)──► sunrise LED
                     └─────────GPIO25 (PWM)──► piezo
```

**Display PCB** (`display-board/`, made in LibrePCB): 148 x 56 mm, 2 layers. 4 digits with 7 LEDs each plus 2 for the colon, all daisy chained on one data line. The ESP32 runs on 3.3V but the WS2812Bs want a 5V data signal, so a SN74AHCT1G125 shifts it up. R2 (100Ω) in series cuts down ringing on the data line, R1 (10k) keeps the line low when the ESP isn't plugged in so the LEDs don't show random garbage. Every LED has its own 100nF cap, and a 22µF cap sits on the input. Power and data come in on J1 (DIN, GND, 5V), and J2 (DOUT, GND, 5V) passes the chain on in case more LEDs get added later.

**Enclosure digit** (`enclosure/test-digit/`): before building the whole display I printed one test digit to check how the light looks. The mask (14 mm deep) keeps the light of each segment from bleeding into the neighbours, the plugs sit in the segment holes and the diffuser plate goes on top so you see a smooth segment instead of a bright dot.

**Firmware** (`firmware/`, PlatformIO + Arduino):
- `engine.cpp` is the alarm state machine: `Idle → Sunrise → Ringing → Snoozed`. It works out which alarm is next, ramps the light up during sunrise, starts the sound, handles snooze and stops ringing automatically after a timeout
- `alarms.cpp` stores alarms + settings in NVS (flash) and calculates when an alarm fires next (DST aware)
- `display.cpp` turns digits into segment masks and drives the LEDs with Adafruit NeoPixel
- `outputs.cpp` sunrise light (13 bit PWM with gamma correction so the fade looks even) and the escalating beep pattern
- `web.cpp` + `web_ui.h` is the HTTP server and the single page web app (JSON API under `/api/...`)

Buttons: **Snooze** short = snooze, hold = stop. **Alarm off** = stop (during sunrise it skips that alarm). **Light** = toggle the light.

## Build instructions

### 1. PCB
1. Grab the production files from [`production/`](./production): `Alarm_Clock_Display_v1_gerber.zip`, plus the BOM and pick and place CSV in `production/assembly/`
2. Upload the Gerber zip to JLCPCB: 2 layers, 1.6 mm, LeadFree HASL
3. Turn on PCB assembly, **Standard** (economic doesn't support the 5050 WS2812B), top side, and upload the BOM and pick and place CSV
4. Check the part rotations in JLCPCB's preview, especially the LEDs
5. When it arrives, solder the pin headers J1 and J2 yourself

(If you change the PCB: open the project in LibrePCB 2.0, the output jobs regenerate everything in `display-board/output/`.)

### 2. Enclosure digit
Print the three parts in `enclosure/test-digit/` (STL for slicing, STEP for CAD). Use a dark colour for the mask and plugs so light doesn't leak, and a light colour for the diffuser plate. Push the plugs into the mask, put the LEDs behind it and the diffuser plate on the front.

### 3. Wiring (prototype)
| ESP32 pin | goes to |
|-----------|---------|
| GPIO18 | display DIN (J1, the level shifter is on the PCB) |
| GPIO19 | sunrise LED (+ resistor) to GND |
| GPIO25 | piezo to GND |
| GPIO32 | snooze button to GND |
| GPIO4 | alarm off button to GND |
| GPIO13 | light button to GND |
| 5V / GND | display 5V / GND |

The buttons use the internal pull-ups, so no resistors needed. While powered over USB, brightness is capped so the LEDs don't pull more than the USB port can give.

### 4. Firmware
Install [PlatformIO](https://platformio.org/), then:
```sh
cd firmware
cp include/secrets.h.example include/secrets.h   # put your 2.4 GHz WiFi in here
pio run -t upload
pio device monitor
```
Then open `http://alarmclock.local` (or the IP from the serial monitor). More details are in [firmware/README.md](./firmware/README.md).

## Files

| Folder | What's in it |
|--------|--------------|
| `display-board/` | LibrePCB project (schematic, board, library), open `Alarm_Clock_Display.lpp` |
| `production/` | Gerber zip (+ the single Gerber/drill files), pick and place, BOM from LibrePCB, schematic PDF |
| `cad/` | `display-board-assembly.step` (whole PCB with every part on it) and `components/` (one STEP per part) |
| `enclosure/` | 3D printed test digit (STL + STEP) |
| `firmware/` | ESP32 firmware (PlatformIO) |
| `images/` | photos |

### About the enclosure CAD files
<!-- TODO: write your reason here why the original OpenSCAD source files aren't in the repo -->

The STEP files in `enclosure/test-digit/` were converted from the STLs with FreeCAD (flat faces merged into proper solids), so they can be opened in any CAD program, but they aren't parametric.

## Bill of Materials
See [BOM.csv](./BOM.csv) for every part with prices in USD and EUR plus purchase links ([BOM.md](./BOM.md) has the same as a table). The JLCPCB order (PCB, assembly and parts) is **$60.55 (~€56.62)** + shipping, and everything together comes to about **$72.64 (~€67.94)**.

## Notes
Reason for why the first commit was +42000:
I didn't versionize it at first because it seemed stupid to versionize a PCB project using git, since a PCB isn't code, but at the end I was convinced to do so. Most of the Lines are from the 3D Printer files, which appearantly aren't binary, so one of that STL files adds 16k LOC.
