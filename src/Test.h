// Déclare la classe Test chargée de vérifier l'évolution de la grille après t itérations.
#ifndef TEST_H
#define TEST_H

#include <memory>
#include <string>
#include "EvolutionRule.h"
#include "Grid.h"

class Test {
private:
    // Construit une grille directement en mémoire sans passer par un fichier disque
    static std::unique_ptr<Grid> parseGridFromString(
        const std::string& data,
        std::shared_ptr<EvolutionRule> rule
    );

public:
    // Vérifie qu'une grille initiale atteint exactement l'état attendu après t itérations
    // toroidal et threadCount permettent de tester les extensions 1 et 4 avec le même scénario
    static bool testGrid(
        const std::string& initialData,
        const std::string& expectedData,
        int iterations,
        bool toroidal = false,
        unsigned int threadCount = 1
    );

    // Exécute les scénarios de référence (bloc stable, oscillateur, planeur)
    // puis les tests des extensions
    static bool runAllTests();

    // Tests des extensions : grille torique, obstacles, motifs, parallélisation
    static bool runExtensionTests();
};

#endif // TEST_H