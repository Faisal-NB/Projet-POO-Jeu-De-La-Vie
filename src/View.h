// Déclare l'interface d'affichage View ainsi que les vues console et graphique (SFML).
#ifndef VIEW_H
#define VIEW_H

#include <SFML/Graphics.hpp>
#include <string>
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
    int rows;
    int cols;
    // Évite de redéfinir le titre de la fenêtre à chaque image s'il n'a pas changé
    std::string currentTitle;

    void drawCell(int row, int col, const Cell& cell);
    // [Extension 3] Convertit la position de la souris en (ligne, colonne) ; centre de la grille par défaut
    void getTargetCell(int& row, int& col) const;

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