#ifndef CELL_H
#define CELL_H

#include <memory>

class EvolutionRule;

class CellState {
public:
    virtual ~CellState() = default;

    virtual bool isAlive() const = 0;
    virtual int toInt() const = 0;
    virtual std::unique_ptr<CellState> clone() const = 0;
};

class AliveState : public CellState {
public:
    bool isAlive() const override;
    int toInt() const override;
    std::unique_ptr<CellState> clone() const override;
};

class DeadState : public CellState {
public:
    bool isAlive() const override;
    int toInt() const override;
    std::unique_ptr<CellState> clone() const override;
};

class Cell {
private:
    int x;
    int y;
    std::unique_ptr<CellState> currentState;
    std::unique_ptr<CellState> nextState;
    std::shared_ptr<EvolutionRule> rule;

public:
    Cell(
        int x,
        int y,
        std::unique_ptr<CellState> initialState,
        std::shared_ptr<EvolutionRule> evolutionRule
    );

    bool isAlive() const;
    int toInt() const;
    int getX() const;
    int getY() const;
    const CellState& getCurrentState() const;

    void prepareNextState(int neighbors);
    void applyNextState();
};

#endif // CELL_H