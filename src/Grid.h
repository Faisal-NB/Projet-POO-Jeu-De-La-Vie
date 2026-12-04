// Déclare la classe Grid représentant la grille 2D de cellules et son voisinage.
#ifndef GRID_H
#define GRID_H

#include <functional>
#include <memory>
#include <vector>
#include "Cell.h"
#include "Pattern.h"

class Grid {
private:
    int rows;
    int cols;
    // unique_ptr gère automatiquement la durée de vie de chaque cellule (RAII)
    std::vector<std::vector<std::unique_ptr<Cell>>> cells;
    // [Extension 1] Si vrai, les bords opposés de la grille sont adjacents (tore)
    bool toroidal;
    // [Extension 4] Nombre de threads utilisés pour calculer une génération (1 = séquentiel)
    unsigned int threadCount;

    bool isInBounds(int x, int y) const;
    // Ramène (x, y) dans la grille si elle est torique ; retourne false si hors grille sinon
    bool resolveCoordinates(int& x, int& y) const;
    // [Extension 4] Répartit les lignes [0, rows) en blocs traités chacun par un thread
    void forEachRowBlock(const std::function<void(int, int)>& task) const;
    // [Extension 3] Écrit une cellule d'un motif (ignorée si hors grille ou obstacle)
    void writePatternCell(int x, int y, bool alive);
    bool sameCellAs(const Grid& other, int x, int y) const;

public:
    Grid(int rows, int cols);

    int getRows() const;
    int getCols() const;
    const Cell& getCell(int x, int y) const;
    void setCell(int x, int y, std::unique_ptr<Cell> cell);
    // Modifie l'état d'une cellule existante (motifs, obstacles posés en cours d'exécution)
    void setCellState(int x, int y, std::unique_ptr<CellState> state);

    bool isToroidal() const;
    void setToroidal(bool enabled);
    unsigned int getThreadCount() const;
    // 0 = nombre de cœurs détectés sur la machine
    void setThreadCount(unsigned int count);

    // [Extension 3] Pose un motif centré sur (centerX, centerY) ; les obstacles ne sont pas écrasés
    void placePattern(const Pattern& pattern, int centerX, int centerY);

    int countAliveNeighbors(int x, int y) const;
    // Séparation en deux passes pour garantir une mise à jour synchrone de la grille
    void computeNextGeneration();
    // Retourne false si aucune cellule n'a changé (automate stabilisé)
    bool applyNextGeneration();
    // Utile pour arrêter la simulation si la grille se fige et pour les tests unitaires
    bool equals(const Grid& other) const;
};

#endif // GRID_H
