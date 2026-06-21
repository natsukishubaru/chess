#pragma once
#include "Types.hpp"
#include "Board.hpp"
#include <SFML/Graphics.hpp>
#include <map>
#include <string>
#include <vector>
#include <optional>

class Renderer {
public:
    explicit Renderer(sf::RenderWindow& window);

    // Load assets — returns false if textures fail (falls back to shapes)
    bool loadAssets(const std::string& assetDir);

    // Draw full board state
    void drawBoard(const Board& board,
                   std::optional<Square> selected,
                   const std::vector<Move>& legalMoves,
                   std::optional<Square> hoveredSq);

    // Draw promotion picker dialog
    void drawPromotionDialog(Color side);

    // Draw game-over overlay
    void drawGameOver(GameStatus status, Color sideToMove);

    // Draw captured pieces sidebar (we draw it inside the board margins)
    void drawCapturedPieces(const Board& board);

    // Convert pixel position to board square
    Square pixelToSquare(sf::Vector2i px) const;

    // Convert pixel position to promotion choice (while dialog is open)
    PromotionChoice pixelToPromotion(sf::Vector2i px, Color side) const;

    // Load a font
    bool loadFont(const std::string& fontPath);

private:
    sf::RenderWindow& m_window;

    // Piece textures keyed by (Color, PieceType)
    using TextureKey = std::pair<Color, PieceType>;
    std::map<TextureKey, sf::Texture> m_textures;
    bool m_useTextures { false };

    sf::Font m_font;
    bool     m_hasFont { false };

    // Colors
    sf::Color m_lightSquare  { 240, 217, 181 };
    sf::Color m_darkSquare2  { 181, 136,  99 };
    sf::Color m_highlight    { 205, 210,  55, 180 };
    sf::Color m_legalDot     {   0,   0,   0,  80 };
    sf::Color m_lastMoveTint { 255, 255,   0,  80 };
    sf::Color m_checkTint    { 255,   0,   0, 120 };
    sf::Color m_hoverTint    { 255, 255, 255,  50 };

    void drawSquares(const Board& board,
                     std::optional<Square> selected,
                     const std::vector<Move>& legalMoves,
                     std::optional<Square> hoveredSq);

    void drawPieces(const Board& board, std::optional<Square> selected);
    void drawCoordinates();
    void drawPiece(Piece piece, float x, float y, float size, float alpha = 255.f);

    // Fallback shape rendering when no textures
    void drawPieceShape(Piece piece, float x, float y, float size);

    // Promotion dialog layout
    struct PromoLayout {
        float x, y, w, h;
    };
    PromoLayout promotionLayout(Color side) const;
};
