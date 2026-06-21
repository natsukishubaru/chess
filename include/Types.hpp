#pragma once
#include <cstdint>
#include <array>
#include <optional>
#include <string>

// ─── Board constants ──────────────────────────────────────────────────────────
inline constexpr int BOARD_SIZE  = 8;
inline constexpr int SQUARE_SIZE = 90;   // pixels
inline constexpr int WINDOW_W    = BOARD_SIZE * SQUARE_SIZE;
inline constexpr int WINDOW_H    = BOARD_SIZE * SQUARE_SIZE;

// ─── Piece types ──────────────────────────────────────────────────────────────
enum class PieceType : uint8_t {
    None, Pawn, Knight, Bishop, Rook, Queen, King
};

// ─── Colors ───────────────────────────────────────────────────────────────────
enum class Color : uint8_t { White, Black, None };

inline Color opposite(Color c) {
    return c == Color::White ? Color::Black : Color::White;
}

// ─── A single piece on the board ─────────────────────────────────────────────
struct Piece {
    PieceType type  { PieceType::None };
    Color     color { Color::None     };

    bool empty() const { return type == PieceType::None; }
};

// ─── Board square (file 0-7, rank 0-7; rank 0 = rank 1 for White) ────────────
struct Square {
    int file{-1}, rank{-1};

    bool valid() const {
        return file >= 0 && file < BOARD_SIZE &&
               rank >= 0 && rank < BOARD_SIZE;
    }

    bool operator==(const Square& o) const {
        return file == o.file && rank == o.rank;
    }
    bool operator!=(const Square& o) const { return !(*this == o); }

    // Returns algebraic notation, e.g. "e4"
    std::string notation() const {
        if (!valid()) return "-";
        std::string s;
        s += static_cast<char>('a' + file);
        s += static_cast<char>('1' + rank);
        return s;
    }
};

// ─── A chess move ─────────────────────────────────────────────────────────────
struct Move {
    Square    from{};
    Square    to{};
    PieceType promotion{ PieceType::None };   // queen/rook/bishop/knight

    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && promotion == o.promotion;
    }
};

// ─── Castling rights bitmask ──────────────────────────────────────────────────
enum CastlingRights : uint8_t {
    CR_NONE       = 0,
    CR_WHITE_OO   = 1 << 0,   // kingside
    CR_WHITE_OOO  = 1 << 1,   // queenside
    CR_BLACK_OO   = 1 << 2,
    CR_BLACK_OOO  = 1 << 3,
    CR_ALL        = 0xF,
};

// ─── Game state tag ───────────────────────────────────────────────────────────
enum class GameStatus {
    Playing,
    Check,
    Checkmate,
    Stalemate,
    DrawByRepetition,
    DrawBy50MoveRule,
};

// ─── Promotion dialog choice ──────────────────────────────────────────────────
enum class PromotionChoice {
    None, Queen, Rook, Bishop, Knight
};
