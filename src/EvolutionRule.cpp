#include "EvolutionRule.h"

std::unique_ptr<CellState> ConwayRule::computeNextState(
    const CellState& current,
    int neighbors
) const {
    if (current.isAlive()) {
        if (neighbors == 2 || neighbors == 3) {
            return std::make_unique<AliveState>();
        }
        return std::make_unique<DeadState>();
    }

    if (neighbors == 3) {
        return std::make_unique<AliveState>();
    }
    return std::make_unique<DeadState>();
}