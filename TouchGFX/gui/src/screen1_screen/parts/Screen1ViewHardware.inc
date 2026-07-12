// This file is included by Screen1View.cpp to keep the TouchGFX view implementation readable.
// Keep these definitions in the Screen1View.cpp translation unit so file-local helpers remain available.

bool Screen1View::handleHardwareEvents()
{
    bool changed = false;
    const uint32_t now = osKernelGetTickCount();

    if (Queue1Handle != 0)
    {
        while (osMessageQueueGetCount(Queue1Handle) > 0)
        {
            uint8_t event = 0;
            osMessageQueueGet(Queue1Handle, &event, NULL, 0);
            (void)event;
            changed = handleHardwareCommand(ACTION_PAUSE) || changed;
        }
    }

#ifndef SIMULATOR
    static const ControlAction actions[HardwareInputCount] = {
        ACTION_LEFT, ACTION_RIGHT, ACTION_ROTATE, ACTION_DOWN, ACTION_HOLD
    };

    const uint16_t xAxis = TetrisJoystick_ReadX();
    const uint16_t yAxis = TetrisJoystick_ReadY();
    static uint16_t centerX = 2048;
    static uint16_t centerY = 2048;
    static uint8_t centerSamplesX = 0;
    static uint8_t centerSamplesY = 0;
    static uint32_t centerSumX = 0;
    static uint32_t centerSumY = 0;
    static uint16_t filteredX = 2048;
    static uint16_t filteredY = 2048;
    static bool filterReady = false;

    if (!filterReady)
    {
        filteredX = xAxis;
        filteredY = yAxis;
        filterReady = true;
    }
    else
    {
        filteredX = (uint16_t)(((uint32_t)filteredX * 3u + xAxis + 2u) / 4u);
        filteredY = (uint16_t)(((uint32_t)filteredY * 3u + yAxis + 2u) / 4u);
    }

    if (centerSamplesX < 16u)
    {
        if (filteredX > 900u && filteredX < 3200u)
        {
            centerSumX += filteredX;
            centerSamplesX++;
            if (centerSamplesX == 16u)
            {
                centerX = (uint16_t)(centerSumX / 16u);
            }
        }
        else
        {
            centerSamplesX = 0;
            centerSumX = 0;
        }
    }

    if (centerSamplesY < 16u)
    {
        if (filteredY > 900u && filteredY < 3200u)
        {
            centerSumY += filteredY;
            centerSamplesY++;
            if (centerSamplesY == 16u)
            {
                centerY = (uint16_t)(centerSumY / 16u);
            }
        }
        else
        {
            centerSamplesY = 0;
            centerSumY = 0;
        }
    }

    const int16_t xDelta = (int16_t)filteredX - (int16_t)centerX;
    const int16_t yDelta = (int16_t)filteredY - (int16_t)centerY;
    const int16_t absX = xDelta < 0 ? (int16_t)-xDelta : xDelta;
    const int16_t absY = yDelta < 0 ? (int16_t)-yDelta : yDelta;
    const int16_t xPressDeadZone = 900;
    const int16_t xReleaseDeadZone = 650;
    const int16_t yPressDeadZone = 900;
    const int16_t yReleaseDeadZone = 650;
    const int16_t axisDominanceMargin = 90;
    const bool xReady = centerSamplesX >= 16u || filterReady;
    const bool yReady = centerSamplesY >= 16u || filterReady;
    const bool xDominant = absX >= (int16_t)(absY + axisDominanceMargin);
    const bool yDominant = absY >= (int16_t)(absX + axisDominanceMargin);

    bool joystickLeft = false;
    bool joystickRight = false;
    bool joystickUp = false;
    bool joystickDown = false;

    const bool leftWas = (hardwareButtonDownMask & 0x01u) != 0;
    const bool rightWas = (hardwareButtonDownMask & 0x02u) != 0;
    const bool upWas = (hardwareButtonDownMask & 0x04u) != 0;
    const bool downWas = (hardwareButtonDownMask & 0x08u) != 0;

    if (xReady && xDominant)
    {
        joystickLeft = (xDelta <= -xPressDeadZone) ||
                       (leftWas && xDelta <= -xReleaseDeadZone);
        joystickRight = (xDelta >= xPressDeadZone) ||
                        (rightWas && xDelta >= xReleaseDeadZone);
    }

    if (yReady && yDominant)
    {
        joystickUp = (yDelta <= -yPressDeadZone) ||
                     (upWas && yDelta <= -yReleaseDeadZone);
        joystickDown = (yDelta >= yPressDeadZone) ||
                       (downWas && yDelta >= yReleaseDeadZone);
    }

    if (joystickLeft || joystickRight)
    {
        joystickUp = false;
        joystickDown = false;
    }

    const bool pressed[HardwareInputCount] = {
        joystickLeft,
        joystickRight,
        joystickUp,
        joystickDown,
        TetrisJoystick_ReadSwitch() != 0u
    };

    for (uint8_t i = 0; i < HardwareInputCount; i++)
    {
        const uint8_t mask = (uint8_t)(1u << i);
        const bool wasPressed = (hardwareButtonDownMask & mask) != 0;

        if (pressed[i] && !wasPressed && now - hardwareButtonTick[i] > 90u)
        {
            const bool wasPlayingState = (state == STATE_PLAYING);
            hardwareButtonTick[i] = now;
            hardwareButtonDownMask |= mask;
            changed = handleHardwareCommand(actions[i]) || changed;
            if (wasPlayingState && state == STATE_PLAYING &&
                (actions[i] == ACTION_LEFT || actions[i] == ACTION_RIGHT || actions[i] == ACTION_DOWN))
            {
                startHeldAction(actions[i], now);
            }
            else if (actions[i] == heldAction)
            {
                stopHeldAction();
            }
        }
        else if (pressed[i] && wasPressed &&
                 (actions[i] == ACTION_LEFT || actions[i] == ACTION_RIGHT || actions[i] == ACTION_DOWN) &&
                 state == STATE_PLAYING &&
                 (!heldActionActive || heldAction != actions[i]) &&
                 now - hardwareButtonTick[i] > 140u)
        {
            hardwareButtonTick[i] = now;
            changed = handleHardwareCommand(actions[i]) || changed;
            startHeldAction(actions[i], now);
        }
        else if (!pressed[i] && wasPressed)
        {
            hardwareButtonDownMask &= (uint8_t)~mask;
            hardwareButtonTick[i] = now;
            if (actions[i] == heldAction)
            {
                stopHeldAction();
            }
            if (actions[i] == ACTION_DOWN)
            {
                dropActionLocked = false;
            }
        }
    }
#endif

    return changed;
}

bool Screen1View::handleHardwareCommand(ControlAction action)
{
    if (state == STATE_PAUSED)
    {
        if (action == ACTION_LEFT || action == ACTION_ROTATE)
        {
            selectedPauseOption = (selectedPauseOption == 0) ? 2 : (uint8_t)(selectedPauseOption - 1);
            playSound(SOUND_MOVE);
            return true;
        }

        if (action == ACTION_RIGHT || action == ACTION_DOWN)
        {
            selectedPauseOption = (uint8_t)((selectedPauseOption + 1) % 3u);
            playSound(SOUND_MOVE);
            return true;
        }

        if (action == ACTION_PAUSE || action == ACTION_HOLD)
        {
            return handlePopupButton(selectedPauseOption);
        }

        return false;
    }

    if (state == STATE_PLAYING)
    {
        return handleAction(action);
    }

    if (state == STATE_MENU)
    {
        if (action == ACTION_PAUSE || action == ACTION_DOWN ||
            action == ACTION_HOLD || action == ACTION_ROTATE)
        {
            startNewGame();
            return true;
        }
        if (action == ACTION_LEFT)
        {
            showDifficultyScreen();
            return true;
        }
        if (action == ACTION_RIGHT)
        {
            showHighScoreScreen();
            return true;
        }
    }
    else if (state == STATE_DIFFICULTY)
    {
        if (action == ACTION_LEFT)
        {
            selectedDifficulty = (selectedDifficulty == DIFFICULTY_EASY)
                                 ? DIFFICULTY_HARD
                                 : (Difficulty)(selectedDifficulty - 1);
            playSound(SOUND_MOVE);
            return true;
        }
        if (action == ACTION_RIGHT || action == ACTION_ROTATE)
        {
            selectedDifficulty = (Difficulty)((selectedDifficulty + 1) % DIFFICULTY_COUNT);
            playSound(SOUND_MOVE);
            return true;
        }
        if (action == ACTION_PAUSE || action == ACTION_DOWN || action == ACTION_HOLD)
        {
            startNewGame();
            return true;
        }
    }
    else if (state == STATE_HIGH_SCORE)
    {
        if (action == ACTION_PAUSE || action == ACTION_LEFT || action == ACTION_RIGHT)
        {
            showMainMenu();
            return true;
        }
        if (action == ACTION_DOWN || action == ACTION_HOLD || action == ACTION_ROTATE)
        {
            startNewGame();
            return true;
        }
    }
    else if (state == STATE_GAME_OVER)
    {
        if (action == ACTION_PAUSE || action == ACTION_DOWN ||
            action == ACTION_HOLD || action == ACTION_ROTATE)
        {
            startNewGame();
            return true;
        }
        if (action == ACTION_LEFT || action == ACTION_RIGHT)
        {
            showMainMenu();
            return true;
        }
    }

    return false;
}

bool Screen1View::handleFallbackTouch(uint32_t now)
{
#ifdef SIMULATOR
    (void)now;
    return false;
#else
    int32_t x = 0;
    int32_t y = 0;
    const bool isDown = TouchGFX_TouchSample(&x, &y) != 0;

    if (!isDown)
    {
        if (fallbackTouchDown)
        {
            stopHeldAction();
        }
        fallbackTouchDown = false;
        dropActionLocked = false;
        touchAreaHandledPress = false;
        return false;
    }

    if (fallbackTouchDown)
    {
        return false;
    }

    frameworkTouchTick = now;
    const bool changed = handleScreenPressWithTransforms((int16_t)x, (int16_t)y);
    fallbackTouchDown = true;
    return changed;
#endif
}

void Screen1View::setBuzzer(uint16_t durationMs)
{
    soundEffect = SOUND_NONE;
    soundStep = 0;
    soundNextTick = 0;

    if (durationMs == 0)
    {
#if defined(TETRIS_BUZZER_GPIO_Port) && defined(TETRIS_BUZZER_Pin)
#if !defined(SIMULATOR) && defined(TETRIS_PASSIVE_BUZZER_ENABLED)
        stopPassiveBuzzerTone();
#else
        HAL_GPIO_WritePin(TETRIS_BUZZER_GPIO_Port, TETRIS_BUZZER_Pin, GPIO_PIN_RESET);
#endif
#endif
        buzzerOffTick = 0;
        applyLedMask(LED_EFFECT_NONE);
        return;
    }

#if defined(TETRIS_BUZZER_GPIO_Port) && defined(TETRIS_BUZZER_Pin)
#if !defined(SIMULATOR) && defined(TETRIS_PASSIVE_BUZZER_ENABLED)
    playPassiveBuzzerTone(2000);
#else
    HAL_GPIO_WritePin(TETRIS_BUZZER_GPIO_Port, TETRIS_BUZZER_Pin, GPIO_PIN_SET);
#endif
#endif
    applyLedMask(LED_EFFECT_NONE);
    buzzerOffTick = osKernelGetTickCount() + durationMs;
}

void Screen1View::playSound(SoundEffect effect)
{
#if defined(TETRIS_BUZZER_GPIO_Port) && defined(TETRIS_BUZZER_Pin)
    if (effect == SOUND_NONE)
    {
        setBuzzer(0);
        return;
    }

    if ((soundEffect == SOUND_CLEAR || soundEffect == SOUND_GAME_OVER) &&
        effect != SOUND_START && effect != SOUND_LEVEL_UP &&
        effect != SOUND_PAUSE && effect != SOUND_RESUME)
    {
        return;
    }

    if (soundEffect != SOUND_NONE && effect == SOUND_FALL)
    {
        return;
    }

    if (soundEffect == SOUND_DROP &&
        (effect == SOUND_FALL || effect == SOUND_MOVE || effect == SOUND_LOCK))
    {
        return;
    }

    buzzerOffTick = 0;
    soundEffect = effect;
    soundStep = 0;
    soundNextTick = osKernelGetTickCount();
    updateBuzzer(soundNextTick);
#else
    (void)effect;
#endif
}

void Screen1View::applyLedMask(uint8_t effectMask)
{
    const uint8_t mask = (uint8_t)(steadyLedMask | effectMask);
    bool greenOn = (mask & LED_EFFECT_GREEN) != 0u;
    bool yellowOn = (mask & LED_EFFECT_YELLOW) != 0u;
    bool redOn = (mask & LED_EFFECT_RED) != 0u;

#if defined(TETRIS_LED_YELLOW_GPIO_Port) && defined(TETRIS_LED_YELLOW_Pin)
    configureLedOutput(TETRIS_LED_YELLOW_GPIO_Port, TETRIS_LED_YELLOW_Pin);
    HAL_GPIO_WritePin(TETRIS_LED_YELLOW_GPIO_Port,
                      TETRIS_LED_YELLOW_Pin,
                      TETRIS_LED_GPIO_STATE(yellowOn, TETRIS_LED_YELLOW_ACTIVE_LOW));
#else
    if (yellowOn)
    {
        greenOn = true;
        redOn = true;
    }
#endif

#if defined(TETRIS_LED_GREEN_GPIO_Port) && defined(TETRIS_LED_GREEN_Pin)
    configureLedOutput(TETRIS_LED_GREEN_GPIO_Port, TETRIS_LED_GREEN_Pin);
    HAL_GPIO_WritePin(TETRIS_LED_GREEN_GPIO_Port,
                      TETRIS_LED_GREEN_Pin,
                      TETRIS_LED_GPIO_STATE(greenOn, TETRIS_LED_GREEN_ACTIVE_LOW));
#else
    (void)greenOn;
#endif

#if defined(TETRIS_LED_RED_GPIO_Port) && defined(TETRIS_LED_RED_Pin)
    configureLedOutput(TETRIS_LED_RED_GPIO_Port, TETRIS_LED_RED_Pin);
    HAL_GPIO_WritePin(TETRIS_LED_RED_GPIO_Port,
                      TETRIS_LED_RED_Pin,
                      TETRIS_LED_GPIO_STATE(redOn, TETRIS_LED_RED_ACTIVE_LOW));
#else
    (void)redOn;
#endif

#if defined(TETRIS_LED_YELLOW_GPIO_Port) && defined(TETRIS_LED_YELLOW_Pin)
    (void)yellowOn;
#endif
}

void Screen1View::setSteadyLedMask(uint8_t mask)
{
    steadyLedMask = mask;
    applyLedMask(LED_EFFECT_NONE);
}

void Screen1View::updateBuzzer(uint32_t now)
{
#if defined(TETRIS_BUZZER_GPIO_Port) && defined(TETRIS_BUZZER_Pin)
    if (soundEffect != SOUND_NONE)
    {
        const SoundStep* steps = 0;
        uint8_t count = 0;

        switch (soundEffect)
        {
        case SOUND_FALL:
            steps = SOUND_FALL_STEPS;
            count = SOUND_STEP_COUNT(SOUND_FALL_STEPS);
            break;

        case SOUND_MOVE:
            steps = SOUND_MOVE_STEPS;
            count = SOUND_STEP_COUNT(SOUND_MOVE_STEPS);
            break;

        case SOUND_ROTATE:
            steps = SOUND_ROTATE_STEPS;
            count = SOUND_STEP_COUNT(SOUND_ROTATE_STEPS);
            break;

        case SOUND_DROP:
            steps = SOUND_DROP_STEPS;
            count = SOUND_STEP_COUNT(SOUND_DROP_STEPS);
            break;

        case SOUND_HOLD:
            steps = SOUND_HOLD_STEPS;
            count = SOUND_STEP_COUNT(SOUND_HOLD_STEPS);
            break;

        case SOUND_LOCK:
            steps = SOUND_LOCK_STEPS;
            count = SOUND_STEP_COUNT(SOUND_LOCK_STEPS);
            break;

        case SOUND_CLEAR:
            if (clearSoundLines >= 4)
            {
                steps = SOUND_CLEAR_4_STEPS;
                count = SOUND_STEP_COUNT(SOUND_CLEAR_4_STEPS);
            }
            else if (clearSoundLines == 3)
            {
                steps = SOUND_CLEAR_3_STEPS;
                count = SOUND_STEP_COUNT(SOUND_CLEAR_3_STEPS);
            }
            else if (clearSoundLines == 2)
            {
                steps = SOUND_CLEAR_2_STEPS;
                count = SOUND_STEP_COUNT(SOUND_CLEAR_2_STEPS);
            }
            else
            {
                steps = SOUND_CLEAR_1_STEPS;
                count = SOUND_STEP_COUNT(SOUND_CLEAR_1_STEPS);
            }
            break;

        case SOUND_PAUSE:
            steps = SOUND_PAUSE_STEPS;
            count = SOUND_STEP_COUNT(SOUND_PAUSE_STEPS);
            break;

        case SOUND_RESUME:
            steps = SOUND_RESUME_STEPS;
            count = SOUND_STEP_COUNT(SOUND_RESUME_STEPS);
            break;

        case SOUND_START:
            steps = SOUND_START_STEPS;
            count = SOUND_STEP_COUNT(SOUND_START_STEPS);
            break;

        case SOUND_LEVEL_UP:
            steps = SOUND_LEVEL_UP_STEPS;
            count = SOUND_STEP_COUNT(SOUND_LEVEL_UP_STEPS);
            break;

        case SOUND_GAME_OVER:
            steps = SOUND_GAME_OVER_STEPS;
            count = SOUND_STEP_COUNT(SOUND_GAME_OVER_STEPS);
            break;

        case SOUND_NONE:
        default:
            break;
        }

        if (steps == 0 || count == 0 || soundStep >= count)
        {
#if !defined(SIMULATOR) && defined(TETRIS_PASSIVE_BUZZER_ENABLED)
            stopPassiveBuzzerTone();
#else
            HAL_GPIO_WritePin(TETRIS_BUZZER_GPIO_Port, TETRIS_BUZZER_Pin, GPIO_PIN_RESET);
#endif
            applyLedMask(LED_EFFECT_NONE);
            soundEffect = SOUND_NONE;
            soundStep = 0;
            soundNextTick = 0;
            return;
        }

        if (now < soundNextTick)
        {
            return;
        }

#if !defined(SIMULATOR) && defined(TETRIS_PASSIVE_BUZZER_ENABLED)
        playPassiveBuzzerTone(steps[soundStep].frequencyHz);
#else
        HAL_GPIO_WritePin(TETRIS_BUZZER_GPIO_Port,
                          TETRIS_BUZZER_Pin,
                          steps[soundStep].frequencyHz ? GPIO_PIN_SET : GPIO_PIN_RESET);
#endif
        applyLedMask(steps[soundStep].ledMask);
        soundNextTick = now + steps[soundStep].durationMs;
        soundStep++;
        return;
    }

    if (buzzerOffTick != 0 && now >= buzzerOffTick)
    {
#if !defined(SIMULATOR) && defined(TETRIS_PASSIVE_BUZZER_ENABLED)
        stopPassiveBuzzerTone();
#else
        HAL_GPIO_WritePin(TETRIS_BUZZER_GPIO_Port, TETRIS_BUZZER_Pin, GPIO_PIN_RESET);
#endif
        applyLedMask(LED_EFFECT_NONE);
        buzzerOffTick = 0;
    }
#else
    (void)now;
#endif
}
