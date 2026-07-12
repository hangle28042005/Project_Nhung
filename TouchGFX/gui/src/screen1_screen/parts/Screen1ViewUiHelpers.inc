// This file is included by Screen1View.cpp to keep the TouchGFX view implementation readable.
// Keep these definitions in the Screen1View.cpp translation unit so file-local helpers remain available.

bool Screen1View::isInside(const touchgfx::Box& box, int16_t x, int16_t y) const
{
    const touchgfx::Rect& r = box.getRect();
    const int16_t pad = 6;
    return x >= r.x - pad && x < r.right() + pad && y >= r.y - pad && y < r.bottom() + pad;
}

bool Screen1View::hitControl(int16_t x, int16_t y, ControlAction& action) const
{
    static const uint8_t hitOrder[ACTION_COUNT] = {
        ACTION_PAUSE, ACTION_HOLD, ACTION_DOWN, ACTION_HARD_DROP,
        ACTION_LEFT, ACTION_ROTATE, ACTION_RIGHT
    };

    for (uint8_t order = 0; order < ACTION_COUNT; order++)
    {
        const uint8_t i = hitOrder[order];
        const int16_t left = (int16_t)CONTROL_TOUCH_X[i] - CONTROL_HIT_PAD;
        const int16_t top = (int16_t)CONTROL_TOUCH_Y[i] - CONTROL_HIT_PAD;
        const int16_t right = (int16_t)(CONTROL_TOUCH_X[i] + CONTROL_TOUCH_W[i] + CONTROL_HIT_PAD);
        const int16_t bottom = (int16_t)(CONTROL_TOUCH_Y[i] + CONTROL_TOUCH_H[i] + CONTROL_HIT_PAD);

        if (x >= left && x < right && y >= top && y < bottom)
        {
            action = (ControlAction)i;
            return true;
        }
    }

    return false;
}

void Screen1View::configureHitButton(touchgfx::BoxTouchButton& button,
                                     int16_t x, int16_t y, uint16_t w, uint16_t h)
{
    button.setPosition(x, y, w, h);
    button.setBoxWithBorderPosition(0, 0, w, h);
    button.setBorderSize(0);
    button.setBoxWithBorderColors(touchgfx::Color::getColorFromRGB(0, 0, 0),
                                  touchgfx::Color::getColorFromRGB(0, 0, 0),
                                  touchgfx::Color::getColorFromRGB(0, 0, 0),
                                  touchgfx::Color::getColorFromRGB(0, 0, 0));
    button.setAlpha(0);
}

void Screen1View::setHitButtonEnabled(touchgfx::BoxTouchButton& button, bool enabled)
{
    if (button.getPressed())
    {
        button.setPressed(false);
    }

    button.setAlpha(0);
#ifdef SIMULATOR
    button.setVisible(enabled);
    button.setTouchable(enabled);
#else
    (void)enabled;
    button.setVisible(false);
    button.setTouchable(false);
#endif
}
