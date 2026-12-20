# Fingertip Pulse Detector

### Estimating Heart Rate from Reflected Light Using Photoplethysmography

**Author:** Maaz Amir
**Platform:** Arduino UNO R3
**Date:** December 2026

> **Disclaimer:** This project is an educational proof of concept. It is not a medical device and has not been clinically validated. It must not be used for diagnosis or health decisions.

---

## Abstract

This project presents a low-cost fingertip pulse detector that estimates heart rate using photoplethysmography (PPG) — the optical principle behind fingertip pulse oximeters and smartwatch heart-rate sensors. An LED illuminates the fingertip while a photoresistor measures the reflected light; as blood volume in the fingertip rises and falls with each heartbeat, the reflected light changes, producing a small periodic signal. An Arduino UNO R3 samples this signal at 100 Hz and processes it in real time through smoothing, baseline removal and adaptive threshold detection to identify individual beats, displaying the resulting beats per minute (BPM) on an LCD with audible and visual beat indicators. The system is built entirely from commodity kit components, and its accuracy is evaluated against manual pulse counting at rest and after light exercise: across 8 trials on a single user, the mean absolute error was 1.4 BPM (1.0 BPM at rest), with a slight tendency to read low. Its limitations — particularly the slow, noisy response of a photoresistor compared with clinical photodiodes, and its sensitivity to finger pressure and ambient light — are discussed openly.

**Keywords:** Arduino, photoplethysmography, PPG, heart rate, BPM, signal processing, photoresistor

---

## 1. Introduction

Every heartbeat sends a pressure wave through the arteries, briefly increasing the volume of blood in the fingertip. Blood absorbs light, so the amount of light reflected from the fingertip falls and rises in time with the pulse. Measuring that change optically is called photoplethysmography, and it is how pulse oximeters and most wearable heart-rate monitors work.

This project asks how far that principle can be taken with the simplest possible hardware: one LED, one photoresistor, and an Arduino. There is no dedicated pulse sensor and no infrared emitter — just a voltage divider, an analog input, and signal processing in software. That makes the project a study in extracting a small physiological signal from a noisy sensor, which is the core challenge of biomedical instrumentation.

It continues a series of Arduino biomedical demonstrations: a non-contact [Ultrasonic Respiration Rate Monitor](https://github.com/maazamirae-droid/ultrasonic-respiration-monitor) and a [Hand Tremor and Coordination Game](https://github.com/maazamirae-droid/hand-tremor-coordination-game). Each uses commodity hardware, real-time processing in C++, live LCD feedback, and openly documented limitations.

## 2. System Overview

| Subsystem | Component | Role |
|---|---|---|
| Illumination | Red LED (D6) | Lights the fingertip |
| Sensing | Photoresistor + 10kΩ divider (A0) | Measures reflected light |
| Processing | Arduino UNO R3 | Sampling, filtering, beat detection, BPM |
| Display | LCD1602, I2C module (SDA→A4, SCK→A5) | BPM and status messages |
| Feedback | Active buzzer (D8, optional) + onboard LED (D13) | Beep/flash per detected beat |
| Debug | Serial Plotter (115200 baud) | Live signal + threshold trace |

## 3. Hardware Design

### 3.1 Components

- Arduino UNO R3 and USB cable
- Breadboard
- Photoresistor (LDR)
- Red LED (a bright white LED also works)
- Resistors: 1× 220Ω (LED), 1× 10kΩ (photoresistor divider)
- LCD1602 **I2C** module (pins labelled VSS / VDD / SDA / SCK)
- Active buzzer (optional)
- Jumper wires

### 3.2 Circuit Connections

Power is distributed from the Arduino 5V and GND pins to the breadboard rails, wired with USB unplugged.

**LCD1602 (I2C module):** VSS→GND, VDD→5V, SDA→A4, SCK→A5. Only four wires are needed; contrast is set by the trimmer screw on the back of the module, and the firmware auto-detects the I2C address (usually 0x27, sometimes 0x3F). The LiquidCrystal I2C library by Frank de Brabander is required. (An early build attempt wired the display as a parallel LCD, which left it blank blue — the module in the kit is the I2C type, as its VSS/VDD/SDA/SCK labelling shows.)

**Photoresistor divider:** one leg to 5V, the other to a junction row; 10kΩ from the junction to GND; junction to A0. As reflected light changes, the photoresistor's resistance changes, moving the junction voltage read by the ADC.

**LED:** anode to D6 via 220Ω, cathode to GND. **Buzzer (optional):** positive to D8, negative to GND; the detector works without it.

### 3.3 Sensor Placement

The LED and photoresistor sit side by side facing up, separated by one to two breadboard rows so the LED lights the finger without shining directly into the sensor. The fingertip rests flat across both with light, steady pressure. Excess pressure blanches the fingertip — squeezing out the blood whose volume change is the signal — so gentle contact is essential. Placement and pressure were the most sensitive variables in the whole build.

## 4. Software Design

The firmware (`pulse_detector/pulse_detector.ino`) runs a five-stage pipeline every 10 ms (100 Hz sampling):

1. **Smoothing:** a 5-sample moving average suppresses high-frequency noise.
2. **Baseline removal:** a slowly adapting baseline (exponential average, factor 0.01) is subtracted, removing drift from ambient light and slow finger movement and leaving the pulse waveform centred on zero.
3. **Amplitude tracking:** the recent peak amplitude is tracked with slow decay (×0.995 per sample), so the detector adapts to different fingers and placements.
4. **Adaptive threshold detection:** a beat is registered when the signal rises through 50% of the tracked amplitude, provided the amplitude exceeds a minimum (1.5 ADC units) and the interval since the last beat is within 300–1500 ms (40–200 BPM). The detector re-arms only after the signal falls below zero, preventing double-counting a single beat.
5. **BPM estimation:** BPM = 60,000 / (mean of the last 5 beat intervals in ms), displayed on the LCD twice per second. If no beat is seen for 3 seconds, the history is cleared.

The processed signal and threshold are streamed to the Serial Plotter, which proved essential for tuning: it shows immediately whether beats are clean bumps, inverted dips (corrected with `INVERT_SIGNAL`), or lost in noise.

Key parameters (`MIN_AMPLITUDE`, `INVERT_SIGNAL`, smoothing window, interval limits) are constants at the top of the sketch for easy tuning.

## 5. Test Protocol

Testing was carried out on 20 December 2026, on a single user (the author):

1. Sit still for 2 minutes, then record the device BPM and a manual 30-second wrist pulse count (doubled), for 5 resting trials.
2. Repeat 3 times after light exercise (30 star jumps) to check the device tracks an elevated pulse.
3. Difference is reported as device − manual. Raw data is in [`results.csv`](results.csv) alongside this report.

## 6. Results

| Trial | Condition | Device BPM | Manual BPM | Difference (device − manual) |
|---|---|---|---|---|
| 1 | Resting | 72 | 72 | 0 |
| 2 | Resting | 75 | 74 | +1 |
| 3 | Resting | 71 | 72 | −1 |
| 4 | Resting | 74 | 76 | −2 |
| 5 | Resting | 73 | 74 | −1 |
| 6 | After light exercise | 109 | 112 | −3 |
| 7 | After light exercise | 114 | 116 | −2 |
| 8 | After light exercise | 109 | 108 | +1 |

![The finished build measuring 72 BPM at rest](../images/build-bpm-72.png)

### Summary statistics

| Condition | Trials | Device mean | Manual mean | Mean abs. error | Max abs. difference |
|---|---|---|---|---|---|
| Resting | 5 | 73.0 BPM | 73.6 BPM | 1.0 BPM | 2 BPM |
| After light exercise | 3 | 110.7 BPM | 112.0 BPM | 2.0 BPM | 3 BPM |
| **Overall** | **8** | — | — | **1.4 BPM** | **3 BPM** |

Overall mean bias was −0.9 BPM (the device tended to read slightly low) and the mean absolute percentage error was about 1.5%. At rest the device was within 2 BPM of the manual count in all five trials, and it correctly tracked the rise to roughly 109–114 BPM after exercise.

### Honest caveats

These numbers should be read as a proof of concept working as intended, not as an accuracy validation:

- **Single user, small sample.** Eight trials on one person's fingertip say nothing about performance across different skin tones, finger sizes, nail polish, or users who cannot hold still.
- **The reference is imperfect.** A 30-second manual count doubled has a resolution of 2 BPM per beat miscounted, and the pulse itself drifts during and after exercise, so some of the 1–3 BPM differences may be reference error or real pulse change rather than device error.
- **Best-case conditions.** Trials were done seated, hand still, with the finger placement adjusted until the reading was stable — exactly the conditions this kind of sensor needs, and not how a wearable is used.
- **Educational, not medical.** Nothing here supports using the device for diagnosis or health decisions.

## 7. Discussion

The results show the measurement chain works end to end: the optical signal, filtering and adaptive threshold together produced readings within 2 BPM of a manual count at rest and tracked a ~40 BPM rise after exercise. The small negative bias (−0.9 BPM on average) is plausibly explained by the photoresistor's slow response rounding the pulse waveform, occasionally delaying or merging threshold crossings, though with eight trials and a ±2 BPM-resolution reference this is speculation rather than a finding. Errors were slightly larger after exercise, consistent with a faster, still-recovering pulse and more residual hand movement.

The central lesson of this build is that the optics and mechanics matter as much as the code. The pulse signal is a tiny modulation on a large reflected-light background, so baseline removal and adaptive thresholding do the heavy lifting in software, while finger pressure, LED/sensor spacing and ambient light decide whether there is a signal to process at all.

A photoresistor is a particularly challenging sensor for PPG: it responds slowly (tens of milliseconds), which rounds off the pulse waveform, and its resistance varies with temperature and light history. Clinical devices use fast photodiodes and usually infrared light, which penetrates tissue better. Replacing the LDR with a photodiode and transimpedance amplifier, adding an optical shield around the sensor, and sampling with a proper anti-aliasing filter would be the natural next steps. Measuring blood oxygen (SpO2) would additionally require two wavelengths (red and infrared) and ratio analysis, which is beyond this proof of concept.

## 8. Limitations

- Photoresistor response is slow and noisy; the waveform is approximate and beat timing is less precise than with a photodiode.
- Readings depend on finger pressure, placement, skin tone, nail polish and ambient light.
- Motion artefacts easily overwhelm the signal; the hand must remain still.
- Pulse rate only — no SpO2, blood pressure or rhythm diagnosis.
- Not clinically validated; not a medical device.

## 9. Conclusion

With one LED, one photoresistor and about 150 lines of Arduino code, this project demonstrates the full PPG measurement chain: optical sensing of blood-volume changes, real-time filtering, adaptive beat detection and BPM estimation. It shows both why optical pulse sensing is so widely used and why making it robust — as wearables must — is genuinely hard.

## 10. References

- Frank de Brabander, *LiquidCrystal I2C* library (Arduino Library Manager)
- Previous projects: [Ultrasonic Respiration Rate Monitor](https://github.com/maazamirae-droid/ultrasonic-respiration-monitor), [Hand Tremor and Coordination Game](https://github.com/maazamirae-droid/hand-tremor-coordination-game)

## Appendix: Troubleshooting

| Problem | Try |
|---|---|
| "No pulse found" | Adjust finger pressure, change LED/sensor spacing, try a brighter LED |
| Wildly jumping BPM | Rest your hand on a table, dim the room light |
| Flat line on plotter | Check divider wiring and that A0 is on the junction row |
| Too many false beats | Raise `MIN_AMPLITUDE` (try 2.5 or 3) |
| Misses real beats | Lower `MIN_AMPLITUDE` (try 1.0) |
| LCD blank blue, no text | Check the 4 I2C wires (VSS/VDD/SDA→A4/SCK→A5), install the LiquidCrystal I2C library, turn the blue contrast trimmer on the back of the module |
| Upload fails | Board and port selection |
