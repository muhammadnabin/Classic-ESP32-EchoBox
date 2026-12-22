# Changelog

All notable changes to Classic ESP32 EchoBox are documented here.
Versioning uses **Mark** numbers.

**Built by Nabin** · Original author: **Muhammad Nabin**

## Mark 1.0.0 — 2026-12-23

First organized release, renamed **Classic ESP32 EchoBox**
(previously `32_MusicBox`, created 2025-10-02). Classic ESP32
only, because Bluetooth A2DP needs Bluetooth Classic.

### Code

- Connection, audio-state, and volume callbacks with Serial status logs
- AVRCP metadata (title/artist/album) and playback-status Serial logging
- README/code/diagram now explain everywhere: NOT BLE, Bluetooth
  Classic A2DP only, why S3/C3/C5/C6 cannot run it, full signal flow,
  can/cannot scope, behaviour and troubleshooting
- Auto-reconnect to the last paired device (100 tries)
- Startup volume set to a safer 80% instead of forced 100%
  (phone/PC volume buttons take over via AVRC)
- Onboard status LED where available: slow blink while waiting,
  solid when connected, fast blink on I2S init failure
- Fixed stale header comment (Bluetooth name, SD/GAIN wiring notes)
- Sketch header now carries Built by Nabin / Muhammad Nabin credit
  and the Bluetooth Classic (not BLE) hardware requirement

### Documentation

- Professional README: features, signal flow, wiring table + diagram,
  setup steps, sound tips, troubleshooting, repository layout
- Added hero banner and wiring diagram images under `docs/`
- Corrected requirements: ESP32 Arduino core **3.0.0+** for the
  `ESP_I2S.h` API; AudioTools is not required for this variant
- Clarified that A2DP needs a classic ESP32 (WROOM/WROVER);
  ESP32-S2/S3/C3/C5/C6 are BLE-only and cannot run it
- Removed bundled library zips; README links upstream ESP32-A2DP
  so the library never goes stale in this repo

### Licence

- Replaced MIT with the custom **Built by Nabin Attribution Licence**:
  use, copy, modify, and distribute — including commercially — with
  mandatory visible credit (**Built by Nabin**, original author
  **Muhammad Nabin**); no claiming original authorship, no removing
  credit/notices, no implied endorsement, provided as-is.
- Copies lawfully obtained earlier under MIT retain their MIT rights.

## 2025-10-02 — Initial version

- ESP32 Bluetooth Classic A2DP sink (`32_MusicBox By Nabin`)
- I2S output to MAX98357A: BCLK GPIO27, LRC GPIO26, DIN GPIO25
- MIT licence, README with wiring and usage notes
