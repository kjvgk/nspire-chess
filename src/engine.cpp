#ifndef NSPIRE_ENGINE_H
#define NSPIRE_ENGINE_H

#include "chess.h"
#include <cstdint>

namespace Chess {

enum Difficulty : uint8_t {
    ELO_100  = 0, // Beginner
    ELO_500  = 1, // Easy
    ELO_1000 = 2, // Mid
    ELO_1500 = 3, // Hard
    ELO_2000 = 4  // Expert (~2000 Elo)
};

enum MoveGrade : uint8_t {
    GRADE_BOOK = 0,
    GRADE_BRILLIANT,
    GRADE_BEST,
    GRADE_EXCELLENT,
    GRADE_GOOD,
    GRADE_INACCURACY,
    GRADE_MISTAKE,
    GRADE_BLUNDER
};

struct SearchLimits {
    int maxDepth      = 12;
    uint32_t timeMs   = 2000;
    uint64_t maxNodes = 0; // 0 = unlimited
};

struct SearchResult {
    Move bestMove       = nullMove();
    int scoreCp         = 0;     // Side-to-move perspective
    int whiteScoreCp    = 0;     // Always from White's perspective (+ = White better)
    int mateIn          = 0;     // Non-zero if forced mate (+ = side to move mates, - = gets mated)
    int depthReached    = 0;
    uint64_t nodes      = 0;
};

struct CoachReport {
    MoveGrade grade       = GRADE_GOOD;
    Move bestMove         = nullMove();
    int evalBeforeWhite   = 0; // Centipawns from White's perspective
    int evalAfterWhite    = 0; // Centipawns from White's perspective
    int cpLoss            = 0; // Loss from mover's perspective (>= 0)
    int mateAfterWhite    = 0; // +N = White mates in N, -N = Black mates in N, 0 = none
    char bestMoveSAN[16]  = "";
    char comment[64]      = "";
};

using ClockMsFn = uint32_t (*)();

class Engine {
public:
    Engine();

    // Register a platform millisecond timer (set in main.cpp for TI-Nspire)
    void setClockCallback(ClockMsFn fn) { clockFn = fn; }
    void seedRng(uint32_t seed);
    void clearTables();

    // Full-strength search (used by 2000 Elo, Coach, Hints, Puzzles)
    SearchResult search(const Position& pos, const SearchLimits& limits);

    // Calibrated AI move for selected Elo and remaining clock (remainingMs = 0 for untimed)
    SearchResult chooseMove(const Position& pos, Difficulty diff,
                            uint32_t remainingMs = 0, uint32_t incrementMs = 0);

    // Coach Analysis: evaluates a move just played by the user
    CoachReport analyzeUserMove(const Position& posBefore, Move userMove,
                                bool isBookMove = false);

    // Quick Coach hint for the current position
    SearchResult getHint(const Position& pos);

    // Static tapered PeSTO evaluation (side-to-move perspective)
    static int evaluate(const Position& pos);

    // Helper strings for UI
    static const char* difficultyName(Difficulty d);
    static int difficultyElo(Difficulty d);
    static const char* gradeName(MoveGrade g);

private:
    static constexpr int MAX_PLY    = 64;
    static constexpr int INF_SCORE  = 30000;
    static constexpr int MATE_SCORE = 29000;
    static constexpr int MATE_BOUND = 28000;

    static constexpr int TT_BITS = 16;
    static constexpr int TT_SIZE = 1 << TT_BITS; // 65,536 entries (~1 MB)
    static constexpr int TT_MASK = TT_SIZE - 1;

    enum TTFlag : uint8_t {
        TT_NONE  = 0,
        TT_EXACT = 1,
        TT_ALPHA = 2,
        TT_BETA  = 3
    };

    struct TTEntry {
        uint64_t key;
        int16_t  score;
        uint16_t bestMove;
        int8_t   depth;
        uint8_t  flag;
        uint16_t age;
    };

    TTEntry tt[TT_SIZE];
    uint16_t killers[MAX_PLY][2];
    int32_t history[2][64][64];
    uint16_t ttAge;

    ClockMsFn clockFn;
    uint32_t rngState;
    uint32_t startTimeMs;
    uint32_t hardTimeMs;
    uint64_t nodeLimit;
    uint64_t nodes;
    bool stopped;
    bool useQuiescence;

    uint32_t nowMs() const;
    uint32_t nextRand();
    int randRange(int lo, int hi);
    void checkLimits();

    static int scoreToTT(int score, int ply);
    static int scoreFromTT(int score, int ply);
    static bool hasNonPawnMaterial(const Position& pos, int color);
    static int pieceValSimple(int pt);

    void orderMoves(const Position& pos, MoveList& list, int* scores,
                    uint16_t ttMove, int ply) const;
    static void pickBestMove(MoveList& list, int* scores, int startIdx);

    int quiesce(Position& pos, int alpha, int beta, int ply);
    int negamax(Position& pos, int depth, int alpha, int beta, int ply, bool allowNull);

    // Humanized Elo root selector (100 - 1500 Elo)
    SearchResult searchHumanized(const Position& pos, int depth, bool qsearch,
                                 int noiseCp, int blunderChancePct,
                                 uint64_t maxNodes, uint32_t timeMs);
};

} // namespace Chess

#endif // NSPIRE_ENGINE_H