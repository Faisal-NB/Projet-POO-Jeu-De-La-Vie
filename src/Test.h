// Déclare la classe Test chargée de vérifier l'évolution de la grille après t itérations.
#ifndef TEST_H
#define TEST_H

#include <memory>
#include <string>
#include <vector>
#include "EvolutionRule.h"
#include "Grid.h"

class Test {
private:
    // Construit une grille directement en mémoire sans passer par un fichier disque
    static std::unique_ptr<Grid> parseGridFromString(
        const std::string& data,
        std::shared_ptr<EvolutionRule> rule
    );
    // Génère le texte d'une grille aléatoire, reproductible grâce à la graine
    static std::string makeRandomGridData(int rows, int cols, unsigned int seed, bool withObstacles);
    static std::string makeEmptyGridData(int rows, int cols);
    static int countAlive(const Grid& grid, int fromRow = 0);
    static void runGenerations(Grid& grid, int iterations);
    // Affiche "[nom] : PASS/FAIL" et renvoie le résultat
    static bool report(const std::string& name, bool passed);
    // Vrai si Options::parse rejette ces arguments
    static bool argumentsRejected(const std::vector<std::string>& args);

    // Groupes de tests
    static bool testBaseRules();       // énoncé : bloc stable, oscillateur, planeur
    static bool testTorus();           // extension 1
    static bool testObstacles();       // extension 2
    static bool testPatterns();        // extension 3
    static bool testParallel();        // extension 4
    static bool benchmarkParallel();   // extension 4 : mesure indicative du gain
    static bool testFiles();           // lecture / écriture des fichiers et erreurs
    static bool testOptions();         // arguments de la ligne de commande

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

    // Exécute tous les groupes de tests et affiche le bilan
    static bool runAllTests();
};

#endif // TEST_H
