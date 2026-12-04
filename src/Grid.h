#ifndef GRID_H
#define GRID_H

#include <memory>
#include <vector>
#include "Cell.h"

class Grid {
private:
    int rows;
    int cols;
    std::vector<std::vector<std::unique_ptr<Cell>>> cells;

    bool isInBounds(int x, int y) const;

public:
    Grid(int rows, int cols);

    int getRows() const;
    int getCols() const;
    const Cell& getCell(int x, int y) const;
    void setCell(int x, int y, std::unique_ptr<Cell> cell);

    int countAliveNeighbors(int x, int y) const;
    void computeNextGeneration();
    void applyNextGeneration();
    bool equals(const Grid& other) const;
};

#endif // GRID_H