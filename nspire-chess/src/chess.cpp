#include "chess.h"
#include <cstring>
#include <cstdio>
#include <cctype>

namespace Chess {

static uint64_t zPiece[16][64];
static uint64_t zSide;
static uint64_t zCastle[16];
static uint64_t zEp[8];
static bool zInitialized = false;

static uint64_t splitmix64(uint64_t& state) {
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void initZobrist() {
    if (zInitialized) return;
    uint64_t seed = 0x5A17C3E9D4F2816BULL;
    for (int p = 0; p < 16; ++p) {
        for (int sq = 0; sq < 64; ++sq) {
            zPiece[p][sq] = splitmix64(seed);
        }
    }
    zSide = splitmix64(seed);
    for (int c = 0; c < 16; ++c) zCastle[c] = splitmix64(seed);
    for (int f = 0; f < 8; ++f)  zEp[f] = splitmix64(seed);
    zInitialized = true;
}

// Automatically clears castling rights whenever a king/rook moves or a rook is captured
static const uint8_t CASTLE_MASK[64] = {
    13, 15, 15, 15, 12, 15, 15, 14, // a1..h1 (0=~WQ, 4=~WK&~WQ, 7=~WK)
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
     7, 15, 15, 15,  3, 15, 15, 11  // a8..h8 (56=~BQ, 60=~BK&~BQ, 63=~BK)
};

Position::Position() {
    initZobrist();
    setStartPos();
}

void Position::setStartPos() {
    setFEN(START_FEN);
}

uint64_t Position::computeHash() const {
    uint64_t h = 0;
    for (int sq = 0; sq < 64; ++sq) {
        if (board[sq] != EMPTY) {
            h ^= zPiece[board[sq]][sq];
        }
    }
    if (sideToMove == BLACK) h ^= zSide;
    h ^= zCastle[castling & 15];
    if (epSquare >= 0) h ^= zEp[epSquare & 7];
    return h;
}

bool Position::setFEN(const char* fen) {
    initZobrist();
    std::memset(board, EMPTY, sizeof(board));
    sideToMove = WHITE;
    castling = 0;
    epSquare = -1;
    halfmove = 0;
    fullmove = 1;
    kingSq[WHITE] = -1;
    kingSq[BLACK] = -1;
    historyPly = 0;

    if (!fen) return false;
    const char* p = fen;
    while (*p == ' ') ++p;

    // 1. Piece placement (rank 7 down to rank 0)
    int r = 7, f = 0;
    while (*p && *p != ' ') {
        char c = *p++;
        if (c == '/') {
            if (f != 8 || r <= 0) return false;
            --r;
            f = 0;
        } else if (c >= '1' && c <= '8') {
            f += (c - '0');
            if (f > 8) return false;
        } else {
            if (f >= 8) return false;
            uint8_t pc = EMPTY;
            switch (c) {
                case 'P': pc = WP; break;
                case 'N': pc = WN; break;
                case 'B': pc = WB; break;
                case 'R': pc = WR; break;
                case 'Q': pc = WQ; break;
                case 'K': pc = WK; break;
                case 'p': pc = BP; break;
                case 'n': pc = BN; break;
                case 'b': pc = BB; break;
                case 'r': pc = BR; break;
                case 'q': pc = BQ; break;
                case 'k': pc = BK; break;
                default: return false;
            }
            int sq = makeSq(r, f);
            board[sq] = pc;
            if (pc == WK) kingSq[WHITE] = sq;
            if (pc == BK) kingSq[BLACK] = sq;
            ++f;
        }
    }
    if (r != 0 || f != 8) return false;
    if (kingSq[WHITE] < 0 || kingSq[BLACK] < 0) return false;

    // 2. Side to move
    while (*p == ' ') ++p;
    if (*p == 'w') sideToMove = WHITE;
    else if (*p == 'b') sideToMove = BLACK;
    else return false;
    ++p;

    // 3. Castling rights
    while (*p == ' ') ++p;
    if (*p == '-') {
        ++p;
    } else {
        while (*p && *p != ' ') {
            switch (*p++) {
                case 'K': castling |= CASTLE_WK; break;
                case 'Q': castling |= CASTLE_WQ; break;
                case 'k': castling |= CASTLE_BK; break;
                case 'q': castling |= CASTLE_BQ; break;
                default: return false;
            }
        }
    }

    // 4. En passant square
    while (*p == ' ') ++p;
    if (*p == '-') {
        epSquare = -1;
        ++p;
    } else if (p[0] >= 'a' && p[0] <= 'h' && p[1] >= '1' && p[1] <= '8') {
        epSquare = static_cast<int8_t>(makeSq(p[1] - '1', p[0] - 'a'));
        p += 2;
    } else if (*p != '\0') {
        return false;
    }

    // 5 & 6. Halfmove and fullmove (optional in truncated FENs)
    while (*p == ' ') ++p;
    if (*p >= '0' && *p <= '9') {
        int hm = 0, fm = 1;
        std::sscanf(p, "%d %d", &hm, &fm);
        halfmove = static_cast<uint16_t>(hm < 0 ? 0 : hm);
        fullmove = static_cast<uint16_t>(fm < 1 ? 1 : fm);
    }

    hash = computeHash();
    hashHistory[0] = hash;
    historyPly = 1;
    return true;
}

void Position::toFEN(char* buf, size_t bufSize) const {
    char tmp[128];
    int idx = 0;
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            uint8_t pc = board[makeSq(r, f)];
            if (pc == EMPTY) {
                ++empty;
            } else {
                if (empty > 0) { tmp[idx++] = static_cast<char>('0' + empty); empty = 0; }
                static const char* pChars = ".PNBRQK..pnbrqk.";
                tmp[idx++] = pChars[pc];
            }
        }
        if (empty > 0) tmp[idx++] = static_cast<char>('0' + empty);
        if (r > 0) tmp[idx++] = '/';
    }
    tmp[idx++] = ' ';
    tmp[idx++] = (sideToMove == WHITE) ? 'w' : 'b';
    tmp[idx++] = ' ';
    if (castling == 0) {
        tmp[idx++] = '-';
    } else {
        if (castling & CASTLE_WK) tmp[idx++] = 'K';
        if (castling & CASTLE_WQ) tmp[idx++] = 'Q';
        if (castling & CASTLE_BK) tmp[idx++] = 'k';
        if (castling & CASTLE_BQ) tmp[idx++] = 'q';
    }
    tmp[idx++] = ' ';
    if (epSquare < 0) {
        tmp[idx++] = '-';
    } else {
        tmp[idx++] = static_cast<char>('a' + sqFile(epSquare));
        tmp[idx++] = static_cast<char>('1' + sqRank(epSquare));
    }
    idx += std::snprintf(tmp + idx, sizeof(tmp) - idx, " %u %u",
                         static_cast<unsigned>(halfmove),
                         static_cast<unsigned>(fullmove));
    tmp[idx] = '\0';
    std::strncpy(buf, tmp, bufSize - 1);
    buf[bufSize - 1] = '\0';
}

bool Position::isSquareAttacked(int sq, int byColor) const {
    int r = sqRank(sq);
    int f = sqFile(sq);

    // 1. Pawn attacks
    if (byColor == WHITE) {
        if (r > 0) {
            if (f > 0 && board[sq - 9] == WP) return true;
            if (f < 7 && board[sq - 7] == WP) return true;
        }
    } else {
        if (r < 7) {
            if (f > 0 && board[sq + 7] == BP) return true;
            if (f < 7 && board[sq + 9] == BP) return true;
        }
    }

    // 2. Knight attacks
    static const int knDr[8] = {-2, -2, -1, -1,  1,  1,  2,  2};
    static const int knDf[8] = {-1,  1, -2,  2, -2,  2, -1,  1};
    uint8_t enemyKnight = makePiece(byColor, KNIGHT);
    for (int i = 0; i < 8; ++i) {
        int nr = r + knDr[i], nf = f + knDf[i];
        if ((nr | nf) >= 0 && nr < 8 && nf < 8) {
            if (board[makeSq(nr, nf)] == enemyKnight) return true;
        }
    }

    // 3. King attacks
    static const int kgDr[8] = {-1, -1, -1,  0,  0,  1,  1,  1};
    static const int kgDf[8] = {-1,  0,  1, -1,  1, -1,  0,  1};
    uint8_t enemyKing = makePiece(byColor, KING);
    for (int i = 0; i < 8; ++i) {
        int nr = r + kgDr[i], nf = f + kgDf[i];
        if ((nr | nf) >= 0 && nr < 8 && nf < 8) {
            if (board[makeSq(nr, nf)] == enemyKing) return true;
        }
    }

    // 4. Diagonal sliders (Bishop / Queen)
    static const int diagDr[4] = {-1, -1,  1,  1};
    static const int diagDf[4] = {-1,  1, -1,  1};
    uint8_t enemyBishop = makePiece(byColor, BISHOP);
    uint8_t enemyQueen  = makePiece(byColor, QUEEN);
    for (int d = 0; d < 4; ++d) {
        int nr = r + diagDr[d], nf = f + diagDf[d];
        while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            uint8_t pc = board[makeSq(nr, nf)];
            if (pc != EMPTY) {
                if (pc == enemyBishop || pc == enemyQueen) return true;
                break;
            }
            nr += diagDr[d];
            nf += diagDf[d];
        }
    }

    // 5. Orthogonal sliders (Rook / Queen)
    static const int orthDr[4] = {-1,  1,  0,  0};
    static const int orthDf[4] = { 0,  0, -1,  1};
    uint8_t enemyRook = makePiece(byColor, ROOK);
    for (int d = 0; d < 4; ++d) {
        int nr = r + orthDr[d], nf = f + orthDf[d];
        while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            uint8_t pc = board[makeSq(nr, nf)];
            if (pc != EMPTY) {
                if (pc == enemyRook || pc == enemyQueen) return true;
                break;
            }
            nr += orthDr[d];
            nf += orthDf[d];
        }
    }

    return false;
}

bool Position::inCheck(int color) const {
    return isSquareAttacked(kingSq[color], color ^ 1);
}

void Position::makeMove(Move m, UndoInfo& u) {
    u.captured = board[m.to];
    u.castling = castling;
    u.epSquare = epSquare;
    u.halfmove = halfmove;
    u.hash     = hash;

    int mover = sideToMove;
    uint8_t pc = board[m.from];

    if (epSquare >= 0) hash ^= zEp[epSquare & 7];
    hash ^= zCastle[castling & 15];
    epSquare = -1;

    // Remove moving piece from origin
    hash ^= zPiece[pc][m.from];
    board[m.from] = EMPTY;

    // Handle capture (en passant vs normal)
    if (m.flags & FLAG_EP) {
        int capSq = (mover == WHITE) ? (m.to - 8) : (m.to + 8);
        u.captured = board[capSq];
        hash ^= zPiece[u.captured][capSq];
        board[capSq] = EMPTY;
    } else if (u.captured != EMPTY) {
        hash ^= zPiece[u.captured][m.to];
    }

    // Place moving/promoted piece on destination
    uint8_t placed = (m.promo != 0) ? makePiece(mover, m.promo) : pc;
    board[m.to] = placed;
    hash ^= zPiece[placed][m.to];

    if (pieceType(pc) == KING) {
        kingSq[mover] = m.to;
    }

    // Handle castling rook shift
    if (m.flags & FLAG_CASTLE) {
        int rFrom = 0, rTo = 0;
        if (m.to == 6)       { rFrom = 7;  rTo = 5;  } // White O-O
        else if (m.to == 2)  { rFrom = 0;  rTo = 3;  } // White O-O-O
        else if (m.to == 62) { rFrom = 63; rTo = 61; } // Black O-O
        else if (m.to == 58) { rFrom = 56; rTo = 59; } // Black O-O-O
        uint8_t rook = board[rFrom];
        hash ^= zPiece[rook][rFrom];
        hash ^= zPiece[rook][rTo];
        board[rFrom] = EMPTY;
        board[rTo]   = rook;
    }

    // Set en passant square on double pawn push
    if (m.flags & FLAG_DOUBLE_PAWN) {
        epSquare = static_cast<int8_t>((mover == WHITE) ? (m.from + 8) : (m.from - 8));
        hash ^= zEp[epSquare & 7];
    }

    // Update castling rights
    castling &= CASTLE_MASK[m.from] & CASTLE_MASK[m.to];
    hash ^= zCastle[castling & 15];

    // Halfmove & fullmove clocks
    if (pieceType(pc) == PAWN || (m.flags & FLAG_CAPTURE)) {
        halfmove = 0;
    } else {
        ++halfmove;
    }
    if (mover == BLACK) ++fullmove;

    sideToMove ^= 1;
    hash ^= zSide;

    if (historyPly < MAX_HISTORY) {
        hashHistory[historyPly++] = hash;
    }
}

void Position::unmakeMove(Move m, const UndoInfo& u) {
    if (historyPly > 0) --historyPly;

    sideToMove ^= 1;
    int mover = sideToMove;
    if (mover == BLACK) --fullmove;

    castling = u.castling;
    epSquare = u.epSquare;
    halfmove = u.halfmove;
    hash     = u.hash;

    uint8_t movedPiece = (m.promo != 0) ? makePiece(mover, PAWN) : board[m.to];
    board[m.from] = movedPiece;
    if (pieceType(movedPiece) == KING) {
        kingSq[mover] = m.from;
    }

    if (m.flags & FLAG_EP) {
        board[m.to] = EMPTY;
        int capSq = (mover == WHITE) ? (m.to - 8) : (m.to + 8);
        board[capSq] = u.captured;
    } else {
        board[m.to] = u.captured;
    }

    if (m.flags & FLAG_CASTLE) {
        int rFrom = 0, rTo = 0;
        if (m.to == 6)       { rFrom = 7;  rTo = 5;  }
        else if (m.to == 2)  { rFrom = 0;  rTo = 3;  }
        else if (m.to == 62) { rFrom = 63; rTo = 61; }
        else if (m.to == 58) { rFrom = 56; rTo = 59; }
        board[rFrom] = board[rTo];
        board[rTo]   = EMPTY;
    }
}

void Position::makeNullMove(UndoInfo& u) {
    u.captured = EMPTY;
    u.castling = castling;
    u.epSquare = epSquare;
    u.halfmove = halfmove;
    u.hash     = hash;

    if (epSquare >= 0) {
        hash ^= zEp[epSquare & 7];
        epSquare = -1;
    }
    ++halfmove;
    if (sideToMove == BLACK) ++fullmove;
    sideToMove ^= 1;
    hash ^= zSide;
    if (historyPly < MAX_HISTORY) {
        hashHistory[historyPly++] = hash;
    }
}

void Position::unmakeNullMove(const UndoInfo& u) {
    if (historyPly > 0) --historyPly;
    sideToMove ^= 1;
    if (sideToMove == BLACK) --fullmove;
    castling = u.castling;
    epSquare = u.epSquare;
    halfmove = u.halfmove;
    hash     = u.hash;
}

static inline void addPromotions(MoveList& list, int from, int to, uint8_t baseFlags) {
    list.push(Move{static_cast<uint8_t>(from), static_cast<uint8_t>(to), QUEEN,  static_cast<uint8_t>(baseFlags | FLAG_PROMO)});
    list.push(Move{static_cast<uint8_t>(from), static_cast<uint8_t>(to), ROOK,   static_cast<uint8_t>(baseFlags | FLAG_PROMO)});
    list.push(Move{static_cast<uint8_t>(from), static_cast<uint8_t>(to), BISHOP, static_cast<uint8_t>(baseFlags | FLAG_PROMO)});
    list.push(Move{static_cast<uint8_t>(from), static_cast<uint8_t>(to), KNIGHT, static_cast<uint8_t>(baseFlags | FLAG_PROMO)});
}

void Position::generatePseudoLegal(MoveList& list, bool capturesOnly) const {
    list.clear();
    int us = sideToMove;
    int them = us ^ 1;

    static const int knDr[8] = {-2, -2, -1, -1,  1,  1,  2,  2};
    static const int knDf[8] = {-1,  1, -2,  2, -2,  2, -1,  1};
    static const int kgDr[8] = {-1, -1, -1,  0,  0,  1,  1,  1};
    static const int kgDf[8] = {-1,  0,  1, -1,  1, -1,  0,  1};
    static const int dirDr[8] = {-1, -1,  1,  1, -1,  1,  0,  0};
    static const int dirDf[8] = {-1,  1, -1,  1,  0,  0, -1,  1};

    for (int sq = 0; sq < 64; ++sq) {
        uint8_t pc = board[sq];
        if (pc == EMPTY || pieceColor(pc) != us) continue;

        int pt = pieceType(pc);
        int r = sqRank(sq);
        int f = sqFile(sq);

        if (pt == PAWN) {
            int dir = (us == WHITE) ? 1 : -1;
            int startRank = (us == WHITE) ? 1 : 6;
            int promoRank = (us == WHITE) ? 6 : 1;
            int oneStep = sq + dir * 8;

            // Quiet pushes & push promotions
            if (board[oneStep] == EMPTY) {
                if (r == promoRank) {
                    addPromotions(list, sq, oneStep, FLAG_NONE);
                } else if (!capturesOnly) {
                    list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(oneStep), 0, FLAG_NONE});
                    if (r == startRank) {
                        int twoStep = sq + dir * 16;
                        if (board[twoStep] == EMPTY) {
                            list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(twoStep), 0, FLAG_DOUBLE_PAWN});
                        }
                    }
                }
            }

            // Captures & En Passant
            for (int df = -1; df <= 1; df += 2) {
                int nf = f + df;
                if (nf < 0 || nf >= 8) continue;
                int target = makeSq(r + dir, nf);
                uint8_t tpc = board[target];
                if (tpc != EMPTY && pieceColor(tpc) == them) {
                    if (r == promoRank) {
                        addPromotions(list, sq, target, FLAG_CAPTURE);
                    } else {
                        list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(target), 0, FLAG_CAPTURE});
                    }
                } else if (target == epSquare) {
                    list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(target), 0, static_cast<uint8_t>(FLAG_CAPTURE | FLAG_EP)});
                }
            }
        } else if (pt == KNIGHT) {
            for (int i = 0; i < 8; ++i) {
                int nr = r + knDr[i], nf = f + knDf[i];
                if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) continue;
                int to = makeSq(nr, nf);
                uint8_t tpc = board[to];
                if (tpc == EMPTY) {
                    if (!capturesOnly) {
                        list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(to), 0, FLAG_NONE});
                    }
                } else if (pieceColor(tpc) == them) {
                    list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(to), 0, FLAG_CAPTURE});
                }
            }
        } else if (pt == KING) {
            for (int i = 0; i < 8; ++i) {
                int nr = r + kgDr[i], nf = f + kgDf[i];
                if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) continue;
                int to = makeSq(nr, nf);
                uint8_t tpc = board[to];
                if (tpc == EMPTY) {
                    if (!capturesOnly) {
                        list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(to), 0, FLAG_NONE});
                    }
                } else if (pieceColor(tpc) == them) {
                    list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(to), 0, FLAG_CAPTURE});
                }
            }

            // Strict Castling (King moves 2 squares)
            if (!capturesOnly) {
                if (us == WHITE && sq == 4) {
                    if ((castling & CASTLE_WK) && board[7] == WR &&
                        board[5] == EMPTY && board[6] == EMPTY &&
                        !isSquareAttacked(4, BLACK) &&
                        !isSquareAttacked(5, BLACK) &&
                        !isSquareAttacked(6, BLACK)) {
                        list.push(Move{4, 6, 0, FLAG_CASTLE});
                    }
                    if ((castling & CASTLE_WQ) && board[0] == WR &&
                        board[1] == EMPTY && board[2] == EMPTY && board[3] == EMPTY &&
                        !isSquareAttacked(4, BLACK) &&
                        !isSquareAttacked(3, BLACK) &&
                        !isSquareAttacked(2, BLACK)) {
                        list.push(Move{4, 2, 0, FLAG_CASTLE});
                    }
                } else if (us == BLACK && sq == 60) {
                    if ((castling & CASTLE_BK) && board[63] == BR &&
                        board[61] == EMPTY && board[62] == EMPTY &&
                        !isSquareAttacked(60, WHITE) &&
                        !isSquareAttacked(61, WHITE) &&
                        !isSquareAttacked(62, WHITE)) {
                        list.push(Move{60, 62, 0, FLAG_CASTLE});
                    }
                    if ((castling & CASTLE_BQ) && board[56] == BR &&
                        board[57] == EMPTY && board[58] == EMPTY && board[59] == EMPTY &&
                        !isSquareAttacked(60, WHITE) &&
                        !isSquareAttacked(59, WHITE) &&
                        !isSquareAttacked(58, WHITE)) {
                        list.push(Move{60, 58, 0, FLAG_CASTLE});
                    }
                }
            }
        } else {
            // Sliders: BISHOP (0..3), ROOK (4..7), QUEEN (0..7)
            int dStart = (pt == ROOK) ? 4 : 0;
            int dEnd   = (pt == BISHOP) ? 4 : 8;
            for (int d = dStart; d < dEnd; ++d) {
                int nr = r + dirDr[d], nf = f + dirDf[d];
                while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                    int to = makeSq(nr, nf);
                    uint8_t tpc = board[to];
                    if (tpc == EMPTY) {
                        if (!capturesOnly) {
                            list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(to), 0, FLAG_NONE});
                        }
                    } else {
                        if (pieceColor(tpc) == them) {
                            list.push(Move{static_cast<uint8_t>(sq), static_cast<uint8_t>(to), 0, FLAG_CAPTURE});
                        }
                        break;
                    }
                    nr += dirDr[d];
                    nf += dirDf[d];
                }
            }
        }
    }
}

void Position::generateLegalMoves(MoveList& list) const {
    MoveList pseudo;
    generatePseudoLegal(pseudo, false);
    list.clear();

    Position copy = *this;
    int us = sideToMove;
    for (int i = 0; i < pseudo.count; ++i) {
        UndoInfo u;
        copy.makeMove(pseudo.moves[i], u);
        if (!copy.inCheck(us)) {
            list.push(pseudo.moves[i]);
        }
        copy.unmakeMove(pseudo.moves[i], u);
    }
}

void Position::generateLegalCaptures(MoveList& list) const {
    MoveList pseudo;
    generatePseudoLegal(pseudo, true);
    list.clear();

    Position copy = *this;
    int us = sideToMove;
    for (int i = 0; i < pseudo.count; ++i) {
        UndoInfo u;
        copy.makeMove(pseudo.moves[i], u);
        if (!copy.inCheck(us)) {
            list.push(pseudo.moves[i]);
        }
        copy.unmakeMove(pseudo.moves[i], u);
    }
}

bool Position::findLegalMove(int from, int to, int promo, Move& out) const {
    MoveList list;
    generateLegalMoves(list);
    for (int i = 0; i < list.count; ++i) {
        if (list.moves[i].from == from && list.moves[i].to == to) {
            if (list.moves[i].promo == promo || (promo == 0 && list.moves[i].promo == QUEEN)) {
                out = list.moves[i];
                return true;
            }
        }
    }
    return false;
}

bool Position::isRepetition(int countNeeded) const {
    int count = 1; // Current position counts as 1
    int limit = historyPly - 1 - static_cast<int>(halfmove);
    if (limit < 0) limit = 0;
    for (int i = historyPly - 3; i >= limit; i -= 2) {
        if (hashHistory[i] == hash) {
            ++count;
            if (count >= countNeeded) return true;
        }
    }
    return false;
}

bool Position::isInsufficientMaterial() const {
    int wn = 0, bn = 0, wb = 0, bb = 0;
    int wbColor = -1, bbColor = -1;
    for (int sq = 0; sq < 64; ++sq) {
        uint8_t pc = board[sq];
        if (pc == EMPTY) continue;
        int pt = pieceType(pc);
        if (pt == PAWN || pt == ROOK || pt == QUEEN) return false;
        int sqCol = (sqRank(sq) + sqFile(sq)) & 1;
        if (pc == WN) ++wn;
        else if (pc == BN) ++bn;
        else if (pc == WB) { ++wb; wbColor = sqCol; }
        else if (pc == BB) { ++bb; bbColor = sqCol; }
    }
    int totalMinors = wn + bn + wb + bb;
    if (totalMinors <= 1) return true; // K vs K, K+N vs K, K+B vs K
    if (wn == 0 && bn == 0 && wb == 1 && bb == 1 && wbColor == bbColor) return true;
    return false;
}

GameState Position::getGameState() const {
    MoveList legal;
    generateLegalMoves(legal);
    if (legal.count == 0) {
        if (inCheck()) {
            return (sideToMove == WHITE) ? STATE_CHECKMATE_BLACK_WINS
                                         : STATE_CHECKMATE_WHITE_WINS;
        }
        return STATE_STALEMATE;
    }
    if (halfmove >= 100) return STATE_DRAW_50_MOVE;
    if (isRepetition(3)) return STATE_DRAW_REPETITION;
    if (isInsufficientMaterial()) return STATE_DRAW_INSUFFICIENT;
    return STATE_PLAYING;
}

uint64_t Position::perft(int depth) {
    if (depth == 0) return 1ULL;
    MoveList list;
    generateLegalMoves(list);
    if (depth == 1) return static_cast<uint64_t>(list.count);

    uint64_t nodes = 0;
    for (int i = 0; i < list.count; ++i) {
        UndoInfo u;
        makeMove(list.moves[i], u);
        nodes += perft(depth - 1);
        unmakeMove(list.moves[i], u);
    }
    return nodes;
}

// ---------- Notation Helpers ----------

void moveToUCI(Move m, char* out) {
    if (m.isNull()) {
        std::strcpy(out, "0000");
        return;
    }
    out[0] = static_cast<char>('a' + sqFile(m.from));
    out[1] = static_cast<char>('1' + sqRank(m.from));
    out[2] = static_cast<char>('a' + sqFile(m.to));
    out[3] = static_cast<char>('1' + sqRank(m.to));
    if (m.promo != 0) {
        static const char promoChars[7] = {0, 0, 'n', 'b', 'r', 'q', 0};
        out[4] = promoChars[m.promo];
        out[5] = '\0';
    } else {
        out[4] = '\0';
    }
}

void moveToSAN(const Position& pos, Move m, char* out) {
    if (m.isNull()) {
        std::strcpy(out, "--");
        return;
    }
    int idx = 0;
    if (m.flags & FLAG_CASTLE) {
        if (sqFile(m.to) == 6) {
            std::strcpy(out, "O-O");
            idx = 3;
        } else {
            std::strcpy(out, "O-O-O");
            idx = 5;
        }
    } else {
        uint8_t pc = pos.board[m.from];
        int pt = pieceType(pc);
        bool isCap = (m.flags & FLAG_CAPTURE) != 0;

        if (pt == PAWN) {
            if (isCap) {
                out[idx++] = static_cast<char>('a' + sqFile(m.from));
                out[idx++] = 'x';
            }
        } else {
            static const char ptChars[7] = {0, 'P', 'N', 'B', 'R', 'Q', 'K'};
            out[idx++] = ptChars[pt];

            // Disambiguation check
            MoveList legal;
            pos.generateLegalMoves(legal);
            bool needFile = false, needRank = false, ambig = false;
            for (int i = 0; i < legal.count; ++i) {
                Move o = legal.moves[i];
                if (o.from != m.from && o.to == m.to && pos.board[o.from] == pc) {
                    ambig = true;
                    if (sqFile(o.from) == sqFile(m.from)) needRank = true;
                    else needFile = true;
                }
            }
            if (ambig) {
                if (needFile || !needRank) out[idx++] = static_cast<char>('a' + sqFile(m.from));
                if (needRank)              out[idx++] = static_cast<char>('1' + sqRank(m.from));
            }
            if (isCap) out[idx++] = 'x';
        }

        out[idx++] = static_cast<char>('a' + sqFile(m.to));
        out[idx++] = static_cast<char>('1' + sqRank(m.to));

        if (m.promo != 0) {
            static const char promoChars[7] = {0, 0, 'N', 'B', 'R', 'Q', 0};
            out[idx++] = '=';
            out[idx++] = promoChars[m.promo];
        }
    }

    // Check / Checkmate suffix
    Position next = pos;
    UndoInfo u;
    next.makeMove(m, u);
    if (next.inCheck()) {
        MoveList replies;
        next.generateLegalMoves(replies);
        out[idx++] = (replies.count == 0) ? '#' : '+';
    }
    out[idx] = '\0';
}

bool parseUCI(const Position& pos, const char* uci, Move& out) {
    if (!uci || std::strlen(uci) < 4) return false;
    if (uci[0] < 'a' || uci[0] > 'h' || uci[1] < '1' || uci[1] > '8' ||
        uci[2] < 'a' || uci[2] > 'h' || uci[3] < '1' || uci[3] > '8') {
        return false;
    }
    int from = makeSq(uci[1] - '1', uci[0] - 'a');
    int to   = makeSq(uci[3] - '1', uci[2] - 'a');
    int promo = 0;
    if (uci[4] != '\0') {
        switch (std::tolower(static_cast<unsigned char>(uci[4]))) {
            case 'q': promo = QUEEN;  break;
            case 'r': promo = ROOK;   break;
            case 'b': promo = BISHOP; break;
            case 'n': promo = KNIGHT; break;
            default: break;
        }
    }
    return pos.findLegalMove(from, to, promo, out);
}

bool parseSAN(const Position& pos, const char* san, Move& out) {
    if (!san || !*san) return false;
    // Strip trailing check/mate/annotation characters (+, #, !, ?)
    char clean[16];
    int len = 0;
    for (int i = 0; san[i] && len < 15; ++i) {
        char c = san[i];
        if (c == '+' || c == '#' || c == '!' || c == '?') continue;
        clean[len++] = c;
    }
    clean[len] = '\0';

    MoveList legal;
    pos.generateLegalMoves(legal);
    for (int i = 0; i < legal.count; ++i) {
        char candidate[16];
        moveToSAN(pos, legal.moves[i], candidate);
        int clen = static_cast<int>(std::strlen(candidate));
        while (clen > 0 && (candidate[clen - 1] == '+' || candidate[clen - 1] == '#')) {
            candidate[--clen] = '\0';
        }
        if (std::strcmp(clean, candidate) == 0) {
            out = legal.moves[i];
            return true;
        }
    }
    return false;
}

} // namespace Chess