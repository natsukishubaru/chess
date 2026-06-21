#include "Game.hpp"
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
Game::Game(const std::string& assetDir)
    : m_window(sf::VideoMode(WINDOW_W, WINDOW_H),
               "Chess — 1v1",
               sf::Style::Titlebar | sf::Style::Close)
    , m_board()
    , m_renderer(m_window)
{
    m_window.setFramerateLimit(60);
    m_window.setVerticalSyncEnabled(true);

    // Load assets
    bool texOk = m_renderer.loadAssets(assetDir);
    if (!texOk)
        std::cout << "[info] Piece textures not found — using shape fallback.\n"
                  << "       Place PNG/SVG files in: " << assetDir << "/pieces/\n";

    // Try common font locations
    std::vector<std::string> fontCandidates = {
        assetDir + "/fonts/OpenSans-Regular.ttf",
        assetDir + "/fonts/Roboto-Regular.ttf",
        assetDir + "/fonts/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "C:\\Windows\\Fonts\\arial.ttf",
    };
    for (auto& fp : fontCandidates) {
        if (m_renderer.loadFont(fp)) {
            std::cout << "[info] Font loaded: " << fp << "\n";
            break;
        }
    }

    m_hasSound = loadSounds(assetDir);
}

// ─── Sound loading ────────────────────────────────────────────────────────────
bool Game::loadSounds(const std::string& dir) {
    bool ok = true;
    ok &= m_moveSoundBuf.loadFromFile(dir + "/sounds/move.ogg");
    ok &= m_captureSoundBuf.loadFromFile(dir + "/sounds/capture.ogg");
    ok &= m_checkSoundBuf.loadFromFile(dir + "/sounds/check.ogg");
    return ok;
}

void Game::playMove() {
    if (!m_hasSound) return;
    m_sound.setBuffer(m_moveSoundBuf);
    m_sound.play();
}
void Game::playCapture() {
    if (!m_hasSound) return;
    m_sound.setBuffer(m_captureSoundBuf);
    m_sound.play();
}
void Game::playCheck() {
    if (!m_hasSound) return;
    m_sound.setBuffer(m_checkSoundBuf);
    m_sound.play();
}

// ─── Main loop ────────────────────────────────────────────────────────────────
void Game::run() {
    while (m_window.isOpen()) {
        handleEvents();
        render();
    }
}

// ─── Events ──────────────────────────────────────────────────────────────────
void Game::handleEvents() {
    sf::Event ev;
    while (m_window.pollEvent(ev)) {
        switch (ev.type) {
            case sf::Event::Closed:
                m_window.close();
                break;
            case sf::Event::MouseButtonPressed:
                if (ev.mouseButton.button == sf::Mouse::Left)
                    handleMousePressed({ev.mouseButton.x, ev.mouseButton.y});
                break;
            case sf::Event::MouseMoved:
                handleMouseMoved({ev.mouseMove.x, ev.mouseMove.y});
                break;
            case sf::Event::KeyPressed:
                handleKeyPressed(ev.key.code);
                break;
            default: break;
        }
    }
}

void Game::handleMouseMoved(sf::Vector2i pos) {
    Square sq = m_renderer.pixelToSquare(pos);
    if (sq.valid()) m_hovered = sq;
    else            m_hovered = std::nullopt;
}

void Game::handleKeyPressed(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::R) resetGame();
    if (key == sf::Keyboard::Escape) {
        m_selected = std::nullopt;
        m_legalMoves.clear();
    }
}

// ─── Mouse click ─────────────────────────────────────────────────────────────
void Game::handleMousePressed(sf::Vector2i pos) {
    // Promotion dialog takes priority
    if (m_board.promotionPending()) {
        handlePromotion(pos);
        return;
    }

    if (m_gameOver) return;

    Square sq = m_renderer.pixelToSquare(pos);
    if (!sq.valid()) return;

    if (!m_selected) {
        trySelect(sq);
    } else {
        // Clicked the same square → deselect
        if (sq == *m_selected) {
            m_selected = std::nullopt;
            m_legalMoves.clear();
        }
        // Clicked another friendly piece → re-select
        else if (!m_board.at(sq).empty() &&
                 m_board.at(sq).color == m_board.sideToMove())
        {
            trySelect(sq);
        }
        // Otherwise try to move
        else {
            tryMove(sq);
        }
    }
}

// ─── Select a piece ───────────────────────────────────────────────────────────
void Game::trySelect(Square sq) {
    const Piece& p = m_board.at(sq);
    if (p.empty() || p.color != m_board.sideToMove()) {
        m_selected = std::nullopt;
        m_legalMoves.clear();
        return;
    }
    m_selected = sq;
    updateLegalMoves();
}

void Game::updateLegalMoves() {
    if (!m_selected) { m_legalMoves.clear(); return; }
    m_legalMoves = m_board.legalMovesFor(*m_selected);
}

// ─── Try to execute a move ────────────────────────────────────────────────────
void Game::tryMove(Square to) {
    if (!m_selected) return;

    // Find matching legal move (may be multiple for promotions — pick queen by default,
    // but we'll show the dialog instead)
    std::vector<Move> matches;
    for (auto& mv : m_legalMoves)
        if (mv.to == to) matches.push_back(mv);

    if (matches.empty()) {
        m_selected = std::nullopt;
        m_legalMoves.clear();
        return;
    }

    // If it's a promotion move (multiple choices exist), pick the first
    // and let the dialog handle it after makeMove() detects pending promotion
    Move chosen = matches[0];
    // If the move has an explicit promotion set (only for auto-queen fallback
    // from pseudo-legal with promotions), keep it — but for display we use the dialog.
    // Strip promotion so makeMove triggers the pending state:
    if (chosen.promotion != PieceType::None) {
        // We have explicit promotion moves; clear it so board asks via dialog
        chosen.promotion = PieceType::None;
    }

    bool wasCapture = !m_board.at(to).empty();
    // Also check en passant capture
    if (m_board.at(*m_selected).type == PieceType::Pawn &&
        to == m_board.enPassantTarget())
        wasCapture = true;

    m_board.makeMove(chosen);

    m_selected = std::nullopt;
    m_legalMoves.clear();

    if (!m_board.promotionPending()) {
        auto st = m_board.status();
        if (wasCapture)                    playCapture();
        else if (st == GameStatus::Check)  playCheck();
        else                               playMove();

        if (st == GameStatus::Checkmate  ||
            st == GameStatus::Stalemate  ||
            st == GameStatus::DrawByRepetition ||
            st == GameStatus::DrawBy50MoveRule)
        {
            m_gameOver = true;
        }
    }
}

// ─── Handle promotion click ───────────────────────────────────────────────────
void Game::handlePromotion(sf::Vector2i px) {
    PromotionChoice choice = m_renderer.pixelToPromotion(
        px, m_board.at(m_board.promotionSquare()).color);

    if (choice == PromotionChoice::None) return;

    PieceType pt = PieceType::Queen;
    switch (choice) {
        case PromotionChoice::Rook:   pt = PieceType::Rook;   break;
        case PromotionChoice::Bishop: pt = PieceType::Bishop; break;
        case PromotionChoice::Knight: pt = PieceType::Knight; break;
        default: break;
    }

    m_board.completePromotion(pt);

    auto st = m_board.status();
    if (st == GameStatus::Check) playCheck();
    else                         playMove();

    if (st == GameStatus::Checkmate  ||
        st == GameStatus::Stalemate  ||
        st == GameStatus::DrawByRepetition ||
        st == GameStatus::DrawBy50MoveRule)
    {
        m_gameOver = true;
    }
}

// ─── Reset ────────────────────────────────────────────────────────────────────
void Game::resetGame() {
    m_board.reset();
    m_selected  = std::nullopt;
    m_hovered   = std::nullopt;
    m_legalMoves.clear();
    m_gameOver  = false;
}

// ─── Render ───────────────────────────────────────────────────────────────────
void Game::render() {
    m_window.clear(sf::Color(30, 30, 30));

    m_renderer.drawBoard(m_board, m_selected, m_legalMoves, m_hovered);

    if (m_board.promotionPending()) {
        m_renderer.drawPromotionDialog(
            m_board.at(m_board.promotionSquare()).color);
    } else if (m_gameOver) {
        m_renderer.drawGameOver(m_board.status(), m_board.sideToMove());
    }

    m_window.display();
}
