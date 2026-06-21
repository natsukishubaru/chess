#pragma once
#include "Types.hpp"
#include <vector>
#include <array>
#include <optional>
#include <unordered_map>

class Board {
public:
    // 8×8 array of pieces. board[rank][file], rank 0 = rank 1 (White's back rank)
    using Grid = std::array<std::array<Piece, BOARD_SIZE>, BOARD_SIZE>;

    Board();

    // Setup standard starting position
    void reset();

    // Load from FEN string
    bool loadFen(const std::string& fen);

    // Current FEN (for repetition tracking)
    std::string toFen() const;

    // Piece access
    const Piece& at(Square sq) const { return m_grid[sq.rank][sq.file]; }
    Piece&       at(Square sq)       { return m_grid[sq.rank][sq.file]; }
    const Piece& at(int rank, int file) const { return m_grid[rank][file]; }

    // Whose turn it is
    Color sideToMove() const { return m_sideToMove; }

    // Generate all pseudo-legal moves for a square
    std::vector<Move> pseudoLegalMoves(Square sq) const;

    // Generate all legal moves for the current side
    std::vector<Move> legalMoves() const;

    // Legal moves for one square
    std::vector<Move> legalMovesFor(Square sq) const;

    // Apply a move (assumes it is legal)
    void makeMove(const Move& mv);

    // Check if the given side's king is in check
    bool inCheck(Color side) const;

    // Game status
    GameStatus status() const;

    // En passant target square (invalid if none)
    Square enPassantTarget() const { return m_epTarget; }

    // Castling rights
    uint8_t castlingRights() const { return m_castling; }

    // Half-move clock (for 50-move rule)
    int halfMoveClock() const { return m_halfMoveClock; }

    // Full move number
    int fullMove() const { return m_fullMove; }

    // History size (for undo, optional future feature)
    int historySize() const { return static_cast<int>(m_history.size()); }

    // Last move played
    std::optional<Move> lastMove() const;

    // Promotion pending (pawn just reached back rank)
    bool promotionPending() const { return m_promotionPending; }
    Square promotionSquare() const { return m_promotionSquare; }
    void completePromotion(PieceType pt);

    // Captured pieces (for display)
    const std::vector<Piece>& capturedByWhite() const { return m_capturedByWhite; }
    const std::vector<Piece>& capturedByBlack() const { return m_capturedByBlack; }

private:
    Grid   m_grid;
    Color  m_sideToMove    { Color::White };
    Square m_epTarget      {};             // invalid when no ep
    uint8_t m_castling     { CR_ALL };
    int    m_halfMoveClock { 0 };
    int    m_fullMove      { 1 };

    bool   m_promotionPending { false };
    Square m_promotionSquare  {};

    std::vector<Piece> m_capturedByWhite;  // pieces captured by white
    std::vector<Piece> m_capturedByBlack;

    // Repetition tracking: FEN position → count
    std::unordered_map<std::string, int> m_positionCount;

    // Move history (stores pre-move state snapshots for repetition & status)
    struct HistoryEntry {
        Move    move;
        Piece   captured;
        Square  epBefore;
        uint8_t castlingBefore;
        int     halfClockBefore;
        bool    wasPromotion;
    };
    std::vector<HistoryEntry> m_history;

    // Square king is on for a given side
    Square kingSquare(Color side) const;

    // Is sq attacked by side `attacker`?
    bool isAttacked(Square sq, Color attacker) const;

    // Pseudo-legal helpers (don't filter for self-check)
    void addPawnMoves   (Square sq, std::vector<Move>& out) const;
    void addKnightMoves (Square sq, std::vector<Move>& out) const;
    void addBishopMoves (Square sq, std::vector<Move>& out) const;
    void addRookMoves   (Square sq, std::vector<Move>& out) const;
    void addQueenMoves  (Square sq, std::vector<Move>& out) const;
    void addKingMoves   (Square sq, std::vector<Move>& out) const;

    // Slide in a direction until hitting something
    void slide(Square sq, int df, int dr, std::vector<Move>& out) const;

    // Execute move on grid (no legality check, no side-effects like ep)
    void applyToGrid(const Move& mv, Piece& captured);

    // After making a move, check if the moving side's king is in check (illegal)
    bool moveLeavesKingInCheck(const Move& mv) const;

    // Update castling rights when king/rook moves
    void updateCastlingRights(Square from, Square to);
};
