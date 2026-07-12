// This file is included by Screen1View.cpp to keep the TouchGFX view implementation readable.
// Keep these definitions in the Screen1View.cpp translation unit so file-local helpers remain available.

touchgfx::colortype Screen1View::pieceColor(uint8_t type) const
{
    switch (type)
    {
    case 0: return touchgfx::Color::getColorFromRGB(61, 211, 255);
    case 1: return touchgfx::Color::getColorFromRGB(255, 214, 58);
    case 2: return touchgfx::Color::getColorFromRGB(179, 101, 255);
    case 3: return touchgfx::Color::getColorFromRGB(84, 225, 118);
    case 4: return touchgfx::Color::getColorFromRGB(248, 77, 87);
    case 5: return touchgfx::Color::getColorFromRGB(84, 132, 255);
    case 6: return touchgfx::Color::getColorFromRGB(255, 154, 61);
    default: return touchgfx::Color::getColorFromRGB(52, 65, 80);
    }
}

touchgfx::colortype Screen1View::dimPieceColor(uint8_t type) const
{
    switch (type)
    {
    case 0: return touchgfx::Color::getColorFromRGB(35, 88, 104);
    case 1: return touchgfx::Color::getColorFromRGB(97, 84, 31);
    case 2: return touchgfx::Color::getColorFromRGB(74, 51, 104);
    case 3: return touchgfx::Color::getColorFromRGB(34, 88, 51);
    case 4: return touchgfx::Color::getColorFromRGB(96, 36, 43);
    case 5: return touchgfx::Color::getColorFromRGB(38, 57, 105);
    case 6: return touchgfx::Color::getColorFromRGB(104, 66, 31);
    default: return touchgfx::Color::getColorFromRGB(38, 46, 55);
    }
}

void Screen1View::refreshScreen()
{
    const uint32_t now = osKernelGetTickCount();
    const bool showPlayingBoard = (state == STATE_PLAYING || state == STATE_LINE_CLEAR);

    uint16_t backgroundId = BITMAP_UI_MENU_REF_ID;
    if (state == STATE_DIFFICULTY)
    {
        backgroundId = BITMAP_UI_DIFFICULTY_REF_ID;
    }
    else if (state == STATE_HIGH_SCORE)
    {
        backgroundId = BITMAP_UI_HIGHSCORE_REF_ID;
    }
    else if (state == STATE_PAUSED)
    {
        backgroundId = BITMAP_UI_PAUSE_REF_ID;
    }
    else if (state == STATE_GAME_OVER)
    {
        backgroundId = BITMAP_UI_GAMEOVER_REF_ID;
    }
    else if (state == STATE_PLAYING || state == STATE_LINE_CLEAR || state == STATE_PAUSED)
    {
        backgroundId = BITMAP_UI_PLAY_REF_ID;
    }

    backgroundImage.setBitmap(touchgfx::Bitmap(backgroundId));
    backgroundImage.invalidate();

    if (showPlayingBoard)
    {
        drawBoard(now);
        drawFallingPiece();
        drawLineClearEffects(now);
        drawPreview(0, nextType);
        drawPreview(1, holdType);
    }
    else
    {
        hideGameArea();
    }

    drawControls();
    drawOverlay();
    drawDynamicStats();
    drawScreenTransition(now);
}

void Screen1View::hideGameArea()
{
    for (uint8_t row = 0; row < BoardHeight; row++)
    {
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            boardCells[row][col].setVisible(false);
            boardCells[row][col].invalidate();
        }
    }

    for (uint8_t i = 0; i < 4; i++)
    {
        activeCells[i].setVisible(false);
        activeCells[i].invalidate();
        ghostCells[i].setVisible(false);
        ghostCells[i].invalidate();
    }

    clearFlashBox.setVisible(false);
    clearFlashBox.invalidate();
    for (uint8_t i = 0; i < ClearSparkCount; i++)
    {
        clearSparkBoxes[i].setVisible(false);
        clearSparkBoxes[i].invalidate();
    }

    for (uint8_t slot = 0; slot < 2; slot++)
    {
        for (uint8_t i = 0; i < PreviewCells; i++)
        {
            previewCellBoxes[slot][i].setVisible(false);
            previewCellBoxes[slot][i].invalidate();
        }
    }
}

void Screen1View::addHudDigits()
{
    for (uint8_t i = 0; i < HudBackCount; i++)
    {
        hudBackBoxes[i].setPosition(0, 0, 1, 1);
        hudBackBoxes[i].setColor(touchgfx::Color::getColorFromRGB(8, 12, 42));
        hudBackBoxes[i].setAlpha(0);
        hudBackBoxes[i].setVisible(false);
        add(hudBackBoxes[i]);
    }

    addHudGroup(&scoreDigitSegments[0][0], ScoreDigitCount);
    addHudGroup(&highScoreDigitSegments[0][0], ScoreDigitCount);
    addHudGroup(&levelDigitSegments[0][0], LevelDigitCount);
    addHudGroup(&linesDigitSegments[0][0], LinesDigitCount);

    for (uint8_t i = 0; i < HighScoreSlots; i++)
    {
        addHudGroup(&rankDigitSegments[i][0][0], ScoreDigitCount);
    }
}

void Screen1View::addHudGroup(touchgfx::Box* digits, uint8_t digitCount)
{
    const uint8_t totalSegments = digitCount * SegmentCount;
    for (uint8_t i = 0; i < totalSegments; i++)
    {
        digits[i].setPosition(0, 0, 1, 1);
        digits[i].setColor(touchgfx::Color::getColorFromRGB(255, 255, 255));
        digits[i].setAlpha(255);
        digits[i].setVisible(false);
        add(digits[i]);
    }
}

void Screen1View::hideHudDigits()
{
    for (uint8_t i = 0; i < HudBackCount; i++)
    {
        if (hudBackBoxes[i].isVisible())
        {
            hudBackBoxes[i].invalidate();
            hudBackBoxes[i].setVisible(false);
            hudBackBoxes[i].invalidate();
        }
    }

    hideHudGroup(&scoreDigitSegments[0][0], ScoreDigitCount);
    hideHudGroup(&highScoreDigitSegments[0][0], ScoreDigitCount);
    hideHudGroup(&levelDigitSegments[0][0], LevelDigitCount);
    hideHudGroup(&linesDigitSegments[0][0], LinesDigitCount);

    for (uint8_t i = 0; i < HighScoreSlots; i++)
    {
        hideHudGroup(&rankDigitSegments[i][0][0], ScoreDigitCount);
    }
}

void Screen1View::hideHudGroup(touchgfx::Box* digits, uint8_t digitCount)
{
    const uint8_t totalSegments = digitCount * SegmentCount;
    for (uint8_t i = 0; i < totalSegments; i++)
    {
        if (digits[i].isVisible())
        {
            digits[i].invalidate();
            digits[i].setVisible(false);
            digits[i].invalidate();
        }
    }
}

void Screen1View::drawDynamicStats()
{
    hideHudDigits();

    const uint32_t now = osKernelGetTickCount();
    const bool levelUpActive = (levelUpTick != 0 && now - levelUpTick < 900u);
    const touchgfx::colortype darkPanel = touchgfx::Color::getColorFromRGB(11, 18, 64);
    const touchgfx::colortype rowPanel = touchgfx::Color::getColorFromRGB(28, 34, 118);
    const touchgfx::colortype white = touchgfx::Color::getColorFromRGB(245, 250, 255);
    const touchgfx::colortype yellow = touchgfx::Color::getColorFromRGB(255, 216, 56);
    const touchgfx::colortype cyan = touchgfx::Color::getColorFromRGB(113, 221, 255);

    if (state == STATE_PLAYING || state == STATE_LINE_CLEAR)
    {
        drawHudBack(0, 66, 25, 47, 15, darkPanel, 220);
        drawHudBack(1, 116, 25, 22, 15,
                    levelUpActive ? yellow : darkPanel,
                    levelUpActive ? (uint8_t)255 : (uint8_t)220);
        drawHudBack(2, 140, 25, 29, 15, darkPanel, 220);
        drawHudNumber(&scoreDigitSegments[0][0], ScoreDigitCount, score, 68, 28, 1, 1, white, false);
        drawHudNumber(&levelDigitSegments[0][0], LevelDigitCount, level, 123, 28, 1, 1,
                      levelUpActive ? touchgfx::Color::getColorFromRGB(10, 18, 58) : yellow,
                      false);
        drawHudNumber(&linesDigitSegments[0][0], LinesDigitCount, totalLines, 147, 28, 1, 1, cyan, false);
        return;
    }

    if (state == STATE_GAME_OVER)
    {
        drawHudBack(0, 42, 197, 38, 17, darkPanel, 235);
        drawHudBack(1, 84, 197, 38, 17, darkPanel, 235);
        drawHudBack(2, 126, 197, 38, 17, darkPanel, 235);
        drawHudBack(3, 168, 197, 38, 17, darkPanel, 235);
        drawHudNumber(&scoreDigitSegments[0][0], ScoreDigitCount, score, 43, 201, 1, 0, white, false);
        drawHudNumber(&highScoreDigitSegments[0][0], ScoreDigitCount, highScore, 85, 201, 1, 0, yellow, false);
        drawHudNumber(&linesDigitSegments[0][0], LinesDigitCount, totalLines, 135, 201, 1, 1, cyan, false);
        drawHudNumber(&levelDigitSegments[0][0], LevelDigitCount, level, 181, 201, 1, 1, yellow, false);
        if (!newRecord)
        {
            drawHudBack(4, 56, 215, 128, 14, darkPanel, 245);
        }
        return;
    }

    if (state == STATE_DIFFICULTY)
    {
        const int16_t selectedY = (int16_t)(73 + selectedDifficulty * 55);
        drawHudBack(0, 182, 126, 30, 30, touchgfx::Color::getColorFromRGB(22, 36, 128), 255);
        drawHudBack(1, 186, selectedY, 22, 22, yellow, 255);
        drawHudBack(2, 192, (int16_t)(selectedY + 6), 10, 10,
                    touchgfx::Color::getColorFromRGB(66, 190, 61), 255);
        return;
    }

    if (state == STATE_PAUSED)
    {
        const int16_t y = (int16_t)(104 + selectedPauseOption * 38);
        drawHudBack(0, 45, y, 7, 20, yellow, 255);
        drawHudBack(1, 188, y, 7, 20, yellow, 255);
        return;
    }

    if (state == STATE_HIGH_SCORE)
    {
        const uint32_t bestScore = (highScores[0] > highScore) ? highScores[0] : highScore;
        drawHudBack(0, 17, 72, 87, 28, darkPanel, 240);
        drawHudBack(1, 136, 72, 87, 28, darkPanel, 240);
        drawHudNumber(&scoreDigitSegments[0][0], ScoreDigitCount, score, 20, 79, 2, 2, white, false);
        drawHudNumber(&highScoreDigitSegments[0][0], ScoreDigitCount, bestScore, 139, 79, 2, 2, yellow, false);

        for (uint8_t i = 0; i < HighScoreSlots; i++)
        {
            const uint16_t y = 150 + i * 20;
            drawHudBack((uint8_t)(2 + i), 156, y + 1, 62, 15, rowPanel, 255);
            drawHudNumber(&rankDigitSegments[i][0][0], ScoreDigitCount, highScores[i],
                          173, y + 5, 1, 1, yellow, false);
        }
    }
}

void Screen1View::drawHudBack(uint8_t index, int16_t x, int16_t y, uint16_t w, uint16_t h,
                              touchgfx::colortype color, uint8_t alpha)
{
    if (index >= HudBackCount)
    {
        return;
    }

    hudBackBoxes[index].invalidate();
    hudBackBoxes[index].setPosition(x, y, w, h);
    hudBackBoxes[index].setColor(color);
    hudBackBoxes[index].setAlpha(alpha);
    hudBackBoxes[index].setVisible(alpha > 0);
    hudBackBoxes[index].invalidate();
}

void Screen1View::drawHudNumber(touchgfx::Box* digits, uint8_t digitCount, uint32_t value,
                                int16_t x, int16_t y, uint8_t scale, uint8_t spacing,
                                touchgfx::colortype color, bool leadingZeros)
{
    if (digitCount == 0)
    {
        return;
    }

    if (scale == 0)
    {
        scale = 1;
    }

    uint32_t divisor = 1;
    for (uint8_t i = 1; i < digitCount; i++)
    {
        divisor *= 10u;
    }

    bool started = false;
    const uint8_t step = (uint8_t)(scale * 6u + spacing);
    for (uint8_t i = 0; i < digitCount; i++)
    {
        const uint8_t digit = (uint8_t)((value / divisor) % 10u);
        const bool visible = leadingZeros || started || digit != 0 || i == digitCount - 1;
        if (digit != 0)
        {
            started = true;
        }

        drawHudDigit(&digits[i * SegmentCount], digit, x + i * step, y, scale, color, visible);
        if (divisor > 1)
        {
            divisor /= 10u;
        }
    }
}

void Screen1View::drawHudDigit(touchgfx::Box* digitSegments, uint8_t digit,
                               int16_t x, int16_t y, uint8_t scale,
                               touchgfx::colortype color, bool visible)
{
    static const uint8_t masks[10] = {
        0x3F, 0x06, 0x5B, 0x4F, 0x66,
        0x6D, 0x7D, 0x07, 0x7F, 0x6F
    };

    const uint8_t mask = (digit < 10) ? masks[digit] : 0;
    const uint8_t s = (scale == 0) ? 1 : scale;
    const uint16_t horizontal = (uint16_t)(4u * s);
    const uint16_t vertical = (uint16_t)(3u * s);

    struct SegmentRect
    {
        int16_t x;
        int16_t y;
        uint16_t w;
        uint16_t h;
    };

    const SegmentRect rects[SegmentCount] = {
        { (int16_t)(x + s),          y,                         horizontal, s },
        { (int16_t)(x + 5 * s),      (int16_t)(y + s),          s,          vertical },
        { (int16_t)(x + 5 * s),      (int16_t)(y + 5 * s),      s,          vertical },
        { (int16_t)(x + s),          (int16_t)(y + 8 * s),      horizontal, s },
        { x,                         (int16_t)(y + 5 * s),      s,          vertical },
        { x,                         (int16_t)(y + s),          s,          vertical },
        { (int16_t)(x + s),          (int16_t)(y + 4 * s),      horizontal, s }
    };

    for (uint8_t i = 0; i < SegmentCount; i++)
    {
        const bool segmentOn = visible && ((mask & (1u << i)) != 0u);
        digitSegments[i].invalidate();
        digitSegments[i].setPosition(rects[i].x, rects[i].y, rects[i].w, rects[i].h);
        digitSegments[i].setColor(color);
        digitSegments[i].setAlpha(255);
        digitSegments[i].setVisible(segmentOn);
        digitSegments[i].invalidate();
    }
}

void Screen1View::drawBoard(uint32_t now)
{
    const bool flashOn = state == STATE_LINE_CLEAR && (((now - clearStartTick) / 70) & 1) == 0;

    for (uint8_t row = 0; row < BoardHeight; row++)
    {
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            const bool clearing = state == STATE_LINE_CLEAR && isRowMarked(clearingRows, clearingCount, row);
            touchgfx::colortype color;

            if (clearing && flashOn)
            {
                color = touchgfx::Color::getColorFromRGB(245, 250, 255);
            }
            else if (board[row][col] != 0)
            {
                color = pieceColor(board[row][col] - 1);
            }
            else if (((row + col) & 1) == 0)
            {
                color = touchgfx::Color::getColorFromRGB(8, 16, 34);
            }
            else
            {
                color = touchgfx::Color::getColorFromRGB(5, 12, 27);
            }

            boardCells[row][col].setColor(color);
            boardCells[row][col].setVisible(true);
            boardCells[row][col].invalidate();
        }
    }
}

void Screen1View::drawFallingPiece()
{
    uint8_t activeIndex = 0;
    uint8_t ghostIndex = 0;

    for (uint8_t i = 0; i < 4; i++)
    {
        activeCells[i].setVisible(false);
        activeCells[i].invalidate();
        ghostCells[i].setVisible(false);
        ghostCells[i].invalidate();
    }

    if ((state != STATE_PLAYING && state != STATE_PAUSED) || currentType == NoPiece)
    {
        return;
    }

    const int8_t ghostY = calculateGhostY();

    for (uint8_t row = 0; row < 4; row++)
    {
        for (uint8_t col = 0; col < 4; col++)
        {
            if (!pieceHasBlock(currentType, currentRotation, row, col))
            {
                continue;
            }

            const int8_t gx = currentX + col;
            const int8_t gy = ghostY + row;
            if (gx >= 0 && gx < BoardWidth && gy >= 0 && gy < BoardHeight && ghostIndex < 4)
            {
                ghostCells[ghostIndex].setPosition(LAYOUT_BOARD_X + gx * LAYOUT_CELL_SIZE,
                                                   LAYOUT_BOARD_Y + gy * LAYOUT_CELL_SIZE,
                                                   LAYOUT_CELL_PIXELS, LAYOUT_CELL_PIXELS);
                ghostCells[ghostIndex].setColor(dimPieceColor(currentType));
                ghostCells[ghostIndex].setVisible(true);
                ghostCells[ghostIndex].invalidate();
                ghostIndex++;
            }

            const int8_t ax = currentX + col;
            const int8_t ay = currentY + row;
            if (ax >= 0 && ax < BoardWidth && ay >= 0 && ay < BoardHeight && activeIndex < 4)
            {
                activeCells[activeIndex].setPosition(LAYOUT_BOARD_X + ax * LAYOUT_CELL_SIZE,
                                                     LAYOUT_BOARD_Y + ay * LAYOUT_CELL_SIZE,
                                                     LAYOUT_CELL_PIXELS, LAYOUT_CELL_PIXELS);
                activeCells[activeIndex].setColor(pieceColor(currentType));
                activeCells[activeIndex].setVisible(true);
                activeCells[activeIndex].invalidate();
                activeIndex++;
            }
        }
    }
}

void Screen1View::drawPreview(uint8_t slot, uint8_t type)
{
    if (slot >= 2)
    {
        return;
    }

    for (uint8_t i = 0; i < PreviewCells; i++)
    {
        previewCellBoxes[slot][i].setVisible(false);
        previewCellBoxes[slot][i].invalidate();
    }

    if (type == NoPiece || type >= 7)
    {
        return;
    }

    for (uint8_t row = 0; row < 4; row++)
    {
        for (uint8_t col = 0; col < 4; col++)
        {
            if (pieceHasBlock(type, 0, row, col))
            {
                const uint8_t index = row * 4 + col;
                previewCellBoxes[slot][index].setColor(pieceColor(type));
                previewCellBoxes[slot][index].setVisible(true);
                previewCellBoxes[slot][index].invalidate();
            }
        }
    }
}

void Screen1View::drawLineClearEffects(uint32_t now)
{
    clearFlashBox.invalidate();

    if (state != STATE_LINE_CLEAR || clearingCount == 0)
    {
        if (levelUpTick != 0 && now - levelUpTick < 900u &&
            (state == STATE_PLAYING || state == STATE_LINE_CLEAR))
        {
            const uint32_t elapsed = now - levelUpTick;
            const uint8_t pulse = (uint8_t)((elapsed / 85u) & 1u);
            const uint8_t alpha = (uint8_t)(145u - ((elapsed * 95u) / 900u));

            clearFlashBox.setPosition(LAYOUT_BOARD_X - 4, LAYOUT_BOARD_Y - 4,
                                      LAYOUT_BOARD_W + 8, LAYOUT_BOARD_H + 8);
            clearFlashBox.setColor(pulse == 0
                                   ? touchgfx::Color::getColorFromRGB(255, 216, 56)
                                   : touchgfx::Color::getColorFromRGB(113, 221, 255));
            clearFlashBox.setAlpha(alpha);
            clearFlashBox.setVisible(true);
            clearFlashBox.invalidate();

            const uint16_t perimeter = (uint16_t)(LAYOUT_BOARD_W + LAYOUT_BOARD_H);
            for (uint8_t i = 0; i < ClearSparkCount; i++)
            {
                const uint16_t wave = (uint16_t)((elapsed / 6u + i * 19u) % perimeter);
                const uint8_t size = (uint8_t)(2u + (i % 3u));
                int16_t x;
                int16_t y;

                if (wave < LAYOUT_BOARD_W)
                {
                    x = (int16_t)(LAYOUT_BOARD_X + wave);
                    y = (i & 1u) ? (int16_t)(LAYOUT_BOARD_Y + LAYOUT_BOARD_H + 2)
                                 : (int16_t)(LAYOUT_BOARD_Y - 8);
                }
                else
                {
                    x = (i & 1u) ? (int16_t)(LAYOUT_BOARD_X + LAYOUT_BOARD_W + 2)
                                 : (int16_t)(LAYOUT_BOARD_X - 8);
                    y = (int16_t)(LAYOUT_BOARD_Y + (wave - LAYOUT_BOARD_W));
                }

                clearSparkBoxes[i].setPosition(x, y, size, size);
                clearSparkBoxes[i].setColor((i % 3u) == 0u
                                            ? touchgfx::Color::getColorFromRGB(255, 216, 56)
                                            : ((i & 1u) == 0u
                                               ? touchgfx::Color::getColorFromRGB(113, 221, 255)
                                               : touchgfx::Color::getColorFromRGB(245, 249, 255)));
                clearSparkBoxes[i].setAlpha((uint8_t)(235u - ((elapsed * 120u) / 900u)));
                clearSparkBoxes[i].setVisible(true);
                clearSparkBoxes[i].invalidate();
            }
            return;
        }

        clearFlashBox.setVisible(false);
        clearFlashBox.invalidate();
        for (uint8_t i = 0; i < ClearSparkCount; i++)
        {
            clearSparkBoxes[i].setVisible(false);
            clearSparkBoxes[i].invalidate();
        }
        return;
    }

    const uint32_t elapsed = now - clearStartTick;
    const uint8_t pulse = (uint8_t)((elapsed / 70u) & 1u);
    uint8_t alpha = 150;
    if (elapsed < 520u)
    {
        alpha = (uint8_t)(150u - ((elapsed * 92u) / 520u));
    }
    else
    {
        alpha = 40;
    }

    clearFlashBox.setPosition(LAYOUT_BOARD_X, LAYOUT_BOARD_Y, LAYOUT_BOARD_W, LAYOUT_BOARD_H);
    clearFlashBox.setColor(pulse == 0
                           ? touchgfx::Color::getColorFromRGB(255, 255, 255)
                           : touchgfx::Color::getColorFromRGB(113, 221, 255));
    clearFlashBox.setAlpha(alpha);
    clearFlashBox.setVisible(true);
    clearFlashBox.invalidate();

    for (uint8_t i = 0; i < ClearSparkCount; i++)
    {
        const uint8_t row = clearingRows[i % clearingCount];
        const uint16_t wave = (uint16_t)((elapsed / 5u + i * 17u) % LAYOUT_BOARD_W);
        const int16_t yJitter = (int16_t)((elapsed / 14u + i * 5u) % 15u) - 3;
        const uint8_t size = (i % 3 == 0) ? 3 : 2;
        const uint16_t x = LAYOUT_BOARD_X + wave;
        int16_t y = (int16_t)(LAYOUT_BOARD_Y + row * LAYOUT_CELL_SIZE) + yJitter;

        if (y < (int16_t)LAYOUT_BOARD_Y)
        {
            y = LAYOUT_BOARD_Y;
        }
        else if (y > (int16_t)(LAYOUT_BOARD_Y + LAYOUT_BOARD_H - size))
        {
            y = LAYOUT_BOARD_Y + LAYOUT_BOARD_H - size;
        }

        clearSparkBoxes[i].setPosition(x, y, size, size);
        clearSparkBoxes[i].setColor((i % 4 == 0)
                                    ? touchgfx::Color::getColorFromRGB(255, 214, 58)
                                    : ((i & 1) == 0
                                       ? touchgfx::Color::getColorFromRGB(113, 221, 255)
                                       : touchgfx::Color::getColorFromRGB(245, 249, 255)));
        clearSparkBoxes[i].setAlpha((uint8_t)(220u - ((elapsed * 120u) / 560u)));
        clearSparkBoxes[i].setVisible(true);
        clearSparkBoxes[i].invalidate();
    }

}

void Screen1View::drawControls()
{
    const bool playingControlsEnabled = (state == STATE_PLAYING);
    const bool pauseControlEnabled = (state == STATE_PLAYING || state == STATE_PAUSED);

    for (uint8_t action = 0; action < ACTION_COUNT; action++)
    {
        int16_t left = (int16_t)CONTROL_TOUCH_X[action] - CONTROL_HIT_PAD;
        int16_t top = (int16_t)CONTROL_TOUCH_Y[action] - CONTROL_HIT_PAD;
        int16_t right = (int16_t)(CONTROL_TOUCH_X[action] + CONTROL_TOUCH_W[action] + CONTROL_HIT_PAD);
        int16_t bottom = (int16_t)(CONTROL_TOUCH_Y[action] + CONTROL_TOUCH_H[action] + CONTROL_HIT_PAD);

        if (left < 0)
        {
            left = 0;
        }
        if (top < 0)
        {
            top = 0;
        }
        if (right > 240)
        {
            right = 240;
        }
        if (bottom > 320)
        {
            bottom = 320;
        }

        configureHitButton(controlButtons[action], left, top,
                           (uint16_t)(right - left), (uint16_t)(bottom - top));
        setHitButtonEnabled(controlButtons[action],
                            playingControlsEnabled ||
                            (action == ACTION_PAUSE && pauseControlEnabled));
    }

    setHitButtonEnabled(boardButtons[0], playingControlsEnabled);
    setHitButtonEnabled(boardButtons[1], playingControlsEnabled);
    setHitButtonEnabled(boardButtons[2], playingControlsEnabled);
    configureHitButton(holdButton, 0, 0, 74, 48);
    setHitButtonEnabled(holdButton, playingControlsEnabled);
}

void Screen1View::drawOverlay()
{
    for (uint8_t i = 0; i < MenuButtonCount; i++)
    {
        setHitButtonEnabled(menuButtons[i], false);
    }

    for (uint8_t i = 0; i < PopupButtonCount; i++)
    {
        setHitButtonEnabled(popupButtons[i], false);
    }

    drawScreenHitAreas();
}

void Screen1View::drawScreenHitAreas()
{
    if (state == STATE_MENU)
    {
        menuButtonBoxes[0].setPosition(34, 232, 172, 48);
        menuButtonBoxes[1].setPosition(0, 280, 120, 40);
        menuButtonBoxes[2].setPosition(120, 280, 120, 40);
        for (uint8_t i = 0; i < 3; i++)
        {
            configureHitButton(menuButtons[i], menuButtonBoxes[i].getX(), menuButtonBoxes[i].getY(),
                               menuButtonBoxes[i].getWidth(), menuButtonBoxes[i].getHeight());
            setHitButtonEnabled(menuButtons[i], true);
        }
    }
    else if (state == STATE_DIFFICULTY)
    {
        for (uint8_t i = 0; i < 3; i++)
        {
            const uint16_t y = 48 + i * 55;
            menuButtonBoxes[i].setPosition(18, y, 204, 55);
            configureHitButton(menuButtons[i], 18, y, 204, 55);
            setHitButtonEnabled(menuButtons[i], true);
        }

        menuButtonBoxes[3].setPosition(28, 268, 184, 52);
        configureHitButton(menuButtons[3], 20, 260, 200, 60);
        setHitButtonEnabled(menuButtons[3], true);

        menuButtonBoxes[4].setPosition(0, 0, 56, 48);
        configureHitButton(menuButtons[4], 0, 0, 62, 52);
        setHitButtonEnabled(menuButtons[4], true);
    }
    else if (state == STATE_HIGH_SCORE)
    {
        menuButtonBoxes[0].setPosition(4, 276, 116, 44);
        configureHitButton(menuButtons[0], 4, 276, 116, 44);
        setHitButtonEnabled(menuButtons[0], true);

        menuButtonBoxes[1].setPosition(120, 276, 116, 44);
        configureHitButton(menuButtons[1], 120, 276, 116, 44);
        setHitButtonEnabled(menuButtons[1], true);

        menuButtonBoxes[2].setPosition(0, 0, 62, 54);
        configureHitButton(menuButtons[2], 0, 0, 62, 54);
        setHitButtonEnabled(menuButtons[2], true);
    }
    else if (state == STATE_PAUSED)
    {
        popupButtonBoxes[0].setPosition(30, 84, 180, 50);
        popupButtonBoxes[1].setPosition(30, 134, 180, 38);
        popupButtonBoxes[2].setPosition(30, 172, 180, 54);
        for (uint8_t i = 0; i < 3; i++)
        {
            configureHitButton(popupButtons[i], popupButtonBoxes[i].getX(), popupButtonBoxes[i].getY(),
                               popupButtonBoxes[i].getWidth(), popupButtonBoxes[i].getHeight());
            setHitButtonEnabled(popupButtons[i], true);
        }
    }
    else if (state == STATE_GAME_OVER)
    {
        popupButtonBoxes[0].setPosition(8, 264, 112, 56);
        popupButtonBoxes[1].setPosition(120, 264, 112, 56);
        for (uint8_t i = 0; i < 2; i++)
        {
            configureHitButton(popupButtons[i], popupButtonBoxes[i].getX(), popupButtonBoxes[i].getY(),
                               popupButtonBoxes[i].getWidth(), popupButtonBoxes[i].getHeight());
            setHitButtonEnabled(popupButtons[i], true);
        }
    }
}
