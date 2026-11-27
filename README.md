# EchoBack trained demo

Open EchoBack/EchoBack.ino in Arduino IDE and upload it using the STM32 steps below. The generated EchoBack/model.h is already included. Set USE_OLED to 1 for the compatible OLED. To train again with the included dataset, run py train.py dataset.

The dataset has 32 training clips and 10 held-out clips. Background is generated motor hum and noise. Reverse alarms are generated tonal beeps mixed with that background. Speech is Microsoft Zira synthesized instructions mixed with generated background. No DINOS or real forklift recordings were used. The held-out set uses separate clips and beep frequencies with the same generation approach. See training-results.txt for Python and desktop C++ checks.

For a controlled demo, play a WAV from dataset/reverse_alarm/test and look for reverse_alarm on the serial monitor or optional OLED. Then play a background or speech WAV. These results do not establish accuracy with real alarms, human voices, or a different microphone. STM32 flashing and live ADC timing still need a hardware check.
# EchoBack on-device sound classifier

Train on the laptop and flash the generated weights with the STM32 sketch. The
STM32F411 records from its ADC, extracts spectral and level features, and predicts
the closest learned sound class. USB serial lets you inspect predictions or
feed them into EchoBack's separate speech and priority playback system.

## 1. Prepare recordings

Start with `background`, `reverse_alarm`, and `speech`. Optionally add
`impact` or `engine` if you can collect distinct examples. Put recordings
with the alarm over typical background noise in the alarm class. Include
ordinary machinery, similar beeps and silence among the negative examples.
Use examples from the environment and mic you plan to demo with.

```text
dataset/
  background/
    train/
    test/
  reverse_alarm/
    train/
    test/
  speech/
    train/
    test/
```

Each class needs at least two training WAV files and one test WAV file.
Aim for 10–20 separately recorded training clips per class to start. Keep
entire recording sessions or source clips out of training for the test set.
Avoid putting different slices of one recording in both sets.

Export each clip as 16-bit PCM WAV at 8,000 Hz. Mono works best.
Stereo is downmixed automatically. Use clips at least 1.024 seconds long.
If you have FFmpeg installed, convert a clip with:

```powershell
ffmpeg -i input.wav -ac 1 -ar 8000 -c:a pcm_s16le output.wav
```

## 2. Train and export

From this folder, run the following with Python 3.10 or newer. The trainer
uses the Python standard library.

```powershell
py train.py dataset
```

Read the printed confusion matrix. Rows are true classes and columns are
predictions. Check how frequently background or similar beeps get predicted
as reversing alarms. The command writes `EchoBack/model.h`, which the
sketch needs for compilation. This demo package includes weights trained on the bundled synthetic dataset.
Re-run training and reflash when you add classes or change the recordings.

## 3. Connect the mic and flash

With the board unpowered, verify the analog mic module's power and output
specifications. For a module that supports 3.3 V power and has an
amplified, biased waveform output that stays within 0–3.3 V, connect
`VCC` to `3V3`, `GND` to `GND`, and `OUT` to `PA0`.
An envelope-only or digital threshold output cannot supply the audio waveform
this model uses. Check the output with a scope if the module is unidentified.

Open `EchoBack/EchoBack.ino` in Arduino IDE. Use the STM32duino
BlackPill F411CEU6 25 MHz board profile if it matches your kit, select
STM32CubeProgrammer (SWD), and enable the USB CDC option that maps generic
`Serial` to USB. Upload through the ST-Link. Open Serial Monitor at 115200
on the STM32 board's USB CDC port.

To enable the optional SSD1306 screen from the earlier build, set
`USE_OLED` to `1` and install Adafruit SSD1306 and Adafruit GFX with
their dependencies. The sketch assumes a 128×64 I²C display at address
`0x3C`, with SDA on `PB7` and SCL on `PB6`.

## 4. Check live predictions

```text
SOUND,reverse_alarm,0.867,-31.4,12345
```

The fields are the predicted record label, relative model score, digital
microphone level in dBFS, and feature extraction plus inference time in
microseconds. The score expresses relative preference among the available
classes. It can be high for an unfamiliar sound. dBFS does not measure
acoustic dB SPL. The model classifies a whole 1.024-second window.

Play held-out recordings through a speaker and check the board predictions.
Then try room noise, speech over machinery, and beeps resembling the alarm.
If you repeatedly see `ERROR,sample_overrun`, the sketch couldn't keep
the polling ADC on schedule. Profile capture on the board and move to
timer-triggered ADC with DMA if needed. The example processes and reports
each completed window before it starts the next capture.

## EchoBack integration

Use the reported class and score for the normal monitoring view. In your
alert controller, use held-out and on-device results to choose when to
raise a warning. For the demo, require a consistent alarm prediction
across adjacent windows, and measure how that affects alert delay. Your
existing alert controller can activate the LED, vibration, and spoken
warning. The classifier sketch demonstrates the embedded sound path and
optional display. Speech transcription, replay, and distance sensing use
their own components.

