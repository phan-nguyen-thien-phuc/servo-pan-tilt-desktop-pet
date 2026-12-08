# Servo Pan-Tilt Desktop Pet

Demo video: https://youtube.com/shorts/5ixtX7AoEiI

This is a mini Desktop companion project that I prototyped using cardboard and hot glue and electronic components.

I hold this little bad boy really dearly because I am really interested in cobots and robot arms and have been wanting to make something similar but on a very tight budget.

For this little companion I only used cardboard and hot glue for the external body to compensate the unavailability of a 3D printer and filaments :) Also, it inherits the pan-tilt head turns heavily inspired by the longitudes (aka pan, horizontal rotation) and latitudes (aka tilt, vertical rotation) coordinates of the earth.

Why did this desktop pet even come to life? It was mainly for me to try to expand out to really build stuff and not just plugging components on the breadboard and also to try out the functionality of 90 degree servos. And of course, who wouldn't love a little companion that just stays there beside their laptop and notebook and just be amazed by the world and occasionally sleepy? :)

Will I have this pet accompany me all time? I would love a desktop companion, but if we are talking about this exact project, I would say no, since this is just a bare prototype and I had to use my hand to hold its base down so it does not pull the base with its panning. And more functionalities, the ones that would really help during work or studies, are still missing, so it would be quite a long way till we reach the "benchmark" of an "average desktop companion". But hey, glueing the base on to the table would work, though I wouldn't advise it haha.

## Features
- **Pan & Tilt Motion (`ESP32Servo`):** Smooth sinusoidal easing (`easeInOutSine`) for slow, non-jerky movements without abrupt `servo.write()` jumps at startup.
- **Mood System:** Random transitions between `SLEEP` (nodding down with a tiny drool animation), `NEUTRAL` (still and calm), `HAPPY`, and `CURIOUS`.
- **Animated `0.96"` OLED Face:** Gaze direction follows pan and tilt angles, with periodic blinking.

## Hardware & Wiring
See [`docs/wiring.md`](docs/wiring.md) for the pinout and power setup (`ESP-32D` / `HW-394`, `0.96"` I2C OLED, two `MS18` servos, standalone power supply).

---
For more inquiries, please contact me via LinkedIn: https://www.linkedin.com/in/phuc-phan-473995388/ or via Email: thienphuc.phan@outlook.com
