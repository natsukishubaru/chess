# ♟️ Chess

A complete desktop Chess application built in **C++20** using **SFML**.

This project implements the full rules of chess, including legal move validation, check/checkmate detection, castling, en passant, pawn promotion, draw conditions, and a graphical user interface. The codebase is structured with a clear separation between game logic and rendering, making it easy to extend with features such as engine integration or online play.

---

## Features

### Core Chess Rules

- Legal move generation for all pieces
- Check and checkmate detection
- Stalemate detection
- Kingside and queenside castling
- En passant captures
- Pawn promotion with piece selection
- Threefold repetition detection
- Fifty-move rule detection

### User Interface

- Interactive graphical chessboard
- Piece selection and move highlighting
- Legal move indicators
- Last move highlighting
- Check warning visualization
- Coordinate labels (a–h, 1–8)
- Sound effects for moves, captures, and checks
- Game restart functionality

---

## Screenshots

### Main Board

![Chess Board](assets/screenshot.png)

---

## Tech Stack

- **Language:** C++20
- **Graphics & Audio:** SFML 2.5+
- **Build System:** CMake
- **Platform:** Linux, Windows

---

## Project Structure

```text
chess/
├── include/
│   ├── Types.hpp
│   ├── Board.hpp
│   ├── Renderer.hpp
│   └── Game.hpp
│
├── src/
│   ├── Board.cpp
│   ├── Renderer.cpp
│   ├── Game.cpp
│   └── main.cpp
│
├── assets/
│   ├── pieces/
│   ├── sounds/
│   └── fonts/
│
└── CMakeLists.txt
```

### Architecture

| Component  | Responsibility                           |
| ---------- | ---------------------------------------- |
| `Board`    | Chess rules, move generation, game state |
| `Renderer` | Board and piece rendering using SFML     |
| `Game`     | Input handling and game flow             |
| `Types`    | Shared enums and data structures         |

The game logic is isolated from rendering, allowing future integration with chess engines or alternative frontends.

---

## Build Instructions

### Prerequisites

- CMake 3.16+
- C++20 compatible compiler
- SFML 2.5+

### Fedora

```bash
sudo dnf install SFML-devel cmake gcc-c++

cmake -B build
cmake --build build

./build/chess
```

### Ubuntu / Debian

```bash
sudo apt install libsfml-dev cmake g++

cmake -B build
cmake --build build

./build/chess
```

### Windows

Install SFML and configure `SFML_DIR` before running CMake.

```bash
cmake -B build
cmake --build build --config Release
```

---

## Challenges Solved

Some of the more interesting implementation challenges included:

- Detecting checks, pins, and discovered attacks
- Validating legal moves while preserving king safety
- Implementing castling restrictions correctly
- Handling en passant edge cases
- Tracking board history for threefold repetition
- Maintaining game state for draw detection

---

## Future Improvements

- Move history panel (algebraic notation)
- Drag-and-drop piece movement
- Chess clock and timed modes
- FEN import/export
- PGN support
- Undo/redo functionality
- UCI engine integration
- Stockfish support
- Online multiplayer

---

## What I Learned

This project strengthened my understanding of:

- Object-oriented design in C++
- Event-driven application development
- State management
- Build systems with CMake
- Separation of concerns and modular architecture
- Implementing complex rule-based systems

---
