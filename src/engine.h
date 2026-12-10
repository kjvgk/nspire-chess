#pragma once

#include <cstddef>
#include <cstdint>
#include "chess.h"

#ifdef WHITE
#undef WHITE
#endif
#ifdef BLACK
#undef BLACK
#endif

enum Difficulty {
    ELO_100 = 0,
    ELO_500 = 1,
    ELO_1000 = 2,
    ELO_1500 = 3,
    ELO_2000 = 4
};

enum MoveGrade {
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
    int maxDepth = 4;
    union {
        int maxTimeMs = 1000;
        int timeLimitMs;
    };
    uint64_t maxNodes = 0;
    bool useQuiescence = true;
};

struct SearchResult {
    Chess::Move bestMove{};
    int score = 0;
    int depth = 0;
    uint64_t nodes = 0;
    int mateIn = 0;
    int whiteScoreCp = 0;
};

struct CoachReport {
    MoveGrade grade = GRADE_GOOD;
    int evalBeforeWhite = 0;
    int evalAfterWhite = 0;
    int mateAfterWhite = 0;
    int cpLoss = 0;
    Chess::Move bestMove{};
    char comment[160] = {0};
};

class Engine {
public:
    Engine();

    void setClockCallback(uint32_t (*fn)());
    void seedRng(uint32_t seed);
    void clearTables();

    SearchResult search(const Chess::Position& pos, const SearchLimits& limits);
    SearchResult searchHumanized(const Chess::Position& pos, int depth, bool qsearch,
                                 int randomnessCp = 0, int blunderChancePct = 0);
    SearchResult chooseMove(const Chess::Position& pos, Difficulty diff, int timeLimitMs = 1000);
    SearchResult chooseMove(const Chess::Position& pos, Difficulty diff,
                            uint32_t remainingMs, uint32_t incrementMs) {
        uint32_t budgetMs = 1000;
        if (remainingMs > 0) {
            budgetMs = remainingMs / 30u + (incrementMs * 3u) / 4u;
            if (budgetMs < 150u) budgetMs = 150u;
            if (budgetMs > 3000u) budgetMs = 3000u;
            if (remainingMs > 200u && budgetMs > remainingMs / 2u) {
                budgetMs = remainingMs / 2u;
            }
        }
        SearchResult res = chooseMove(pos, diff, static_cast<int>(budgetMs));
        res.whiteScoreCp = (pos.sideToMove == Chess::WHITE) ? res.score : -res.score;
        return res;
    }
    CoachReport analyzeUserMove(const Chess::Position& posBefore, Chess::Move userMove,
                                bool isBook = false);
    SearchResult getHint(const Chess::Position& pos, int timeLimitMs = 800);

    static const char* difficultyName(Difficulty d);
    static int difficultyElo(Difficulty d);
    static const char* gradeName(MoveGrade g);

private:
    static constexpr int MAX_PLY = 64;
    static constexpr int MATE_SCORE = 29000;
    static constexpr int MATE_BOUND = 28000;
    static constexpr int TT_BITS = 14;
    static constexpr size_t TT_SIZE = (1u << TT_BITS);
    static constexpr uint32_t TT_MASK = static_cast<uint32_t>(TT_SIZE - 1);

    enum TTFlag : uint8_t {
        TT_NONE = 0,
        TT_EXACT = 1,
        TT_ALPHA = 2,
        TT_BETA = 3
    };

    struct TTEntry {
        uint64_t key = 0;
        int16_t score = 0;
        int8_t depth = 0;
        uint8_t flag = TT_NONE;
        uint8_t age = 0;
        uint16_t bestMove = 0;
    };

    uint32_t (*clockFn)() = nullptr;
    uint32_t rngState = 0x9E3779B9U;

    TTEntry tt[TT_SIZE]{};
    uint16_t killers[MAX_PLY][2]{};
    int32_t history[2][64][64]{};
    uint8_t ttAge = 0;

    uint64_t nodes = 0;
    uint64_t nodeLimit = 0;
    uint32_t startMs = 0;
    uint32_t timeLimitMs = 0;
    bool stopped = false;
    bool useQuiescence = true;

    uint32_t nowMs() const;
    uint32_t nextRand();
    int randRange(int lo, int hi);
    void checkLimits();

    static int scoreToTT(int score, int ply);
    static int scoreFromTT(int score, int ply);
    static bool hasNonPawnMaterial(const Chess::Position& pos, int color);
    static int pieceValSimple(int pt);
    static int evaluate(const Chess::Position& pos);

    void orderMoves(const Chess::Position& pos, Chess::MoveList& list, int* scores,
                    uint16_t ttMove, int ply) const;
    static void pickBestMove(Chess::MoveList& list, int* scores, int startIdx);

    int quiesce(Chess::Position& pos, int alpha, int beta, int ply);
    int negamax(Chess::Position& pos, int depth, int alpha, int beta, int ply, bool allowNull);
};
