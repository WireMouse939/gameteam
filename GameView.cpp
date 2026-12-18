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

#include <string>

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

constexpr int kStatHeight = 112;
constexpr int kStatGap = 12;
constexpr int kStatWidth = (kPanelWidth - kStatGap) / 2;        // 153
constexpr int kMovesStatLeft = kPanelLeft + kStatWidth + kStatGap;

constexpr int kButtonHeight = 48;
constexpr int kButtonGap = 12;
constexpr int kUndoTop = kPanelTop + kStatHeight + 22;          // 234
constexpr int kRestartTop = kUndoTop + kButtonHeight + kButtonGap;
constexpr int kQuitTop = kRestartTop + kButtonHeight + kButtonGap;

constexpr int kTipTop = kQuitTop + kButtonHeight + 20;          // 422
constexpr int kPanelBottom = kBoardTop + kBoardSize + kBoardPadding;  // 642
constexpr int kTipHeight = kPanelBottom - kTipTop;              // 220

constexpr int kTitleLeft = 52;
constexpr int kTitleTop = 16;
constexpr int kTitleWidth = 430;
constexpr int kTitleHeight = 56;

constexpr int kTagWidth = 164;
constexpr int kTagHeight = 32;
constexpr int kTagLeft = kClientWidth - kMargin - kTagWidth;
constexpr int kTagTop = 30;

constexpr int kButtonRadius = 14;
constexpr int kCardRadius = 18;

struct Box {
    int left;
    int top;
    int width;
    int height;
};

constexpr Box kUndoButton{kPanelLeft, kUndoTop, kPanelWidth, kButtonHeight};
constexpr Box kRestartButton{kPanelLeft, kRestartTop, kPanelWidth, kButtonHeight};
constexpr Box kQuitButton{kPanelLeft, kQuitTop, kPanelWidth, kButtonHeight};

constexpr Box kBoardCard{
    kBoardLeft - kBoardPadding,
    kBoardTop - kBoardPadding,
    kBoardSize + kBoardPadding * 2,
    kBoardSize + kBoardPadding * 2
};

constexpr Box kTipCard{kPanelLeft, kTipTop, kPanelWidth, kTipHeight};

constexpr int kOverlayWidth = 404;
constexpr int kOverlayHeight = 230;
constexpr Box kOverlayCard{
    kBoardLeft + (kBoardSize - kOverlayWidth) / 2,
    kBoardTop + (kBoardSize - kOverlayHeight) / 2,
    kOverlayWidth,
    kOverlayHeight
};

// ---------------------------------------------------------------------------
// Colours and fonts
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

constexpr wchar_t kWindowClass[] = L"GemMatch3CView";

constexpr wchar_t kTitleText[] =
    L"\u5B9D\u77F3\u6D88\u6D88\u4E50";                                  // title
constexpr wchar_t kTagText[] =
    L"6 \u00D7 6 \u00B7 5 \u8272\u5B9D\u77F3";                        // 6 x 6, five gem colours
constexpr wchar_t kScoreLabel[] =
    L"\u5F97\u5206";                                                   // score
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
constexpr wchar_t kTip1[] =
    L"\u70B9\u51FB\u4E24\u9897\u76F8\u90BB\u5B9D\u77F3\u4EA4\u6362";  // click two adjacent gems
constexpr wchar_t kTip2[] =
    L"\u8FDE\u6210 3 \u9897\u6216\u4EE5\u4E0A\u5373\u53EF\u6D88\u9664";  // match 3 or more
constexpr wchar_t kTip3[] =
    L"\u7B2C\u4E00\u6B21\u70B9\u51FB\u9009\u4E2D\uFF0C\u7B2C\u4E8C\u6B21\u70B9\u51FB\u4EA4\u6362";  // first selects, second swaps
constexpr wchar_t kTip4[] =
    L"\u6B65\u6570\u7528\u5B8C\u540E\u672C\u5C40\u7ED3\u675F";      // moves used up ends the game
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

enum ButtonId {
    kButtonNone = -1,
    kButtonUndo = 0,
    kButtonRestart = 1,
    kButtonQuit = 2
};

struct ViewState {
    Board board{};
    int score = 0;
    int movesLeft = InitialMoves;
};

ViewState g_view;
bool g_hasGame = false;
bool g_hasSelection = false;
Pos g_selected{};
ButtonId g_hover = kButtonNone;
Action g_pendingAction{ActionType::Quit, {}, {}};
bool g_actionReady = false;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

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
    g_fontButton = makeFont(18, FW_BOLD);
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

    const int centerX = cell.left + cell.width / 2;
    const int centerY = cell.top + cell.height / 2;

    switch (color) {
        case 1: {
            // Red: a faceted diamond.
            POINT outer[4] = {
                {centerX, cell.top + 10},
                {cell.left + cell.width - 10, centerY},
                {centerX, cell.top + cell.height - 10},
                {cell.left + 10, centerY}
            };
            POINT inner[4] = {
                {centerX, cell.top + 27},
                {cell.left + cell.width - 27, centerY},
                {centerX, cell.top + cell.height - 27},
                {cell.left + 27, centerY}
            };
            paintPolygon(dc, outer, 4, palette.base, palette.dark, 2);
            paintPolygon(dc, inner, 4, palette.light, palette.light, 0);
            paintEllipse(dc, Box{centerX - 10, cell.top + 33, 9, 4},
                         RGB(255, 255, 255), RGB(255, 255, 255), 0);
            break;
        }
        case 2: {
            // Green: a round gem with a soft highlight.
            Box outer{cell.left + 11, cell.top + 11,
                      cell.width - 22, cell.height - 22};
            paintEllipse(dc, outer, palette.base, palette.dark, 2);
            paintEllipse(dc,
                         Box{outer.left + 10, outer.top + 9,
                             outer.width * 55 / 100, outer.height * 36 / 100},
                         palette.light, palette.light, 0);
            paintEllipse(dc, Box{outer.left + 15, outer.top + 12, 11, 4},
                         RGB(255, 255, 255), RGB(255, 255, 255), 0);
            break;
        }
        case 3: {
            // Yellow: a faceted triangle.
            POINT outer[3] = {
                {centerX, cell.top + 11},
                {cell.left + cell.width - 11, cell.top + cell.height - 11},
                {cell.left + 11, cell.top + cell.height - 11}
            };
            POINT inner[3] = {
                {centerX, cell.top + 30},
                {cell.left + cell.width - 26, cell.top + cell.height - 21},
                {cell.left + 26, cell.top + cell.height - 21}
            };
            paintPolygon(dc, outer, 3, palette.base, palette.dark, 2);
            paintPolygon(dc, inner, 3, palette.light, palette.light, 0);
            paintEllipse(dc, Box{centerX - 12, cell.top + 45, 10, 4},
                         RGB(255, 255, 255), RGB(255, 255, 255), 0);
            break;
        }
        case 4: {
            // Purple: a rounded square.
            Box outer{cell.left + 12, cell.top + 12,
                      cell.width - 24, cell.height - 24};
            fillRoundRect(dc, outer, 15, palette.base);
            strokeRoundRect(dc, outer, 15, palette.dark, 2);
            Box inner{outer.left + 10, outer.top + 9,
                      outer.width / 2, outer.height / 2};
            fillRoundRect(dc, inner, 8, palette.light);
            paintEllipse(dc, Box{inner.left + 7, inner.top + 6, 10, 4},
                         RGB(255, 255, 255), RGB(255, 255, 255), 0);
            break;
        }
        case 5: {
            // Blue: a flat-topped hexagon.
            POINT outer[6] = {
                {cell.left + 28, cell.top + 11},
                {cell.left + cell.width - 28, cell.top + 11},
                {cell.left + cell.width - 11, centerY},
                {cell.left + cell.width - 28, cell.top + cell.height - 11},
                {cell.left + 28, cell.top + cell.height - 11},
                {cell.left + 11, centerY}
            };
            POINT inner[6] = {
                {cell.left + 35, cell.top + 27},
                {cell.left + cell.width - 35, cell.top + 27},
                {cell.left + cell.width - 22, centerY},
                {cell.left + cell.width - 35, cell.top + cell.height - 27},
                {cell.left + 35, cell.top + cell.height - 27},
                {cell.left + 22, centerY}
            };
            paintPolygon(dc, outer, 6, palette.base, palette.dark, 2);
            paintPolygon(dc, inner, 6, palette.light, palette.light, 0);
            paintEllipse(dc, Box{centerX - 12, cell.top + 34, 9, 4},
                         RGB(255, 255, 255), RGB(255, 255, 255), 0);
            break;
        }
        default: {
            // Defensive fallback for an unexpected colour value.
            Box outer{cell.left + 11, cell.top + 11,
                      cell.width - 22, cell.height - 22};
            paintEllipse(dc, outer, palette.base, palette.dark, 2);
            break;
        }
    }
}

void drawSelection(HDC dc) {
    if (!g_hasSelection) return;
    const int left = kBoardLeft + g_selected.col * kCellSize;
    const int top = kBoardTop + g_selected.row * kCellSize;
    Box ring{left + 2, top + 2, kCellSize - 4, kCellSize - 4};
    strokeRoundRect(dc, ring, 17, kSelectionEdge, 6);
    Box innerRing{left + 4, top + 4, kCellSize - 8, kCellSize - 8};
    strokeRoundRect(dc, innerRing, 15, kSelection, 3);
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

    for (int row = 0; row < N; ++row) {
        for (int col = 0; col < N; ++col) {
            const int left = kBoardLeft + col * kCellSize;
            const int top = kBoardTop + row * kCellSize;
            Box cell{left, top, kCellSize, kCellSize};
            Box tile{left + 4, top + 4, kCellSize - 8, kCellSize - 8};
            const COLORREF tileColor = ((row + col) % 2 == 0) ? kTileEven : kTileOdd;
            fillRoundRect(dc, tile, 14, tileColor);
            drawGem(dc, cell, g_view.board[row][col]);
        }
    }

    drawSelection(dc);

    if (g_hasGame && g_view.movesLeft <= 0) {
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
                  14, kButtonShadow);
    fillRoundRect(dc, box, kButtonRadius, fill);
    strokeRoundRect(dc, box, kButtonRadius, border, 1);
    drawTextLine(dc, label, box, g_fontButton, text, DT_CENTER | DT_VCENTER);
}

void drawTipCard(HDC dc) {
    fillRoundRect(dc,
                  Box{kTipCard.left + 3, kTipCard.top + 5,
                      kTipCard.width, kTipCard.height},
                  kCardRadius, kShadow);
    fillRoundRect(dc, kTipCard, kCardRadius, kCard);
    strokeRoundRect(dc, kTipCard, kCardRadius, kBorder, 1);

    fillRoundRect(dc, Box{kTipCard.left + 20, kTipCard.top + 19, 4, 18},
                  2, kAccent);
    drawTextLine(dc, kTipsHeading,
                 Box{kTipCard.left + 32, kTipCard.top + 15,
                     kTipCard.width - 52, 26},
                 g_fontTipTitle, kAccentDark, DT_LEFT | DT_VCENTER);
    fillSolidRect(dc,
                  Box{kTipCard.left + 20, kTipCard.top + 49,
                      kTipCard.width - 40, 1},
                  kBorder);

    const LPCWSTR lines[] = {kTip1, kTip2, kTip3, kTip4};
    for (int index = 0; index < 4; ++index) {
        const int lineTop = kTipCard.top + 64 + index * 34;
        Box dot{kTipCard.left + 24, lineTop + 9, 6, 6};
        paintEllipse(dc, dot, kAccent, kAccent, 0);
        drawTextLine(dc, lines[index],
                     Box{kTipCard.left + 38, lineTop,
                         kTipCard.width - 58, 24},
                     g_fontTip, kInk, DT_LEFT | DT_VCENTER);
    }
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
                 kScoreLabel, scoreText, kInk);
    drawStatCard(dc, Box{kMovesStatLeft, kPanelTop, kStatWidth, kStatHeight},
                 kMovesLabel, movesText, movesColor);

    drawButton(dc, kUndoButton, kUndoText, kButtonUndo);
    drawButton(dc, kRestartButton, kRestartText, kButtonRestart);
    drawButton(dc, kQuitButton, kQuitText, kButtonQuit);
    drawTipCard(dc);

    drawTextLine(dc, kFooterHint,
                 Box{kBoardLeft, kBoardTop + kBoardSize + 16,
                     kBoardSize, 26},
                 g_fontFooter, kMuted, DT_LEFT | DT_VCENTER);
}

// ---------------------------------------------------------------------------
// Window plumbing and input handling
// ---------------------------------------------------------------------------

void invalidateWindow(bool immediate) {
    if (g_hwnd == nullptr) return;
    InvalidateRect(g_hwnd, nullptr, FALSE);
    if (immediate) UpdateWindow(g_hwnd);
}

void requestAction(const Action& action) {
    g_pendingAction = action;
    g_actionReady = true;
    g_hasSelection = false;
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
    const ButtonId button = buttonAt(x, y);
    if (button != kButtonNone) {
        ActionType type = ActionType::Quit;
        if (button == kButtonUndo) type = ActionType::Undo;
        else if (button == kButtonRestart) type = ActionType::Restart;
        requestAction(Action{type, {}, {}});
        return;
    }

    if (!g_hasGame) return;

    if (!inBoard(x, y)) {
        if (g_hasSelection) {
            g_hasSelection = false;
            invalidateWindow(true);
        }
        return;
    }

    if (g_view.movesLeft <= 0) return;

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

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_PAINT:
            paintWindow(hwnd);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_CLOSE:
            requestAction(Action{ActionType::Quit, {}, {}});
            return 0;

        case WM_LBUTTONDOWN:
            handleClick(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_MOUSEMOVE:
            handleMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_MOUSELEAVE:
            if (g_hover != kButtonNone) {
                g_hover = kButtonNone;
                invalidateWindow(false);
            }
            return 0;

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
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
    g_view = ViewState{};
    g_hasGame = false;
    g_hasSelection = false;
    g_hover = kButtonNone;
    g_actionReady = false;

    ShowWindow(hwnd, SW_SHOWNORMAL);
    SetForegroundWindow(hwnd);
    UpdateWindow(hwnd);
    return true;
}

void draw(const Game& game) {
    if (g_hwnd == nullptr) return;

    g_view.board = game.board;
    g_view.score = game.score;
    g_view.movesLeft = game.movesLeft;
    g_hasGame = true;

    if (game.movesLeft <= 0) {
        g_hasSelection = false;
    }

    invalidateWindow(true);
}

Action readAction() {
    if (g_hwnd == nullptr) {
        return Action{ActionType::Quit, {}, {}};
    }

    g_actionReady = false;

    MSG message{};
    while (true) {
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            g_hasSelection = false;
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
    g_view = ViewState{};
    g_hasGame = false;
    g_hasSelection = false;
    g_hover = kButtonNone;
    g_actionReady = false;
}
