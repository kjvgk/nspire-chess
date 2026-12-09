#include "../src/chess.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace Chess;

static void checkPerft(const char* name, const char* fen, int depth, uint64_t expected) {
    Position pos;
    if (!pos.setFEN(fen)) {
        std::printf("[FAIL] %s: invalid FEN\n", name);
        std::exit(1);
    }
    uint64_t got = pos.perft(depth);
    if (got != expected) {
        std::printf("[FAIL] %s (d=%d): got %llu, expected %llu\n",
                    name, depth,
                    static_cast<unsigned long long>(got),
                    static_cast<unsigned long long>(expected));
        std::exit(1);
    }
    std::printf("[PASS] %s (d=%d): %llu nodes\n",
                name, depth, static_cast<unsigned long long>(got));
}

int main() {
    // 1. Standard starting position
    checkPerft("StartPos", START_FEN, 4, 197281ULL);

    // 2. Kiwipete (tests castling, en passant, promotions, pins)
    checkPerft("Kiwipete",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        3, 97862ULL);

    // 3. Position 3 (tests horizontal en-passant discovered-check pin!)
    checkPerft("EP-Pin-Pos3",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        4, 43238ULL);

    // 4. Castling rights & king-moves-2-squares verification
    Position p;
    p.setFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    Move m;
    if (!parseUCI(p, "e1g1", m) || !(m.flags & FLAG_CASTLE)) {
        std::printf("[FAIL] White O-O (e1g1) should be legal\n");
        return 1;
    }
    UndoInfo u;
    p.makeMove(m, u); // King castled; now Black moves, then White shouldn't castle again
    if (p.board[6] != WK || p.board[5] != WR) {
        std::printf("[FAIL] White O-O rook/king placement wrong\n");
        return 1;
    }

    // Verify illegal castling through check is rejected
    p.setFEN("4r2k/8/8/8/8/8/8/R3K2R w KQ - 0 1"); // Black rook checks e1
    if (parseUCI(p, "e1g1", m) || parseUCI(p, "e1c1", m)) {
        std::printf("[FAIL] Castling out of check must be illegal\n");
        return 1;
    }

    std::printf("All FIDE legality & Perft tests PASSED!\n");
    return 0;
}