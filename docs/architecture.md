# Code structure

![The sketch calls the Dino Dash and Sensor Monitor modules, which use the audio and sensor modules, which use the Sensor Kit library](images/architecture.svg)

## The main loop

Everything runs from `loop()` in [`StudyBuddy.ino`](../StudyBuddy/StudyBuddy.ino). Each pass takes a
few milliseconds:

1. **Read the knob.** A new value is only accepted when it moves by more than 8 (out of 0–1023), so a
   slightly noisy knob doesn't flicker the menu.
2. **Check the button.** `checkButton()` turns the button's state into one event, described below.
3. **Drink-water reminder.** If the reminder is due and the event is a short press, the press is used
   up as a check-in. The LED blink is updated.
4. **Run the current screen.** A `switch` on `currentState` calls that screen's handler with the event.
5. **Wait 30 ms**, except in Dino Dash, which needs quick button reads and keeps its own frame timing.

No code ever waits for long. Timers compare `millis()` with a stored start time, so the button, the
knob and the water reminder keep working whatever screen is open.

## Screens (states)

```cpp
enum SystemState {
  STATE_MENU,       // main menu
  STATE_SET_FOCUS,  // choosing the focus time
  STATE_FOCUSING,   // countdown running
  STATE_PAUSED,     // countdown paused
  STATE_TIME_UP,    // alarm
  STATE_GAME,       // Dino Dash        (DinoGame.cpp)
  STATE_SENSORS     // Sensor Monitor   (src/sensors/SensorMonitor.cpp)
};
```

The first five screens are small functions inside the sketch (`handleMenu()`, `handleSetFocus()`, …).
The bigger features are **modules** in their own files. The sketch only calls their start and update
functions.

## Button events

![Timeline: pressing down gives event 3, releasing quickly gives 1, holding for 0.8 s gives 2](images/button-events.svg)

| Event | Meaning | Used by |
|---|---|---|
| `0` | nothing happened | n/a |
| `1` | short press, sent on release (held at least 30 ms and under 0.8 s) | confirm, pause, next page, retry |
| `2` | long press, sent while still held, once 0.8 s is reached | back to the menu |
| `3` | the button just went down | Dino Dash jumps; other screens ignore it |

Every press sends `3` first, then either `1` (on release) or `2` (after 0.8 s). A screen that only
cares about short and long presses can ignore `3`.

## The module pattern

Each feature module has the same shape: a **start** function, called once when its screen opens, and
an **update** function, called on every loop pass while the screen is open. Update returns whether
the player wants to leave.

```cpp
// DinoGame.h
enum DinoResult { DINO_PLAYING, DINO_EXIT };
void dinoStart(int buzzerPin);
DinoResult dinoUpdate(unsigned long now, int btnEvent);
```

```cpp
// StudyBuddy.ino: opening the screen from the menu
dinoStart(BUZZER_PIN);
currentState = STATE_GAME;

// ...and running it from loop()
case STATE_GAME:
  if (dinoUpdate(now, btnEvent) == DINO_EXIT) {
    goBackToMenu();
  }
  break;
```

The Sensor Monitor follows the same pattern with `monitorStart()` / `monitorUpdate()` and `MONITOR_EXIT`.
All of a module's own state is `static` inside its `.cpp`, so modules can't clash with each other.

### Sensor modules

Each sensor has its own folder under `src/sensors/` and a matching **begin / poll** pair:

```cpp
// src/sensors/pressure/PressureSensor.h
struct PressureReading {
  float pressureHPa;
  float temperatureC;
};

bool pressureBegin();                                       // false if the sensor isn't connected
bool pressurePoll(unsigned long now, PressureReading& out); // true when `out` holds a new reading
```

- **`begin()`** checks that something answers at the sensor's I2C address. It is safe to call more than once.
- **`poll()`** can be called as often as you like. It decides when to actually read the sensor
  (1, 4 or 10 times a second) and never blocks.

| Folder | Module | Sensor | Reading |
|---|---|---|---|
| `temperature_humidity/` | `TempHumiditySensor` | DHT20 | `temperatureC`, `humidityPercent` |
| `pressure/` | `PressureSensor` | BMP280 | `pressureHPa`, `temperatureC` |
| `acceleration/` | `AccelSensor` | LIS3DHTR | `x`, `y`, `z` in g |

`src/sensors/I2CProbe.h` holds the shared "is anything at this address?" check.

### Audio

[`src/audio/MusicPlayer`](../StudyBuddy/src/audio/MusicPlayer.h) plays a tune on the buzzer without
`delay()`. You start a tune, and `musicUpdate(now)`, called from the game's update, changes notes on
schedule:

```cpp
musicBegin(BUZZER_PIN);
musicPlayLoop(BATTLE_THEME);   // repeat until stopped
musicPlayOnce(LOSE_JINGLE);    // play once, then go quiet
musicEffect(1200, 15);         // a short beep over the music; the tune keeps time
musicStop();
```

Note timing is counted from each note's scheduled start, not from when the code got around to it, so a
slow frame doesn't make the music drift. The tunes are in [`src/audio/Tunes.cpp`](../StudyBuddy/src/audio/Tunes.cpp).

## Dino Dash internals

| | |
|---|---|
| Frame rate | ~30 frames per second (`FRAME_MS = 33`) |
| Drawing | the game area (text rows 2–7, 128 × 48 px) is drawn into `frameBuf` and sent with `Oled.drawTile()`; rows 0–1 hold the score and hints as text |
| Sprites | plain text art in the code, `#` = pixel on. Easy to edit. |
| Collisions | pixel-perfect: the dino only crashes if a lit pixel touches a lit rock pixel |
| Physics | `GRAVITY = 0.7`, `JUMP_SPEED = -6.2` px per frame: about 24 px high and 0.6 s in the air |
| Speed | `START_SPEED + score / 300`, capped at `MAX_SPEED` |
| Rock spacing | `speed × 22 + 24 + random(0..69)` pixels, so there is always room to land and jump again |
| Phases | `PHASE_READY` → `PHASE_RUNNING` → `PHASE_OVER` → (retry) `PHASE_RUNNING` |

## Testing without the board

[`tools/screenshots/`](../tools/screenshots) compiles the real sketch for your computer against
stand-ins for the Arduino and Sensor Kit libraries. It then plays through every screen with fake knob
turns, presses and sensor values, and saves what the OLED would show. The stand-in display uses the
board's real font, so the pictures in these docs match the hardware. Running it also checks that
every screen can be reached without crashing.

```bash
tools/screenshots/make-screenshots.sh   # writes docs/images/screens/*.svg
python3 tools/diagrams/make-diagrams.py  # redraws the diagrams in docs/images/
```
