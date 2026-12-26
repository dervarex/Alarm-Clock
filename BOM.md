# Bill of materials

> The same list with purchase links is in [BOM.csv](./BOM.csv) if you want it like that

JLCPCB makes and assembles it, parts come with the order.
Prices are from their quote for 5 PCBs with 2 of them assembled (that's what JLCPCB says).

## Parts on the board

| Part                                   | What                                                          | Qty per board | LCSC     | Price (2 boards) |
|----------------------------------------|---------------------------------------------------------------|---------------|----------|------------------|
| XL-5050RGBC-2812B (WS2812B type, 5050) | the 4 digits and the colon, LED1-LED30                        | 30            | C2843785 | $3.50            |
| SN74AHCT1G125DBVR                      | level shifter, the ESP32 talks 3.3V and the LEDs want 5V (U1) | 1             | C7484    | $0.59            |
| 100nF 0603, CC0603KRX7R9BB104          | one next to every LED and one for U1 (C2, C101-C130)          | 31            | C14663   | $0.37            |
| 22µF 0805, CL21A226MAQNNNE             | on the power input (C1)                                       | 1             | C45783   | $0.55            |
| 10kΩ 0603, 0603WAF1002T5E              | keeps the data line low when nothing is plugged in (R1)       | 1             | C25804   | $0.03            |
| 100Ω 0603, 0603WAF1000T5E              | in series with the data line (R2)                             | 1             | C22775   | $0.03            |
| 3 pin header, 2.54mm                   | input J1 (DIN, GND, 5V) and output J2 (DOUT, GND, 5V), I'll solder these myself | 2 | -        | ~$0.20 (owned)  |

## JLCPCB order

|                                                  | Price                 |
|--------------------------------------------------|-----------------------|
| PCB, 5 pcs, 2 layers, 148 x 56 mm, LeadFree HASL | $10.30                |
| Assembly setup (Standard PCBA)                   | $25.75                |
| Stencil                                          | $8.27                 |
| Components (everything above)                    | $5.08                 |
| Feeder loading fee                               | $9.30                 |
| SMT assembly, placement check and packaging      | $1.85                 |
| **Total**                                        | **$60.55 (~€56.62)** + shipping |

Economic assembly doesn't work with 5050 WS2812B LEDs, so I had to select standard, and damn that's expensive :(

## Prototype parts (already have those, prices might be a bit off)

| Part | What | Qty | Price |
|------|------|-----|-------|
| ESP32-WROOM-32D devkit | the brain | 1 | ~$5.00 |
| 6x6 mm push button | snooze, alarm off, light | 3 | ~$0.30 |
| Passive piezo buzzer | alarm sound (stand-in for a speaker) | 1 | ~$0.50 |
| 5 mm LED + resistor | sunrise light (stand-in for an RGBW strip) | 1 | ~$0.10 |
| Breadboard + jumper wires | wiring | 1 | ~$5.00 |
| 3D printed test digit | ~46 g filament | 1 | ~$1.00 |

**Everything: ~$72.64 (~€67.94)** + shipping ($60.55 JLCPCB + $0.20 headers + ~$11.90 parts I already had). Euro prices use the converting ratee of 1.0695 USD/EUR from 2026-12-24 because that's the currency I use, so I added both there.
