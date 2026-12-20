// Fingertip Pulse Detector (demonstration only, not a medical device)
// LED shines on fingertip, photoresistor reads the reflected light.

#include <Wire.h>
#include <LiquidCrystal_I2C.h>   // install "LiquidCrystal I2C" by Frank de Brabander in Library Manager

// LCD is the I2C type (labelled VSS / VDD / SDA / SCK), not parallel.
// Wire only 4 pins: VSS -> GND, VDD -> 5V, SDA -> A4, SCK -> A5.
LiquidCrystal_I2C* lcd = nullptr;

const int LDR_PIN = A0;
const int LED_PIN = 6;                   // lights the fingertip
const int BUZZER_PIN = 8;                // beeps on each beat
const int BEAT_LED = 13;                 // onboard LED, flashes on each beat

const bool INVERT_SIGNAL = false;        // set true if beats show as dips on the plotter

const unsigned long SAMPLE_MS = 10;      // 100 readings per second
const unsigned long MIN_GAP_MS = 300;    // max 200 BPM
const unsigned long MAX_GAP_MS = 1500;   // min 40 BPM
const float MIN_AMPLITUDE = 1.5;         // smaller than this = no pulse found
const int AVG_N = 5;                     // smoothing window
const int KEEP = 5;                      // beats averaged for BPM

int buf[AVG_N];
int bufIdx = 0;
long bufSum = 0;

float baseline = 0;
float amplitude = 0;
bool above = false;

unsigned long lastSample = 0;
unsigned long lastBeat = 0;
unsigned long lastDisplay = 0;
unsigned long beepUntil = 0;

unsigned long intervals[KEEP];
int nIntervals = 0;
int intervalIdx = 0;

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BEAT_LED, OUTPUT);
  digitalWrite(LED_PIN, HIGH);

  Serial.begin(115200);

  // Auto-detect the LCD address (usually 0x27, sometimes 0x3F)
  Wire.begin();
  byte lcdAddress = 0x27;
  const byte candidates[2] = {0x27, 0x3F};
  for (int i = 0; i < 2; i++) {
    Wire.beginTransmission(candidates[i]);
    if (Wire.endTransmission() == 0) { lcdAddress = candidates[i]; break; }
  }
  lcd = new LiquidCrystal_I2C(lcdAddress, 16, 2);
  lcd->init();
  lcd->backlight();
  lcd->print("Place finger on");
  lcd->setCursor(0, 1);
  lcd->print("LED and sensor");

  int first = analogRead(LDR_PIN);
  for (int i = 0; i < AVG_N; i++) buf[i] = first;
  bufSum = (long)first * AVG_N;
  baseline = first;
  delay(1500);
}

void loop() {
  unsigned long now = millis();

  // switch the beat indicators off after a short blip
  if (beepUntil != 0 && now >= beepUntil) {
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(BEAT_LED, LOW);
    beepUntil = 0;
  }

  if (now - lastSample < SAMPLE_MS) return;
  lastSample = now;

  // 1. read and smooth
  int raw = analogRead(LDR_PIN);
  bufSum -= buf[bufIdx];
  buf[bufIdx] = raw;
  bufSum += raw;
  bufIdx = (bufIdx + 1) % AVG_N;
  float smooth = bufSum / (float)AVG_N;

  // 2. remove the slow baseline, leaving only the pulse wiggle
  baseline += (smooth - baseline) * 0.01;
  float signal = smooth - baseline;
  if (INVERT_SIGNAL) signal = -signal;

  // 3. track how big the pulse signal currently is
  float a = abs(signal);
  if (a > amplitude) amplitude = a;
  else amplitude *= 0.995;

  float threshold = 0.5 * amplitude;

  // 4. detect a beat when the signal rises through the threshold
  if (!above && signal > threshold && amplitude > MIN_AMPLITUDE) {
    above = true;
    unsigned long gap = now - lastBeat;

    if (lastBeat != 0 && gap < MIN_GAP_MS) {
      // too soon after the last beat, ignore it
    } else {
      if (lastBeat != 0 && gap <= MAX_GAP_MS) {
        intervals[intervalIdx] = gap;
        intervalIdx = (intervalIdx + 1) % KEEP;
        if (nIntervals < KEEP) nIntervals++;
      } else {
        nIntervals = 0;                  // gap too long, start again
        intervalIdx = 0;
      }
      lastBeat = now;
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(BEAT_LED, HIGH);
      beepUntil = now + 30;
    }
  } else if (above && signal < 0) {
    above = false;
  }

  // 5. forget old beats if the finger is removed
  if (lastBeat != 0 && now - lastBeat > 3000) {
    nIntervals = 0;
    intervalIdx = 0;
  }

  // 6. send to Serial Plotter (signal and threshold)
  Serial.print(signal);
  Serial.print(",");
  Serial.println(threshold);

  // 7. update the screen twice a second
  if (now - lastDisplay > 500) {
    lastDisplay = now;
    lcd->clear();
    if (amplitude < MIN_AMPLITUDE) {
      lcd->print("No pulse found");
      lcd->setCursor(0, 1);
      lcd->print("Hold still");  // <=16 chars so it is not truncated
    } else if (nIntervals < 3) {
      lcd->print("Measuring...");
    } else {
      unsigned long total = 0;
      for (int i = 0; i < nIntervals; i++) total += intervals[i];
      int bpm = 60000UL / (total / nIntervals);
      lcd->print("BPM: ");
      lcd->print(bpm);
      lcd->setCursor(0, 1);
      lcd->print("Beats avg: ");
      lcd->print(nIntervals);
    }
  }
}
