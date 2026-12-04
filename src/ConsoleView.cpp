// Implémente l'export console : une itération = un fichier texte.
#include "ConsoleView.h"

ConsoleView::ConsoleView(FileManager& fileManager)
    : fileManager(fileManager) {
    // Repart d'un dossier propre : seules les itérations de cette exécution y figureront
    fileManager.clearPreviousIterations();
}

void ConsoleView::display(const Grid& grid, int iteration) {
    fileManager.saveIteration(grid, iteration);
}

void ConsoleView::handleEvents(Game& game) {
    // Aucun événement clavier/souris à traiter en mode console
    (void)game;
}

bool ConsoleView::isOpen() const {
    return isActive;
}
