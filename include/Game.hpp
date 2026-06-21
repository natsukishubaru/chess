#pragma once
#include "Board.hpp"
#include "Renderer.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <optional>
#include <string>

class Game {
public:
    explicit Game(const std::string& assetDir);

    // Run the game loop
    void run();

private:
    // ─── State ───────────────────────────────────────────────────────────────
    sf::RenderWindow m_window;
    Board            m_board;
    Renderer         m_renderer;

    // Selection / interaction
    std::optional<Square> m_selected;           // currently selected piece
    std::optional<Square> m_hovered;            // square under mouse
    std::vector<Move>     m_legalMoves;         // legal moves for selected piece

    bool m_gameOver { false };

    // Sound
    sf::SoundBuffer m_moveSoundBuf;
    sf::SoundBuffer m_captureSoundBuf;
    sf::SoundBuffer m_checkSoundBuf;
    sf::Sound       m_sound;
    bool            m_hasSound { false };

    // ─── Event handling ───────────────────────────────────────────────────────
    void handleEvents();
    void handleMousePressed(sf::Vector2i pos);
    void handleMouseMoved(sf::Vector2i pos);
    void handleKeyPressed(sf::Keyboard::Key key);

    // ─── Logic helpers ────────────────────────────────────────────────────────
    void trySelect(Square sq);
    void tryMove(Square to);
    void handlePromotion(sf::Vector2i px);
    void resetGame();
    void updateLegalMoves();

    // ─── Rendering ────────────────────────────────────────────────────────────
    void render();

    // ─── Sound helpers ────────────────────────────────────────────────────────
    void playMove();
    void playCapture();
    void playCheck();

    bool loadSounds(const std::string& assetDir);
};
