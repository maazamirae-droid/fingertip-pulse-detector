# LinkedIn Post Draft — Fingertip Pulse Detector

**Suggested media:** The BPM 72 build photo (`images/build-bpm-72.png`, already taken — finger on sensor, LCD readable) as the lead image, plus a short video of finger on sensor with BPM on LCD if available, and the other build photos in `images/`.

**Repo link:** not published yet — replace `[REPO LINK]` in the post below once the GitHub repo is live. Do not post with the placeholder.

---

## Main version

Your fingertip changes how much light it reflects with every single heartbeat. I built a device that measures it. ❤️

This is a fingertip pulse detector built with an Arduino UNO, one LED and one photoresistor — using photoplethysmography (PPG), the same principle behind pulse oximeters and smartwatch heart-rate sensors.

How it works:

💡 An LED shines into my fingertip
📈 With each heartbeat, blood volume in the fingertip rises and falls, changing how much light reflects back to the photoresistor
🧠 The Arduino samples that signal 100 times per second, then smooths it, removes the slow baseline drift, and detects each beat with an adaptive threshold
🖥️ BPM is averaged over the last 5 beats and shown on an LCD, with a beep and LED flash for every heartbeat

The hardest part wasn't the code — it was the physics. Press too hard and you squeeze the blood out of your fingertip and kill the signal. Move slightly and motion artefacts swamp the pulse. A photoresistor is also slow and noisy compared with the photodiodes in real medical devices, which is exactly why making wearable heart-rate sensing robust is such a hard engineering problem.

And it actually works: across 5 resting trials it read within 2 BPM of a manual wrist pulse count every time (mean error 1.0 BPM), and after 30 star jumps it tracked my pulse rising to 109–114 BPM. Overall mean absolute error across all 8 trials: 1.4 BPM. Small sample, one user, manual count as the reference — so proof of concept, not validation — but the full measurement chain works.

This is the third in my series of Arduino biomedical builds, after a non-contact ultrasonic respiration monitor and a hand tremor/coordination game — same approach each time: commodity hardware, real-time signal processing, and honest limitations. This is a proof of concept, not a medical device.

Full code, wiring guide and report: [REPO LINK]

#Arduino #BiomedicalEngineering #EmbeddedSystems #Electronics #BuildInPublic #STEM
