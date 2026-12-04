// Implémente le rendu graphique SFML et la gestion des événements clavier/souris.
#include "SFMLView.h"
#include "Game.h"
#include "Pattern.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>

SFMLView::SFMLView(int rows, int cols, float maxCellSize)
    : rows(rows),
      cols(cols),
      cellSize(0.0f),
      vertices(sf::PrimitiveType::Triangles),
      currentTitle("Game of Life"),
      lastMouse(-1, -1) {
    if (rows <= 0 || cols <= 0 || maxCellSize <= 0.0f) {
        throw std::invalid_argument("Invalid dimensions for SFML window.");
    }
    cellSize = computeCellSize(rows, cols, maxCellSize);
    // Inversion cols/rows car cols correspond à la largeur (X) et rows à la hauteur (Y)
    sf::Vector2u size(static_cast<unsigned int>(cols * cellSize), static_cast<unsigned int>(rows * cellSize));
    // Fenêtre non redimensionnable : la conversion souris -> cellule reste exacte
    window.create(sf::VideoMode(size), currentTitle, sf::Style::Titlebar | sf::Style::Close);
    buildVertices();
    printControls();
}

float SFMLView::computeCellSize(int rows, int cols, float maxCellSize) {
    sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    float fitWidth = static_cast<float>(desktop.x) * 0.9f / static_cast<float>(cols);
    float fitHeight = static_cast<float>(desktop.y) * 0.85f / static_cast<float>(rows);
    return std::clamp(std::floor(std::min(fitWidth, fitHeight)), 1.0f, maxCellSize);
}

void SFMLView::printControls() {
    // Rappel des commandes disponibles (extensions comprises)
    std::cout << "Commandes clavier :\n"
              << "  Espace        : pause / reprise\n"
              << "  Fleche haut   : accelerer   | Fleche bas : ralentir\n"
              << "  T             : grille torique on/off\n";
    const std::vector<Pattern>& patterns = Pattern::library();
    for (std::size_t i = 0; i < patterns.size(); ++i) {
        std::cout << "  " << (i + 1) << "             : poser " << patterns[i].getName() << " sous la souris\n";
    }
    std::cout << "  O / Maj + O   : obstacle mort / vivant sous la souris\n";
}

void SFMLView::buildVertices() {
    // Espace de 1 px entre les cellules pour faire apparaître le quadrillage (si les cellules sont assez grandes)
    float inner = cellSize >= 4.0f ? cellSize - 1.0f : cellSize;
    vertices.resize(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols) * 6);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            sf::Vector2f topLeft(static_cast<float>(col) * cellSize, static_cast<float>(row) * cellSize);
            const sf::Vector2f corners[6] = {topLeft, topLeft + sf::Vector2f(inner, 0.0f), topLeft + sf::Vector2f(0.0f, inner),
                                             topLeft + sf::Vector2f(0.0f, inner), topLeft + sf::Vector2f(inner, 0.0f),
                                             topLeft + sf::Vector2f(inner, inner)};
            std::size_t base = (static_cast<std::size_t>(row) * static_cast<std::size_t>(cols) + static_cast<std::size_t>(col)) * 6;
            for (std::size_t k = 0; k < 6; ++k) {
                vertices[base + k].position = corners[k];
            }
        }
    }
}

sf::Color SFMLView::colorOf(const Cell& cell) {
    if (cell.isObstacle()) {
        // [Extension 2] Obstacles : rouge si vivant, bleu si mort, pour les distinguer des cellules normales
        return cell.isAlive() ? sf::Color(220, 60, 60) : sf::Color(60, 90, 170);
    }
    return cell.isAlive() ? sf::Color::White : sf::Color::Black;
}

void SFMLView::setCellColor(int row, int col, sf::Color color) {
    std::size_t base = (static_cast<std::size_t>(row) * static_cast<std::size_t>(cols) + static_cast<std::size_t>(col)) * 6;
    for (std::size_t k = 0; k < 6; ++k) {
        vertices[base + k].color = color;
    }
}

void SFMLView::updateTitle(const Grid& grid, int iteration) {
    // Affiche l'itération et les options actives dans la barre de titre
    std::string title = "Game of Life - iteration " + std::to_string(iteration)
        + " - torique : " + (grid.isToroidal() ? "oui" : "non")
        + " - threads : " + std::to_string(grid.getThreadCount());
    if (title != currentTitle) {
        currentTitle = title;
        window.setTitle(currentTitle);
    }
}

void SFMLView::display(const Grid& grid, int iteration) {
    updateTitle(grid, iteration);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            setCellColor(row, col, colorOf(grid.getCell(row, col)));
        }
    }
    // Fond gris foncé visible entre les cellules pour former le quadrillage
    window.clear(sf::Color(50, 50, 50));
    window.draw(vertices);
    window.display();
}

void SFMLView::handleEvents(Game& game) {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
            isActive = false;
        } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            lastMouse = moved->position;
        } else if (event->is<sf::Event::MouseLeft>()) {
            lastMouse = sf::Vector2i(-1, -1);
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            handleKey(*key, game);
        }
    }
}

void SFMLView::handleKey(const sf::Event::KeyPressed& key, Game& game) {
    using Key = sf::Keyboard::Key;
    int row = 0;
    int col = 0;
    getTargetCell(row, col);
    // Contrôles interactifs pour piloter la simulation en direct
    if (key.code == Key::Space) {
        game.togglePause();
    } else if (key.code == Key::Up || key.code == Key::Down) {
        game.adjustDelay(key.code == Key::Up ? -20 : 20);
    } else if (key.code == Key::T) {
        game.toggleTorus();
    } else if (key.code == Key::O) {
        game.placeObstacle(row, col, key.shift);
    } else if (patternIndexOf(key.code) >= 0) {
        game.placePattern(static_cast<std::size_t>(patternIndexOf(key.code)), row, col);
    }
}

int SFMLView::patternIndexOf(sf::Keyboard::Key code) {
    using Key = sf::Keyboard::Key;
    if (code >= Key::Num1 && code <= Key::Num9) {
        return static_cast<int>(code) - static_cast<int>(Key::Num1);
    }
    if (code >= Key::Numpad1 && code <= Key::Numpad9) {
        return static_cast<int>(code) - static_cast<int>(Key::Numpad1);
    }
    return -1;
}

void SFMLView::getTargetCell(int& row, int& col) const {
    row = static_cast<int>(static_cast<float>(lastMouse.y) / cellSize);
    col = static_cast<int>(static_cast<float>(lastMouse.x) / cellSize);
    // Souris hors de la fenêtre : on vise le centre de la grille
    if (lastMouse.x < 0 || lastMouse.y < 0 || row >= rows || col >= cols) {
        row = rows / 2;
        col = cols / 2;
    }
}

bool SFMLView::isOpen() const {
    return window.isOpen() && isActive;
}
