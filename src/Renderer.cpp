#include "Renderer.hpp"
#include <filesystem>
#include <cmath>

// nanosvg — header-only, bundled in include/third_party/
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "third_party/nanosvg.h"
#include "third_party/nanosvgrast.h"

namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
Renderer::Renderer(sf::RenderWindow& window) : m_window(window) {}

// ─── SVG helper ──────────────────────────────────────────────────────────────
static bool loadSvgToTexture(const std::string& path, int size, sf::Texture& out) {
    NSVGimage* img = nsvgParseFromFile(path.c_str(), "px", 96.f);
    if (!img) return false;

    NSVGrasterizer* rast = nsvgCreateRasterizer();
    if (!rast) { nsvgDelete(img); return false; }

    std::vector<unsigned char> pixels(size * size * 4);
    float scale = static_cast<float>(size) / std::max(img->width, img->height);
    nsvgRasterize(rast, img, 0, 0, scale, pixels.data(), size, size, size * 4);
    nsvgDeleteRasterizer(rast);
    nsvgDelete(img);

    if (!out.create(size, size)) return false;
    out.update(pixels.data());
    return true;
}

// ─── Asset loading ────────────────────────────────────────────────────────────
bool Renderer::loadAssets(const std::string& assetDir) {
    // Tries SVG first, then PNG, then JPG for each piece
    static const std::vector<std::pair<std::pair<Color,PieceType>, std::string>> mapping = {
        {{Color::White, PieceType::Pawn},   "wP"},
        {{Color::White, PieceType::Knight}, "wN"},
        {{Color::White, PieceType::Bishop}, "wB"},
        {{Color::White, PieceType::Rook},   "wR"},
        {{Color::White, PieceType::Queen},  "wQ"},
        {{Color::White, PieceType::King},   "wK"},
        {{Color::Black, PieceType::Pawn},   "bP"},
        {{Color::Black, PieceType::Knight}, "bN"},
        {{Color::Black, PieceType::Bishop}, "bB"},
        {{Color::Black, PieceType::Rook},   "bR"},
        {{Color::Black, PieceType::Queen},  "bQ"},
        {{Color::Black, PieceType::King},   "bK"},
    };

    int loaded = 0;
    for (auto& [key, stem] : mapping) {
        sf::Texture tex;
        bool ok = false;

        // SVG → PNG → JPG
        std::string base = assetDir + "/pieces/" + stem;
        if (!ok) ok = loadSvgToTexture(base + ".svg", SQUARE_SIZE, tex);
        if (!ok) ok = tex.loadFromFile(base + ".png");
        if (!ok) ok = tex.loadFromFile(base + ".jpg");

        if (ok) {
            tex.setSmooth(true);
            m_textures[key] = std::move(tex);
            ++loaded;
        }
    }
    m_useTextures = (loaded == 12);
    return m_useTextures;
}

bool Renderer::loadFont(const std::string& fontPath) {
    m_hasFont = m_font.loadFromFile(fontPath);
    return m_hasFont;
}

// ─── Coordinate helpers ───────────────────────────────────────────────────────
Square Renderer::pixelToSquare(sf::Vector2i px) const {
    int file = px.x / SQUARE_SIZE;
    int rank = 7 - (px.y / SQUARE_SIZE);   // rank 7 is top on screen
    return {file, rank};
}

// ─── Main draw ────────────────────────────────────────────────────────────────
void Renderer::drawBoard(const Board& board,
                         std::optional<Square> selected,
                         const std::vector<Move>& legalMoves,
                         std::optional<Square> hoveredSq)
{
    drawSquares(board, selected, legalMoves, hoveredSq);
    drawPieces(board, selected);
    drawCoordinates();
}

// ─── Draw squares ─────────────────────────────────────────────────────────────
void Renderer::drawSquares(const Board& board,
                            std::optional<Square> selected,
                            const std::vector<Move>& legalMoves,
                            std::optional<Square> hoveredSq)
{
    auto lastMv = board.lastMove();
    bool inChk  = (board.status() == GameStatus::Check);
    Square kingSq = {};
    if (inChk) {
        for (int r = 0; r < 8; ++r)
            for (int f = 0; f < 8; ++f)
                if (board.at({f,r}).type == PieceType::King &&
                    board.at({f,r}).color == board.sideToMove())
                    kingSq = {f, r};
    }

    // Build set of legal target squares from selected
    std::vector<Square> targets;
    for (auto& mv : legalMoves) targets.push_back(mv.to);

    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            float x = static_cast<float>(f * SQUARE_SIZE);
            float y = static_cast<float>((7 - r) * SQUARE_SIZE);

            // FIX: a1 is file=0,rank=0 and must be dark.
            // (file+rank) even → dark, odd → light.
            sf::Color base = ((f + r) % 2 == 0) ? m_darkSquare2 : m_lightSquare;
            sf::RectangleShape sq(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
            sq.setPosition(x, y);
            sq.setFillColor(base);
            m_window.draw(sq);

            Square cur{f, r};

            // Last-move highlight
            if (lastMv && (cur == lastMv->from || cur == lastMv->to)) {
                sf::RectangleShape hl(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
                hl.setPosition(x, y);
                hl.setFillColor(m_lastMoveTint);
                m_window.draw(hl);
            }

            // Selected highlight
            if (selected && cur == *selected) {
                sf::RectangleShape hl(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
                hl.setPosition(x, y);
                hl.setFillColor(m_highlight);
                m_window.draw(hl);
            }

            // Hover
            if (hoveredSq && cur == *hoveredSq && (!selected || cur != *selected)) {
                sf::RectangleShape hl(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
                hl.setPosition(x, y);
                hl.setFillColor(m_hoverTint);
                m_window.draw(hl);
            }

            // Check highlight
            if (inChk && cur == kingSq) {
                sf::RectangleShape hl(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
                hl.setPosition(x, y);
                hl.setFillColor(m_checkTint);
                m_window.draw(hl);
            }

            // Legal-move dot
            bool isTarget = std::find(targets.begin(), targets.end(), cur) != targets.end();
            if (isTarget) {
                bool hasEnemy = !board.at(cur).empty();
                if (hasEnemy) {
                    // Ring around enemy piece
                    sf::CircleShape ring(SQUARE_SIZE * 0.46f);
                    ring.setOutlineThickness(5.f);
                    ring.setFillColor(sf::Color::Transparent);
                    ring.setOutlineColor(sf::Color(0,0,0,100));
                    ring.setOrigin(ring.getRadius(), ring.getRadius());
                    ring.setPosition(x + SQUARE_SIZE/2.f, y + SQUARE_SIZE/2.f);
                    m_window.draw(ring);
                } else {
                    sf::CircleShape dot(SQUARE_SIZE * 0.15f);
                    dot.setFillColor(m_legalDot);
                    dot.setOrigin(dot.getRadius(), dot.getRadius());
                    dot.setPosition(x + SQUARE_SIZE/2.f, y + SQUARE_SIZE/2.f);
                    m_window.draw(dot);
                }
            }
        }
    }
}

// ─── Draw pieces ─────────────────────────────────────────────────────────────
void Renderer::drawPieces(const Board& board, std::optional<Square> selected) {
    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            Square sq{f, r};
            if (selected && sq == *selected) continue;   // drawn last / dragged
            const Piece& p = board.at(sq);
            if (p.empty()) continue;
            float x = static_cast<float>(f * SQUARE_SIZE);
            float y = static_cast<float>((7 - r) * SQUARE_SIZE);
            drawPiece(p, x, y, static_cast<float>(SQUARE_SIZE));
        }
    }
    // Draw selected piece on top
    if (selected) {
        const Piece& p = board.at(*selected);
        if (!p.empty()) {
            float x = static_cast<float>(selected->file * SQUARE_SIZE);
            float y = static_cast<float>((7 - selected->rank) * SQUARE_SIZE);
            drawPiece(p, x, y, static_cast<float>(SQUARE_SIZE));
        }
    }
}

// ─── Draw single piece ────────────────────────────────────────────────────────
void Renderer::drawPiece(Piece piece, float x, float y, float size, float alpha) {
    if (m_useTextures) {
        auto it = m_textures.find({piece.color, piece.type});
        if (it != m_textures.end()) {
            float texW = static_cast<float>(it->second.getSize().x);
            float texH = static_cast<float>(it->second.getSize().y);
            float scale = size / std::max(texW, texH) * 0.9f;
            float offset = (size - texW * scale) / 2.f;

            sf::Sprite sprite(it->second);
            sprite.setScale(scale, scale);
            sprite.setPosition(x + offset, y + offset);
            sprite.setColor(sf::Color(255, 255, 255, static_cast<uint8_t>(alpha)));
            m_window.draw(sprite);
            return;
        }
    }
    drawPieceShape(piece, x, y, size);
}

// ─── Fallback shape pieces ────────────────────────────────────────────────────
void Renderer::drawPieceShape(Piece piece, float x, float y, float size) {
    float cx = x + size / 2.f;
    float cy = y + size / 2.f;
    float r  = size * 0.36f;

    sf::Color fill   = (piece.color == Color::White) ? sf::Color(240,240,230) : sf::Color(30,30,30);
    sf::Color border = (piece.color == Color::White) ? sf::Color(80,80,80) : sf::Color(200,200,200);

    auto drawCircle = [&](float radius, sf::Color f, sf::Color b = sf::Color::Transparent) {
        sf::CircleShape c(radius);
        c.setFillColor(f);
        c.setOutlineColor(b);
        c.setOutlineThickness(1.5f);
        c.setOrigin(radius, radius);
        c.setPosition(cx, cy);
        m_window.draw(c);
    };

    switch (piece.type) {
        case PieceType::Pawn:
            drawCircle(r * 0.7f, fill, border);
            break;
        case PieceType::Knight: {
            drawCircle(r * 0.75f, fill, border);
            sf::CircleShape ear(r * 0.35f);
            ear.setFillColor(fill);
            ear.setOutlineColor(border);
            ear.setOutlineThickness(1.5f);
            ear.setOrigin(r*0.35f, r*0.35f);
            ear.setPosition(cx + r*0.3f, cy - r*0.7f);
            m_window.draw(ear);
            break;
        }
        case PieceType::Bishop: {
            drawCircle(r * 0.7f, fill, border);
            sf::CircleShape top(r * 0.3f);
            top.setFillColor(fill);
            top.setOutlineColor(border);
            top.setOutlineThickness(1.5f);
            top.setOrigin(r*0.3f, r*0.3f);
            top.setPosition(cx, cy - r*0.75f);
            m_window.draw(top);
            break;
        }
        case PieceType::Rook: {
            sf::RectangleShape body(sf::Vector2f(r*1.4f, r*1.4f));
            body.setFillColor(fill);
            body.setOutlineColor(border);
            body.setOutlineThickness(1.5f);
            body.setOrigin(r*0.7f, r*0.7f);
            body.setPosition(cx, cy);
            m_window.draw(body);
            break;
        }
        case PieceType::Queen:
            drawCircle(r * 0.85f, fill, border);
            {
                for (int i = 0; i < 5; ++i) {
                    float a = -90.f + i * 45.f;
                    float rad = a * 3.14159f / 180.f;
                    sf::CircleShape crown(r * 0.18f);
                    crown.setFillColor(border);
                    crown.setOrigin(r*0.18f, r*0.18f);
                    crown.setPosition(cx + std::cos(rad)*r*0.7f, cy + std::sin(rad)*r*0.7f);
                    m_window.draw(crown);
                }
            }
            break;
        case PieceType::King:
            drawCircle(r * 0.85f, fill, border);
            {
                sf::RectangleShape hbar(sf::Vector2f(r*0.9f, r*0.2f));
                hbar.setFillColor(border);
                hbar.setOrigin(r*0.45f, r*0.1f);
                hbar.setPosition(cx, cy - r*0.65f);
                m_window.draw(hbar);
                sf::RectangleShape vbar(sf::Vector2f(r*0.2f, r*0.6f));
                vbar.setFillColor(border);
                vbar.setOrigin(r*0.1f, r*0.4f);
                vbar.setPosition(cx, cy - r*0.65f);
                m_window.draw(vbar);
            }
            break;
        default: break;
    }
}

// ─── Coordinates ─────────────────────────────────────────────────────────────
void Renderer::drawCoordinates() {
    if (!m_hasFont) return;

    for (int i = 0; i < 8; ++i) {
        // File labels (a-h): sit on rank-0 squares; file i, rank 0 → (i+0)%2==0 → dark square
        sf::Text t;
        t.setFont(m_font);
        t.setCharacterSize(12);
        t.setString(std::string(1, static_cast<char>('a' + i)));
        t.setFillColor((i % 2 == 0) ? m_lightSquare : m_darkSquare2);
        t.setPosition(static_cast<float>(i*SQUARE_SIZE + SQUARE_SIZE - 14),
                      static_cast<float>(7*SQUARE_SIZE + SQUARE_SIZE - 16));
        m_window.draw(t);

        // Rank labels (1-8): sit on file-0 squares; file 0, rank i → (0+i)%2==0 → dark square
        sf::Text r;
        r.setFont(m_font);
        r.setCharacterSize(12);
        r.setString(std::to_string(8 - i));
        r.setFillColor((i % 2 == 0) ? m_lightSquare : m_darkSquare2);
        r.setPosition(2.f, static_cast<float>(i*SQUARE_SIZE + 2));
        m_window.draw(r);
    }
}

// ─── Promotion dialog ─────────────────────────────────────────────────────────
Renderer::PromoLayout Renderer::promotionLayout(Color side) const {
    float w = 4.f * SQUARE_SIZE;
    float h = static_cast<float>(SQUARE_SIZE);
    float x = (WINDOW_W - w) / 2.f;
    float y = (side == Color::White) ? 0.f : static_cast<float>(WINDOW_H - SQUARE_SIZE);
    return {x, y, w, h};
}

void Renderer::drawPromotionDialog(Color side) {
    auto [px, py, pw, ph] = promotionLayout(side);

    // Semi-transparent backdrop
    sf::RectangleShape backdrop(sf::Vector2f(static_cast<float>(WINDOW_W), static_cast<float>(WINDOW_H)));
    backdrop.setFillColor(sf::Color(0, 0, 0, 140));
    m_window.draw(backdrop);

    // Dialog background
    sf::RectangleShape dlg(sf::Vector2f(pw, ph));
    dlg.setPosition(px, py);
    dlg.setFillColor(sf::Color(50, 50, 50, 240));
    dlg.setOutlineColor(sf::Color::White);
    dlg.setOutlineThickness(2.f);
    m_window.draw(dlg);

    static const PieceType choices[] = {
        PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight
    };

    for (int i = 0; i < 4; ++i) {
        float bx = px + i * static_cast<float>(SQUARE_SIZE);
        float by = py;

        sf::RectangleShape cell(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
        cell.setPosition(bx, by);
        cell.setFillColor(sf::Color(80, 80, 80));
        cell.setOutlineColor(sf::Color(150, 150, 150));
        cell.setOutlineThickness(1.f);
        m_window.draw(cell);

        drawPiece({choices[i], side}, bx, by, static_cast<float>(SQUARE_SIZE));
    }
}

PromotionChoice Renderer::pixelToPromotion(sf::Vector2i px, Color side) const {
    auto [bx, by, bw, bh] = promotionLayout(side);

    if (px.x < bx || px.x >= bx+bw) return PromotionChoice::None;
    if (px.y < by || px.y >= by+bh) return PromotionChoice::None;

    int idx = static_cast<int>((px.x - bx) / SQUARE_SIZE);
    static const PromotionChoice choices[] = {
        PromotionChoice::Queen, PromotionChoice::Rook,
        PromotionChoice::Bishop, PromotionChoice::Knight
    };
    if (idx >= 0 && idx < 4) return choices[idx];
    return PromotionChoice::None;
}

// ─── Game-over overlay ────────────────────────────────────────────────────────
void Renderer::drawGameOver(GameStatus status, Color sideToMove) {
    if (!m_hasFont) return;

    // Dim background
    sf::RectangleShape dim(sf::Vector2f(WINDOW_W, WINDOW_H));
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    m_window.draw(dim);

    std::string line1, line2;
    switch (status) {
        case GameStatus::Checkmate:
            line1 = "Checkmate!";
            line2 = std::string(sideToMove == Color::White ? "Black" : "White") + " wins!";
            break;
        case GameStatus::Stalemate:
            line1 = "Stalemate!";
            line2 = "It's a draw.";
            break;
        case GameStatus::DrawByRepetition:
            line1 = "Draw!";
            line2 = "Threefold repetition.";
            break;
        case GameStatus::DrawBy50MoveRule:
            line1 = "Draw!";
            line2 = "50-move rule.";
            break;
        default: break;
    }

    auto makeText = [&](const std::string& str, unsigned int sz) {
        sf::Text t;
        t.setFont(m_font);
        t.setString(str);
        t.setCharacterSize(sz);
        t.setFillColor(sf::Color::White);
        t.setOutlineColor(sf::Color::Black);
        t.setOutlineThickness(2.f);
        auto bounds = t.getLocalBounds();
        t.setOrigin(bounds.left + bounds.width/2.f,
                    bounds.top  + bounds.height/2.f);
        return t;
    };

    sf::Text t1 = makeText(line1, 52);
    t1.setPosition(WINDOW_W/2.f, WINDOW_H/2.f - 40.f);
    m_window.draw(t1);

    sf::Text t2 = makeText(line2, 32);
    t2.setPosition(WINDOW_W/2.f, WINDOW_H/2.f + 20.f);
    m_window.draw(t2);

    sf::Text t3 = makeText("Press R to restart", 20);
    t3.setFillColor(sf::Color(200, 200, 200));
    t3.setPosition(WINDOW_W/2.f, WINDOW_H/2.f + 70.f);
    m_window.draw(t3);
}

// ─── Captured pieces ─────────────────────────────────────────────────────────
void Renderer::drawCapturedPieces(const Board&) {
    // Intentionally light — captured pieces shown as sidebar in future phase
}
