// Déclare la classe Grid représentant la grille 2D de cellules et son voisinage.
#ifndef GRID_H
#define GRID_H

#include <memory>
#include <vector>
#include "Cell.h"

class Grid {
private:
    int rows;
    int cols;
    // unique_ptr gère automatiquement la durée de vie de chaque cellule (RAII)
    std::vector<std::vector<std::unique_ptr<Cell>>> cells;

    bool isInBounds(int x, int y) const;

public:
    Grid(int rows, int cols);

    int getRows() const;
    int getCols() const;
    const Cell& getCell(int x, int y) const;
    void setCell(int x, int y, std::unique_ptr<Cell> cell);

    int countAliveNeighbors(int x, int y) const;
    // Séparation en deux passes pour garantir une mise à jour synchrone de la grille
    void computeNextGeneration();
    void applyNextGeneration();
    // Utile pour arrêter la simulation si la grille se fige et pour les tests unitaires
    bool equals(const Grid& other) const;
};

#endif // GRID_H