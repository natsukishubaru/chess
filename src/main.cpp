#include "Game.hpp"
#include <iostream>
#include <filesystem>

int main(int argc, char* argv[]) {
    // Asset directory is relative to the executable
    std::string assetDir = "assets";

    // Allow override via command-line argument
    if (argc > 1) assetDir = argv[1];

    // If running from build directory, try to locate assets
    if (!std::filesystem::exists(assetDir)) {
        std::cerr << "[warn] Asset directory not found at: " << assetDir
                  << "\n       Running with shape-only fallback.\n";
    }

    try {
        Game game(assetDir);
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "[fatal] " << e.what() << "\n";
        return 1;
    }
    return 0;
}
