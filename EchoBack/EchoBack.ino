#include "classifier.h"

// Set to 1 for the optional 128x64 I2C SSD1306 from the earlier build.
#define USE_OLED true
#if USE_OLED
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 screen(128, 64, &Wire, -1);
bool screenReady = false;
uint8_t oledAddress = 0;
bool oledStatusReported = false;
#endif

constexpr uint32_t samplePeriodUs = 1000000 / audio::sampleRate;
audio::Features extractor;
int16_t samples[audio::sampleCount];
float features[audio::featureCount];

bool capture() {
  uint32_t deadline = micros();
  for (int16_t &sample : samples) {
    while (static_cast<int32_t>(micros() - deadline) < 0) {/* Wait */}
    if (micros() - deadline >= samplePeriodUs) return false;
    const int reading = analogRead(PA0);
    if (micros() - deadline >= samplePeriodUs) return false;
    sample = (int16_t)(reading - 2048) * 16;
    deadline += samplePeriodUs;
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(PA0, INPUT_ANALOG);
  analogReadResolution(12);
  analogRead(PA0);
  extractor.begin();
#if USE_OLED
  Wire.setSDA(PB9);
  Wire.setSCL(PB8);
  Wire.begin();
  for (uint8_t address = 0x3C; address <= 0x3D; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() != 0) continue;

    oledAddress = address;
    screenReady = screen.begin(SSD1306_SWITCHCAPVCC, address, false, false);
    if (screenReady) break;
  }

  if (screenReady) {
    screen.clearDisplay();
    screen.setTextColor(SSD1306_WHITE);
    screen.setTextSize(1);
    screen.setCursor(0, 0);
    screen.println("EchoBack ready");
    screen.display();
    delay(2000);
  }
#endif
}

void loop() {
#if USE_OLED
  // Wait for the serial monitor so the startup result is visible after USB reconnects.
  if (!oledStatusReported && Serial) {
    if (oledAddress) {
      Serial.print("OLED responds at 0x");
      Serial.println(oledAddress, HEX);
    }
    Serial.println(screenReady ? "OLED test screen sent" : "OLED setup failed");
    oledStatusReported = true;
  }
#endif
  if (Serial.available() && Serial.read() == 'R') {
    if (!capture()) {
      Serial.println("ERROR,record_overrun");
      return;
    }

    Serial.print("PCM,");
    Serial.print(audio::sampleRate);
    Serial.print(',');
    Serial.println(sizeof(samples));
    Serial.write(reinterpret_cast<const uint8_t *>(samples), sizeof(samples));
    return;
  }

  if (!capture()) {
    Serial.println("ERROR,sample_overrun");
    delay(250);
    return;
  }

  const uint32_t started = micros();
  const float level = extractor.extract(samples, features);
  const audio::Prediction prediction = audio::classify(features);
  const uint32_t processingUs = micros() - started;
  Serial.print("SOUND,");
  Serial.print(prediction.label);
  Serial.print(',');
  Serial.print(prediction.score, 3);
  Serial.print(',');
  Serial.print(level, 1);
  Serial.print(',');
  Serial.println(processingUs);

#if USE_OLED
  if (screenReady) {
    screen.clearDisplay();
    screen.setTextColor(SSD1306_WHITE);
    screen.setCursor(0, 8);
    screen.println(prediction.label);
    screen.print("Score ");
    screen.println(prediction.score, 2);
    screen.print(level, 1);
    screen.println(" dBFS");
    screen.display();
  }
#endif
}

