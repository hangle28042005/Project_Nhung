# TetrisGame for STM32F429I-DISCO

Embedded Tetris game for the `STM32F429I-DISCO` development board, built with STM32CubeIDE, FreeRTOS, and TouchGFX on a 240x320 LCD interface.

## Demo

[Watch the demo video on Google Drive](https://drive.google.com/file/d/1FE9k7Qq8fG08riLiCU2ZL3yOXSH-hZV0/view)

The demo video is hosted externally to keep the repository lightweight.

## Overview

This project implements a complete Tetris game on an STM32F429 microcontroller board. It includes gameplay logic, touch input, joystick input, score tracking, level progression, high score persistence, buzzer feedback, LED effects, and multiple UI screens designed in TouchGFX.

## Features

- Full Tetris gameplay with all 7 tetrominoes: I, O, T, S, Z, J, and L.
- 10x20 board with collision detection, line clearing, scoring, level progression, and game over handling.
- Next piece preview, hold piece, ghost piece, and 7-bag randomizer.
- Touch controls for movement, rotation, soft drop, hard drop, hold, and pause.
- Joystick controls for gameplay and menu navigation.
- `USER_BUTTON` support on `PA0` for pause/resume or menu confirmation.
- Main Menu, Difficulty Select, High Score, How to Play, Pause, and Game Over screens.
- Three difficulty modes with different speed curves and piece generation behavior.
- High score storage in internal flash memory.
- Passive buzzer feedback on `PD12`.
- LED effects using `PG13`, `PB7`, and `PG14`.

## Hardware

| Item | Description |
| --- | --- |
| Board | `STM32F429I-DISCO` |
| MCU | `STM32F429ZITx` |
| Display | 240x320 LCD |
| UI framework | TouchGFX |
| User button | `PA0` |
| Passive buzzer | `PD12` |
| LEDs | `PG13`, `PB7`, `PG14` |
| Joystick X axis | `PC5` |
| Joystick Y axis | `PC4` |
| Joystick switch | `PB2` |
| Joystick power | `3V3` |

## Software Requirements

| Tool / Package | Version |
| --- | --- |
| STM32CubeIDE | `1.19.0` |
| TouchGFX Designer | `4.25.0` |
| X-CUBE-TOUCHGFX | `4.25.0` |
| STM32CubeMX metadata | `6.14.0` |
| STM32Cube FW_F4 | `V1.28.1` |
| GNU Arm toolchain | `7-2018-q2-update` |
| Python | `3.13.13` |
| Pillow | `12.2.0` |

## Getting Started

Clone the repository and open the project root:

```sh
git clone https://github.com/hangle28042005/Project_Nhung.git
cd Project_Nhung
```

The repository root contains the STM32 and TouchGFX project files directly.

## Open with TouchGFX Designer

Run:

```bat
Open_TouchGFX_Designer.bat
```

This opens:

```text
TouchGFX/TetrisGame.touchgfx
```

Use TouchGFX Designer to generate UI code, build the simulator, and run the simulator.

## Build with STM32CubeIDE

Run:

```bat
Open_STM32CubeIDE.bat
```

Then:

1. Import or open the project from `STM32CubeIDE`.
2. Select the `Debug` configuration.
3. Run `Build Project`.
4. Connect the `STM32F429I-DISCO` board.
5. Flash the board with the project launch/debug configuration.

If the build fails after moving the project folder, clean the project first:

```text
Project > Clean...
```

Then build again so STM32CubeIDE regenerates the `Debug` output files with the correct local paths.

## Build with GCC Makefile

From the project root:

```sh
make -f gcc/Makefile -j8
```

This requires `make` and `arm-none-eabi-gcc` to be available in `PATH`.

## Controls

| Control | Action |
| --- | --- |
| `L` | Move left |
| `R` | Move right |
| `ROT` | Rotate |
| `D` | Soft drop |
| `DROP` | Hard drop |
| `HOLD` | Hold or swap piece |
| `P` | Pause or resume |
| `USER_BUTTON` | Pause/resume or confirm menu action |
| Joystick left/right | Move piece or navigate menu |
| Joystick up | Rotate or change menu selection |
| Joystick down | Soft drop or change menu selection |
| Joystick press | Hold piece or confirm menu action |

## Project Structure

```text
Project_Nhung/
  Core/                         HAL, FreeRTOS tasks, GPIO, queues
  Drivers/                      CMSIS, BSP, and STM32 HAL drivers
  Middlewares/                  FreeRTOS and TouchGFX middleware
  STM32CubeIDE/                 STM32CubeIDE project files
  TouchGFX/                     TouchGFX UI project and generated code
    gui/include/                Screen and presenter headers
    gui/src/screen1_screen/     Game logic and UI implementation
    generated/                  TouchGFX generated sources
    simulator/                  TouchGFX simulator entry point
  gcc/                          GCC linker scripts and Makefile
  tools/                        UI asset generation script
  TetrisGame.ioc                STM32CubeMX configuration
  TETRIS_GAME_NOTES.md          Detailed implementation notes
```

## High Score Storage

The high score is stored in internal flash sector 23:

```text
0x081E0000
```

The linker scripts reserve the final 128 KB of flash for this data:

```text
gcc/STM32F429ZITX_FLASH.ld
STM32CubeIDE/STM32F429ZITX_FLASH.ld
```

## Asset Generation

The reference UI assets can be regenerated with:

```sh
python tools/generate_reference_ui_assets.py
```

Install Pillow if needed:

```sh
python -m pip install Pillow==12.2.0
```

The script depends on Windows fonts from `C:/Windows/Fonts`.

## Notes

Additional implementation details are documented in:

```text
TETRIS_GAME_NOTES.md
```
