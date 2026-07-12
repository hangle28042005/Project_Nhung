# TetrisGame

Project rieng cho game Tetris tren STM32F429I-DISCO + TouchGFX, tach tu project mau de giu nguyen cau hinh LCD, FreeRTOS, HAL va linker.

## Yeu cau da thuc hien

- Du 7 tetromino: I, O, T, S, Z, J, L.
- Dieu khien trai, phai, xoay, roi nhanh, hard drop, hold va pause bang touch.
- Nut `USER_BUTTON` PA0: Pause/Resume khi dang choi.
- Phat hien va cham bien, day board va khoi da co dinh.
- Xoa hang day, animation nhap nhay hang, cap nhat score.
- Toc do roi tang theo level, moi 10 hang tang 1 level.
- Hien thi next piece, hold piece va ghost piece.
- Co Main Menu, High Score, How to Play, Pause popup, Game Over va choi lai.
- Co hieu ung chuyen man wipe/fade khi vao game, pause/resume, game over va luc hien menu ban dau.
- Passive buzzer dung `PD12` (`TETRIS_BUZZER_Pin`) bang PWM TIM4, duty 50%, chan PD12 `GPIO_SPEED_FREQ_VERY_HIGH`. Neu can am to ro hon thi dau qua transistor va cap buzzer 5V.
- LED xanh dung `PG13`, LED vang dung `PB7`, LED do dung `PG14`; co the doi lai 3 define trong `Core/Inc/main.h` neu dau LED ngoai sang chan khac.
- High score duoc luu o flash sector 23, dia chi `0x081E0000`.
- Sinh khoi bang co che 7-bag, han che lap khoi lien tiep bat hop ly.

## Dieu khien tren man hinh

- `L`: sang trai.
- `ROT`: xoay.
- `R`: sang phai.
- `D`: roi nhanh tung o.
- `DROP`: tha ngay xuong day.
- `HOLD`: giu/doi khoi.
- `P`: pause/resume.
- Joystick: trai/phai di chuyen hoac chon man, len xoay/doi lua chon, xuong roi nhanh/chon,
  nhan can de HOLD/xac nhan menu. Nut `USER_BUTTON` PA0 pause/resume hoac xac nhan tuy man.
- Ket noi joystick analog: `VRX` vao `PC5`, `VRY` vao `PC4`, `SW` vao `PB2`, `VCC` dung `3V3`.

## Muc do

- `DE`: bat dau level 1, toc do roi ban dau 1500 ms/o, moi level nhanh them 55 ms, toi da 520 ms/o. Moi 12 dong tang 1 level. Cac level dau uu tien khoi de choi I/O/T va giam S/Z.
- `THUONG`: bat dau level 5, toc do roi ban dau 900 ms/o, moi level nhanh them 75 ms, toi da 260 ms/o. Moi 8 dong tang 1 level. Sinh khoi theo 7-bag can bang.
- `KHO`: bat dau level 9, toc do roi ban dau 520 ms/o, moi level nhanh them 85 ms, toi da 140 ms/o. Moi 5 dong tang 1 level. Sinh khoi uu tien S/Z/J/L va thay bot I/O/T khi level cao.
- Level hien thi toi da 99 de khop HUD 2 chu so va tranh tran gia tri.

## File quan trong

- `TouchGFX/gui/src/screen1_screen/Screen1View.cpp`: toan bo game loop, render, input, score, level, hold, ghost, high score, buzzer va LED hieu ung.
- `TouchGFX/gui/include/gui/screen1_screen/Screen1View.hpp`: trang thai game va widget TouchGFX.
- `Core/Inc/main.h`: khai bao `TETRIS_BUZZER_Pin`, LED xanh `PG13`, LED vang `PB7` va LED do `PG14`.
- `Core/Src/main.c`: cau hinh PA0, PD12 output, PG13/PB7/PG14 output, task gui su kien nut vao `Queue1Handle`.
- `gcc/STM32F429ZITX_FLASH.ld` va `STM32CubeIDE/STM32F429ZITX_FLASH.ld`: chua lai 128K flash cuoi cho high score.
- `TouchGFX/TetrisGame.touchgfx`: file mo bang TouchGFX Designer.

## Build

Trong TouchGFX Designer co the mo `TouchGFX/TetrisGame.touchgfx`. De build target bang GCC:

```sh
make -f gcc/Makefile -j8
```

Neu build tu STM32CubeIDE, import thu muc `TetrisGame/STM32CubeIDE` va chay launch `TetrisGame.launch`.
