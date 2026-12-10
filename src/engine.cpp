#include "engine.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace Chess;

namespace {

constexpr int INF_SCORE = 30000;
constexpr int MAX_SEARCH_PLY = 32;
constexpr int MAX_QSEARCH_PLY = 40;

constexpr int MG_VALUE[7] = {0, 82, 337, 365, 477, 1025, 0};
constexpr int EG_VALUE[7] = {0, 94, 281, 297, 512, 936, 0};
constexpr int PHASE_WEIGHT[7] = {0, 0, 1, 1, 2, 4, 0};

// Visual board orientation: index 0 = a8, index 63 = h1
constexpr int MG_PAWN_PST[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
     98, 134,  61,  95,  68, 126,  34, -11,
     -6,   7,  26,  31,  65,  56,  25, -20,
    -14,  13,   6,  21,  23,  12,  17, -23,
    -27,  -2,  -5,  12,  17,   6,  10, -25,
    -26,  -4,  -4, -10,   3,   3,  33, -12,
    -35,  -1, -20, -23, -15,  24,  38, -22,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr int EG_PAWN_PST[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr int MG_KNIGHT_PST[64] = {
   -167, -89, -34, -49,  61, -97, -15,-107,
    -73, -41,  72,  36,  23,  62,   7, -17,
    -47,  60,  37,  65,  84, 129,  73,  44,
     -9,  17,  19,  53,  37,  69,  18,  22,
    -13,   4,  16,  13,  28,  19,  21,  -8,
    -23,  -9,  12,  10,  19,  17,  25, -16,
    -29, -53, -12,  -3,  -1,  18, -14, -19,
   -105, -21, -58, -33, -17, -28, -19, -23
};

constexpr int EG_KNIGHT_PST[64] = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64
};

constexpr int MG_BISHOP_PST[64] = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21
};

constexpr int EG_BISHOP_PST[64] = {
    -14, -21, -11,  -8,  -7,  -9, -17, -24,
     -8,  -4,   7, -12,  -3, -13,  -4, -14,
      2,  -8,   0,  -1,  -2,   6,   0,   4,
     -3,   9,  12,   9,  14,  10,   3,   2,
     -6,   3,  13,  19,   7,  10,  -3,  -9,
    -12,  -3,   8,  10,  13,   3,  -7, -15,
    -14, -18,  -7,  -1,   4,  -9, -15, -27,
    -23,  -9, -23,  -5,  -9, -16,  -5, -17
};

constexpr int MG_ROOK_PST[64] = {
     32,  42,  32,  51,  63,   9,  31,  43,
     27,  32,  58,  62,  80,  67,  26,  44,
     -5,  19,  26,  36,  17,  45,  61,  16,
    -24, -11,   7,  26,  24,  35,  -8, -20,
    -36, -26, -12,  -1,   9,  -7,   6, -23,
    -45, -25, -16, -17,   3,   0,  -5, -33,
    -44, -16, -20,  -9,  -1,  11,  -6, -71,
    -19, -13,   1,  17,  16,   7, -37, -26
};

constexpr int EG_ROOK_PST[64] = {
     13,  10,  18,  15,  12,  12,   8,   5,
     11,  13,  13,  11,  -3,   3,   8,   3,
      7,   7,   7,   5,   4,  -3,  -5,  -3,
      4,   3,  13,   1,   2,   1,  -1,   2,
      3,   5,   8,   4,  -5,  -6,  -8, -11,
     -4,   0,  -5,  -1,  -7, -12,  -8, -16,
     -6,  -6,   0,   2,  -9,  -9, -11,  -3,
     -9,   2,   3,  -1,  -5, -13,   4, -20
};

constexpr int MG_QUEEN_PST[64] = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50
};

constexpr int EG_QUEEN_PST[64] = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41
};

constexpr int MG_KING_PST[64] = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14
};

constexpr int EG_KING_PST[64] = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};

inline int scoreToMateMoves(int score, int mateScore, int mateBound) {
    if (score >= mateBound) {
        int plies = mateScore - score;
        int m = (plies + 1) / 2;
        return (m < 1) ? 1 : m;
    }
    if (score <= -mateBound) {
        int plies = mateScore + score;
        int m = (plies + 1) / 2;
        return -((m < 1) ? 1 : m);
    }
    return 0;
}

} // namespace

Engine::Engine() {
    clearTables();
}

void Engine::setClockCallback(uint32_t (*fn)()) {
    clockFn = fn;
}

void Engine::seedRng(uint32_t seed) {
    rngState = (seed != 0U) ? seed : 0x9E3779B9U;
}

void Engine::clearTables() {
    std::memset(tt, 0, sizeof(tt));
    std::memset(killers, 0, sizeof(killers));
    std::memset(history, 0, sizeof(history));
    ttAge = 0;
}

uint32_t Engine::nowMs() const {
    return clockFn ? clockFn() : 0U;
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
    uint32_t span = static_cast<uint32_t>(hi - lo + 1);
    return lo + static_cast<int>(nextRand() % span);
}

void Engine::checkLimits() {
    if (stopped) return;
    if (nodeLimit > 0 && nodes >= nodeLimit) {
        stopped = true;
        return;
    }
    if (clockFn && timeLimitMs > 0 && (nodes & 1023ULL) == 0ULL) {
        if ((nowMs() - startMs) >= timeLimitMs) {
            stopped = true;
        }
    }
}

int Engine::scoreToTT(int score, int ply) {
    if (score >= MATE_BOUND) return score + ply;
    if (score <= -MATE_BOUND) return score - ply;
    return score;
}

int Engine::scoreFromTT(int score, int ply) {
    if (score >= MATE_BOUND) return score - ply;
    if (score <= -MATE_BOUND) return score + ply;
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
    switch (pt) {
        case PAWN:   return 100;
        case KNIGHT: return 320;
        case BISHOP: return 330;
        case ROOK:   return 500;
        case QUEEN:  return 900;
        case KING:   return 20000;
        default:     return 0;
    }
}

int Engine::evaluate(const Position& pos) {
    int mg[2] = {0, 0};
    int eg[2] = {0, 0};
    int bishops[2] = {0, 0};
    int phase = 0;

    for (int sq = 0; sq < 64; ++sq) {
        uint8_t pc = pos.board[sq];
        if (pc == EMPTY) continue;

        int c = pieceColor(pc);
        int pt = pieceType(pc);
        int pstSq = (c == WHITE) ? (sq ^ 56) : sq;

        phase += PHASE_WEIGHT[pt];
        mg[c] += MG_VALUE[pt];
        eg[c] += EG_VALUE[pt];

        switch (pt) {
            case PAWN:
                mg[c] += MG_PAWN_PST[pstSq];
                eg[c] += EG_PAWN_PST[pstSq];
                break;
            case KNIGHT:
                mg[c] += MG_KNIGHT_PST[pstSq];
                eg[c] += EG_KNIGHT_PST[pstSq];
                break;
            case BISHOP:
                mg[c] += MG_BISHOP_PST[pstSq];
                eg[c] += EG_BISHOP_PST[pstSq];
                bishops[c]++;
                break;
            case ROOK:
                mg[c] += MG_ROOK_PST[pstSq];
                eg[c] += EG_ROOK_PST[pstSq];
                break;
            case QUEEN:
                mg[c] += MG_QUEEN_PST[pstSq];
                eg[c] += EG_QUEEN_PST[pstSq];
                break;
            case KING:
                mg[c] += MG_KING_PST[pstSq];
                eg[c] += EG_KING_PST[pstSq];
                break;
            default:
                break;
        }
    }

    if (bishops[WHITE] >= 2) {
        mg[WHITE] += 30;
        eg[WHITE] += 45;
    }
    if (bishops[BLACK] >= 2) {
        mg[BLACK] += 30;
        eg[BLACK] += 45;
    }

    if (phase > 24) phase = 24;
    int mgScore = mg[WHITE] - mg[BLACK];
    int egScore = eg[WHITE] - eg[BLACK];
    int score = (mgScore * phase + egScore * (24 - phase)) / 24;

    // Small tempo bonus for side to move
    score += (pos.sideToMove == WHITE) ? 10 : -10;

    return (pos.sideToMove == WHITE) ? score : -score;
}

void Engine::orderMoves(const Position& pos, MoveList& list, int* scores,
                        uint16_t ttMove, int ply) const {
    for (int i = 0; i < list.count; ++i) {
        Move m = list.moves[i];
        uint16_t packed = packMove(m);

        if (ttMove != 0 && packed == ttMove) {
            scores[i] = 2000000;
            continue;
        }

        int s = 0;
        if (m.flags & FLAG_CAPTURE) {
            int victimPt = (m.flags & FLAG_EP) ? PAWN : pieceType(pos.board[m.to]);
            int attackerPt = pieceType(pos.board[m.from]);
            s = 1000000 + pieceValSimple(victimPt) * 16 - pieceValSimple(attackerPt);
        } else {
            if (ply < MAX_PLY) {
                if (packed == killers[ply][0]) {
                    s = 900000;
                } else if (packed == killers[ply][1]) {
                    s = 800000;
                } else {
                    s = history[pos.sideToMove][m.from][m.to];
                }
            }
        }

        if (m.flags & FLAG_PROMO) {
            s += 950000 + pieceValSimple(m.promo);
        }

        scores[i] = s;
    }
}

void Engine::pickBestMove(MoveList& list, int* scores, int startIdx) {
    int bestIdx = startIdx;
    int bestScore = scores[startIdx];
    for (int i = startIdx + 1; i < list.count; ++i) {
        if (scores[i] > bestScore) {
            bestScore = scores[i];
            bestIdx = i;
        }
    }
    if (bestIdx != startIdx) {
        std::swap(list.moves[startIdx], list.moves[bestIdx]);
        std::swap(scores[startIdx], scores[bestIdx]);
    }
}

int Engine::quiesce(Position& pos, int alpha, int beta, int ply) {
    nodes++;
    checkLimits();
    if (stopped) return 0;

    int standPat = evaluate(pos);
    if (ply >= MAX_QSEARCH_PLY) return standPat;

    if (standPat >= beta) return beta;
    if (standPat > alpha) alpha = standPat;

    MoveList captures;
    pos.generateLegalCaptures(captures);
    if (captures.count == 0) return alpha;

    int scores[256];
    orderMoves(pos, captures, scores, 0, ply);

    for (int i = 0; i < captures.count; ++i) {
        pickBestMove(captures, scores, i);
        Move m = captures.moves[i];

        // Delta pruning for clearly losing captures
        if (!(m.flags & FLAG_PROMO)) {
            int capPt = (m.flags & FLAG_EP) ? PAWN : pieceType(pos.board[m.to]);
            if (standPat + pieceValSimple(capPt) + 200 < alpha) {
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
    nodes++;
    checkLimits();
    if (stopped) return 0;

    if (ply > 0) {
        if (pos.halfmove >= 100 || pos.isRepetition(2) || pos.isInsufficientMaterial()) {
            return 0;
        }
    }

    bool inChk = pos.inCheck();
    if (inChk && ply < MAX_SEARCH_PLY - 1) {
        depth++;
    }

    if (depth <= 0 || ply >= MAX_SEARCH_PLY) {
        return useQuiescence ? quiesce(pos, alpha, beta, ply) : evaluate(pos);
    }

    int origAlpha = alpha;
    uint16_t ttMove = 0;
    TTEntry& tte = tt[static_cast<uint32_t>(pos.hash) & TT_MASK];
    if (tte.key == pos.hash && tte.flag != TT_NONE) {
        ttMove = tte.bestMove;
        if (ply > 0 && tte.depth >= depth) {
            int ttScore = scoreFromTT(tte.score, ply);
            if (tte.flag == TT_EXACT) return ttScore;
            if (tte.flag == TT_ALPHA && ttScore <= alpha) return alpha;
            if (tte.flag == TT_BETA && ttScore >= beta) return beta;
        }
    }

    // Null-move pruning
    if (allowNull && !inChk && ply > 0 && depth >= 3 && hasNonPawnMaterial(pos, pos.sideToMove)) {
        UndoInfo u;
        pos.makeNullMove(u);
        int r = (depth >= 6) ? 3 : 2;
        int nullScore = -negamax(pos, depth - 1 - r, -beta, -beta + 1, ply + 1, false);
        pos.unmakeNullMove(u);

        if (stopped) return 0;
        if (nullScore >= beta && nullScore < MATE_BOUND) {
            return beta;
        }
    }

    MoveList legal;
    pos.generateLegalMoves(legal);
    if (legal.count == 0) {
        return inChk ? (-MATE_SCORE + ply) : 0;
    }

    int scores[256];
    orderMoves(pos, legal, scores, ttMove, ply);

    int bestScore = -INF_SCORE;
    Move bestMove = legal.moves[0];

    for (int i = 0; i < legal.count; ++i) {
        pickBestMove(legal, scores, i);
        Move m = legal.moves[i];

        UndoInfo u;
        pos.makeMove(m, u);

        int score;
        bool isQuiet = !(m.flags & (FLAG_CAPTURE | FLAG_PROMO));

        if (i == 0) {
            score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
        } else {
            int reduction = 0;
            if (depth >= 3 && i >= 4 && isQuiet && !inChk && !pos.inCheck()) {
                reduction = (i >= 10 && depth >= 5) ? 2 : 1;
            }

            score = -negamax(pos, depth - 1 - reduction, -alpha - 1, -alpha, ply + 1, true);
            if (!stopped && score > alpha && reduction > 0) {
                score = -negamax(pos, depth - 1, -alpha - 1, -alpha, ply + 1, true);
            }
            if (!stopped && score > alpha && score < beta) {
                score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
            }
        }

        pos.unmakeMove(m, u);
        if (stopped) return 0;

        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
            if (score > alpha) {
                alpha = score;
                if (alpha >= beta) {
                    if (isQuiet && ply < MAX_PLY) {
                        uint16_t pm = packMove(m);
                        if (killers[ply][0] != pm) {
                            killers[ply][1] = killers[ply][0];
                            killers[ply][0] = pm;
                        }
                        int& h = history[pos.sideToMove][m.from][m.to];
                        h += depth * depth;
                        if (h > 500000) h = 500000;
                    }
                    break;
                }
            }
        }
    }

    if (!stopped) {
        uint8_t flag = TT_EXACT;
        if (bestScore <= origAlpha) flag = TT_ALPHA;
        else if (bestScore >= beta) flag = TT_BETA;

        if (tte.key != pos.hash || depth >= tte.depth || tte.age != ttAge) {
            tte.key = pos.hash;
            tte.score = static_cast<int16_t>(scoreToTT(bestScore, ply));
            tte.depth = static_cast<int8_t>(depth);
            tte.flag = flag;
            tte.age = ttAge;
            tte.bestMove = packMove(bestMove);
        }
    }

    return bestScore;
}

SearchResult Engine::search(const Position& pos, const SearchLimits& limits) {
    SearchResult res;
    Position work = pos;

    MoveList rootMoves;
    work.generateLegalMoves(rootMoves);
    if (rootMoves.count == 0) {
        res.bestMove = nullMove();
        res.score = work.inCheck() ? -MATE_SCORE : 0;
        res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
        res.mateIn = scoreToMateMoves(res.score, MATE_SCORE, MATE_BOUND);
        return res;
    }

    res.bestMove = rootMoves.moves[0];
    if (rootMoves.count == 1) {
        res.depth = 1;
        res.nodes = 1;
        res.score = evaluate(work);
        res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
        return res;
    }

    ttAge++;
    nodes = 0;
    nodeLimit = limits.maxNodes;
    startMs = nowMs();
    timeLimitMs = (limits.maxTimeMs > 0) ? static_cast<uint32_t>(limits.maxTimeMs) : 0U;
    stopped = false;
    useQuiescence = limits.useQuiescence;

    int maxDepth = limits.maxDepth;
    if (maxDepth < 1) maxDepth = 1;
    if (maxDepth > MAX_SEARCH_PLY) maxDepth = MAX_SEARCH_PLY;

    Move bestOverall = rootMoves.moves[0];
    int bestScoreOverall = 0;
    int completedDepth = 0;

    for (int d = 1; d <= maxDepth; ++d) {
        int scores[256];
        orderMoves(work, rootMoves, scores, packMove(bestOverall), 0);

        int alpha = -INF_SCORE;
        int beta = INF_SCORE;
        Move iterBest = rootMoves.moves[0];
        int iterScore = -INF_SCORE;

        for (int i = 0; i < rootMoves.count; ++i) {
            pickBestMove(rootMoves, scores, i);
            Move m = rootMoves.moves[i];

            UndoInfo u;
            work.makeMove(m, u);
            int score;
            if (i == 0) {
                score = -negamax(work, d - 1, -beta, -alpha, 1, true);
            } else {
                score = -negamax(work, d - 1, -alpha - 1, -alpha, 1, true);
                if (!stopped && score > alpha) {
                    score = -negamax(work, d - 1, -beta, -alpha, 1, true);
                }
            }
            work.unmakeMove(m, u);

            if (stopped) break;

            if (score > iterScore) {
                iterScore = score;
                iterBest = m;
                if (score > alpha) alpha = score;
            }
        }

        if (stopped) {
            if (completedDepth == 0 && iterScore > -INF_SCORE) {
                bestOverall = iterBest;
                bestScoreOverall = iterScore;
                completedDepth = 1;
            }
            break;
        }

        bestOverall = iterBest;
        bestScoreOverall = iterScore;
        completedDepth = d;

        if (std::abs(bestScoreOverall) >= MATE_BOUND) break;
        if (clockFn && timeLimitMs > 0 && (nowMs() - startMs) * 2U >= timeLimitMs) break;
    }

    res.bestMove = bestOverall;
    res.score = bestScoreOverall;
    res.depth = completedDepth;
    res.nodes = nodes;
    res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
    res.mateIn = scoreToMateMoves(res.score, MATE_SCORE, MATE_BOUND);
    return res;
}

SearchResult Engine::searchHumanized(const Position& pos, int depth, bool qsearch,
                                     int randomnessCp, int blunderChancePct) {
    SearchResult res;
    Position work = pos;

    MoveList legal;
    work.generateLegalMoves(legal);
    if (legal.count == 0) {
        res.bestMove = nullMove();
        res.score = work.inCheck() ? -MATE_SCORE : 0;
        res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
        res.mateIn = scoreToMateMoves(res.score, MATE_SCORE, MATE_BOUND);
        return res;
    }

    if (legal.count == 1) {
        res.bestMove = legal.moves[0];
        res.score = evaluate(work);
        res.depth = 1;
        res.nodes = 1;
        res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
        return res;
    }

    if (blunderChancePct > 0 && randRange(0, 99) < blunderChancePct) {
        int idx = randRange(0, legal.count - 1);
        res.bestMove = legal.moves[idx];
        UndoInfo u;
        work.makeMove(res.bestMove, u);
        res.score = -evaluate(work);
        work.unmakeMove(res.bestMove, u);
        res.depth = 1;
        res.nodes = 1;
        res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
        return res;
    }

    if (depth < 1) depth = 1;
    ttAge++;
    nodes = 0;
    nodeLimit = 40000ULL;
    startMs = nowMs();
    timeLimitMs = 600U;
    stopped = false;
    useQuiescence = qsearch;

    int moveScores[256];
    int bestNoisy = -INF_SCORE;
    int bestIdx = 0;

    for (int i = 0; i < legal.count; ++i) {
        UndoInfo u;
        work.makeMove(legal.moves[i], u);
        int sc = -negamax(work, depth - 1, -INF_SCORE, INF_SCORE, 1, true);
        work.unmakeMove(legal.moves[i], u);

        if (stopped) {
            sc = -evaluate(work);
        }

        moveScores[i] = sc;
        int noisy = sc;
        if (randomnessCp > 0 && std::abs(sc) < MATE_BOUND) {
            noisy += randRange(-randomnessCp, randomnessCp);
        }
        if (noisy > bestNoisy) {
            bestNoisy = noisy;
            bestIdx = i;
        }
    }

    res.bestMove = legal.moves[bestIdx];
    res.score = moveScores[bestIdx];
    res.depth = depth;
    res.nodes = nodes;
    res.whiteScoreCp = (work.sideToMove == WHITE) ? res.score : -res.score;
    res.mateIn = scoreToMateMoves(res.score, MATE_SCORE, MATE_BOUND);
    return res;
}

SearchResult Engine::chooseMove(const Position& pos, Difficulty diff, int timeLimitMsArg) {
    SearchLimits lim;
    lim.maxTimeMs = (timeLimitMsArg > 0) ? timeLimitMsArg : 1000;
    lim.useQuiescence = true;

    switch (diff) {
        case ELO_100:
            return searchHumanized(pos, 1, false, 260, 35);
        case ELO_500:
            return searchHumanized(pos, 1, false, 140, 15);
        case ELO_1000:
            return searchHumanized(pos, 2, true, 65, 5);
        case ELO_1500:
            lim.maxDepth = 4;
            lim.maxNodes = 45000ULL;
            return search(pos, lim);
        case ELO_2000:
        default:
            lim.maxDepth = 6;
            lim.maxNodes = 180000ULL;
            return search(pos, lim);
    }
}

CoachReport Engine::analyzeUserMove(const Position& posBefore, Move userMove, bool isBook) {
    CoachReport rep;
    rep.grade = GRADE_GOOD;
    rep.bestMove = userMove;

    if (isBook) {
        rep.grade = GRADE_BOOK;
        int ev = evaluate(posBefore);
        rep.evalBeforeWhite = (posBefore.sideToMove == WHITE) ? ev : -ev;
        rep.evalAfterWhite = rep.evalBeforeWhite;
        rep.mateAfterWhite = 0;
        rep.cpLoss = 0;
        std::snprintf(rep.comment, sizeof(rep.comment), "Book move.");
        return rep;
    }

    SearchLimits lim;
    lim.maxDepth = 3;
    lim.maxTimeMs = 220;
    lim.maxNodes = 25000ULL;
    lim.useQuiescence = true;

    SearchResult beforeRes = search(posBefore, lim);
    rep.bestMove = beforeRes.bestMove.isNull() ? userMove : beforeRes.bestMove;
    rep.evalBeforeWhite = beforeRes.whiteScoreCp;

    Position posAfter = posBefore;
    UndoInfo u;
    posAfter.makeMove(userMove, u);

    MoveList replies;
    posAfter.generateLegalMoves(replies);
    int afterSideScore = 0;
    if (replies.count == 0) {
        afterSideScore = posAfter.inCheck() ? -MATE_SCORE : 0;
    } else if (posAfter.halfmove >= 100 || posAfter.isRepetition(3) || posAfter.isInsufficientMaterial()) {
        afterSideScore = 0;
    } else {
        SearchResult afterRes = search(posAfter, lim);
        afterSideScore = afterRes.score;
    }

    rep.evalAfterWhite = (posAfter.sideToMove == WHITE) ? afterSideScore : -afterSideScore;
    rep.mateAfterWhite = scoreToMateMoves(rep.evalAfterWhite, MATE_SCORE, MATE_BOUND);

    int moverBefore = (posBefore.sideToMove == WHITE) ? rep.evalBeforeWhite : -rep.evalBeforeWhite;
    int moverAfter = (posBefore.sideToMove == WHITE) ? rep.evalAfterWhite : -rep.evalAfterWhite;
    int loss = moverBefore - moverAfter;
    if (loss < 0) loss = 0;
    if (loss > 2000) loss = 2000;
    rep.cpLoss = loss;

    if (userMove == rep.bestMove || loss <= 15) {
        rep.grade = GRADE_BEST;
    } else if (loss <= 35) {
        rep.grade = GRADE_EXCELLENT;
    } else if (loss <= 75) {
        rep.grade = GRADE_GOOD;
    } else if (loss <= 150) {
        rep.grade = GRADE_INACCURACY;
    } else if (loss <= 300) {
        rep.grade = GRADE_MISTAKE;
    } else {
        rep.grade = GRADE_BLUNDER;
    }

    char bestSan[16] = {0};
    if (!rep.bestMove.isNull()) {
        moveToSAN(posBefore, rep.bestMove, bestSan);
    }

    switch (rep.grade) {
        case GRADE_BEST:
            std::snprintf(rep.comment, sizeof(rep.comment), "Best move!");
            break;
        case GRADE_EXCELLENT:
            std::snprintf(rep.comment, sizeof(rep.comment), "Strong move.");
            break;
        case GRADE_GOOD:
            std::snprintf(rep.comment, sizeof(rep.comment), "Solid. Best: %s", bestSan);
            break;
        case GRADE_INACCURACY:
            std::snprintf(rep.comment, sizeof(rep.comment), "Inaccuracy. Try %s", bestSan);
            break;
        case GRADE_MISTAKE:
            std::snprintf(rep.comment, sizeof(rep.comment), "Mistake. Better: %s", bestSan);
            break;
        case GRADE_BLUNDER:
            std::snprintf(rep.comment, sizeof(rep.comment), "Blunder! Play %s", bestSan);
            break;
        default:
            std::snprintf(rep.comment, sizeof(rep.comment), "Played.");
            break;
    }

    return rep;
}

SearchResult Engine::getHint(const Position& pos, int timeLimitMsArg) {
    SearchLimits lim;
    lim.maxDepth = 5;
    lim.maxTimeMs = (timeLimitMsArg > 0) ? timeLimitMsArg : 800;
    lim.maxNodes = 80000ULL;
    lim.useQuiescence = true;
    return search(pos, lim);
}

const char* Engine::difficultyName(Difficulty d) {
    switch (d) {
        case ELO_100:  return "100 ELO";
        case ELO_500:  return "500 ELO";
        case ELO_1000: return "1000 ELO";
        case ELO_1500: return "1500 ELO";
        case ELO_2000: return "2000 ELO";
        default:       return "1000 ELO";
    }
}

int Engine::difficultyElo(Difficulty d) {
    switch (d) {
        case ELO_100:  return 100;
        case ELO_500:  return 500;
        case ELO_1000: return 1000;
        case ELO_1500: return 1500;
        case ELO_2000: return 2000;
        default:       return 1000;
    }
}

const char* Engine::gradeName(MoveGrade g) {
    switch (g) {
        case GRADE_BOOK:       return "Book";
        case GRADE_BRILLIANT:  return "Brilliant";
        case GRADE_BEST:       return "Best";
        case GRADE_EXCELLENT:  return "Excellent";
        case GRADE_GOOD:       return "Good";
        case GRADE_INACCURACY: return "Inaccuracy";
        case GRADE_MISTAKE:    return "Mistake";
        case GRADE_BLUNDER:    return "Blunder";
        default:               return "Good";
    }
}
