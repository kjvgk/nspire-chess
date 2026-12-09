#ifndef NSPIRE_OPENINGS_H
#define NSPIRE_OPENINGS_H

#include "chess.h"
#include <cstdint>

namespace Chess {

struct Opening {
    const char* name;
    const char* eco;
    const char* category;
    const char* summary;
    const char* uciMoves;
    int defaultSide; // WHITE or BLACK (recommended side for Drill Mode)
};

constexpr int MAX_OPENING_MOVES = 32;

int getOpeningCount();
const Opening& getOpening(int index);

// Parses and validates every move of an opening from StartPos.
// Returns the number of legal moves loaded into outMoves.
int loadOpeningMoves(int index, Move* outMoves, int maxMoves);

// Formats a single move in both SAN ("Nf3", "Qxf7#") and coordinate ("g1-f3")
void formatMoveDual(const Position& posBefore, Move m,
                    char* sanBuf, int sanSize,
                    char* coordBuf, int coordSize);

// Checks if playing 'm' from 'pos' matches any opening line in the library.
// Optionally outputs the matching opening name (for live UI & Coach "Book" badge).
bool isOpeningBookMove(const Position& pos, Move m, const char** outName = nullptr);

// Detects the opening name for the current board position (if within book).
const char* detectOpeningName(const Position& pos);

// Finds a legal opening book reply for the AI (returns false if out of book).
bool findOpeningBookReply(const Position& pos, Move& outMove, uint32_t randSeed);

} // namespace Chess

#endif // NSPIRE_OPENINGS_H