#include "chess.h"
#include "engine.h"
#include "openings.h"
#include "puzzles.h"
#include "gfx.h"

#include <libndls.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

using namespace Chess;
using namespace Gfx;

// ============================================================================
// Platform Clock & Input Helpers
// ============================================================================

static uint32_t gFallbackMs = 0;

static uint32_t getPlatformMs() {
    std::clock_t c = std::clock();
    if (c != static_cast<std::clock_t>(-1)) {
        return static_cast<uint32_t>((static_cast<uint64_t>(c) * 1000ULL) / CLOCKS_PER_SEC);
    }
    return static_cast<uint32_t>(std::time(nullptr)) * 1000U + (gFallbackMs % 1000U);
}

enum KeyAction {
    ACT_NONE = 0,
    ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT,
    ACT_OK, ACT_ESC, ACT_TAB, ACT_UNDO,
    ACT_HINT, ACT_FLIP, ACT_NEXT, ACT_RETRY,
    ACT_1, ACT_2, ACT_3, ACT_4
};

struct InputState {
    bool prev[17] = { false };

    bool edge(int id, bool down) {
        bool fired = down && !prev[id];
        prev[id] = down;
        return fired;
    }

    KeyAction poll() {
        if (edge(1,  isKeyPressed(KEY_NSPIRE_UP)))    return ACT_UP;
        if (edge(2,  isKeyPressed(KEY_NSPIRE_DOWN)))  return ACT_DOWN;
        if (edge(3,  isKeyPressed(KEY_NSPIRE_LEFT)))  return ACT_LEFT;
        if (edge(4,  isKeyPressed(KEY_NSPIRE_RIGHT))) return ACT_RIGHT;
        if (edge(5,  isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK))) return ACT_OK;
        if (edge(6,  isKeyPressed(KEY_NSPIRE_ESC)))   return ACT_ESC;
        if (edge(7,  isKeyPressed(KEY_NSPIRE_TAB)))   return ACT_TAB;
        if (edge(8,  isKeyPressed(KEY_NSPIRE_DEL) || isKeyPressed(KEY_NSPIRE_U))) return ACT_UNDO;
        if (edge(9,  isKeyPressed(KEY_NSPIRE_H)))     return ACT_HINT;
        if (edge(10, isKeyPressed(KEY_NSPIRE_F)))     return ACT_FLIP;
        if (edge(11, isKeyPressed(KEY_NSPIRE_N)))     return ACT_NEXT;
        if (edge(12, isKeyPressed(KEY_NSPIRE_R)))     return ACT_RETRY;
        if (edge(13, isKeyPressed(KEY_NSPIRE_1)))     return ACT_1;
        if (edge(14, isKeyPressed(KEY_NSPIRE_2)))     return ACT_2;
        if (edge(15, isKeyPressed(KEY_NSPIRE_3)))     return ACT_3;
        if (edge(16, isKeyPressed(KEY_NSPIRE_4)))     return ACT_4;
        return ACT_NONE;
    }

    void waitRelease() {
        while (any_key_pressed()) msleep(15);
        std::memset(prev, 0, sizeof(prev));
    }
};

// ============================================================================
// Time Controls & App State
// ============================================================================

struct TimeControl {
    const char* name;
    uint32_t baseMs;
    uint32_t incMs;
};

static const TimeControl TIME_CONTROLS[] = {
    { "Untimed",    0,          0    },
    { "Bullet 1+0", 60000U,     0    },
    { "Blitz 3+2",  180000U,    2000 },
    { "Blitz 5+0",  300000U,    0    },
    { "Rapid 10+0", 600000U,    0    }
};
static constexpr int NUM_TIME_CONTROLS = 5;

enum Screen {
    SCR_MENU = 0,
    SCR_PLAY_SETUP,
    SCR_PLAY,
    SCR_OPENINGS_LIST,
    SCR_OPENING_VIEW,
    SCR_PUZZLE
};

struct MoveRecord {
    Move move;
    UndoInfo undo;
    char san[12];
};

static constexpr int BOARD_X  = 14;
static constexpr int BOARD_Y  = 16;
static constexpr int SQ_SIZE  = 26;
static constexpr int PANEL_X  = 226;
static constexpr int PANEL_W  = 92;

struct App {
    Renderer gfx;
    Engine engine;
    PuzzleBank puzzles;
    InputState input;

    char exeDir[192] = "";
    char savePath[240] = "";

    Screen screen = SCR_MENU;
    bool running = true;
    int menuCursor = 0;

    // Play / Coach setup
    Difficulty difficulty = ELO_1000;
    int tcIndex = 0;
    int playerColor = WHITE;
    bool coachMode = true;
    int setupCursor = 0;

    // Active game state
    Position pos;
    MoveRecord history[256];
    int moveCount = 0;
    bool flipped = false;
    int cursorSq = 12; // e2
    int selectedSq = -1;
    Move lastMove = nullMove();
    Move hintMove = nullMove();
    bool promoPending = false;
    int promoFrom = -1;
    int promoTo = -1;

    uint32_t clockMs[2] = { 0, 0 };
    uint32_t lastTickMs = 0;
    int flagWinner = -1; // -1 none, 0 white won on time, 1 black won on time
    bool aiThinking = false;
    int evalWhiteCp = 0;
    int mateWhite = 0;
    CoachReport lastCoach;
    bool hasCoachReport = false;
    char statusMsg[64] = "";

    // Openings state
    int openListCursor = 0;
    int openScroll = 0;
    int openIndex = 0;
    bool openDrillMode = false;
    Move openMoves[MAX_OPENING_MOVES];
    int openMoveCount = 0;
    int openStep = 0;
    char openFeedback[48] = "";

    // Puzzle state
    int puzzleIdx = 0;
    int puzzleStep = 1; // moves[0] is opponent setup move
    int puzzleStreak = 0;
    bool puzzleSolvedNow = false;
    bool puzzleFailed = false;
    char puzzleMsg[48] = "";
};

// ============================================================================
// Save / Load Progress (.tns file next to executable)
// ============================================================================

static void initPaths(App& app, const char* argv0) {
    if (argv0 && *argv0) {
        std::strncpy(app.exeDir, argv0, sizeof(app.exeDir) - 1);
        char* slash = std::strrchr(app.exeDir, '/');
        if (slash) *slash = '\0';
        else app.exeDir[0] = '\0';
    }
    if (app.exeDir[0]) {
        std::snprintf(app.savePath, sizeof(app.savePath), "%s/nspirechess.sav.tns", app.exeDir);
    } else {
        std::strcpy(app.savePath, "/documents/nspirechess.sav.tns");
    }
}

static void saveProgress(const App& app) {
    FILE* f = std::fopen(app.savePath, "wb");
    if (!f) return;
    char fen[128];
    app.pos.toFEN(fen, sizeof(fen));
    std::fprintf(f, "NSPCHESS_SAV_V1\n");
    std::fprintf(f, "DIFF=%d\nTC=%d\nCOL=%d\nCOACH=%d\n",
                 static_cast<int>(app.difficulty), app.tcIndex,
                 app.playerColor, app.coachMode ? 1 : 0);
    std::fprintf(f, "PZIDX=%d\nSTREAK=%d\n", app.puzzleIdx, app.puzzleStreak);
    std::fprintf(f, "FEN=%s\n", fen);
    std::fprintf(f, "CLKW=%u\nCLKB=%u\n",
                 static_cast<unsigned>(app.clockMs[WHITE]),
                 static_cast<unsigned>(app.clockMs[BLACK]));
    std::fclose(f);
}

static bool loadProgress(App& app, bool restoreGame) {
    FILE* f = std::fopen(app.savePath, "rb");
    if (!f) return false;
    char line[160];
    bool ok = false;
    while (std::fgets(line, sizeof(line), f)) {
        size_t len = std::strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
        if (std::strncmp(line, "DIFF=", 5) == 0) {
            int d = std::atoi(line + 5);
            if (d >= 0 && d <= 4) app.difficulty = static_cast<Difficulty>(d);
        } else if (std::strncmp(line, "TC=", 3) == 0) {
            int t = std::atoi(line + 3);
            if (t >= 0 && t < NUM_TIME_CONTROLS) app.tcIndex = t;
        } else if (std::strncmp(line, "COL=", 4) == 0) {
            app.playerColor = (std::atoi(line + 4) == BLACK) ? BLACK : WHITE;
        } else if (std::strncmp(line, "COACH=", 6) == 0) {
            app.coachMode = (std::atoi(line + 6) != 0);
        } else if (std::strncmp(line, "PZIDX=", 6) == 0) {
            int idx = std::atoi(line + 6);
            if (idx >= 0 && idx < app.puzzles.count()) app.puzzleIdx = idx;
        } else if (std::strncmp(line, "STREAK=", 7) == 0) {
            app.puzzleStreak = std::atoi(line + 7);
        } else if (restoreGame && std::strncmp(line, "FEN=", 4) == 0) {
            if (app.pos.setFEN(line + 4)) ok = true;
        } else if (restoreGame && std::strncmp(line, "CLKW=", 5) == 0) {
            app.clockMs[WHITE] = static_cast<uint32_t>(std::strtoul(line + 5, nullptr, 10));
        } else if (restoreGame && std::strncmp(line, "CLKB=", 5) == 0) {
            app.clockMs[BLACK] = static_cast<uint32_t>(std::strtoul(line + 5, nullptr, 10));
        }
    }
    std::fclose(f);
    return ok;
}

// ============================================================================
// Board Rendering (Shared by Play, Openings, and Puzzles)
// ============================================================================

static void formatClock(uint32_t ms, char* out, size_t sz) {
    uint32_t totalSec = (ms + 999U) / 1000U;
    uint32_t mins = totalSec / 60U;
    uint32_t secs = totalSec % 60U;
    std::snprintf(out, sz, "%02u:%02u", static_cast<unsigned>(mins), static_cast<unsigned>(secs));
}

static uint16_t gradeColor(MoveGrade g) {
    switch (g) {
        case GRADE_BOOK:       return COL_YELLOW;
        case GRADE_BRILLIANT:  return COL_CYAN;
        case GRADE_BEST:
        case GRADE_EXCELLENT:  return COL_GREEN;
        case GRADE_GOOD:       return COL_TEXT;
        case GRADE_INACCURACY: return COL_YELLOW;
        case GRADE_MISTAKE:    return COL_ORANGE;
        case GRADE_BLUNDER:    return COL_RED;
        default:               return COL_TEXT;
    }
}

static void drawBoard(App& app, bool showEvalBar, bool showCursor) {
    if (showEvalBar) {
        app.gfx.drawEvalBar(2, BOARD_Y, 8, SQ_SIZE * 8, app.evalWhiteCp, app.mateWhite, app.flipped);
    }

    // Precompute legal destinations from selectedSq
    bool legalTarget[64] = { false };
    bool legalCapture[64] = { false };
    if (app.selectedSq >= 0) {
        MoveList legal;
        app.pos.generateLegalMoves(legal);
        for (int i = 0; i < legal.count; ++i) {
            if (legal.moves[i].from == app.selectedSq) {
                legalTarget[legal.moves[i].to] = true;
                if (legal.moves[i].flags & FLAG_CAPTURE) legalCapture[legal.moves[i].to] = true;
            }
        }
    }

    int checkedKingSq = app.pos.inCheck() ? app.pos.kingSq[app.pos.sideToMove] : -1;

    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            int sq = makeSq(r, f);
            int dispCol = app.flipped ? (7 - f) : f;
            int dispRow = app.flipped ? r : (7 - r);
            int x = BOARD_X + dispCol * SQ_SIZE;
            int y = BOARD_Y + dispRow * SQ_SIZE;

            bool isLight = ((r + f) & 1) != 0;
            uint16_t sqCol = isLight ? COL_SQ_LIGHT : COL_SQ_DARK;

            if (!app.lastMove.isNull() && (sq == app.lastMove.from || sq == app.lastMove.to)) {
                sqCol = isLight ? COL_SQ_LAST_L : COL_SQ_LAST_D;
            }
            if (!app.hintMove.isNull() && (sq == app.hintMove.from || sq == app.hintMove.to)) {
                sqCol = COL_SQ_HINT;
            }
            if (sq == app.selectedSq) {
                sqCol = COL_SQ_SEL;
            }
            if (sq == checkedKingSq) {
                sqCol = COL_SQ_CHECK;
            }

            app.gfx.fillRect(x, y, SQ_SIZE, SQ_SIZE, sqCol);

            // Legal move hint dot or capture ring
            if (legalTarget[sq]) {
                if (legalCapture[sq]) {
                    app.gfx.drawCircle(x + SQ_SIZE / 2, y + SQ_SIZE / 2, 11, COL_ACCENT);
                } else {
                    app.gfx.fillCircle(x + SQ_SIZE / 2, y + SQ_SIZE / 2, 4, rgb565(64, 72, 64));
                }
            }

            if (app.pos.board[sq] != EMPTY) {
                app.gfx.drawPiece(x, y, app.pos.board[sq]);
            }

            if (showCursor && sq == app.cursorSq) {
                app.gfx.drawRect(x, y, SQ_SIZE, SQ_SIZE, COL_SQ_CURSOR);
                app.gfx.drawRect(x + 1, y + 1, SQ_SIZE - 2, SQ_SIZE - 2, COL_SQ_CURSOR);
            }
        }
    }

    // Coordinates (files below, ranks along top-left margin)
    for (int i = 0; i < 8; ++i) {
        char fCh[2] = { static_cast<char>('a' + (app.flipped ? (7 - i) : i)), '\0' };
        app.gfx.drawText(BOARD_X + i * SQ_SIZE + 10, BOARD_Y + SQ_SIZE * 8 + 4, fCh, COL_TEXT_DIM);

        if (!showEvalBar) {
            char rCh[2] = { static_cast<char>('1' + (app.flipped ? i : (7 - i))), '\0' };
            app.gfx.drawText(4, BOARD_Y + i * SQ_SIZE + 9, rCh, COL_TEXT_DIM);
        }
    }

    // Promotion overlay if awaiting choice
    if (app.promoPending) {
        int px = BOARD_X + 26;
        int py = BOARD_Y + 76;
        app.gfx.fillRect(px, py, 156, 54, COL_PANEL);
        app.gfx.drawRect(px, py, 156, 54, COL_YELLOW);
        app.gfx.drawTextCentered(px, py + 6, 156, "PROMOTE PAWN:", COL_YELLOW);
        app.gfx.drawTextCentered(px, py + 22, 156, "1:Queen  2:Rook", COL_TEXT);
        app.gfx.drawTextCentered(px, py + 36, 156, "3:Bishop 4:Knight", COL_TEXT);
    }
}

static void moveCursorDir(App& app, KeyAction act) {
    int r = sqRank(app.cursorSq);
    int f = sqFile(app.cursorSq);
    int dr = 0, df = 0;
    if (act == ACT_UP)    dr = app.flipped ? -1 : 1;
    if (act == ACT_DOWN)  dr = app.flipped ? 1 : -1;
    if (act == ACT_LEFT)  df = app.flipped ? 1 : -1;
    if (act == ACT_RIGHT) df = app.flipped ? -1 : 1;
    r = (r + dr + 8) & 7;
    f = (f + df + 8) & 7;
    app.cursorSq = makeSq(r, f);
}

// Returns true if a legal move was completed and written to outMove
static bool handleBoardSquareSelection(App& app, KeyAction act, Move& outMove) {
    if (app.promoPending) {
        int promo = 0;
        if (act == ACT_1 || act == ACT_OK) promo = QUEEN;
        else if (act == ACT_2) promo = ROOK;
        else if (act == ACT_3) promo = BISHOP;
        else if (act == ACT_4) promo = KNIGHT;
        else if (act == ACT_ESC) {
            app.promoPending = false;
            app.selectedSq = -1;
            return false;
        }
        if (promo != 0) {
            app.promoPending = false;
            bool ok = app.pos.findLegalMove(app.promoFrom, app.promoTo, promo, outMove);
            app.selectedSq = -1;
            return ok;
        }
        return false;
    }

    if (act == ACT_UP || act == ACT_DOWN || act == ACT_LEFT || act == ACT_RIGHT) {
        moveCursorDir(app, act);
        return false;
    }
    if (act != ACT_OK) return false;

    int sq = app.cursorSq;
    uint8_t pc = app.pos.board[sq];

    if (app.selectedSq < 0) {
        if (pc != EMPTY && pieceColor(pc) == app.pos.sideToMove) {
            app.selectedSq = sq;
        }
        return false;
    }

    if (sq == app.selectedSq) {
        app.selectedSq = -1;
        return false;
    }

    // Re-select another friendly piece
    if (pc != EMPTY && pieceColor(pc) == app.pos.sideToMove) {
        app.selectedSq = sq;
        return false;
    }

    // Check normal legal move first (promo == 0), then pawn promotion (promo == QUEEN)
    Move testM;
    if (app.pos.findLegalMove(app.selectedSq, sq, 0, testM) ||
        app.pos.findLegalMove(app.selectedSq, sq, QUEEN, testM)) {
        if (testM.promo != 0) {
            app.promoPending = true;
            app.promoFrom = app.selectedSq;
            app.promoTo = sq;
            return false;
        }
        outMove = testM;
        app.selectedSq = -1;
        return true;
    }

    app.selectedSq = -1;
    return false;
}

// ============================================================================
// Mode Starters
// ============================================================================

static void startPlayGame(App& app, bool fromSaved) {
    app.engine.clearTables();
    app.moveCount = 0;
    app.selectedSq = -1;
    app.lastMove = nullMove();
    app.hintMove = nullMove();
    app.promoPending = false;
    app.flagWinner = -1;
    app.aiThinking = false;
    app.hasCoachReport = false;
    app.evalWhiteCp = 0;
    app.mateWhite = 0;
    app.statusMsg[0] = '\0';

    if (!fromSaved) {
        app.pos.setStartPos();
        uint32_t base = TIME_CONTROLS[app.tcIndex].baseMs;
        app.clockMs[WHITE] = base;
        app.clockMs[BLACK] = base;
    }

    app.flipped = (app.playerColor == BLACK);
    app.cursorSq = (app.playerColor == WHITE) ? 12 : 52;
    app.lastTickMs = getPlatformMs();
    app.screen = SCR_PLAY;
}

static void startOpening(App& app, int idx, bool drill) {
    app.openIndex = idx;
    app.openDrillMode = drill;
    app.openMoveCount = loadOpeningMoves(idx, app.openMoves, MAX_OPENING_MOVES);
    app.pos.setStartPos();
    app.openStep = 0;
    app.selectedSq = -1;
    app.lastMove = nullMove();
    app.hintMove = nullMove();
    app.promoPending = false;
    const Opening& op = getOpening(idx);
    app.flipped = (op.defaultSide == BLACK);
    app.cursorSq = app.flipped ? 52 : 12;
    std::strcpy(app.openFeedback, drill ? "Play the theory move!" : "Left/Right to step");

    // If drilling as Black, automatically play White's move 1
    if (drill && op.defaultSide == BLACK && app.openMoveCount > 0) {
        UndoInfo u;
        app.pos.makeMove(app.openMoves[0], u);
        app.lastMove = app.openMoves[0];
        app.openStep = 1;
    }
    app.screen = SCR_OPENING_VIEW;
}

static void loadPuzzleAt(App& app, int idx) {
    if (app.puzzles.count() == 0) return;
    if (idx < 0 || idx >= app.puzzles.count()) idx = 0;
    app.puzzleIdx = idx;
    const Puzzle* pz = app.puzzles.get(idx);
    if (!pz) return;

    app.pos.setFEN(pz->fen);
    UndoInfo u;
    app.pos.makeMove(pz->moves[0], u); // Opponent's setup move
    app.lastMove = pz->moves[0];
    app.hintMove = nullMove();
    app.selectedSq = -1;
    app.promoPending = false;
    app.puzzleStep = 1;
    app.puzzleSolvedNow = false;
    app.puzzleFailed = false;
    app.flipped = (app.pos.sideToMove == BLACK);
    app.cursorSq = app.lastMove.to;
    std::snprintf(app.puzzleMsg, sizeof(app.puzzleMsg), "%s to move!",
                  app.pos.sideToMove == WHITE ? "White" : "Black");
}

// ============================================================================
// Screen Updates & Renders
// ============================================================================

static void updateAndDrawMenu(App& app, KeyAction act) {
    static const char* ITEMS[6] = {
        "Play vs AI (100-2000)",
        "Coach Analysis Mode",
        "Tactical Puzzles",
        "Openings Study & Drill",
        "Resume Saved Game",
        "Quit"
    };

    if (act == ACT_UP)   app.menuCursor = (app.menuCursor + 5) % 6;
    if (act == ACT_DOWN) app.menuCursor = (app.menuCursor + 1) % 6;
    if (act == ACT_ESC)  { app.running = false; return; }

    if (act == ACT_OK) {
        if (app.menuCursor == 0) {
            app.coachMode = false;
            app.setupCursor = 0;
            app.screen = SCR_PLAY_SETUP;
            return;
        } else if (app.menuCursor == 1) {
            app.coachMode = true;
            app.setupCursor = 0;
            app.screen = SCR_PLAY_SETUP;
            return;
        } else if (app.menuCursor == 2) {
            loadPuzzleAt(app, app.puzzleIdx);
            app.screen = SCR_PUZZLE;
            return;
        } else if (app.menuCursor == 3) {
            app.screen = SCR_OPENINGS_LIST;
            return;
        } else if (app.menuCursor == 4) {
            if (loadProgress(app, true)) {
                startPlayGame(app, true);
            } else {
                startPlayGame(app, false);
            }
            return;
        } else if (app.menuCursor == 5) {
            app.running = false;
            return;
        }
    }

    app.gfx.clear(COL_BG);
    app.gfx.fillRect(0, 0, SCREEN_W, 44, COL_PANEL);
    app.gfx.drawHLine(0, 44, SCREEN_W, COL_ACCENT);
    app.gfx.drawTextCentered(0, 8, SCREEN_W, "NSPIRECHESS PRO", COL_WHITE, 2);
    app.gfx.drawTextCentered(0, 29, SCREEN_W, "TI-Nspire CX II  |  ~2000 Elo Engine", COL_TEXT_DIM, 1);

    for (int i = 0; i < 6; ++i) {
        int y = 56 + i * 25;
        bool sel = (i == app.menuCursor);
        app.gfx.fillRect(28, y, 264, 21, sel ? COL_ACCENT : COL_PANEL);
        app.gfx.drawRect(28, y, 264, 21, sel ? COL_WHITE : COL_BORDER);
        app.gfx.drawTextCentered(28, y + 7, 264, ITEMS[i], sel ? COL_BLACK : COL_TEXT, 1);
    }

    char foot[64];
    std::snprintf(foot, sizeof(foot), "Puzzles: %d (%s)  |  Openings: %d",
                  app.puzzles.count(),
                  app.puzzles.hasExternalPack() ? "Pack OK" : "Built-in",
                  getOpeningCount());
    app.gfx.drawTextCentered(0, 216, SCREEN_W, foot, COL_TEXT_DIM, 1);
    app.gfx.drawTextCentered(0, 228, SCREEN_W, "Arrows:Move  Enter:Select  Esc:Quit", COL_TEXT_DIM, 1);
}

static void updateAndDrawPlaySetup(App& app, KeyAction act) {
    if (act == ACT_ESC) { app.screen = SCR_MENU; return; }
    if (act == ACT_UP)   app.setupCursor = (app.setupCursor + 4) % 5;
    if (act == ACT_DOWN) app.setupCursor = (app.setupCursor + 1) % 5;

    int delta = (act == ACT_RIGHT) ? 1 : ((act == ACT_LEFT) ? -1 : 0);
    if (delta != 0) {
        if (app.setupCursor == 0) {
            app.difficulty = static_cast<Difficulty>((static_cast<int>(app.difficulty) + delta + 5) % 5);
        } else if (app.setupCursor == 1) {
            app.tcIndex = (app.tcIndex + delta + NUM_TIME_CONTROLS) % NUM_TIME_CONTROLS;
        } else if (app.setupCursor == 2) {
            app.playerColor ^= 1;
        } else if (app.setupCursor == 3) {
            app.coachMode = !app.coachMode;
        }
    }

    if (act == ACT_OK) {
        if (app.setupCursor == 4) {
            startPlayGame(app, false);
            return;
        } else {
            // Cycle setting on Enter too
            if (app.setupCursor == 0) app.difficulty = static_cast<Difficulty>((app.difficulty + 1) % 5);
            else if (app.setupCursor == 1) app.tcIndex = (app.tcIndex + 1) % NUM_TIME_CONTROLS;
            else if (app.setupCursor == 2) app.playerColor ^= 1;
            else if (app.setupCursor == 3) app.coachMode = !app.coachMode;
        }
    }

    app.gfx.clear(COL_BG);
    app.gfx.fillRect(0, 0, SCREEN_W, 34, COL_PANEL);
    app.gfx.drawHLine(0, 34, SCREEN_W, COL_ACCENT);
    app.gfx.drawTextCentered(0, 12, SCREEN_W,
                             app.coachMode ? "COACH GAME SETUP" : "PLAY VS AI SETUP", COL_WHITE, 1);

    const char* labels[4] = { "AI Level:", "Time Control:", "Play As:", "Coach Analysis:" };
    const char* values[4] = {
        Engine::difficultyName(app.difficulty),
        TIME_CONTROLS[app.tcIndex].name,
        (app.playerColor == WHITE) ? "White" : "Black",
        app.coachMode ? "ON (Grades + Eval)" : "OFF"
    };

    for (int i = 0; i < 4; ++i) {
        int y = 50 + i * 30;
        bool sel = (i == app.setupCursor);
        app.gfx.fillRect(20, y, 280, 24, sel ? COL_PANEL_ALT : COL_PANEL);
        app.gfx.drawRect(20, y, 280, 24, sel ? COL_SQ_CURSOR : COL_BORDER);
        app.gfx.drawText(28, y + 8, labels[i], COL_TEXT_DIM);
        app.gfx.drawText(132, y + 8, values[i], sel ? COL_YELLOW : COL_TEXT);
    }

    bool startSel = (app.setupCursor == 4);
    app.gfx.fillRect(70, 182, 180, 28, startSel ? COL_ACCENT : COL_PANEL);
    app.gfx.drawRect(70, 182, 180, 28, startSel ? COL_WHITE : COL_BORDER);
    app.gfx.drawTextCentered(70, 192, 180, "START GAME", startSel ? COL_BLACK : COL_TEXT);
    app.gfx.drawTextCentered(0, 224, SCREEN_W, "Left/Right:Change  Enter:Start  Esc:Back", COL_TEXT_DIM);
}

static void recordAndApplyPlayMove(App& app, Move m) {
    char san[12];
    moveToSAN(app.pos, m, san);
    UndoInfo u;
    app.pos.makeMove(m, u);
    if (app.moveCount < 256) {
        app.history[app.moveCount].move = m;
        app.history[app.moveCount].undo = u;
        std::snprintf(app.history[app.moveCount].san,
                      sizeof(app.history[app.moveCount].san), "%s", san);
        ++app.moveCount;
    }
    app.lastMove = m;
    app.hintMove = nullMove();

    // Add clock increment to the side that just moved
    if (TIME_CONTROLS[app.tcIndex].baseMs > 0) {
        int mover = app.pos.sideToMove ^ 1;
        app.clockMs[mover] += TIME_CONTROLS[app.tcIndex].incMs;
    }
}

static void drawPlaySidebar(App& app, GameState gs) {
    app.gfx.fillRect(PANEL_X, 4, PANEL_W, 232, COL_PANEL);
    app.gfx.drawRect(PANEL_X, 4, PANEL_W, 232, COL_BORDER);

    int topColor = app.flipped ? WHITE : BLACK;
    int botColor = app.flipped ? BLACK : WHITE;

    // Top player & clock
    app.gfx.drawText(PANEL_X + 4, 8, (topColor == app.playerColor) ? "YOU" : Engine::difficultyName(app.difficulty), COL_TEXT_DIM);
    if (TIME_CONTROLS[app.tcIndex].baseMs > 0) {
        char cbuf[16];
        formatClock(app.clockMs[topColor], cbuf, sizeof(cbuf));
        app.gfx.fillRect(PANEL_X + 4, 18, PANEL_W - 8, 14, (app.pos.sideToMove == topColor) ? COL_PANEL_ALT : COL_BG);
        app.gfx.drawText(PANEL_X + 8, 21, cbuf, (app.clockMs[topColor] < 15000U) ? COL_RED : COL_WHITE);
    }

    // Eval / Opening / Status box
    int yMid = 38;
    if (app.coachMode) {
        char evBuf[24];
        if (app.mateWhite != 0) {
            std::snprintf(evBuf, sizeof(evBuf), "Eval: M%d", std::abs(app.mateWhite));
        } else {
            int cp = app.evalWhiteCp;
            char sign = (cp >= 0) ? '+' : '-';
            int acp = std::abs(cp);
            std::snprintf(evBuf, sizeof(evBuf), "Eval:%c%d.%d", sign, acp / 100, (acp % 100) / 10);
        }
        app.gfx.drawText(PANEL_X + 4, yMid, evBuf, COL_CYAN);
        yMid += 12;

        if (app.hasCoachReport) {
            app.gfx.drawText(PANEL_X + 4, yMid, Engine::gradeName(app.lastCoach.grade),
                             gradeColor(app.lastCoach.grade));
            yMid += 11;
            app.gfx.drawTextWrapped(PANEL_X + 4, yMid, PANEL_W - 8, app.lastCoach.comment, COL_TEXT, 4);
            yMid += 40;
        }
    } else {
        const char* opName = detectOpeningName(app.pos);
        if (opName) {
            app.gfx.drawTextWrapped(PANEL_X + 4, yMid, PANEL_W - 8, opName, COL_YELLOW, 2);
            yMid += 22;
        }
    }

    // Recent move history
    app.gfx.drawHLine(PANEL_X + 2, 108, PANEL_W - 4, COL_BORDER);
    app.gfx.drawText(PANEL_X + 4, 112, "Moves:", COL_TEXT_DIM);
    int totalPairs = (app.moveCount + 1) / 2;
    int startPair = (totalPairs > 6) ? (totalPairs - 6) : 0;
    for (int p = startPair; p < totalPairs; ++p) {
        int row = p - startPair;
        int iW = p * 2;
        int iB = iW + 1;
        char line[20];
        if (iB < app.moveCount) {
            std::snprintf(line, sizeof(line), "%d.%s %s", p + 1, app.history[iW].san, app.history[iB].san);
        } else {
            std::snprintf(line, sizeof(line), "%d.%s", p + 1, app.history[iW].san);
        }
        app.gfx.drawText(PANEL_X + 4, 123 + row * 10, line, COL_TEXT);
    }

    // Game-over or Thinking banner
    app.gfx.drawHLine(PANEL_X + 2, 186, PANEL_W - 4, COL_BORDER);
    if (app.aiThinking) {
        app.gfx.drawText(PANEL_X + 4, 190, "AI thinking..", COL_YELLOW);
    } else if (app.flagWinner >= 0) {
        app.gfx.drawText(PANEL_X + 4, 190, (app.flagWinner == WHITE) ? "White on time!" : "Black on time!", COL_RED);
    } else if (gs != STATE_PLAYING) {
        const char* msg = "Draw!";
        if (gs == STATE_CHECKMATE_WHITE_WINS) msg = "White Mates!";
        else if (gs == STATE_CHECKMATE_BLACK_WINS) msg = "Black Mates!";
        else if (gs == STATE_STALEMATE) msg = "Stalemate!";
        app.gfx.drawText(PANEL_X + 4, 190, msg, COL_YELLOW);
    } else if (app.statusMsg[0]) {
        app.gfx.drawText(PANEL_X + 4, 190, app.statusMsg, COL_CYAN);
    } else {
        app.gfx.drawText(PANEL_X + 4, 190, "H:Hint U:Undo", COL_TEXT_DIM);
        app.gfx.drawText(PANEL_X + 4, 200, "F:Flip Esc:Menu", COL_TEXT_DIM);
    }

    // Bottom clock
    if (TIME_CONTROLS[app.tcIndex].baseMs > 0) {
        char cbuf[16];
        formatClock(app.clockMs[botColor], cbuf, sizeof(cbuf));
        app.gfx.fillRect(PANEL_X + 4, 214, PANEL_W - 8, 16, (app.pos.sideToMove == botColor) ? COL_PANEL_ALT : COL_BG);
        app.gfx.drawText(PANEL_X + 8, 218, cbuf, (app.clockMs[botColor] < 15000U) ? COL_RED : COL_WHITE);
    }
}

static void updateAndDrawPlay(App& app, KeyAction act) {
    if (act == ACT_ESC && !app.promoPending) {
        saveProgress(app);
        app.screen = SCR_MENU;
        return;
    }
    if (act == ACT_FLIP) app.flipped = !app.flipped;

    GameState gs = app.pos.getGameState();
    bool gameOver = (gs != STATE_PLAYING) || (app.flagWinner >= 0);

    // Update live clocks
    uint32_t now = getPlatformMs();
    uint32_t dt = now - app.lastTickMs;
    if (dt > 500U) dt = 500U;
    app.lastTickMs = now;

    if (!gameOver && TIME_CONTROLS[app.tcIndex].baseMs > 0) {
        int stm = app.pos.sideToMove;
        if (app.clockMs[stm] <= dt) {
            app.clockMs[stm] = 0;
            app.flagWinner = stm ^ 1;
            gameOver = true;
        } else {
            app.clockMs[stm] -= dt;
        }
    }

    // Undo (reverts back to player's turn)
    if (act == ACT_UNDO && app.moveCount > 0) {
        int plies = (app.pos.sideToMove == app.playerColor && app.moveCount >= 2) ? 2 : 1;
        for (int i = 0; i < plies && app.moveCount > 0; ++i) {
            --app.moveCount;
            app.pos.unmakeMove(app.history[app.moveCount].move, app.history[app.moveCount].undo);
        }
        app.lastMove = (app.moveCount > 0) ? app.history[app.moveCount - 1].move : nullMove();
        app.selectedSq = -1;
        app.hintMove = nullMove();
        app.flagWinner = -1;
        app.statusMsg[0] = '\0';
        gs = app.pos.getGameState();
        gameOver = false;
    }

    // Hint (Coach suggests best move)
    if (act == ACT_HINT && !gameOver && app.pos.sideToMove == app.playerColor) {
        SearchResult h = app.engine.getHint(app.pos);
        app.hintMove = h.bestMove;
        char san[12];
        moveToSAN(app.pos, h.bestMove, san);
        std::snprintf(app.statusMsg, sizeof(app.statusMsg), "Hint: %s", san);
    }

    // Human move input
    if (!gameOver && app.pos.sideToMove == app.playerColor) {
        Move userMove;
        if (handleBoardSquareSelection(app, act, userMove)) {
            app.statusMsg[0] = '\0';
            Position before = app.pos;
            bool isBook = isOpeningBookMove(before, userMove);
            recordAndApplyPlayMove(app, userMove);

            if (app.coachMode) {
                app.lastCoach = app.engine.analyzeUserMove(before, userMove, isBook);
                app.hasCoachReport = true;
                app.evalWhiteCp = app.lastCoach.evalAfterWhite;
                app.mateWhite = app.lastCoach.mateAfterWhite;
            }
            gs = app.pos.getGameState();
            gameOver = (gs != STATE_PLAYING);
        }
    }

    // Render frame before AI thinks so user sees their own move immediately
    app.gfx.clear(COL_BG);
    app.gfx.drawText(BOARD_X, 4, app.coachMode ? "COACH MODE" : Engine::difficultyName(app.difficulty), COL_TEXT);
    drawBoard(app, app.coachMode, true);
    drawPlaySidebar(app, gs);

    // AI Turn
    if (!gameOver && app.pos.sideToMove != app.playerColor) {
        app.aiThinking = true;
        drawPlaySidebar(app, gs);
        app.gfx.present();

        uint32_t tStart = getPlatformMs();
        Move aiMove = nullMove();
        bool usedBook = false;

        // Higher-rated bots use opening book early for realistic openings
        if (app.difficulty >= ELO_1500 && app.moveCount < 10) {
            usedBook = findOpeningBookReply(app.pos, aiMove, tStart ^ static_cast<uint32_t>(app.moveCount));
        }

        if (!usedBook) {
            SearchResult res = app.engine.chooseMove(
                app.pos, app.difficulty,
                app.clockMs[app.pos.sideToMove],
                TIME_CONTROLS[app.tcIndex].incMs
            );
            aiMove = res.bestMove;
            app.evalWhiteCp = res.whiteScoreCp;
            app.mateWhite = (app.pos.sideToMove == WHITE) ? res.mateIn : -res.mateIn;
        }

        uint32_t elapsed = getPlatformMs() - tStart;
        if (TIME_CONTROLS[app.tcIndex].baseMs > 0) {
            int aiCol = app.pos.sideToMove;
            app.clockMs[aiCol] = (app.clockMs[aiCol] > elapsed) ? (app.clockMs[aiCol] - elapsed) : 0;
        }

        if (!aiMove.isNull()) {
            recordAndApplyPlayMove(app, aiMove);
        }
        app.aiThinking = false;
        app.lastTickMs = getPlatformMs();
        gs = app.pos.getGameState();

        // Redraw with AI's reply
        app.gfx.clear(COL_BG);
        app.gfx.drawText(BOARD_X, 4, app.coachMode ? "COACH MODE" : Engine::difficultyName(app.difficulty), COL_TEXT);
        drawBoard(app, app.coachMode, true);
        drawPlaySidebar(app, gs);
    }
}

static void updateAndDrawOpeningsList(App& app, KeyAction act) {
    int total = getOpeningCount();
    if (act == ACT_ESC)  { app.screen = SCR_MENU; return; }
    if (act == ACT_UP)   app.openListCursor = (app.openListCursor + total - 1) % total;
    if (act == ACT_DOWN) app.openListCursor = (app.openListCursor + 1) % total;

    if (app.openListCursor < app.openScroll) app.openScroll = app.openListCursor;
    if (app.openListCursor >= app.openScroll + 8) app.openScroll = app.openListCursor - 7;

    if (act == ACT_OK)  { startOpening(app, app.openListCursor, false); return; }
    if (act == ACT_TAB) { startOpening(app, app.openListCursor, true);  return; }

    app.gfx.clear(COL_BG);
    app.gfx.fillRect(0, 0, SCREEN_W, 28, COL_PANEL);
    app.gfx.drawHLine(0, 28, SCREEN_W, COL_ACCENT);
    app.gfx.drawText(8, 10, "POPULAR OPENINGS LIBRARY", COL_WHITE);

    for (int i = 0; i < 8 && (app.openScroll + i) < total; ++i) {
        int idx = app.openScroll + i;
        const Opening& op = getOpening(idx);
        int y = 34 + i * 22;
        bool sel = (idx == app.openListCursor);
        app.gfx.fillRect(8, y, 304, 20, sel ? COL_ACCENT : COL_PANEL);
        app.gfx.drawRect(8, y, 304, 20, sel ? COL_WHITE : COL_BORDER);

        char rowTxt[48];
        std::snprintf(rowTxt, sizeof(rowTxt), "%s  %s", op.eco, op.name);
        app.gfx.drawText(14, y + 6, rowTxt, sel ? COL_BLACK : COL_TEXT);
        app.gfx.drawText(254, y + 6, op.category, sel ? COL_BLACK : COL_TEXT_DIM);
    }

    app.gfx.drawTextCentered(0, 214, SCREEN_W, "Enter: Study Step-by-Step   Tab: Practice Drill", COL_YELLOW);
    app.gfx.drawTextCentered(0, 226, SCREEN_W, "Arrows: Browse   Esc: Back", COL_TEXT_DIM);
}

static void updateAndDrawOpeningView(App& app, KeyAction act) {
    const Opening& op = getOpening(app.openIndex);
    if (act == ACT_ESC && !app.promoPending) { app.screen = SCR_OPENINGS_LIST; return; }
    if (act == ACT_FLIP) app.flipped = !app.flipped;

    if (!app.openDrillMode) {
        // Visual Study Mode: step forward/backward
        if (act == ACT_RIGHT && app.openStep < app.openMoveCount) {
            UndoInfo u;
            app.pos.makeMove(app.openMoves[app.openStep], u);
            app.lastMove = app.openMoves[app.openStep];
            ++app.openStep;
        } else if (act == ACT_LEFT && app.openStep > 0) {
            app.pos.setStartPos();
            --app.openStep;
            for (int i = 0; i < app.openStep; ++i) {
                UndoInfo u;
                app.pos.makeMove(app.openMoves[i], u);
            }
            app.lastMove = (app.openStep > 0) ? app.openMoves[app.openStep - 1] : nullMove();
        } else if (act == ACT_TAB) {
            startOpening(app, app.openIndex, true);
            return;
        }
    } else {
        // Interactive Drill Mode
        if (act == ACT_RETRY) { startOpening(app, app.openIndex, true); return; }
        if (act == ACT_HINT && app.openStep < app.openMoveCount) {
            app.hintMove = app.openMoves[app.openStep];
            char san[12], coord[12];
            formatMoveDual(app.pos, app.hintMove, san, sizeof(san), coord, sizeof(coord));
            std::snprintf(app.openFeedback, sizeof(app.openFeedback), "Try %s (%s)", san, coord);
        }
        if (app.openStep < app.openMoveCount) {
            Move m;
            if (handleBoardSquareSelection(app, act, m)) {
                if (m == app.openMoves[app.openStep]) {
                    UndoInfo u;
                    app.pos.makeMove(m, u);
                    app.lastMove = m;
                    app.hintMove = nullMove();
                    ++app.openStep;
                    if (app.openStep < app.openMoveCount) {
                        UndoInfo u2;
                        app.pos.makeMove(app.openMoves[app.openStep], u2);
                        app.lastMove = app.openMoves[app.openStep];
                        ++app.openStep;
                    }
                    std::strcpy(app.openFeedback,
                                (app.openStep >= app.openMoveCount) ? "Line Complete!" : "Correct! Next move");
                } else {
                    std::strcpy(app.openFeedback, "Not theory! H=Hint");
                }
            }
        }
    }

    app.gfx.clear(COL_BG);
    app.gfx.drawText(BOARD_X, 4, op.name, COL_YELLOW);
    drawBoard(app, false, app.openDrillMode);

    // Sidebar: step-by-step SAN + coordinates + summary
    app.gfx.fillRect(PANEL_X, 4, PANEL_W, 232, COL_PANEL);
    app.gfx.drawRect(PANEL_X, 4, PANEL_W, 232, COL_BORDER);

    char hdr[20];
    std::snprintf(hdr, sizeof(hdr), "%s %d/%d", app.openDrillMode ? "DRILL" : "STUDY",
                  app.openStep, app.openMoveCount);
    app.gfx.drawText(PANEL_X + 4, 8, hdr, COL_CYAN);

    // Current move in both SAN and coordinate notation
    if (app.openStep > 0) {
        Position prev;
        prev.setStartPos();
        for (int i = 0; i < app.openStep - 1; ++i) {
            UndoInfo u;
            prev.makeMove(app.openMoves[i], u);
        }
        char san[12], coord[12];
        formatMoveDual(prev, app.openMoves[app.openStep - 1], san, sizeof(san), coord, sizeof(coord));
        char who[20];
        std::snprintf(who, sizeof(who), "%s: %s", ((app.openStep - 1) % 2 == 0) ? "W" : "B", san);
        app.gfx.drawText(PANEL_X + 4, 22, who, COL_WHITE);
        app.gfx.drawText(PANEL_X + 4, 33, coord, COL_GREEN);
    } else {
        app.gfx.drawText(PANEL_X + 4, 22, "Start Pos", COL_TEXT_DIM);
    }

    app.gfx.drawHLine(PANEL_X + 2, 46, PANEL_W - 4, COL_BORDER);
    app.gfx.drawTextWrapped(PANEL_X + 4, 50, PANEL_W - 8, op.summary, COL_TEXT_DIM, 4);

    // Move list (SAN)
    app.gfx.drawHLine(PANEL_X + 2, 90, PANEL_W - 4, COL_BORDER);
    Position walk;
    walk.setStartPos();
    int totalPairs = (app.openMoveCount + 1) / 2;
    int startPair = (app.openStep / 2 > 4) ? (app.openStep / 2 - 4) : 0;
    for (int i = 0; i < startPair * 2 && i < app.openMoveCount; ++i) {
        UndoInfo u; walk.makeMove(app.openMoves[i], u);
    }
    for (int p = startPair; p < totalPairs && (p - startPair) < 8; ++p) {
        char sW[12] = "", sB[12] = "";
        int iW = p * 2, iB = iW + 1;
        if (iW < app.openMoveCount) {
            moveToSAN(walk, app.openMoves[iW], sW);
            UndoInfo u; walk.makeMove(app.openMoves[iW], u);
        }
        if (iB < app.openMoveCount) {
            moveToSAN(walk, app.openMoves[iB], sB);
            UndoInfo u; walk.makeMove(app.openMoves[iB], u);
        }
        char line[20];
        std::snprintf(line, sizeof(line), "%d.%s %s", p + 1, sW, sB);
        uint16_t col = ((p * 2) < app.openStep) ? COL_TEXT : COL_TEXT_DIM;
        app.gfx.drawText(PANEL_X + 4, 94 + (p - startPair) * 10, line, col);
    }

    app.gfx.drawHLine(PANEL_X + 2, 180, PANEL_W - 4, COL_BORDER);
    app.gfx.drawTextWrapped(PANEL_X + 4, 184, PANEL_W - 8, app.openFeedback, COL_YELLOW, 2);
    app.gfx.drawText(PANEL_X + 4, 210, app.openDrillMode ? "H:Hint R:Reset" : "L/R:Step", COL_TEXT_DIM);
    app.gfx.drawText(PANEL_X + 4, 221, app.openDrillMode ? "Esc:List" : "Tab:Drill", COL_TEXT_DIM);
}

static void updateAndDrawPuzzle(App& app, KeyAction act) {
    if (act == ACT_ESC && !app.promoPending) {
        saveProgress(app);
        app.screen = SCR_MENU;
        return;
    }
    const Puzzle* pz = app.puzzles.get(app.puzzleIdx);
    if (!pz) { app.screen = SCR_MENU; return; }

    if (act == ACT_NEXT) {
        int nxt = app.puzzles.findNextUnsolved(app.puzzleIdx);
        loadPuzzleAt(app, nxt);
        return;
    }
    if (act == ACT_RETRY) {
        loadPuzzleAt(app, app.puzzleIdx);
        return;
    }
    if (act == ACT_FLIP) app.flipped = !app.flipped;
    if (act == ACT_HINT && !app.puzzleSolvedNow && app.puzzleStep < pz->moveCount) {
        app.hintMove = pz->moves[app.puzzleStep];
        char san[12];
        moveToSAN(app.pos, app.hintMove, san);
        std::snprintf(app.puzzleMsg, sizeof(app.puzzleMsg), "Hint: %s", san);
    }

    if (!app.puzzleSolvedNow && app.puzzleStep < pz->moveCount) {
        Move userMove;
        if (handleBoardSquareSelection(app, act, userMove)) {
            Move expected = pz->moves[app.puzzleStep];

            // Accept either the exact forced line OR any immediate checkmate
            Position testPos = app.pos;
            UndoInfo tu;
            testPos.makeMove(userMove, tu);
            GameState tgs = testPos.getGameState();
            bool isMate = (tgs == STATE_CHECKMATE_WHITE_WINS || tgs == STATE_CHECKMATE_BLACK_WINS);

            if (userMove == expected || isMate) {
                UndoInfo u;
                app.pos.makeMove(userMove, u);
                app.lastMove = userMove;
                app.hintMove = nullMove();
                app.puzzleFailed = false;
                ++app.puzzleStep;

                if (isMate || app.puzzleStep >= pz->moveCount) {
                    app.puzzleSolvedNow = true;
                    app.puzzles.markSolved(app.puzzleIdx);
                    ++app.puzzleStreak;
                    std::strcpy(app.puzzleMsg, "SOLVED! N:Next");
                } else {
                    // Opponent's forced reply
                    UndoInfo u2;
                    app.pos.makeMove(pz->moves[app.puzzleStep], u2);
                    app.lastMove = pz->moves[app.puzzleStep];
                    ++app.puzzleStep;
                    std::strcpy(app.puzzleMsg, "Good! Keep going");
                }
            } else {
                app.puzzleFailed = true;
                app.puzzleStreak = 0;
                std::strcpy(app.puzzleMsg, "Wrong! Try again");
            }
        }
    }

    app.gfx.clear(COL_BG);
    char topTitle[40];
    std::snprintf(topTitle, sizeof(topTitle), "PUZZLE #%d/%d  (%u)",
                  app.puzzleIdx + 1, app.puzzles.count(), static_cast<unsigned>(pz->rating));
    app.gfx.drawText(BOARD_X, 4, topTitle, COL_WHITE);
    drawBoard(app, false, true);

    // Sidebar
    app.gfx.fillRect(PANEL_X, 4, PANEL_W, 232, COL_PANEL);
    app.gfx.drawRect(PANEL_X, 4, PANEL_W, 232, COL_BORDER);

    app.gfx.drawText(PANEL_X + 4, 10, "THEME:", COL_TEXT_DIM);
    app.gfx.drawTextWrapped(PANEL_X + 4, 21, PANEL_W - 8, pz->theme, COL_YELLOW, 2);

    char stat1[20], stat2[20];
    std::snprintf(stat1, sizeof(stat1), "Rating: %u", static_cast<unsigned>(pz->rating));
    std::snprintf(stat2, sizeof(stat2), "Streak: %d", app.puzzleStreak);
    app.gfx.drawText(PANEL_X + 4, 46, stat1, COL_CYAN);
    app.gfx.drawText(PANEL_X + 4, 58, stat2, COL_GREEN);

    char solv[20];
    std::snprintf(solv, sizeof(solv), "Done: %d/%d", app.puzzles.solvedCount(), app.puzzles.count());
    app.gfx.drawText(PANEL_X + 4, 72, solv, COL_TEXT);

    app.gfx.drawHLine(PANEL_X + 2, 90, PANEL_W - 4, COL_BORDER);
    uint16_t msgCol = app.puzzleSolvedNow ? COL_GREEN : (app.puzzleFailed ? COL_RED : COL_TEXT);
    app.gfx.drawTextWrapped(PANEL_X + 4, 98, PANEL_W - 8, app.puzzleMsg, msgCol, 3);

    app.gfx.drawHLine(PANEL_X + 2, 165, PANEL_W - 4, COL_BORDER);
    app.gfx.drawText(PANEL_X + 4, 172, "Enter: Move", COL_TEXT_DIM);
    app.gfx.drawText(PANEL_X + 4, 184, "H: Hint", COL_TEXT_DIM);
    app.gfx.drawText(PANEL_X + 4, 196, "R: Retry", COL_TEXT_DIM);
    app.gfx.drawText(PANEL_X + 4, 208, "N: Next", COL_TEXT_DIM);
    app.gfx.drawText(PANEL_X + 4, 220, "Esc: Menu", COL_TEXT_DIM);
}

// ============================================================================
// Entry Point
// ============================================================================

int main(int argc, char* argv[]) {
    if (!has_colors) {
        show_msgbox("NspireChess Pro", "Color TI-Nspire CX / CX II required.");
        return 0;
    }

    initZobrist();

    App* app = new App();
    if (!app || !app->gfx.init()) {
        delete app;
        return 1;
    }

    initPaths(*app, (argc > 0) ? argv[0] : "");
    app->engine.setClockCallback(getPlatformMs);
    app->engine.seedRng(getPlatformMs() ^ 0xA5A55A5AU);
    app->puzzles.load(app->exeDir);
    loadProgress(*app, false);
    app->input.waitRelease();

    while (app->running) {
        KeyAction act = app->input.poll();

        switch (app->screen) {
            case SCR_MENU:          updateAndDrawMenu(*app, act); break;
            case SCR_PLAY_SETUP:    updateAndDrawPlaySetup(*app, act); break;
            case SCR_PLAY:          updateAndDrawPlay(*app, act); break;
            case SCR_OPENINGS_LIST: updateAndDrawOpeningsList(*app, act); break;
            case SCR_OPENING_VIEW:  updateAndDrawOpeningView(*app, act); break;
            case SCR_PUZZLE:        updateAndDrawPuzzle(*app, act); break;
        }

        app->gfx.present();
        msleep(16);
        gFallbackMs += 16;
    }

    saveProgress(*app);
    app->gfx.shutdown();
    delete app;
    return 0;
}