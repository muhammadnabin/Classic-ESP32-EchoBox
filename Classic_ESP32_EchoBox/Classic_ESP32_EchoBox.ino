/*
  ============================================================
  Classic ESP32 EchoBox - ESP32 Bluetooth Speaker (A2DP)
  Built by Nabin
  Original author: Muhammad Nabin
  ============================================================


  What it does
  ------------
  Turns a classic ESP32 (WROOM / WROVER) into a Bluetooth speaker.

  THIS IS NOT BLE. It is Bluetooth *Classic* A2DP:
    Phone/PC --Bluetooth Classic A2DP--> Classic ESP32 (decode)
             --I2S PCM--> MAX98357A amp --> Speaker
  BLE (Bluetooth Low Energy) cannot carry a normal phone-to-
  speaker music stream like this; A2DP is a Bluetooth Classic
  profile. Only the original ESP32 has Bluetooth Classic -
  ESP32-S2/S3/C3/C5/C6 are BLE-only, so they cannot run this
  sketch as a Bluetooth speaker at all. That hardware fact is
  exactly why the project is named Classic ESP32 EchoBox.

  What it does: pair as "Classic ESP32 EchoBox", play audio,
  phone/PC volume buttons work (AVRCP), track title/artist and
  play status are logged to Serial when the source sends them,
  auto-reconnects to the last device after a drop.
  What it does NOT do: no BLE, no microphone, no hands-free
  calls, no display/buttons/battery management in this sketch.

  NOTE: A2DP is Bluetooth *Classic*, not BLE. This needs an
  original (classic) ESP32 with Bluetooth Classic - that is
  why the project is named Classic ESP32 EchoBox.
  ESP32-S2/S3/C3/C5/C6 are BLE-only and cannot run A2DP.

  Wiring
  ------
    MAX98357A   ESP32
    ---------   -----
    LRC / WS    GPIO 26
    BCLK        GPIO 27
    DIN         GPIO 25
    VIN         5V   (recommended; 3.3V works but quieter)
    GND         GND
    SD          leave floating, or tie to 3.3V to enable
    GAIN        floating = 15 dB, GND = 9 dB, 3.3V = 18 dB
    OUT+ / OUT- speaker (never connect either side to GND)

  Libraries / board support
  -------------------------
    - ESP32 Arduino core 3.0.0 or later (provides ESP_I2S.h)
    - ESP32-A2DP by Phil Schatzmann (BluetoothA2DPSink)
  AudioTools is NOT required for this ESP_I2S variant.

  Licence
  -------
  Built by Nabin Attribution Licence — see LICENSE.
  Use it, build on it, but keep the credit:
    Built by Nabin
    Original author: Muhammad Nabin
*/

#include <Arduino.h>
#include "ESP_I2S.h"
#include "BluetoothA2DPSink.h"

// ------------------------------------------------------------
// Configuration
// ------------------------------------------------------------

// Name shown on the phone/PC during pairing.
static const char *BT_DEVICE_NAME = "Classic ESP32 EchoBox";

// I2S pins to the MAX98357A (see wiring table above).
static const uint8_t I2S_SCK   = 27;  // BCLK  -> MAX98357A BCLK
static const uint8_t I2S_WS    = 26;  // LRCLK -> MAX98357A LRC/WS
static const uint8_t I2S_SDOUT = 25;  // DATA  -> MAX98357A DIN

// Startup volume (0..100). Deliberately not 100: full-scale output
// into a 15-18 dB gain stage clips easily. The phone/PC volume
// buttons take over after connection (AVRC volume sync).
static const int DEFAULT_VOLUME = 80;

// Auto-reconnect tries to the last paired device after a drop.
// Keep this modest so another phone can still connect reasonably
// soon if the first one is gone.
static const int AUTO_RECONNECT_TRIES = 100;

// ------------------------------------------------------------
// Objects and shared state
// ------------------------------------------------------------

I2SClass i2s;
BluetoothA2DPSink a2dp_sink(i2s);

// Written from Bluetooth callbacks, read in loop(). Keep the
// callbacks tiny: record state only, print from loop().
static volatile esp_a2d_connection_state_t conn_state =
    ESP_A2D_CONNECTION_STATE_DISCONNECTED;
static volatile bool conn_state_changed = false;
static volatile bool audio_playing = false;
static volatile int  current_volume = DEFAULT_VOLUME;
static volatile bool volume_changed = false;

// ------------------------------------------------------------
// Bluetooth callbacks
// ------------------------------------------------------------

void on_connection_state_changed(esp_a2d_connection_state_t state, void *) {
  conn_state = state;
  conn_state_changed = true;
}

void on_audio_state_changed(esp_a2d_audio_state_t state, void *) {
  audio_playing = (state == ESP_A2D_AUDIO_STATE_STARTED);
}

void on_volume_changed(int volume) {
  current_volume = volume;
  volume_changed = true;
}

// AVRCP metadata (title/artist/album) when the source sends it.
// Printed directly: these are infrequent, human-scale events.
void on_avrc_metadata(uint8_t id, const uint8_t *text) {
  const char *label = nullptr;
  switch (id) {
    case ESP_AVRC_MD_ATTR_TITLE:  label = "Title";  break;
    case ESP_AVRC_MD_ATTR_ARTIST: label = "Artist"; break;
    case ESP_AVRC_MD_ATTR_ALBUM:  label = "Album";  break;
    default: return;
  }
  Serial.printf("Now playing %s: %s\n", label, (const char *)text);
}

void on_avrc_playstatus(esp_avrc_playback_stat_t status) {
  const char *label = "unknown";
  switch (status) {
    case ESP_AVRC_PLAYBACK_STOPPED:  label = "stopped";  break;
    case ESP_AVRC_PLAYBACK_PLAYING:  label = "playing";  break;
    case ESP_AVRC_PLAYBACK_PAUSED:   label = "paused";   break;
    case ESP_AVRC_PLAYBACK_FWD_SEEK: label = "forward seek"; break;
    case ESP_AVRC_PLAYBACK_REV_SEEK: label = "reverse seek"; break;
    default: break;
  }
  Serial.printf("Playback: %s\n", label);
}

// ------------------------------------------------------------
// Status LED (only if the board defines one)
//   slow blink : waiting for a Bluetooth connection
//   solid on   : connected
// ------------------------------------------------------------

static void update_status_led() {
#ifdef LED_BUILTIN
  if (conn_state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
    digitalWrite(LED_BUILTIN, HIGH);
  } else {
    digitalWrite(LED_BUILTIN, (millis() / 500) % 2 ? HIGH : LOW);
  }
#endif
}

// ------------------------------------------------------------
// Setup / loop
// ------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(100);

#ifdef LED_BUILTIN
  pinMode(LED_BUILTIN, OUTPUT);
#endif

  Serial.println();
  Serial.println(F("========================================"));
  Serial.println(F("  Classic ESP32 EchoBox - ESP32 Bluetooth Speaker"));
  Serial.println(F("  Built by Nabin"));
  Serial.println(F("  Original author: Muhammad Nabin"));
  Serial.println(F("========================================"));

  // Configure I2S pins explicitly, then start I2S TX:
  // stereo, 16-bit, 44.1 kHz (A2DP standard rate; the sink
  // adjusts if the source negotiates a different rate).
  i2s.setPins(I2S_SCK, I2S_WS, I2S_SDOUT);

  if (!i2s.begin(I2S_MODE_STD,
                 44100,
                 I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_STEREO,
                 I2S_STD_SLOT_BOTH)) {
    Serial.println(F("ERROR: Failed to initialize I2S!"));
    Serial.println(F("Check MAX98357A wiring and 5V power, then reset."));
    // Fast-blink forever so the failure is visible without Serial.
    while (true) {
#ifdef LED_BUILTIN
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
#endif
      delay(150);
    }
  }
  Serial.println(F("I2S ready: BCLK=GPIO27  LRC=GPIO26  DIN=GPIO25"));

  // Register status callbacks before starting the sink.
  a2dp_sink.set_on_connection_state_changed(on_connection_state_changed);
  a2dp_sink.set_on_audio_state_changed(on_audio_state_changed);
  a2dp_sink.set_on_volumechange(on_volume_changed);
  a2dp_sink.set_avrc_metadata_callback(on_avrc_metadata);
  a2dp_sink.set_avrc_rn_playstatus_callback(on_avrc_playstatus);

  // Reconnect automatically to the last device after a drop.
  a2dp_sink.set_auto_reconnect(true, AUTO_RECONNECT_TRIES);

  // Start Bluetooth Classic A2DP sink.
  a2dp_sink.start(BT_DEVICE_NAME);
  a2dp_sink.set_volume(DEFAULT_VOLUME);

  Serial.print(F("Bluetooth ready. Pair to '"));
  Serial.print(BT_DEVICE_NAME);
  Serial.println(F("' and play audio."));
}

void loop() {
  if (conn_state_changed) {
    conn_state_changed = false;
    Serial.print(F("Bluetooth: "));
    Serial.println(a2dp_sink.to_str(conn_state));
    if (conn_state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
      Serial.println(F("Connected. Play audio from your phone/PC."));
    }
  }

  if (volume_changed) {
    volume_changed = false;
    Serial.print(F("Volume: "));
    Serial.println(current_volume);
  }

  update_status_led();
  delay(50);  // A2DP + I2S run in background tasks.
}
