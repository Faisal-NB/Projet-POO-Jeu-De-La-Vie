// Déclare l'interface des règles d'évolution et la règle standard de Conway.
#ifndef EVOLUTION_RULE_H
#define EVOLUTION_RULE_H

#include <memory>
#include "Cell.h"

// Interface permettant de modifier ou ajouter des règles sans toucher à la classe Cell
class EvolutionRule {
public:
    virtual ~EvolutionRule() = default;

    virtual std::unique_ptr<CellState> computeNextState(
        const CellState& current,
        int neighbors
    ) const = 0;
};

// Implémentation des règles standards du jeu de la vie de Conway
class ConwayRule : public EvolutionRule {
public:
    std::unique_ptr<CellState> computeNextState(
        const CellState& current,
        int neighbors
    ) const override;
};

#endif // EVOLUTION_RULE_H