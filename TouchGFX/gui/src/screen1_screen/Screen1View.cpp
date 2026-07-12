#include <gui/screen1_screen/Screen1View.hpp>
#include <images/BitmapDatabase.hpp>
#ifdef SIMULATOR
#include <stdint.h>
#else
#include <main.h>
#include <cmsis_os.h>
#endif
#include <touchgfx/Color.hpp>
#include <stdio.h>

#ifndef SIMULATOR
extern "C" osMessageQueueId_t Queue1Handle;
extern "C" uint8_t TouchGFX_TouchSample(int32_t* x, int32_t* y);
#else
typedef void* osMessageQueueId_t;
static osMessageQueueId_t Queue1Handle = 0;
static uint32_t simulatorTickMs = 0;

static uint32_t osKernelGetTickCount()
{
    return simulatorTickMs;
}

static uint32_t osMessageQueueGetCount(osMessageQueueId_t)
{
    return 0;
}

static int osMessageQueueGet(osMessageQueueId_t, void*, uint8_t*, uint32_t)
{
    return 0;
}

#endif

#define TETRIS_BIT(row, col) (1u << ((row) * 4u + (col)))

static const uint16_t PIECES[7][4] = {
    {
        TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(1, 3),
        TETRIS_BIT(0, 2) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 2) | TETRIS_BIT(3, 2),
        TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2) | TETRIS_BIT(2, 3),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1) | TETRIS_BIT(3, 1)
    },
    {
        TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2)
    },
    {
        TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1) | TETRIS_BIT(1, 2),
        TETRIS_BIT(1, 1) | TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1)
    },
    {
        TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 2),
        TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 2)
    },
    {
        TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(0, 2) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1),
        TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(0, 2) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 1)
    },
    {
        TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 0),
        TETRIS_BIT(0, 0) | TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1),
        TETRIS_BIT(1, 2) | TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2)
    },
    {
        TETRIS_BIT(1, 0) | TETRIS_BIT(1, 1) | TETRIS_BIT(1, 2) | TETRIS_BIT(2, 2),
        TETRIS_BIT(0, 1) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1),
        TETRIS_BIT(1, 0) | TETRIS_BIT(2, 0) | TETRIS_BIT(2, 1) | TETRIS_BIT(2, 2),
        TETRIS_BIT(0, 1) | TETRIS_BIT(0, 2) | TETRIS_BIT(1, 1) | TETRIS_BIT(2, 1)
    }
};

static bool pieceHasBlock(uint8_t type, uint8_t rotation, uint8_t row, uint8_t col)
{
    if (type >= 7 || row >= 4 || col >= 4)
    {
        return false;
    }

    return (PIECES[type][rotation & 3] & TETRIS_BIT(row, col)) != 0;
}

static bool isRowMarked(const uint8_t* rows, uint8_t count, uint8_t row)
{
    for (uint8_t i = 0; i < count; i++)
    {
        if (rows[i] == row)
        {
            return true;
        }
    }

    return false;
}

struct SoundStep
{
    uint16_t frequencyHz;
    uint16_t durationMs;
    uint8_t ledMask;
};

static const uint8_t LED_EFFECT_NONE = 0x00u;
static const uint8_t LED_EFFECT_GREEN = 0x01u;
static const uint8_t LED_EFFECT_YELLOW = 0x02u;
static const uint8_t LED_EFFECT_RED = 0x04u;

#ifndef SIMULATOR
static void configureLedOutput(GPIO_TypeDef* port, uint16_t pin)
{
    GPIO_InitTypeDef gpio = { 0 };
    gpio.Pin = pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(port, &gpio);
}

#if defined(TETRIS_PASSIVE_BUZZER_ENABLED) && defined(TETRIS_BUZZER_GPIO_Port) && defined(TETRIS_BUZZER_Pin)
static uint32_t tim4ClockHz()
{
    uint32_t timerClock = HAL_RCC_GetPCLK1Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
    {
        timerClock *= 2u;
    }
    return timerClock;
}

static void stopPassiveBuzzerTone()
{
    __HAL_RCC_TIM4_CLK_ENABLE();
    TIM4->CCER &= ~TIM_CCER_CC1E;
    TIM4->CR1 &= ~TIM_CR1_CEN;
    TIM4->CNT = 0;

    GPIO_InitTypeDef gpio = { 0 };
    gpio.Pin = TETRIS_BUZZER_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(TETRIS_BUZZER_GPIO_Port, &gpio);
    HAL_GPIO_WritePin(TETRIS_BUZZER_GPIO_Port, TETRIS_BUZZER_Pin, GPIO_PIN_RESET);
}

static void playPassiveBuzzerTone(uint16_t frequencyHz)
{
    if (frequencyHz == 0)
    {
        stopPassiveBuzzerTone();
        return;
    }

    __HAL_RCC_TIM4_CLK_ENABLE();

    GPIO_InitTypeDef gpio = { 0 };
    gpio.Pin = TETRIS_BUZZER_Pin;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF2_TIM4;
    HAL_GPIO_Init(TETRIS_BUZZER_GPIO_Port, &gpio);

    const uint32_t timerClock = tim4ClockHz();
    uint32_t prescaler = (timerClock + ((uint32_t)frequencyHz * 65535u) - 1u) /
                         ((uint32_t)frequencyHz * 65535u);
    if (prescaler < 1u)
    {
        prescaler = 1u;
    }
    else if (prescaler > 65536u)
    {
        prescaler = 65536u;
    }

    uint32_t period = (timerClock / prescaler) / frequencyHz;
    if (period < 2u)
    {
        period = 2u;
    }
    else if (period > 65535u)
    {
        period = 65535u;
    }

    TIM4->CR1 = 0;
    TIM4->CCER = 0;
    TIM4->PSC = (uint16_t)(prescaler - 1u);
    TIM4->ARR = (uint16_t)(period - 1u);
    TIM4->CCR1 = (uint16_t)(period / 2u);
    TIM4->CCMR1 = (TIM4->CCMR1 & ~(TIM_CCMR1_OC1M | TIM_CCMR1_CC1S)) |
                  TIM_CCMR1_OC1PE | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2;
    TIM4->CCER = TIM_CCER_CC1E;
    TIM4->EGR = TIM_EGR_UG;
    TIM4->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}
#endif
#endif

static const SoundStep SOUND_FALL_STEPS[] = {
    { 0, 20, LED_EFFECT_NONE }
};

static const SoundStep SOUND_MOVE_STEPS[] = {
    { 1800, 45, LED_EFFECT_NONE }, { 0, 50, LED_EFFECT_NONE }
};

static const SoundStep SOUND_ROTATE_STEPS[] = {
    { 1800, 50, LED_EFFECT_NONE }, { 0, 50, LED_EFFECT_NONE }
};

static const SoundStep SOUND_DROP_STEPS[] = {
    { 1000, 80, LED_EFFECT_GREEN }, { 0, 60, LED_EFFECT_NONE }
};

static const SoundStep SOUND_HOLD_STEPS[] = {
    { 1400, 45, LED_EFFECT_NONE }, { 0, 50, LED_EFFECT_NONE }
};

static const SoundStep SOUND_LOCK_STEPS[] = {
    { 1000, 80, LED_EFFECT_GREEN }, { 0, 60, LED_EFFECT_NONE }
};

static const SoundStep SOUND_CLEAR_1_STEPS[] = {
    { 1800, 100, LED_EFFECT_GREEN }, { 0, 50, LED_EFFECT_NONE },
    { 2200, 150, LED_EFFECT_GREEN }
};

static const SoundStep SOUND_CLEAR_2_STEPS[] = {
    { 1500, 100, LED_EFFECT_GREEN }, { 0, 50, LED_EFFECT_NONE },
    { 2000, 100, LED_EFFECT_GREEN }, { 0, 50, LED_EFFECT_NONE },
    { 2400, 180, LED_EFFECT_GREEN }
};

static const SoundStep SOUND_CLEAR_3_STEPS[] = {
    { 1400, 80, LED_EFFECT_YELLOW }, { 0, 50, LED_EFFECT_NONE },
    { 1800, 80, LED_EFFECT_YELLOW }, { 0, 50, LED_EFFECT_NONE },
    { 2200, 80, LED_EFFECT_YELLOW }, { 0, 50, LED_EFFECT_NONE },
    { 2500, 200, LED_EFFECT_YELLOW }
};

static const SoundStep SOUND_CLEAR_4_STEPS[] = {
    { 1200, 70, (uint8_t)(LED_EFFECT_GREEN | LED_EFFECT_YELLOW) }, { 0, 45, LED_EFFECT_NONE },
    { 1600, 70, (uint8_t)(LED_EFFECT_GREEN | LED_EFFECT_YELLOW) }, { 0, 45, LED_EFFECT_NONE },
    { 2000, 70, (uint8_t)(LED_EFFECT_GREEN | LED_EFFECT_YELLOW) }, { 0, 45, LED_EFFECT_NONE },
    { 2400, 70, (uint8_t)(LED_EFFECT_GREEN | LED_EFFECT_YELLOW) }, { 0, 45, LED_EFFECT_NONE },
    { 2600, 250, (uint8_t)(LED_EFFECT_GREEN | LED_EFFECT_YELLOW) }
};

static const SoundStep SOUND_PAUSE_STEPS[] = {
    { 1500, 120, LED_EFFECT_NONE }, { 0, 50, LED_EFFECT_NONE },
    { 1000, 150, LED_EFFECT_NONE }
};

static const SoundStep SOUND_RESUME_STEPS[] = {
    { 1000, 100, LED_EFFECT_NONE }, { 0, 50, LED_EFFECT_NONE },
    { 2000, 160, LED_EFFECT_NONE }
};

static const SoundStep SOUND_START_STEPS[] = {
    { 1200, 70, LED_EFFECT_NONE }, { 0, 45, LED_EFFECT_NONE },
    { 1800, 80, LED_EFFECT_NONE }, { 0, 45, LED_EFFECT_NONE },
    { 2300, 120, LED_EFFECT_NONE }
};

static const SoundStep SOUND_LEVEL_UP_STEPS[] = {
    { 1500, 100, LED_EFFECT_YELLOW }, { 0, 50, LED_EFFECT_NONE },
    { 1900, 100, LED_EFFECT_YELLOW }, { 0, 50, LED_EFFECT_NONE },
    { 2300, 100, LED_EFFECT_YELLOW }, { 0, 50, LED_EFFECT_NONE },
    { 2600, 250, LED_EFFECT_YELLOW }
};

static const SoundStep SOUND_GAME_OVER_STEPS[] = {
    { 2000, 180, LED_EFFECT_RED }, { 0, 60, LED_EFFECT_NONE },
    { 1500, 180, LED_EFFECT_RED }, { 0, 60, LED_EFFECT_NONE },
    { 1000, 220, LED_EFFECT_RED }, { 0, 60, LED_EFFECT_NONE },
    { 600, 400, LED_EFFECT_RED }
};

#define SOUND_STEP_COUNT(array) ((uint8_t)(sizeof(array) / sizeof((array)[0])))

static const uint16_t LAYOUT_BOARD_X = 75;
static const uint16_t LAYOUT_BOARD_Y = 53;
static const uint8_t LAYOUT_CELL_SIZE = 9;
static const uint8_t LAYOUT_CELL_PIXELS = 8;
static const uint16_t LAYOUT_BOARD_W = 90;
static const uint16_t LAYOUT_BOARD_H = 180;
static const uint8_t CONTROL_COUNT = 7;
static const uint8_t CONTROL_HIT_PAD = 6;
static const uint16_t CONTROL_TOUCH_X[CONTROL_COUNT] = { 3, 84, 165, 84, 161, 3, 0 };
static const uint16_t CONTROL_TOUCH_Y[CONTROL_COUNT] = { 239, 239, 239, 284, 284, 284, 49 };
static const uint16_t CONTROL_TOUCH_W[CONTROL_COUNT] = { 72, 72, 72, 72, 77, 76, 74 };
static const uint16_t CONTROL_TOUCH_H[CONTROL_COUNT] = { 43, 43, 43, 36, 36, 36, 90 };

Screen1View::Screen1View()
    : state(STATE_MENU),
      currentType(NoPiece),
      currentRotation(0),
      currentX(3),
      currentY(-2),
      nextType(0),
      holdType(NoPiece),
      bagIndex(7),
      lastGeneratedType(NoPiece),
      canHoldPiece(true),
      score(0),
      highScore(0),
      totalLines(0),
      level(1),
      rngState(0x4D595446u),
      lastFallTick(0),
      clearStartTick(0),
      clearEndTick(0),
      clearBlinkTick(0),
      buzzerOffTick(0),
      soundNextTick(0),
      transitionStartTick(0),
      clearingCount(0),
      clearSoundLines(0),
      soundStep(0),
      soundEffect(SOUND_NONE),
      steadyLedMask(LED_EFFECT_NONE),
      selectedDifficulty(DIFFICULTY_NORMAL),
      selectedPauseOption(0),
      newRecord(false),
      heldActionActive(false),
      touchAreaHandledPress(false),
      fallbackTouchDown(false),
      dropActionLocked(false),
      heldAction(ACTION_LEFT),
      lastHeldActionTick(0),
      holdStartTick(0),
      frameworkTouchTick(0),
      levelUpTick(0),
      hardwareButtonDownMask(0),
      transitionActive(false),
      hitButtonCallback(this, &Screen1View::handleHitButtonPressed)
{
    for (uint8_t row = 0; row < BoardHeight; row++)
    {
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            board[row][col] = 0;
        }
    }

    for (uint8_t i = 0; i < 4; i++)
    {
        clearingRows[i] = 0;
    }

    for (uint8_t i = 0; i < 7; i++)
    {
        bag[i] = i;
    }

    for (uint8_t i = 0; i < HighScoreSlots; i++)
    {
        highScores[i] = 0;
    }

    for (uint8_t i = 0; i < HardwareInputCount; i++)
    {
        hardwareButtonTick[i] = 0;
    }
}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();

    backgroundImage.setBitmap(touchgfx::Bitmap(BITMAP_BACKGROUND_NEON_TETRIS_ID));
    backgroundImage.setPosition(0, 0, 240, 320);
    add(backgroundImage);

    for (uint8_t row = 0; row < BoardHeight; row++)
    {
        for (uint8_t col = 0; col < BoardWidth; col++)
        {
            boardCells[row][col].setPosition(LAYOUT_BOARD_X + col * LAYOUT_CELL_SIZE,
                                             LAYOUT_BOARD_Y + row * LAYOUT_CELL_SIZE,
                                             LAYOUT_CELL_PIXELS, LAYOUT_CELL_PIXELS);
            boardCells[row][col].setColor(touchgfx::Color::getColorFromRGB(7, 15, 31));
            add(boardCells[row][col]);
        }
    }

    for (uint8_t i = 0; i < 4; i++)
    {
        ghostCells[i].setPosition(0, 0, LAYOUT_CELL_PIXELS, LAYOUT_CELL_PIXELS);
        ghostCells[i].setColor(touchgfx::Color::getColorFromRGB(79, 101, 135));
        ghostCells[i].setVisible(false);
        add(ghostCells[i]);
    }

    for (uint8_t i = 0; i < 4; i++)
    {
        activeCells[i].setPosition(0, 0, LAYOUT_CELL_PIXELS, LAYOUT_CELL_PIXELS);
        activeCells[i].setColor(touchgfx::Color::getColorFromRGB(255, 255, 255));
        activeCells[i].setVisible(false);
        add(activeCells[i]);
    }

    clearFlashBox.setPosition(LAYOUT_BOARD_X, LAYOUT_BOARD_Y, LAYOUT_BOARD_W, LAYOUT_BOARD_H);
    clearFlashBox.setColor(touchgfx::Color::getColorFromRGB(255, 255, 255));
    clearFlashBox.setAlpha(0);
    clearFlashBox.setVisible(false);
    add(clearFlashBox);

    for (uint8_t i = 0; i < ClearSparkCount; i++)
    {
        clearSparkBoxes[i].setPosition(0, 0, 2, 2);
        clearSparkBoxes[i].setColor(touchgfx::Color::getColorFromRGB(255, 255, 255));
        clearSparkBoxes[i].setVisible(false);
        add(clearSparkBoxes[i]);
    }

    for (uint8_t slot = 0; slot < 2; slot++)
    {
        const uint16_t x0 = slot == 0 ? 196 : 24;
        const uint16_t y0 = 21;

        for (uint8_t i = 0; i < PreviewCells; i++)
        {
            previewCellBoxes[slot][i].setPosition(x0 + (i % 4) * 6, y0 + (i / 4) * 6, 5, 5);
            previewCellBoxes[slot][i].setColor(touchgfx::Color::getColorFromRGB(255, 255, 255));
            previewCellBoxes[slot][i].setVisible(false);
            add(previewCellBoxes[slot][i]);
        }
    }

    addHudDigits();

    for (uint8_t i = 0; i < MenuButtonCount; i++)
    {
        menuButtonBoxes[i].setPosition(52, 130 + i * 36, 136, 28);
    }

    for (uint8_t i = 0; i < PopupButtonCount; i++)
    {
        popupButtonBoxes[i].setPosition(28 + i * 63, 202, 58, 28);
    }

    transitionDimBox.setPosition(0, 0, 240, 320);
    transitionDimBox.setColor(touchgfx::Color::getColorFromRGB(2, 7, 13));
    transitionDimBox.setAlpha(0);
    transitionDimBox.setVisible(false);
    add(transitionDimBox);

    transitionWipeBox.setPosition(-60, 0, 60, 320);
    transitionWipeBox.setColor(touchgfx::Color::getColorFromRGB(113, 221, 255));
    transitionWipeBox.setAlpha(0);
    transitionWipeBox.setVisible(false);
    add(transitionWipeBox);

    transitionAccentBox.setPosition(-10, 0, 10, 320);
    transitionAccentBox.setColor(touchgfx::Color::getColorFromRGB(245, 249, 255));
    transitionAccentBox.setAlpha(0);
    transitionAccentBox.setVisible(false);
    add(transitionAccentBox);

    for (uint8_t action = 0; action < ACTION_COUNT; action++)
    {
        controlButtons[action].setAction(hitButtonCallback);
        configureHitButton(controlButtons[action], CONTROL_TOUCH_X[action], CONTROL_TOUCH_Y[action],
                           CONTROL_TOUCH_W[action], CONTROL_TOUCH_H[action]);
        setHitButtonEnabled(controlButtons[action], false);
        add(controlButtons[action]);
    }

    for (uint8_t i = 0; i < MenuButtonCount; i++)
    {
        menuButtons[i].setAction(hitButtonCallback);
        configureHitButton(menuButtons[i], 0, 0, 1, 1);
        setHitButtonEnabled(menuButtons[i], false);
        add(menuButtons[i]);
    }

    for (uint8_t i = 0; i < PopupButtonCount; i++)
    {
        popupButtons[i].setAction(hitButtonCallback);
        configureHitButton(popupButtons[i], 0, 0, 1, 1);
        setHitButtonEnabled(popupButtons[i], false);
        add(popupButtons[i]);
    }

    configureHitButton(boardButtons[0], LAYOUT_BOARD_X, LAYOUT_BOARD_Y, LAYOUT_BOARD_W / 3, LAYOUT_BOARD_H);
    configureHitButton(boardButtons[1], LAYOUT_BOARD_X + (LAYOUT_BOARD_W / 3), LAYOUT_BOARD_Y,
                       LAYOUT_BOARD_W / 3, LAYOUT_BOARD_H);
    configureHitButton(boardButtons[2], LAYOUT_BOARD_X + ((LAYOUT_BOARD_W * 2) / 3), LAYOUT_BOARD_Y,
                       LAYOUT_BOARD_W - ((LAYOUT_BOARD_W * 2) / 3), LAYOUT_BOARD_H);
    for (uint8_t i = 0; i < 3; i++)
    {
        boardButtons[i].setAction(hitButtonCallback);
        setHitButtonEnabled(boardButtons[i], false);
        add(boardButtons[i]);
    }

    holdButton.setAction(hitButtonCallback);
    configureHitButton(holdButton, 0, 0, 74, 48);
    setHitButtonEnabled(holdButton, false);
    add(holdButton);

    loadHighScores();
    rngState ^= osKernelGetTickCount() + 0x9E3779B9u;
    nextType = nextRandomPiece();
    beginScreenTransition();
    refreshScreen();
}

void Screen1View::tearDownScreen()
{
    setSteadyLedMask(LED_EFFECT_NONE);
    setBuzzer(0);
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::handleTickEvent()
{
    Screen1ViewBase::handleTickEvent();

#ifdef SIMULATOR
    simulatorTickMs += 17;
#endif

    const uint32_t now = osKernelGetTickCount();
    updateBuzzer(now);

    bool changed = handleHardwareEvents();
    changed = handleFallbackTouch(now) || changed;
    changed = handleHeldAction(now) || changed;
    changed = updateScreenTransition(now) || changed;
    if (levelUpTick != 0 && now - levelUpTick < 900u)
    {
        changed = true;
    }
    else if (levelUpTick != 0)
    {
        levelUpTick = 0;
        changed = true;
    }
    if (state == STATE_LINE_CLEAR)
    {
        if (now >= clearEndTick)
        {
            commitLineClear();
            changed = true;
        }
        else if (now - clearBlinkTick >= 80)
        {
            clearBlinkTick = now;
            changed = true;
        }
    }
    else if (state == STATE_PLAYING && now - lastFallTick >= fallInterval())
    {
        if (!movePiece(0, 1))
        {
            lockPiece();
        }

        lastFallTick = now;
        changed = true;
    }

    if (changed)
    {
        refreshScreen();
    }
}

#include "parts/Screen1ViewInput.inc"
#include "parts/Screen1ViewUiHelpers.inc"
#include "parts/Screen1ViewGame.inc"
#include "parts/Screen1ViewHardware.inc"
#include "parts/Screen1ViewSystem.inc"
#include "parts/Screen1ViewRender.inc"
