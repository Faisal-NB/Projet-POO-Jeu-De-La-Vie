// Implémente le comptage des voisins et la mise à jour synchrone de la grille.
#include "Grid.h"
#include <stdexcept>
#include <utility>

Grid::Grid(int rows, int cols)
    : rows(rows),
      cols(cols) {
    if (rows <= 0 || cols <= 0) {
        throw std::invalid_argument("Grid dimensions must be strictly positive.");
    }
    cells.resize(rows);
    for (int x = 0; x < rows; ++x) {
        cells[x].resize(cols);
    }
}

bool Grid::isInBounds(int x, int y) const {
    // Évite les dépassements mémoire sur les bordures (grille finie non torique)
    return x >= 0 && x < rows && y >= 0 && y < cols;
}

int Grid::getRows() const {
    return rows;
}

int Grid::getCols() const {
    return cols;
}

const Cell& Grid::getCell(int x, int y) const {
    if (!isInBounds(x, y)) {
        throw std::out_of_range("Coordinates out of grid bounds.");
    }
    if (!cells[x][y]) {
        throw std::logic_error("Cell not initialized at this position.");
    }
    return *cells[x][y];
}

void Grid::setCell(int x, int y, std::unique_ptr<Cell> cell) {
    if (!isInBounds(x, y)) {
        throw std::out_of_range("Coordinates out of grid bounds.");
    }
    if (!cell) {
        throw std::invalid_argument("Cell cannot be null.");
    }
    cells[x][y] = std::move(cell);
}

int Grid::countAliveNeighbors(int x, int y) const {
    if (!isInBounds(x, y)) {
        throw std::out_of_range("Coordinates out of grid bounds.");
    }

    int aliveNeighbors = 0;
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            // Exclut la cellule centrale pour ne compter que ses 8 voisines
            if (dx == 0 && dy == 0) {
                continue;
            }
            int nx = x + dx;
            int ny = y + dy;
            if (isInBounds(nx, ny) && cells[nx][ny] && cells[nx][ny]->isAlive()) {
                ++aliveNeighbors;
            }
        }
    }
    return aliveNeighbors;
}

void Grid::computeNextGeneration() {
    // Passe 1 : prépare le futur état de toutes les cellules sans modifier l'état actuel
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            if (cells[x][y]) {
                int neighbors = countAliveNeighbors(x, y);
                cells[x][y]->prepareNextState(neighbors);
            }
        }
    }
}

void Grid::applyNextGeneration() {
    // Passe 2 : applique simultanément tous les nouveaux états calculés
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            if (cells[x][y]) {
                cells[x][y]->applyNextState();
            }
        }
    }
}

bool Grid::equals(const Grid& other) const {
    if (rows != other.rows || cols != other.cols) {
        return false;
    }
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            bool aEmpty = !cells[x][y];
            bool bEmpty = !other.cells[x][y];
            if (aEmpty || bEmpty) {
                if (aEmpty != bEmpty) {
                    return false;
                }
                continue;
            }
            if (cells[x][y]->isAlive() != other.cells[x][y]->isAlive()) {
                return false;
            }
        }
    }
    return true;
}