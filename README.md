# Chess — C++20 / SFML

A clean, fully-featured two-player chess implementation in **C++20** using **SFML 2.5+**.

![Chess Board](assets/screenshot.png)

## Features

- Full legal-move generation (pins, checks, discovered attacks)
- Castling (kingside & queenside) with all edge-case rules
- En passant
- Pawn promotion with graphical picker dialog
- Check, checkmate, stalemate detection
- Threefold-repetition and 50-move-rule draws
- Last-move highlight & legal-move dots overlay
- King-in-check red flash
- Sound effects (move / capture / check)
- Coordinate labels (a–h, 1–8)
- Press **R** to restart at any time

## Build

### Prerequisites

| Tool | Version |
|------|---------|
| C++ compiler | GCC 10+, Clang 11+, or MSVC 2022 |
| CMake | 3.16+ |
| SFML | 2.5+ |

### Linux / macOS

```bash
# Install SFML (Ubuntu/Debian)
sudo apt install libsfml-dev

# Install SFML (macOS via Homebrew)
brew install sfml

# Build
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Run
./bin/chess
```

### Windows (MSVC)

```powershell
mkdir build && cd build
cmake .. -DSFML_DIR="C:/SFML/lib/cmake/SFML"
cmake --build . --config Release
.\bin\Release\chess.exe
```

### Windows (MinGW)

```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DSFML_DIR="C:/SFML/lib/cmake/SFML" -DCMAKE_BUILD_TYPE=Release
mingw32-make -j4
./bin/chess.exe
```

## Assets

The game works without any external assets (falls back to geometric shapes for pieces). To enable high-quality piece sprites:

1. Download any open-licence Chess piece PNG set (e.g. [Lichess pieces](https://github.com/lichess-org/lila/tree/master/public/piece))
2. Rename/organise into `assets/pieces/`:

```
assets/pieces/
├── wP.png  wN.png  wB.png  wR.png  wQ.png  wK.png
└── bP.png  bN.png  bB.png  bR.png  bQ.png  bK.png
```

3. Optionally add OGG sound files to `assets/sounds/`:

```
assets/sounds/
├── move.ogg
├── capture.ogg
└── check.ogg
```

4. Drop any TTF font into `assets/fonts/` (e.g. `OpenSans-Regular.ttf`).

## Project Structure

```
chess/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   ├── Types.hpp       # Core types: Piece, Square, Move, enums
│   ├── Board.hpp       # Board state + move generation interface
│   ├── Renderer.hpp    # SFML rendering interface
│   └── Game.hpp        # Game loop & event handling interface
├── src/
│   ├── Board.cpp       # Full move generation & game logic
│   ├── Renderer.cpp    # SFML board & UI rendering
│   ├── Game.cpp        # Game controller
│   └── main.cpp        # Entry point
└── assets/
    ├── pieces/         # PNG piece sprites (optional)
    ├── sounds/         # OGG sound effects (optional)
    └── fonts/          # TTF fonts (optional)
```

## Architecture

| Layer | Responsibility |
|-------|---------------|
| `Types.hpp` | Plain data types — no logic, no SFML |
| `Board` | Pure chess logic — move gen, make/unmake, status |
| `Renderer` | SFML drawing only — zero chess logic |
| `Game` | Wires board + renderer + events — thin controller |

This layered design makes it trivial to later plug in a UCI engine backend in place of the human input layer.

## Controls

| Input | Action |
|-------|--------|
| Left click | Select / move piece |
| Escape | Deselect |
| R | Restart game |

## Roadmap

- [ ] UCI engine integration (plug-and-play with Stockfish)
- [ ] Move history panel (algebraic notation)
- [ ] Drag-and-drop pieces
- [ ] Timed game modes (clock)
- [ ] FEN import/export dialog
- [ ] NNUE evaluation display
