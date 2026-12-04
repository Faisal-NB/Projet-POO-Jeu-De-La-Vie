// Déclare la classe Game qui orchestre le déroulement de la simulation.
#ifndef GAME_H
#define GAME_H

#include <memory>
#include <string>
#include "FileManager.h"
#include "Grid.h"
#include "View.h"

// Orchestre la boucle de simulation sans dépendre directement de SFML
class Game {
private:
    FileManager fileManager;
    std::unique_ptr<Grid> grid;
    std::unique_ptr<View> view;
    int currentIteration;
    int maxIterations;
    int delayMs;
    bool isPaused;
    bool isConsoleMode;

    // Retourne false si la grille n'a pas changé (automate stabilisé)
    bool step();

public:
    Game(
        const std::string& inputFile,
        bool consoleMode,
        int maxIterations = 100,
        int delayMs = 100
    );

    void run();
    void togglePause();
    void adjustDelay(int deltaMs);
};

#endif // GAME_H