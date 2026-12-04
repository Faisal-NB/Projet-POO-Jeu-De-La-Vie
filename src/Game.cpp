// Implémente la boucle principale du jeu, la temporisation et la détection de stabilisation.
#include "Game.h"
#include "EvolutionRule.h"
#include "Pattern.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

Game::Game(
    const std::string& inputFile,
    bool consoleMode,
    int maxIterations,
    int delayMs,
    bool toroidal,
    unsigned int threadCount
)
    : fileManager(inputFile),
      currentIteration(0),
      maxIterations(maxIterations),
      delayMs(delayMs),
      isPaused(false),
      isConsoleMode(consoleMode),
      isStabilized(false) {
    auto rule = std::make_shared<ConwayRule>();
    grid = fileManager.loadGrid(rule);
    grid->setToroidal(toroidal);
    grid->setThreadCount(threadCount);

    // Instancie dynamiquement la vue adaptée au mode choisi (polymorphisme)
    if (isConsoleMode) {
        view = std::make_unique<ConsoleView>(fileManager);
    } else {
        view = std::make_unique<SFMLView>(grid->getRows(), grid->getCols(), 10.0f);
    }
}

bool Game::step() {
    int rows = grid->getRows();
    int cols = grid->getCols();

    // Sauvegarde l'état avant calcul pour détecter si l'automate se fige
    std::vector<std::vector<bool>> previous(rows, std::vector<bool>(cols, false));
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            previous[x][y] = grid->getCell(x, y).isAlive();
        }
    }

    grid->computeNextGeneration();
    grid->applyNextGeneration();
    ++currentIteration;

    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            if (previous[x][y] != grid->getCell(x, y).isAlive()) {
                return true;
            }
        }
    }
    return false;
}

void Game::run() {
    if (isConsoleMode) {
        // Exporte l'état initial (itération 0) puis chaque génération jusqu'à stabilisation ou limite
        view->display(*grid, currentIteration);
        while (view->isOpen() && currentIteration < maxIterations) {
            bool changed = step();
            view->display(*grid, currentIteration);
            if (!changed) {
                break;
            }
        }
        return;
    }

    while (view->isOpen()) {
        view->handleEvents(*this);
        if (!view->isOpen()) {
            break;
        }

        view->display(*grid, currentIteration);

        if (!isPaused) {
            // Met en pause une fois stabilisé pour laisser l'utilisateur observer le résultat final
            if (!step()) {
                isPaused = true;
                isStabilized = true;
            }
        }

        // std::this_thread évite d'importer SFML dans la logique métier
        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    }
}

void Game::togglePause() {
    isPaused = !isPaused;
    isStabilized = false;
}

void Game::adjustDelay(int deltaMs) {
    // Borne le délai pour éviter une simulation figée ou incontrôlable
    delayMs = std::clamp(delayMs + deltaMs, 10, 2000);
}

void Game::resumeIfStabilized() {
    if (isStabilized) {
        isPaused = false;
        isStabilized = false;
    }
}

void Game::toggleTorus() {
    grid->setToroidal(!grid->isToroidal());
    std::cout << "Grille torique : " << (grid->isToroidal() ? "activee" : "desactivee") << "\n";
    resumeIfStabilized();
}

void Game::placePattern(std::size_t patternIndex, int x, int y) {
    const std::vector<Pattern>& patterns = Pattern::library();
    if (patternIndex >= patterns.size()) {
        return;
    }
    grid->placePattern(patterns[patternIndex], x, y);
    std::cout << "Motif place : " << patterns[patternIndex].getName()
              << " en (" << x << ", " << y << ")\n";
    resumeIfStabilized();
}

void Game::placeObstacle(int x, int y, bool alive) {
    if (x < 0 || x >= grid->getRows() || y < 0 || y >= grid->getCols()) {
        return;
    }
    grid->setCellState(x, y, std::make_unique<ObstacleState>(alive));
    resumeIfStabilized();
}
