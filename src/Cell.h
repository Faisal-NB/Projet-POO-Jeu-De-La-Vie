// Déclare la classe Cell ainsi que la hiérarchie polymorphe de ses états (vivant / mort).
#ifndef CELL_H
#define CELL_H

#include <memory>

// Déclaration anticipée pour éviter une dépendance circulaire avec EvolutionRule.h
class EvolutionRule;

// Classe abstraite pour représenter l'état par polymorphisme (exigence POO)
class CellState {
public:
    // Destructeur virtuel indispensable pour libérer correctement les classes filles
    virtual ~CellState() = default;

    virtual bool isAlive() const = 0;
    // Facilite l'exportation des états au format texte (0 ou 1)
    virtual int toInt() const = 0;
    // Permet de dupliquer un état sans connaître son type concret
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
    // Double tampon (actuel / suivant) pour que toutes les cellules évoluent en même temps
    std::unique_ptr<CellState> currentState;
    std::unique_ptr<CellState> nextState;
    // shared_ptr car toutes les cellules partagent la même instance de règle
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