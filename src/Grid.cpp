// Implémente le comptage des voisins (grille finie ou torique) et la mise à jour
// synchrone et parallèle de la grille.
#include "Grid.h"
#include <algorithm>
#include <atomic>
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
    // 0 = automatique ; hardware_concurrency() peut renvoyer 0 si l'information est indisponible
    threadCount = count > 0 ? count : std::max(1u, std::thread::hardware_concurrency());
}

void Grid::writePatternCell(int x, int y, bool alive) {
    // Grille torique : le motif déborde de l'autre côté ; sinon la partie hors grille est ignorée.
    // Les obstacles sont immuables : un motif ne peut pas les écraser.
    if (!resolveCoordinates(x, y) || !cells[x][y] || cells[x][y]->isObstacle()) {
        return;
    }
    cells[x][y]->setState(CellState::fromInt(alive ? 1 : 0));
}

void Grid::placePattern(const Pattern& pattern, int centerX, int centerY) {
    // Centre le motif sur la position demandée ; toute la zone est écrite (vivantes ET mortes)
    int originX = centerX - pattern.getHeight() / 2;
    int originY = centerY - pattern.getWidth() / 2;
    for (int dx = 0; dx < pattern.getHeight(); ++dx) {
        for (int dy = 0; dy < pattern.getWidth(); ++dy) {
            writePatternCell(originX + dx, originY + dy, pattern.isAliveAt(dx, dy));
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
            int nx = x + dx;
            int ny = y + dy;
            // Exclut la cellule centrale ; en mode torique les voisins hors bord sont pris en face
            if ((dx != 0 || dy != 0) && resolveCoordinates(nx, ny)
                && cells[nx][ny] && cells[nx][ny]->isAlive()) {
                ++aliveNeighbors;
            }
        }
    }
    return aliveNeighbors;
}

void Grid::forEachRowBlock(const std::function<void(int, int)>& task) const {
    // [Extension 4] Bandes horizontales de taille quasi égale, une par thread (jamais plus que de lignes)
    int workers = static_cast<int>(std::min<unsigned int>(threadCount, static_cast<unsigned int>(rows)));
    std::vector<std::thread> threads;
    int start = 0;
    for (int i = 0; i < workers - 1; ++i) {
        int end = start + rows / workers + (i < rows % workers ? 1 : 0);
        threads.emplace_back(task, start, end);
        start = end;
    }
    // Le thread principal traite la dernière bande au lieu d'attendre sans rien faire
    task(start, rows);
    // Barrière : la passe n'est terminée que lorsque toutes les bandes le sont
    for (std::thread& t : threads) {
        t.join();
    }
}

void Grid::computeNextGeneration() {
    // Passe 1 : les threads lisent seulement currentState (lecture seule partagée) et écrivent
    // le nextState de leurs propres cellules : aucun conflit, donc aucun verrou nécessaire.
    forEachRowBlock([this](int startRow, int endRow) {
        for (int x = startRow; x < endRow; ++x) {
            for (int y = 0; y < cols; ++y) {
                if (cells[x][y]) {
                    cells[x][y]->prepareNextState(countAliveNeighbors(x, y));
                }
            }
        }
    });
}

bool Grid::applyNextGeneration() {
    // Passe 2 : lancée après la barrière de la passe 1, chaque thread applique ses propres cellules
    std::atomic<bool> changed(false);
    forEachRowBlock([this, &changed](int startRow, int endRow) {
        bool localChanged = false;
        for (int x = startRow; x < endRow; ++x) {
            for (int y = 0; y < cols; ++y) {
                if (cells[x][y] && cells[x][y]->applyNextState()) {
                    localChanged = true;
                }
            }
        }
        if (localChanged) {
            changed = true;
        }
    });
    return changed;
}

bool Grid::sameCellAs(const Grid& other, int x, int y) const {
    const std::unique_ptr<Cell>& a = cells[x][y];
    const std::unique_ptr<Cell>& b = other.cells[x][y];
    if (!a || !b) {
        return !a && !b;
    }
    // toInt distingue aussi les obstacles (2 / 3) des cellules normales (0 / 1)
    return a->toInt() == b->toInt();
}

bool Grid::equals(const Grid& other) const {
    if (rows != other.rows || cols != other.cols) {
        return false;
    }
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            if (!sameCellAs(other, x, y)) {
                return false;
            }
        }
    }
    return true;
}
