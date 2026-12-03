# Star Trek Alert

A WinUI 3 desktop alert panel for Windows x64, with a Picard-inspired LCARS layout and a Voyager data cascade in the header.

![Star Trek Alert showing Condition Green, Yellow Alert, Red Alert, and the Auto-Destruct countdown](demo-v1.2.0.png)

## Run

Download `StarTrekAlert.exe` from the [latest Windows x64 release](https://github.com/Shadewalker-Eng/star-trek-alert/releases/latest) and open it. Keep the original filename when moving the app.

- **Condition Green**, **Yellow Alert**, and **Red Alert!** change the frame color and show the corresponding animation.
- **Self Destruct** turns the frame red and starts the animated countdown. Select any regular alert to return to its display.
- Each button plays its sound once per press. Press the same button again to replay the sound.

## Build

Use Windows with the .NET 8 SDK. From the repository root, publish the standalone executable with:

```powershell
dotnet publish StarTrekAlert.csproj -c Release -r win-x64 --self-contained true -p:PublishSingleFile=true -p:IncludeAllContentForSelfExtract=true -p:EnableMsixTooling=true -o publish
```

Open `publish\StarTrekAlert.exe`.

## ESP32 Cheap Yellow Display

The [CYD firmware](cyd/README.md) targets the ESP32-2432S028R with an ILI9341 display. It draws the animations live and plays the alert sounds from flash.
