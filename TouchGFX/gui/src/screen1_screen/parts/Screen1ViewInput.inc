// This file is included by Screen1View.cpp to keep the TouchGFX view implementation readable.
// Keep these definitions in the Screen1View.cpp translation unit so file-local helpers remain available.

void Screen1View::handleClickEvent(const touchgfx::ClickEvent& event)
{
#ifndef SIMULATOR
    (void)event;
    return;
#else
    if (event.getType() == touchgfx::ClickEvent::RELEASED)
    {
        stopHeldAction();
        dropActionLocked = false;
        fallbackTouchDown = false;
        touchAreaHandledPress = false;
        Screen1ViewBase::handleClickEvent(event);
        return;
    }

    if (event.getType() == touchgfx::ClickEvent::PRESSED)
    {
        touchAreaHandledPress = false;
        frameworkTouchTick = osKernelGetTickCount();

        if (handleScreenPressWithTransforms(event.getX(), event.getY()))
        {
            fallbackTouchDown = true;
            refreshScreen();
            return;
        }
    }

    Screen1ViewBase::handleClickEvent(event);

    if (event.getType() != touchgfx::ClickEvent::PRESSED)
    {
        return;
    }

    if (touchAreaHandledPress)
    {
        fallbackTouchDown = true;
        return;
    }
#endif
}

bool Screen1View::handleScreenPress(int16_t x, int16_t y)
{
    if (state == STATE_MENU)
    {
        if (isInside(menuButtonBoxes[1], x, y))
        {
            return handleMenuButton(1);
        }

        if (isInside(menuButtonBoxes[2], x, y))
        {
            return handleMenuButton(2);
        }

        if (isInside(menuButtonBoxes[0], x, y))
        {
            return handleMenuButton(0);
        }
    }
    else if (state == STATE_DIFFICULTY)
    {
        if (isInside(menuButtonBoxes[4], x, y))
        {
            return handleMenuButton(4);
        }

        for (uint8_t i = 0; i < DIFFICULTY_COUNT; i++)
        {
            if (isInside(menuButtonBoxes[i], x, y))
            {
                return handleMenuButton(i);
            }
        }

        if (isInside(menuButtonBoxes[3], x, y))
        {
            return handleMenuButton(3);
        }
    }
    else if (state == STATE_HIGH_SCORE)
    {
        if (isInside(menuButtonBoxes[2], x, y))
        {
            return handleMenuButton(2);
        }

        if (isInside(menuButtonBoxes[0], x, y))
        {
            return handleMenuButton(0);
        }

        if (isInside(menuButtonBoxes[1], x, y))
        {
            return handleMenuButton(1);
        }
    }
    else if (state == STATE_PAUSED)
    {
        if (isInside(popupButtonBoxes[0], x, y))
        {
            return handlePopupButton(0);
        }

        if (isInside(popupButtonBoxes[1], x, y))
        {
            return handlePopupButton(1);
        }

        if (isInside(popupButtonBoxes[2], x, y))
        {
            return handlePopupButton(2);
        }

        ControlAction action;
        if (hitControl(x, y, action) && action == ACTION_PAUSE)
        {
            return handleAction(ACTION_PAUSE);
        }
    }
    else if (state == STATE_GAME_OVER)
    {
        if (isInside(popupButtonBoxes[0], x, y))
        {
            return handlePopupButton(0);
        }

        if (isInside(popupButtonBoxes[1], x, y))
        {
            return handlePopupButton(1);
        }
    }
    else if (state == STATE_PLAYING)
    {
        ControlAction action;
        if (x >= 0 && x < 74 && y >= 48 && y < 138)
        {
            stopHeldAction();
            return handleAction(ACTION_PAUSE);
        }

        if (x >= 0 && x < 74 && y >= 0 && y < 48)
        {
            (void)handleAction(ACTION_HOLD);
            return true;
        }

        if (hitControl(x, y, action))
        {
            (void)handleAction(action);
            startHeldAction(action, osKernelGetTickCount());
            return true;
        }

        if (x >= LAYOUT_BOARD_X && x < LAYOUT_BOARD_X + LAYOUT_BOARD_W &&
            y >= LAYOUT_BOARD_Y && y < LAYOUT_BOARD_Y + LAYOUT_BOARD_H)
        {
            if (x < LAYOUT_BOARD_X + (LAYOUT_BOARD_W / 3))
            {
                action = ACTION_LEFT;
            }
            else if (x > LAYOUT_BOARD_X + ((LAYOUT_BOARD_W * 2) / 3))
            {
                action = ACTION_RIGHT;
            }
            else
            {
                action = ACTION_ROTATE;
            }

            (void)handleAction(action);
            startHeldAction(action, osKernelGetTickCount());
            return true;
        }
    }

    return false;
}

bool Screen1View::handleScreenPressWithTransforms(int16_t x, int16_t y)
{
    struct Point
    {
        int16_t x;
        int16_t y;
    };

    if (x < 0)
    {
        x = 0;
    }
    else if (x > 239)
    {
        x = 239;
    }

    if (y < 0)
    {
        y = 0;
    }
    else if (y > 319)
    {
        y = 319;
    }

    static const int8_t Jitter = 8;
    Point points[9];
    points[0].x = x;
    points[0].y = y;
    points[1].x = (int16_t)(x - Jitter);
    points[1].y = y;
    points[2].x = (int16_t)(x + Jitter);
    points[2].y = y;
    points[3].x = x;
    points[3].y = (int16_t)(y - Jitter);
    points[4].x = x;
    points[4].y = (int16_t)(y + Jitter);
    points[5].x = (int16_t)(x - Jitter);
    points[5].y = (int16_t)(y - Jitter);
    points[6].x = (int16_t)(x + Jitter);
    points[6].y = (int16_t)(y - Jitter);
    points[7].x = (int16_t)(x - Jitter);
    points[7].y = (int16_t)(y + Jitter);
    points[8].x = (int16_t)(x + Jitter);
    points[8].y = (int16_t)(y + Jitter);

    for (uint8_t i = 0; i < 9; i++)
    {
        if (points[i].x < 0)
        {
            points[i].x = 0;
        }
        else if (points[i].x > 239)
        {
            points[i].x = 239;
        }

        if (points[i].y < 0)
        {
            points[i].y = 0;
        }
        else if (points[i].y > 319)
        {
            points[i].y = 319;
        }

        bool alreadyTried = false;
        for (uint8_t j = 0; j < i; j++)
        {
            if (points[j].x == points[i].x && points[j].y == points[i].y)
            {
                alreadyTried = true;
                break;
            }
        }

        if (!alreadyTried && handleScreenPress(points[i].x, points[i].y))
        {
            return true;
        }
    }

    return false;
}

void Screen1View::handleHitButtonPressed(const touchgfx::AbstractButtonContainer& source)
{
#ifndef SIMULATOR
    (void)source;
    return;
#else
    touchAreaHandledPress = true;
    frameworkTouchTick = osKernelGetTickCount();
    bool changed = false;

    fallbackTouchDown = true;

    for (uint8_t i = 0; i < ACTION_COUNT; i++)
    {
        if (&source == &controlButtons[i])
        {
            changed = handleAction((ControlAction)i);
            startHeldAction((ControlAction)i, osKernelGetTickCount());
            if (changed)
            {
                refreshScreen();
            }
            return;
        }
    }

    for (uint8_t i = 0; i < 3; i++)
    {
        if (&source == &boardButtons[i])
        {
            if (state == STATE_PLAYING)
            {
                if (i == 0)
                {
                    changed = handleAction(ACTION_LEFT);
                    startHeldAction(ACTION_LEFT, osKernelGetTickCount());
                }
                else if (i == 1)
                {
                    changed = handleAction(ACTION_ROTATE);
                }
                else
                {
                    changed = handleAction(ACTION_RIGHT);
                    startHeldAction(ACTION_RIGHT, osKernelGetTickCount());
                }
            }

            if (changed)
            {
                refreshScreen();
            }
            return;
        }
    }

    if (&source == &holdButton)
    {
        if (state == STATE_PLAYING)
        {
            changed = handleAction(ACTION_HOLD);
        }
        if (changed)
        {
            refreshScreen();
        }
        return;
    }

    for (uint8_t i = 0; i < MenuButtonCount; i++)
    {
        if (&source == &menuButtons[i])
        {
            changed = handleMenuButton(i);

            if (changed)
            {
                refreshScreen();
            }
            return;
        }
    }

    for (uint8_t i = 0; i < PopupButtonCount; i++)
    {
        if (&source == &popupButtons[i])
        {
            changed = handlePopupButton(i);

            if (changed)
            {
                refreshScreen();
            }
            return;
        }
    }

#endif
}

bool Screen1View::handleMenuButton(uint8_t index)
{
    if (state == STATE_MENU)
    {
        if (index == 0)
        {
            startNewGame();
            return true;
        }
        if (index == 1)
        {
            showDifficultyScreen();
            return true;
        }
        if (index == 2)
        {
            showHighScoreScreen();
            return true;
        }
        if (index == 3)
        {
            return false;
        }
        if (index == 4)
        {
            return false;
        }
    }
    else if (state == STATE_DIFFICULTY)
    {
        if (index < DIFFICULTY_COUNT)
        {
            selectedDifficulty = (Difficulty)index;
            startNewGame();
            return true;
        }
        if (index == 3)
        {
            startNewGame();
            return true;
        }
        if (index == 4)
        {
            showMainMenu();
            return true;
        }
    }
    else if (state == STATE_HIGH_SCORE)
    {
        if (index == 0)
        {
            startNewGame();
            return true;
        }
        if (index == 1)
        {
            showMainMenu();
            return true;
        }
        if (index == 2)
        {
            showMainMenu();
            return true;
        }
    }
    return false;
}

bool Screen1View::handlePopupButton(uint8_t index)
{
    if (state == STATE_PAUSED)
    {
        if (index < 3)
        {
            selectedPauseOption = index;
        }

        if (index == 0)
        {
            state = STATE_PLAYING;
            lastFallTick = osKernelGetTickCount();
            setSteadyLedMask(LED_EFFECT_NONE);
            beginScreenTransition();
            playSound(SOUND_RESUME);
            return true;
        }
        if (index == 1)
        {
            startNewGame();
            return true;
        }
        if (index == 2)
        {
            showMainMenu();
            return true;
        }
    }
    else if (state == STATE_GAME_OVER)
    {
        if (index == 0)
        {
            startNewGame();
            return true;
        }
        if (index == 1)
        {
            showMainMenu();
            return true;
        }
    }

    return false;
}

void Screen1View::startHeldAction(ControlAction action, uint32_t now)
{
    if (action != ACTION_LEFT && action != ACTION_RIGHT && action != ACTION_DOWN)
    {
        heldActionActive = false;
        return;
    }

    heldAction = action;
    heldActionActive = true;
    holdStartTick = now;
    lastHeldActionTick = now;
}

void Screen1View::stopHeldAction()
{
    heldActionActive = false;
}

bool Screen1View::handleHeldAction(uint32_t now)
{
    if (!heldActionActive || state != STATE_PLAYING)
    {
        return false;
    }

    const uint16_t initialDelay = (heldAction == ACTION_DOWN) ? 220 : 260;
    const uint16_t interval = (heldAction == ACTION_DOWN) ? 230 : 118;
    if (now - holdStartTick < initialDelay || now - lastHeldActionTick < interval)
    {
        return false;
    }

    lastHeldActionTick = now;
    return handleAction(heldAction);
}
