#include "openings.h"
#include <cstring>
#include <cstdio>

namespace Chess {

static const Opening OPENINGS[] = {
    {
        "Italian: Giuoco Piano",
        "C50", "1. e4 e5",
        "Fast development targeting f7 and central d4 push.",
        "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8",
        WHITE
    },
    {
        "Italian: Fried Liver",
        "C57", "1. e4 e5",
        "Sharp Knight sacrifice on f7 dragging Black's king out.",
        "e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 f6d5 g5f7 e8f7 d1f3 f7e6 b1c3",
        WHITE
    },
    {
        "Ruy Lopez: Morphy Def",
        "C78", "1. e4 e5",
        "Classic pressure on e5 and long-term central control.",
        "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8",
        WHITE
    },
    {
        "Sicilian: Najdorf",
        "B90", "1. e4 c5",
        "Fighting Black defense with sharp counterplay on c-file.",
        "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5 d4b3 c8e6 f2f3 f8e7",
        BLACK
    },
    {
        "Sicilian: Dragon",
        "B70", "1. e4 c5",
        "Fianchettoed g7 bishop slices across the long diagonal.",
        "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6",
        BLACK
    },
    {
        "French: Advance",
        "C02", "1. e4 e6",
        "Locked pawn chain; Black attacks White's base on d4.",
        "e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 a2a3 c5c4 b1d2 c6a5",
        BLACK
    },
    {
        "Caro-Kann: Classical",
        "B18", "1. e4 c6",
        "Rock-solid structure with active light-squared bishop.",
        "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 c8f5 e4g3 f5g6 h2h4 h7h6 g1f3 b8d7 h4h5 g6h7",
        BLACK
    },
    {
        "Scotch Game",
        "C45", "1. e4 e5",
        "Early d4 break opens lines for active piece play.",
        "e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6 d4c6 b7c6 e4e5 d8e7 d1e2 f6d5",
        WHITE
    },
    {
        "Queen's Gambit Declined",
        "D37", "1. d4 d5",
        "Classical central battle with solid e6/d5 fortress.",
        "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 f8e7 c1f4 e8g8 e2e3 b8d7 a1c1 c7c6",
        WHITE
    },
    {
        "Slav Defense",
        "D15", "1. d4 d5",
        "Supports d5 with c6 while keeping the c8 bishop free.",
        "d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 e7e6 f1c4 f8b4 e1g1 e8g8",
        BLACK
    },
    {
        "London System",
        "D02", "1. d4 d5",
        "Reliable Bf4 + e3 + c3 pyramid against almost anything.",
        "d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 c2c3 b8c6 b1d2 e7e6 g1f3 f8d6 f4g3 e8g8 f1d3",
        WHITE
    },
    {
        "King's Indian Defense",
        "E90", "1. d4 Nf6",
        "Hypermodern kingside attack after White builds center.",
        "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7",
        BLACK
    },
    {
        "Nimzo-Indian Defense",
        "E32", "1. d4 Nf6",
        "Pins c3 knight to control e4 and damage White pawns.",
        "d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 e8g8 a2a3 b4c3 c2c3 b7b6 c1g5 c8b7",
        BLACK
    },
    {
        "English: Four Knights",
        "A28", "Flank",
        "Flexible c4 flank control fighting for the d5 square.",
        "c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 e2e3 f8b4 d1c2 b4c3 c2c3 d8e7 a2a3 d7d6",
        WHITE
    },
    {
        "Vienna Gambit",
        "C29", "1. e4 e5",
        "Aggressive f4 strike aiming to seize center and f-file.",
        "e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 g1f3 f8e7 d2d4 e8g8 f1d3 f7f5",
        WHITE
    },
    {
        "Scandinavian Defense",
        "B01", "1. e4 d5",
        "Immediate central challenge with solid c6-e6 setup.",
        "e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6 g1f3 c7c6 f1c4 c8f5 c1d2 e7e6",
        BLACK
    }
};

static constexpr int NUM_OPENINGS = static_cast<int>(sizeof(OPENINGS) / sizeof(OPENINGS[0]));

int getOpeningCount() {
    return NUM_OPENINGS;
}

const Opening& getOpening(int index) {
    if (index < 0 || index >= NUM_OPENINGS) return OPENINGS[0];
    return OPENINGS[index];
}

int loadOpeningMoves(int index, Move* outMoves, int maxMoves) {
    if (index < 0 || index >= NUM_OPENINGS || !outMoves || maxMoves <= 0) return 0;

    Position pos;
    pos.setStartPos();

    const char* p = OPENINGS[index].uciMoves;
    int count = 0;

    while (*p && count < maxMoves) {
        while (*p == ' ') ++p;
        if (!*p) break;

        char tok[8];
        int len = 0;
        while (*p && *p != ' ' && len < 7) {
            tok[len++] = *p++;
        }
        tok[len] = '\0';

        Move m;
        if (!parseUCI(pos, tok, m)) {
            break; // Strictly reject any invalid move
        }
        outMoves[count++] = m;
        UndoInfo u;
        pos.makeMove(m, u);
    }
    return count;
}

void formatMoveDual(const Position& posBefore, Move m,
                    char* sanBuf, int sanSize,
                    char* coordBuf, int coordSize) {
    if (sanBuf && sanSize > 0) {
        char tmp[16];
        moveToSAN(posBefore, m, tmp);
        std::strncpy(sanBuf, tmp, static_cast<size_t>(sanSize - 1));
        sanBuf[sanSize - 1] = '\0';
    }
    if (coordBuf && coordSize > 0) {
        char uci[8];
        moveToUCI(m, uci);
        if (std::strlen(uci) >= 4) {
            if (uci[4] != '\0') {
                std::snprintf(coordBuf, static_cast<size_t>(coordSize),
                              "%c%c-%c%c=%c", uci[0], uci[1], uci[2], uci[3], uci[4]);
            } else {
                std::snprintf(coordBuf, static_cast<size_t>(coordSize),
                              "%c%c-%c%c", uci[0], uci[1], uci[2], uci[3]);
            }
        } else {
            coordBuf[0] = '\0';
        }
    }
}

bool isOpeningBookMove(const Position& pos, Move m, const char** outName) {
    for (int i = 0; i < NUM_OPENINGS; ++i) {
        Position walk;
        walk.setStartPos();
        Move line[MAX_OPENING_MOVES];
        int n = loadOpeningMoves(i, line, MAX_OPENING_MOVES);

        for (int k = 0; k < n; ++k) {
            if (walk.hash == pos.hash && line[k] == m) {
                if (outName) *outName = OPENINGS[i].name;
                return true;
            }
            UndoInfo u;
            walk.makeMove(line[k], u);
        }
    }
    return false;
}

const char* detectOpeningName(const Position& pos) {
    const char* bestName = nullptr;
    int bestDepth = 0;

    for (int i = 0; i < NUM_OPENINGS; ++i) {
        Position walk;
        walk.setStartPos();
        Move line[MAX_OPENING_MOVES];
        int n = loadOpeningMoves(i, line, MAX_OPENING_MOVES);

        for (int k = 0; k < n; ++k) {
            UndoInfo u;
            walk.makeMove(line[k], u);
            if (walk.hash == pos.hash && (k + 1) > bestDepth) {
                bestDepth = k + 1;
                bestName = OPENINGS[i].name;
            }
        }
    }
    return bestName;
}

bool findOpeningBookReply(const Position& pos, Move& outMove, uint32_t randSeed) {
    Move candidates[32];
    int count = 0;

    for (int i = 0; i < NUM_OPENINGS; ++i) {
        Position walk;
        walk.setStartPos();
        Move line[MAX_OPENING_MOVES];
        int n = loadOpeningMoves(i, line, MAX_OPENING_MOVES);

        for (int k = 0; k < n; ++k) {
            if (walk.hash == pos.hash) {
                // Avoid duplicate candidate moves
                bool exists = false;
                for (int c = 0; c < count; ++c) {
                    if (candidates[c] == line[k]) { exists = true; break; }
                }
                if (!exists && count < 32) {
                    candidates[count++] = line[k];
                }
                break;
            }
            UndoInfo u;
            walk.makeMove(line[k], u);
        }
    }

    if (count == 0) return false;
    outMove = candidates[randSeed % static_cast<uint32_t>(count)];
    return true;
}

} // namespace Chess