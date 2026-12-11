# Smart Parking Indicator System

Arduino-based parking system that classifies incoming vehicles (bike, car, bus) by length using IR sensors, controls a servo gate, and shows live slot availability on a 16x2 I2C LCD.

Group project for **Computer Interfacing Laboratory (CSE-4102)**, Bangladesh University of Professionals, 2025.

## Features
- **Finite state machine** firmware with three modes: `IDLE`, `ENTRY_ARMED`, `EXIT_ARMED`
- **Vehicle classification** with a sequential IR sensor array (IR1, IR2, IR4):
  - IR4 only → Bike
  - IR2 + IR4 → Car
  - IR1 + IR2 + IR4 → Bus
- **Per-category capacity control** (Bike 5, Car 3, Bus 2). The gate stays closed and the LCD shows `FULL NO ENTRY` when a category is full
- **Exit detection** with a dedicated IR sensor (IR3), plus a safety check that ignores exits when the lot is empty
- **Live LCD output** in Current/Max format, e.g. `B:2/5 C:1/3` and `Bus:0/2 T:3/10`, updated in about 450 ms
- An LED that lights only while the gate is open

## Hardware
| Component | Qty |
|---|---|
| Arduino Uno R3 | 1 |
| IR proximity sensor modules | 4 |
| Servo motor (gate) | 1 |
| 16x2 LCD + I2C module | 1 |
| LED | 1 |
| 9 V supply with LM7805 5 V regulator | 1 |
| Breadboard, jumper wires | – |

Total cost: about 1,642 BDT.

## Repository structure
```
smart_parking/   Arduino sketch (smart_parking.ino)
report/          Project report (PDF)
images/          Photos of the working prototype
```

## How to run
1. Open `smart_parking/smart_parking.ino` in the Arduino IDE.
2. Install the `LiquidCrystal_I2C` and `Servo` libraries.
3. Wiring: IR1 → D2, IR2 → D3, IR4 → D4, IR3 → D5, servo → D9, LED → D13, LCD SDA → A4, SCL → A5 (I2C address 0x27; try 0x3F if the screen stays blank).
4. Upload the sketch to an Arduino Uno and open the Serial Monitor at 115200 baud.

## Note
The sketch in this repository was rebuilt from the code excerpts and logic described in the project report. Pin numbers may differ from the original prototype.

## Team
Abdullah Al Galib, Refayatul Islam, Paromita Chanda, Maghla Akter
