# Star Trek Alert for ESP32 CYD

Firmware for the ESP32-2432S028R with a 320 × 240 ILI9341 display and XPT2046 resistive touch. It draws the LCARS frame, scanning bars, and Auto-Destruct countdown on the ESP32. The four sound clips are embedded in flash. Connect a compatible speaker to the board's P4 speaker connector to hear them.

The board starts silently in Condition Green. Tap an alert to change the display and play its sound once. **Self Destruct** starts a 20-second countdown that holds at zero. Tap it again to restart, or select any other alert to exit.

## Build and flash

For the LCDWIKI E32R28T marked **2.8″ LCD Display ESP32-32E**, add `-e lcdwiki_e32r28t` to both PlatformIO commands below. This profile uses GPIO22 for the red LED and GPIO4 for the audio amplifier. Its build output is under `cyd/.pio/build/lcdwiki_e32r28t/`.

With Python installed, run these commands from the repository root. The audio preparation command uses FFmpeg from your PATH or the copy supplied by `imageio-ffmpeg`.

```powershell
python -m pip install platformio imageio-ffmpeg
python cyd/prepare_audio.py
python -m platformio run -d cyd
python -m platformio run -d cyd -t upload
```

The build places the application binary at `cyd/.pio/build/cyd/firmware.bin`. For a first flash, use the PlatformIO upload command so it also writes the bootloader and partition table. Flashing replaces the firmware already on the connected board. The project uses the ESP32 4 MB flash layout.

If the touch targets are offset, adjust `TouchMinX`, `TouchMaxX`, `TouchMinY`, and `TouchMaxY` in `src/main.cpp` for your panel.

[CYD board pinout](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md)
