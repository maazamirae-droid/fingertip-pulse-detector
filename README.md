# Fingertip Pulse Detector

A proof-of-concept heart-rate monitor that estimates pulse rate from light reflected off a fingertip, using photoplethysmography (PPG) — the same basic principle behind fingertip pulse oximeters and smartwatch heart-rate sensors. An LED lights the fingertip, a photoresistor reads the reflected light, and an Arduino UNO processes the signal in real time to detect each heartbeat and display beats per minute (BPM) on an LCD.

> **Disclaimer:** This is an educational proof of concept. It is **not** a medical device and has not been clinically validated. Do not use it for diagnosis or health decisions.

![Fingertip pulse detector showing BPM 72 on the LCD](images/build-bpm-72.jpg)

## Features

- **Photoplethysmography Sensing:** Blood volume in the fingertip changes with each heartbeat, changing how much LED light is reflected back to the photoresistor.
- **Real-Time Signal Processing:** Samples at 100 readings per second, applies a 5-sample moving-average smoothing filter, then removes the slow baseline so only the pulse waveform remains.
- **Adaptive Threshold Detection:** Tracks the current pulse amplitude and detects a beat when the signal rises through 50% of that amplitude, so it adapts to different fingers and light levels.
- **Physiological Limits:** Beat intervals outside 300–1500 ms (40–200 BPM) are rejected as artefacts.
- **BPM Averaging:** Displays BPM averaged over the last 5 beat intervals for a stable reading.
- **Live Feedback:** LCD shows BPM, the onboard LED flashes and the buzzer beeps on every detected beat.
- **Serial Plotter Output:** Streams the processed signal and detection threshold to the Arduino Serial Plotter for visual debugging and screenshots.

---

## Hardware Components

- Arduino UNO R3 + USB cable
- Photoresistor (LDR)
- Red LED (bright white also works)
- Resistors: 1× 220Ω (LED), 1× 10kΩ (photoresistor voltage divider)
- LCD1602 **I2C** module (pins labelled VSS / VDD / SDA / SCK)
- Active buzzer (optional — beeps on each beat; the detector works without it)
- Breadboard & jumper wires

---

## Circuit Connections

Keep the USB cable unplugged while wiring. Connect Arduino **5V** to the breadboard's red rail and **GND** to the blue rail.

### LCD1602 (I2C) Pinouts

This build uses the I2C version of the LCD1602, so it needs only four wires — no potentiometer and no parallel data pins:

- **LCD VSS** -> GND
- **LCD VDD** -> 5V
- **LCD SDA** -> Arduino A4
- **LCD SCK** -> Arduino A5

Contrast is set by the small blue trimmer screw on the back of the module. The sketch auto-detects the module's I2C address (usually 0x27, sometimes 0x3F).

### Photoresistor (Voltage Divider)

- One leg -> 5V
- Other leg -> sensor junction row
- **10kΩ resistor** from junction row -> GND
- Jumper from junction row -> Arduino **A0**

### LED (Fingertip Illumination)

- Long leg (+) -> Arduino **D6** through a 220Ω resistor
- Short leg (-) -> GND

### Active Buzzer (Optional)

- **Positive (+, longer leg)** -> Arduino D8
- **Negative (-)** -> GND

Place the LED and photoresistor side by side, both facing up, with a gap of one to two breadboard rows, and lay your fingertip flat across both with light, steady pressure. Too much pressure squeezes blood out of the fingertip and kills the signal.

---

## How It Works

1. **Illumination:** The LED shines into the fingertip. With each heartbeat, blood volume in the fingertip rises and falls, changing how much light is reflected to the photoresistor.
2. **Sampling:** The Arduino reads the photoresistor voltage divider on A0 every 10 ms (100 Hz).
3. **Smoothing:** A 5-sample moving average removes high-frequency noise.
4. **Baseline Removal:** A slow-tracking baseline is subtracted, leaving only the pulse waveform and removing drift from room light and finger movement.
5. **Beat Detection:** The signal amplitude is tracked continuously; a beat is registered when the signal rises through 50% of the current amplitude, with intervals outside 40–200 BPM rejected.
6. **BPM Calculation:** BPM is calculated from the average of the last 5 beat intervals and shown on the LCD, with a beep and LED flash per beat.

---

## Setup & Upload

1. Wire the circuit as above with USB unplugged.
2. In the Arduino IDE, install the **LiquidCrystal I2C** library by Frank de Brabander (Tools > Manage Libraries).
3. Plug in the USB cable.
4. Select **Tools > Board > Arduino Uno** and your board's port under **Tools > Port**.
5. Open `pulse_detector/pulse_detector.ino` and click **Upload**.
6. Open **Tools > Serial Plotter** at **115200** baud to see the pulse signal and threshold.
7. Place your fingertip gently across the LED and photoresistor and stay still for 10 seconds.
8. If beats appear as dips instead of bumps on the plotter, set `INVERT_SIGNAL` to `true` and upload again.

## Results

Tested on 20 December 2026 on a single user. After sitting still for 2 minutes, the device reading was compared against a manual pulse count over 30 seconds (wrist beats counted and doubled) for 5 resting trials, then repeated 3 times after light exercise (30 star jumps). Full data: [`docs/results.csv`](docs/results.csv).

| Trial | Condition | Device BPM | Manual BPM | Difference |
|---|---|---|---|---|
| 1 | Resting | 72 | 72 | 0 |
| 2 | Resting | 75 | 74 | +1 |
| 3 | Resting | 71 | 72 | −1 |
| 4 | Resting | 74 | 76 | −2 |
| 5 | Resting | 73 | 74 | −1 |
| 6 | After light exercise | 109 | 112 | −3 |
| 7 | After light exercise | 114 | 116 | −2 |
| 8 | After light exercise | 109 | 108 | +1 |

- **Resting:** device mean 73.0 BPM vs manual mean 73.6 BPM; mean absolute error **1.0 BPM**, largest difference 2 BPM.
- **After exercise:** device mean 110.7 BPM vs manual mean 112.0 BPM; mean absolute error **2.0 BPM**, largest difference 3 BPM.
- **Overall:** mean absolute error **1.4 BPM** (mean absolute percentage error ≈1.5%), with a slight tendency to read low (mean bias −0.9 BPM).

These are encouraging proof-of-concept numbers, not a validation: one user, eight trials, and the manual count is itself an imperfect reference (±1 beat in 30 s is ±2 BPM). See the [full report](docs/REPORT.md) for discussion.

## Troubleshooting

| Problem | Try |
|---|---|
| "No pulse found" | Adjust finger pressure, change LED/sensor spacing, try a brighter LED |
| Wildly jumping BPM | Rest your hand on a table, dim the room light |
| Flat line on plotter | Check divider wiring and that A0 is on the junction row |
| Too many false beats | Raise `MIN_AMPLITUDE` (try 2.5 or 3) |
| Misses real beats | Lower `MIN_AMPLITUDE` (try 1.0) |
| LCD blank blue, no text | Check the 4 I2C wires (VSS/VDD/SDA→A4/SCK→A5), that the LiquidCrystal I2C library is installed, and turn the blue contrast trimmer on the back of the module |
| Upload fails | Board and port selection |

## Known Limitations

- A photoresistor is slow and noisy compared with the photodiodes used in real PPG devices, so the waveform is approximate.
- Readings depend heavily on finger pressure, finger placement, skin tone, nail polish and ambient room light.
- Motion artefacts easily overwhelm the small pulse signal; the hand must stay still.
- The device measures pulse rate only — it cannot measure blood oxygen (SpO2), which requires two wavelengths of light.
- It has not been clinically validated and must not be used for diagnosis.

## Full Report

See [`docs/REPORT.md`](docs/REPORT.md) for the full project report and [`docs/results.csv`](docs/results.csv) for the raw trial data. Build photos are in [`images/`](images/).

Firmware: [`pulse_detector/pulse_detector.ino`](pulse_detector/pulse_detector.ino). License: [`LICENSE`](LICENSE).

## License

This project is licensed under the MIT License.
