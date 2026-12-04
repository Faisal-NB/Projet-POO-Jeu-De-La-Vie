// Point d'entrée du programme : analyse les arguments puis lance les tests ou le jeu.
#include <exception>
#include <iostream>
#include <string>
#include "Game.h"
#include "Options.h"
#include "Test.h"

int main(int argc, char* argv[]) {
    std::string programName = argc > 0 ? argv[0] : "main";
    try {
        Options options = Options::parse(argc, argv);
        if (options.isTestMode()) {
            return Test::runAllTests() ? 0 : 1;
        }
        Game game(options.getInputFile(), options.isConsoleMode(), options.getMaxIterations(),
                  options.getDelayMs(), options.isToroidal(), options.getThreadCount());
        game.run();
        return 0;
    } catch (const std::invalid_argument& e) {
        // Argument incorrect : on rappelle la syntaxe attendue
        std::cerr << "Error: " << e.what() << "\n" << Options::usage(programName);
        return 1;
    } catch (const std::exception& e) {
        // Intercepte toute autre erreur (fichier introuvable, format invalide) pour quitter proprement
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
