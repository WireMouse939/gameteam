#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "GameView.h"

#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

namespace {

static_assert(N == 6, "GameView's fixed layout is designed for the agreed 6 x 6 board.");

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

constexpr int kClientWidth = 960;
constexpr int kClientHeight = 700;
constexpr int kMargin = 36;

constexpr int kCellSize = 88;
constexpr int kBoardSize = kCellSize * N;
constexpr int kBoardLeft = kMargin;
constexpr int kBoardTop = 100;
constexpr int kBoardPadding = 14;

constexpr int kPanelLeft = 606;
constexpr int kPanelWidth = kClientWidth - kMargin - kPanelLeft;  // 318
constexpr int kPanelTop = 100;

constexpr int kStatHeight = 104;
constexpr int kStatGap = 12;
constexpr int kStatWidth = (kPanelWidth - kStatGap) / 2;        // 153
constexpr int kMovesStatLeft = kPanelLeft + kStatWidth + kStatGap;

constexpr int kButtonHeight = 44;
constexpr int kActionGap = 10;
constexpr int kActionWidth4 = (kPanelWidth - kActionGap * 3) / 4;  // 72
constexpr int kActionsTop = kPanelTop + kStatHeight + 14;          // 218

constexpr int kRankingTop = kActionsTop + kButtonHeight + 12;      // 274
constexpr int kPlayHeight = 116;
constexpr int kPlayTop = kBoardTop + kBoardSize + kBoardPadding - kPlayHeight;  // 526
constexpr int kRankingHeight = kPlayTop - 12 - kRankingTop;         // 240

constexpr int kTitleLeft = 52;
constexpr int kTitleTop = 16;
constexpr int kTitleWidth = 430;
constexpr int kTitleHeight = 56;

constexpr int kTagWidth = 164;
constexpr int kTagHeight = 32;
constexpr int kTagLeft = kClientWidth - kMargin - kTagWidth;
constexpr int kTagTop = 30;

constexpr int kButtonRadius = 12;
constexpr int kCardRadius = 18;

struct Box {
    int left;
    int top;
    int width;
    int height;
};

constexpr Box kFourButtons[4] = {
    {kPanelLeft, kActionsTop, kActionWidth4, kButtonHeight},
    {kPanelLeft + kActionWidth4 + kActionGap, kActionsTop, kActionWidth4, kButtonHeight},
    {kPanelLeft + (kActionWidth4 + kActionGap) * 2, kActionsTop, kActionWidth4, kButtonHeight},
    {kPanelLeft + (kActionWidth4 + kActionGap) * 3, kActionsTop, kActionWidth4, kButtonHeight}
};

constexpr Box kThreeButtons[3] = {
    {kPanelLeft, kActionsTop, 98, kButtonHeight},
    {kPanelLeft + 110, kActionsTop, 98, kButtonHeight},
    {kPanelLeft + 220, kActionsTop, 98, kButtonHeight}
};

constexpr Box kBoardCard{
    kBoardLeft - kBoardPadding,
    kBoardTop - kBoardPadding,
    kBoardSize + kBoardPadding * 2,
    kBoardSize + kBoardPadding * 2
};

constexpr Box kRankingCard{kPanelLeft, kRankingTop, kPanelWidth, kRankingHeight};
constexpr Box kPlayCard{kPanelLeft, kPlayTop, kPanelWidth, kPlayHeight};

// Start menu.
constexpr Box kMenuPanel{36, 100, 546, 542};
constexpr Box kMenuRankingCard{606, 100, 318, 542};
constexpr Box kDifficultyButtons[3] = {
    {60, 168, 158, 160},
    {230, 168, 158, 160},
    {400, 168, 158, 160}
};
constexpr Box kMenuStartButton{60, 350, 332, 56};
constexpr Box kMenuExitButton{404, 350, 154, 56};
constexpr Box kMenuHelpCard{60, 432, 498, 186};

// Pause and result overlays stay inside the board so the side buttons remain
// uncovered and clickable.
constexpr Box kPauseCard{
    kBoardLeft + (kBoardSize - 320) / 2,
    kBoardTop + (kBoardSize - 164) / 2,
    320, 164
};
constexpr Box kResultCard{
    kBoardLeft + (kBoardSize - 436) / 2,
    kBoardTop + (kBoardSize - 322) / 2,
    436, 322
};
constexpr Box kModalCard{80, 246, 440, 236};
constexpr Box kNoticeOkButton{235, 408, 130, 44};
constexpr Box kConfirmCancelButton{132, 408, 160, 44};
constexpr Box kConfirmYesButton{308, 408, 160, 44};
constexpr Box kReshuffleNotice{
    kBoardLeft + (kBoardSize - 380) / 2,
    kBoardTop + (kBoardSize - 78) / 2,
    380, 78
};

// ---------------------------------------------------------------------------
// Colours
// ---------------------------------------------------------------------------

constexpr COLORREF kBackground = RGB(237, 244, 247);
constexpr COLORREF kCard = RGB(255, 255, 255);
constexpr COLORREF kBorder = RGB(207, 224, 230);
constexpr COLORREF kShadow = RGB(217, 230, 236);
constexpr COLORREF kInk = RGB(23, 54, 74);
constexpr COLORREF kMuted = RGB(95, 122, 136);
constexpr COLORREF kAccent = RGB(18, 150, 137);
constexpr COLORREF kAccentDark = RGB(0, 115, 109);
constexpr COLORREF kAccentSoft = RGB(214, 241, 236);
constexpr COLORREF kDanger = RGB(190, 70, 67);
constexpr COLORREF kDangerSoft = RGB(253, 237, 236);
constexpr COLORREF kDangerBorder = RGB(233, 192, 189);
constexpr COLORREF kButtonShadow = RGB(225, 235, 239);
constexpr COLORREF kBoardBackground = RGB(11, 32, 47);
constexpr COLORREF kTileEven = RGB(22, 54, 74);
constexpr COLORREF kTileOdd = RGB(20, 50, 69);
constexpr COLORREF kEmptyGem = RGB(40, 74, 94);
constexpr COLORREF kSelection = RGB(255, 216, 105);
constexpr COLORREF kSelectionEdge = RGB(72, 52, 15);
constexpr COLORREF kHint = RGB(120, 237, 255);
constexpr COLORREF kHintEdge = RGB(10, 62, 82);
constexpr COLORREF kRowBackground = RGB(244, 249, 250);

struct GemPalette {
    COLORREF base;
    COLORREF light;
    COLORREF dark;
};

constexpr GemPalette kGemPalette[ColorCount + 1] = {
    {RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0)},
    {RGB(232, 74, 95), RGB(255, 151, 165), RGB(142, 24, 52)},
    {RGB(40, 177, 108), RGB(137, 235, 180), RGB(15, 103, 66)},
    {RGB(244, 194, 57), RGB(255, 236, 164), RGB(173, 119, 12)},
    {RGB(153, 89, 226), RGB(209, 174, 251), RGB(85, 36, 153)},
    {RGB(52, 155, 228), RGB(144, 212, 255), RGB(13, 90, 146)}
};

constexpr GemPalette kUnknownGem{RGB(132, 151, 162), RGB(182, 196, 204), RGB(78, 96, 108)};

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------

constexpr wchar_t kWindowClass[] = L"GemMatch3CView";

constexpr wchar_t kTitleText[] =
    L"\u5B9D\u77F3\u6D88\u6D88\u4E50";                                  // title
constexpr wchar_t kTagText[] =
    L"6 \u00D7 6 \u00B7 5 \u8272\u5B9D\u77F3";                        // 6 x 6, five gem colours
constexpr wchar_t kCurrentScoreLabel[] =
    L"\u672C\u5C40\u5F97\u5206";                                      // current game score
constexpr wchar_t kMovesLabel[] =
    L"\u5269\u4F59\u6B65\u6570";                                      // moves remaining
constexpr wchar_t kUndoText[] =
    L"\u64A4\u9500";                                                   // undo
constexpr wchar_t kRestartText[] =
    L"\u91CD\u65B0\u5F00\u59CB";                                      // restart
constexpr wchar_t kQuitText[] =
    L"\u9000\u51FA\u6E38\u620F";                                      // quit
constexpr wchar_t kTipsHeading[] =
    L"\u73A9\u6CD5";                                                   // how to play
constexpr wchar_t kHotkeyText[] =
    L"H \u63D0\u793A \u00B7 M \u5207\u6362\u6A21\u5F0F";              // H hint / M mode
constexpr wchar_t kModeRuleText[] =
    L"M \u5207\u6362\u6A21\u5F0F\u4EC5\u5728\u5F00\u5C40\u672A\u8D70\u6B65\u6216\u5DF2\u7ED3\u675F\u65F6\u6709\u6548";
    // M changes mode only before a move or after the game ends
constexpr wchar_t kRankingTitle[] =
    L"\u6392\u884C\u699C";                                             // leaderboard
constexpr wchar_t kRankingSubtitle[] =
    L"\u5DF2\u4FDD\u5B58\u6210\u7EE9";                                // saved scores
constexpr wchar_t kRankingEmpty[] =
    L"\u6682\u65E0\u6210\u7EE9";                                      // no scores yet
constexpr wchar_t kRankingEmptyHint[] =
    L"\u5B8C\u6210\u5E76\u4FDD\u5B58\u4E00\u5C40\u540E\u663E\u793A\u5728\u8FD9\u91CC";
    // shown here after a finished game is saved
constexpr wchar_t kRankingFooter[] =
    L"\u4EC5\u4FDD\u5B58\u5DF2\u7ED3\u675F\u5BF9\u5C40";              // finished games only
constexpr wchar_t kFooterHint[] =
    L"\u5148\u70B9\u4E00\u9897\u5B9D\u77F3\uFF0C\u518D\u70B9\u5B83\u4E0A\u4E0B\u5DE6\u53F3\u76F8\u90BB\u7684\u5B9D\u77F3";
    // select a gem, then one of its four neighbours
constexpr wchar_t kGameOverTitle[] =
    L"\u6E38\u620F\u7ED3\u675F";                                      // game over
constexpr wchar_t kGameOverSubtitle[] =
    L"\u6B65\u6570\u5DF2\u7528\u5B8C";                                // all moves used
constexpr wchar_t kGameOverScoreLabel[] =
    L"\u672C\u5C40\u5F97\u5206";                                      // final score
constexpr wchar_t kGameOverHint[] =
    L"\u70B9\u51FB\u201C\u91CD\u65B0\u5F00\u59CB\u201D\u518D\u6765\u4E00\u5C40";
    // click Restart to play again

constexpr wchar_t kMenuHeading[] =
    L"\u9009\u62E9\u96BE\u5EA6";                                      // choose difficulty
constexpr wchar_t kDifficultyHard[] =
    L"\u56F0\u96BE";                                                   // hard
constexpr wchar_t kDifficultyNormal[] =
    L"\u666E\u901A";                                                   // normal
constexpr wchar_t kDifficultyEasy[] =
    L"\u7B80\u5355";                                                   // easy
constexpr wchar_t kStepChar[] =
    L"\u6B65";                                                         // step(s)
constexpr wchar_t kSelectedText[] =
    L"\u5DF2\u9009\u62E9";                                            // selected
constexpr wchar_t kClickToSelectText[] =
    L"\u70B9\u51FB\u9009\u62E9";                                      // click to select
constexpr wchar_t kStartText[] =
    L"\u5F00\u59CB\u6E38\u620F";                                      // start game
constexpr wchar_t kPauseText[] =
    L"\u6682\u505C";                                                   // pause
constexpr wchar_t kResumeText[] =
    L"\u7EE7\u7EED";                                                   // resume
constexpr wchar_t kReopenText[] =
    L"\u91CD\u5F00";                                                   // reopen / restart
constexpr wchar_t kBackToMenuText[] =
    L"\u56DE\u83DC\u5355";                                            // back to menu
constexpr wchar_t kExitText[] =
    L"\u9000\u51FA";                                                   // exit
constexpr wchar_t kCancelText[] =
    L"\u53D6\u6D88";                                                   // cancel
constexpr wchar_t kReturnMenuText[] =
    L"\u8FD4\u56DE\u83DC\u5355";                                      // return to menu
constexpr wchar_t kOkText[] =
    L"\u786E\u5B9A";                                                   // OK
constexpr wchar_t kNoticeTitle[] =
    L"\u63D0\u793A";                                                   // notice
constexpr wchar_t kConfirmTitle[] =
    L"\u8BF7\u786E\u8BA4";                                            // please confirm
constexpr wchar_t kConfirmRestartMessage[] =
    L"\u5F53\u524D\u5BF9\u5C40\u5C1A\u672A\u7ED3\u675F\uFF0C\u786E\u5B9A\u8981\u91CD\u65B0\u5F00\u59CB\u5417\uFF1F";
    // the game is not finished; confirm restart
constexpr wchar_t kConfirmBackMessage[] =
    L"\u5F53\u524D\u5BF9\u5C40\u5C1A\u672A\u7ED3\u675F\uFF0C\u786E\u5B9A\u8981\u8FD4\u56DE\u83DC\u5355\u5417\uFF1F";
    // the game is not finished; confirm returning to the menu
constexpr wchar_t kMenuHelpLine1[] =
    L"\u70B9\u51FB\u6216\u62D6\u52A8\u76F8\u90BB\u5B9D\u77F3\u4EA4\u6362";  // click or drag adjacent gems
constexpr wchar_t kMenuHelpLine2[] =
    L"\u8FDE\u7EED 3 \u9897\u540C\u8272\u5B9D\u77F3\u5373\u53EF\u6D88\u9664";  // three-in-a-row clears
constexpr wchar_t kMenuHelpLine3[] =
    L"\u4E09\u6863\u53EA\u6539\u53D8\u6B65\u6570\uFF0C\u89C4\u5219\u76F8\u540C";  // step counts only differ
constexpr wchar_t kPausedTitle[] =
    L"\u5DF2\u6682\u505C";                                            // paused
constexpr wchar_t kPausedLine1[] =
    L"\u7EE7\u7EED\u540E\u6062\u590D\u5F53\u524D\u5BF9\u5C40";        // resume current game
constexpr wchar_t kPausedLine2[] =
    L"\u91CD\u5F00\u6216\u56DE\u83DC\u5355\u524D\u9700\u786E\u8BA4";  // confirm restart/back
constexpr wchar_t kPauseOverlaySubtitle[] =
    L"\u70B9\u51FB\u7EE7\u7EED\u6062\u590D\u6E38\u620F";            // click resume
constexpr wchar_t kResultTipTitle[] =
    L"\u7ED3\u7B97\u63D0\u793A";                                      // result tip
constexpr wchar_t kResultHint[] =
    L"\u64A4\u9500\u53EF\u7EE7\u7EED\uFF0C\u79BB\u5F00\u7ED3\u7B97\u9875\u65F6\u4FDD\u5B58";
    // undo continues; leaving result saves
constexpr wchar_t kStatsRemovedLabel[] =
    L"\u7D2F\u8BA1\u6D88\u9664";                                      // total removed
constexpr wchar_t kStatsChainLabel[] =
    L"\u6700\u5927\u8FDE\u6D88";                                      // max chain
constexpr wchar_t kStatsBestLabel[] =
    L"\u5355\u6B65\u6700\u9AD8";                                      // best single move
constexpr wchar_t kUnitCell[] =
    L"\u683C";                                                         // cells
constexpr wchar_t kUnitRound[] =
    L"\u8F6E";                                                         // rounds
constexpr wchar_t kUnitPoint[] =
    L"\u5206";                                                         // points
constexpr wchar_t kNewRecordText[] =
    L"\u65B0\u7EAA\u5F55";                                            // new record
constexpr wchar_t kHintCountPrefix[] =
    L"\u9884\u8BA1\u9996\u8F6E\u6D88\u9664";                          // expected first-round clears
constexpr wchar_t kRankingUnavailable[] =
    L"\u699C\u5355\u6682\u4E0D\u53EF\u7528";                          // ranking unavailable
constexpr wchar_t kRankingUnavailableHint[] =
    L"\u8BFB\u53D6\u6210\u7EE9\u5931\u8D25\uFF0C\u8BF7\u7A0D\u540E\u91CD\u8BD5";
    // failed to load scores
constexpr wchar_t kReshuffleText[] =
    L"\u6682\u65E0\u53EF\u4EA4\u6362\u7EC4\u5408\uFF0C\u6B63\u5728\u91CD\u65B0\u6392\u5217";
    // no valid moves; reshuffling

// ---------------------------------------------------------------------------
// Window/view state
// ---------------------------------------------------------------------------

enum class ControlId {
    None,
    Undo,
    Restart,
    Quit,
    Pause,
    Resume,
    BackToMenu,
    Start,
    Select20,
    Select30,
    Select40,
    ConfirmCancel,
    ConfirmYes,
    NoticeOk
};

enum class ButtonStyle {
    Primary,
    Secondary,
    Outline,
    Danger
};

struct GameDisplay {
    Board board{};
    int score = 0;
    int movesLeft = InitialMoves;
    int initialMoves = InitialMoves;
    GameStats stats{};
};

struct AnimatedGem {
    int color;
    float centerX;
    float centerY;
    float scale;
};

struct AnimationFrame {
    bool active = false;
    Board board{};
    bool hideGem[N][N]{};
    std::vector<AnimatedGem> overlays;
    bool showRoundInfo = false;
    Box roundBadge{};
    int roundNumber = 0;
    int points = 0;
    bool showReshuffleMessage = false;
};

HWND g_hwnd = nullptr;

HFONT g_fontTitle = nullptr;
HFONT g_fontTag = nullptr;
HFONT g_fontLabel = nullptr;
HFONT g_fontValue = nullptr;
HFONT g_fontValueSmall = nullptr;
HFONT g_fontButton = nullptr;
HFONT g_fontTipTitle = nullptr;
HFONT g_fontTip = nullptr;
HFONT g_fontFooter = nullptr;
HFONT g_fontOverlayTitle = nullptr;
HFONT g_fontOverlaySubtitle = nullptr;
HFONT g_fontOverlayLabel = nullptr;
HFONT g_fontOverlayScore = nullptr;
HFONT g_fontOverlayHint = nullptr;

GameDisplay g_display;
ViewState g_ui;
bool g_hasGame = false;
bool g_hasSelection = false;
Pos g_selected{};
bool g_hasHint = false;
Pos g_hintA{};
Pos g_hintB{};
int g_hintFirstCount = 0;
ControlId g_hover = ControlId::None;
Action g_pendingAction{ActionType::Quit, {}, {}};
bool g_actionReady = false;

bool g_pressActive = false;
Pos g_pressCell{};
POINT g_pressOrigin{};
bool g_dragPreview = false;
Pos g_dragTarget{};
bool g_dragTargetValid = false;

bool g_confirmActive = false;
ActionType g_confirmAction = ActionType::Restart;

bool g_noticeActive = false;
bool g_noticeDismissed = false;
std::wstring g_noticeText;

bool g_animating = false;
bool g_animationAbort = false;
AnimationFrame g_frame;

std::map<int, std::vector<int>> g_rankings;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

bool validPos(const Pos& pos) {
    return pos.row >= 0 && pos.row < N && pos.col >= 0 && pos.col < N;
}

bool inBox(const Box& box, int x, int y) {
    return x >= box.left && x < box.left + box.width &&
           y >= box.top && y < box.top + box.height;
}

bool inBoard(int x, int y) {
    return x >= kBoardLeft && x < kBoardLeft + kBoardSize &&
           y >= kBoardTop && y < kBoardTop + kBoardSize;
}

ControlId menuControlAt(int x, int y) {
    if (inBox(kDifficultyButtons[0], x, y)) return ControlId::Select20;
    if (inBox(kDifficultyButtons[1], x, y)) return ControlId::Select30;
    if (inBox(kDifficultyButtons[2], x, y)) return ControlId::Select40;
    if (inBox(kMenuStartButton, x, y)) return ControlId::Start;
    if (inBox(kMenuExitButton, x, y)) return ControlId::Quit;
    return ControlId::None;
}

ControlId playingControlAt(int x, int y) {
    if (inBox(kFourButtons[0], x, y)) return ControlId::Undo;
    if (inBox(kFourButtons[1], x, y)) return ControlId::Pause;
    if (inBox(kFourButtons[2], x, y)) return ControlId::Restart;
    if (inBox(kFourButtons[3], x, y)) return ControlId::Quit;
    return ControlId::None;
}

ControlId pausedControlAt(int x, int y) {
    if (inBox(kThreeButtons[0], x, y)) return ControlId::Resume;
    if (inBox(kThreeButtons[1], x, y)) return ControlId::Restart;
    if (inBox(kThreeButtons[2], x, y)) return ControlId::BackToMenu;
    return ControlId::None;
}

ControlId resultControlAt(int x, int y) {
    if (inBox(kFourButtons[0], x, y)) return ControlId::Undo;
    if (inBox(kFourButtons[1], x, y)) return ControlId::Restart;
    if (inBox(kFourButtons[2], x, y)) return ControlId::BackToMenu;
    if (inBox(kFourButtons[3], x, y)) return ControlId::Quit;
    return ControlId::None;
}

ControlId controlAt(int x, int y) {
    if (g_noticeActive) {
        if (inBox(kNoticeOkButton, x, y)) return ControlId::NoticeOk;
        return ControlId::None;
    }
    if (g_confirmActive) {
        if (inBox(kConfirmCancelButton, x, y)) return ControlId::ConfirmCancel;
        if (inBox(kConfirmYesButton, x, y)) return ControlId::ConfirmYes;
        return ControlId::None;
    }

    switch (g_ui.screen) {
        case Screen::Menu:
            return menuControlAt(x, y);
        case Screen::Playing:
            return playingControlAt(x, y);
        case Screen::Paused:
            return pausedControlAt(x, y);
        case Screen::Result:
            return resultControlAt(x, y);
    }
    return ControlId::None;
}

Pos cellAtPoint(int x, int y) {
    return Pos{(y - kBoardTop) / kCellSize, (x - kBoardLeft) / kCellSize};
}

struct Viewport {
    int left;
    int top;
    int width;
    int height;
};

// The UI is laid out in a fixed 960 x 700 virtual canvas.  The window may be
// resized; the canvas is scaled uniformly and letterboxed.  Mouse coordinates
// are converted back to the same virtual canvas so drawing and hit testing stay
// aligned at every window size.
Viewport currentViewport(HWND hwnd) {
    RECT client{};
    GetClientRect(hwnd, &client);
    const int clientWidth = client.right - client.left;
    const int clientHeight = client.bottom - client.top;
    if (clientWidth <= 0 || clientHeight <= 0) {
        return Viewport{0, 0, 0, 0};
    }

    const double scale = std::min(
        static_cast<double>(clientWidth) / kClientWidth,
        static_cast<double>(clientHeight) / kClientHeight);
    const int drawWidth = std::max(1, static_cast<int>(std::lround(kClientWidth * scale)));
    const int drawHeight = std::max(1, static_cast<int>(std::lround(kClientHeight * scale)));
    return Viewport{
        (clientWidth - drawWidth) / 2,
        (clientHeight - drawHeight) / 2,
        drawWidth,
        drawHeight
    };
}

bool clientToVirtual(HWND hwnd, int clientX, int clientY, int& virtualX, int& virtualY) {
    const Viewport viewport = currentViewport(hwnd);
    if (viewport.width <= 0 || viewport.height <= 0) return false;
    if (clientX < viewport.left || clientY < viewport.top ||
        clientX >= viewport.left + viewport.width ||
        clientY >= viewport.top + viewport.height) {
        return false;
    }

    virtualX = (clientX - viewport.left) * kClientWidth / viewport.width;
    virtualY = (clientY - viewport.top) * kClientHeight / viewport.height;
    if (virtualX < 0) virtualX = 0;
    if (virtualY < 0) virtualY = 0;
    if (virtualX >= kClientWidth) virtualX = kClientWidth - 1;
    if (virtualY >= kClientHeight) virtualY = kClientHeight - 1;
    return true;
}

int clampChannel(int value) {
    if (value < 0) return 0;
    if (value > 255) return 255;
    return value;
}

COLORREF blend(COLORREF from, COLORREF to, int percentTo) {
    const int r = clampChannel(GetRValue(from) + (GetRValue(to) - GetRValue(from)) * percentTo / 100);
    const int g = clampChannel(GetGValue(from) + (GetGValue(to) - GetGValue(from)) * percentTo / 100);
    const int b = clampChannel(GetBValue(from) + (GetBValue(to) - GetBValue(from)) * percentTo / 100);
    return RGB(r, g, b);
}

COLORREF lighten(COLORREF color, int percent) {
    return blend(color, RGB(255, 255, 255), percent);
}

HFONT makeFont(int pixelHeight, int weight) {
    return CreateFontW(
        -pixelHeight, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        L"Microsoft YaHei UI"
    );
}

void destroyFonts() {
    HFONT* fonts[] = {
        &g_fontTitle, &g_fontTag, &g_fontLabel, &g_fontValue,
        &g_fontValueSmall, &g_fontButton, &g_fontTipTitle, &g_fontTip,
        &g_fontFooter, &g_fontOverlayTitle, &g_fontOverlaySubtitle,
        &g_fontOverlayLabel, &g_fontOverlayScore, &g_fontOverlayHint
    };
    for (HFONT* font : fonts) {
        if (*font != nullptr) {
            DeleteObject(*font);
            *font = nullptr;
        }
    }
}

bool allFontsReady() {
    return g_fontTitle != nullptr &&
           g_fontTag != nullptr &&
           g_fontLabel != nullptr &&
           g_fontValue != nullptr &&
           g_fontValueSmall != nullptr &&
           g_fontButton != nullptr &&
           g_fontTipTitle != nullptr &&
           g_fontTip != nullptr &&
           g_fontFooter != nullptr &&
           g_fontOverlayTitle != nullptr &&
           g_fontOverlaySubtitle != nullptr &&
           g_fontOverlayLabel != nullptr &&
           g_fontOverlayScore != nullptr &&
           g_fontOverlayHint != nullptr;
}

bool createFonts() {
    g_fontTitle = makeFont(34, FW_BOLD);
    g_fontTag = makeFont(14, FW_NORMAL);
    g_fontLabel = makeFont(14, FW_NORMAL);
    g_fontValue = makeFont(38, FW_BOLD);
    g_fontValueSmall = makeFont(30, FW_BOLD);
    g_fontButton = makeFont(17, FW_BOLD);
    g_fontTipTitle = makeFont(17, FW_BOLD);
    g_fontTip = makeFont(14, FW_NORMAL);
    g_fontFooter = makeFont(13, FW_NORMAL);
    g_fontOverlayTitle = makeFont(27, FW_BOLD);
    g_fontOverlaySubtitle = makeFont(15, FW_NORMAL);
    g_fontOverlayLabel = makeFont(14, FW_NORMAL);
    g_fontOverlayScore = makeFont(40, FW_BOLD);
    g_fontOverlayHint = makeFont(14, FW_NORMAL);

    if (!allFontsReady()) {
        destroyFonts();
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// GDI drawing helpers
// ---------------------------------------------------------------------------

void fillSolidRect(HDC dc, const Box& box, COLORREF color) {
    RECT rect{box.left, box.top, box.left + box.width, box.top + box.height};
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
}

void fillRoundRect(HDC dc, const Box& box, int radius, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    RoundRect(dc, box.left, box.top, box.left + box.width, box.top + box.height,
              radius * 2, radius * 2);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(brush);
}

void strokeRoundRect(HDC dc, const Box& box, int radius, COLORREF color, int width) {
    HPEN pen = CreatePen(PS_SOLID, width, color);
    if (pen == nullptr) return;
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    RoundRect(dc, box.left, box.top, box.left + box.width, box.top + box.height,
              radius * 2, radius * 2);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void paintEllipse(HDC dc, const Box& box, COLORREF fill, COLORREF outline, int outlineWidth) {
    if (box.width <= 0 || box.height <= 0) return;
    HBRUSH brush = CreateSolidBrush(fill);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HPEN pen = nullptr;
    HGDIOBJ oldPen = nullptr;
    if (outlineWidth > 0) {
        pen = CreatePen(PS_SOLID, outlineWidth, outline);
        oldPen = SelectObject(dc, pen);
    } else {
        oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    }
    Ellipse(dc, box.left, box.top, box.left + box.width, box.top + box.height);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    if (pen != nullptr) DeleteObject(pen);
    DeleteObject(brush);
}

void paintPolygon(HDC dc, const POINT* points, int count, COLORREF fill,
                  COLORREF outline, int outlineWidth) {
    HBRUSH brush = CreateSolidBrush(fill);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HPEN pen = nullptr;
    HGDIOBJ oldPen = nullptr;
    if (outlineWidth > 0) {
        pen = CreatePen(PS_SOLID, outlineWidth, outline);
        oldPen = SelectObject(dc, pen);
    } else {
        oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    }
    Polygon(dc, points, count);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    if (pen != nullptr) DeleteObject(pen);
    DeleteObject(brush);
}

void drawTextLine(HDC dc, LPCWSTR text, const Box& box, HFONT font,
                  COLORREF color, UINT alignment) {
    if (font == nullptr || text == nullptr) return;
    RECT rect{box.left, box.top, box.left + box.width, box.top + box.height};
    HGDIOBJ oldFont = SelectObject(dc, font);
    const int oldMode = SetBkMode(dc, TRANSPARENT);
    const COLORREF oldColor = SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &rect, alignment | DT_SINGLELINE | DT_NOPREFIX);
    SetTextColor(dc, oldColor);
    SetBkMode(dc, oldMode);
    SelectObject(dc, oldFont);
}

void drawTextLine(HDC dc, const std::wstring& text, const Box& box, HFONT font,
                  COLORREF color, UINT alignment) {
    drawTextLine(dc, text.c_str(), box, font, color, alignment);
}

// Character-wrapped, vertically centred text for modal messages.  GDI's
// DT_WORDBREAK is not consistent for Chinese text across fonts, so this wraps
// by measuring characters itself.
void drawTextWrapped(HDC dc, const std::wstring& text, const Box& box, HFONT font,
                     COLORREF color) {
    if (font == nullptr || box.width <= 0 || box.height <= 0) return;

    HGDIOBJ oldFont = SelectObject(dc, font);
    const int oldMode = SetBkMode(dc, TRANSPARENT);
    const COLORREF oldColor = SetTextColor(dc, color);

    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    const int lineHeight = metrics.tmHeight + 4;

    std::vector<std::wstring> lines;
    std::wstring current;
    for (const wchar_t ch : text) {
        if (ch == L'\r') continue;
        if (ch == L'\n') {
            lines.push_back(current);
            current.clear();
            continue;
        }

        std::wstring candidate = current;
        candidate.push_back(ch);
        SIZE size{};
        GetTextExtentPoint32W(dc, candidate.c_str(), static_cast<int>(candidate.size()), &size);
        if (size.cx > box.width && !current.empty()) {
            lines.push_back(current);
            current.clear();
            if (ch == L' ') continue;
        }
        current.push_back(ch);
    }
    lines.push_back(current);

    int totalHeight = 0;
    if (!lines.empty()) {
        totalHeight = static_cast<int>(lines.size()) * lineHeight - 4;
    }
    int y = box.top + (box.height - totalHeight) / 2;
    if (y < box.top) y = box.top;

    for (const std::wstring& line : lines) {
        SIZE size{};
        GetTextExtentPoint32W(dc, line.c_str(), static_cast<int>(line.size()), &size);
        const int x = box.left + (box.width - size.cx) / 2;
        TextOutW(dc, x, y, line.c_str(), static_cast<int>(line.size()));
        y += lineHeight;
    }

    SetTextColor(dc, oldColor);
    SetBkMode(dc, oldMode);
    SelectObject(dc, oldFont);
}

// ---------------------------------------------------------------------------
// Game artwork
// ---------------------------------------------------------------------------

void drawGem(HDC dc, const Box& cell, int color) {
    if (color <= 0) {
        Box marker{cell.left + cell.width / 2 - 3,
                   cell.top + cell.height / 2 - 3, 6, 6};
        paintEllipse(dc, marker, kEmptyGem, kEmptyGem, 0);
        return;
    }

    const GemPalette& palette =
        (color >= 1 && color <= ColorCount) ? kGemPalette[color] : kUnknownGem;

    const int width = cell.width;
    const int height = cell.height;
    const int centerX = cell.left + width / 2;
    const int centerY = cell.top + height / 2;
    auto sx = [width](int value) { return width * value / 88; };
    auto sy = [height](int value) { return height * value / 88; };
    auto drawGlint = [dc](const Box& glint) {
        if (glint.width > 0 && glint.height > 0) {
            paintEllipse(dc, glint, RGB(255, 255, 255), RGB(255, 255, 255), 0);
        }
    };

    switch (color) {
        case 1: {
            // Red: a faceted diamond.
            POINT outer[4] = {
                {centerX, cell.top + sy(10)},
                {cell.left + width - sx(10), centerY},
                {centerX, cell.top + height - sy(10)},
                {cell.left + sx(10), centerY}
            };
            POINT inner[4] = {
                {centerX, cell.top + sy(27)},
                {cell.left + width - sx(27), centerY},
                {centerX, cell.top + height - sy(27)},
                {cell.left + sx(27), centerY}
            };
            paintPolygon(dc, outer, 4, palette.base, palette.dark, 2);
            paintPolygon(dc, inner, 4, palette.light, palette.light, 0);
            drawGlint(Box{centerX - sx(10), cell.top + sy(33), sx(9), sy(4)});
            break;
        }
        case 2: {
            // Green: a round gem with a soft highlight.
            Box outer{cell.left + sx(11), cell.top + sy(11),
                      width - sx(11) * 2, height - sy(11) * 2};
            paintEllipse(dc, outer, palette.base, palette.dark, 2);
            paintEllipse(dc,
                         Box{outer.left + outer.width * 10 / 66,
                             outer.top + outer.height * 9 / 66,
                             outer.width * 55 / 100,
                             outer.height * 36 / 100},
                         palette.light, palette.light, 0);
            drawGlint(Box{outer.left + outer.width * 15 / 66,
                          outer.top + outer.height * 12 / 66,
                          outer.width * 11 / 66,
                          outer.height * 4 / 66});
            break;
        }
        case 3: {
            // Yellow: a faceted triangle.
            POINT outer[3] = {
                {centerX, cell.top + sy(11)},
                {cell.left + width - sx(11), cell.top + height - sy(11)},
                {cell.left + sx(11), cell.top + height - sy(11)}
            };
            POINT inner[3] = {
                {centerX, cell.top + sy(30)},
                {cell.left + width - sx(26), cell.top + height - sy(21)},
                {cell.left + sx(26), cell.top + height - sy(21)}
            };
            paintPolygon(dc, outer, 3, palette.base, palette.dark, 2);
            paintPolygon(dc, inner, 3, palette.light, palette.light, 0);
            drawGlint(Box{centerX - sx(12), cell.top + sy(45), sx(10), sy(4)});
            break;
        }
        case 4: {
            // Purple: a rounded square.
            Box outer{cell.left + sx(12), cell.top + sy(12),
                      width - sx(12) * 2, height - sy(12) * 2};
            const int outerRadius = std::max(1, outer.width * 15 / 64);
            fillRoundRect(dc, outer, outerRadius, palette.base);
            strokeRoundRect(dc, outer, outerRadius, palette.dark, 2);
            Box inner{outer.left + outer.width * 10 / 64,
                      outer.top + outer.height * 9 / 64,
                      outer.width / 2, outer.height / 2};
            const int innerRadius = std::max(1, inner.width * 8 / 32);
            fillRoundRect(dc, inner, innerRadius, palette.light);
            drawGlint(Box{inner.left + inner.width * 7 / 32,
                          inner.top + inner.height * 6 / 32,
                          inner.width * 10 / 32,
                          inner.height * 4 / 32});
            break;
        }
        case 5: {
            // Blue: a flat-topped hexagon.
            POINT outer[6] = {
                {cell.left + sx(28), cell.top + sy(11)},
                {cell.left + width - sx(28), cell.top + sy(11)},
                {cell.left + width - sx(11), centerY},
                {cell.left + width - sx(28), cell.top + height - sy(11)},
                {cell.left + sx(28), cell.top + height - sy(11)},
                {cell.left + sx(11), centerY}
            };
            POINT inner[6] = {
                {cell.left + sx(35), cell.top + sy(27)},
                {cell.left + width - sx(35), cell.top + sy(27)},
                {cell.left + width - sx(22), centerY},
                {cell.left + width - sx(35), cell.top + height - sy(27)},
                {cell.left + sx(35), cell.top + height - sy(27)},
                {cell.left + sx(22), centerY}
            };
            paintPolygon(dc, outer, 6, palette.base, palette.dark, 2);
            paintPolygon(dc, inner, 6, palette.light, palette.light, 0);
            drawGlint(Box{centerX - sx(12), cell.top + sy(34), sx(9), sy(4)});
            break;
        }
        default: {
            // Defensive fallback for an unexpected colour value.
            Box outer{cell.left + sx(11), cell.top + sy(11),
                      width - sx(11) * 2, height - sy(11) * 2};
            paintEllipse(dc, outer, palette.base, palette.dark, 2);
            break;
        }
    }
}

void drawCellRing(HDC dc, int row, int col, COLORREF edge, COLORREF mainColor) {
    const int left = kBoardLeft + col * kCellSize;
    const int top = kBoardTop + row * kCellSize;
    Box ring{left + 2, top + 2, kCellSize - 4, kCellSize - 4};
    strokeRoundRect(dc, ring, 17, edge, 6);
    Box innerRing{left + 4, top + 4, kCellSize - 8, kCellSize - 8};
    strokeRoundRect(dc, innerRing, 15, mainColor, 3);
}

void drawHint(HDC dc) {
    if (!g_hasHint) return;
    if (validPos(g_hintA)) drawCellRing(dc, g_hintA.row, g_hintA.col, kHintEdge, kHint);
    if (validPos(g_hintB)) drawCellRing(dc, g_hintB.row, g_hintB.col, kHintEdge, kHint);
}

void drawSelection(HDC dc) {
    if (!g_hasSelection || !validPos(g_selected)) return;
    drawCellRing(dc, g_selected.row, g_selected.col, kSelectionEdge, kSelection);
}

void drawRoundBadge(HDC dc) {
    if (!g_frame.active || !g_frame.showRoundInfo) return;
    const Box& badge = g_frame.roundBadge;
    if (badge.width <= 0 || badge.height <= 0) return;

    fillRoundRect(dc,
                  Box{badge.left + 2, badge.top + 3, badge.width, badge.height},
                  14, RGB(132, 170, 180));
    fillRoundRect(dc, badge, 14, kAccent);
    strokeRoundRect(dc, badge, 14, kAccentDark, 1);

    const std::wstring text =
        L"\u7B2C " + std::to_wstring(g_frame.roundNumber) +
        L" \u8F6E +" + std::to_wstring(g_frame.points) + L" \u5206";
    drawTextLine(dc, text, badge, g_fontTipTitle, RGB(255, 255, 255),
                 DT_CENTER | DT_VCENTER);
}

void drawReshuffleNotice(HDC dc) {
    if (!g_frame.active || !g_frame.showReshuffleMessage) return;

    fillRoundRect(dc,
                  Box{kReshuffleNotice.left + 4, kReshuffleNotice.top + 6,
                      kReshuffleNotice.width, kReshuffleNotice.height},
                  18, RGB(160, 182, 191));
    fillRoundRect(dc, kReshuffleNotice, 18, kCard);
    strokeRoundRect(dc, kReshuffleNotice, 18, kAccent, 2);
    drawTextLine(dc, kReshuffleText,
                 Box{kReshuffleNotice.left + 14, kReshuffleNotice.top + 16,
                     kReshuffleNotice.width - 28, 46},
                 g_fontTipTitle, kInk, DT_CENTER | DT_VCENTER);
}

void drawPauseOverlay(HDC dc) {
    fillRoundRect(dc,
                  Box{kPauseCard.left + 4, kPauseCard.top + 6,
                      kPauseCard.width, kPauseCard.height},
                  22, RGB(164, 184, 192));
    fillRoundRect(dc, kPauseCard, 22, kCard);
    strokeRoundRect(dc, kPauseCard, 22, kAccent, 2);

    drawTextLine(dc, kPausedTitle,
                 Box{kPauseCard.left + 20, kPauseCard.top + 22,
                     kPauseCard.width - 40, 38},
                 g_fontOverlayTitle, kInk, DT_CENTER | DT_VCENTER);
    drawTextLine(dc, kPauseOverlaySubtitle,
                 Box{kPauseCard.left + 20, kPauseCard.top + 70,
                     kPauseCard.width - 40, 24},
                 g_fontOverlaySubtitle, kMuted, DT_CENTER | DT_VCENTER);
}

void drawResultOverlay(HDC dc) {
    fillRoundRect(dc,
                  Box{kResultCard.left + 5, kResultCard.top + 7,
                      kResultCard.width, kResultCard.height},
                  22, RGB(160, 182, 191));
    fillRoundRect(dc, kResultCard, 22, kCard);
    strokeRoundRect(dc, kResultCard, 22, kAccent, 2);

    const int left = kResultCard.left;
    const int top = kResultCard.top;
    const int width = kResultCard.width;

    drawTextLine(dc, kGameOverTitle,
                 Box{left + 20, top + 20, width - 40, 36},
                 g_fontOverlayTitle, kInk, DT_CENTER | DT_VCENTER);
    drawTextLine(dc, kGameOverSubtitle,
                 Box{left + 20, top + 58, width - 40, 22},
                 g_fontOverlaySubtitle, kMuted, DT_CENTER | DT_VCENTER);

    if (g_ui.newRecord) {
        Box badge{left + width - 20 - 86, top + 20, 86, 28};
        fillRoundRect(dc, badge, 14, kSelection);
        strokeRoundRect(dc, badge, 14, kSelectionEdge, 1);
        drawTextLine(dc, kNewRecordText, badge, g_fontTip, kSelectionEdge,
                     DT_CENTER | DT_VCENTER);
    }

    fillSolidRect(dc, Box{left + 42, top + 90, width - 84, 1}, kBorder);
    drawTextLine(dc, kGameOverScoreLabel,
                 Box{left + 20, top + 104, width - 40, 20},
                 g_fontOverlayLabel, kMuted, DT_CENTER | DT_VCENTER);
    drawTextLine(dc, std::to_wstring(g_display.score),
                 Box{left + 20, top + 122, width - 40, 56},
                 g_fontOverlayScore, kAccentDark, DT_CENTER | DT_VCENTER);

    const struct StatDef {
        LPCWSTR label;
        int value;
        LPCWSTR unit;
    } stats[3] = {
        {kStatsRemovedLabel, g_display.stats.totalRemoved, kUnitCell},
        {kStatsChainLabel, g_display.stats.maxChain, kUnitRound},
        {kStatsBestLabel, g_display.stats.bestMove, kUnitPoint}
    };

    const int innerLeft = left + 20;
    const int innerWidth = width - 40;
    const int gap = 10;
    const int statWidth = (innerWidth - gap * 2) / 3;
    const int statTop = top + 194;
    for (int index = 0; index < 3; ++index) {
        Box statBox{innerLeft + index * (statWidth + gap), statTop, statWidth, 88};
        fillRoundRect(dc, statBox, 14, kRowBackground);
        strokeRoundRect(dc, statBox, 14, kBorder, 1);
        drawTextLine(dc, stats[index].label,
                     Box{statBox.left + 4, statBox.top + 10, statBox.width - 8, 20},
                     g_fontFooter, kMuted, DT_CENTER | DT_VCENTER);
        const std::wstring value =
            std::to_wstring(stats[index].value) + L" " + stats[index].unit;
        const HFONT valueFont =
            value.size() > 5 ? g_fontTipTitle : g_fontValueSmall;
        drawTextLine(dc, value,
                     Box{statBox.left + 4, statBox.top + 34, statBox.width - 8, 42},
                     valueFont, kInk, DT_CENTER | DT_VCENTER);
    }
}

void drawBoard(HDC dc) {
    fillRoundRect(dc,
                  Box{kBoardCard.left + 4, kBoardCard.top + 6,
                      kBoardCard.width, kBoardCard.height},
                  22, kShadow);
    fillRoundRect(dc, kBoardCard, 22, kCard);
    strokeRoundRect(dc, kBoardCard, 22, kBorder, 1);

    Box boardArea{kBoardLeft, kBoardTop, kBoardSize, kBoardSize};
    fillRoundRect(dc, boardArea, 14, kBoardBackground);

    const Board displayedBoard = g_frame.active ? g_frame.board : g_display.board;

    for (int row = 0; row < N; ++row) {
        for (int col = 0; col < N; ++col) {
            const int left = kBoardLeft + col * kCellSize;
            const int top = kBoardTop + row * kCellSize;
            Box cell{left, top, kCellSize, kCellSize};
            Box tile{left + 4, top + 4, kCellSize - 8, kCellSize - 8};
            const COLORREF tileColor = ((row + col) % 2 == 0) ? kTileEven : kTileOdd;
            fillRoundRect(dc, tile, 14, tileColor);

            const bool hidden = g_frame.active && g_frame.hideGem[row][col];
            if (!hidden) {
                drawGem(dc, cell, displayedBoard[row][col]);
            }
        }
    }

    if (g_frame.active) {
        const int saved = SaveDC(dc);
        IntersectClipRect(dc, kBoardLeft, kBoardTop,
                          kBoardLeft + kBoardSize, kBoardTop + kBoardSize);
        for (const AnimatedGem& gem : g_frame.overlays) {
            if (gem.color <= 0 || gem.scale <= 0.0f) continue;
            const int size = static_cast<int>(std::lround(kCellSize * gem.scale));
            if (size < 4) continue;
            Box cell{
                static_cast<int>(std::lround(gem.centerX)) - size / 2,
                static_cast<int>(std::lround(gem.centerY)) - size / 2,
                size,
                size
            };
            drawGem(dc, cell, gem.color);
        }
        RestoreDC(dc, saved);
    } else if (g_ui.screen == Screen::Playing) {
        drawHint(dc);
        if (g_pressActive && g_dragPreview) {
            if (validPos(g_pressCell)) {
                drawCellRing(dc, g_pressCell.row, g_pressCell.col,
                             kSelectionEdge, kSelection);
            }
            if (g_dragTargetValid && validPos(g_dragTarget)) {
                drawCellRing(dc, g_dragTarget.row, g_dragTarget.col,
                             kSelectionEdge, kSelection);
            }
        } else {
            drawSelection(dc);
        }
    }

    drawRoundBadge(dc);
    drawReshuffleNotice(dc);
}

void drawStatCard(HDC dc, const Box& card, LPCWSTR label,
                  const std::wstring& value, COLORREF valueColor) {
    fillRoundRect(dc,
                  Box{card.left + 3, card.top + 4, card.width, card.height},
                  kCardRadius, kShadow);
    fillRoundRect(dc, card, kCardRadius, kCard);
    strokeRoundRect(dc, card, kCardRadius, kBorder, 1);

    drawTextLine(dc, label,
                 Box{card.left + 18, card.top + 15, card.width - 36, 22},
                 g_fontLabel, kMuted, DT_LEFT | DT_VCENTER);
    HFONT valueFont = g_fontValue;
    if (value.size() > 6) {
        valueFont = g_fontButton;
    } else if (value.size() > 5) {
        valueFont = g_fontValueSmall;
    }
    drawTextLine(dc, value,
                 Box{card.left + 16, card.top + 40, card.width - 32, 58},
                 valueFont, valueColor, DT_LEFT | DT_VCENTER);
}

void drawButton(HDC dc, const Box& box, LPCWSTR label, ControlId id, ButtonStyle style) {
    const bool hovered = (g_hover == id);

    COLORREF fill = kAccent;
    COLORREF border = kAccent;
    COLORREF text = RGB(255, 255, 255);

    switch (style) {
        case ButtonStyle::Primary:
            fill = hovered ? lighten(kAccent, 11) : kAccent;
            border = hovered ? lighten(kAccent, 22) : kAccent;
            text = RGB(255, 255, 255);
            break;
        case ButtonStyle::Secondary:
            fill = hovered ? lighten(kAccentSoft, 38) : kAccentSoft;
            border = hovered ? kAccent : blend(kAccentSoft, kAccent, 42);
            text = kAccentDark;
            break;
        case ButtonStyle::Outline:
            fill = hovered ? kRowBackground : kCard;
            border = hovered ? kAccent : kBorder;
            text = kInk;
            break;
        case ButtonStyle::Danger:
            fill = hovered ? kDangerSoft : kCard;
            border = hovered ? blend(kDangerBorder, kDanger, 35) : kDangerBorder;
            text = kDanger;
            break;
    }

    fillRoundRect(dc, Box{box.left + 2, box.top + 4, box.width, box.height},
                  kButtonRadius, kButtonShadow);
    fillRoundRect(dc, box, kButtonRadius, fill);
    strokeRoundRect(dc, box, kButtonRadius, border, 1);
    drawTextLine(dc, label, box, g_fontButton, text, DT_CENTER | DT_VCENTER);
}

void drawRankingPanel(HDC dc, const Box& card, int mode, bool available,
                      bool spacious) {
    fillRoundRect(dc,
                  Box{card.left + 4, card.top + (spacious ? 6 : 5),
                      card.width, card.height},
                  kCardRadius, kShadow);
    fillRoundRect(dc, card, kCardRadius, kCard);
    strokeRoundRect(dc, card, kCardRadius, kBorder, 1);

    const int left = card.left;
    const int top = card.top;
    const int width = card.width;

    const HFONT titleFont = spacious ? g_fontOverlayTitle : g_fontTipTitle;
    const HFONT subtitleFont = spacious ? g_fontTag : g_fontFooter;
    const HFONT emptyFont = spacious ? g_fontOverlayTitle : g_fontTipTitle;
    const HFONT hintFont = spacious ? g_fontTag : g_fontFooter;
    const HFONT scoreFont = spacious ? g_fontValueSmall : g_fontButton;
    const HFONT rankFont = spacious ? g_fontTipTitle : g_fontLabel;

    const int titleTop = spacious ? 22 : 11;
    const int titleHeight = spacious ? 36 : 28;
    const int subtitleTop = spacious ? 30 : 15;
    const int subtitleHeight = spacious ? 24 : 22;
    const int dividerTop = spacious ? 68 : 46;
    const int footerTop = spacious ? card.height - 34 : 214;

    drawTextLine(dc, kRankingTitle,
                 Box{left + 18, top + titleTop, 160, titleHeight},
                 titleFont, kAccentDark, DT_LEFT | DT_VCENTER);

    std::wstring subtitle = kRankingSubtitle;
    subtitle += L" \u00B7 ";
    subtitle += std::to_wstring(mode);
    subtitle += L" ";
    subtitle += kStepChar;
    drawTextLine(dc, subtitle,
                 Box{left + width - 18 - 180, top + subtitleTop, 180, subtitleHeight},
                 subtitleFont, kMuted, DT_RIGHT | DT_VCENTER);
    fillSolidRect(dc, Box{left + 18, top + dividerTop, width - 36, 1}, kBorder);

    int count = 0;
    const std::vector<int>* scores = nullptr;
    if (available) {
        const auto found = g_rankings.find(mode);
        if (found != g_rankings.end()) {
            scores = &found->second;
            count = static_cast<int>(scores->size());
            if (count > 5) count = 5;
        }
    }

    if (!available || count == 0) {
        const LPCWSTR title = available ? kRankingEmpty : kRankingUnavailable;
        const LPCWSTR hint = available ? kRankingEmptyHint : kRankingUnavailableHint;
        const int titleY = top + (spacious ? 220 : 84);
        const int hintY = top + (spacious ? 268 : 118);
        drawTextLine(dc, title,
                     Box{left + 18, titleY, width - 36, spacious ? 40 : 30},
                     emptyFont, kMuted, DT_CENTER | DT_VCENTER);
        drawTextLine(dc, hint,
                     Box{left + 18, hintY, width - 36, spacious ? 26 : 22},
                     hintFont, kMuted, DT_CENTER | DT_VCENTER);
    } else {
        const int rowStart = spacious ? 104 : 54;
        const int rowStep = spacious ? 76 : 30;
        const int rowHeight = spacious ? 64 : 28;
        const int rowInset = spacious ? 18 : 14;
        const int rowRadius = spacious ? 14 : 9;
        const int badgeSize = spacious ? 34 : 22;
        const int badgeLeft = spacious ? 32 : 24;
        const int scoreBoxWidth = spacious ? 180 : 150;

        for (int index = 0; index < count; ++index) {
            const int rowTop = top + rowStart + index * rowStep;
            Box row{left + rowInset, rowTop, width - rowInset * 2, rowHeight};
            const COLORREF rowColor =
                index == 0 ? kAccentSoft :
                (index % 2 == 0 ? kRowBackground : kCard);
            fillRoundRect(dc, row, rowRadius, rowColor);

            Box rankBadge{
                left + badgeLeft,
                rowTop + (rowHeight - badgeSize) / 2,
                badgeSize, badgeSize
            };
            fillRoundRect(dc, rankBadge, badgeSize / 2,
                          index == 0 ? kAccent : kAccentSoft);
            drawTextLine(dc, std::to_wstring(index + 1), rankBadge,
                         rankFont,
                         index == 0 ? RGB(255, 255, 255) : kAccentDark,
                         DT_CENTER | DT_VCENTER);

            drawTextLine(dc, std::to_wstring((*scores)[index]),
                         Box{left + width - 18 - scoreBoxWidth, rowTop,
                             scoreBoxWidth, rowHeight},
                         scoreFont, kInk, DT_RIGHT | DT_VCENTER);
        }
    }

    drawTextLine(dc, kRankingFooter,
                 Box{left + 18, top + footerTop, width - 36, spacious ? 22 : 20},
                 g_fontFooter, kMuted, DT_CENTER | DT_VCENTER);
}

void drawSideCard(HDC dc) {
    fillRoundRect(dc,
                  Box{kPlayCard.left + 3, kPlayCard.top + 5,
                      kPlayCard.width, kPlayCard.height},
                  kCardRadius, kShadow);
    fillRoundRect(dc, kPlayCard, kCardRadius, kCard);
    strokeRoundRect(dc, kPlayCard, kCardRadius, kBorder, 1);

    fillRoundRect(dc, Box{kPlayCard.left + 20, kPlayCard.top + 14, 4, 18},
                  2, kAccent);

    const int left = kPlayCard.left;
    const int top = kPlayCard.top;

    switch (g_ui.screen) {
        case Screen::Playing: {
            drawTextLine(dc, kTipsHeading,
                         Box{left + 32, top + 10, kPlayCard.width - 52, 24},
                         g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);
            const std::wstring modeText =
                L"\u5F53\u524D " + std::to_wstring(g_display.initialMoves) + L" \u6B65\u6A21\u5F0F";
            drawTextLine(dc, modeText,
                         Box{left + 20, top + 35, kPlayCard.width - 40, 26},
                         g_fontTipTitle, kInk, DT_LEFT | DT_VCENTER);
            drawTextLine(dc, kHotkeyText,
                         Box{left + 20, top + 61, kPlayCard.width - 40, 20},
                         g_fontTip, kMuted, DT_LEFT | DT_VCENTER);
            drawTextLine(dc, kModeRuleText,
                         Box{left + 20, top + 83, kPlayCard.width - 40, 20},
                         g_fontFooter, kMuted, DT_LEFT | DT_VCENTER);
            break;
        }
        case Screen::Paused:
            drawTextLine(dc, kPausedTitle,
                         Box{left + 32, top + 10, kPlayCard.width - 52, 24},
                         g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);
            drawTextLine(dc, kPausedLine1,
                         Box{left + 20, top + 38, kPlayCard.width - 40, 24},
                         g_fontTip, kInk, DT_LEFT | DT_VCENTER);
            drawTextLine(dc, kPausedLine2,
                         Box{left + 20, top + 64, kPlayCard.width - 40, 22},
                         g_fontFooter, kMuted, DT_LEFT | DT_VCENTER);
            break;
        case Screen::Result:
            drawTextLine(dc, kResultTipTitle,
                         Box{left + 32, top + 10, kPlayCard.width - 52, 24},
                         g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);
            drawTextLine(dc, kResultHint,
                         Box{left + 20, top + 40, kPlayCard.width - 40, 24},
                         g_fontTip, kInk, DT_LEFT | DT_VCENTER);
            break;
        case Screen::Menu:
            break;
    }
}

void drawHeader(HDC dc) {
    fillRoundRect(dc, Box{kMargin, 33, 6, 29}, 3, kAccent);
    drawTextLine(dc, kTitleText,
                 Box{kTitleLeft, kTitleTop, kTitleWidth, kTitleHeight},
                 g_fontTitle, kInk, DT_LEFT | DT_VCENTER);
    fillRoundRect(dc, Box{kTagLeft, kTagTop, kTagWidth, kTagHeight},
                  kTagHeight / 2, kAccentSoft);
    drawTextLine(dc, kTagText,
                 Box{kTagLeft, kTagTop, kTagWidth, kTagHeight},
                 g_fontTag, kAccentDark, DT_CENTER | DT_VCENTER);
}

void drawActionButtons(HDC dc) {
    switch (g_ui.screen) {
        case Screen::Playing:
            drawButton(dc, kFourButtons[0], kUndoText, ControlId::Undo,
                       ButtonStyle::Primary);
            drawButton(dc, kFourButtons[1], kPauseText, ControlId::Pause,
                       ButtonStyle::Secondary);
            drawButton(dc, kFourButtons[2], kReopenText, ControlId::Restart,
                       ButtonStyle::Secondary);
            drawButton(dc, kFourButtons[3], kExitText, ControlId::Quit,
                       ButtonStyle::Danger);
            break;
        case Screen::Paused:
            drawButton(dc, kThreeButtons[0], kResumeText, ControlId::Resume,
                       ButtonStyle::Primary);
            drawButton(dc, kThreeButtons[1], kReopenText, ControlId::Restart,
                       ButtonStyle::Secondary);
            drawButton(dc, kThreeButtons[2], kBackToMenuText, ControlId::BackToMenu,
                       ButtonStyle::Outline);
            break;
        case Screen::Result:
            drawButton(dc, kFourButtons[0], kUndoText, ControlId::Undo,
                       ButtonStyle::Primary);
            drawButton(dc, kFourButtons[1], kReopenText, ControlId::Restart,
                       ButtonStyle::Secondary);
            drawButton(dc, kFourButtons[2], kBackToMenuText, ControlId::BackToMenu,
                       ButtonStyle::Outline);
            drawButton(dc, kFourButtons[3], kExitText, ControlId::Quit,
                       ButtonStyle::Danger);
            break;
        case Screen::Menu:
            break;
    }
}

void drawDifficultyTile(HDC dc, const Box& box, int moves, LPCWSTR name,
                        ControlId id) {
    const bool selected = (g_ui.selectedMoves == moves);
    const bool hovered = (g_hover == id);

    const COLORREF fill = selected ? kAccentSoft : kRowBackground;
    const COLORREF border =
        selected ? kAccent : (hovered ? blend(kBorder, kAccent, 45) : kBorder);
    fillRoundRect(dc, box, 18, fill);
    strokeRoundRect(dc, box, 18, border, selected ? 2 : 1);

    drawTextLine(dc, name,
                 Box{box.left + 8, box.top + 14, box.width - 16, 26},
                 g_fontTipTitle, selected ? kAccentDark : kInk,
                 DT_CENTER | DT_VCENTER);

    const std::wstring stepText =
        std::to_wstring(moves) + L" " + kStepChar;
    drawTextLine(dc, stepText,
                 Box{box.left + 6, box.top + 44, box.width - 12, 58},
                 g_fontValue, selected ? kAccentDark : kInk,
                 DT_CENTER | DT_VCENTER);

    drawTextLine(dc, selected ? kSelectedText : kClickToSelectText,
                 Box{box.left + 8, box.top + 114, box.width - 16, 24},
                 g_fontTip, selected ? kAccentDark : kMuted,
                 DT_CENTER | DT_VCENTER);
}

void drawMenu(HDC dc) {
    // Main panel.
    fillRoundRect(dc,
                  Box{kMenuPanel.left + 4, kMenuPanel.top + 6,
                      kMenuPanel.width, kMenuPanel.height},
                  22, kShadow);
    fillRoundRect(dc, kMenuPanel, 22, kCard);
    strokeRoundRect(dc, kMenuPanel, 22, kBorder, 1);

    fillRoundRect(dc, Box{60, 124, 4, 22}, 2, kAccent);
    drawTextLine(dc, kMenuHeading,
                 Box{72, 114, 400, 36},
                 g_fontOverlayTitle, kAccentDark, DT_LEFT | DT_VCENTER);

    const struct DifficultyDef {
        int moves;
        LPCWSTR name;
        ControlId id;
    } difficulties[3] = {
        {20, kDifficultyHard, ControlId::Select20},
        {30, kDifficultyNormal, ControlId::Select30},
        {40, kDifficultyEasy, ControlId::Select40}
    };
    for (int index = 0; index < 3; ++index) {
        drawDifficultyTile(dc, kDifficultyButtons[index],
                           difficulties[index].moves,
                           difficulties[index].name,
                           difficulties[index].id);
    }

    drawButton(dc, kMenuStartButton, kStartText, ControlId::Start,
               ButtonStyle::Primary);
    drawButton(dc, kMenuExitButton, kQuitText, ControlId::Quit,
               ButtonStyle::Danger);

    // Help card.
    fillRoundRect(dc,
                  Box{kMenuHelpCard.left + 3, kMenuHelpCard.top + 4,
                      kMenuHelpCard.width, kMenuHelpCard.height},
                  18, kShadow);
    fillRoundRect(dc, kMenuHelpCard, 18, kRowBackground);
    strokeRoundRect(dc, kMenuHelpCard, 18, kBorder, 1);

    fillRoundRect(dc, Box{kMenuHelpCard.left + 20,
                          kMenuHelpCard.top + 17, 4, 18},
                  2, kAccent);
    drawTextLine(dc, kTipsHeading,
                 Box{kMenuHelpCard.left + 32, kMenuHelpCard.top + 11,
                     kMenuHelpCard.width - 52, 26},
                 g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);

    const LPCWSTR helpLines[] = {
        kMenuHelpLine1, kMenuHelpLine2, kMenuHelpLine3, kHotkeyText
    };
    for (int index = 0; index < 4; ++index) {
        const int lineTop = kMenuHelpCard.top + 48 + index * 30;
        Box dot{kMenuHelpCard.left + 24, lineTop + 9, 6, 6};
        paintEllipse(dc, dot, kAccent, kAccent, 0);
        drawTextLine(dc, helpLines[index],
                     Box{kMenuHelpCard.left + 38, lineTop,
                         kMenuHelpCard.width - 58, 24},
                     g_fontTip, kInk, DT_LEFT | DT_VCENTER);
    }

    drawRankingPanel(dc, kMenuRankingCard, g_ui.selectedMoves,
                     g_ui.rankingAvailable, true);
}

void drawModalFrame(HDC dc) {
    fillRoundRect(dc,
                  Box{kModalCard.left + 6, kModalCard.top + 8,
                      kModalCard.width, kModalCard.height},
                  22, RGB(150, 173, 182));
    fillRoundRect(dc, kModalCard, 22, kCard);
    strokeRoundRect(dc, kModalCard, 22, kAccent, 2);
}

// AlphaBlend lives in msimg32.dll.  Resolve it at runtime so the view keeps
// the project's existing user32/gdi32 link line.  If it is unavailable the
// dialog still works, just without the dimming layer.
using AlphaBlendProc = BOOL(WINAPI*)(
    HDC, int, int, int, int, HDC, int, int, int, int, BLENDFUNCTION);

AlphaBlendProc alphaBlendProc() {
    static AlphaBlendProc proc = []() -> AlphaBlendProc {
        HMODULE module = LoadLibraryW(L"msimg32.dll");
        if (module == nullptr) return nullptr;
        return reinterpret_cast<AlphaBlendProc>(
            GetProcAddress(module, "AlphaBlend"));
    }();
    return proc;
}

void drawModalScrim(HDC dc) {
    const AlphaBlendProc blendProc = alphaBlendProc();
    if (blendProc == nullptr) return;

    HDC source = CreateCompatibleDC(dc);
    if (source == nullptr) return;
    HBITMAP bitmap = CreateCompatibleBitmap(dc, 1, 1);
    if (bitmap == nullptr) {
        DeleteDC(source);
        return;
    }

    HGDIOBJ oldBitmap = SelectObject(source, bitmap);
    HBRUSH brush = CreateSolidBrush(RGB(17, 37, 46));
    if (brush != nullptr) {
        RECT pixel{0, 0, 1, 1};
        FillRect(source, &pixel, brush);
        DeleteObject(brush);
    }

    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 108;
    blend.AlphaFormat = 0;
    blendProc(dc, 0, 0, kClientWidth, kClientHeight,
              source, 0, 0, 1, 1, blend);

    SelectObject(source, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(source);
}

void drawNoticeOverlay(HDC dc) {
    if (!g_noticeActive) return;

    drawModalFrame(dc);
    drawTextLine(dc, kNoticeTitle,
                 Box{kModalCard.left + 20, kModalCard.top + 18,
                     kModalCard.width - 40, 34},
                 g_fontOverlayTitle, kInk, DT_CENTER | DT_VCENTER);

    drawTextWrapped(dc, g_noticeText,
                    Box{kModalCard.left + 28, kModalCard.top + 58,
                        kModalCard.width - 56, 86},
                    g_fontOverlaySubtitle, kInk);
    drawButton(dc, kNoticeOkButton, kOkText, ControlId::NoticeOk,
               ButtonStyle::Primary);
}

void drawConfirmOverlay(HDC dc) {
    if (!g_confirmActive) return;

    drawModalFrame(dc);
    drawTextLine(dc, kConfirmTitle,
                 Box{kModalCard.left + 20, kModalCard.top + 18,
                     kModalCard.width - 40, 34},
                 g_fontOverlayTitle, kInk, DT_CENTER | DT_VCENTER);

    const LPCWSTR message = (g_confirmAction == ActionType::BackToMenu)
        ? kConfirmBackMessage : kConfirmRestartMessage;
    drawTextWrapped(dc, message,
                    Box{kModalCard.left + 28, kModalCard.top + 58,
                        kModalCard.width - 56, 86},
                    g_fontOverlaySubtitle, kInk);

    drawButton(dc, kConfirmCancelButton, kCancelText, ControlId::ConfirmCancel,
               ButtonStyle::Secondary);
    drawButton(dc, kConfirmYesButton,
               g_confirmAction == ActionType::BackToMenu
                   ? kReturnMenuText : kRestartText,
               ControlId::ConfirmYes, ButtonStyle::Primary);
}

void drawGameScreen(HDC dc) {
    drawBoard(dc);

    if (g_ui.screen == Screen::Paused) {
        drawPauseOverlay(dc);
    } else if (g_ui.screen == Screen::Result) {
        drawResultOverlay(dc);
    }

    const std::wstring scoreText = std::to_wstring(g_display.score);
    const std::wstring movesText = std::to_wstring(g_display.movesLeft);
    const COLORREF movesColor = g_display.movesLeft <= 5 ? kDanger : kInk;

    drawStatCard(dc, Box{kPanelLeft, kPanelTop, kStatWidth, kStatHeight},
                 kCurrentScoreLabel, scoreText, kInk);
    drawStatCard(dc, Box{kMovesStatLeft, kPanelTop, kStatWidth, kStatHeight},
                 kMovesLabel, movesText, movesColor);

    drawActionButtons(dc);
    drawRankingPanel(dc, kRankingCard, g_display.initialMoves,
                     g_ui.rankingAvailable, false);
    drawSideCard(dc);

    if (g_ui.screen == Screen::Playing) {
        Box footerBox{kBoardLeft, kBoardTop + kBoardSize + 16,
                      kBoardSize, 26};
        if (g_hasHint && g_hintFirstCount > 0) {
            const std::wstring hintText =
                std::wstring(kHintCountPrefix) + L" " +
                std::to_wstring(g_hintFirstCount) + L" " + kUnitCell;
            drawTextLine(dc, hintText, footerBox, g_fontTip, kAccentDark,
                         DT_LEFT | DT_VCENTER);
        } else {
            drawTextLine(dc, kMenuHelpLine1, footerBox, g_fontFooter, kMuted,
                         DT_LEFT | DT_VCENTER);
        }
    }
}

void render(HDC dc, int width, int height) {
    fillSolidRect(dc, Box{0, 0, width, height}, kBackground);
    drawHeader(dc);

    if (g_ui.screen == Screen::Menu) {
        drawMenu(dc);
    } else {
        drawGameScreen(dc);
    }

    if (g_noticeActive) {
        drawModalScrim(dc);
        drawNoticeOverlay(dc);
    } else if (g_confirmActive) {
        drawModalScrim(dc);
        drawConfirmOverlay(dc);
    }
}

// ---------------------------------------------------------------------------
// Window plumbing
// ---------------------------------------------------------------------------

void invalidateWindow(bool immediate) {
    if (g_hwnd == nullptr) return;
    InvalidateRect(g_hwnd, nullptr, FALSE);
    if (immediate) UpdateWindow(g_hwnd);
}

void cancelBoardPress() {
    if (!g_pressActive && !g_dragPreview) return;
    g_pressActive = false;
    g_dragPreview = false;
    g_dragTargetValid = false;
    g_dragTarget = Pos{};
    if (GetCapture() == g_hwnd) {
        ReleaseCapture();
    }
    invalidateWindow(true);
}

void requestAction(const Action& action) {
    cancelBoardPress();

    g_pendingAction = action;
    g_actionReady = true;
    // A hint request is not a click: keep the player's pending selection so
    // the selection and the two hinted cells can be shown independently.
    if (action.type != ActionType::Hint) {
        g_hasSelection = false;
    }
    g_hasHint = false;
    g_hintFirstCount = 0;
    invalidateWindow(true);
}

bool clearHintState() {
    if (!g_hasHint && g_hintFirstCount == 0) return false;
    g_hasHint = false;
    g_hintFirstCount = 0;
    return true;
}

void openConfirm(ActionType action) {
    if (g_confirmActive) return;
    cancelBoardPress();
    g_confirmActive = true;
    g_confirmAction = action;
    g_hasSelection = false;
    g_hasHint = false;
    g_hintFirstCount = 0;
    g_hover = ControlId::None;
    invalidateWindow(true);
}

void activateControl(ControlId id) {
    switch (id) {
        case ControlId::Select20:
            requestAction(Action{ActionType::SelectMode, {}, {}, 20});
            break;
        case ControlId::Select30:
            requestAction(Action{ActionType::SelectMode, {}, {}, 30});
            break;
        case ControlId::Select40:
            requestAction(Action{ActionType::SelectMode, {}, {}, 40});
            break;
        case ControlId::Start:
            requestAction(Action{ActionType::Start, {}, {}});
            break;
        case ControlId::Undo:
            requestAction(Action{ActionType::Undo, {}, {}});
            break;
        case ControlId::Pause:
            requestAction(Action{ActionType::Pause, {}, {}});
            break;
        case ControlId::Quit:
            requestAction(Action{ActionType::Quit, {}, {}});
            break;
        case ControlId::Resume:
            requestAction(Action{ActionType::Resume, {}, {}});
            break;
        case ControlId::Restart:
            if ((g_ui.screen == Screen::Playing || g_ui.screen == Screen::Paused) &&
                g_display.movesLeft > 0) {
                openConfirm(ActionType::Restart);
            } else {
                requestAction(Action{ActionType::Restart, {}, {}});
            }
            break;
        case ControlId::BackToMenu:
            if (g_ui.screen == Screen::Paused && g_display.movesLeft > 0) {
                openConfirm(ActionType::BackToMenu);
            } else {
                requestAction(Action{ActionType::BackToMenu, {}, {}});
            }
            break;
        case ControlId::ConfirmCancel:
            g_confirmActive = false;
            g_hover = ControlId::None;
            invalidateWindow(true);
            break;
        case ControlId::ConfirmYes: {
            const ActionType target = g_confirmAction;
            g_confirmActive = false;
            g_hover = ControlId::None;
            requestAction(Action{target, {}, {}});
            break;
        }
        case ControlId::NoticeOk:
            g_noticeDismissed = true;
            break;
        case ControlId::None:
            break;
    }
}

void paintWindow(HWND hwnd) {
    PAINTSTRUCT paint{};
    HDC target = BeginPaint(hwnd, &paint);

    RECT client{};
    GetClientRect(hwnd, &client);
    const int clientWidth = client.right - client.left;
    const int clientHeight = client.bottom - client.top;

    if (clientWidth > 0 && clientHeight > 0) {
        const Viewport viewport = currentViewport(hwnd);
        // 只填充等比缩放后的留白，游戏区域保留上一帧，直到新帧绘制完成。
        const int right = viewport.left + viewport.width;
        const int bottom = viewport.top + viewport.height;
        const Box margins[] = {
            {0, 0, clientWidth, viewport.top},
            {0, bottom, clientWidth, clientHeight - bottom},
            {0, viewport.top, viewport.left, viewport.height},
            {right, viewport.top, clientWidth - right, viewport.height}
        };
        for (const Box& margin : margins) {
            if (margin.width > 0 && margin.height > 0) {
                fillSolidRect(target, margin, kBackground);
            }
        }

        HDC memory = CreateCompatibleDC(target);
        HBITMAP bitmap = CreateCompatibleBitmap(target, kClientWidth, kClientHeight);
        if (memory != nullptr && bitmap != nullptr) {
            HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
            render(memory, kClientWidth, kClientHeight);

            if (viewport.left == 0 && viewport.top == 0 &&
                viewport.width == kClientWidth && viewport.height == kClientHeight) {
                BitBlt(target, 0, 0, kClientWidth, kClientHeight, memory, 0, 0, SRCCOPY);
            } else if (viewport.width > 0 && viewport.height > 0) {
                SetStretchBltMode(target, HALFTONE);
                SetBrushOrgEx(target, 0, 0, nullptr);
                StretchBlt(target, viewport.left, viewport.top,
                           viewport.width, viewport.height,
                           memory, 0, 0, kClientWidth, kClientHeight, SRCCOPY);
            }

            SelectObject(memory, oldBitmap);
        }
        if (bitmap != nullptr) DeleteObject(bitmap);
        if (memory != nullptr) DeleteDC(memory);
    }

    EndPaint(hwnd, &paint);
}

void updateBoardDrag(int x, int y) {
    if (!g_pressActive) return;
    if (!inBoard(x, y)) {
        cancelBoardPress();
        return;
    }

    const int dx = x - g_pressOrigin.x;
    const int dy = y - g_pressOrigin.y;
    const int halfCell = kCellSize / 2;
    const bool preview = dx * dx + dy * dy >= halfCell * halfCell;

    Pos target{};
    bool targetValid = false;
    if (preview) {
        if (std::abs(dx) >= std::abs(dy)) {
            target = g_pressCell;
            target.col += dx >= 0 ? 1 : -1;
        } else {
            target = g_pressCell;
            target.row += dy >= 0 ? 1 : -1;
        }
        targetValid = validPos(target);
    }

    const bool changed =
        g_dragPreview != preview ||
        g_dragTargetValid != targetValid ||
        (preview && targetValid &&
         (g_dragTarget.row != target.row || g_dragTarget.col != target.col));
    if (changed) {
        g_dragPreview = preview;
        g_dragTarget = target;
        g_dragTargetValid = targetValid;
        invalidateWindow(false);
    }
}

void handleMouseDown(int x, int y) {
    if (g_animating || g_pressActive) return;

    if (g_noticeActive) {
        if (controlAt(x, y) == ControlId::NoticeOk) {
            g_noticeDismissed = true;
        }
        return;
    }

    if (g_confirmActive) {
        const ControlId control = controlAt(x, y);
        if (control != ControlId::None) {
            activateControl(control);
        }
        return;
    }

    bool repaint = clearHintState();

    const ControlId control = controlAt(x, y);
    if (control != ControlId::None) {
        activateControl(control);
        return;
    }

    if (g_ui.screen == Screen::Playing) {
        if (g_hasGame && g_display.movesLeft > 0 && inBoard(x, y)) {
            g_pressActive = true;
            g_pressCell = cellAtPoint(x, y);
            g_pressOrigin = POINT{x, y};
            g_dragPreview = false;
            g_dragTargetValid = false;
            g_dragTarget = Pos{};
            g_hover = ControlId::None;
            SetCapture(g_hwnd);
            invalidateWindow(false);
            return;
        }

        if (g_hasSelection) {
            g_hasSelection = false;
            repaint = true;
        }
    }

    if (repaint) {
        invalidateWindow(true);
    }
}

void handleMouseUp(int x, int y) {
    if (!g_pressActive) return;

    const Pos startCell = g_pressCell;
    const POINT origin = g_pressOrigin;

    g_pressActive = false;
    g_dragPreview = false;
    g_dragTargetValid = false;
    g_dragTarget = Pos{};
    if (GetCapture() == g_hwnd) {
        ReleaseCapture();
    }

    if (g_ui.screen != Screen::Playing || !inBoard(x, y)) {
        invalidateWindow(true);
        return;
    }

    const int dx = x - origin.x;
    const int dy = y - origin.y;
    const int halfCell = kCellSize / 2;
    const bool dragged = dx * dx + dy * dy >= halfCell * halfCell;

    if (dragged) {
        Pos target = startCell;
        if (std::abs(dx) >= std::abs(dy)) {
            target.col += dx >= 0 ? 1 : -1;
        } else {
            target.row += dy >= 0 ? 1 : -1;
        }
        if (!validPos(target)) {
            invalidateWindow(true);
            return;
        }

        g_hasSelection = false;
        requestAction(Action{ActionType::Swap, startCell, target});
        return;
    }

    if (!validPos(startCell)) {
        invalidateWindow(true);
        return;
    }

    if (!g_hasSelection) {
        g_hasSelection = true;
        g_selected = startCell;
        invalidateWindow(true);
    } else if (g_selected.row == startCell.row && g_selected.col == startCell.col) {
        g_hasSelection = false;
        invalidateWindow(true);
    } else {
        const Pos first = g_selected;
        requestAction(Action{ActionType::Swap, first, startCell});
    }
}

void handlePointerMove(int x, int y) {
    if (g_animating) return;

    if (g_pressActive) {
        updateBoardDrag(x, y);
        return;
    }

    const ControlId hovered = controlAt(x, y);
    if (hovered != g_hover) {
        g_hover = hovered;
        invalidateWindow(false);
    }

    TRACKMOUSEEVENT track{};
    track.cbSize = sizeof(track);
    track.dwFlags = TME_LEAVE;
    track.hwndTrack = g_hwnd;
    TrackMouseEvent(&track);
}

void handlePointerLeave() {
    if (g_animating) return;

    if (g_pressActive) {
        cancelBoardPress();
    }
    if (g_hover != ControlId::None) {
        g_hover = ControlId::None;
        invalidateWindow(false);
    }
}

void handleKeyDown(WPARAM key, LPARAM lParam) {
    if (g_animating) return;
    if ((static_cast<LPARAM>(lParam) & static_cast<LPARAM>(1LL << 30)) != 0) {
        return;  // ignore Windows key auto-repeat
    }

    if (g_noticeActive) {
        if (key == VK_RETURN || key == VK_SPACE || key == VK_ESCAPE) {
            g_noticeDismissed = true;
        }
        return;
    }

    if (g_confirmActive) {
        if (key == VK_RETURN) {
            activateControl(ControlId::ConfirmYes);
        } else if (key == VK_ESCAPE) {
            activateControl(ControlId::ConfirmCancel);
        }
        return;
    }

    if (g_pressActive) return;

    if (key == 'H') {
        if (g_ui.screen == Screen::Playing) {
            requestAction(Action{ActionType::Hint, {}, {}});
        }
    } else if (key == 'M') {
        if (g_ui.screen == Screen::Menu ||
            g_ui.screen == Screen::Playing ||
            g_ui.screen == Screen::Result) {
            requestAction(Action{ActionType::ChangeMode, {}, {}});
        }
    }
}

// ---------------------------------------------------------------------------
// Animation support
// ---------------------------------------------------------------------------

float easeInOut(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    if (t < 0.5f) return 4.0f * t * t * t;
    const float f = -2.0f * t + 2.0f;
    return 1.0f - (f * f * f) / 2.0f;
}

float lerpFloat(float from, float to, float t) {
    return from + (to - from) * t;
}

float columnCenter(int col) {
    return kBoardLeft + (static_cast<float>(col) + 0.5f) * static_cast<float>(kCellSize);
}

float rowCenter(int row) {
    return kBoardTop + (static_cast<float>(row) + 0.5f) * static_cast<float>(kCellSize);
}

bool animationQuitRequested() {
    if (g_animationAbort) return true;
    return g_actionReady && g_pendingAction.type == ActionType::Quit;
}

struct AnimationScope {
    AnimationScope() { g_animating = true; }
    ~AnimationScope() { g_animating = false; }
    AnimationScope(const AnimationScope&) = delete;
    AnimationScope& operator=(const AnimationScope&) = delete;
};

void pumpAnimationMessages() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            g_animationAbort = true;
            g_pendingAction = Action{ActionType::Quit, {}, {}};
            g_actionReady = true;
            continue;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

bool runAnimation(int durationMs, const std::function<void(float)>& apply) {
    if (g_hwnd == nullptr) return false;

    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();

    for (;;) {
        pumpAnimationMessages();
        if (animationQuitRequested()) return false;

        float t = 1.0f;
        if (durationMs > 0) {
            const float elapsed = std::chrono::duration<float, std::milli>(
                Clock::now() - start).count();
            t = elapsed / static_cast<float>(durationMs);
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
        }

        apply(t);
        invalidateWindow(true);
        if (t >= 1.0f) break;
        Sleep(8);
    }

    return true;
}

// ---------------------------------------------------------------------------
// Window procedure
// ---------------------------------------------------------------------------

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    const bool ignoreInputDuringAnimation =
        message == WM_LBUTTONDOWN || message == WM_LBUTTONUP ||
        message == WM_MOUSEMOVE || message == WM_MOUSELEAVE ||
        message == WM_KEYDOWN || message == WM_CHAR ||
        message == WM_CAPTURECHANGED;

    if (g_animating && ignoreInputDuringAnimation) {
        return 0;
    }

    switch (message) {
        case WM_PAINT:
            paintWindow(hwnd);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;

        case WM_CLOSE:
            if (g_animating) {
                g_animationAbort = true;
            }
            if (g_pressActive) {
                cancelBoardPress();
            }
            if (g_confirmActive) {
                g_confirmActive = false;
            }
            if (g_noticeActive) {
                g_noticeDismissed = true;
            }
            requestAction(Action{ActionType::Quit, {}, {}});
            return 0;

        case WM_LBUTTONDOWN: {
            SetFocus(hwnd);
            int x = 0;
            int y = 0;
            if (clientToVirtual(hwnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), x, y)) {
                handleMouseDown(x, y);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (g_pressActive) {
                int x = 0;
                int y = 0;
                if (clientToVirtual(hwnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), x, y)) {
                    handleMouseUp(x, y);
                } else {
                    cancelBoardPress();
                }
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            int x = 0;
            int y = 0;
            if (clientToVirtual(hwnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), x, y)) {
                handlePointerMove(x, y);
            } else {
                handlePointerLeave();
            }
            return 0;
        }

        case WM_MOUSELEAVE:
            handlePointerLeave();
            return 0;

        case WM_CAPTURECHANGED:
            cancelBoardPress();
            return 0;

        case WM_KEYDOWN:
            handleKeyDown(wParam, lParam);
            return 0;

        case WM_CHAR:
            return 0;

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                if (g_animating) {
                    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
                    return TRUE;
                }

                POINT point{};
                GetCursorPos(&point);
                ScreenToClient(hwnd, &point);
                int x = 0;
                int y = 0;
                const bool inside = clientToVirtual(hwnd, point.x, point.y, x, y);

                bool clickable = false;
                if (inside) {
                    if (g_noticeActive || g_confirmActive) {
                        clickable = controlAt(x, y) != ControlId::None;
                    } else if (!g_pressActive) {
                        clickable =
                            controlAt(x, y) != ControlId::None ||
                            (g_ui.screen == Screen::Playing &&
                             g_hasGame && g_display.movesLeft > 0 &&
                             inBoard(x, y));
                    }
                }
                SetCursor(LoadCursorW(nullptr, clickable ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;

        case WM_DESTROY:
            g_hwnd = nullptr;
            return 0;

        default:
            break;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

}  // namespace

// ---------------------------------------------------------------------------
// Public interface from GameView.h
// ---------------------------------------------------------------------------

bool openView() {
    if (g_hwnd != nullptr) {
        ShowWindow(g_hwnd, SW_SHOWNORMAL);
        SetForegroundWindow(g_hwnd);
        SetFocus(g_hwnd);
        return true;
    }

    if (!createFonts()) return false;

    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hIconSm = windowClass.hIcon;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = kWindowClass;

    if (RegisterClassExW(&windowClass) == 0 &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        destroyFonts();
        return false;
    }

    const DWORD style = WS_OVERLAPPEDWINDOW;
    RECT windowRect{0, 0, kClientWidth, kClientHeight};
    AdjustWindowRectEx(&windowRect, style, FALSE, 0);
    const int windowWidth = windowRect.right - windowRect.left;
    const int windowHeight = windowRect.bottom - windowRect.top;

    int windowX = (GetSystemMetrics(SM_CXSCREEN) - windowWidth) / 2;
    int windowY = (GetSystemMetrics(SM_CYSCREEN) - windowHeight) / 2;
    if (windowX < 0) windowX = 0;
    if (windowY < 0) windowY = 0;

    HWND hwnd = CreateWindowExW(
        0, kWindowClass, kTitleText, style,
        windowX, windowY, windowWidth, windowHeight,
        nullptr, nullptr, instance, nullptr
    );
    if (hwnd == nullptr) {
        destroyFonts();
        return false;
    }

    g_hwnd = hwnd;
    g_display = GameDisplay{};
    g_ui = ViewState{};
    g_hasGame = false;
    g_hasSelection = false;
    g_selected = Pos{};
    g_hasHint = false;
    g_hintA = Pos{};
    g_hintB = Pos{};
    g_hintFirstCount = 0;
    g_hover = ControlId::None;
    g_actionReady = false;
    g_pressActive = false;
    g_pressCell = Pos{};
    g_pressOrigin = POINT{};
    g_dragPreview = false;
    g_dragTarget = Pos{};
    g_dragTargetValid = false;
    g_confirmActive = false;
    g_confirmAction = ActionType::Restart;
    g_noticeActive = false;
    g_noticeDismissed = false;
    g_noticeText.clear();
    g_animating = false;
    g_animationAbort = false;
    g_frame = AnimationFrame{};

    ShowWindow(hwnd, SW_SHOWNORMAL);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);
    UpdateWindow(hwnd);
    return true;
}

void draw(const Game& game) {
    ViewState view{};
    view.screen = (game.movesLeft <= 0) ? Screen::Result : Screen::Playing;
    view.selectedMoves = game.initialMoves;
    view.rankingAvailable = true;
    view.newRecord = false;
    draw(game, view);
}

void draw(const Game& game, const ViewState& view) {
    if (g_hwnd == nullptr) return;

    const Screen newScreen = view.screen;
    const bool screenChanged = (newScreen != g_ui.screen);

    g_display.board = game.board;
    g_display.score = game.score;
    g_display.movesLeft = game.movesLeft;
    g_display.initialMoves = game.initialMoves;
    g_display.stats = game.stats;
    g_hasGame = true;

    g_frame = AnimationFrame{};

    if (screenChanged || newScreen != Screen::Playing) {
        cancelBoardPress();
        g_hasSelection = false;
        g_hasHint = false;
        g_hintFirstCount = 0;
        g_hover = ControlId::None;
        g_dragPreview = false;
        g_dragTargetValid = false;
        g_confirmActive = false;
    }

    g_ui = view;

    if (game.movesLeft <= 0) {
        g_hasSelection = false;
    }

    invalidateWindow(true);
}

Action readAction() {
    if (g_hwnd == nullptr) {
        return Action{ActionType::Quit, {}, {}};
    }

    MSG message{};
    while (true) {
        if (g_actionReady) {
            g_actionReady = false;
            return g_pendingAction;
        }

        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            cancelBoardPress();
            g_hasSelection = false;
            g_hasHint = false;
            g_hintFirstCount = 0;
            return Action{ActionType::Quit, {}, {}};
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);

        if (g_actionReady) {
            g_actionReady = false;
            return g_pendingAction;
        }
    }
}

void closeView() {
    if (g_hwnd != nullptr) {
        if (GetCapture() == g_hwnd) {
            ReleaseCapture();
        }
        DestroyWindow(g_hwnd);
        g_hwnd = nullptr;
    }
    destroyFonts();
    g_display = GameDisplay{};
    g_ui = ViewState{};
    g_hasGame = false;
    g_hasSelection = false;
    g_selected = Pos{};
    g_hasHint = false;
    g_hintA = Pos{};
    g_hintB = Pos{};
    g_hintFirstCount = 0;
    g_hover = ControlId::None;
    g_actionReady = false;
    g_pressActive = false;
    g_pressCell = Pos{};
    g_pressOrigin = POINT{};
    g_dragPreview = false;
    g_dragTarget = Pos{};
    g_dragTargetValid = false;
    g_confirmActive = false;
    g_confirmAction = ActionType::Restart;
    g_noticeActive = false;
    g_noticeDismissed = false;
    g_noticeText.clear();
    g_animating = false;
    g_animationAbort = false;
    g_frame = AnimationFrame{};
}

void showHint(Pos a, Pos b, int firstCount) {
    if (g_ui.screen != Screen::Playing ||
        !validPos(a) || !validPos(b) ||
        (a.row == b.row && a.col == b.col)) {
        g_hasHint = false;
        g_hintFirstCount = 0;
        invalidateWindow(true);
        return;
    }

    g_hintA = a;
    g_hintB = b;
    g_hasHint = true;
    g_hintFirstCount = std::max(0, firstCount);
    invalidateWindow(true);
}

void animateSwap(const Board& before, Pos a, Pos b, bool accepted) {
    if (g_hwnd == nullptr || g_animating || animationQuitRequested()) return;
    if (!validPos(a) || !validPos(b)) return;
    const bool adjacent =
        (a.row == b.row && std::abs(a.col - b.col) == 1) ||
        (a.col == b.col && std::abs(a.row - b.row) == 1);
    if (!adjacent) return;

    AnimationScope scope;

    g_hasSelection = false;
    g_hasHint = false;
    g_hintFirstCount = 0;
    g_hover = ControlId::None;

    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = before;
    g_frame.hideGem[a.row][a.col] = true;
    g_frame.hideGem[b.row][b.col] = true;

    const int colorA = before[a.row][a.col];
    const int colorB = before[b.row][b.col];
    const float ax = columnCenter(a.col);
    const float ay = rowCenter(a.row);
    const float bx = columnCenter(b.col);
    const float by = rowCenter(b.row);

    auto apply = [&](float t) {
        float local = 0.0f;
        if (accepted) {
            local = easeInOut(t);
        } else if (t < 0.45f) {
            local = easeInOut(t / 0.45f);
        } else if (t < 0.55f) {
            local = 1.0f;
        } else {
            local = 1.0f - easeInOut((t - 0.55f) / 0.45f);
        }

        g_frame.overlays.clear();
        if (colorA > 0) {
            g_frame.overlays.push_back(
                AnimatedGem{colorA, lerpFloat(ax, bx, local), lerpFloat(ay, by, local), 1.0f});
        }
        if (colorB > 0) {
            g_frame.overlays.push_back(
                AnimatedGem{colorB, lerpFloat(bx, ax, local), lerpFloat(by, ay, local), 1.0f});
        }
    };

    runAnimation(accepted ? 180 : 460, apply);
}

Box makeRoundBadgeBox(const CascadeRound& round) {
    int minRow = N;
    int maxRow = -1;
    int minCol = N;
    int maxCol = -1;
    for (const Pos& pos : round.removed) {
        if (!validPos(pos)) continue;
        minRow = std::min(minRow, pos.row);
        maxRow = std::max(maxRow, pos.row);
        minCol = std::min(minCol, pos.col);
        maxCol = std::max(maxCol, pos.col);
    }

    constexpr int badgeWidth = 220;
    constexpr int badgeHeight = 38;
    int left = kBoardLeft + (kBoardSize - badgeWidth) / 2;
    int top = kBoardTop + 8;

    if (maxRow >= 0) {
        const int centerX =
            kBoardLeft + ((minCol + maxCol + 1) * kCellSize) / 2;
        left = centerX - badgeWidth / 2;
        top = kBoardTop + minRow * kCellSize - badgeHeight - 4;
    }

    left = std::max(left, kBoardLeft + 6);
    left = std::min(left, kBoardLeft + kBoardSize - 6 - badgeWidth);
    top = std::max(top, kBoardTop + 6);
    return Box{left, top, badgeWidth, badgeHeight};
}

void animateCascade(const CascadeRound& round, int roundNumber) {
    if (g_hwnd == nullptr || g_animating || animationQuitRequested()) return;

    AnimationScope scope;

    g_hasSelection = false;
    g_hasHint = false;
    g_hintFirstCount = 0;
    g_hover = ControlId::None;

    bool removedMask[N][N]{};
    for (const Pos& pos : round.removed) {
        if (validPos(pos)) removedMask[pos.row][pos.col] = true;
    }
    const Box roundBadge = makeRoundBadgeBox(round);

    // Phase 1: the selected gems shrink away.
    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = round.before;
    g_frame.showRoundInfo = true;
    g_frame.roundBadge = roundBadge;
    g_frame.roundNumber = roundNumber;
    g_frame.points = round.points;
    for (int row = 0; row < N; ++row) {
        for (int col = 0; col < N; ++col) {
            if (removedMask[row][col]) {
                g_frame.hideGem[row][col] = true;
            }
        }
    }

    auto applyElimination = [&](float t) {
        const float scale = 1.0f - easeInOut(t);
        g_frame.overlays.clear();
        for (int row = 0; row < N; ++row) {
            for (int col = 0; col < N; ++col) {
                if (!removedMask[row][col]) continue;
                const int color = round.before[row][col];
                if (color <= 0) continue;
                g_frame.overlays.push_back(AnimatedGem{
                    color, columnCenter(col), rowCenter(row), scale
                });
            }
        }
    };
    if (!runAnimation(190, applyElimination)) return;

    // Start a board with the removed cells empty; all moving source gems are
    // hidden under their falling representations.
    Board startBoard = round.before;
    for (int row = 0; row < N; ++row) {
        for (int col = 0; col < N; ++col) {
            if (removedMask[row][col]) startBoard[row][col] = 0;
        }
    }

    struct FallAnim {
        float fromX;
        float fromY;
        float toX;
        float toY;
        int color;
        bool hasSource;
        int sourceRow;
        int sourceCol;
    };
    std::vector<FallAnim> falls;
    int maxDrop = 1;

    for (const GemFall& fall : round.falls) {
        if (!validPos(fall.to)) continue;

        FallAnim anim{};
        anim.color = fall.color;
        anim.hasSource = validPos(fall.from);
        anim.sourceRow = fall.from.row;
        anim.sourceCol = fall.from.col;
        const int fromCol = (fall.from.col >= 0 && fall.from.col < N)
            ? fall.from.col : fall.to.col;
        anim.fromX = columnCenter(fromCol);
        anim.fromY = rowCenter(fall.from.row);
        anim.toX = columnCenter(fall.to.col);
        anim.toY = rowCenter(fall.to.row);
        falls.push_back(anim);

        const int drop = fall.to.row - fall.from.row;
        if (drop > maxDrop) maxDrop = drop;
    }

    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = startBoard;
    g_frame.showRoundInfo = true;
    g_frame.roundBadge = roundBadge;
    g_frame.roundNumber = roundNumber;
    g_frame.points = round.points;
    for (const FallAnim& fall : falls) {
        if (fall.hasSource) {
            g_frame.hideGem[fall.sourceRow][fall.sourceCol] = true;
        }
    }

    auto applyFalling = [&](float t) {
        const float progress = easeInOut(t);
        g_frame.overlays.clear();
        for (const FallAnim& fall : falls) {
            if (fall.color <= 0) continue;
            g_frame.overlays.push_back(AnimatedGem{
                fall.color,
                lerpFloat(fall.fromX, fall.toX, progress),
                lerpFloat(fall.fromY, fall.toY, progress),
                1.0f
            });
        }
    };

    int fallDuration = 180 + maxDrop * 28;
    if (fallDuration > 520) fallDuration = 520;
    if (!runAnimation(fallDuration, applyFalling)) return;

    // Land on the authoritative after-board supplied by A/B, then hold briefly
    // so the round number and points are readable.
    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = round.after;
    g_frame.showRoundInfo = true;
    g_frame.roundBadge = roundBadge;
    g_frame.roundNumber = roundNumber;
    g_frame.points = round.points;
    runAnimation(140, [](float) {});
}

void animateReshuffle(const Board& before, const Board& after) {
    if (g_hwnd == nullptr || g_animating || animationQuitRequested()) return;

    AnimationScope scope;

    g_hasSelection = false;
    g_hasHint = false;
    g_hintFirstCount = 0;
    g_hover = ControlId::None;

    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = before;
    g_frame.showReshuffleMessage = true;
    if (!runAnimation(760, [](float) {})) return;

    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = after;
    runAnimation(240, [](float) {});
}

void showRanking(int initialMoves, const std::vector<int>& scores) {
    std::vector<int> topScores;
    const std::size_t limit = std::min<std::size_t>(scores.size(), 5);
    topScores.reserve(limit);
    for (std::size_t index = 0; index < limit; ++index) {
        topScores.push_back(scores[index]);
    }
    g_rankings[initialMoves] = topScores;
    invalidateWindow(true);
}

void showNotice(const wchar_t* text) {
    if (g_hwnd == nullptr || g_noticeActive) return;

    g_noticeText = (text != nullptr) ? text : L"";
    g_noticeActive = true;
    g_noticeDismissed = false;
    g_hover = ControlId::None;
    invalidateWindow(true);

    MSG message{};
    while (!g_noticeDismissed && g_hwnd != nullptr) {
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            g_pendingAction = Action{ActionType::Quit, {}, {}};
            g_actionReady = true;
            break;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    g_noticeActive = false;
    g_noticeDismissed = false;
    g_noticeText.clear();
    g_hover = ControlId::None;
    invalidateWindow(true);
}
