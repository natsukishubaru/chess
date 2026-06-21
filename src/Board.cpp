#include "Board.hpp"
#include <sstream>
#include <stdexcept>
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
Board::Board() { reset(); }

// ─── Reset to starting position ──────────────────────────────────────────────
void Board::reset() {
    // Clear grid
    for (auto& row : m_grid)
        for (auto& p : row)
            p = Piece{};

    auto place = [&](int rank, int file, PieceType t, Color c) {
        m_grid[rank][file] = {t, c};
    };

    // White pieces (rank 0 = rank 1)
    auto placeBackRank = [&](int rank, Color c) {
        place(rank, 0, PieceType::Rook,   c);
        place(rank, 1, PieceType::Knight, c);
        place(rank, 2, PieceType::Bishop, c);
        place(rank, 3, PieceType::Queen,  c);
        place(rank, 4, PieceType::King,   c);
        place(rank, 5, PieceType::Bishop, c);
        place(rank, 6, PieceType::Knight, c);
        place(rank, 7, PieceType::Rook,   c);
    };

    placeBackRank(0, Color::White);
    placeBackRank(7, Color::Black);

    for (int f = 0; f < BOARD_SIZE; ++f) {
        place(1, f, PieceType::Pawn, Color::White);
        place(6, f, PieceType::Pawn, Color::Black);
    }

    m_sideToMove      = Color::White;
    m_epTarget        = {};
    m_castling        = CR_ALL;
    m_halfMoveClock   = 0;
    m_fullMove        = 1;
    m_promotionPending = false;
    m_capturedByWhite.clear();
    m_capturedByBlack.clear();
    m_history.clear();
    m_positionCount.clear();

    m_positionCount[toFen()]++;
}

// ─── FEN export ──────────────────────────────────────────────────────────────
std::string Board::toFen() const {
    std::ostringstream ss;

    // Piece placement
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            const Piece& p = m_grid[r][f];
            if (p.empty()) {
                ++empty;
            } else {
                if (empty) { ss << empty; empty = 0; }
                char c = '?';
                switch (p.type) {
                    case PieceType::Pawn:   c = 'p'; break;
                    case PieceType::Knight: c = 'n'; break;
                    case PieceType::Bishop: c = 'b'; break;
                    case PieceType::Rook:   c = 'r'; break;
                    case PieceType::Queen:  c = 'q'; break;
                    case PieceType::King:   c = 'k'; break;
                    default: break;
                }
                if (p.color == Color::White) c = static_cast<char>(toupper(c));
                ss << c;
            }
        }
        if (empty) ss << empty;
        if (r > 0) ss << '/';
    }

    ss << ' ' << (m_sideToMove == Color::White ? 'w' : 'b') << ' ';

    // Castling
    std::string cr;
    if (m_castling & CR_WHITE_OO)  cr += 'K';
    if (m_castling & CR_WHITE_OOO) cr += 'Q';
    if (m_castling & CR_BLACK_OO)  cr += 'k';
    if (m_castling & CR_BLACK_OOO) cr += 'q';
    ss << (cr.empty() ? "-" : cr) << ' ';

    // En passant
    ss << (m_epTarget.valid() ? m_epTarget.notation() : "-") << ' ';

    ss << m_halfMoveClock << ' ' << m_fullMove;
    return ss.str();
}

// ─── FEN import ──────────────────────────────────────────────────────────────
bool Board::loadFen(const std::string& fen) {
    // Clear board first
    for (auto& row : m_grid) for (auto& p : row) p = Piece{};
    m_capturedByWhite.clear(); m_capturedByBlack.clear();
    m_history.clear(); m_positionCount.clear();

    std::istringstream ss(fen);
    std::string placement, side, castling, ep;
    int half = 0, full = 1;
    ss >> placement >> side >> castling >> ep >> half >> full;

    int rank = 7, file = 0;
    for (char c : placement) {
        if (c == '/') { --rank; file = 0; continue; }
        if (c >= '1' && c <= '8') { file += c - '0'; continue; }
        PieceType t = PieceType::None;
        switch (tolower(c)) {
            case 'p': t = PieceType::Pawn;   break;
            case 'n': t = PieceType::Knight; break;
            case 'b': t = PieceType::Bishop; break;
            case 'r': t = PieceType::Rook;   break;
            case 'q': t = PieceType::Queen;  break;
            case 'k': t = PieceType::King;   break;
            default:  return false;
        }
        Color col = isupper(c) ? Color::White : Color::Black;
        m_grid[rank][file] = {t, col};
        ++file;
    }

    m_sideToMove = (side == "w") ? Color::White : Color::Black;
    m_castling = CR_NONE;
    for (char c : castling) {
        if (c == 'K') m_castling |= CR_WHITE_OO;
        if (c == 'Q') m_castling |= CR_WHITE_OOO;
        if (c == 'k') m_castling |= CR_BLACK_OO;
        if (c == 'q') m_castling |= CR_BLACK_OOO;
    }
    if (ep != "-" && ep.size() == 2) {
        m_epTarget = {ep[0]-'a', ep[1]-'1'};
    }
    m_halfMoveClock = half;
    m_fullMove      = full;
    m_positionCount[toFen()]++;
    return true;
}

// ─── King square ─────────────────────────────────────────────────────────────
Square Board::kingSquare(Color side) const {
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f)
            if (m_grid[r][f].type == PieceType::King &&
                m_grid[r][f].color == side)
                return {f, r};
    return {};
}

// ─── Attack detection ─────────────────────────────────────────────────────────
bool Board::isAttacked(Square sq, Color attacker) const {
    // Knight attacks
    static constexpr int KN[][2] = {
        {1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}
    };
    for (auto& d : KN) {
        Square s{sq.file+d[0], sq.rank+d[1]};
        if (s.valid() && at(s).type == PieceType::Knight && at(s).color == attacker)
            return true;
    }

    // Rook / Queen (horizontal + vertical)
    static constexpr int RD[][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    for (auto& d : RD) {
        for (int f=sq.file+d[0], r=sq.rank+d[1];
             f>=0&&f<8&&r>=0&&r<8; f+=d[0], r+=d[1]) {
            const Piece& p = m_grid[r][f];
            if (!p.empty()) {
                if (p.color == attacker &&
                    (p.type == PieceType::Rook || p.type == PieceType::Queen))
                    return true;
                break;
            }
        }
    }

    // Bishop / Queen (diagonal)
    static constexpr int BD[][2] = {{1,1},{-1,1},{1,-1},{-1,-1}};
    for (auto& d : BD) {
        for (int f=sq.file+d[0], r=sq.rank+d[1];
             f>=0&&f<8&&r>=0&&r<8; f+=d[0], r+=d[1]) {
            const Piece& p = m_grid[r][f];
            if (!p.empty()) {
                if (p.color == attacker &&
                    (p.type == PieceType::Bishop || p.type == PieceType::Queen))
                    return true;
                break;
            }
        }
    }

    // Pawn attacks
    int pawnDir = (attacker == Color::White) ? 1 : -1;
    for (int df : {-1, 1}) {
        Square s{sq.file+df, sq.rank+pawnDir};
        if (s.valid() && at(s).type == PieceType::Pawn && at(s).color == attacker)
            return true;
    }

    // King proximity
    static constexpr int KD[][2] = {
        {1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}
    };
    for (auto& d : KD) {
        Square s{sq.file+d[0], sq.rank+d[1]};
        if (s.valid() && at(s).type == PieceType::King && at(s).color == attacker)
            return true;
    }

    return false;
}

// ─── In-check ─────────────────────────────────────────────────────────────────
bool Board::inCheck(Color side) const {
    return isAttacked(kingSquare(side), opposite(side));
}

// ─── Move helpers ─────────────────────────────────────────────────────────────
void Board::slide(Square sq, int df, int dr, std::vector<Move>& out) const {
    Color own = at(sq).color;
    for (int f=sq.file+df, r=sq.rank+dr;
         f>=0&&f<8&&r>=0&&r<8; f+=df, r+=dr) {
        Square to{f,r};
        if (at(to).empty()) {
            out.push_back({sq, to});
        } else {
            if (at(to).color != own) out.push_back({sq, to});
            break;
        }
    }
}

void Board::addPawnMoves(Square sq, std::vector<Move>& out) const {
    Color own = at(sq).color;
    int dir    = (own == Color::White) ? 1 : -1;
    int start  = (own == Color::White) ? 1 : 6;
    int promo  = (own == Color::White) ? 7 : 0;

    auto addPawn = [&](Square to, PieceType prom = PieceType::None) {
        if (!to.valid()) return;
        if (to.rank == promo && prom == PieceType::None) {
            // Generate all promotions
            for (auto pt : {PieceType::Queen, PieceType::Rook,
                             PieceType::Bishop, PieceType::Knight})
                out.push_back({sq, to, pt});
        } else {
            out.push_back({sq, to, prom});
        }
    };

    // One step forward
    Square one{sq.file, sq.rank + dir};
    if (one.valid() && at(one).empty()) {
        addPawn(one);
        // Two-step from start rank
        if (sq.rank == start) {
            Square two{sq.file, sq.rank + 2*dir};
            if (at(two).empty()) addPawn(two);
        }
    }

    // Captures
    for (int df : {-1, 1}) {
        Square cap{sq.file+df, sq.rank+dir};
        if (!cap.valid()) continue;
        if (!at(cap).empty() && at(cap).color != own) addPawn(cap);
        // En passant
        if (cap == m_epTarget) addPawn(cap);
    }
}

void Board::addKnightMoves(Square sq, std::vector<Move>& out) const {
    Color own = at(sq).color;
    static constexpr int D[][2] = {
        {1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}
    };
    for (auto& d : D) {
        Square to{sq.file+d[0], sq.rank+d[1]};
        if (to.valid() && (at(to).empty() || at(to).color != own))
            out.push_back({sq, to});
    }
}

void Board::addBishopMoves(Square sq, std::vector<Move>& out) const {
    for (auto [df,dr] : std::initializer_list<std::pair<int,int>>{{1,1},{-1,1},{1,-1},{-1,-1}})
        slide(sq, df, dr, out);
}

void Board::addRookMoves(Square sq, std::vector<Move>& out) const {
    for (auto [df,dr] : std::initializer_list<std::pair<int,int>>{{1,0},{-1,0},{0,1},{0,-1}})
        slide(sq, df, dr, out);
}

void Board::addQueenMoves(Square sq, std::vector<Move>& out) const {
    addBishopMoves(sq, out);
    addRookMoves(sq, out);
}

void Board::addKingMoves(Square sq, std::vector<Move>& out) const {
    Color own = at(sq).color;
    static constexpr int D[][2] = {
        {1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}
    };
    for (auto& d : D) {
        Square to{sq.file+d[0], sq.rank+d[1]};
        if (to.valid() && (at(to).empty() || at(to).color != own))
            out.push_back({sq, to});
    }

    // Castling
    Color attacker = opposite(own);
    int rank = (own == Color::White) ? 0 : 7;

    if (sq == Square{4, rank} && !inCheck(own)) {
        // Kingside
        uint8_t ooFlag  = (own == Color::White) ? CR_WHITE_OO  : CR_BLACK_OO;
        uint8_t oooFlag = (own == Color::White) ? CR_WHITE_OOO : CR_BLACK_OOO;

        if ((m_castling & ooFlag) &&
            at({5, rank}).empty() && at({6, rank}).empty() &&
            !isAttacked({5, rank}, attacker) &&
            !isAttacked({6, rank}, attacker))
        {
            out.push_back({sq, {6, rank}});
        }

        // Queenside
        if ((m_castling & oooFlag) &&
            at({3, rank}).empty() && at({2, rank}).empty() && at({1, rank}).empty() &&
            !isAttacked({3, rank}, attacker) &&
            !isAttacked({2, rank}, attacker))
        {
            out.push_back({sq, {2, rank}});
        }
    }
}

// ─── Pseudo-legal moves for one square ───────────────────────────────────────
std::vector<Move> Board::pseudoLegalMoves(Square sq) const {
    std::vector<Move> moves;
    if (at(sq).empty()) return moves;

    switch (at(sq).type) {
        case PieceType::Pawn:   addPawnMoves(sq,   moves); break;
        case PieceType::Knight: addKnightMoves(sq, moves); break;
        case PieceType::Bishop: addBishopMoves(sq, moves); break;
        case PieceType::Rook:   addRookMoves(sq,   moves); break;
        case PieceType::Queen:  addQueenMoves(sq,  moves); break;
        case PieceType::King:   addKingMoves(sq,   moves); break;
        default: break;
    }
    return moves;
}

// ─── Does this move leave own king in check? ─────────────────────────────────
bool Board::moveLeavesKingInCheck(const Move& mv) const {
    // Make a copy and apply
    Board copy = *this;
    Piece captured;
    copy.applyToGrid(mv, captured);
    return copy.inCheck(at(mv.from).color);
}

// ─── Legal moves ─────────────────────────────────────────────────────────────
std::vector<Move> Board::legalMovesFor(Square sq) const {
    if (at(sq).color != m_sideToMove) return {};
    std::vector<Move> result;
    for (auto& mv : pseudoLegalMoves(sq))
        if (!moveLeavesKingInCheck(mv))
            result.push_back(mv);
    return result;
}

std::vector<Move> Board::legalMoves() const {
    std::vector<Move> result;
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f)
            if (!m_grid[r][f].empty() && m_grid[r][f].color == m_sideToMove) {
                auto sq = Square{f, r};
                for (auto& mv : legalMovesFor(sq))
                    result.push_back(mv);
            }
    return result;
}

// ─── Apply move to grid only (no state tracking) ─────────────────────────────
void Board::applyToGrid(const Move& mv, Piece& captured) {
    captured = at(mv.to);
    Piece moving = at(mv.from);

    at(mv.from) = Piece{};
    at(mv.to)   = moving;

    // En passant capture
    if (moving.type == PieceType::Pawn && mv.to == m_epTarget) {
        int epRank = mv.from.rank;   // captured pawn is on same rank as moving pawn
        captured = at({mv.to.file, epRank});
        at({mv.to.file, epRank}) = Piece{};
    }

    // Castling — also move the rook
    if (moving.type == PieceType::King) {
        int rank = mv.from.rank;
        if (mv.from.file == 4) {
            if (mv.to.file == 6) {   // kingside
                at({5, rank}) = at({7, rank});
                at({7, rank}) = Piece{};
            } else if (mv.to.file == 2) {   // queenside
                at({3, rank}) = at({0, rank});
                at({0, rank}) = Piece{};
            }
        }
    }

    // Promotion
    if (mv.promotion != PieceType::None)
        at(mv.to).type = mv.promotion;
}

// ─── Castling rights update ───────────────────────────────────────────────────
void Board::updateCastlingRights(Square from, Square to) {
    // King moves
    if (from == Square{4, 0}) m_castling &= ~(CR_WHITE_OO | CR_WHITE_OOO);
    if (from == Square{4, 7}) m_castling &= ~(CR_BLACK_OO | CR_BLACK_OOO);
    // Rook moves or captures
    if (from == Square{7, 0} || to == Square{7, 0}) m_castling &= ~CR_WHITE_OO;
    if (from == Square{0, 0} || to == Square{0, 0}) m_castling &= ~CR_WHITE_OOO;
    if (from == Square{7, 7} || to == Square{7, 7}) m_castling &= ~CR_BLACK_OO;
    if (from == Square{0, 7} || to == Square{0, 7}) m_castling &= ~CR_BLACK_OOO;
}

// ─── Make move ───────────────────────────────────────────────────────────────
void Board::makeMove(const Move& mv) {
    Piece moving   = at(mv.from);
    Piece captured;

    HistoryEntry he{ mv, {}, m_epTarget, m_castling, m_halfMoveClock, mv.promotion != PieceType::None };
    applyToGrid(mv, captured);
    he.captured = captured;
    m_history.push_back(he);

    // Track captures
    if (!captured.empty()) {
        if (m_sideToMove == Color::White)
            m_capturedByWhite.push_back(captured);
        else
            m_capturedByBlack.push_back(captured);
    }

    // Half-move clock (reset on capture or pawn move)
    if (!captured.empty() || moving.type == PieceType::Pawn)
        m_halfMoveClock = 0;
    else
        ++m_halfMoveClock;

    // New en passant target
    m_epTarget = {};
    if (moving.type == PieceType::Pawn &&
        std::abs(mv.to.rank - mv.from.rank) == 2)
    {
        m_epTarget = {mv.from.file, (mv.from.rank + mv.to.rank) / 2};
    }

    updateCastlingRights(mv.from, mv.to);

    // Promotion check
    if (moving.type == PieceType::Pawn &&
        mv.promotion == PieceType::None &&
        (mv.to.rank == 7 || mv.to.rank == 0))
    {
        m_promotionPending = true;
        m_promotionSquare  = mv.to;
        // Don't switch side yet — wait for promotion choice
        return;
    }

    if (m_sideToMove == Color::Black) ++m_fullMove;
    m_sideToMove = opposite(m_sideToMove);

    m_positionCount[toFen()]++;
}

void Board::completePromotion(PieceType pt) {
    if (!m_promotionPending) return;
    at(m_promotionSquare).type = pt;
    m_promotionPending = false;

    if (m_sideToMove == Color::Black) ++m_fullMove;
    m_sideToMove = opposite(m_sideToMove);

    m_positionCount[toFen()]++;
}

// ─── Last move ────────────────────────────────────────────────────────────────
std::optional<Move> Board::lastMove() const {
    if (m_history.empty()) return std::nullopt;
    return m_history.back().move;
}

// ─── Game status ─────────────────────────────────────────────────────────────
GameStatus Board::status() const {
    if (m_promotionPending) return GameStatus::Playing;

    // Fifty-move rule
    if (m_halfMoveClock >= 100) return GameStatus::DrawBy50MoveRule;

    // Threefold repetition
    for (auto& [pos, cnt] : m_positionCount)
        if (cnt >= 3) return GameStatus::DrawByRepetition;

    bool hasLegal = !legalMoves().empty();

    if (!hasLegal) {
        if (inCheck(m_sideToMove)) return GameStatus::Checkmate;
        return GameStatus::Stalemate;
    }

    if (inCheck(m_sideToMove)) return GameStatus::Check;

    return GameStatus::Playing;
}
