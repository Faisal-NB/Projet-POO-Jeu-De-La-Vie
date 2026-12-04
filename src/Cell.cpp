// Implémente les méthodes de Cell et la gestion du double tampon d'états.
#include "Cell.h"
#include "EvolutionRule.h"
#include <stdexcept>
#include <utility>

std::unique_ptr<CellState> CellState::fromInt(int value) {
    switch (value) {
        case 0: return std::make_unique<DeadState>();
        case 1: return std::make_unique<AliveState>();
        case 2: return std::make_unique<ObstacleState>(false);
        case 3: return std::make_unique<ObstacleState>(true);
        default:
            // Rejette toute autre valeur pour garantir l'intégrité des données
            throw std::invalid_argument("Invalid cell value (expected 0, 1, 2 or 3).");
    }
}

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

ObstacleState::ObstacleState(bool alive)
    : alive(alive) {}

bool ObstacleState::isAlive() const {
    return alive;
}

int ObstacleState::toInt() const {
    return alive ? 3 : 2;
}

std::unique_ptr<CellState> ObstacleState::clone() const {
    return std::make_unique<ObstacleState>(alive);
}

bool ObstacleState::isObstacle() const {
    return true;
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
    // Sécurité : empêche de créer une cellule invalide qui ferait planter la simulation
    if (!currentState || !rule) {
        throw std::invalid_argument("Initial state and evolution rule cannot be null.");
    }
}

bool Cell::isAlive() const {
    return currentState->isAlive();
}

bool Cell::isObstacle() const {
    return currentState->isObstacle();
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

void Cell::setState(std::unique_ptr<CellState> state) {
    if (!state) {
        throw std::invalid_argument("Cell state cannot be null.");
    }
    currentState = std::move(state);
    nextState.reset();
}

void Cell::prepareNextState(int neighbors) {
    // [Extension 2] Un obstacle conserve son état : la règle n'est pas appliquée
    if (currentState->isObstacle()) {
        nextState = currentState->clone();
        return;
    }
    // Stocke le futur état sans écraser l'actuel pour ne pas fausser le calcul des voisins
    nextState = rule->computeNextState(*currentState, neighbors);
}

bool Cell::applyNextState() {
    // Valide la transition une fois que toute la grille a été calculée
    if (!nextState) {
        return false;
    }
    bool changed = nextState->toInt() != currentState->toInt();
    currentState = std::move(nextState);
    return changed;
}
