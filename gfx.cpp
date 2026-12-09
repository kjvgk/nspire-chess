#include "gfx.h"
#include <libndls.h>
#include <cstdlib>
#include <cstring>

namespace Gfx {

// ============================================================================
// Compact Row-Major 5x7 Font (uppercase + digits + chess/UI symbols)
// Each glyph is 7 rows; bits 4..0 map left-to-right.
// ============================================================================

struct Glyph {
    char ch;
    uint8_t rows[7];
};

static const Glyph FONT_TABLE[] = {
    { ' ', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { '!', { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 } },
    { '#', { 0x0A, 0x1F, 0x0A, 0x0A, 0x1F, 0x0A, 0x00 } },
    { '%', { 0x19, 0x1A, 0x04, 0x04, 0x0B, 0x13, 0x00 } },
    { '\'',{ 0x04, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { '(', { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 } },
    { ')', { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 } },
    { '*', { 0x00, 0x0A, 0x04, 0x1F, 0x04, 0x0A, 0x00 } },
    { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } },
    { ',', { 0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08 } },
    { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } },
    { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x06 } },
    { '/', { 0x01, 0x02, 0x04, 0x04, 0x08, 0x10, 0x00 } },
    { ':', { 0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00 } },
    { '=', { 0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00 } },
    { '?', { 0x0E, 0x11, 0x02, 0x04, 0x04, 0x00, 0x04 } },
    { '>', { 0x10, 0x08, 0x04, 0x02, 0x04, 0x08, 0x10 } },
    { '<', { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 } },
    { '[', { 0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E } },
    { ']', { 0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E } },
    { '_', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F } },

    { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } },
    { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F } },
    { '3', { 0x1F, 0x02, 0x04, 0x06, 0x01, 0x11, 0x0E } },
    { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
    { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
    { '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } },
    { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
    { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } },
    { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },

    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
    { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
    { 'D', { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
    { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } },
    { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
    { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
    { 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 } },
    { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
    { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } },

    { 'a', { 0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F } },
    { 'b', { 0x10, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x1E } },
    { 'c', { 0x00, 0x00, 0x0E, 0x10, 0x10, 0x11, 0x0E } },
    { 'd', { 0x01, 0x01, 0x0F, 0x11, 0x11, 0x11, 0x0F } },
    { 'e', { 0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E } },
    { 'f', { 0x06, 0x08, 0x1E, 0x08, 0x08, 0x08, 0x08 } },
    { 'g', { 0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E } },
    { 'h', { 0x10, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x11 } },
    { 'i', { 0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E } },
    { 'j', { 0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0C } },
    { 'k', { 0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12 } },
    { 'l', { 0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'm', { 0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11 } },
    { 'n', { 0x00, 0x00, 0x1E, 0x11, 0x11, 0x11, 0x11 } },
    { 'o', { 0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E } },
    { 'p', { 0x00, 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10 } },
    { 'q', { 0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x01 } },
    { 'r', { 0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10 } },
    { 's', { 0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E } },
    { 't', { 0x08, 0x08, 0x1E, 0x08, 0x08, 0x09, 0x06 } },
    { 'u', { 0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D } },
    { 'v', { 0x00, 0x00, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
    { 'w', { 0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A } },
    { 'x', { 0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11 } },
    { 'y', { 0x00, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
    { 'z', { 0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F } }
};

static const uint8_t* findGlyph(char c) {
    static constexpr int N = static_cast<int>(sizeof(FONT_TABLE) / sizeof(FONT_TABLE[0]));
    for (int i = 0; i < N; ++i) {
        if (FONT_TABLE[i].ch == c) return FONT_TABLE[i].rows;
    }
    return FONT_TABLE[0].rows;
}

// ============================================================================
// 12x12 Chess Piece Sprites (drawn at 2x = 24x24 inside 26x26 squares)
// '.' = transparent, '#' = outline, 'X' = body fill, 'H' = highlight/detail
// ============================================================================

static const char* PIECE_SPRITES[7][12] = {
    // NONE
    {
        "............","............","............","............",
        "............","............","............","............",
        "............","............","............","............"
    },
    // PAWN
    {
        "............",
        "....####....",
        "...#HXXX#...",
        "...#XXXX#...",
        "....####....",
        "...#HXXX#...",
        "....#XX#....",
        "...#HXXX#...",
        "..#HXXXXX#..",
        "..#XXXXXX#..",
        ".##########.",
        "............"
    },
    // KNIGHT
    {
        ".....###....",
        "...##HXX#...",
        "..#H#XXXX#..",
        ".#HXXXXXXX#.",
        ".#XX##XXXX#.",
        "..##.#XXXX#.",
        "....#HXXXX#.",
        "...#HXXXXX#.",
        "..#HXXXXXX#.",
        "..#XXXXXXX#.",
        ".##########.",
        "............"
    },
    // BISHOP
    {
        ".....##.....",
        "....#HX#....",
        "...#HXXX#...",
        "..#HX#XXX#..",
        "..#X###XX#..",
        "...#X#XX#...",
        "....####....",
        "...#HXXX#...",
        "..#HXXXXX#..",
        "..#XXXXXX#..",
        ".##########.",
        "............"
    },
    // ROOK
    {
        ".###.##.###.",
        ".#X#.##.#X#.",
        ".#HXXXXXXX#.",
        "..########..",
        "...#HXXX#...",
        "...#HXXX#...",
        "...#HXXX#...",
        "...#HXXX#...",
        "..#HXXXXX#..",
        "..#XXXXXX#..",
        ".##########.",
        "............"
    },
    // QUEEN
    {
        ".#...##...#.",
        "#X#.#HX#.#X#",
        ".#X##XX##X#.",
        ".#HXXXXXXX#.",
        "..#HXXXXX#..",
        "..#HXXXXX#..",
        "...#HXXX#...",
        "...#HXXX#...",
        "..#HXXXXX#..",
        "..#XXXXXX#..",
        ".##########.",
        "............"
    },
    // KING
    {
        ".....##.....",
        "....#HH#....",
        ".....##.....",
        "..###..###..",
        ".#HXX##XXH#.",
        ".#XXXXXXXX#.",
        "..#HXXXXH#..",
        "...#XXXX#...",
        "..#HXXXXX#..",
        "..#XXXXXX#..",
        ".##########.",
        "............"
    }
};

// ============================================================================
// Renderer Implementation
// ============================================================================

Renderer::Renderer() : fb(nullptr), initialized(false) {}

Renderer::~Renderer() {
    shutdown();
}

bool Renderer::init() {
    if (initialized) return true;
    fb = static_cast<uint16_t*>(std::malloc(SCREEN_W * SCREEN_H * sizeof(uint16_t)));
    if (!fb) return false;
    std::memset(fb, 0, SCREEN_W * SCREEN_H * sizeof(uint16_t));
    lcd_init(SCR_320x240_565);
    initialized = true;
    return true;
}

void Renderer::shutdown() {
    if (initialized) {
        lcd_init(SCR_TYPE_INVALID);
        initialized = false;
    }
    if (fb) {
        std::free(fb);
        fb = nullptr;
    }
}

void Renderer::present() {
    if (initialized && fb) {
        lcd_blit(fb, SCR_320x240_565);
    }
}

void Renderer::clear(uint16_t color) {
    if (!fb) return;
    int total = SCREEN_W * SCREEN_H;
    for (int i = 0; i < total; ++i) fb[i] = color;
}

void Renderer::pixel(int x, int y, uint16_t color) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    fb[y * SCREEN_W + x] = color;
}

void Renderer::fillRect(int x, int y, int w, int h, uint16_t color) {
    if (!fb || w <= 0 || h <= 0) return;
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > SCREEN_W) ? SCREEN_W : (x + w);
    int y1 = (y + h > SCREEN_H) ? SCREEN_H : (y + h);
    for (int py = y0; py < y1; ++py) {
        uint16_t* row = fb + py * SCREEN_W;
        for (int px = x0; px < x1; ++px) row[px] = color;
    }
}

void Renderer::drawHLine(int x, int y, int w, uint16_t color) {
    fillRect(x, y, w, 1, color);
}

void Renderer::drawVLine(int x, int y, int h, uint16_t color) {
    fillRect(x, y, 1, h, color);
}

void Renderer::drawRect(int x, int y, int w, int h, uint16_t color) {
    if (w <= 0 || h <= 0) return;
    drawHLine(x, y, w, color);
    drawHLine(x, y + h - 1, w, color);
    drawVLine(x, y, h, color);
    drawVLine(x + w - 1, y, h, color);
}

void Renderer::fillCircle(int cx, int cy, int r, uint16_t color) {
    int r2 = r * r;
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy <= r2) {
                pixel(cx + dx, cy + dy, color);
            }
        }
    }
}

void Renderer::drawCircle(int cx, int cy, int r, uint16_t color) {
    int r2out = r * r;
    int r2in  = (r - 2) * (r - 2);
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= r2out && d2 >= r2in) {
                pixel(cx + dx, cy + dy, color);
            }
        }
    }
}

void Renderer::drawChar(int x, int y, char c, uint16_t color, int scale) {
    const uint8_t* rows = findGlyph(c);
    for (int r = 0; r < 7; ++r) {
        uint8_t bits = rows[r];
        for (int col = 0; col < 5; ++col) {
            if (bits & (1 << (4 - col))) {
                if (scale == 1) {
                    pixel(x + col, y + r, color);
                } else {
                    fillRect(x + col * scale, y + r * scale, scale, scale, color);
                }
            }
        }
    }
}

void Renderer::drawText(int x, int y, const char* str, uint16_t color, int scale) {
    if (!str) return;
    int cx = x;
    int step = 6 * scale;
    while (*str) {
        drawChar(cx, y, *str++, color, scale);
        cx += step;
    }
}

void Renderer::drawTextCentered(int x, int y, int w, const char* str, uint16_t color, int scale) {
    if (!str) return;
    int len = static_cast<int>(std::strlen(str));
    int textW = len * 6 * scale - scale;
    int startX = x + (w - textW) / 2;
    drawText(startX, y, str, color, scale);
}

void Renderer::drawTextWrapped(int x, int y, int maxW, const char* str, uint16_t color, int maxLines) {
    if (!str || maxW < 6) return;
    int maxChars = maxW / 6;
    if (maxChars < 1) maxChars = 1;

    int line = 0;
    const char* p = str;
    while (*p && line < maxLines) {
        while (*p == ' ') ++p;
        if (!*p) break;

        int take = 0;
        int lastSpace = -1;
        while (p[take] && take < maxChars) {
            if (p[take] == ' ') lastSpace = take;
            ++take;
        }
        if (p[take] && lastSpace > 0) {
            take = lastSpace;
        }

        char buf[64];
        int copyLen = (take < 63) ? take : 63;
        std::memcpy(buf, p, static_cast<size_t>(copyLen));
        buf[copyLen] = '\0';
        drawText(x, y + line * 9, buf, color, 1);

        p += take;
        ++line;
    }
}

void Renderer::drawPiece(int sqX, int sqY, uint8_t piece) {
    if (piece == Chess::EMPTY) return;
    int pt  = Chess::pieceType(piece);
    int col = Chess::pieceColor(piece);
    if (pt < 1 || pt > 6) return;

    uint16_t outline = (col == Chess::WHITE) ? rgb565(24, 24, 28)   : rgb565(235, 235, 238);
    uint16_t fill    = (col == Chess::WHITE) ? rgb565(248, 248, 244): rgb565(34, 36, 42);
    uint16_t hilite  = (col == Chess::WHITE) ? rgb565(255, 255, 255): rgb565(92, 98, 112);

    // Center 24x24 sprite inside 26x26 square
    int ox = sqX + 1;
    int oy = sqY + 1;

    for (int r = 0; r < 12; ++r) {
        const char* row = PIECE_SPRITES[pt][r];
        for (int c = 0; c < 12; ++c) {
            char ch = row[c];
            if (ch == '.') continue;
            uint16_t pxCol = (ch == '#') ? outline : ((ch == 'H') ? hilite : fill);
            fillRect(ox + c * 2, oy + r * 2, 2, 2, pxCol);
        }
    }
}

void Renderer::drawEvalBar(int x, int y, int w, int h, int whiteCp, int mateWhite, bool flipped) {
    // Clamp centipawns to [-800, +800] for smooth visual bar
    int clamped = whiteCp;
    if (mateWhite > 0) clamped = 800;
    else if (mateWhite < 0) clamped = -800;
    if (clamped > 800) clamped = 800;
    if (clamped < -800) clamped = -800;

    // White share of bar (0..h)
    int whiteH = ((clamped + 800) * h) / 1600;
    if (whiteH < 4) whiteH = 4;
    if (whiteH > h - 4) whiteH = h - 4;
    int blackH = h - whiteH;

    uint16_t whiteBar = rgb565(242, 242, 242);
    uint16_t blackBar = rgb565(42, 44, 50);

    if (!flipped) {
        // White at bottom, Black at top
        fillRect(x, y, w, blackH, blackBar);
        fillRect(x, y + blackH, w, whiteH, whiteBar);
    } else {
        // White at top, Black at bottom
        fillRect(x, y, w, whiteH, whiteBar);
        fillRect(x, y + whiteH, w, blackH, blackBar);
    }
    // Midline tick
    drawHLine(x, y + h / 2, w, COL_ACCENT);
    drawRect(x, y, w, h, COL_BORDER);
}

} // namespace Gfx