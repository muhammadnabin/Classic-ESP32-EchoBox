<div align="center">

![Classic ESP32 EchoBox hero banner](docs/hero-banner.svg)

# Classic ESP32 EchoBox

### Classic ESP32 Bluetooth Speaker — Bluetooth Classic A2DP + MAX98357A I2S Amplifier

**Built by Nabin**

[![Platform](https://img.shields.io/badge/Platform-Classic%20ESP32%20only-green)](#why-classic-esp32-only)
[![Audio](https://img.shields.io/badge/Audio-Bluetooth%20Classic%20A2DP%20(not%20BLE)%20%2B%20I2S-cyan)](#not-ble--bluetooth-classic-a2dp)
[![Licence](https://img.shields.io/badge/Licence-Custom%20Attribution-green)](#licence)

</div>

Turn a **classic ESP32** into a real Bluetooth speaker. Your phone or PC
streams music over **Bluetooth Classic A2DP**, the ESP32 decodes it and
sends the audio over **I2S** to a **MAX98357A** class-D amplifier, and
the amplifier drives the speaker. YouTube, Spotify, local players —
anything that can play to a Bluetooth speaker works.

---

## NOT BLE — Bluetooth Classic A2DP

**This project is not BLE.** BLE (Bluetooth Low Energy) is the low-power
Bluetooth used by sensors, beacons and wearables; it does not carry a
normal phone-to-speaker music stream. A Bluetooth speaker uses **A2DP**
(Advanced Audio Distribution Profile), which is a **Bluetooth Classic**
profile. The companion profile **AVRCP** carries volume, play/pause
status and track metadata (title/artist) between phone and speaker.

So the signal flow is:

```text
Phone / PC
   │  Bluetooth Classic A2DP (SBC audio stream) + AVRCP (volume/metadata)
   ▼
Classic ESP32 (WROOM / WROVER)   ← decodes A2DP to PCM audio
   │  I2S (BCLK GPIO27, LRC/WS GPIO26, DIN GPIO25)
   ▼
MAX98357A class-D amplifier      ← digital PCM in, speaker power out
   │  OUT+ / OUT− (bridged output)
   ▼
Speaker (4–8 Ω)
```

### Why classic ESP32 only?

Only the **original ESP32** (WROOM/WROVER modules, e.g. DevKit V1) has
Bluetooth Classic hardware. **ESP32-S2, S3, C3, C5 and C6 are BLE-only**
(or have no Bluetooth at all, like S2) — they physically cannot act as
an A2DP Bluetooth speaker, and no firmware can add Bluetooth Classic to
them. That hardware fact is exactly why this project is named
**Classic ESP32 EchoBox**.

| Chip | Bluetooth | Can run EchoBox as Bluetooth speaker? |
|---|---|---|
| **Classic ESP32 (WROOM/WROVER)** | Classic + BLE | ✅ Yes |
| ESP32-S2 | none | ❌ No |
| ESP32-S3 / C3 / C5 / C6 | BLE only | ❌ No (no A2DP) |

---

## What it can and cannot do

**Can:**
- Appear as **`Classic ESP32 EchoBox`** in Bluetooth pairing lists
- Stream music/audio from phone, tablet or PC (Bluetooth Classic A2DP)
- Phone/PC volume buttons control speaker volume (AVRCP volume sync)
- Log track title/artist/album and play/pause status to Serial Monitor
  when the source sends AVRCP metadata
- Auto-reconnect to the last paired device after a connection drop
- Status LED on boards that have one (slow blink = waiting for
  connection, solid = connected, fast blink = I2S init failure)
- Safe 80% startup volume so the amp gain stage does not clip instantly

**Cannot / not included:**
- ❌ No BLE mode — this is Bluetooth Classic only, by design
- ❌ No microphone, no hands-free calls (no HFP profile)
- ❌ No display, buttons or battery management in this sketch
  (listed under [Future ideas](#future-ideas))
- ❌ Cannot run on ESP32-S2/S3/C3/C5/C6 as a Bluetooth speaker
  (BLE-only chips, see above)

---

## Hardware

| Part | Notes |
|---|---|
| Classic ESP32 development board | WROOM/WROVER, e.g. DevKit V1 — **must be classic ESP32** |
| MAX98357A I2S amplifier module | 3 W class-D, I2S input |
| Speaker | 4–8 Ω, 3 W or greater recommended |
| Power supply | USB or regulated 5 V, ≥ 1 A recommended |
| Jumper wires / breadboard | For prototyping |

## Wiring

![Wiring diagram](docs/wiring-diagram.svg)

*Diagram (not a photo of the actual build). Classic ESP32 → MAX98357A → speaker.*

| MAX98357A pin | Classic ESP32 pin | What it does |
|---|---|---|
| **LRC / WS** | GPIO **26** | I2S word select (left/right clock) |
| **BCLK** | GPIO **27** | I2S bit clock |
| **DIN** | GPIO **25** | I2S audio data into the amp |
| **VIN** | **5V** | Amp power (5 V recommended for best output) |
| **GND** | GND | Common ground |
| **SD** | leave floating, or tie to 3.3V | Amp enable/shutdown |
| **GAIN** | floating = 15 dB, GND = 9 dB, 3.3V = 18 dB | Amp gain setting |

Speaker connects across **OUT+** and **OUT−** — never connect either
speaker wire to GND; the MAX98357A output is bridged (BTL).

---

## Software setup

1. Install **Arduino IDE** and the **ESP32 board support package
   3.0.0 or later** (the sketch uses the `ESP_I2S.h` API from the core).
2. Install the **ESP32-A2DP** library by Phil Schatzmann from upstream:
   <https://github.com/pschatzmann/ESP32-A2DP>
   (Sketch → Include Library → Add .ZIP Library, or clone into your
   Arduino `libraries` folder. This repo intentionally does **not**
   bundle library zips, so they never go stale here.)
   AudioTools is **not** required for this ESP_I2S variant.
3. Open `Classic_ESP32_EchoBox/Classic_ESP32_EchoBox.ino`, select your
   classic ESP32 board and port, and upload.
4. Power the ESP32 + amplifier from USB or a 5 V supply.
5. On your phone/PC, pair with **`Classic ESP32 EchoBox`** and play audio.
6. Optional: open Serial Monitor at **115200 baud** to see connection
   state, volume, playback status and track title/artist logs.

### Behaviour notes

- **Pairing:** first time, pair from the phone/PC Bluetooth settings.
  After that, EchoBox auto-reconnects to the last device.
- **Volume:** starts at 80%; after connection the phone/PC volume
  buttons take over (AVRCP). If Android caps the volume, disable
  *Absolute Volume* in Developer Options.
- **LED:** slow blink while waiting, solid when connected, fast blink
  forever if I2S initialisation fails (check wiring/power).
- **Metadata:** title/artist/album appear in Serial Monitor only if
  the source app sends AVRCP metadata — not every app does.

## Tips for better sound

- Use a solid **5 V supply (≥ 1 A)**; running the amp from 3.3 V
  reduces output power.
- **GAIN → 3.3V** gives the loudest setting (~18 dB) but clips
  sooner; floating (15 dB) is a good default.
- A **4 Ω speaker** gets more power than 8 Ω from the same supply.
- A small enclosure/box improves volume and bass a lot.
- Keep speaker wires short and twisted to reduce noise.

## Troubleshooting

| Symptom | Check |
|---|---|
| Device not visible in Bluetooth list | Board must be **classic ESP32** (not S3/C3/C5/C6 — BLE-only, no A2DP); check Serial log for "Bluetooth ready" |
| Connected but silent | Speaker on OUT+/OUT− (not GND), SD pin enabled, VIN at 5 V, I2S pins 25/26/27 |
| Distortion at high volume | Lower phone volume, or set GAIN to 9 dB (GND) |
| Volume buttons do nothing | Disable Android *Absolute Volume*; reconnect once |
| No title/artist in Serial | Source app may not send AVRCP metadata — audio still works |
| Won't reconnect after ESP32 restart | Forget the device on the phone and pair again once |
| "Failed to initialize I2S" in Serial / fast-blinking LED | Wiring/power to the MAX98357A |

## Repository layout

```text
.
├── Classic_ESP32_EchoBox/
│   └── Classic_ESP32_EchoBox.ino  # Main sketch (classic ESP32 only)
├── docs/
│   ├── hero-banner.svg     # Banner image
│   └── wiring-diagram.svg  # Wiring diagram
├── CHANGELOG.md
├── LICENSE
└── README.md
```

## Future ideas

- OLED display for track / connection status
- Buttons or IR remote for play/pause/skip (AVRCP)
- Battery power management for portable use
- EQ / DSP processing

## Licence

This project is released under the custom **Built by Nabin Attribution
Licence** (see [`LICENSE`](LICENSE)). You may use, copy, modify, and
distribute it, including commercially, but you must keep clear visible
credit — **Built by Nabin**, original author **Muhammad Nabin** — and
must not claim the original work as your own or remove the credit and
licence notices. Copies lawfully obtained earlier under the previous
MIT License retain their MIT rights. Third-party libraries remain
under their own licences.

---

<div align="center">

**Built by Nabin**

Original author: **Muhammad Nabin**

</div>
