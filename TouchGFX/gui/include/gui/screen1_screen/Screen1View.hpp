#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include <touchgfx/events/ClickEvent.hpp>
#include <touchgfx/Callback.hpp>
#include <touchgfx/containers/buttons/AbstractButtonContainer.hpp>
#include <touchgfx/containers/buttons/Buttons.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/Image.hpp>

class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    void handleTickEvent();
    void handleClickEvent(const touchgfx::ClickEvent& event);

protected:
    static const uint8_t BoardWidth = 10;
    static const uint8_t BoardHeight = 20;
    static const uint8_t PreviewCells = 16;
    static const uint8_t NoPiece = 255;
    static const uint16_t TransitionDurationMs = 260;
    static const uint8_t ClearSparkCount = 12;
    static const uint8_t MenuButtonCount = 5;
    static const uint8_t PopupButtonCount = 5;
    static const uint8_t HighScoreSlots = 6;
    static const uint8_t HardwareInputCount = 5;
    static const uint8_t SegmentCount = 7;
    static const uint8_t ScoreDigitCount = 6;
    static const uint8_t LevelDigitCount = 2;
    static const uint8_t LinesDigitCount = 3;
    static const uint8_t HudBackCount = 8;

    enum GameState
    {
        STATE_MENU,
        STATE_DIFFICULTY,
        STATE_HIGH_SCORE,
        STATE_PLAYING,
        STATE_LINE_CLEAR,
        STATE_PAUSED,
        STATE_GAME_OVER
    };

    enum Difficulty
    {
        DIFFICULTY_EASY,
        DIFFICULTY_NORMAL,
        DIFFICULTY_HARD,
        DIFFICULTY_COUNT
    };

    enum ControlAction
    {
        ACTION_LEFT,
        ACTION_ROTATE,
        ACTION_RIGHT,
        ACTION_DOWN,
        ACTION_HARD_DROP,
        ACTION_HOLD,
        ACTION_PAUSE,
        ACTION_COUNT
    };

    enum SoundEffect
    {
        SOUND_NONE,
        SOUND_FALL,
        SOUND_MOVE,
        SOUND_ROTATE,
        SOUND_DROP,
        SOUND_HOLD,
        SOUND_LOCK,
        SOUND_CLEAR,
        SOUND_PAUSE,
        SOUND_RESUME,
        SOUND_START,
        SOUND_LEVEL_UP,
        SOUND_GAME_OVER
    };

    void showMainMenu();
    void showDifficultyScreen();
    void showHighScoreScreen();
    void startNewGame();
    void spawnPiece();
    void lockPiece();
    void findFullLines();
    void commitLineClear();
    void finishGame();
    bool handleAction(ControlAction action);
    bool handleHardwareEvents();
    bool handleHardwareCommand(ControlAction action);
    bool handleFallbackTouch(uint32_t now);
    bool handleHeldAction(uint32_t now);
    void startHeldAction(ControlAction action, uint32_t now);
    void stopHeldAction();
    bool handleMenuButton(uint8_t index);
    bool handlePopupButton(uint8_t index);
    bool movePiece(int8_t dx, int8_t dy);
    bool rotatePiece();
    void hardDrop();
    bool canPlace(uint8_t type, uint8_t rotation, int8_t x, int8_t y) const;
    bool isInside(const touchgfx::Box& box, int16_t x, int16_t y) const;
    bool hitControl(int16_t x, int16_t y, ControlAction& action) const;
    bool handleScreenPress(int16_t x, int16_t y);
    bool handleScreenPressWithTransforms(int16_t x, int16_t y);
    void handleHitButtonPressed(const touchgfx::AbstractButtonContainer& source);
    void configureHitButton(touchgfx::BoxTouchButton& button,
                            int16_t x, int16_t y, uint16_t w, uint16_t h);
    void setHitButtonEnabled(touchgfx::BoxTouchButton& button, bool enabled);
    int8_t calculateGhostY() const;
    uint8_t startingLevel() const;
    uint8_t linesPerLevel() const;
    uint16_t fallInterval() const;
    void resetBag();
    void refillBag();
    uint8_t nextRandomPiece();
    touchgfx::colortype pieceColor(uint8_t type) const;
    touchgfx::colortype dimPieceColor(uint8_t type) const;
    void playSound(SoundEffect effect);
    void setBuzzer(uint16_t durationMs);
    void updateBuzzer(uint32_t now);
    void applyLedMask(uint8_t effectMask);
    void setSteadyLedMask(uint8_t mask);
    void beginScreenTransition();
    bool updateScreenTransition(uint32_t now);
    void drawScreenTransition(uint32_t now);
    touchgfx::colortype transitionColor() const;
    void loadHighScores();
    void recordFinalScore();
    void saveHighScores();

    void refreshScreen();
    void hideGameArea();
    void drawBoard(uint32_t now);
    void drawFallingPiece();
    void drawPreview(uint8_t slot, uint8_t type);
    void drawLineClearEffects(uint32_t now);
    void drawControls();
    void drawOverlay();
    void drawScreenHitAreas();
    void addHudDigits();
    void addHudGroup(touchgfx::Box* digits, uint8_t digitCount);
    void hideHudDigits();
    void hideHudGroup(touchgfx::Box* digits, uint8_t digitCount);
    void drawDynamicStats();
    void drawHudBack(uint8_t index, int16_t x, int16_t y, uint16_t w, uint16_t h,
                     touchgfx::colortype color, uint8_t alpha);
    void drawHudNumber(touchgfx::Box* digits, uint8_t digitCount, uint32_t value,
                       int16_t x, int16_t y, uint8_t scale, uint8_t spacing,
                       touchgfx::colortype color, bool leadingZeros);
    void drawHudDigit(touchgfx::Box* digitSegments, uint8_t digit,
                      int16_t x, int16_t y, uint8_t scale,
                      touchgfx::colortype color, bool visible);

    GameState state;
    uint8_t board[BoardHeight][BoardWidth];
    uint8_t currentType;
    uint8_t currentRotation;
    int8_t currentX;
    int8_t currentY;
    uint8_t nextType;
    uint8_t holdType;
    uint8_t bag[7];
    uint8_t bagIndex;
    uint8_t lastGeneratedType;
    bool canHoldPiece;
    uint32_t score;
    uint32_t highScore;
    uint16_t totalLines;
    uint8_t level;
    uint32_t rngState;
    uint32_t lastFallTick;
    uint32_t clearStartTick;
    uint32_t clearEndTick;
    uint32_t clearBlinkTick;
    uint32_t buzzerOffTick;
    uint32_t soundNextTick;
    uint32_t transitionStartTick;
    uint8_t clearingRows[4];
    uint8_t clearingCount;
    uint8_t clearSoundLines;
    uint8_t soundStep;
    SoundEffect soundEffect;
    uint8_t steadyLedMask;
    Difficulty selectedDifficulty;
    uint8_t selectedPauseOption;
    bool newRecord;
    bool heldActionActive;
    bool touchAreaHandledPress;
    bool fallbackTouchDown;
    bool dropActionLocked;
    ControlAction heldAction;
    uint32_t lastHeldActionTick;
    uint32_t holdStartTick;
    uint32_t frameworkTouchTick;
    uint32_t hardwareButtonTick[HardwareInputCount];
    uint32_t levelUpTick;
    uint8_t hardwareButtonDownMask;
    uint32_t highScores[HighScoreSlots];
    bool transitionActive;

    touchgfx::Image backgroundImage;
    touchgfx::Box menuButtonBoxes[MenuButtonCount];
    touchgfx::Box popupButtonBoxes[PopupButtonCount];
    touchgfx::Box boardCells[BoardHeight][BoardWidth];
    touchgfx::Box ghostCells[4];
    touchgfx::Box activeCells[4];
    touchgfx::Box clearFlashBox;
    touchgfx::Box clearSparkBoxes[ClearSparkCount];
    touchgfx::Box previewCellBoxes[2][PreviewCells];
    touchgfx::Box hudBackBoxes[HudBackCount];
    touchgfx::Box scoreDigitSegments[ScoreDigitCount][SegmentCount];
    touchgfx::Box highScoreDigitSegments[ScoreDigitCount][SegmentCount];
    touchgfx::Box levelDigitSegments[LevelDigitCount][SegmentCount];
    touchgfx::Box linesDigitSegments[LinesDigitCount][SegmentCount];
    touchgfx::Box rankDigitSegments[HighScoreSlots][ScoreDigitCount][SegmentCount];
    touchgfx::Box transitionDimBox;
    touchgfx::Box transitionWipeBox;
    touchgfx::Box transitionAccentBox;
    touchgfx::BoxTouchButton controlButtons[ACTION_COUNT];
    touchgfx::BoxTouchButton menuButtons[MenuButtonCount];
    touchgfx::BoxTouchButton popupButtons[PopupButtonCount];
    touchgfx::BoxTouchButton boardButtons[3];
    touchgfx::BoxTouchButton holdButton;
    touchgfx::Callback<Screen1View, const touchgfx::AbstractButtonContainer&> hitButtonCallback;
};

#endif // SCREEN1VIEW_HPP
