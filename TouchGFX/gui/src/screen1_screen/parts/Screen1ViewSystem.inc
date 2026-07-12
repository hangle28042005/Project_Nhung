// This file is included by Screen1View.cpp to keep the TouchGFX view implementation readable.
// Keep these definitions in the Screen1View.cpp translation unit so file-local helpers remain available.

void Screen1View::beginScreenTransition()
{
    transitionActive = true;
    transitionStartTick = osKernelGetTickCount();
}

bool Screen1View::updateScreenTransition(uint32_t now)
{
    if (!transitionActive)
    {
        return false;
    }

    if (now - transitionStartTick >= TransitionDurationMs)
    {
        transitionActive = false;

        transitionDimBox.invalidate();
        transitionDimBox.setVisible(false);
        transitionDimBox.invalidate();

        transitionWipeBox.invalidate();
        transitionWipeBox.setVisible(false);
        transitionWipeBox.invalidate();

        transitionAccentBox.invalidate();
        transitionAccentBox.setVisible(false);
        transitionAccentBox.invalidate();
    }

    return true;
}

touchgfx::colortype Screen1View::transitionColor() const
{
    switch (state)
    {
    case STATE_PLAYING:
        return touchgfx::Color::getColorFromRGB(61, 211, 255);

    case STATE_PAUSED:
        return touchgfx::Color::getColorFromRGB(255, 214, 58);

    case STATE_GAME_OVER:
        return touchgfx::Color::getColorFromRGB(248, 77, 87);

    case STATE_LINE_CLEAR:
        return touchgfx::Color::getColorFromRGB(84, 225, 118);

    case STATE_MENU:
    default:
        return touchgfx::Color::getColorFromRGB(113, 221, 255);
    }
}

void Screen1View::drawScreenTransition(uint32_t now)
{
    if (!transitionActive)
    {
        return;
    }

    uint32_t elapsed = now - transitionStartTick;
    if (elapsed > TransitionDurationMs)
    {
        elapsed = TransitionDurationMs;
    }

    const uint16_t sweep = (uint16_t)((elapsed * 300u) / TransitionDurationMs);
    const int16_t wipeX = (int16_t)sweep - 60;
    const int16_t accentX = (int16_t)sweep - 10;
    const uint8_t dimAlpha = (uint8_t)(120u - ((elapsed * 120u) / TransitionDurationMs));
    const uint8_t wipeAlpha = (uint8_t)(210u - ((elapsed * 150u) / TransitionDurationMs));
    const uint8_t accentAlpha = (uint8_t)(245u - ((elapsed * 120u) / TransitionDurationMs));

    transitionDimBox.invalidate();
    transitionDimBox.setPosition(0, 0, 240, 320);
    transitionDimBox.setColor(touchgfx::Color::getColorFromRGB(2, 7, 13));
    transitionDimBox.setAlpha(dimAlpha);
    transitionDimBox.setVisible(dimAlpha > 0);
    transitionDimBox.invalidate();

    transitionWipeBox.invalidate();
    transitionWipeBox.setPosition(wipeX, 0, 60, 320);
    transitionWipeBox.setColor(transitionColor());
    transitionWipeBox.setAlpha(wipeAlpha);
    transitionWipeBox.setVisible(true);
    transitionWipeBox.invalidate();

    transitionAccentBox.invalidate();
    transitionAccentBox.setPosition(accentX, 0, 10, 320);
    transitionAccentBox.setColor(touchgfx::Color::getColorFromRGB(245, 249, 255));
    transitionAccentBox.setAlpha(accentAlpha);
    transitionAccentBox.setVisible(true);
    transitionAccentBox.invalidate();
}

void Screen1View::loadHighScores()
{
    for (uint8_t i = 0; i < HighScoreSlots; i++)
    {
        highScores[i] = 0;
    }

#if defined(STM32F429xx)
    static const uint32_t baseAddress = 0x081E0000u;
    static const uint32_t newMagic = 0x54475332u; /* TGS2 */
    static const uint32_t oldMagic = 0x54455452u; /* TETR */
    const uint32_t magic = *((const uint32_t*)baseAddress);

    if (magic == newMagic)
    {
        for (uint8_t i = 0; i < HighScoreSlots; i++)
        {
            const uint32_t value = *((const uint32_t*)(baseAddress + 4u + (uint32_t)i * 4u));
            highScores[i] = (value < 100000000u) ? value : 0;
        }
    }
    else if (magic == oldMagic)
    {
        const uint32_t value = *((const uint32_t*)(baseAddress + 4u));
        highScores[0] = (value < 100000000u) ? value : 0;
    }
#endif

    highScore = highScores[0];
}

void Screen1View::recordFinalScore()
{
    newRecord = false;

    if (score == 0)
    {
        return;
    }

    uint8_t insertAt = HighScoreSlots;
    for (uint8_t i = 0; i < HighScoreSlots; i++)
    {
        if (score > highScores[i])
        {
            insertAt = i;
            break;
        }
    }

    if (insertAt < HighScoreSlots)
    {
        for (int8_t i = HighScoreSlots - 1; i > (int8_t)insertAt; i--)
        {
            highScores[i] = highScores[i - 1];
        }
        highScores[insertAt] = score;
        newRecord = (insertAt == 0);
    }

    if (score > highScore)
    {
        highScore = score;
    }
    if (highScores[0] > highScore)
    {
        highScore = highScores[0];
    }
}

void Screen1View::saveHighScores()
{
#if defined(STM32F429xx)
    if (highScores[0] == 0)
    {
        return;
    }

    static const uint32_t baseAddress = 0x081E0000u;
    static const uint32_t newMagic = 0x54475332u; /* TGS2 */
    bool unchanged = (*((const uint32_t*)baseAddress) == newMagic);
    for (uint8_t i = 0; i < HighScoreSlots && unchanged; i++)
    {
        unchanged = (*((const uint32_t*)(baseAddress + 4u + (uint32_t)i * 4u)) == highScores[i]);
    }

    if (unchanged)
    {
        return;
    }

    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef erase;
    uint32_t sectorError = 0;
    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Sector = FLASH_SECTOR_23;
    erase.NbSectors = 1;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    if (HAL_FLASHEx_Erase(&erase, &sectorError) == HAL_OK)
    {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, baseAddress, newMagic);
        for (uint8_t i = 0; i < HighScoreSlots; i++)
        {
            HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                              baseAddress + 4u + (uint32_t)i * 4u,
                              highScores[i]);
        }
    }
    HAL_FLASH_Lock();
#endif
}
