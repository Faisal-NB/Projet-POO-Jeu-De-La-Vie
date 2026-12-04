// Implémente le rendu graphique SFML, la gestion des événements clavier et l'export console.
#include "View.h"
#include "Game.h"
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>
#include "Pattern.h"

SFMLView::SFMLView(int rows, int cols, float cellSize)
    : cellSize(cellSize),
      rows(rows),
      cols(cols) {
    if (rows <= 0 || cols <= 0 || cellSize <= 0.0f) {
        throw std::invalid_argument("Invalid dimensions for SFML window.");
    }
    // Inversion cols/rows car cols correspond à la largeur (X) et rows à la hauteur (Y)
    unsigned int width = static_cast<unsigned int>(cols * cellSize);
    unsigned int height = static_cast<unsigned int>(rows * cellSize);
    currentTitle = "Game of Life";
    window.create(sf::VideoMode(sf::Vector2u(width, height)), currentTitle);

    // Rappel des commandes disponibles (extensions comprises)
    std::cout << "Commandes clavier :\n"
              << "  Espace        : pause / reprise\n"
              << "  Fleche haut   : accelerer   | Fleche bas : ralentir\n"
              << "  T             : grille torique on/off\n";
    const std::vector<Pattern>& patterns = Pattern::library();
    for (std::size_t i = 0; i < patterns.size(); ++i) {
        std::cout << "  " << (i + 1) << "             : poser " << patterns[i].getName()
                  << " sous la souris\n";
    }
    std::cout << "  O             : obstacle mort sous la souris\n"
              << "  Maj + O       : obstacle vivant sous la souris\n";
}

void SFMLView::getTargetCell(int& row, int& col) const {
    sf::Vector2i mouse = sf::Mouse::getPosition(window);
    row = static_cast<int>(mouse.y / cellSize);
    col = static_cast<int>(mouse.x / cellSize);
    // Souris hors de la fenêtre : on vise le centre de la grille
    if (mouse.x < 0 || mouse.y < 0 || row >= rows || col >= cols) {
        row = rows / 2;
        col = cols / 2;
    }
}

void SFMLView::drawCell(int row, int col, const Cell& cell) {
    sf::RectangleShape rect(sf::Vector2f(cellSize - 1.0f, cellSize - 1.0f));
    rect.setPosition(sf::Vector2f(col * cellSize, row * cellSize));
    if (cell.isObstacle()) {
        // [Extension 2] Obstacles : rouge si vivant, bleu si mort, pour les distinguer des cellules normales
        rect.setFillColor(cell.isAlive() ? sf::Color(220, 60, 60) : sf::Color(60, 90, 170));
    } else {
        rect.setFillColor(cell.isAlive() ? sf::Color::White : sf::Color::Black);
    }
    window.draw(rect);
}

void SFMLView::display(const Grid& grid, int iteration) {
    // Affiche l'itération et les options actives dans la barre de titre
    std::string title = "Game of Life - iteration " + std::to_string(iteration)
        + " - torique : " + (grid.isToroidal() ? "oui" : "non")
        + " - threads : " + std::to_string(grid.getThreadCount());
    if (title != currentTitle) {
        currentTitle = title;
        window.setTitle(currentTitle);
    }
    // Fond gris foncé qui apparaît dans l'espace de 1 px entre chaque cellule pour former le quadrillage
    window.clear(sf::Color(50, 50, 50));
    for (int row = 0; row < grid.getRows(); ++row) {
        for (int col = 0; col < grid.getCols(); ++col) {
            drawCell(row, col, grid.getCell(row, col));
        }
    }
    window.display();
}

void SFMLView::handleEvents(Game& game) {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
            isActive = false;
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            // Contrôles interactifs demandés pour piloter la simulation en direct
            if (key->code == sf::Keyboard::Key::Space) {
                game.togglePause();
            } else if (key->code == sf::Keyboard::Key::Up) {
                game.adjustDelay(-20);
            } else if (key->code == sf::Keyboard::Key::Down) {
                game.adjustDelay(20);
            } else if (key->code == sf::Keyboard::Key::T) {
                game.toggleTorus();
            } else if (key->code == sf::Keyboard::Key::O) {
                int row = 0;
                int col = 0;
                getTargetCell(row, col);
                game.placeObstacle(row, col, key->shift);
            } else {
                // [Extension 3] Touches 1..9 (rangée du haut ou pavé numérique) : motifs pré-programmés
                int index = -1;
                if (key->code >= sf::Keyboard::Key::Num1 && key->code <= sf::Keyboard::Key::Num9) {
                    index = static_cast<int>(key->code) - static_cast<int>(sf::Keyboard::Key::Num1);
                } else if (key->code >= sf::Keyboard::Key::Numpad1 && key->code <= sf::Keyboard::Key::Numpad9) {
                    index = static_cast<int>(key->code) - static_cast<int>(sf::Keyboard::Key::Numpad1);
                }
                if (index >= 0) {
                    int row = 0;
                    int col = 0;
                    getTargetCell(row, col);
                    game.placePattern(static_cast<std::size_t>(index), row, col);
                }
            }
        }
    }
}

bool SFMLView::isOpen() const {
    return window.isOpen() && isActive;
}

ConsoleView::ConsoleView(FileManager& fileManager)
    : fileManager(fileManager) {}

void ConsoleView::display(const Grid& grid, int iteration) {
    fileManager.saveIteration(grid, iteration);
}

void ConsoleView::handleEvents(Game& game) {
    // Aucun événement clavier/souris à traiter en mode console
    (void)game;
}

bool ConsoleView::isOpen() const {
    return isActive;
}