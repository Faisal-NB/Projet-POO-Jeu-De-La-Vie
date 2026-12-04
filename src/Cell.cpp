#include "Cell.h"
#include "EvolutionRule.h"
#include <stdexcept>
#include <utility>

bool AliveState::isAlive() const {
    return true;
}

int AliveState::toInt() const {
    return 1;
}

std::unique_ptr<CellState> AliveState::clone() const {
    return std::make_unique<AliveState>();
}

bool DeadState::isAlive() const {
    return false;
}

int DeadState::toInt() const {
    return 0;
}

std::unique_ptr<CellState> DeadState::clone() const {
    return std::make_unique<DeadState>();
}

Cell::Cell(
    int x,
    int y,
    std::unique_ptr<CellState> initialState,
    std::shared_ptr<EvolutionRule> evolutionRule
)
    : x(x),
      y(y),
      currentState(std::move(initialState)),
      nextState(nullptr),
      rule(std::move(evolutionRule)) {
    if (!currentState || !rule) {
        throw std::invalid_argument("Initial state and evolution rule cannot be null.");
    }
}

bool Cell::isAlive() const {
    return currentState->isAlive();
}

int Cell::toInt() const {
    return currentState->toInt();
}

int Cell::getX() const {
    return x;
}

int Cell::getY() const {
    return y;
}

const CellState& Cell::getCurrentState() const {
    return *currentState;
}

void Cell::prepareNextState(int neighbors) {
    nextState = rule->computeNextState(*currentState, neighbors);
}

void Cell::applyNextState() {
    if (nextState) {
        currentState = std::move(nextState);
    }
}