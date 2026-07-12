# TetrisGame for STM32F429I-DISCO

Project Tetris chay tren board `STM32F429I-DISCO`, giao dien 240x320 bang TouchGFX, co menu, chon muc do, score, level, hold, next piece, ghost piece, high score, buzzer va LED hieu ung.

## 1. Thong tin project

- Board: `STM32F429I-DISCO`.
- MCU: `STM32F429ZITx`.
- Display: LCD 240x320.
- Graphics framework: TouchGFX.
- RTOS: FreeRTOS.
- Toolchain: STM32CubeIDE / GNU Arm Embedded.
- File cau hinh chinh: `TetrisGame.ioc`.
- File TouchGFX: `TouchGFX/TetrisGame.touchgfx`.

## 2. Version tool da dung

| Tool / package | Version |
| --- | --- |
| TouchGFX Designer | `4.25.0` |
| X-CUBE-TOUCHGFX | `4.25.0` |
| STM32CubeIDE | `1.19.0` |
| STM32CubeMX metadata | `6.14.0` |
| STM32Cube FW_F4 | `V1.28.1` |
| GNU Arm toolchain trong project | `7-2018-q2-update` |
| Python dung cho script asset | `3.13.13` |
| Pillow dung cho script asset | `12.2.0` |

## 3. Cau truc thu muc quan trong

```text
TetrisGame/
  Core/                         Ma nguon HAL, FreeRTOS task, GPIO, queue
  Drivers/                      CMSIS, BSP, HAL driver
  Middlewares/                  FreeRTOS va thu vien lien quan
  TouchGFX/                     Project giao dien TouchGFX
    gui/include/                Header man hinh
    gui/src/screen1_screen/     Logic game va cac file tach nho
    generated/                  Code sinh tu TouchGFX
    simulator/                  Entry cho simulator
  STM32CubeIDE/                 Project import vao STM32CubeIDE
  gcc/                          Makefile build bang GCC
  tools/                        Script sinh asset tham chieu
  TetrisGame.ioc                Cau hinh CubeMX
  TETRIS_GAME_NOTES.md          Ghi chu chi tiet ve game, dieu khien, flash
```

## 4. Cai dat moi truong

1. Cai `STM32CubeIDE 1.19.0`.
2. Cai `TouchGFX Designer 4.25.0`.
3. Cai Python 3, khuyen nghi dung version da test: `Python 3.13.13`.
4. Cai Pillow neu can chay script sinh asset:

```sh
python -m pip install Pillow==12.2.0
```

Neu dung build ngoai terminal bang `gcc/Makefile`, can dam bao `make` va `arm-none-eabi-gcc` co trong `PATH`. Neu build bang STM32CubeIDE thi IDE se dung toolchain tich hop.

## 5. Mo project bang TouchGFX Designer

Chay file:

```bat
Open_TouchGFX_Designer.bat
```

File nay mo truc tiep:

```text
TouchGFX/TetrisGame.touchgfx
```

Trong TouchGFX Designer co the generate code, build simulator va chay simulator.

## 6. Mo va build bang STM32CubeIDE

Chay file:

```bat
Open_STM32CubeIDE.bat
```

Sau khi IDE mo len:

1. Import/open project trong thu muc `STM32CubeIDE`.
2. Chon configuration `Debug` hoac `Release`.
3. Chay `Build Project`.
4. De nap vao board, ket noi STM32F429I-DISCO va chay launch/debug configuration cua project.

Neu Clean-only build bao loi `No rule to make target 'clean'`, hay build lai project mot lan trong STM32CubeIDE de IDE sinh lai thu muc Debug day du.

## 7. Build bang Makefile GCC

Tu thu muc `TetrisGame`, co the build target bang lenh:

```sh
make -f gcc/Makefile -j8
```

Lenh nay yeu cau terminal da nhan `make` va GNU Arm toolchain.

## 8. Sinh lai asset UI tham chieu

Script asset nam tai:

```text
tools/generate_reference_ui_assets.py
```

Chay:

```sh
python tools/generate_reference_ui_assets.py
```

Script nay dung Pillow de sinh bitmap RGB565 cho TouchGFX va phu thuoc font Windows trong `C:/Windows/Fonts`.

## 9. Ghi chu game

Thong tin chi tiet ve yeu cau da lam, dieu khien, muc do, buzzer, LED va dia chi luu high score nam trong:

```text
TETRIS_GAME_NOTES.md
```

High score duoc luu o flash sector 23, dia chi `0x081E0000`.
