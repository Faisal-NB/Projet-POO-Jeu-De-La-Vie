// Implémente le rendu graphique SFML, la gestion des événements clavier et l'export console.
#include "View.h"
#include "Game.h"
#include <optional>
#include <stdexcept>

SFMLView::SFMLView(int rows, int cols, float cellSize)
    : cellSize(cellSize) {
    if (rows <= 0 || cols <= 0 || cellSize <= 0.0f) {
        throw std::invalid_argument("Invalid dimensions for SFML window.");
    }
    // Inversion cols/rows car cols correspond à la largeur (X) et rows à la hauteur (Y)
    unsigned int width = static_cast<unsigned int>(cols * cellSize);
    unsigned int height = static_cast<unsigned int>(rows * cellSize);
    window.create(sf::VideoMode(sf::Vector2u(width, height)), "Game of Life");
}

void SFMLView::drawCell(int row, int col, const Cell& cell) {
    sf::RectangleShape rect(sf::Vector2f(cellSize - 1.0f, cellSize - 1.0f));
    rect.setPosition(sf::Vector2f(col * cellSize, row * cellSize));
    rect.setFillColor(cell.isAlive() ? sf::Color::White : sf::Color::Black);
    window.draw(rect);
}

void SFMLView::display(const Grid& grid, int iteration) {
    (void)iteration;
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