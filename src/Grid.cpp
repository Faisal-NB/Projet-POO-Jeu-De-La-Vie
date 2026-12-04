// Implémente le comptage des voisins (grille finie ou torique) et la mise à jour
// synchrone et parallèle de la grille.
#include "Grid.h"
#include <algorithm>
#include <stdexcept>
#include <thread>
#include <utility>

Grid::Grid(int rows, int cols)
    : rows(rows),
      cols(cols),
      toroidal(false),
      threadCount(1) {
    if (rows <= 0 || cols <= 0) {
        throw std::invalid_argument("Grid dimensions must be strictly positive.");
    }
    cells.resize(rows);
    for (int x = 0; x < rows; ++x) {
        cells[x].resize(cols);
    }
}

bool Grid::isInBounds(int x, int y) const {
    // Évite les dépassements mémoire sur les bordures
    return x >= 0 && x < rows && y >= 0 && y < cols;
}

bool Grid::resolveCoordinates(int& x, int& y) const {
    if (toroidal) {
        // [Extension 1] Modulo positif : la colonne -1 devient N-1, la colonne N devient 0
        x = ((x % rows) + rows) % rows;
        y = ((y % cols) + cols) % cols;
        return true;
    }
    return isInBounds(x, y);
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

void Grid::setCellState(int x, int y, std::unique_ptr<CellState> state) {
    if (!isInBounds(x, y)) {
        throw std::out_of_range("Coordinates out of grid bounds.");
    }
    if (!cells[x][y]) {
        throw std::logic_error("Cell not initialized at this position.");
    }
    cells[x][y]->setState(std::move(state));
}

bool Grid::isToroidal() const {
    return toroidal;
}

void Grid::setToroidal(bool enabled) {
    toroidal = enabled;
}

unsigned int Grid::getThreadCount() const {
    return threadCount;
}

void Grid::setThreadCount(unsigned int count) {
    if (count == 0) {
        // hardware_concurrency() peut renvoyer 0 si l'information n'est pas disponible
        count = std::max(1u, std::thread::hardware_concurrency());
    }
    threadCount = count;
}

void Grid::placePattern(const Pattern& pattern, int centerX, int centerY) {
    // Centre le motif sur la position demandée (ex : position de la souris)
    int originX = centerX - pattern.getHeight() / 2;
    int originY = centerY - pattern.getWidth() / 2;

    for (int dx = 0; dx < pattern.getHeight(); ++dx) {
        for (int dy = 0; dy < pattern.getWidth(); ++dy) {
            int x = originX + dx;
            int y = originY + dy;
            // Grille torique : le motif déborde de l'autre côté ; sinon la partie hors grille est ignorée
            if (!resolveCoordinates(x, y) || !cells[x][y]) {
                continue;
            }
            // Les obstacles sont immuables : un motif ne peut pas les écraser
            if (cells[x][y]->isObstacle()) {
                continue;
            }
            // Toute la zone du motif est écrite (vivantes ET mortes) pour qu'il évolue proprement
            if (pattern.isAliveAt(dx, dy)) {
                cells[x][y]->setState(std::make_unique<AliveState>());
            } else {
                cells[x][y]->setState(std::make_unique<DeadState>());
            }
        }
    }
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
            // [Extension 1] En mode torique, les voisins hors bord sont pris du côté opposé
            if (resolveCoordinates(nx, ny) && cells[nx][ny] && cells[nx][ny]->isAlive()) {
                ++aliveNeighbors;
            }
        }
    }
    return aliveNeighbors;
}

void Grid::forEachRowBlock(const std::function<void(int, int)>& task) const {
    // Inutile de créer plus de threads qu'il n'y a de lignes
    int workers = static_cast<int>(std::min<unsigned int>(threadCount, static_cast<unsigned int>(rows)));
    if (workers <= 1) {
        task(0, rows);
        return;
    }

    // [Extension 4] Découpe la grille en bandes horizontales de taille quasi égale.
    // Chaque thread n'écrit que dans les cellules de sa bande : aucune section critique nécessaire.
    std::vector<std::thread> threads;
    threads.reserve(workers - 1);
    int blockSize = rows / workers;
    int remainder = rows % workers;
    int start = 0;
    for (int i = 0; i < workers; ++i) {
        int end = start + blockSize + (i < remainder ? 1 : 0);
        if (i == workers - 1) {
            // Le thread principal traite la dernière bande au lieu d'attendre sans rien faire
            task(start, end);
        } else {
            threads.emplace_back(task, start, end);
        }
        start = end;
    }
    // Barrière : la génération n'est terminée que lorsque toutes les bandes le sont
    for (std::thread& t : threads) {
        t.join();
    }
}

void Grid::computeNextGeneration() {
    // Passe 1 : prépare le futur état de toutes les cellules sans modifier l'état actuel.
    // Les threads lisent seulement currentState (partagé, en lecture seule) et écrivent
    // nextState de leurs propres cellules : le calcul parallèle est sans conflit.
    forEachRowBlock([this](int startRow, int endRow) {
        for (int x = startRow; x < endRow; ++x) {
            for (int y = 0; y < cols; ++y) {
                if (cells[x][y]) {
                    int neighbors = countAliveNeighbors(x, y);
                    cells[x][y]->prepareNextState(neighbors);
                }
            }
        }
    });
}

void Grid::applyNextGeneration() {
    // Passe 2 : applique simultanément tous les nouveaux états calculés.
    // Lancée après la barrière de la passe 1, donc aucun thread ne lit un état en cours de modification.
    forEachRowBlock([this](int startRow, int endRow) {
        for (int x = startRow; x < endRow; ++x) {
            for (int y = 0; y < cols; ++y) {
                if (cells[x][y]) {
                    cells[x][y]->applyNextState();
                }
            }
        }
    });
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
            // toInt distingue aussi les obstacles (2 / 3) des cellules normales (0 / 1)
            if (cells[x][y]->toInt() != other.cells[x][y]->toInt()) {
                return false;
            }
        }
    }
    return true;
}
