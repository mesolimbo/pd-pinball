# PD Pinball

A Playdate pinball game in C. The table is 720 pixels tall, three times the screen height, and the view follows the ball.

<img src="docs/table.png" width="320" alt="The full pinball table, from the top lanes down to the flippers">

| Control | Action |
| --- | --- |
| Left arrow | Left flipper |
| A | Right flipper, start game |
| Down or B | Hold to pull the plunger, release to launch |

## Scoring

- Light all three top lanes to raise the multiplier, up to 5x.
- Knock down both target banks to light the jackpot, then land in the center saucer.
- A ball lost within 10 seconds of launch comes back, once per ball.

## Build

Run `./build.sh` in Git Bash. It needs the Playdate SDK (`PLAYDATE_SDK_PATH`), CMake, make, Visual Studio Build Tools, and the Arm GNU Toolchain. It builds `pinball.pdx` for the device and simulator, and runs the table test.

## Code

- `src/table.c`: layout, rules, and scoring. Edit this to change the table.
- `src/physics.c`: ball and flipper collisions.
- `src/render.c`, `src/sound.c`, `src/main.c`: drawing, sound, and game flow.
- `tests/table_test.c`: plays automated games and fails if a ball escapes or sticks.

## License

Copyright 2026 tinymicrobe. Licensed under the [Apache License 2.0](LICENSE).
