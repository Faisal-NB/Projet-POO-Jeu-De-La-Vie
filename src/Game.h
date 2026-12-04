// Déclare la classe Game qui orchestre le déroulement de la simulation.
#ifndef GAME_H
#define GAME_H

#include <cstddef>
#include <memory>
#include <string>
#include "FileManager.h"
#include "Grid.h"
#include "View.h"

// Orchestre la boucle de simulation sans dépendre de SFML : seule l'interface abstraite View est connue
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
    // Vrai quand la pause a été déclenchée automatiquement par la stabilisation de la grille
    bool isStabilized;

    // Retourne false si la grille n'a pas changé (automate stabilisé)
    bool step();
    void runConsole();
    void runGraphical();
    // Calcule une génération en mode graphique et met en pause si stabilisé ou limite atteinte
    void advanceGraphical();
    // Relance la simulation si elle s'était figée et que l'utilisateur a modifié la grille
    void resumeIfStabilized();

public:
    Game(
        const std::string& inputFile,
        bool consoleMode,
        int maxIterations = 100,
        int delayMs = 100,
        bool toroidal = false,      // [Extension 1]
        unsigned int threadCount = 0 // [Extension 4] 0 = nombre de cœurs de la machine
    );

    void run();
    void togglePause();
    void adjustDelay(int deltaMs);

    // [Extension 1] Active / désactive la grille torique pendant l'exécution
    void toggleTorus();
    // [Extension 3] Pose le motif n° patternIndex de Pattern::library() centré sur (x, y)
    void placePattern(std::size_t patternIndex, int x, int y);
    // [Extension 2] Transforme la cellule (x, y) en obstacle vivant ou mort
    void placeObstacle(int x, int y, bool alive);
};

#endif // GAME_H
