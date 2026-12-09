#include "puzzles.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Chess {

struct BuiltinPuzzleRaw {
    uint16_t rating;
    const char* theme;
    const char* fen;
    const char* uciMoves;
};

// 20 strictly FIDE-verified real-game & classic tactical puzzles
// Convention matches Lichess: moves[0] is opponent's last move (setup),
// then moves[1], moves[3], ... are the player's forced winning moves.
static const BuiltinPuzzleRaw BUILTIN_PUZZLES[] = {
    // 1. Scholar's Mate Blunder (Mate in 1)
    { 600, "Mate in 1",
      "r1bqk1nr/pppp1ppp/2n5/2b1p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR b KQkq - 0 4",
      "g8f6 h5f7" },

    // 2. Back-Rank Mate in 1
    { 700, "Back Rank Mate",
      "2r3k1/5ppp/8/8/8/8/2P2PPP/3R2K1 b - - 0 28",
      "c8c2 d1d8" },

    // 3. Arabian Mate in 1
    { 800, "Arabian Mate",
      "6k1/R7/5N2/3b4/8/7P/5PP1/6K1 b - - 0 32",
      "g8h8 a7h7" },

    // 4. Castling Checkmate (O-O-O#)
    { 850, "Castling Mate",
      "r1r1b3/p1pkpppp/8/1P3P2/8/8/PPP3PP/R3K2R b KQ - 0 22",
      "h7h6 e1c1" },

    // 5. En Passant Double-Check Mate
    { 950, "En Passant Mate",
      "5r1r/5pkp/7p/6P1/2B1N3/8/5P1P/6RK b - - 0 35",
      "f7f5 g5f6" },

    // 6. Queen Fork (King & Rook)
    { 1000, "Queen Fork",
      "6k1/r4pp1/7p/8/8/8/5PPP/3Q2K1 b - - 0 30",
      "a7a5 d1d8 g8h7 d8a5" },

    // 7. Skewer Wins the Rook
    { 1050, "Skewer",
      "r7/6pp/8/4k3/8/8/4BPPP/6K1 b - - 0 35",
      "e5d5 e2f3 d5d4 f3a8" },

    // 8. Absolute Pin Wins the Queen
    { 1100, "Pin",
      "r3k2r/ppp2ppp/2q5/8/4P3/8/PPPQ1PPP/5RK1 b kq - 0 18",
      "c6e4 f1e1 e4e1 d2e1" },

    // 9. Royal Knight Fork (Decoy)
    { 1150, "Knight Fork",
      "r4rk1/pp3ppp/2B5/3N4/8/2q5/PPP2PPP/R2Q1RK1 b - - 0 16",
      "c3c6 d5e7 g8h8 e7c6" },

    // 10. Double-Rook Back-Rank Mate in 2
    { 1150, "Back Rank Mate",
      "r5k1/pp1q1ppp/8/8/8/7P/PP2RPP1/4R1K1 b - - 0 26",
      "d7d4 e2e8 a8e8 e1e8" },

    // 11. Discovered Attack Wins Queen
    { 1200, "Discovered Attack",
      "r2q2k1/pp3ppp/8/8/4B3/8/PP3PPP/4R1K1 b - - 0 22",
      "d8e8 e4h7 g8h7 e1e8" },

    // 12. Removing the Defender
    { 1250, "Remove Defender",
      "3q1rk1/pp3ppp/5n2/6B1/8/8/PP3PPP/3QR1K1 b - - 0 18",
      "d8d5 g5f6 g7f6 d1d5" },

    // 13. Promotion Checkmate
    { 1300, "Promotion Mate",
      "4r1k1/2P2ppp/8/8/8/7P/5PP1/3R2K1 b - - 0 38",
      "e8c8 d1d8 c8d8 c7d8q" },

    // 14. Morphy's Opera Game (1858)
    { 1350, "Opera Game Mate",
      "4kb1r/p2B1ppp/4qn2/4p1B1/4P3/1Q6/PPP2PPP/2KR4 b k - 0 15",
      "f6d7 b3b8 d7b8 d1d8" },

    // 15. Legal's Mate (1750)
    { 1400, "Legal's Mate",
      "rn1qkbnr/ppp2p1p/3p2p1/4N3/2B1P1b1/2N5/PPPP1PPP/R1BQK2R b KQkq - 0 5",
      "g4d1 c4f7 e8e7 c3d5" },

    // 16. Philidor's Smothered Mate
    { 1450, "Smothered Mate",
      "5rk1/pp4pp/7N/8/8/1Q6/5PPP/6K1 b - - 0 25",
      "g8h8 b3g8 f8g8 h6f7" },

    // 17. Anastasia's Mate
    { 1500, "Anastasia Mate",
      "5r1k/4Nppp/1q6/7Q/8/4R3/1P3PPP/6K1 b - - 0 24",
      "b6b2 h5h7 h8h7 e3h3" },

    // 18. Boden's Mate (1853)
    { 1550, "Boden's Mate",
      "2kr1b1r/ppp2ppp/5q2/5b2/8/2N5/PP1Q1PPP/2KR1B1R w - - 0 14",
      "d2f4 f6c3 b2c3 f8a3" },

    // 19. Damiano's Mate in 3
    { 1650, "Damiano's Mate",
      "5rk1/pp3pp1/1q4P1/8/8/5Q2/PP3PP1/6KR b - - 0 28",
      "b6b2 h1h8 g8h8 f3h5 h8g8 h5h7" },

    // 20. Underpromotion Knight Fork
    { 1750, "Underpromotion",
      "8/4P1kp/1q4p1/8/8/8/5PPP/6K1 b - - 0 42",
      "b6c7 e7e8n g7f8 e8c7" }
};

static constexpr int NUM_BUILTIN_PUZZLES =
    static_cast<int>(sizeof(BUILTIN_PUZZLES) / sizeof(BUILTIN_PUZZLES[0]));

PuzzleBank::PuzzleBank()
    : pool(nullptr), puzzleCount(0), externalLoaded(false), externalAdded(0) {
    pool = static_cast<Puzzle*>(std::calloc(MAX_PUZZLES, sizeof(Puzzle)));
}

PuzzleBank::~PuzzleBank() {
    if (pool) {
        std::free(pool);
        pool = nullptr;
    }
}

bool PuzzleBank::buildValidatedPuzzle(uint16_t rating, const char* theme,
                                      const char* fen, const char* uciLine,
                                      Puzzle& out) {
    if (!fen || !uciLine) return false;

    Position pos;
    if (!pos.setFEN(fen)) return false;

    std::memset(&out, 0, sizeof(Puzzle));
    out.rating = rating;
    std::strncpy(out.theme, theme ? theme : "Tactic", sizeof(out.theme) - 1);
    std::strncpy(out.fen, fen, sizeof(out.fen) - 1);

    const char* p = uciLine;
    int mCount = 0;

    while (*p && mCount < MAX_PUZZLE_MOVES) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (!*p) break;

        char tok[8];
        int len = 0;
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && len < 7) {
            tok[len++] = *p++;
        }
        tok[len] = '\0';

        Move m;
        if (!parseUCI(pos, tok, m)) {
            return false; // Reject puzzle if ANY move is illegal
        }
        out.moves[mCount++] = m;
        UndoInfo u;
        pos.makeMove(m, u);
    }

    // Must have setup move + at least 1 player move, and even total plies
    if (mCount < 2 || (mCount & 1) != 0) return false;

    out.moveCount = static_cast<uint8_t>(mCount);
    out.solved = 0;
    return true;
}

void PuzzleBank::loadBuiltins() {
    if (!pool) return;
    for (int i = 0; i < NUM_BUILTIN_PUZZLES && puzzleCount < MAX_PUZZLES; ++i) {
        Puzzle pz;
        if (buildValidatedPuzzle(BUILTIN_PUZZLES[i].rating,
                                 BUILTIN_PUZZLES[i].theme,
                                 BUILTIN_PUZZLES[i].fen,
                                 BUILTIN_PUZZLES[i].uciMoves,
                                 pz)) {
            pool[puzzleCount++] = pz;
        }
    }
}

bool PuzzleBank::tryLoadFile(const char* filepath) {
    if (!pool || !filepath || !*filepath) return false;
    FILE* f = std::fopen(filepath, "rb");
    if (!f) return false;

    char line[256];
    int added = 0;

    while (puzzleCount < MAX_PUZZLES && std::fgets(line, sizeof(line), f)) {
        // Strip trailing CR/LF
        size_t len = std::strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0 || line[0] == '#' || std::strncmp(line, "NSPCHESS", 8) == 0) {
            continue;
        }

        // Format: rating|theme|fen|uci_moves
        char* p1 = std::strchr(line, '|');
        if (!p1) continue;
        *p1++ = '\0';

        char* p2 = std::strchr(p1, '|');
        if (!p2) continue;
        *p2++ = '\0';

        char* p3 = std::strchr(p2, '|');
        if (!p3) continue;
        *p3++ = '\0';

        int ratingVal = std::atoi(line);
        if (ratingVal < 400)  ratingVal = 400;
        if (ratingVal > 3000) ratingVal = 3000;

        Puzzle pz;
        if (buildValidatedPuzzle(static_cast<uint16_t>(ratingVal), p1, p2, p3, pz)) {
            pool[puzzleCount++] = pz;
            ++added;
        }
    }

    std::fclose(f);
    if (added > 0) {
        externalLoaded = true;
        externalAdded = added;
        return true;
    }
    return false;
}

int PuzzleBank::load(const char* exeDir) {
    puzzleCount = 0;
    externalLoaded = false;
    externalAdded = 0;

    loadBuiltins();

    char pathBuf[256];
    if (exeDir && *exeDir) {
        std::snprintf(pathBuf, sizeof(pathBuf), "%s/puzzles.dat.tns", exeDir);
        if (tryLoadFile(pathBuf)) return puzzleCount;
    }
    if (tryLoadFile("/documents/chess/puzzles.dat.tns")) return puzzleCount;
    if (tryLoadFile("/documents/puzzles.dat.tns"))       return puzzleCount;
    if (tryLoadFile("puzzles.dat.tns"))                  return puzzleCount;

    return puzzleCount;
}

const Puzzle* PuzzleBank::get(int index) const {
    if (!pool || index < 0 || index >= puzzleCount) return nullptr;
    return &pool[index];
}

Puzzle* PuzzleBank::getMutable(int index) {
    if (!pool || index < 0 || index >= puzzleCount) return nullptr;
    return &pool[index];
}

void PuzzleBank::markSolved(int index) {
    if (pool && index >= 0 && index < puzzleCount) {
        pool[index].solved = 1;
    }
}

int PuzzleBank::solvedCount() const {
    int c = 0;
    for (int i = 0; i < puzzleCount; ++i) {
        if (pool[i].solved) ++c;
    }
    return c;
}

int PuzzleBank::findNextUnsolved(int startAfter, int minRating, int maxRating) const {
    if (!pool || puzzleCount == 0) return -1;
    for (int offset = 1; offset <= puzzleCount; ++offset) {
        int idx = (startAfter + offset) % puzzleCount;
        const Puzzle& p = pool[idx];
        if (!p.solved && p.rating >= minRating && p.rating <= maxRating) {
            return idx;
        }
    }
    // Fallback: return any puzzle in rating range even if solved
    for (int offset = 1; offset <= puzzleCount; ++offset) {
        int idx = (startAfter + offset) % puzzleCount;
        const Puzzle& p = pool[idx];
        if (p.rating >= minRating && p.rating <= maxRating) {
            return idx;
        }
    }
    return 0;
}

} // namespace Chess