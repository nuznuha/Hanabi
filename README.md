# HANABI – Japanese Summer Festival (花火大会)

A 2D animated and interactive Japanese Summer Festival developed using **C++, OpenGL, and FreeGLUT**.

HANABI recreates the atmosphere of a Japanese summer festival through animated environments, traditional decorations, festival activities, and a fireworks celebration.

## Project Overview

HANABI is a Computer Graphics Lab project that demonstrates the use of 2D computer graphics, geometric primitives, transformations, animation, particle systems, transparency, and event handling.

The application automatically progresses through multiple festival scenes, creating a continuous visual experience from the opening title to the grand finale.

## Features

- Animated opening title screen.
- Japanese summer festival street environment.
- Daytime and nighttime scenes.
- Day-to-night transition.
- Four Japanese food stalls.
- Traditional lanterns, banners, and decorations.
- Animated festival visitors.
- Animated smoke effects.
- Kids' Play Zone with interactive activities.
- Bon Odori festival scene.
- Taiko drum scene.
- Waiting-for-fireworks scene.
- Fireworks particle system with multiple explosion patterns.
- River reflections and ripple effects.
- Background music and sound effects.
- Automatic scene transitions.
- Keyboard and mouse interactions.

## Scene Sequence

1. Opening Title
2. Festival Day
3. Day-to-Night Transition
4. Festival Night
5. Bon Odori
6. Kids' Play Zone
7. Taiko
8. Waiting for Fireworks
9. Fireworks Celebration
10. Grand Finale

## Technologies Used

| Technology | Purpose |
|---|---|
| C++ | Main programming language |
| OpenGL | 2D graphics rendering |
| FreeGLUT | Window management and input handling |
| GCC (MinGW-w64) | C++ compilation |
| Windows Multimedia API | Audio playback |
| Git and GitHub | Version control and collaboration |
| Visual Studio Code | Development environment |

## Keyboard Controls

| Key | Function |
|---|---|
| Space | Pause or resume animation |
| R | Restart the scene sequence |
| N | Move to the next scene |
| M | Toggle sound |
| ESC | Exit the application |
| Mouse Click | Interact with supported activities and objects |

## Project Structure

```text
Hanabi/
│
├── main.cpp
├── scene_manager.cpp
├── scene_manager.h
│
├── festival.cpp
├── festival.h
│
├── opening_title.cpp
├── opening_title.h
│
├── bon_odori.cpp
├── bon_odori.h
│
├── kids_playzone.cpp
├── kids_playzone.h
│
├── taiko.cpp
├── taiko.h
│
├── waiting_fireworks.cpp
├── waiting_fireworks.h
│
├── fireworks.cpp
├── fireworks.h
│
├── audio.cpp
├── audio.h
│
├── scene_kit.h
└── run.sh
```

## Installation Requirements

To build and run HANABI on Windows, install:

- [MSYS2](https://www.msys2.org/)
- [Visual Studio Code](https://code.visualstudio.com/) (recommended)
- GCC compiler for the MSYS2 UCRT64 environment
- FreeGLUT development libraries
- OpenGL and GLU libraries

Make sure the required compiler and libraries are available in the MSYS2 UCRT64 environment.

## How to Download the Project

1. Open this GitHub repository.
2. Select the `main` branch.
3. Click the green **Code** button.
4. Select **Download ZIP**.
5. Extract the downloaded ZIP file.

## How to Compile and Run

Open the extracted project folder in VS Code.

Open an **MSYS2 UCRT64 terminal** and navigate to the project directory.

### Compile

Run:

```bash
g++ *.cpp -o HANABI.exe -lfreeglut -lopengl32 -lglu32 -lwinmm
```

### Run

After successful compilation, execute:

```bash
./HANABI.exe
```

The HANABI application should launch in a separate window.

## Team Members

- **Nuzhat Tasnim Chowdhury**
- **Tasnia Ayman Nuha**

## Course Information

- **Course:** CSE-4742 – Computer Graphics Lab
- **Section:** 7BF
- **Semester:** Autumn 2026
- **Institution:** International Islamic University Chittagong (IIUC)

## Repository

[HANABI – GitHub Repository](https://github.com/nuznuha/Hanabi)

---

*HANABI – Experience the beauty, lights, and excitement of a Japanese Summer Festival!* 🎆
