# User guide

Study Buddy is controlled with the **knob** and the **button** on the Sensor Kit Base.

- **Turn the knob** to choose things.
- **Short press** (release within 0.8 s) to confirm.
- **Long press** (hold for 0.8 s) to go back to the main menu, from any screen.

![Map of all screens and the presses that move between them](images/screen-flow.svg)

## Main menu

<img src="images/screens/menu-focus.svg" width="320" alt="Main menu, Focus Timer selected">

The knob's range is split into four equal parts, one per item, from **Focus Timer** at one end to
**Sensor Monitor** at the other. The `>` arrow shows the selected item, and the buzzer clicks when
the selection changes. A short press opens the selected item.

## Focus Timer

| Set the time | Counting down | Paused |
|---|---|---|
| <img src="images/screens/focus-set.svg" width="250" alt="Set focus time: 25 min"> | <img src="images/screens/focus-running.svg" width="250" alt="Focusing countdown"> | <img src="images/screens/focus-paused.svg" width="250" alt="Paused countdown"> |
| Turn the knob to pick 1–60 minutes. Short press starts. | Short press pauses. Long press cancels. | Short press resumes. Long press cancels. |

When the countdown reaches zero, the alarm beeps on and off until you press the button:

<img src="images/screens/time-up.svg" width="320" alt="TIME IS UP! Take a Break!">

## Drink-water reminder

The water reminder runs in the background on every screen. Every **30 minutes** the red LED starts
blinking, and the focus screen shows a warning:

<img src="images/screens/demo-water.svg" width="320" alt="DEMO FOCUSING with ! DRINK WATER !">

While the LED blinks, the next **short press counts as "I drank water"**. It turns the LED off and
plays a check-in beep, and it doesn't do anything else, so it won't pause your timer by accident.
The one exception is Dino Dash, where presses are always jumps; check in after you leave the game.

## Demo (10 s)

A shortened run for showing the project: a 10-second countdown, with the water reminder at 6 seconds.

> **Known quirk:** after a demo, the water reminder stays on a 6-second cycle until you start the
> Focus Timer, which sets it back to 30 minutes. Until then, the LED keeps coming back, and short
> presses on other screens are used up as check-ins.

## Dino Dash

| Start screen | Running | Game over |
|---|---|---|
| <img src="images/screens/dino-ready.svg" width="250" alt="Dino Dash start screen"> | <img src="images/screens/dino-running.svg" width="250" alt="Dino jumping over rocks, score 176"> | <img src="images/screens/dino-over.svg" width="250" alt="GAME OVER, high score 197"> |
| Short press starts. Long press goes back. | Press to jump over the rocks. | Short press retries. Long press goes back. |

- **Jumping:** the dino jumps the moment the button goes down. A press up to 0.15 s before landing
  still counts, so quick repeat jumps feel reliable.
- **Speed:** the game starts at 3.5 pixels per frame and speeds up as your score grows, up to 6.
- **Score:** shown top right, with the high score top left. The high score is kept until the board is
  switched off. The buzzer beeps every 100 points.
- **Sound:** an original battle theme loops while you run. When you crash, it stops and a falling
  "you lost" sound plays.
- **After a crash:** the button is ignored for half a second. You also have to press again after
  the crash, so a jump you were still holding doesn't restart the game straight away.

## Sensor Monitor

Live readings from the sensors on the kit. A **short press** moves to the next page, and the last page
wraps around to the first. A **long press** goes back to the menu. Only the sensor on screen is read.

| Temperature & humidity | Air pressure | Acceleration |
|---|---|---|
| <img src="images/screens/sensors-temp-humidity.svg" width="250" alt="22.5 C, 38.0 %"> | <img src="images/screens/sensors-pressure.svg" width="250" alt="1008.5 hPa, change -0.12 hPa"> | <img src="images/screens/sensors-accel.svg" width="250" alt="X +0.71 g, Y -0.12 g, Z +0.69 g"> |
| Updates once a second. | Updates 4 times a second. | Updates 10 times a second. |

**Temperature & humidity** (DHT20) shows the room temperature in °C and the relative humidity in %.

**Air pressure** (BMP280) shows the pressure in hPa (hectopascals, the same as millibars). Normal
air pressure is around 1013 hPa at sea level.
- **Chip temp** is the pressure sensor's own temperature. It usually reads a couple of degrees above
  the room because the board warms it.
- **Change** counts from when you opened the page. Try lifting the board: air pressure falls by
  about 0.12 hPa per metre of height.

**Acceleration** (LIS3DHTR) shows the force on each axis in g, where 1 g is gravity.
- **Bars:** each axis has a bar from −2 g to +2 g. The centre line is 0 and the side dots mark ±1 g.
- **Total:** the combined force on all three axes. It stays near **1.00 g** when the board is still,
  whichever way it is tilted. Shake the board to see it jump.
- **Example:** lying flat, Z reads about +1 g. Tilted 45°, gravity is shared between two axes, as in
  the picture above.

If a sensor doesn't answer at startup, its page shows **Sensor missing** instead of numbers. See
[Hardware](hardware.md#troubleshooting).
