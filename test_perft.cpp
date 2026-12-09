#include "engine.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace Chess {

// ============================================================================
// Tapered PeSTO Piece Values & Piece-Square Tables (Top-down: index 0 = a8)
// White indexes via (sq ^ 56); Black indexes directly via (sq).
// ============================================================================

static const int MG_VALUE[7] = { 0,  82, 337, 365, 477, 1025, 0 };
static const int EG_VALUE[7] = { 0,  94, 281, 297, 512,  936, 0 };
static const int GAME_PHASE_INC[7] = { 0, 0, 1, 1, 2, 4, 0 };

static const int MG_PAWN_PST[64] = {
      0,   0,   0,   0,   0,   0,  0,   0,
     98, 134,  61,  95,  68, 126, 34, -11,
     -6,   7,  26,  31,  65,  56, 25, -20,
    -14,  13,   6,  21,  23,  12, 17, -23,
    -27,  -2,  -5,  12,  17,   6, 10, -25,
    -26,  -4,  -4, -10,   3,   3, 33, -12,
    -35,  -1, -20, -23, -15,  24, 38, -22,
      0,   0,   0,   0,   0,   0,  0,   0
};

static const int EG_PAWN_PST[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0
};

static const int MG_KNIGHT_PST[64] = {
   -167, -89, -34, -49,  61, -97, -15, -107,
    -73, -41,  72,  36,  23,  62,   7,  -17,
    -47,  60,  37,  65,  84, 129,  73,   44,
     -9,  17,  19,  53,  37,  69,  18,   22,
    -13,   4,  16,  13,  28,  19,  21,   -8,
    -23,  -9,  12,  10,  19,  17,  25,  -16,
    -29, -53, -12,  -3,  -1,  18, -14,  -19,
   -105, -21, -58, -33, -17, -28, -19,  -23
};

static const int EG_KNIGHT_PST[64] = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64
};

static const int MG_BISHOP_PST[64] = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21
};

static const int EG_BISHOP_PST[64] = {
    -14, -21, -11,  -8, -7,  -9, -17, -24,
     -8,  -4,   7, -12, -3, -13,  -4, -14,
      2,  -8,   0,  -1, -2,   6,   0,   4,
     -3,   9,  12,   9, 14,  10,   3,   2,
     -6,   3,  13,  19,  7,  10,  -3,  -9,
    -12,  -3,   8,  10, 13,   3,  -7, -15,
    -14, -18,  -7,  -1,  4,  -9, -15, -27,
    -23,  -9, -23,  -5, -9, -16,  -5, -17
};

static const int MG_ROOK_PST[64] = {
     32,  42,  32,  51, 63,  9,  31,  43,
     27,  32,  58,  62, 80, 67,  26,  44,
     -5,  19,  26,  36, 17, 45,  61,  16,
    -24, -11,   7,  26, 24, 35,  -8, -20,
    -36, -26, -12,  -1,  9, -7,   6, -23,
    -45, -25, -16, -17,  3,  0,  -5, -33,
    -44, -16, -20,  -9, -1, 11,  -6, -71,
    -19, -13,   1,  17, 16,  7, -37, -26
};

static const int EG_ROOK_PST[64] = {
    13, 10, 18, 15, 12,  12,   8,   5,
    11, 13, 13, 11, -3,   3,   8,   3,
     7,  7,  7,  5,  4,  -3,  -5,  -3,
     4,  3, 13,  1,  2,   1,  -1,   2,
     3,  5,  8,  4, -5,  -6,  -8, -11,
    -4,  0, -5, -1, -7, -12,  -8, -16,
    -6, -6,  0,  2, -9,  -9, -11,  -3,
    -9,  2,  3, -1, -5, -13,   4, -20
};

static const int MG_QUEEN_PST[64] = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50
};

static const int EG_QUEEN_PST[64] = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41
};

static const int MG_KING_PST[64] = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14
};

static const int EG_KING_PST[64] = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};

static const int* const MG_PST[7] = {
    nullptr, MG_PAWN_PST, MG_KNIGHT_PST, MG_BISHOP_PST,
    MG_ROOK_PST, MG_QUEEN_PST, MG_KING_PST
};

static const int* const EG_PST[7] = {
    nullptr, EG_PAWN_PST, EG_KNIGHT_PST, EG_BISHOP_PST,
    EG_ROOK_PST, EG_QUEEN_PST, EG_KING_PST
};

static const int PASSED_PAWN_EG[8] = { 0, 10, 18, 32, 58, 95, 145, 0 };

// ============================================================================
// Engine Construction & Utilities
// ============================================================================

Engine::Engine()
    : ttAge(0), clockFn(nullptr), rngState(0x9E3779B9U),
      startTimeMs(0), hardTimeMs(2000), nodeLimit(0),
      nodes(0), stopped(false), useQuiescence(true) {
    clearTables();
}

void Engine::seedRng(uint32_t seed) {
    rngState = (seed == 0) ? 0x9E3779B9U : seed;
}

void Engine::clearTables() {
    std::memset(tt, 0, sizeof(tt));
    std::memset(killers, 0, sizeof(killers));
    std::memset(history, 0, sizeof(history));
    ttAge = 0;
}

uint32_t Engine::nowMs() const {
    if (clockFn) return clockFn();
    return static_cast<uint32_t>((std::clock() * 1000ULL) / CLOCKS_PER_SEC);
}

uint32_t Engine::nextRand() {
    uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = x;
    return x;
}

int Engine::randRange(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + static_cast<int>(nextRand() % static_cast<uint32_t>(hi - lo + 1));
}

void Engine::checkLimits() {
    if (nodeLimit > 0 && nodes >= nodeLimit) {
        stopped = true;
        return;
    }
    if (hardTimeMs > 0 && (nowMs() - startTimeMs) >= hardTimeMs) {
        stopped = true;
    }
}

int Engine::scoreToTT(int score, int ply) {
    if (score > MATE_BOUND)  return score + ply;
    if (score < -MATE_BOUND) return score - ply;
    return score;
}

int Engine::scoreFromTT(int score, int ply) {
    if (score > MATE_BOUND)  return score - ply;
    if (score < -MATE_BOUND) return score + ply;
    return score;
}

bool Engine::hasNonPawnMaterial(const Position& pos, int color) {
    for (int sq = 0; sq < 64; ++sq) {
        uint8_t pc = pos.board[sq];
        if (pc != EMPTY && pieceColor(pc) == color) {
            int pt = pieceType(pc);
            if (pt >= KNIGHT && pt <= QUEEN) return true;
        }
    }
    return false;
}

int Engine::pieceValSimple(int pt) {
    static const int vals[7] = { 0, 100, 320, 330, 500, 900, 20000 };
    return vals[pt];
}

// ============================================================================
// Evaluation Function
// ============================================================================

int Engine::evaluate(const Position& pos) {
    int mg[2] = { 0, 0 };
    int eg[2] = { 0, 0 };
    int phase = 0;

    int bishops[2] = { 0, 0 };
    int pawnFileCount[2][8];
    int pawnMinRank[2][8];
    int pawnMaxRank[2][8];
    std::memset(pawnFileCount, 0, sizeof(pawnFileCount));
    for (int c = 0; c < 2; ++c) {
        for (int f = 0; f < 8; ++f) {
            pawnMinRank[c][f] = 8;
            pawnMaxRank[c][f] = -1;
        }
    }

    int nonPawnMat[2] = { 0, 0 };

    // 1. Material + PeSTO PSTs + Pawn file tracking
    for (int sq = 0; sq < 64; ++sq) {
        uint8_t pc = pos.board[sq];
        if (pc == EMPTY) continue;

        int c  = pieceColor(pc);
        int pt = pieceType(pc);
        int pstIdx = (c == WHITE) ? (sq ^ 56) : sq;

        mg[c] += MG_VALUE[pt] + MG_PST[pt][pstIdx];
        eg[c] += EG_VALUE[pt] + EG_PST[pt][pstIdx];
        phase += GAME_PHASE_INC[pt];

        if (pt == BISHOP) {
            ++bishops[c];
        } else if (pt == PAWN) {
            int r = sqRank(sq);
            int f = sqFile(sq);
            ++pawnFileCount[c][f];
            if (r < pawnMinRank[c][f]) pawnMinRank[c][f] = r;
            if (r > pawnMaxRank[c][f]) pawnMaxRank[c][f] = r;
        }
        if (pt >= KNIGHT && pt <= QUEEN) {
            nonPawnMat[c] += EG_VALUE[pt];
        }
    }

    // 2. Bishop pair
    if (bishops[WHITE] >= 2) { mg[WHITE] += 30; eg[WHITE] += 45; }
    if (bishops[BLACK] >= 2) { mg[BLACK] += 30; eg[BLACK] += 45; }

    // 3. Pawn structure (doubled, isolated, passed) & Rook files
    for (int sq = 0; sq < 64; ++sq) {
        uint8_t pc = pos.board[sq];
        if (pc == EMPTY) continue;
        int c  = pieceColor(pc);
        int pt = pieceType(pc);
        int r  = sqRank(sq);
        int f  = sqFile(sq);

        if (pt == PAWN) {
            // Doubled pawn penalty
            if (pawnFileCount[c][f] > 1) {
                mg[c] -= 10;
                eg[c] -= 16;
            }
            // Isolated pawn penalty
            bool hasLeft  = (f > 0 && pawnFileCount[c][f - 1] > 0);
            bool hasRight = (f < 7 && pawnFileCount[c][f + 1] > 0);
            if (!hasLeft && !hasRight) {
                mg[c] -= 12;
                eg[c] -= 14;
            }
            // Passed pawn check
            int enemy = c ^ 1;
            bool passed = true;
            for (int df = -1; df <= 1; ++df) {
                int ef = f + df;
                if (ef < 0 || ef > 7) continue;
                if (c == WHITE) {
                    if (pawnMaxRank[enemy][ef] > r) { passed = false; break; }
                } else {
                    if (pawnMinRank[enemy][ef] < r) { passed = false; break; }
                }
            }
            if (passed) {
                int relRank = (c == WHITE) ? r : (7 - r);
                mg[c] += PASSED_PAWN_EG[relRank] / 3;
                eg[c] += PASSED_PAWN_EG[relRank];
            }
        } else if (pt == ROOK) {
            if (pawnFileCount[c][f] == 0) {
                if (pawnFileCount[c ^ 1][f] == 0) {
                    mg[c] += 22; eg[c] += 12; // Open file
                } else {
                    mg[c] += 11; eg[c] += 6;  // Semi-open file
                }
            }
            int seventh = (c == WHITE) ? 6 : 1;
            if (r == seventh) {
                mg[c] += 16; eg[c] += 24;
            }
        }
    }

    // 4. King pawn shield in middlegame
    auto evalKingShield = [&](int c) {
        int ksq = pos.kingSq[c];
        int kr = sqRank(ksq);
        int kf = sqFile(ksq);
        int homeRank = (c == WHITE) ? 0 : 7;
        int shieldRank1 = (c == WHITE) ? 1 : 6;
        int shieldRank2 = (c == WHITE) ? 2 : 5;
        uint8_t myPawn = makePiece(c, PAWN);

        if (kr == homeRank && (kf <= 2 || kf >= 5)) {
            int fStart = (kf <= 2) ? 0 : 5;
            int fEnd   = (kf <= 2) ? 2 : 7;
            for (int f = fStart; f <= fEnd; ++f) {
                if (pos.board[makeSq(shieldRank1, f)] == myPawn) {
                    mg[c] += 14;
                } else if (pos.board[makeSq(shieldRank2, f)] == myPawn) {
                    mg[c] += 6;
                } else {
                    mg[c] -= 18; // Open lane near castled king
                }
            }
        }
    };
    evalKingShield(WHITE);
    evalKingShield(BLACK);

    // 5. Tapered score blend
    int mgPhase = (phase > 24) ? 24 : phase;
    int egPhase = 24 - mgPhase;

    int mgDiff = mg[WHITE] - mg[BLACK];
    int egDiff = eg[WHITE] - eg[BLACK];

    // 6. Endgame mop-up evaluation (helps force checkmate in K+Q/K+R vs K)
    if (egPhase >= 16) {
        if (egDiff > 350 && nonPawnMat[BLACK] == 0) {
            int bk = pos.kingSq[BLACK];
            int wk = pos.kingSq[WHITE];
            int bkr = sqRank(bk), bkf = sqFile(bk);
            int wkr = sqRank(wk), wkf = sqFile(wk);
            int centerDist = std::abs(bkr - 3) + std::abs(bkr - 4) +
                             std::abs(bkf - 3) + std::abs(bkf - 4);
            int kingDist = std::abs(wkr - bkr) + std::abs(wkf - bkf);
            egDiff += centerDist * 8 + (14 - kingDist) * 6;
        } else if (egDiff < -350 && nonPawnMat[WHITE] == 0) {
            int wk = pos.kingSq[WHITE];
            int bk = pos.kingSq[BLACK];
            int wkr = sqRank(wk), wkf = sqFile(wk);
            int bkr = sqRank(bk), bkf = sqFile(bk);
            int centerDist = std::abs(wkr - 3) + std::abs(wkr - 4) +
                             std::abs(wkf - 3) + std::abs(wkf - 4);
            int kingDist = std::abs(wkr - bkr) + std::abs(wkf - bkf);
            egDiff -= centerDist * 8 + (14 - kingDist) * 6;
        }
    }

    int scoreWhite = (mgDiff * mgPhase + egDiff * egPhase) / 24;
    int tempo = (pos.sideToMove == WHITE) ? 10 : -10;
    scoreWhite += tempo;

    return (pos.sideToMove == WHITE) ? scoreWhite : -scoreWhite;
}

// ============================================================================
// Move Ordering
// ============================================================================

void Engine::orderMoves(const Position& pos, MoveList& list, int* scores,
                        uint16_t ttMove, int ply) const {
    for (int i = 0; i < list.count; ++i) {
        Move m = list.moves[i];
        if (matchesPacked(m, ttMove)) {
            scores[i] = 1000000;
            continue;
        }
        int s = 0;
        if (m.flags & FLAG_CAPTURE) {
            int victimPt = (m.flags & FLAG_EP) ? PAWN : pieceType(pos.board[m.to]);
            int attackerPt = pieceType(pos.board[m.from]);
            s = 100000 + pieceValSimple(victimPt) * 10 - pieceValSimple(attackerPt);
        }
        if (m.promo != 0) {
            s += 95000 + pieceValSimple(m.promo);
        }
        if (s == 0) {
            uint16_t pm = packMove(m);
            if (ply < MAX_PLY && pm == killers[ply][0]) {
                s = 85000;
            } else if (ply < MAX_PLY && pm == killers[ply][1]) {
                s = 80000;
            } else {
                s = history[pos.sideToMove][m.from][m.to];
                if (s > 75000) s = 75000;
            }
        }
        scores[i] = s;
    }
}

void Engine::pickBestMove(MoveList& list, int* scores, int startIdx) {
    int best = startIdx;
    int bestScore = scores[startIdx];
    for (int i = startIdx + 1; i < list.count; ++i) {
        if (scores[i] > bestScore) {
            bestScore = scores[i];
            best = i;
        }
    }
    if (best != startIdx) {
        Move tm = list.moves[startIdx];
        list.moves[startIdx] = list.moves[best];
        list.moves[best] = tm;
        int ts = scores[startIdx];
        scores[startIdx] = scores[best];
        scores[best] = ts;
    }
}

// ============================================================================
// Quiescence & Negamax Search
// ============================================================================

int Engine::quiesce(Position& pos, int alpha, int beta, int ply) {
    ++nodes;
    if ((nodes & 1023) == 0) checkLimits();
    if (stopped) return 0;

    if (ply >= MAX_PLY - 1) return evaluate(pos);

    bool inChk = pos.inCheck();
    int standPat = -INF_SCORE;
    if (!inChk) {
        standPat = evaluate(pos);
        if (standPat >= beta) return beta;
        if (standPat > alpha) alpha = standPat;
    }

    MoveList list;
    if (inChk) {
        pos.generateLegalMoves(list);
        if (list.count == 0) return -MATE_SCORE + ply;
    } else {
        pos.generateLegalCaptures(list);
    }

    int scores[256];
    orderMoves(pos, list, scores, 0, ply);

    for (int i = 0; i < list.count; ++i) {
        pickBestMove(list, scores, i);
        Move m = list.moves[i];

        // Delta pruning when not in check
        if (!inChk && m.promo == 0) {
            int victimPt = (m.flags & FLAG_EP) ? PAWN : pieceType(pos.board[m.to]);
            if (standPat + pieceValSimple(victimPt) + 200 < alpha) {
                continue;
            }
        }

        UndoInfo u;
        pos.makeMove(m, u);
        int score = -quiesce(pos, -beta, -alpha, ply + 1);
        pos.unmakeMove(m, u);

        if (stopped) return 0;
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

int Engine::negamax(Position& pos, int depth, int alpha, int beta, int ply, bool allowNull) {
    ++nodes;
    if ((nodes & 1023) == 0) checkLimits();
    if (stopped) return 0;

    bool isRoot = (ply == 0);
    bool isPV   = (beta - alpha > 1);

    // Draw checks
    if (!isRoot) {
        if (pos.halfmove >= 100 || pos.isRepetition(2) || pos.isInsufficientMaterial()) {
            return 0;
        }
        // Mate distance pruning
        if (alpha < -MATE_SCORE + ply) alpha = -MATE_SCORE + ply;
        if (beta  >  MATE_SCORE - ply - 1) beta = MATE_SCORE - ply - 1;
        if (alpha >= beta) return alpha;
    }

    if (ply >= MAX_PLY - 1) return evaluate(pos);

    bool inChk = pos.inCheck();
    if (inChk && depth < MAX_PLY - 2) {
        ++depth; // Check extension
    }

    if (depth <= 0) {
        return useQuiescence ? quiesce(pos, alpha, beta, ply) : evaluate(pos);
    }

    // Transposition Table Probe
    TTEntry& tte = tt[pos.hash & TT_MASK];
    uint16_t ttMove = 0;
    if (tte.key == pos.hash && tte.flag != TT_NONE) {
        ttMove = tte.bestMove;
        if (!isPV && tte.depth >= depth) {
            int ttScore = scoreFromTT(tte.score, ply);
            if (tte.flag == TT_EXACT) return ttScore;
            if (tte.flag == TT_ALPHA && ttScore <= alpha) return alpha;
            if (tte.flag == TT_BETA  && ttScore >= beta)  return beta;
        }
    }

    int staticEval = inChk ? -INF_SCORE : evaluate(pos);

    // Reverse Futility Pruning (Static Null Move Pruning)
    if (!isPV && !inChk && depth <= 2 && std::abs(beta) < MATE_BOUND) {
        int margin = 120 * depth;
        if (staticEval - margin >= beta) {
            return staticEval;
        }
    }

    // Null-Move Pruning
    if (allowNull && !isPV && !inChk && depth >= 3 &&
        hasNonPawnMaterial(pos, pos.sideToMove)) {
        int R = (depth >= 6) ? 3 : 2;
        UndoInfo u;
        pos.makeNullMove(u);
        int score = -negamax(pos, depth - 1 - R, -beta, -beta + 1, ply + 1, false);
        pos.unmakeNullMove(u);
        if (stopped) return 0;
        if (score >= beta && score < MATE_BOUND) {
            return beta;
        }
    }

    MoveList list;
    pos.generateLegalMoves(list);
    if (list.count == 0) {
        return inChk ? (-MATE_SCORE + ply) : 0;
    }

    int scores[256];
    orderMoves(pos, list, scores, ttMove, ply);

    int origAlpha = alpha;
    Move bestMove = list.moves[0];
    int bestScore = -INF_SCORE;

    for (int i = 0; i < list.count; ++i) {
        pickBestMove(list, scores, i);
        Move m = list.moves[i];
        bool isQuiet = !(m.flags & FLAG_CAPTURE) && (m.promo == 0);

        UndoInfo u;
        pos.makeMove(m, u);
        bool givesCheck = pos.inCheck();

        int score;
        if (i == 0) {
            score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
        } else {
            // Late Move Reductions (LMR)
            int reduction = 0;
            if (depth >= 3 && i >= 3 && isQuiet && !inChk && !givesCheck) {
                reduction = 1;
                if (depth >= 6 && i >= 10) reduction = 2;
                if (isPV && reduction > 1) reduction = 1;
            }
            score = -negamax(pos, depth - 1 - reduction, -alpha - 1, -alpha, ply + 1, true);
            if (reduction > 0 && score > alpha && !stopped) {
                score = -negamax(pos, depth - 1, -alpha - 1, -alpha, ply + 1, true);
            }
            if (score > alpha && score < beta && !stopped) {
                score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
            }
        }
        pos.unmakeMove(m, u);

        if (stopped) return 0;

        if (score > bestScore) {
            bestScore = score;
            bestMove  = m;
            if (score > alpha) {
                alpha = score;
                if (alpha >= beta) {
                    if (isQuiet && ply < MAX_PLY) {
                        uint16_t pm = packMove(m);
                        if (killers[ply][0] != pm) {
                            killers[ply][1] = killers[ply][0];
                            killers[ply][0] = pm;
                        }
                        int32_t& h = history[pos.sideToMove][m.from][m.to];
                        h += depth * depth;
                        if (h > 65000) {
                            for (int f = 0; f < 64; ++f)
                                for (int t = 0; t < 64; ++t)
                                    history[pos.sideToMove][f][t] >>= 1;
                        }
                    }
                    break;
                }
            }
        }
    }

    // Store in Transposition Table (always replace if empty, same key, deeper, or older)
    if (tte.key == 0 || tte.key == pos.hash || tte.depth <= depth || tte.age != ttAge) {
        tte.key      = pos.hash;
        tte.score    = static_cast<int16_t>(scoreToTT(bestScore, ply));
        tte.bestMove = packMove(bestMove);
        tte.depth    = static_cast<int8_t>(depth);
        tte.age      = ttAge;
        if (bestScore <= origAlpha)      tte.flag = TT_ALPHA;
        else if (bestScore >= beta)      tte.flag = TT_BETA;
        else                             tte.flag = TT_EXACT;
    }

    return bestScore;
}

// ============================================================================
// Top-Level Search (Full Strength ~2000 Elo)
// ============================================================================

SearchResult Engine::search(const Position& pos, const SearchLimits& limits) {
    SearchResult res;
    MoveList rootMoves;
    pos.generateLegalMoves(rootMoves);
    if (rootMoves.count == 0) return res;

    res.bestMove = rootMoves.moves[0];
    if (rootMoves.count == 1) {
        res.depthReached = 1;
        res.scoreCp = evaluate(pos);
        res.whiteScoreCp = (pos.sideToMove == WHITE) ? res.scoreCp : -res.scoreCp;
        return res;
    }

    ++ttAge;
    std::memset(killers, 0, sizeof(killers));
    for (int c = 0; c < 2; ++c)
        for (int f = 0; f < 64; ++f)
            for (int t = 0; t < 64; ++t)
                history[c][f][t] >>= 2;

    startTimeMs   = nowMs();
    hardTimeMs    = limits.timeMs;
    nodeLimit     = limits.maxNodes;
    nodes         = 0;
    stopped       = false;
    useQuiescence = true;

    Position work = pos;
    int prevScore = 0;

    int maxD = (limits.maxDepth > MAX_PLY - 4) ? (MAX_PLY - 4) : limits.maxDepth;
    if (maxD < 1) maxD = 1;

    for (int d = 1; d <= maxD; ++d) {
        int alpha = -INF_SCORE;
        int beta  =  INF_SCORE;
        int window = 50;

        if (d >= 4 && std::abs(prevScore) < MATE_BOUND) {
            alpha = prevScore - window;
            beta  = prevScore + window;
        }

        int score = 0;
        while (true) {
            score = negamax(work, d, alpha, beta, 0, true);
            if (stopped) break;
            if (score <= alpha) {
                alpha = (alpha - window * 2 < -INF_SCORE) ? -INF_SCORE : (alpha - window * 2);
                window *= 2;
            } else if (score >= beta) {
                beta  = (beta + window * 2 > INF_SCORE) ? INF_SCORE : (beta + window * 2);
                window *= 2;
            } else {
                break;
            }
            if (window > 2000) {
                alpha = -INF_SCORE;
                beta  =  INF_SCORE;
            }
        }

        if (stopped && d > 1) break;

        prevScore = score;
        res.scoreCp = score;
        res.depthReached = d;

        // Retrieve best move from TT and verify legality
        const TTEntry& tte = tt[work.hash & TT_MASK];
        if (tte.key == work.hash && tte.bestMove != 0) {
            for (int i = 0; i < rootMoves.count; ++i) {
                if (matchesPacked(rootMoves.moves[i], tte.bestMove)) {
                    res.bestMove = rootMoves.moves[i];
                    break;
                }
            }
        }

        // Stop early if forced mate found or over 55% of soft time spent
        if (std::abs(score) > MATE_BOUND) break;
        if (hardTimeMs > 0 && (nowMs() - startTimeMs) >= (hardTimeMs * 55U) / 100U) {
            break;
        }
    }

    res.nodes = nodes;
    res.whiteScoreCp = (pos.sideToMove == WHITE) ? res.scoreCp : -res.scoreCp;
    if (res.scoreCp > MATE_BOUND) {
        int plies = MATE_SCORE - res.scoreCp;
        res.mateIn = (plies + 1) / 2;
    } else if (res.scoreCp < -MATE_BOUND) {
        int plies = MATE_SCORE + res.scoreCp;
        res.mateIn = -((plies + 1) / 2);
    }
    return res;
}

// ============================================================================
// Calibrated Human-Like Elo Bots (100 / 500 / 1000 / 1500 / 2000)
// ============================================================================

SearchResult Engine::searchHumanized(const Position& pos, int depth, bool qsearch,
                                     int noiseCp, int blunderChancePct,
                                     uint64_t maxNodes, uint32_t timeMs) {
    SearchResult res;
    MoveList list;
    pos.generateLegalMoves(list);
    if (list.count == 0) return res;
    res.bestMove = list.moves[0];
    if (list.count == 1) {
        res.depthReached = 1;
        res.scoreCp = evaluate(pos);
        res.whiteScoreCp = (pos.sideToMove == WHITE) ? res.scoreCp : -res.scoreCp;
        return res;
    }

    ++ttAge;
    std::memset(killers, 0, sizeof(killers));
    startTimeMs   = nowMs();
    hardTimeMs    = timeMs;
    nodeLimit     = maxNodes;
    nodes         = 0;
    stopped       = false;
    useQuiescence = qsearch;

    int moveScores[256];
    int noisyScores[256];
    Position work = pos;

    int bestTrueIdx = 0;
    int bestTrueScore = -INF_SCORE;

    // Score every root move at the calibrated depth
    for (int i = 0; i < list.count; ++i) {
        UndoInfo u;
        work.makeMove(list.moves[i], u);
        int sc;
        if (work.inCheck()) {
            MoveList opp;
            work.generateLegalMoves(opp);
            if (opp.count == 0) {
                sc = MATE_SCORE - 1; // Immediate checkmate!
            } else {
                sc = (depth <= 1) ? -evaluate(work)
                                  : -negamax(work, depth - 1, -INF_SCORE, INF_SCORE, 1, true);
            }
        } else {
            if (depth <= 1) {
                sc = qsearch ? -quiesce(work, -INF_SCORE, INF_SCORE, 1)
                             : -evaluate(work);
            } else {
                sc = -negamax(work, depth - 1, -INF_SCORE, INF_SCORE, 1, true);
            }
        }
        work.unmakeMove(list.moves[i], u);

        if (stopped) {
            // Fallback static score for remaining moves if time/node cap hit
            UndoInfo u2;
            work.makeMove(list.moves[i], u2);
            sc = -evaluate(work);
            work.unmakeMove(list.moves[i], u2);
        }

        moveScores[i] = sc;
        if (sc > bestTrueScore) {
            bestTrueScore = sc;
            bestTrueIdx = i;
        }

        // Apply calibrated Gaussian-like noise (sum of 2 uniform draws)
        int noise = (randRange(-noiseCp, noiseCp) + randRange(-noiseCp, noiseCp)) / 2;
        noisyScores[i] = sc + noise;
    }

    // Even lower-rated players spot immediate Mate-in-1 most of the time
    int chosenIdx = bestTrueIdx;
    bool foundMate1 = (bestTrueScore >= MATE_SCORE - 2);
    if (foundMate1 && (randRange(1, 100) > blunderChancePct)) {
        chosenIdx = bestTrueIdx;
    } else {
        // Pick highest noisy score (never a purely random move!)
        chosenIdx = 0;
        int bestNoisy = noisyScores[0];
        for (int i = 1; i < list.count; ++i) {
            if (noisyScores[i] > bestNoisy) {
                bestNoisy = noisyScores[i];
                chosenIdx = i;
            }
        }

        // Occasional human tactical slip at lower Elos (picks 2nd-5th plausible move)
        if (blunderChancePct > 0 && list.count >= 3 &&
            randRange(1, 100) <= blunderChancePct) {
            // Gather top 5 candidates by noisy score and pick #2..#4
            int topIdx[5];
            int topCount = 0;
            bool used[256] = { false };
            int limitK = (list.count < 5) ? list.count : 5;
            for (int k = 0; k < limitK; ++k) {
                int bi = -1, bs = -INF_SCORE - 10000;
                for (int i = 0; i < list.count; ++i) {
                    if (!used[i] && noisyScores[i] > bs) {
                        bs = noisyScores[i];
                        bi = i;
                    }
                }
                if (bi >= 0) {
                    used[bi] = true;
                    topIdx[topCount++] = bi;
                }
            }
            if (topCount >= 2) {
                chosenIdx = topIdx[randRange(1, topCount - 1)];
            }
        }
    }

    res.bestMove = list.moves[chosenIdx];
    res.scoreCp = moveScores[chosenIdx];
    res.whiteScoreCp = (pos.sideToMove == WHITE) ? res.scoreCp : -res.scoreCp;
    res.depthReached = depth;
    res.nodes = nodes;
    return res;
}

SearchResult Engine::chooseMove(const Position& pos, Difficulty diff,
                                uint32_t remainingMs, uint32_t incrementMs) {
    // Dynamic time budget for timed games (Bullet / Blitz / Rapid)
    auto clampTime = [&](uint32_t baseMs) -> uint32_t {
        if (remainingMs == 0) return baseMs;
        uint32_t budget = remainingMs / 25U + (incrementMs * 3U) / 4U;
        if (budget < 120U) budget = 120U;
        if (remainingMs < 5000U && budget > remainingMs / 6U) {
            budget = (remainingMs / 6U > 80U) ? (remainingMs / 6U) : 80U;
        }
        return (budget < baseMs) ? budget : baseMs;
    };

    switch (diff) {
        case ELO_100:
            // Beginner: Depth 1, no quiescence (takes free pieces, misses recaptures)
            return searchHumanized(pos, 1, false, 280, 32, 600, clampTime(200));

        case ELO_500:
            // Easy: Depth 1 + shallow quiescence awareness, misses 2-move tactics
            return searchHumanized(pos, 1, true, 165, 22, 1800, clampTime(300));

        case ELO_1000:
            // Mid: Depth 2 + quiescence, moderate positional inaccuracy
            return searchHumanized(pos, 2, true, 80, 10, 5000, clampTime(500));

        case ELO_1500:
            // Hard: Depth 4 + quiescence, solid club play with occasional slight slips
            return searchHumanized(pos, 4, true, 24, 3, 25000, clampTime(1000));

        case ELO_2000:
        default: {
            SearchLimits lim;
            lim.maxDepth = 12;
            lim.timeMs   = clampTime(2400);
            lim.maxNodes = 0;
            return search(pos, lim);
        }
    }
}

// ============================================================================
// Coach Mode Analyzer (Chess.com-style move grading & feedback)
// ============================================================================

CoachReport Engine::analyzeUserMove(const Position& posBefore, Move userMove,
                                    bool isBookMove) {
    CoachReport rep;
    int mover = posBefore.sideToMove;

    // 1. Find the engine's best move before the user moved
    SearchLimits lim;
    lim.maxDepth = 6;
    lim.timeMs   = 350;
    lim.maxNodes = 35000;
    SearchResult beforeRes = search(posBefore, lim);

    rep.bestMove = beforeRes.bestMove;
    rep.evalBeforeWhite = beforeRes.whiteScoreCp;
    moveToSAN(posBefore, beforeRes.bestMove, rep.bestMoveSAN);

    int bestForMover = beforeRes.scoreCp;

    // 2. Apply user's move and evaluate the resulting position
    Position posAfter = posBefore;
    UndoInfo u;
    posAfter.makeMove(userMove, u);

    int afterForMover = 0;
    GameState gs = posAfter.getGameState();
    if (gs == STATE_CHECKMATE_WHITE_WINS || gs == STATE_CHECKMATE_BLACK_WINS) {
        afterForMover = MATE_SCORE - 1;
        rep.evalAfterWhite = (mover == WHITE) ? (MATE_SCORE - 1) : -(MATE_SCORE - 1);
        rep.mateAfterWhite = (mover == WHITE) ? 1 : -1;
    } else if (gs != STATE_PLAYING) {
        afterForMover = 0;
        rep.evalAfterWhite = 0;
    } else if (userMove == beforeRes.bestMove) {
        afterForMover = bestForMover;
        rep.evalAfterWhite = beforeRes.whiteScoreCp;
        rep.mateAfterWhite = (mover == WHITE) ? beforeRes.mateIn : -beforeRes.mateIn;
    } else {
        SearchLimits limAfter;
        limAfter.maxDepth = 5;
        limAfter.timeMs   = 250;
        limAfter.maxNodes = 25000;
        SearchResult afterRes = search(posAfter, limAfter);
        afterForMover = -afterRes.scoreCp; // Flip opponent's score to mover's POV
        rep.evalAfterWhite = afterRes.whiteScoreCp;
        if (afterRes.mateIn != 0) {
            // afterRes.mateIn is from opponent's POV
            int opp = posAfter.sideToMove;
            rep.mateAfterWhite = (opp == WHITE) ? afterRes.mateIn : -afterRes.mateIn;
        }
    }

    // 3. Compute centipawn loss (clamped for non-mate comparisons)
    auto clampEval = [](int s) {
        if (s > 1500)  return 1500;
        if (s < -1500) return -1500;
        return s;
    };
    int loss = clampEval(bestForMover) - clampEval(afterForMover);
    if (loss < 0) loss = 0;
    rep.cpLoss = loss;

    // 4. Classify Move Grade
    bool missedMate  = (bestForMover > MATE_BOUND && afterForMover < MATE_BOUND);
    bool allowedMate = (bestForMover > -MATE_BOUND && afterForMover < -MATE_BOUND);

    if (isBookMove && loss <= 50) {
        rep.grade = GRADE_BOOK;
        std::snprintf(rep.comment, sizeof(rep.comment), "Book move! Solid opening.");
        return rep;
    }

    if (userMove == beforeRes.bestMove || loss <= 10) {
        // Check for "Brilliant" (a winning sacrifice / tactic where moving piece is attacked)
        bool sacrificed = posAfter.isSquareAttacked(userMove.to, posAfter.sideToMove) &&
                          pieceType(posBefore.board[userMove.from]) >= KNIGHT &&
                          !(userMove.flags & FLAG_CAPTURE) &&
                          afterForMover >= 150;
        if (sacrificed) {
            rep.grade = GRADE_BRILLIANT;
            std::snprintf(rep.comment, sizeof(rep.comment), "Brilliant tactic! Sharp play.");
        } else {
            rep.grade = GRADE_BEST;
            if (gs == STATE_CHECKMATE_WHITE_WINS || gs == STATE_CHECKMATE_BLACK_WINS) {
                std::snprintf(rep.comment, sizeof(rep.comment), "Checkmate! Well played.");
            } else if (userMove.flags & FLAG_CASTLE) {
                std::snprintf(rep.comment, sizeof(rep.comment), "Best move! King is safe.");
            } else {
                std::snprintf(rep.comment, sizeof(rep.comment), "Best move in this position!");
            }
        }
    } else if (allowedMate) {
        rep.grade = GRADE_BLUNDER;
        std::snprintf(rep.comment, sizeof(rep.comment), "Blunder! Allows checkmate. Best: %s", rep.bestMoveSAN);
    } else if (missedMate) {
        rep.grade = GRADE_BLUNDER;
        std::snprintf(rep.comment, sizeof(rep.comment), "Missed checkmate! Play %s", rep.bestMoveSAN);
    } else if (loss <= 30) {
        rep.grade = GRADE_EXCELLENT;
        std::snprintf(rep.comment, sizeof(rep.comment), "Excellent move! (Best: %s)", rep.bestMoveSAN);
    } else if (loss <= 65) {
        rep.grade = GRADE_GOOD;
        std::snprintf(rep.comment, sizeof(rep.comment), "Good move. %s was slightly better.", rep.bestMoveSAN);
    } else if (loss <= 130) {
        rep.grade = GRADE_INACCURACY;
        std::snprintf(rep.comment, sizeof(rep.comment), "Inaccuracy. Better was %s", rep.bestMoveSAN);
    } else if (loss <= 250) {
        rep.grade = GRADE_MISTAKE;
        std::snprintf(rep.comment, sizeof(rep.comment), "Mistake! Missed %s", rep.bestMoveSAN);
    } else {
        rep.grade = GRADE_BLUNDER;
        // Detect if the moved piece was hung on an undefended square
        int opp = posAfter.sideToMove;
        bool movedAttacked = posAfter.isSquareAttacked(userMove.to, opp);
        bool movedDefended = posAfter.isSquareAttacked(userMove.to, mover);
        int pt = pieceType(posAfter.board[userMove.to]);
        static const char* ptNames[7] = { "", "Pawn", "Knight", "Bishop", "Rook", "Queen", "King" };
        if (movedAttacked && !movedDefended && pt >= KNIGHT && pt <= QUEEN) {
            std::snprintf(rep.comment, sizeof(rep.comment), "Blunder! Hung %s. Play %s",
                          ptNames[pt], rep.bestMoveSAN);
        } else {
            std::snprintf(rep.comment, sizeof(rep.comment), "Blunder! Best was %s", rep.bestMoveSAN);
        }
    }

    return rep;
}

SearchResult Engine::getHint(const Position& pos) {
    SearchLimits lim;
    lim.maxDepth = 7;
    lim.timeMs   = 500;
    lim.maxNodes = 50000;
    return search(pos, lim);
}

// ============================================================================
// UI Label Helpers
// ============================================================================

const char* Engine::difficultyName(Difficulty d) {
    switch (d) {
        case ELO_100:  return "100 Elo (Bad)";
        case ELO_500:  return "500 Elo (Easy)";
        case ELO_1000: return "1000 Elo (Mid)";
        case ELO_1500: return "1500 Elo (Hard)";
        case ELO_2000: return "2000 Elo (Expert)";
        default:       return "1000 Elo (Mid)";
    }
}

int Engine::difficultyElo(Difficulty d) {
    static const int elos[5] = { 100, 500, 1000, 1500, 2000 };
    return elos[(d <= ELO_2000) ? d : 2];
}

const char* Engine::gradeName(MoveGrade g) {
    switch (g) {
        case GRADE_BOOK:       return "Book";
        case GRADE_BRILLIANT:  return "Brilliant!!";
        case GRADE_BEST:       return "Best";
        case GRADE_EXCELLENT:  return "Excellent";
        case GRADE_GOOD:       return "Good";
        case GRADE_INACCURACY: return "Inaccuracy?!";
        case GRADE_MISTAKE:    return "Mistake?";
        case GRADE_BLUNDER:    return "Blunder??";
        default:               return "Good";
    }
}

} // namespace Chess