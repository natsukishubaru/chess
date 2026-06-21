# Assets

This directory holds optional assets for the chess game.

## Piece Sprites (`pieces/`)

Place 90×90 PNG files here with these exact names:

```
wP.png  wN.png  wB.png  wR.png  wQ.png  wK.png   (White pieces)
bP.png  bN.png  bB.png  bR.png  bQ.png  bK.png   (Black pieces)
```

### Recommended free sources

- **Lichess pieces** — https://github.com/lichess-org/lila/tree/master/public/piece  
  (Creative Commons licence, multiple styles available)
- **Chess.com piece sets** — various styles on their blog

### Auto-generate placeholders

```bash
pip install cairosvg
python3 scripts/generate_piece_svgs.py --out assets/pieces
```

If no PNG files are present the game falls back to drawn shapes.

## Sound Effects (`sounds/`)

Place OGG files here:

```
move.ogg      played after a quiet move
capture.ogg   played after a capture
check.ogg     played when a check is delivered
```

### Free source
- **Lichess sounds** — https://github.com/lichess-org/lila/tree/master/public/sound

## Fonts (`fonts/`)

Place any TTF font here. The game tries these names in order:

```
OpenSans-Regular.ttf
Roboto-Regular.ttf
DejaVuSans.ttf
```

Falls back to system fonts if none are found.
