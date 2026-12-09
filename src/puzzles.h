#ifndef NSPIRE_PUZZLES_H
#define NSPIRE_PUZZLES_H

#include "chess.h"
#include <cstdint>

namespace Chess {

constexpr int MAX_PUZZLE_MOVES = 10; // Setup move + up to 9 follow-up plies
constexpr int MAX_PUZZLES      = 1000;

struct Puzzle {
    uint16_t rating;
    char theme[24];
    char fen[96];
    Move moves[MAX_PUZZLE_MOVES]; // moves[0] = opponent's setup move; moves[1], [3]... = player
    uint8_t moveCount;            // Always even (>= 2)
    uint8_t solved;               // 0 = unsolved, 1 = solved
};

class PuzzleBank {
public:
    PuzzleBank();
    ~PuzzleBank();

    // Loads built-in classics first, then attempts to load puzzles.dat.tns
    // from exeDir and standard /documents paths.
    int load(const char* exeDir);

    int count() const { return puzzleCount; }
    bool hasExternalPack() const { return externalLoaded; }
    int externalCount() const { return externalAdded; }

    const Puzzle* get(int index) const;
    Puzzle* getMutable(int index);

    void markSolved(int index);
    int solvedCount() const;

    // Finds next puzzle matching an optional rating band (0 = any)
    int findNextUnsolved(int startAfter, int minRating = 0, int maxRating = 9999) const;

    // Validates a FEN + UCI move list strictly using FIDE rules
    static bool buildValidatedPuzzle(uint16_t rating, const char* theme,
                                     const char* fen, const char* uciLine,
                                     Puzzle& out);

private:
    Puzzle* pool;
    int puzzleCount;
    bool externalLoaded;
    int externalAdded;

    void loadBuiltins();
    bool tryLoadFile(const char* filepath);
};

} // namespace Chess

#endif // NSPIRE_PUZZLES_H