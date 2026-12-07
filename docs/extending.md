# Extending the project

Worked examples for the most common changes. Read [Code structure](architecture.md) first for the
big picture.

- [Add a new screen to the menu](#example-1-add-a-new-screen-to-the-menu)
- [Add a page to the Sensor Monitor](#example-2-add-a-page-to-the-sensor-monitor)
- [Write a new tune](#example-3-write-a-new-tune)
- [Make Dino Dash easier or harder](#example-4-make-dino-dash-easier-or-harder)
- [Change the dino's look](#example-5-change-the-dinos-look)

---

## Example 1: add a new screen to the menu

This example adds a **Light Meter** that shows the brightness from the kit's light sensor (pin A3).

### 1. Write the module

New files go under `StudyBuddy/src/`, because only that folder's subfolders get compiled.

```cpp
// StudyBuddy/src/sensors/light/LightMeter.h
#pragma once
#include <Arduino.h>

enum LightResult { LIGHT_OPEN, LIGHT_EXIT };

void lightStart();
LightResult lightUpdate(unsigned long now, int btnEvent);
```

```cpp
// StudyBuddy/src/sensors/light/LightMeter.cpp
#include "LightMeter.h"
#include "Arduino_SensorKit.h"   // for the Oled object

static const int LIGHT_PIN = A3;
static unsigned long lastDrawMs = 0;

void lightStart() {
  Oled.clearDisplay();
  Oled.drawString(0, 0, "LIGHT METER     ");
  Oled.drawString(0, 7, "          [H]Esc");
  lastDrawMs = 0;
}

LightResult lightUpdate(unsigned long now, int btnEvent) {
  if (btnEvent == 2) return LIGHT_EXIT;          // long press: back to the menu

  if (now - lastDrawMs >= 200) {                 // redraw 5 times a second
    lastDrawMs = now;
    int level = analogRead(LIGHT_PIN);           // 0 = dark ... 1023 = bright
    char text[8];
    snprintf(text, sizeof(text), "%4d", level);
    Oled.draw2x2String(4, 3, text);              // big digits in the middle
  }
  return LIGHT_OPEN;
}
```

### 2. Connect it in `StudyBuddy.ino`

```cpp
#include "src/sensors/light/LightMeter.h"        // with the other includes

enum SystemState {
  // ...existing states...
  STATE_SENSORS,
  STATE_LIGHT                                    // new
};
```

In `handleMenu()`, split the knob into five parts instead of four, and add a menu line. Rows 1–7 are
free under the title, so the menu has room for up to seven items.

```cpp
int newIndex = constrain(lastStableKnob / 205, 0, 4);   // 1024 / 5 ≈ 205

// ...after the Sensor Monitor line:
Oled.setCursor(0, 6);
Oled.print(menuIndex == 4 ? "> Light Meter   " : "  Light Meter   ");   // pad to 16 characters
```

In the short-press block, turn the last `else` into `else if (menuIndex == 3)` and add the new item:

```cpp
} else if (menuIndex == 3) {
  monitorStart(BUZZER_PIN);
  currentState = STATE_SENSORS;
} else {
  lightStart();
  currentState = STATE_LIGHT;
}
```

Finally, run it from the `switch` in `loop()`:

```cpp
case STATE_LIGHT:
  if (lightUpdate(now, btnEvent) == LIGHT_EXIT) {
    goBackToMenu();
  }
  break;
```

**Tips:**
- Pad every text line to 16 characters. Shorter text leaves old characters on the screen.
- Don't use `delay()` in a module. Compare `now` with a stored time, as above.

---

## Example 2: add a page to the Sensor Monitor

Sensor pages live in [`src/sensors/SensorMonitor.cpp`](../StudyBuddy/src/sensors/SensorMonitor.cpp).
To add a fourth page (say, sound level from pin A2):

1. **Write a sensor module** in its own folder, following the begin / poll pattern:

   ```cpp
   // src/sensors/sound/SoundSensor.h
   #pragma once
   #include <Arduino.h>

   struct SoundReading { int level; };           // 0 = quiet ... 1023 = loud

   bool soundBegin();
   bool soundPoll(unsigned long now, SoundReading& out);
   ```

   ```cpp
   // src/sensors/sound/SoundSensor.cpp
   #include "SoundSensor.h"

   static const int SOUND_PIN = A2;
   static const unsigned long READ_EVERY_MS = 100;
   static unsigned long lastReadAt = 0;

   bool soundBegin() { return true; }            // analog: nothing to detect

   bool soundPoll(unsigned long now, SoundReading& out) {
     if (lastReadAt != 0 && now - lastReadAt < READ_EVERY_MS) return false;
     lastReadAt = now;
     out.level = analogRead(SOUND_PIN);
     return true;
   }
   ```

2. **Add the page** in `SensorMonitor.cpp`:
   - Include `"sound/SoundSensor.h"`.
   - Add `PAGE_SOUND` to `enum Page`, before `PAGE_COUNT`.
   - Add a 16-character title to `TITLES`, such as `"SOUND LEVEL  4/4"`, and change the other titles to `n/4`.
   - Add a `case PAGE_SOUND:` to `drawPageFrame()` for the fixed labels and to `monitorUpdate()` to poll and draw.

The short press already cycles through `PAGE_COUNT` pages, so the new page joins the cycle by itself.

---

## Example 3: write a new tune

Tunes are lists of notes in [`src/audio/Tunes.cpp`](../StudyBuddy/src/audio/Tunes.cpp). Each note has
a pitch, a length in the tune's time units, and optional flags:

```cpp
{NOTE_A4, 4}                              // A4 for 4 units
{REST, 2}                                 // silence for 2 units
{NOTE_FS4, 16, NOTE_VIBRATO | NOTE_LEGATO} // long wobbling note, no gap after it
```

Here is the battle theme drawn as a piano roll. Each block is one note:

![Piano roll of the battle theme: war-drum rhythm on D for four bars, then a melody](images/battle-theme.svg)

**Example: a start-up sound.** Add this to `Tunes.cpp`:

```cpp
static const Note STARTUP_NOTES[] = {
  {NOTE_D5, 1}, {NOTE_F5, 1}, {NOTE_A5, 3, NOTE_LEGATO},
};

const Tune STARTUP_TUNE = {
  STARTUP_NOTES, sizeof(STARTUP_NOTES) / sizeof(STARTUP_NOTES[0]),
  80,   // one unit = 80 ms
};
```

Declare it in `Tunes.h`:

```cpp
extern const Tune STARTUP_TUNE;
```

Then, in `setup()` in `StudyBuddy.ino`, replace the two start-up `playBeep()` calls (and the
`delay(80)` between them). Waiting here is fine because `setup()` runs only once:

```cpp
#include "src/audio/Tunes.h"   // with the other includes

musicBegin(BUZZER_PIN);
musicPlayOnce(STARTUP_TUNE);
while (musicIsPlaying()) musicUpdate(millis());
```

**Tips:**
- **Tempo:** at *B* beats per minute, a sixteenth note lasts `60000 / B / 4` ms. That's 100 ms at
  150 BPM; use it as the tune's unit.
- **Pitch range:** the kit's buzzer is quiet below about 250 Hz, so stay at D4 (294 Hz) or above.
- **Notes:** the names in `Tunes.cpp` cover C#4 to A5. To add one, use
  `440 × 2^((n − 69) / 12)` Hz, where *n* is the MIDI note number (A4 = 69, C5 = 72).
- **Piano roll:** after changing the battle theme, redraw it with `python3 tools/diagrams/make-diagrams.py`.

---

## Example 4: make Dino Dash easier or harder

All the game's tuning is in the constants at the top of [`DinoGame.cpp`](../StudyBuddy/DinoGame.cpp):

| Constant | Default | Raise it to… | Lower it to… |
|---|---|---|---|
| `START_SPEED` | `3.5` | start faster | start slower |
| `MAX_SPEED` | `6.0` | let it get faster | keep it calmer |
| `GRAVITY` | `0.7` | make jumps shorter and snappier | make jumps floatier |
| `JUMP_SPEED` | `-6.2` | (more negative) jump higher | (closer to 0) jump lower |
| `JUMP_BUFFER_MS` | `150` | accept presses earlier before landing | demand precise timing |
| `FRAME_MS` | `33` | make the whole game slower | make the whole game faster (needs a fast screen) |

The speed-up rate and rock spacing are in `stepFrame()` and `spawnObstacle()`:

```cpp
speed = min(MAX_SPEED, START_SPEED + score / 300.0f);   // a smaller 300 speeds up sooner
nextGap = speed * 22 + 24 + random(0, 70);               // a bigger 22 leaves more room between rocks
```

If you change the jump, keep `speed * 22` comfortably bigger than the distance the dino covers during
one jump (frames in the air × speed). Otherwise two close rocks can become impossible.

---

## Example 5: change the dino's look

Sprites are text art in `DinoGame.cpp`: `#` is a lit pixel and `.` is empty. The dino has two frames,
`DINO_RUN_A` and `DINO_RUN_B`, that alternate while running. They differ only in the legs.

```cpp
static const char* const DINO_RUN_A[DINO_H] = {
  "..........###.",
  ".........##.##",
  ".........#####",
  // ...12 rows of 14 characters
};
```

To change the size, update `DINO_W` and `DINO_H` to match. Keep every row the same length, and keep
the bottom row as the feet, since it stands on the ground line. Collisions use the exact pixels, so
the hitbox follows the new drawing automatically. Rocks work the same way (`ROCK_SMALL`, `ROCK_TALL`,
`ROCK_PAIR`) and are listed in the `ROCKS` table.

Then run `tools/screenshots/make-screenshots.sh` to update the pictures in the docs.
