# Bill of materials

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
| 3 pin header, 2.54mm                   | input J1 (DIN, GND, 5V), I'll solder this myself              | 1             | -        |         /        |

## JLCPCB order

|                                                  | Price                 |
|--------------------------------------------------|-----------------------|
| PCB, 5 pcs, 2 layers, 148 x 56 mm, LeadFree HASL | $10.30                |
| Assembly setup (Standard PCBA)                   | $25.75                |
| Stencil                                          | $8.27                 |
| Components (everything above)                    | $5.08                 |
| Feeder loading fee                               | $9.30                 |
| SMT assembly, placement check and packaging      | $1.85                 |
| **Total**                                        | **$60.55** + shipping |

Economic assembly doesn't work with 5050 WS2812B LEDs, so I had to select standard, and damn that's expensive :(
