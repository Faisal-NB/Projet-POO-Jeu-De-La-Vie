// Déclare la vue console qui sauvegarde chaque itération dans un fichier texte.
#ifndef CONSOLE_VIEW_H
#define CONSOLE_VIEW_H

#include "FileManager.h"
#include "View.h"

// Mode console : sauvegarde chaque itération dans <fichier>_out pour la correction
class ConsoleView : public View {
private:
    FileManager& fileManager;

public:
    explicit ConsoleView(FileManager& fileManager);

    void display(const Grid& grid, int iteration) override;
    void handleEvents(Game& game) override;
    bool isOpen() const override;
};

#endif // CONSOLE_VIEW_H
