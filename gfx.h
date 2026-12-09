#ifndef NSPIRE_GFX_H
#define NSPIRE_GFX_H

#include "chess.h"
#include <cstdint>

namespace Gfx {

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// Color Palette
constexpr uint16_t COL_BG         = rgb565(24, 26, 30);
constexpr uint16_t COL_PANEL      = rgb565(34, 37, 44);
constexpr uint16_t COL_PANEL_ALT  = rgb565(44, 48, 58);
constexpr uint16_t COL_BORDER     = rgb565(68, 74, 88);

constexpr uint16_t COL_SQ_LIGHT   = rgb565(238, 238, 210);
constexpr uint16_t COL_SQ_DARK    = rgb565(118, 150, 86);
constexpr uint16_t COL_SQ_SEL     = rgb565(246, 246, 105);
constexpr uint16_t COL_SQ_LAST_L  = rgb565(245, 245, 130);
constexpr uint16_t COL_SQ_LAST_D  = rgb565(186, 202, 68);
constexpr uint16_t COL_SQ_CHECK   = rgb565(220, 68, 68);
constexpr uint16_t COL_SQ_HINT    = rgb565(82, 184, 230);
constexpr uint16_t COL_SQ_CURSOR  = rgb565(255, 196, 40);

constexpr uint16_t COL_TEXT       = rgb565(238, 240, 244);
constexpr uint16_t COL_TEXT_DIM   = rgb565(155, 162, 176);
constexpr uint16_t COL_ACCENT     = rgb565(129, 182, 76);
constexpr uint16_t COL_CYAN       = rgb565(56, 198, 214);
constexpr uint16_t COL_GREEN      = rgb565(129, 182, 76);
constexpr uint16_t COL_YELLOW     = rgb565(242, 201, 76);
constexpr uint16_t COL_ORANGE     = rgb565(235, 142, 54);
constexpr uint16_t COL_RED        = rgb565(224, 82, 82);
constexpr uint16_t COL_WHITE      = rgb565(255, 255, 255);
constexpr uint16_t COL_BLACK      = rgb565(18, 18, 20);

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool init();
    void shutdown();
    void present();

    void clear(uint16_t color);
    void pixel(int x, int y, uint16_t color);
    void fillRect(int x, int y, int w, int h, uint16_t color);
    void drawRect(int x, int y, int w, int h, uint16_t color);
    void drawHLine(int x, int y, int w, uint16_t color);
    void drawVLine(int x, int y, int h, uint16_t color);
    void fillCircle(int cx, int cy, int r, uint16_t color);
    void drawCircle(int cx, int cy, int r, uint16_t color);

    // 5x7 crisp pixel font (6px horizontal pitch per character at scale=1)
    void drawChar(int x, int y, char c, uint16_t color, int scale = 1);
    void drawText(int x, int y, const char* str, uint16_t color, int scale = 1);
    void drawTextCentered(int x, int y, int w, const char* str, uint16_t color, int scale = 1);
    void drawTextWrapped(int x, int y, int maxW, const char* str, uint16_t color, int maxLines = 3);

    // Draws a 24x24 pixel-art chess piece centered inside a 26x26 square
    void drawPiece(int sqX, int sqY, uint8_t piece);

    // Draws a vertical Chess.com-style evaluation bar
    void drawEvalBar(int x, int y, int w, int h, int whiteCp, int mateWhite, bool flipped);

private:
    uint16_t* fb;
    bool initialized;
};

} // namespace Gfx

#endif // NSPIRE_GFX_H