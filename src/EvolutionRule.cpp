// Implémente la logique de transition d'état selon les règles du jeu de la vie de Conway.
#include "EvolutionRule.h"

std::unique_ptr<CellState> ConwayRule::computeNextState(
    const CellState& current,
    int neighbors
) const {
    // Une cellule vivante ne survit qu'avec 2 ou 3 voisines (sinon sous-population ou surpopulation)
    if (current.isAlive()) {
        if (neighbors == 2 || neighbors == 3) {
            return std::make_unique<AliveState>();
        }
        return std::make_unique<DeadState>();
    }

    // Une cellule morte ne naît qu'avec exactement 3 voisines vivantes
    if (neighbors == 3) {
        return std::make_unique<AliveState>();
    }
    return std::make_unique<DeadState>();
}