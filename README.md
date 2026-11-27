# Record through the STM32 microphone

This build adds USB recording to EchoBack. Serial Monitor still shows predictions
when the board is idle. The OLED is disabled for the microphone test.

## Flash

Open EchoBack/EchoBack.ino in Arduino IDE. Select Generic STM32F4 series,
BlackPill F411CE (HSE 25Mhz), USB support CDC (generic Serial supersedes
U(S)ART), and upload method STM32CubeProgrammer (DFU). Enter DFU with BOOT0
held while tapping RESET, then upload. Return to normal mode with BOOT0
released and RESET tapped once. Check the board's COM port and close Serial
Monitor before recording.

## Record and train

Open this extracted folder in VS Code. Run these in its PowerShell terminal.
Replace COM9 if Windows assigned another port.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Record-EchoBack.ps1 -Port COM9 -Split train -Count 8
powershell -NoProfile -ExecutionPolicy Bypass -File .\Record-EchoBack.ps1 -Port COM9 -Split test -Count 4
py .\train.py .\dataset
```

The recorder prompts for background, a reversing-alarm playback, and speech.
Begin each sound before pressing Enter and keep it going until the script
prints Saved. Each WAV contains one 1.024-second microphone window. Vary
speaker distance, alarm recordings, speech, and background. Use separate
source recordings or sessions during the test run. The recorder reports
peak-to-peak amplitude and ADC rail hits per take. If loud audio barely
changes the signal or produces frequent rail hits, check the microphone
and gain before training.

The trainer prints a confusion matrix and writes EchoBack/model.h. Reflash
the sketch to use the new model. The included header is the original
synthetic demo model until you run training against your own recordings.
