// Point d'entrée du programme gérant les arguments en ligne de commande et le lancement du jeu.
#include <exception>
#include <iostream>
#include <string>
#include "Game.h"
#include "Test.h"

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            std::cerr << "Usage:\n"
                      << "  " << argv[0] << " --test\n"
                      << "  " << argv[0] << " <input_file> [--console | --gui] [max_iterations]\n";
            return 1;
        }

        std::string firstArg = argv[1];

        // Permet d'exécuter les tests unitaires sans lancer l'interface graphique
        if (firstArg == "--test") {
            return Test::runAllTests() ? 0 : 1;
        }

        bool consoleMode = false;
        int maxIterations = 100;

        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--console") {
                consoleMode = true;
            } else if (arg == "--gui") {
                consoleMode = false;
            } else {
                maxIterations = std::stoi(arg);
                if (maxIterations <= 0) {
                    std::cerr << "Error: max_iterations must be strictly positive.\n";
                    return 1;
                }
            }
        }

        Game game(firstArg, consoleMode, maxIterations);
        game.run();
        return 0;
    } catch (const std::exception& e) {
        // Intercepte toute erreur (fichier introuvable, format invalide) pour quitter proprement
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}