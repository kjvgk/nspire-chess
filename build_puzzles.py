#!/usr/bin/env python3
"""
NspireChess Pro - Real-Game Puzzle Pack Builder
Streams the official open-source Lichess Puzzle Database (stops early once full,
so it only downloads a few MB), verifies 100% FIDE legality via python-chess,
and outputs 'puzzles.dat.tns' ready to transfer with TI-Nspire CX II Connect.

Setup on Windows (one time):
    pip install python-chess zstandard

Usage:
    python tools/build_puzzles.py --count 500 --output puzzles.dat.tns
"""

import argparse
import csv
import io
import sys
import urllib.request

try:
    import chess
except ImportError:
    print("Missing dependency: python-chess")
    print("Install it with:  pip install python-chess zstandard")
    sys.exit(1)

LICHESS_URL = "https://database.lichess.org/lichess_db_puzzle.csv.zst"

# Nice display names mapped from Lichess theme tags (priority order)
THEME_LABELS = [
    ("mateIn1",          "Mate in 1"),
    ("mateIn2",          "Mate in 2"),
    ("mateIn3",          "Mate in 3"),
    ("smotheredMate",    "Smothered Mate"),
    ("backRankMate",     "Back Rank Mate"),
    ("fork",             "Fork"),
    ("pin",              "Pin"),
    ("skewer",           "Skewer"),
    ("discoveredAttack", "Discovered Attack"),
    ("sacrifice",        "Sacrifice"),
    ("promotion",        "Promotion"),
    ("deflection",       "Deflection"),
    ("attraction",       "Attraction"),
    ("hangingPiece",     "Hanging Piece"),
    ("trappedPiece",     "Trapped Piece"),
    ("endgame",          "Endgame"),
]


def pick_theme_label(themes_str: str) -> str:
    tags = set(themes_str.split())
    for tag, label in THEME_LABELS:
        if tag in tags:
            return label
    return "Tactic"


def validate_puzzle(fen: str, moves_str: str) -> bool:
    """Strictly validates FEN and every single UCI move under FIDE rules."""
    moves = moves_str.strip().split()
    # Keep concise puzzles (1 to 4 player moves = 2 to 8 plies)
    if len(moves) < 2 or len(moves) > 8 or (len(moves) % 2) != 0:
        return False
    if len(fen) >= 94:
        return False
    try:
        board = chess.Board(fen)
        if not board.is_valid():
            return False
        for uci in moves:
            move = chess.Move.from_uci(uci)
            if move not in board.legal_moves:
                return False
            board.push(move)
        return True
    except Exception:
        return False


def iter_rows(input_csv: str | None):
    if input_csv:
        print(f"Reading local CSV: {input_csv}")
        with open(input_csv, "r", encoding="utf-8", newline="") as f:
            reader = csv.reader(f)
            for row in reader:
                yield row
        return

    try:
        import zstandard as zstd
    except ImportError:
        print("Missing dependency: zstandard")
        print("Install it with:  pip install python-chess zstandard")
        sys.exit(1)

    print(f"Streaming real-game puzzles from Lichess ({LICHESS_URL})...")
    print("Note: Only a few MB will be streamed; the script stops once full.")
    req = urllib.request.Request(
        LICHESS_URL,
        headers={"User-Agent": "NspireChessPro-PuzzleBuilder/1.0"}
    )
    with urllib.request.urlopen(req, timeout=30) as resp:
        dctx = zstd.ZstdDecompressor()
        with dctx.stream_reader(resp) as reader:
            text_stream = io.TextIOWrapper(reader, encoding="utf-8", newline="")
            csv_reader = csv.reader(text_stream)
            for row in csv_reader:
                yield row


def main():
    parser = argparse.ArgumentParser(description="Build NspireChess puzzles.dat.tns")
    parser.add_argument("--count", type=int, default=500,
                        help="Total puzzles to include (max 980, default 500)")
    parser.add_argument("--output", type=str, default="puzzles.dat.tns",
                        help="Output filename (default: puzzles.dat.tns)")
    parser.add_argument("--input", type=str, default=None,
                        help="Optional local lichess_db_puzzle.csv path")
    parser.add_argument("--min-popularity", type=int, default=80,
                        help="Minimum Lichess puzzle popularity score (default 80)")
    args = parser.parse_args()

    target = max(50, min(args.count, 980))

    # Balance across 4 difficulty bands (25% each)
    bands = [
        ("Beginner", 500,  1000, target // 4),
        ("Club",     1001, 1450, target // 4),
        ("Strong",   1451, 1850, target // 4),
        ("Master",   1851, 2400, target - 3 * (target // 4)),
    ]
    buckets = [[] for _ in bands]
    seen_fens = set()
    scanned = 0

    for row in iter_rows(args.input):
        if len(row) < 8:
            continue
        if row[0] == "PuzzleId":
            continue  # Skip header

        scanned += 1
        fen = row[1].strip()
        moves = row[2].strip()
        try:
            rating = int(row[3])
            popularity = int(row[5])
        except ValueError:
            continue
        themes = row[7].strip()

        if popularity < args.min_popularity:
            continue
        if fen in seen_fens:
            continue

        # Find matching rating band that still needs puzzles
        band_idx = -1
        for i, (_, lo, hi, quota) in enumerate(bands):
            if lo <= rating <= hi and len(buckets[i]) < quota:
                band_idx = i
                break
        if band_idx < 0:
            continue

        if not validate_puzzle(fen, moves):
            continue

        label = pick_theme_label(themes)
        seen_fens.add(fen)
        buckets[band_idx].append((rating, label, fen, moves))

        total_collected = sum(len(b) for b in buckets)
        if total_collected % 50 == 0:
            print(f"  Verified {total_collected}/{target} real-game puzzles "
                  f"(scanned {scanned})...")

        if total_collected >= target:
            break

    all_puzzles = []
    for b in buckets:
        all_puzzles.extend(b)
    all_puzzles.sort(key=lambda x: x[0])  # Sort smoothly from easiest to hardest

    with open(args.output, "w", encoding="utf-8", newline="\n") as out:
        out.write("NSPCHESS_PUZ_V1\n")
        for rating, label, fen, moves in all_puzzles:
            out.write(f"{rating}|{label}|{fen}|{moves}\n")

    print(f"\nDone! Wrote {len(all_puzzles)} strictly verified real-game puzzles to {args.output}")
    for (name, lo, hi, _), b in zip(bands, buckets):
        print(f"  {name:8s} ({lo}-{hi}): {len(b)} puzzles")
    print("\nTransfer both 'nspirechess.tns' and 'puzzles.dat.tns' to the same folder")
    print("on your TI-Nspire CX II-T using TI-Nspire CX II Connect.")


if __name__ == "__main__":
    main()