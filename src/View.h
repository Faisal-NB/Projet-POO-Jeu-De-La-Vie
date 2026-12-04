// Déclare l'interface d'affichage View ainsi que les vues console et graphique (SFML).
#ifndef VIEW_H
#define VIEW_H

#include <SFML/Graphics.hpp>
#include "FileManager.h"
#include "Grid.h"

// Déclaration anticipée pour éviter une dépendance circulaire avec Game.h
class Game;

// Interface commune pour découpler la logique du jeu de son affichage (console ou SFML)
class View {
protected:
    bool isActive;

public:
    View() : isActive(true) {}
    virtual ~View() = default;

    virtual void display(const Grid& grid, int iteration) = 0;
    virtual void handleEvents(Game& game) = 0;
    virtual bool isOpen() const = 0;
};

// Affichage graphique via SFML 3
class SFMLView : public View {
private:
    sf::RenderWindow window;
    float cellSize;

    void drawCell(int row, int col, const Cell& cell);

public:
    SFMLView(int rows, int cols, float cellSize = 10.0f);

    void display(const Grid& grid, int iteration) override;
    void handleEvents(Game& game) override;
    bool isOpen() const override;
};

// Mode console : sauvegarde chaque itération dans un fichier texte pour la correction
class ConsoleView : public View {
private:
    FileManager& fileManager;

public:
    explicit ConsoleView(FileManager& fileManager);

    void display(const Grid& grid, int iteration) override;
    void handleEvents(Game& game) override;
    bool isOpen() const override;
};

#endif // VIEW_H