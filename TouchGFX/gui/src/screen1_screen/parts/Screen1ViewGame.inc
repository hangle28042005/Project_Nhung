// This file is included by Screen1View.cpp to keep the TouchGFX view implementation readable.
// Keep these definitions in the Screen1View.cpp translation unit so file-local helpers remain available.

void Screen1View::showMainMenu()
{
    state = STATE_MENU;
    currentType = NoPiece;
    stopHeldAction();
    setSteadyLedMask(LED_EFFECT_NONE);
    beginScreenTransition();
    playSound(SOUND_PAUSE);
}

void Screen1View::showDifficultyScreen()
{
    state = STATE_DIFFICULTY;
    currentType = NoPiece;
    stopHeldAction();
    setSteadyLedMask(LED_EFFECT_NONE);
    beginScreenTransition();
    playSound(SOUND_MOVE);
}

void Screen1View::showHighScoreScreen()
{
    state = STATE_HIGH_SCORE;
    currentType = NoPiece;
    stopHeldAction();
    setSteadyLedMask(LED_EFFECT_NONE);
    beginScreenTransition();
    playSound(SOUND_MOVE);
}

void Screen1View::startNewGame()
{
    for (uint8_t row = 0; row < BoardHeight; row++)
    {
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            board[row][col] = 0;
        }
    }

    score = 0;
    totalLines = 0;
    level = startingLevel();
    holdType = NoPiece;
    canHoldPiece = true;
    newRecord = false;
    stopHeldAction();
    setSteadyLedMask(LED_EFFECT_NONE);
    dropActionLocked = false;
    levelUpTick = 0;
    clearingCount = 0;
    clearSoundLines = 0;
    currentType = NoPiece;
    resetBag();
    nextType = nextRandomPiece();
    state = STATE_PLAYING;
    lastFallTick = osKernelGetTickCount();
    spawnPiece();
    if (state == STATE_PLAYING)
    {
        beginScreenTransition();
    }
    playSound(SOUND_START);
}

void Screen1View::spawnPiece()
{
    if (heldActionActive && heldAction == ACTION_DOWN)
    {
        stopHeldAction();
    }

    currentType = nextType;
    nextType = nextRandomPiece();
    currentRotation = 0;
    currentX = 3;
    currentY = -2;
    canHoldPiece = true;

    if (!canPlace(currentType, currentRotation, currentX, currentY))
    {
        finishGame();
    }
}

void Screen1View::lockPiece()
{
    for (uint8_t row = 0; row < 4; row++)
    {
        for (uint8_t col = 0; col < 4; col++)
        {
            if (pieceHasBlock(currentType, currentRotation, row, col))
            {
                const int8_t bx = currentX + col;
                const int8_t by = currentY + row;

                if (bx >= 0 && bx < BoardWidth && by >= 0 && by < BoardHeight)
                {
                    board[by][bx] = currentType + 1;
                }
            }
        }
    }

    findFullLines();
    if (clearingCount > 0)
    {
        state = STATE_LINE_CLEAR;
        clearStartTick = osKernelGetTickCount();
        clearEndTick = clearStartTick + 560;
        clearBlinkTick = 0;
        clearSoundLines = clearingCount;
        playSound(SOUND_CLEAR);
    }
    else
    {
        playSound(SOUND_LOCK);
        spawnPiece();
    }
}

void Screen1View::findFullLines()
{
    clearingCount = 0;

    for (uint8_t row = 0; row < BoardHeight; row++)
    {
        bool full = true;
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            if (board[row][col] == 0)
            {
                full = false;
                break;
            }
        }

        if (full && clearingCount < 4)
        {
            clearingRows[clearingCount++] = row;
        }
    }
}

void Screen1View::commitLineClear()
{
    uint8_t writeRow = BoardHeight - 1;

    for (int8_t row = BoardHeight - 1; row >= 0; row--)
    {
        if (isRowMarked(clearingRows, clearingCount, row))
        {
            continue;
        }

        if (writeRow != row)
        {
            for (uint8_t col = 0; col < BoardWidth; col++)
            {
                board[writeRow][col] = board[row][col];
            }
        }
        writeRow--;
    }

    for (int8_t row = writeRow; row >= 0; row--)
    {
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            board[row][col] = 0;
        }
    }

    static const uint16_t lineScore[5] = { 0, 100, 300, 500, 800 };
    const uint8_t oldLevel = level;
    score += (uint32_t)lineScore[clearingCount] * level;
    totalLines += clearingCount;
    uint16_t nextLevel = startingLevel() + (totalLines / linesPerLevel());
    if (nextLevel > 99u)
    {
        nextLevel = 99u;
    }
    level = (uint8_t)nextLevel;
    if (level > oldLevel)
    {
        levelUpTick = osKernelGetTickCount();
        playSound(SOUND_LEVEL_UP);
    }
    if (score > highScore)
    {
        highScore = score;
    }

    clearingCount = 0;
    state = STATE_PLAYING;
    spawnPiece();
}

void Screen1View::finishGame()
{
    state = STATE_GAME_OVER;
    setSteadyLedMask(LED_EFFECT_NONE);
    beginScreenTransition();
    if (score > highScore)
    {
        highScore = score;
    }
    recordFinalScore();
    saveHighScores();
    playSound(SOUND_GAME_OVER);
}

bool Screen1View::handleAction(ControlAction action)
{
    if (state == STATE_PAUSED)
    {
        if (action == ACTION_PAUSE)
        {
            state = STATE_PLAYING;
            lastFallTick = osKernelGetTickCount();
            setSteadyLedMask(LED_EFFECT_NONE);
            beginScreenTransition();
            playSound(SOUND_RESUME);
            return true;
        }
        return false;
    }

    if (state != STATE_PLAYING)
    {
        return false;
    }

    switch (action)
    {
    case ACTION_LEFT:
        if (movePiece(-1, 0))
        {
            return true;
        }
        break;

    case ACTION_ROTATE:
        if (rotatePiece())
        {
            playSound(SOUND_ROTATE);
            return true;
        }
        break;

    case ACTION_RIGHT:
        if (movePiece(1, 0))
        {
            return true;
        }
        break;

    case ACTION_DOWN:
        if (dropActionLocked)
        {
            return false;
        }

        if (movePiece(0, 1))
        {
            score += 1;
            if (score > highScore)
            {
                highScore = score;
            }
            lastFallTick = osKernelGetTickCount();
        }
        else
        {
            lockPiece();
            dropActionLocked = true;
            stopHeldAction();
        }
        return true;

    case ACTION_HARD_DROP:
        if (dropActionLocked)
        {
            return false;
        }

        hardDrop();
        dropActionLocked = true;
        stopHeldAction();
        return true;

    case ACTION_HOLD:
        if (canHoldPiece)
        {
            const uint8_t oldType = currentType;
            if (holdType == NoPiece)
            {
                holdType = currentType;
                spawnPiece();
            }
            else
            {
                currentType = holdType;
                holdType = oldType;
                currentRotation = 0;
                currentX = 3;
                currentY = -2;
                if (!canPlace(currentType, currentRotation, currentX, currentY))
                {
                    finishGame();
                }
            }

            canHoldPiece = false;
            return true;
        }
        break;

    case ACTION_PAUSE:
        state = STATE_PAUSED;
        selectedPauseOption = 0;
        setSteadyLedMask(LED_EFFECT_YELLOW);
        beginScreenTransition();
        playSound(SOUND_PAUSE);
        return true;

    default:
        break;
    }

    return false;
}

bool Screen1View::movePiece(int8_t dx, int8_t dy)
{
    if (canPlace(currentType, currentRotation, currentX + dx, currentY + dy))
    {
        currentX += dx;
        currentY += dy;
        return true;
    }

    return false;
}

bool Screen1View::rotatePiece()
{
    const uint8_t newRotation = (currentRotation + 1) & 3;
    static const int8_t kicks[5] = { 0, -1, 1, -2, 2 };

    for (uint8_t i = 0; i < 5; i++)
    {
        if (canPlace(currentType, newRotation, currentX + kicks[i], currentY))
        {
            currentX += kicks[i];
            currentRotation = newRotation;
            return true;
        }
    }

    return false;
}

void Screen1View::hardDrop()
{
    uint8_t distance = 0;
    while (movePiece(0, 1))
    {
        distance++;
    }

    score += (uint32_t)distance * 2u;
    if (score > highScore)
    {
        highScore = score;
    }

    lockPiece();
}

bool Screen1View::canPlace(uint8_t type, uint8_t rotation, int8_t x, int8_t y) const
{
    for (uint8_t row = 0; row < 4; row++)
    {
        for (uint8_t col = 0; col < 4; col++)
        {
            if (!pieceHasBlock(type, rotation, row, col))
            {
                continue;
            }

            const int8_t bx = x + col;
            const int8_t by = y + row;

            if (bx < 0 || bx >= BoardWidth || by >= BoardHeight)
            {
                return false;
            }

            if (by >= 0 && board[by][bx] != 0)
            {
                return false;
            }
        }
    }

    return true;
}

int8_t Screen1View::calculateGhostY() const
{
    int8_t y = currentY;
    while (canPlace(currentType, currentRotation, currentX, y + 1))
    {
        y++;
    }

    return y;
}

uint8_t Screen1View::startingLevel() const
{
    if (selectedDifficulty == DIFFICULTY_HARD)
    {
        return 9;
    }

    if (selectedDifficulty == DIFFICULTY_NORMAL)
    {
        return 5;
    }

    return 1;
}

uint8_t Screen1View::linesPerLevel() const
{
    if (selectedDifficulty == DIFFICULTY_HARD)
    {
        return 5;
    }

    if (selectedDifficulty == DIFFICULTY_NORMAL)
    {
        return 8;
    }

    return 12;
}

uint16_t Screen1View::fallInterval() const
{
    uint16_t base = 900;
    uint16_t minInterval = 260;
    uint16_t levelStep = 75;

    if (selectedDifficulty == DIFFICULTY_EASY)
    {
        base = 1500;
        minInterval = 520;
        levelStep = 55;
    }
    else if (selectedDifficulty == DIFFICULTY_HARD)
    {
        base = 520;
        minInterval = 140;
        levelStep = 85;
    }

    const uint8_t startLevel = startingLevel();
    const uint16_t levelProgress = (level > startLevel) ? (level - startLevel) : 0;
    const uint16_t step = levelProgress * levelStep;

    if (step >= base - minInterval)
    {
        return minInterval;
    }

    return base - step;
}

void Screen1View::resetBag()
{
    bagIndex = 7;
    lastGeneratedType = NoPiece;

    for (uint8_t i = 0; i < 7; i++)
    {
        bag[i] = i;
    }
}

void Screen1View::refillBag()
{
    if (selectedDifficulty == DIFFICULTY_EASY && level <= 3)
    {
        static const uint8_t easyOpeningBag[7] = { 0, 0, 1, 1, 2, 2, 6 };
        for (uint8_t i = 0; i < 7; i++)
        {
            bag[i] = easyOpeningBag[i];
        }
    }
    else if (selectedDifficulty == DIFFICULTY_EASY && level <= 6)
    {
        static const uint8_t easyMiddleBag[7] = { 0, 0, 1, 1, 2, 5, 6 };
        for (uint8_t i = 0; i < 7; i++)
        {
            bag[i] = easyMiddleBag[i];
        }
    }
    else
    {
        for (uint8_t i = 0; i < 7; i++)
        {
            bag[i] = i;
        }

        if (selectedDifficulty == DIFFICULTY_HARD)
        {
            static const uint8_t hardPieces[4] = { 3, 4, 5, 6 };
            static const uint8_t friendlyPieces[3] = { 0, 1, 2 };
            const uint8_t replacements = (level >= startingLevel() + 3) ? 2 : 1;

            for (uint8_t pass = 0; pass < replacements; pass++)
            {
                rngState = rngState * 1664525u + 1013904223u;
                const uint8_t friendly = friendlyPieces[((rngState >> 16) + pass) % 3u];
                const uint8_t hard = hardPieces[(rngState >> 24) % 4u];

                for (uint8_t i = 0; i < 7; i++)
                {
                    if (bag[i] == friendly)
                    {
                        bag[i] = hard;
                        break;
                    }
                }
            }
        }
    }

    for (int8_t i = 6; i > 0; i--)
    {
        rngState = rngState * 1664525u + 1013904223u;
        const uint8_t j = (uint8_t)((rngState >> 16) % (i + 1));
        const uint8_t tmp = bag[i];
        bag[i] = bag[j];
        bag[j] = tmp;
    }

    if (lastGeneratedType != NoPiece && bag[0] == lastGeneratedType)
    {
        for (uint8_t i = 1; i < 7; i++)
        {
            if (bag[i] != lastGeneratedType)
            {
                const uint8_t tmp = bag[0];
                bag[0] = bag[i];
                bag[i] = tmp;
                break;
            }
        }
    }

    if (selectedDifficulty == DIFFICULTY_EASY)
    {
        static const uint8_t easyPieces[3] = { 0, 1, 2 };
        rngState = rngState * 1664525u + 1013904223u;
        const uint8_t target = easyPieces[(rngState >> 16) % 3u];
        for (uint8_t i = 0; i < 7; i++)
        {
            if (bag[i] == target && bag[i] != lastGeneratedType)
            {
                const uint8_t tmp = bag[0];
                bag[0] = bag[i];
                bag[i] = tmp;
                break;
            }
        }
    }
    else if (selectedDifficulty == DIFFICULTY_HARD)
    {
        static const uint8_t hardPieces[4] = { 3, 4, 5, 6 };
        rngState = rngState * 1664525u + 1013904223u;
        const uint8_t target = hardPieces[(rngState >> 16) % 4u];
        for (uint8_t i = 0; i < 7; i++)
        {
            if (bag[i] == target && bag[i] != lastGeneratedType)
            {
                const uint8_t tmp = bag[0];
                bag[0] = bag[i];
                bag[i] = tmp;
                break;
            }
        }
    }

    bagIndex = 0;
}

uint8_t Screen1View::nextRandomPiece()
{
    if (bagIndex >= 7)
    {
        refillBag();
    }

    const uint8_t piece = bag[bagIndex++];
    lastGeneratedType = piece;
    return piece;
}
