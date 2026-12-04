// Déclare la vue graphique SFML : rendu de la grille et commandes clavier/souris.
#ifndef SFML_VIEW_H
#define SFML_VIEW_H

#include <SFML/Graphics.hpp>
#include <string>
#include "View.h"

// Affichage graphique via SFML 3
class SFMLView : public View {
private:
    sf::RenderWindow window;
    int rows;
    int cols;
    float cellSize;
    // Toute la grille est dessinée en un seul appel (6 sommets = 2 triangles par cellule) : efficace
    sf::VertexArray vertices;
    // Évite de redéfinir le titre de la fenêtre à chaque image s'il n'a pas changé
    std::string currentTitle;
    // Dernière position de la souris dans la fenêtre, suivie via les événements (dans l'ordre où ils
    // arrivent) : une touche utilise la position au moment où elle a été pressée ; (-1, -1) = hors fenêtre
    sf::Vector2i lastMouse;

    // Taille de cellule adaptée à l'écran pour que la fenêtre ne dépasse jamais du bureau
    static float computeCellSize(int rows, int cols, float maxCellSize);
    static void printControls();
    static sf::Color colorOf(const Cell& cell);
    // [Extension 3] Touche 1..9 (rangée du haut ou pavé numérique) -> indice de motif, -1 sinon
    static int patternIndexOf(sf::Keyboard::Key code);

    void buildVertices();
    void setCellColor(int row, int col, sf::Color color);
    void updateTitle(const Grid& grid, int iteration);
    void handleKey(const sf::Event::KeyPressed& key, Game& game);
    // [Extension 3] Convertit la position de la souris en (ligne, colonne) ; centre de la grille par défaut
    void getTargetCell(int& row, int& col) const;

public:
    SFMLView(int rows, int cols, float maxCellSize = 10.0f);

    void display(const Grid& grid, int iteration) override;
    void handleEvents(Game& game) override;
    bool isOpen() const override;
};

#endif // SFML_VIEW_H
