# fastWatch

A minimal, high-refresh stopwatch for Windows, built to measure **glass-to-glass latency**: the delay between a camera capturing an image and a video player showing it.

## How it works

fastWatch draws an `MM:SS.mmm` timer with Direct2D and redraws it as fast as the machine allows. VSync is turned off (`D2D1_PRESENT_OPTIONS_IMMEDIATELY`) and time comes from `QueryPerformanceCounter`. The window stays on top of other windows, so it remains visible next to your video player.

## Measuring camera-to-player delay

1. Start `fastwatch.exe` and press **Space** to start the timer.
2. Point the camera under test at the fastWatch window.
3. Open the camera's stream in the video player. The player can be another window on the same PC or a separate device placed in front of the screen.
4. Capture both at the same instant: a screenshot if both are on the same screen, or a photo taken with another camera if the player is a separate device.
5. Subtract the time shown in the video player from the live time in fastWatch:

   ```
   delay = live time − time shown in player
   ```

Take several readings and average them, because a single capture can land between two frames.

### Example

![fastWatch on a PC screen, with a phone in front of it playing the camera stream](stopwatch_test.jpg)

The camera streams to the phone on the left, which plays it back. fastWatch, on the right, shows the live time of about `01:45.335`. The phone shows `01:45.138`, so the delay is about **200 ms**.

The last digit of the live time is blurred (`3` and `5` overlap) because the photo's exposure spanned two refreshes. This is normal: read the digits you can, and treat the result as accurate to about one frame.

### Accuracy notes

- **Display refresh rate limits resolution.** The digits change only when the monitor refreshes: about 16.7 ms at 60 Hz, 6.9 ms at 144 Hz. Treat each reading as ± one frame.
- **Camera exposure and frame rate.** Long exposures can blur two values together. A 30 fps camera adds up to 33 ms of sampling uncertainty.
- If the player is a separate device, its own display refresh and the photographing camera's shutter add a little extra uncertainty. When the player runs on the same PC, put it on the same monitor as fastWatch so both share the same refresh timing.

## Controls

| Key       | Action             |
|-----------|--------------------|
| `Space`   | Start / pause      |
| `R`       | Stop and reset     |
| `Esc`     | Quit               |

The window can be resized. The text stays centered.

## Building

Requires Windows and the Windows SDK (Direct2D and DirectWrite ship with Windows).

**MSVC** (from a *Developer Command Prompt for Visual Studio*):

```bat
cl /O2 /EHsc fastwatch.cpp user32.lib d2d1.lib dwrite.lib
```

**MinGW-w64** (untested):

```sh
g++ -O2 fastwatch.cpp -o fastwatch.exe -mwindows -ld2d1 -ldwrite
```

## Notes

- The render loop is busy-waiting by design, so expect one CPU core to run at high usage while the app is open.
- The font is Consolas, 72 pt bold, so the digits don't shift as they change.
