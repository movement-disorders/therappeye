# therappeye

Eye, vision and coordination exercises.

(documentation is a work in progress)

## Latest Update

The slides were reworked. The engine now owns the window, keeps the time and passes the input on to the slide being shown, and every slide starts over each time you reach it. Each one shows its name, what to do and its keys on screen.

The tile game, slightly based on the one proposed in the video-series (see "source playlist"), is finished: green tiles are picked with a mouse click or by moving the pointer over them, magenta ones are left alone, and the pace follows the player. Two exercises are new: pursuit paths and paced jumps. See [Slides](#slides).

The project now builds with CMake, which replaces the Makefiles, and the slides have tests that run on every pull request. See [Building](#building) and [Tests](#tests).

In a future version, tracking users eyes with CV, be it up close from a wearable glass or VR device would be great.

> source playlist by Suraj Sharma (https://www.youtube.com/@SurajSharmaFourKnob) available at https://www.youtube.com/playlist?list=PL6xSOsbVA1eb_QqMTTcql_3PdOiE928up

Before that, the original `presentation->scene->slide` infrastructure was dropped in favor of a single `slide` slice, basing the main loop on what's proposed in the series.


## The Story

Certain exercises and strategies that can help maintain and improve visual function and potentially mitigate the impact of vision problems.

> It's important to note that the effectiveness of these exercises may vary depending on the individual and the progression of the disease. As always, this is not a space to seek medical answers.

Here are some general exercises that we may cover:

* Eye tracking exercises: These exercises involve following a moving object, such as a finger or a pen, with the eyes, and can help improve eye coordination and tracking abilities.
* Gaze stabilization exercises: These exercises aim to improve visual stability and reduce nystagmus. One example is to focus on an object while the head is moving slowly from side to side or up and down.
* Visual scanning exercises: These exercises involve looking systematically around the environment to improve visual attention and awareness of the surroundings.
* Saccade exercises: Saccades are rapid, voluntary eye movements that shift the gaze from one point to another. Practicing saccades can improve eye movement control.
* Visual acuity exercises: These exercises focus on improving the ability to see fine details. Reading, puzzles, or visual matching games can be helpful.
* Contrast sensitivity exercises: Working with different levels of contrast (e.g., using low-contrast charts) can improve the ability to distinguish objects in various lighting conditions.
* Photophobia management: For individuals with photophobia, using tinted lenses or wearing a hat or visor outdoors can help reduce light sensitivity.
* Adaptive strategies: Learning to adapt to visual changes by using lighting cues, contrasting colors, or modifying the environment can improve functional vision.

## Usage

Build the project (see below) and run `./build/therappeye`. It opens full screen.

> Once running, press the 'N' key to cycle through the slides, or the 'Q' to quit the app.

Each slide shows its name, what to do and the keys it reacts to in small grey text. No font is bundled: the first one found among the usual system locations (DejaVu Sans or Liberation Sans on Linux, Arial or Helvetica on macOS) is used. If none is found the exercises still run, without text. To pick a font yourself, set `THERAPPEYE_FONT` to the path of a `.ttf` file, e.g. `THERAPPEYE_FONT=/path/to/font.ttf ./build/therappeye`.

## Slides

| # | Slide | What to do | Keys |
|---|-------|------------|------|
| 1 | Random spot | Look at the dot each time it jumps, once a second. | |
| 2 | Side to side | Follow the dot as it sweeps left and right. | |
| 3 | Random spot with line | Same as the first one, while a vertical line sweeps across the screen. | |
| 4 | Tiles | Pick the green tiles before they reach the bottom and leave the magenta ones alone. | `H` switches between picking with a click and picking by moving the pointer over a tile. |
| 5 | Pursuit paths | Follow the dot up and down, along a diagonal, around a circle or around a figure of eight. On the two straight paths it slows down at each end instead of bouncing. | `Space` changes the path. `Up` and `Down` make it faster or slower (one lap every 4 to 16 seconds). |
| 6 | Paced jumps | Two fixed dots take turns being filled. Look at the filled one. The time between jumps varies, so the next jump cannot be anticipated. | `R` switches between random and steady timing. `Space` switches between side by side and one above the other. `Up` and `Down` change the tempo (20 to 120 jumps per minute, which is the average when the timing is random). |

The tiles slide keeps count of hits, missed green tiles and wrong (magenta) picks, and adjusts to the player: three hits in a row raise the level, which makes tiles fall faster and appear more often, and a missed green tile or a wrong pick lowers it.

Every slide starts over, with its options back to the defaults, each time you reach it. The slide being shown also starts over if the window changes size. GNOME with fractional scaling does that once, with a flicker, a few seconds after the app opens, when it switches the screen to its own resolution.

## Prerequisites

* A C++17 compiler.
* CMake 3.16 or newer.
* SFML 2.5 or 2.6. The code uses the SFML 2 API, so SFML 3 is not supported and CMake will refuse it.

Ubuntu, Debian:

* `sudo apt-get install build-essential cmake libsfml-dev`

macOS with Homebrew (the `sfml` formula is SFML 3, so the versioned one is needed):

* `brew install cmake sfml@2`

> **Devcontainer:** the development container image takes care of `libsfml-dev` library installation. If you choose such dev scenario, the prereq will be satisfied already.

## Building

The commands are the same on Linux (including `Windows Subsystem for Linux (WSL)`) and macOS. Only Linux is built automatically on pull requests, so the macOS steps are less exercised:

* open a terminal.
* `cd` into `therappeye` folder.
* run command `cmake -S . -B build` to configure. On macOS with Homebrew, add `-DSFML_DIR="$(brew --prefix sfml@2)/lib/cmake/SFML"` so CMake finds SFML 2.
* run command `cmake --build build` to compile.
* run command `./build/therappeye` to start program.

Everything generated lives in the `build` folder. To clean, remove it with `rm -rf build`.

> In VS Code, the `build therappeye` task and the `Run therappeye` launch configuration do the same. `Run Build Task` asks which task to run, because the CUDA-LAB one is also marked as a default build task.

> For CUDA-LAB: `nvcc src/main.cu -o cuda-therappeye  -lsfml-graphics -lsfml-window -lsfml-system`. Then `./cuda-therappeye`

## Tests

The slides are tested without opening a window, so no display is needed:

* `cd build && ctest --output-on-failure`

The same build and tests run on every pull request (see `.github/workflows/build.yml`).

## Contributing

You're free to contribute to this project by submitting a pull request.
