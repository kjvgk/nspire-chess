#pragma once

#include <cstddef>
#include <cstdint>

#ifdef WHITE
#undef WHITE
#endif
#ifdef BLACK
#undef BLACK
#endif

namespace Chess {

enum Color : int {
    WHITE = 0,
    BLACK = 1
};

enum PieceType : int {
    NONE = 0,
    PAWN = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK = 4,
    QUEEN = 5,
    KING = 6
};

enum Piece : uint8_t {
    EMPTY = 0,
    WP = 1,
    WN = 2,
    WB = 3,
    WR = 4,
    WQ = 5,
    WK = 6,
    BP = 7,
    BN = 8,
    BB = 9,
    BR = 10,
    BQ = 11,
    BK = 12
};

constexpr uint8_t CASTLE_WK = 1;
constexpr uint8_t CASTLE_WQ = 2;
constexpr uint8_t CASTLE_BK = 4;
constexpr uint8_t CASTLE_BQ = 8;
constexpr uint8_t CASTLE_MASK = 15;

constexpr const char* START_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

constexpr int makeSq(int r, int f) {
    return (r << 3) | f;
}

constexpr int sqRank(int sq) {
    return sq >> 3;
}

constexpr int sqFile(int sq) {
    return sq & 7;
}

constexpr uint8_t makePiece(int color, int pt) {
    return (pt == NONE) ? EMPTY : static_cast<uint8_t>(pt + color * 6);
}

constexpr int pieceType(uint8_t pc) {
    return (pc == EMPTY) ? NONE : ((pc - 1) % 6 + 1);
}

constexpr int pieceColor(uint8_t pc) {
    return (pc >= BP) ? BLACK : WHITE;
}

constexpr bool isWhitePiece(uint8_t pc) {
    return pc >= WP && pc <= WK;
}

constexpr bool isBlackPiece(uint8_t pc) {
    return pc >= BP && pc <= BK;
}

enum MoveFlags : uint8_t {
    FLAG_NONE        = 0,
    FLAG_CAPTURE     = 1 << 0,
    FLAG_EP          = 1 << 1,
    FLAG_CASTLE      = 1 << 2,
    FLAG_DOUBLE_PUSH = 1 << 3,
    FLAG_PROMO       = 1 << 4
};

struct Move {
    uint8_t from = 0;
    uint8_t to = 0;
    uint8_t promo = 0;
    uint8_t flags = 0;

    bool isNull() const {
        return from == 0 && to == 0;
    }

    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && promo == o.promo;
    }

    bool operator!=(const Move& o) const {
        return !(*this == o);
    }

    uint16_t pack() const {
        return static_cast<uint16_t>((from & 0x3F) | ((to & 0x3F) << 6) | ((promo & 0xF) << 12));
    }

    static Move unpack(uint16_t v) {
        Move m;
        m.from = static_cast<uint8_t>(v & 0x3F);
        m.to = static_cast<uint8_t>((v >> 6) & 0x3F);
        m.promo = static_cast<uint8_t>((v >> 12) & 0xF);
        return m;
    }

    operator uint16_t() const {
        return pack();
    }
};

struct MoveList {
    static constexpr int MAX_MOVES = 256;
    Move moves[MAX_MOVES]{};
    int count = 0;

    void clear() {
        count = 0;
    }

    void add(Move m) {
        if (count < MAX_MOVES) {
            moves[count++] = m;
        }
    }
};

struct UndoInfo {
    uint8_t captured = EMPTY;
    uint8_t castling = 0;
    int8_t epSquare = -1;
    uint16_t halfmove = 0;
    uint64_t hash = 0;
};

enum GameState : int {
    STATE_PLAYING = 0,
    STATE_CHECKMATE,
    STATE_STALEMATE,
    STATE_DRAW_50,
    STATE_DRAW_REP,
    STATE_DRAW_MATERIAL
};

struct Position {
    static constexpr int MAX_HISTORY = 512;

    uint8_t board[64]{};
    int sideToMove = WHITE;
    uint8_t castling = 0;
    int8_t epSquare = -1;
    uint16_t halfmove = 0;
    uint16_t fullmove = 1;
    int8_t kingSq[2] = {-1, -1};
    uint64_t hash = 0;
    uint64_t hashHistory[MAX_HISTORY]{};
    int historyPly = 0;

    Position();

    void setStartPos();
    uint64_t computeHash() const;
    bool setFEN(const char* fen);
    void toFEN(char* buf, size_t bufSize) const;

    bool isSquareAttacked(int sq, int byColor) const;
    bool inCheck(int color) const;
    bool inCheck() const { return inCheck(sideToMove); }

    void makeMove(Move m, UndoInfo& u);
    void unmakeMove(Move m, const UndoInfo& u);
    void makeNullMove(UndoInfo& u);
    void unmakeNullMove(const UndoInfo& u);

    void generatePseudoMoves(MoveList& list, bool capturesOnly = false) const;
    void generateLegalMoves(MoveList& list) const;
    bool isMoveLegal(Move m) const;

    bool isRepetition() const;
    bool isInsufficientMaterial() const;
    GameState getGameState() const;
    uint64_t perft(int depth);
};

void moveToSAN(const Position& pos, Move m, char* out, size_t outSize);
void moveToSAN(const Position& pos, Move m, char* out);
void moveToUCI(Move m, char* out);
Move parseUCI(const Position& pos, const char* uci);
Move parseSAN(const Position& pos, const char* san);

} // namespace Chess
