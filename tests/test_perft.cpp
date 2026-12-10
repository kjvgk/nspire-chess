#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include "chess.h"

struct PerftCase {
    const char* name;
    const char* fen;
    int depth;
    uint64_t expected;
};

int main() {
    Chess::initZobrist();

    const PerftCase cases[] = {
        {"Startpos d1", Chess::START_FEN, 1, 20ULL},
        {"Startpos d2", Chess::START_FEN, 2, 400ULL},
        {"Startpos d3", Chess::START_FEN, 3, 8902ULL},
        {"Startpos d4", Chess::START_FEN, 4, 197281ULL},
        {"Kiwipete d1", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 1, 48ULL},
        {"Kiwipete d2", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2, 2039ULL},
        {"Kiwipete d3", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862ULL},
        {"Pos3 EP/Pin d3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 3, 2812ULL},
        {"Pos3 EP/Pin d4", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4, 43238ULL},
        {"Pos4 Promo d3", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3, 9467ULL},
        {"Pos5 Tactics d3", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379ULL}
    };

    int failed = 0;
    for (const auto& tc : cases) {
        Chess::Position pos;
        if (!pos.setFEN(tc.fen)) {
            std::printf("[FAIL] %s: failed to parse FEN\n", tc.name);
            failed++;
            continue;
        }
        uint64_t got = pos.perft(tc.depth);
        if (got == tc.expected) {
            std::printf("[PASS] %s = %" PRIu64 "\n", tc.name, got);
        } else {
            std::printf("[FAIL] %s: expected %" PRIu64 ", got %" PRIu64 "\n",
                        tc.name, tc.expected, got);
            failed++;
        }
    }

    if (failed == 0) {
        std::printf("All FIDE Perft tests passed!\n");
        return 0;
    }
    std::printf("%d test(s) failed.\n", failed);
    return 1;
}
