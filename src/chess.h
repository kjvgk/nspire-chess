#ifndef NSPIRE_CHESS_H
#define NSPIRE_CHESS_H

#include <cstdint>
#include <cstddef>

namespace Chess {

enum Color : uint8_t {
    WHITE = 0,
    BLACK = 1
};

enum PieceType : uint8_t {
    NONE   = 0,
    PAWN   = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK   = 4,
    QUEEN  = 5,
    KING   = 6
};

// Bit 3 (8) encodes color: 0 = White, 8 = Black
enum Piece : uint8_t {
    EMPTY = 0,
    WP = 1, WN = 2, WB = 3, WR = 4, WQ = 5, WK = 6,
    BP = 9, BN = 10, BB = 11, BR = 12, BQ = 13, BK = 14
};

enum CastleFlags : uint8_t {
    CASTLE_WK = 1,
    CASTLE_WQ = 2,
    CASTLE_BK = 4,
    CASTLE_BQ = 8
};

enum MoveFlags : uint8_t {
    FLAG_NONE        = 0,
    FLAG_CAPTURE     = 1,
    FLAG_EP          = 2,
    FLAG_CASTLE      = 4,
    FLAG_DOUBLE_PAWN = 8,
    FLAG_PROMO       = 16
};

enum GameState : uint8_t {
    STATE_PLAYING = 0,
    STATE_CHECKMATE_WHITE_WINS,
    STATE_CHECKMATE_BLACK_WINS,
    STATE_STALEMATE,
    STATE_DRAW_50_MOVE,
    STATE_DRAW_REPETITION,
    STATE_DRAW_INSUFFICIENT
};

inline uint8_t makePiece(int color, int type) {
    return static_cast<uint8_t>((color << 3) | type);
}
inline int pieceColor(uint8_t p) { return (p >> 3) & 1; }
inline int pieceType(uint8_t p)  { return p & 7; }
inline int sqRank(int sq)        { return sq >> 3; }
inline int sqFile(int sq)        { return sq & 7; }
inline int makeSq(int r, int f)  { return (r << 3) | f; }

struct Move {
    uint8_t from;
    uint8_t to;
    uint8_t promo; // PieceType (KNIGHT..QUEEN) or 0
    uint8_t flags;

    bool isNull() const { return from == 0 && to == 0 && promo == 0 && flags == 0; }
    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && promo == o.promo;
    }
    bool operator!=(const Move& o) const { return !(*this == o); }
};

inline Move nullMove() { return Move{0, 0, 0, 0}; }

// Compact 16-bit packing for Transposition Table
inline uint16_t packMove(Move m) {
    return static_cast<uint16_t>(
        (m.from & 63) | ((m.to & 63) << 6) | ((m.promo & 7) << 12)
    );
}
inline bool matchesPacked(Move m, uint16_t packed) {
    if (packed == 0) return false;
    return m.from == (packed & 63) &&
           m.to == ((packed >> 6) & 63) &&
           m.promo == ((packed >> 12) & 7);
}

struct UndoInfo {
    uint8_t captured;
    uint8_t castling;
    int8_t  epSquare;
    uint16_t halfmove;
    uint64_t hash;
};

struct MoveList {
    Move moves[256];
    int count = 0;

    void clear() { count = 0; }
    void push(Move m) { moves[count++] = m; }
};

constexpr int MAX_HISTORY = 512;
constexpr const char* START_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

void initZobrist();

class Position {
public:
    uint8_t board[64];
    int sideToMove;     // WHITE (0) or BLACK (1)
    uint8_t castling;   // bitmask of CastleFlags
    int8_t epSquare;    // 0..63 or -1
    uint16_t halfmove;
    uint16_t fullmove;
    int kingSq[2];
    uint64_t hash;

    uint64_t hashHistory[MAX_HISTORY];
    int historyPly;

    Position();
    void setStartPos();
    bool setFEN(const char* fen);
    void toFEN(char* buf, size_t bufSize) const;

    bool isSquareAttacked(int sq, int byColor) const;
    bool inCheck(int color) const;
    bool inCheck() const { return inCheck(sideToMove); }

    void makeMove(Move m, UndoInfo& u);
    void unmakeMove(Move m, const UndoInfo& u);

    // Null move for engine pruning
    void makeNullMove(UndoInfo& u);
    void unmakeNullMove(const UndoInfo& u);

    // Generates 100% strictly legal moves (verified against king safety)
    void generateLegalMoves(MoveList& list) const;
    void generateLegalCaptures(MoveList& list) const;

    // Validates if a move (from, to, promo) is legal and returns full Move struct
    bool findLegalMove(int from, int to, int promo, Move& out) const;

    bool isRepetition(int countNeeded = 3) const;
    bool isInsufficientMaterial() const;
    GameState getGameState() const;

    uint64_t computeHash() const;
    uint64_t perft(int depth);

private:
    void generatePseudoLegal(MoveList& list, bool capturesOnly) const;
};

// Notation helpers
void moveToUCI(Move m, char* out); // needs at least 6 bytes
void moveToSAN(const Position& pos, Move m, char* out); // needs at least 12 bytes
bool parseUCI(const Position& pos, const char* uci, Move& out);
bool parseSAN(const Position& pos, const char* san, Move& out);

} // namespace Chess

#endif // NSPIRE_CHESS_H