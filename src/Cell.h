// Déclare la classe Cell ainsi que la hiérarchie polymorphe de ses états (vivant / mort / obstacle).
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
    // Facilite l'exportation des états au format texte (0, 1, 2 ou 3)
    virtual int toInt() const = 0;
    // Permet de dupliquer un état sans connaître son type concret
    virtual std::unique_ptr<CellState> clone() const = 0;
    // [Extension 2] Un obstacle est figé : par défaut un état n'en est pas un
    virtual bool isObstacle() const { return false; }

    // Fabrique : convertit la valeur lue dans un fichier en état concret
    // 0 = morte, 1 = vivante, 2 = obstacle mort, 3 = obstacle vivant
    static std::unique_ptr<CellState> fromInt(int value);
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

// [Extension 2] Cellule obstacle : son état (vivant ou mort) ne change jamais.
// Un obstacle vivant compte comme voisin vivant pour les autres cellules.
class ObstacleState : public CellState {
private:
    bool alive;

public:
    explicit ObstacleState(bool alive);

    bool isAlive() const override;
    int toInt() const override;
    std::unique_ptr<CellState> clone() const override;
    bool isObstacle() const override;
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
    bool isObstacle() const;
    int toInt() const;
    int getX() const;
    int getY() const;
    const CellState& getCurrentState() const;
    // Remplace directement l'état (placement de motifs / d'obstacles pendant l'exécution)
    void setState(std::unique_ptr<CellState> state);

    void prepareNextState(int neighbors);
    // Retourne true si l'état a changé (sert à détecter la stabilisation sans recopier la grille)
    bool applyNextState();
};

#endif // CELL_H
