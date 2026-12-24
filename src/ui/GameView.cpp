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
constexpr int kButtonGap = 12;
constexpr int kActionWidth = (kPanelWidth - kButtonGap * 2) / 3;  // 98
constexpr int kActionsTop = kPanelTop + kStatHeight + 14;       // 218
constexpr int kUndoTop = kActionsTop;
constexpr int kRestartTop = kActionsTop;
constexpr int kQuitTop = kActionsTop;

constexpr int kRankingTop = kActionsTop + kButtonHeight + 12;   // 274
constexpr int kPlayHeight = 116;
constexpr int kPlayTop = kBoardTop + kBoardSize + kBoardPadding - kPlayHeight;  // 526
constexpr int kRankingHeight = kPlayTop - 12 - kRankingTop;      // 240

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

constexpr Box kUndoButton{kPanelLeft, kUndoTop, kActionWidth, kButtonHeight};
constexpr Box kRestartButton{
    kPanelLeft + kActionWidth + kButtonGap, kRestartTop, kActionWidth, kButtonHeight
};
constexpr Box kQuitButton{
    kPanelLeft + (kActionWidth + kButtonGap) * 2, kQuitTop, kActionWidth, kButtonHeight
};

constexpr Box kBoardCard{
    kBoardLeft - kBoardPadding,
    kBoardTop - kBoardPadding,
    kBoardSize + kBoardPadding * 2,
    kBoardSize + kBoardPadding * 2
};

constexpr Box kRankingCard{kPanelLeft, kRankingTop, kPanelWidth, kRankingHeight};
constexpr Box kPlayCard{kPanelLeft, kPlayTop, kPanelWidth, kPlayHeight};

constexpr int kOverlayWidth = 404;
constexpr int kOverlayHeight = 230;
constexpr Box kOverlayCard{
    kBoardLeft + (kBoardSize - kOverlayWidth) / 2,
    kBoardTop + (kBoardSize - kOverlayHeight) / 2,
    kOverlayWidth,
    kOverlayHeight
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

// ---------------------------------------------------------------------------
// Window/view state
// ---------------------------------------------------------------------------

enum ButtonId {
    kButtonNone = -1,
    kButtonUndo = 0,
    kButtonRestart = 1,
    kButtonQuit = 2
};

struct BoardViewSnapshot {
    Board board{};
    int score = 0;
    int movesLeft = InitialMoves;
    int initialMoves = InitialMoves;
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
    int roundNumber = 0;
    int points = 0;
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

BoardViewSnapshot g_view;
bool g_hasGame = false;
bool g_hasSelection = false;
Pos g_selected{};
bool g_hasHint = false;
Pos g_hintA{};
Pos g_hintB{};
ButtonId g_hover = kButtonNone;
Action g_pendingAction{ActionType::Quit, {}, {}};
bool g_actionReady = false;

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

ButtonId buttonAt(int x, int y) {
    if (inBox(kUndoButton, x, y)) return kButtonUndo;
    if (inBox(kRestartButton, x, y)) return kButtonRestart;
    if (inBox(kQuitButton, x, y)) return kButtonQuit;
    return kButtonNone;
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

void drawGameOverOverlay(HDC dc) {
    fillRoundRect(dc,
                  Box{kOverlayCard.left + 5, kOverlayCard.top + 7,
                      kOverlayCard.width, kOverlayCard.height},
                  22, RGB(170, 190, 198));
    fillRoundRect(dc, kOverlayCard, 22, kCard);
    strokeRoundRect(dc, kOverlayCard, 22, kAccent, 2);

    const int left = kOverlayCard.left;
    const int top = kOverlayCard.top;
    const int width = kOverlayCard.width;

    drawTextLine(dc, kGameOverTitle,
                 Box{left + 20, top + 22, width - 40, 36},
                 g_fontOverlayTitle, kInk, DT_CENTER | DT_VCENTER);
    drawTextLine(dc, kGameOverSubtitle,
                 Box{left + 20, top + 62, width - 40, 22},
                 g_fontOverlaySubtitle, kMuted, DT_CENTER | DT_VCENTER);
    fillSolidRect(dc, Box{left + 42, top + 96, width - 84, 1}, kBorder);
    drawTextLine(dc, kGameOverScoreLabel,
                 Box{left + 20, top + 108, width - 40, 20},
                 g_fontOverlayLabel, kMuted, DT_CENTER | DT_VCENTER);
    drawTextLine(dc, std::to_wstring(g_view.score),
                 Box{left + 20, top + 128, width - 40, 56},
                 g_fontOverlayScore, kAccentDark, DT_CENTER | DT_VCENTER);
    drawTextLine(dc, kGameOverHint,
                 Box{left + 20, top + 189, width - 40, 24},
                 g_fontOverlayHint, kMuted, DT_CENTER | DT_VCENTER);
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

    const Board displayedBoard = g_frame.active ? g_frame.board : g_view.board;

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
    } else {
        drawHint(dc);
        drawSelection(dc);
        if (g_hasGame && g_view.movesLeft <= 0) {
            drawGameOverOverlay(dc);
        }
    }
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
    HFONT valueFont = value.size() > 5 ? g_fontValueSmall : g_fontValue;
    drawTextLine(dc, value,
                 Box{card.left + 16, card.top + 40, card.width - 32, 58},
                 valueFont, valueColor, DT_LEFT | DT_VCENTER);
}

void drawButton(HDC dc, const Box& box, LPCWSTR label, ButtonId id) {
    const bool hovered = (g_hover == id);

    COLORREF fill = kAccent;
    COLORREF border = kAccent;
    COLORREF text = RGB(255, 255, 255);

    switch (id) {
        case kButtonUndo:
            fill = hovered ? lighten(kAccent, 11) : kAccent;
            border = hovered ? lighten(kAccent, 22) : kAccent;
            text = RGB(255, 255, 255);
            break;
        case kButtonRestart:
            fill = hovered ? lighten(kAccentSoft, 38) : kAccentSoft;
            border = hovered ? kAccent : blend(kAccentSoft, kAccent, 42);
            text = kAccentDark;
            break;
        case kButtonQuit:
            fill = hovered ? kDangerSoft : kCard;
            border = hovered ? blend(kDangerBorder, kDanger, 35) : kDangerBorder;
            text = kDanger;
            break;
        default:
            break;
    }

    fillRoundRect(dc, Box{box.left + 2, box.top + 4, box.width, box.height},
                  kButtonRadius, kButtonShadow);
    fillRoundRect(dc, box, kButtonRadius, fill);
    strokeRoundRect(dc, box, kButtonRadius, border, 1);
    drawTextLine(dc, label, box, g_fontButton, text, DT_CENTER | DT_VCENTER);
}

void drawRankingCard(HDC dc) {
    fillRoundRect(dc,
                  Box{kRankingCard.left + 3, kRankingCard.top + 5,
                      kRankingCard.width, kRankingCard.height},
                  kCardRadius, kShadow);
    fillRoundRect(dc, kRankingCard, kCardRadius, kCard);
    strokeRoundRect(dc, kRankingCard, kCardRadius, kBorder, 1);

    const int left = kRankingCard.left;
    const int top = kRankingCard.top;
    const int width = kRankingCard.width;

    drawTextLine(dc, kRankingTitle,
                 Box{left + 18, top + 11, 140, 28},
                 g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);
    drawTextLine(dc, kRankingSubtitle,
                 Box{left + width - 18 - 130, top + 15, 130, 22},
                 g_fontFooter, kMuted, DT_RIGHT | DT_VCENTER);
    fillSolidRect(dc, Box{left + 18, top + 46, width - 36, 1}, kBorder);

    const auto found = g_rankings.find(g_view.initialMoves);
    int count = 0;
    const std::vector<int>* scores = nullptr;
    if (found != g_rankings.end()) {
        scores = &found->second;
        count = static_cast<int>(scores->size());
        if (count > 5) count = 5;
    }

    if (count == 0) {
        drawTextLine(dc, kRankingEmpty,
                     Box{left + 18, top + 84, width - 36, 30},
                     g_fontTipTitle, kMuted, DT_CENTER | DT_VCENTER);
        drawTextLine(dc, kRankingEmptyHint,
                     Box{left + 18, top + 118, width - 36, 22},
                     g_fontFooter, kMuted, DT_CENTER | DT_VCENTER);
    } else {
        for (int index = 0; index < count; ++index) {
            const int rowTop = top + 54 + index * 30;
            Box row{left + 14, rowTop, width - 28, 28};
            const COLORREF rowColor =
                index == 0 ? kAccentSoft :
                (index % 2 == 0 ? kRowBackground : kCard);
            fillRoundRect(dc, row, 9, rowColor);

            Box rankBadge{left + 24, rowTop + 3, 22, 22};
            fillRoundRect(dc, rankBadge, 11,
                          index == 0 ? kAccent : kAccentSoft);
            drawTextLine(dc, std::to_wstring(index + 1), rankBadge,
                         g_fontLabel,
                         index == 0 ? RGB(255, 255, 255) : kAccentDark,
                         DT_CENTER | DT_VCENTER);

            drawTextLine(dc, std::to_wstring((*scores)[index]),
                         Box{left + width - 18 - 150, rowTop, 150, 28},
                         g_fontButton, kInk, DT_RIGHT | DT_VCENTER);
        }
    }

    drawTextLine(dc, kRankingFooter,
                 Box{left + 18, top + 214, width - 36, 20},
                 g_fontFooter, kMuted, DT_CENTER | DT_VCENTER);
}

void drawPlayCard(HDC dc) {
    const bool roundInfo = g_frame.active && g_frame.showRoundInfo;

    fillRoundRect(dc,
                  Box{kPlayCard.left + 3, kPlayCard.top + 5,
                      kPlayCard.width, kPlayCard.height},
                  kCardRadius, kShadow);

    if (roundInfo) {
        fillRoundRect(dc, kPlayCard, kCardRadius, kAccent);
        strokeRoundRect(dc, kPlayCard, kCardRadius, kAccentDark, 1);

        const std::wstring roundText =
            L"\u7B2C " + std::to_wstring(g_frame.roundNumber) + L" \u8F6E";
        const std::wstring pointsText =
            L"\u672C\u8F6E +" + std::to_wstring(g_frame.points) + L" \u5206";

        drawTextLine(dc, roundText,
                     Box{kPlayCard.left + 18, kPlayCard.top + 20,
                         kPlayCard.width - 36, 34},
                     g_fontTipTitle, RGB(255, 255, 255),
                     DT_CENTER | DT_VCENTER);
        drawTextLine(dc, pointsText,
                     Box{kPlayCard.left + 18, kPlayCard.top + 58,
                         kPlayCard.width - 36, 26},
                     g_fontTip, RGB(232, 250, 246),
                     DT_CENTER | DT_VCENTER);
        return;
    }

    fillRoundRect(dc, kPlayCard, kCardRadius, kCard);
    strokeRoundRect(dc, kPlayCard, kCardRadius, kBorder, 1);

    fillRoundRect(dc, Box{kPlayCard.left + 20, kPlayCard.top + 14, 4, 18},
                  2, kAccent);
    drawTextLine(dc, kTipsHeading,
                 Box{kPlayCard.left + 32, kPlayCard.top + 10,
                     kPlayCard.width - 52, 24},
                 g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);

    const std::wstring modeText =
        L"\u5F53\u524D " + std::to_wstring(g_view.initialMoves) + L" \u6B65\u6A21\u5F0F";
    drawTextLine(dc, modeText,
                 Box{kPlayCard.left + 20, kPlayCard.top + 35,
                     kPlayCard.width - 40, 26},
                 g_fontTipTitle, kInk, DT_LEFT | DT_VCENTER);
    drawTextLine(dc, kHotkeyText,
                 Box{kPlayCard.left + 20, kPlayCard.top + 61,
                     kPlayCard.width - 40, 20},
                 g_fontTip, kMuted, DT_LEFT | DT_VCENTER);
    drawTextLine(dc, kModeRuleText,
                 Box{kPlayCard.left + 20, kPlayCard.top + 83,
                     kPlayCard.width - 40, 20},
                 g_fontFooter, kMuted, DT_LEFT | DT_VCENTER);
}

void render(HDC dc, int width, int height) {
    fillSolidRect(dc, Box{0, 0, width, height}, kBackground);

    // Header.
    fillRoundRect(dc, Box{kMargin, 33, 6, 29}, 3, kAccent);
    drawTextLine(dc, kTitleText,
                 Box{kTitleLeft, kTitleTop, kTitleWidth, kTitleHeight},
                 g_fontTitle, kInk, DT_LEFT | DT_VCENTER);
    fillRoundRect(dc, Box{kTagLeft, kTagTop, kTagWidth, kTagHeight},
                  kTagHeight / 2, kAccentSoft);
    drawTextLine(dc, kTagText,
                 Box{kTagLeft, kTagTop, kTagWidth, kTagHeight},
                 g_fontTag, kAccentDark, DT_CENTER | DT_VCENTER);

    drawBoard(dc);

    const std::wstring scoreText = std::to_wstring(g_view.score);
    const std::wstring movesText = std::to_wstring(g_view.movesLeft);
    const COLORREF movesColor = g_view.movesLeft <= 5 ? kDanger : kInk;

    drawStatCard(dc, Box{kPanelLeft, kPanelTop, kStatWidth, kStatHeight},
                 kCurrentScoreLabel, scoreText, kInk);
    drawStatCard(dc, Box{kMovesStatLeft, kPanelTop, kStatWidth, kStatHeight},
                 kMovesLabel, movesText, movesColor);

    drawButton(dc, kUndoButton, kUndoText, kButtonUndo);
    drawButton(dc, kRestartButton, kRestartText, kButtonRestart);
    drawButton(dc, kQuitButton, kQuitText, kButtonQuit);
    drawRankingCard(dc);
    drawPlayCard(dc);

    drawTextLine(dc, kFooterHint,
                 Box{kBoardLeft, kBoardTop + kBoardSize + 16,
                     kBoardSize, 26},
                 g_fontFooter, kMuted, DT_LEFT | DT_VCENTER);
}

// ---------------------------------------------------------------------------
// Window plumbing
// ---------------------------------------------------------------------------

void invalidateWindow(bool immediate) {
    if (g_hwnd == nullptr) return;
    InvalidateRect(g_hwnd, nullptr, FALSE);
    if (immediate) UpdateWindow(g_hwnd);
}

void requestAction(const Action& action) {
    g_pendingAction = action;
    g_actionReady = true;
    // A hint request is not a click: keep the player's pending selection so
    // the selection and the two hinted cells can be shown independently.
    if (action.type != ActionType::Hint) {
        g_hasSelection = false;
    }
    g_hasHint = false;
    invalidateWindow(true);
}

void paintWindow(HWND hwnd) {
    PAINTSTRUCT paint{};
    HDC target = BeginPaint(hwnd, &paint);

    RECT client{};
    GetClientRect(hwnd, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;

    if (width > 0 && height > 0) {
        HDC memory = CreateCompatibleDC(target);
        HBITMAP bitmap = CreateCompatibleBitmap(target, width, height);
        if (memory != nullptr && bitmap != nullptr) {
            HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
            render(memory, width, height);
            BitBlt(target, 0, 0, width, height, memory, 0, 0, SRCCOPY);
            SelectObject(memory, oldBitmap);
        }
        if (bitmap != nullptr) DeleteObject(bitmap);
        if (memory != nullptr) DeleteDC(memory);
    }

    EndPaint(hwnd, &paint);
}

void handleClick(int x, int y) {
    if (g_animating) return;

    const bool hintWasVisible = g_hasHint;
    if (hintWasVisible) {
        g_hasHint = false;
    }

    const ButtonId button = buttonAt(x, y);
    if (button != kButtonNone) {
        ActionType type = ActionType::Quit;
        if (button == kButtonUndo) type = ActionType::Undo;
        else if (button == kButtonRestart) type = ActionType::Restart;
        requestAction(Action{type, {}, {}});
        return;
    }

    if (!g_hasGame) {
        if (hintWasVisible) invalidateWindow(true);
        return;
    }

    if (!inBoard(x, y)) {
        if (g_hasSelection || hintWasVisible) {
            g_hasSelection = false;
            invalidateWindow(true);
        }
        return;
    }

    if (g_view.movesLeft <= 0) {
        if (hintWasVisible) invalidateWindow(true);
        return;
    }

    const int col = (x - kBoardLeft) / kCellSize;
    const int row = (y - kBoardTop) / kCellSize;
    if (row < 0 || row >= N || col < 0 || col >= N) return;

    if (!g_hasSelection) {
        g_hasSelection = true;
        g_selected = Pos{row, col};
        invalidateWindow(true);
        return;
    }

    if (g_selected.row == row && g_selected.col == col) {
        g_hasSelection = false;
        invalidateWindow(true);
        return;
    }

    const Pos first = g_selected;
    const Pos second{row, col};
    requestAction(Action{ActionType::Swap, first, second});
}

void handleMouseMove(int x, int y) {
    if (g_animating) return;

    const ButtonId hovered = buttonAt(x, y);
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

void handleKeyDown(WPARAM key, LPARAM lParam) {
    if (g_animating) return;
    if ((static_cast<LPARAM>(lParam) & static_cast<LPARAM>(1LL << 30)) != 0) {
        return;  // ignore Windows key auto-repeat
    }
    if (key == 'H') {
        requestAction(Action{ActionType::Hint, {}, {}});
    } else if (key == 'M') {
        requestAction(Action{ActionType::ChangeMode, {}, {}});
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
    switch (message) {
        case WM_PAINT:
            paintWindow(hwnd);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_CLOSE:
            if (g_animating) {
                g_animationAbort = true;
            }
            requestAction(Action{ActionType::Quit, {}, {}});
            return 0;

        case WM_LBUTTONDOWN:
            if (g_animating) return 0;
            SetFocus(hwnd);
            handleClick(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_MOUSEMOVE:
            if (g_animating) return 0;
            handleMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_MOUSELEAVE:
            if (g_animating) return 0;
            if (g_hover != kButtonNone) {
                g_hover = kButtonNone;
                invalidateWindow(false);
            }
            return 0;

        case WM_KEYDOWN:
            if (g_animating) return 0;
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
                const bool clickable =
                    buttonAt(point.x, point.y) != kButtonNone ||
                    (g_hasGame && g_view.movesLeft > 0 &&
                     inBoard(point.x, point.y));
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

    const DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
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
    g_view = BoardViewSnapshot{};
    g_hasGame = false;
    g_hasSelection = false;
    g_selected = Pos{};
    g_hasHint = false;
    g_hintA = Pos{};
    g_hintB = Pos{};
    g_hover = kButtonNone;
    g_actionReady = false;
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
    if (g_hwnd == nullptr) return;

    g_view.board = game.board;
    g_view.score = game.score;
    g_view.movesLeft = game.movesLeft;
    g_view.initialMoves = game.initialMoves;
    g_hasGame = true;

    g_frame = AnimationFrame{};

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
            g_hasSelection = false;
            g_hasHint = false;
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
        DestroyWindow(g_hwnd);
        g_hwnd = nullptr;
    }
    destroyFonts();
    g_view = BoardViewSnapshot{};
    g_hasGame = false;
    g_hasSelection = false;
    g_selected = Pos{};
    g_hasHint = false;
    g_hintA = Pos{};
    g_hintB = Pos{};
    g_hover = kButtonNone;
    g_actionReady = false;
    g_animating = false;
    g_animationAbort = false;
    g_frame = AnimationFrame{};
}

void showHint(Pos a, Pos b) {
    if (!validPos(a) || !validPos(b) ||
        (a.row == b.row && a.col == b.col)) {
        g_hasHint = false;
        invalidateWindow(true);
        return;
    }

    g_hintA = a;
    g_hintB = b;
    g_hasHint = true;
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
    g_hover = kButtonNone;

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

void animateCascade(const CascadeRound& round, int roundNumber) {
    if (g_hwnd == nullptr || g_animating || animationQuitRequested()) return;

    AnimationScope scope;

    g_hasSelection = false;
    g_hasHint = false;
    g_hover = kButtonNone;

    bool removedMask[N][N]{};
    for (const Pos& pos : round.removed) {
        if (validPos(pos)) removedMask[pos.row][pos.col] = true;
    }

    // Phase 1: the selected gems shrink away.
    g_frame = AnimationFrame{};
    g_frame.active = true;
    g_frame.board = round.before;
    g_frame.showRoundInfo = true;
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
    g_frame.roundNumber = roundNumber;
    g_frame.points = round.points;
    runAnimation(140, [](float) {});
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
