// Implémente la boucle principale du jeu, la temporisation et la détection de stabilisation.
#include "Game.h"
#include "ConsoleView.h"
#include "EvolutionRule.h"
#include "Pattern.h"
#include "SFMLView.h"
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
    grid = fileManager.loadGrid(std::make_shared<ConwayRule>());
    grid->setToroidal(toroidal);
    grid->setThreadCount(threadCount);
    // Instancie dynamiquement la vue adaptée au mode choisi (polymorphisme)
    if (isConsoleMode) {
        view = std::make_unique<ConsoleView>(fileManager);
    } else {
        view = std::make_unique<SFMLView>(grid->getRows(), grid->getCols());
    }
}

bool Game::step() {
    grid->computeNextGeneration();
    bool changed = grid->applyNextGeneration();
    ++currentIteration;
    return changed;
}

void Game::run() {
    if (isConsoleMode) {
        runConsole();
    } else {
        runGraphical();
    }
}

void Game::runConsole() {
    // Exporte l'état initial (itération 0) puis chaque génération jusqu'à stabilisation ou limite
    view->display(*grid, currentIteration);
    bool changed = true;
    while (changed && view->isOpen() && currentIteration < maxIterations) {
        changed = step();
        view->display(*grid, currentIteration);
    }
    std::cout << "Mode console : " << currentIteration << " iteration(s) ecrite(s) dans "
              << fileManager.getOutputDir() << (changed ? "" : " (automate stabilise)") << "\n";
}

void Game::runGraphical() {
    // La simulation démarre dès l'ouverture de la fenêtre. Les événements sont traités en continu
    // (toutes les ~15 ms) : clavier et souris réagissent tout de suite, même avec un long délai
    // L'état initial reste affiché pendant un délai complet avant la première génération
    auto nextStep = std::chrono::steady_clock::now() + std::chrono::milliseconds(delayMs);
    while (view->isOpen()) {
        view->handleEvents(*this);
        if (!view->isOpen()) {
            break;
        }
        view->display(*grid, currentIteration);
        if (!isPaused && std::chrono::steady_clock::now() >= nextStep) {
            advanceGraphical();
            nextStep = std::chrono::steady_clock::now() + std::chrono::milliseconds(delayMs);
        }
        // std::this_thread évite d'importer SFML dans la logique métier
        std::this_thread::sleep_for(std::chrono::milliseconds(std::min(delayMs, 15)));
    }
}

void Game::advanceGraphical() {
    if (!step()) {
        // Met en pause une fois stabilisé pour laisser l'utilisateur observer le résultat final
        isPaused = true;
        isStabilized = true;
        std::cout << "Automate stabilise a l'iteration " << currentIteration << "\n";
    } else if (currentIteration == maxIterations) {
        isPaused = true;
        std::cout << "Nombre maximal d'iterations atteint (" << maxIterations
                  << ") : Espace pour continuer\n";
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
