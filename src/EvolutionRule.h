#ifndef EVOLUTION_RULE_H
#define EVOLUTION_RULE_H

#include <memory>
#include "Cell.h"

class EvolutionRule {
public:
    virtual ~EvolutionRule() = default;

    virtual std::unique_ptr<CellState> computeNextState(
        const CellState& current,
        int neighbors
    ) const = 0;
};

class ConwayRule : public EvolutionRule {
public:
    std::unique_ptr<CellState> computeNextState(
        const CellState& current,
        int neighbors
    ) const override;
};

#endif // EVOLUTION_RULE_H