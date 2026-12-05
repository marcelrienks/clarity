# Hardware and pins

NodeMCU-32S (ESP32-WROOM-32), 1.28 inch round GC9A01 240x240 on SPI2. All pins live in `src/hal/board.h`.

```mermaid
flowchart LR
  subgraph vehicle["Vehicle lines, active high, INPUT_PULLDOWN"]
    KP["GPIO 25 key present"]
    KN["GPIO 26 key not present"]
    LK["GPIO 27 lock"]
    LT["GPIO 33 lights"]
    BT["GPIO 32 button"]
  end
  DBG["GPIO 34 debug error<br/>input only, no pull<br/>CLARITY_DEBUG or test_inject"]
  subgraph analog["Analog, 12 bit, 11 dB, mV via eFuse cal"]
    PR["GPIO 36 oil pressure"]
    TP["GPIO 39 oil temperature"]
  end
  subgraph shell["Shell"]
    BIO["hal::BoardIo<br/>PinMode, DigitalRead<br/>AnalogReadMilliVolts"]
  end
  IN["Inputs::Read()"]
  PS["OilPressureSensor::Update"]
  TS["OilTemperatureSensor::Update"]
  TI["test_inject::Poll"]
  KP --> BIO
  KN --> BIO
  LK --> BIO
  LT --> BIO
  BT --> BIO
  DBG --> BIO
  PR --> BIO
  TP --> BIO
  BIO --> IN
  BIO --> PS
  BIO --> TS
  BIO --> TI
  subgraph disp["SPI2 3-wire, 80 MHz write, DMA"]
    SCLK["GPIO 18 SCLK"]
    MOSI["GPIO 23 MOSI"]
    DC["GPIO 16 DC"]
    CS["GPIO 22 CS"]
    RST["GPIO 4 RST"]
    BL["GPIO 3 backlight PWM 44.1 kHz"]
  end
  DD["DisplayDriver"]
  DD --> SCLK
  DD --> MOSI
  DD --> DC
  DD --> CS
  DD --> RST
  DD --> BL
```

No interrupts anywhere: every line is polled once per `Tick()`. Backlight 0 to 100 percent maps to PWM 0 to `BACKLIGHT_FULL_PWM` (100 of 255, Q-15).

```mermaid
flowchart LR
  subgraph P["Pressure path, Bosch 0 261 230 482"]
    direction LR
    P1["Sender 0.5 to 4.5 V<br/>0 to 10 bar, 5 V supply"] --> P2["Divider 10k top / 20k bottom<br/>ratio 0.667"] --> P3["Pin: 333 to 3000 mV"]
  end
  subgraph T["Temperature path, NTC"]
    direction LR
    T1["NTC to ground<br/>44864 ohm at -40 C ... 58 ohm at 150 C"] --> T2["4700 ohm pull-up to 3300 mV"] --> T3["Pin: DividerMillivolts<br/>sorted TableTransfer"]
  end
  L1["Plausible window:<br/>pressure 150 to 3050 mV<br/>temperature 20 to 3050 mV<br/>ADC saturates near 3100 mV"]
  P3 --> L1
  T3 --> L1
```

Front end constants are in `analog_front_end.h` and the sender data in `bosch_0261230482.h`. 3050 mV sits under ADC saturation, so an open NTC (3300 mV) or a pressure sender stuck at 5 V (3333 mV after the divider) is rejected as implausible (Q-18).
