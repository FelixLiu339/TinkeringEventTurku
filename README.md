# Study Buddy

A desk companion for studying, built on an **Arduino UNO R4 Minima** and the **Arduino Sensor Kit Base**.
It runs a focus timer, reminds you to drink water, shows live readings from the kit's sensors,
and has a small endless-runner game for breaks.

<p>
  <img src="docs/images/screens/menu-dino.svg" width="270" alt="Main menu with Dino Dash selected">
  <img src="docs/images/screens/dino-running.svg" width="270" alt="Dino Dash: the dino jumping over rocks">
  <img src="docs/images/screens/sensors-temp-humidity.svg" width="270" alt="Sensor Monitor showing 22.5 C and 38 % humidity">
</p>

## Features

| | |
|---|---|
| **Focus Timer** | Pick 1–60 minutes with the knob, then pause, resume or cancel. An alarm sounds when the time is up. |
| **Drink-water reminder** | The red LED blinks every 30 minutes. A short press checks you in. |
| **Demo (10 s)** | A 10-second run of the timer with the water reminder at 6 s, handy for showing the project. |
| **Dino Dash** | Press the button to jump over rocks. The game speeds up as you score, plays battle music on the buzzer and keeps a high score. |
| **Sensor Monitor** | Live temperature and humidity, air pressure and acceleration, one page each. |

## Quick start

1. Put the UNO R4 Minima on the Sensor Kit Base and connect it with USB-C.
2. In the **Arduino IDE 2**, install:
   - the **Arduino UNO R4 Boards** package (*Tools → Board → Boards Manager*)
   - the **Arduino_SensorKit** library (*Tools → Manage Libraries*), and accept its dependencies
3. Open [`StudyBuddy/StudyBuddy.ino`](StudyBuddy/StudyBuddy.ino), choose **Arduino UNO R4 Minima** and the board's port, then click **Upload**.

If the text on the screen is upside down, change `Oled.setFlipMode(true)` to `false` in `setup()`.
For command-line builds and Apple Silicon Macs, see [docs/building.md](docs/building.md).

## Controls

There is one knob and one button.

| Input | What it does |
|---|---|
| Turn the knob | Choose a menu item, or set the focus time |
| **Short press** (under 0.8 s) | Confirm, pause or resume, switch sensor page, start or retry the game |
| **Long press** (hold 0.8 s) | Go back to the main menu from any screen |
| Press during Dino Dash | Jump. It happens the moment the button goes down. |

## Documentation

| Guide | What's inside |
|---|---|
| [User guide](docs/user-guide.md) | Every screen, with pictures, and how to use it |
| [Hardware](docs/hardware.md) | Which pins and I2C addresses are used, and the sensors on the kit |
| [Building and uploading](docs/building.md) | Arduino IDE, arduino-cli, Apple Silicon without Rosetta, troubleshooting |
| [Code structure](docs/architecture.md) | How the main loop, the screens and the modules fit together |
| [Extending the project](docs/extending.md) | Worked examples: a new screen, a new sensor, a new tune, tuning the game |

## Project layout

```
StudyBuddy/                  the Arduino sketch (open StudyBuddy.ino)
  StudyBuddy.ino             main loop, menu, focus timer, water reminder
  DinoGame.h / .cpp          Dino Dash game
  src/audio/                 tune player and the tunes
  src/sensors/               Sensor Monitor screen + one folder per sensor
docs/                        documentation and its images
tools/                       flash script for Apple Silicon, screenshot and diagram generators
```

The screen images in these docs come from the real sketch code: `tools/screenshots/make-screenshots.sh`
runs the sketch on a computer and saves what the OLED would show.
