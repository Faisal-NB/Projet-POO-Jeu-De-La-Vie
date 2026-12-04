// Déclare l'interface d'affichage View, commune aux modes console et graphique.
// Ce fichier ne dépend pas de SFML : la logique métier (Game) ne connaît que cette abstraction.
#ifndef VIEW_H
#define VIEW_H

#include "Grid.h"

// Déclaration anticipée pour éviter une dépendance circulaire avec Game.h
class Game;

// Interface commune pour découpler la logique du jeu de son affichage (console ou SFML)
class View {
protected:
    bool isActive;

public:
    View() : isActive(true) {}
    virtual ~View() = default;

    virtual void display(const Grid& grid, int iteration) = 0;
    virtual void handleEvents(Game& game) = 0;
    virtual bool isOpen() const = 0;
};

#endif // VIEW_H
