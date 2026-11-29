# therappeye

Eye, vision and coordination exercises.

(documentation is a work in progress)

## Latest Update

the original idea was to get the environment to run a Presentation -> Scenes -> Slides scheme.

Looking into the video-series (see "source playlist") we realized there was an opportunity for a new slide sligthly
based on the series-proposed game.

In a future version, tracking users eyes with CV, be it up close from a wereable glass or VR device would be great. First release will base on a mouse click, discrete or element-over.

> source playlist by Suraj Sharma (https://www.youtube.com/@SurajSharmaFourKnob) available at https://www.youtube.com/playlist?list=PL6xSOsbVA1eb_QqMTTcql_3PdOiE928up

We're ditching the `presentation->scene->slide` infrastructure in favor of integrating an `slide` slice, basing the main loop on what's proposed in the series.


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

## Prerequisites

* A C++17 compiler.
* CMake 3.16 or newer.
* SFML 2.5 or 2.6. The code uses the SFML 2 API, so SFML 3 is not supported and CMake will refuse it.

Ubuntu, Debian:

* `sudo apt-get install cmake libsfml-dev`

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

> In VS Code, the default build task and the `Run therappeye` launch configuration do the same.

> For CUDA-LAB: `nvcc src/main.cu -o cuda-therappeye  -lsfml-graphics -lsfml-window -lsfml-system`. Then `./cuda-therappeye`

## Tests

The slides are tested without opening a window, so no display is needed:

* `cd build && ctest --output-on-failure`

The same build and tests run on every pull request (see `.github/workflows/build.yml`).

## Contributing

You're free to contribute to this project by submitting a pull request.
