// Implémente les tests unitaires automatisés validant les règles d'évolution sur plusieurs générations.
#include "Test.h"
#include "Pattern.h"
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

std::unique_ptr<Grid> Test::parseGridFromString(
    const std::string& data,
    std::shared_ptr<EvolutionRule> rule
) {
    std::istringstream stream(data);
    int rows = 0;
    int cols = 0;
    if (!(stream >> rows >> cols) || rows <= 0 || cols <= 0) {
        throw std::invalid_argument("Invalid grid dimensions in test data.");
    }

    auto grid = std::make_unique<Grid>(rows, cols);
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            int value = 0;
            if (!(stream >> value)) {
                throw std::invalid_argument("Incomplete grid data in test.");
            }

            // Même convention que les fichiers : 0, 1, 2 (obstacle mort) ou 3 (obstacle vivant)
            std::unique_ptr<CellState> state = CellState::fromInt(value);

            grid->setCell(x, y, std::make_unique<Cell>(x, y, std::move(state), rule));
        }
    }

    return grid;
}

bool Test::testGrid(
    const std::string& initialData,
    const std::string& expectedData,
    int iterations,
    bool toroidal,
    unsigned int threadCount
) {
    if (iterations < 0) {
        throw std::invalid_argument("Number of iterations cannot be negative.");
    }

    auto rule = std::make_shared<ConwayRule>();
    auto grid = parseGridFromString(initialData, rule);
    auto expected = parseGridFromString(expectedData, rule);
    grid->setToroidal(toroidal);
    grid->setThreadCount(threadCount);

    for (int t = 0; t < iterations; ++t) {
        grid->computeNextGeneration();
        grid->applyNextGeneration();
    }

    return grid->equals(*expected);
}

bool Test::runAllTests() {
    bool allPassed = true;

    // Test 1 : motif stable (bloc 2x2) qui ne doit jamais changer
    const std::string block =
        "4 4\n"
        "0 0 0 0\n"
        "0 1 1 0\n"
        "0 1 1 0\n"
        "0 0 0 0\n";
    bool test1 = testGrid(block, block, 5);
    std::cout << "[Test 1 - Still life block (t=5)] : " << (test1 ? "PASS" : "FAIL") << "\n";
    allPassed = allPassed && test1;

    // Test 2 : oscillateur de période 2 (clignotant) vérifié à t=1
    const std::string blinkerHorizontal =
        "5 5\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n"
        "0 1 1 1 0\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n";
    const std::string blinkerVertical =
        "5 5\n"
        "0 0 0 0 0\n"
        "0 0 1 0 0\n"
        "0 0 1 0 0\n"
        "0 0 1 0 0\n"
        "0 0 0 0 0\n";
    bool test2 = testGrid(blinkerHorizontal, blinkerVertical, 1);
    std::cout << "[Test 2 - Blinker oscillator (t=1)] : " << (test2 ? "PASS" : "FAIL") << "\n";
    allPassed = allPassed && test2;

    // Test 3 : planeur de l'énoncé qui se décale d'une case en diagonale après 4 itérations
    const std::string gliderInit =
        "5 10\n"
        "0 0 1 0 0 0 0 0 0 0\n"
        "0 0 0 1 0 0 0 0 0 0\n"
        "0 1 1 1 0 0 0 0 0 0\n"
        "0 0 0 0 0 0 0 0 0 0\n"
        "0 0 0 0 0 0 0 0 0 0\n";
    const std::string gliderT4 =
        "5 10\n"
        "0 0 0 0 0 0 0 0 0 0\n"
        "0 0 0 1 0 0 0 0 0 0\n"
        "0 0 0 0 1 0 0 0 0 0\n"
        "0 0 1 1 1 0 0 0 0 0\n"
        "0 0 0 0 0 0 0 0 0 0\n";
    bool test3 = testGrid(gliderInit, gliderT4, 4);
    std::cout << "[Test 3 - Glider translation (t=4)] : " << (test3 ? "PASS" : "FAIL") << "\n";
    allPassed = allPassed && test3;

    // Les extensions ne doivent pas altérer le fonctionnement de base : tests 1 à 3 d'abord
    bool extensions = runExtensionTests();
    allPassed = allPassed && extensions;

    std::cout << (allPassed ? "=> TOUS LES TESTS PASSENT" : "=> CERTAINS TESTS ECHOUENT") << "\n";
    return allPassed;
}

namespace {

// Construit le texte d'une grille aléatoire (reproductible grâce à la graine) pour les tests parallèles
std::string makeRandomGridData(int rows, int cols, unsigned int seed, bool withObstacles) {
    std::mt19937 generator(seed);
    std::uniform_int_distribution<int> percent(0, 99);
    std::ostringstream out;
    out << rows << " " << cols << "\n";
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            int p = percent(generator);
            int value = 0;
            if (withObstacles && p < 2) {
                value = 2;  // obstacle mort
            } else if (withObstacles && p < 4) {
                value = 3;  // obstacle vivant
            } else if (p < 35) {
                value = 1;
            }
            out << value << (y + 1 < cols ? " " : "\n");
        }
    }
    return out.str();
}

std::string makeEmptyGridData(int rows, int cols) {
    std::ostringstream out;
    out << rows << " " << cols << "\n";
    for (int i = 0; i < rows * cols; ++i) {
        out << "0 ";
    }
    return out.str();
}

int countAlive(const Grid& grid, int fromRow = 0) {
    int alive = 0;
    for (int x = fromRow; x < grid.getRows(); ++x) {
        for (int y = 0; y < grid.getCols(); ++y) {
            if (grid.getCell(x, y).isAlive()) {
                ++alive;
            }
        }
    }
    return alive;
}

void runGenerations(Grid& grid, int iterations) {
    for (int t = 0; t < iterations; ++t) {
        grid.computeNextGeneration();
        grid.applyNextGeneration();
    }
}

bool report(const std::string& name, bool passed) {
    std::cout << "[" << name << "] : " << (passed ? "PASS" : "FAIL") << "\n";
    return passed;
}

}  // namespace

bool Test::runExtensionTests() {
    bool allPassed = true;
    auto rule = std::make_shared<ConwayRule>();

    // ===== Extension 1 : grille torique =====
    // Clignotant collé au bord gauche : en mode torique il réapparaît en colonne N-1
    const std::string blinkerOnEdge =
        "5 5\n"
        "0 0 0 0 0\n"
        "1 0 0 0 0\n"
        "1 0 0 0 0\n"
        "1 0 0 0 0\n"
        "0 0 0 0 0\n";
    const std::string blinkerTorus =
        "5 5\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n"
        "1 1 0 0 1\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n";
    const std::string blinkerFinite =
        "5 5\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n"
        "1 1 0 0 0\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n";
    allPassed &= report("Test 4 - Torus: blinker wraps to column N-1 (t=1)",
                        testGrid(blinkerOnEdge, blinkerTorus, 1, true));
    allPassed &= report("Test 5 - Finite grid unchanged without --torus (t=1)",
                        testGrid(blinkerOnEdge, blinkerFinite, 1, false));

    // Un planeur sur un tore 6x6 traverse les bords et revient à sa position après 4*6 = 24 itérations
    const std::string gliderTorus =
        "6 6\n"
        "0 1 0 0 0 0\n"
        "0 0 1 0 0 0\n"
        "1 1 1 0 0 0\n"
        "0 0 0 0 0 0\n"
        "0 0 0 0 0 0\n"
        "0 0 0 0 0 0\n";
    allPassed &= report("Test 6 - Torus: glider returns to start (t=24)",
                        testGrid(gliderTorus, gliderTorus, 24, true));

    // ===== Extension 2 : cellules obstacles =====
    // Un obstacle mort (2) entouré de 3 vivantes ne naît pas ; les autres cellules évoluent normalement
    const std::string deadObstacle =
        "3 3\n"
        "0 1 0\n"
        "1 2 1\n"
        "0 0 0\n";
    const std::string deadObstacleT1 =
        "3 3\n"
        "0 1 0\n"
        "0 2 0\n"
        "0 0 0\n";
    allPassed &= report("Test 7 - Dead obstacle never comes alive (t=1)",
                        testGrid(deadObstacle, deadObstacleT1, 1));

    // Un obstacle vivant (3) isolé ne meurt jamais, et il compte comme voisin vivant
    const std::string aliveObstacle =
        "5 5\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n"
        "0 3 1 1 0\n"
        "0 0 0 0 0\n"
        "0 0 0 0 0\n";
    const std::string aliveObstacleT1 =
        "5 5\n"
        "0 0 0 0 0\n"
        "0 0 1 0 0\n"
        "0 3 1 0 0\n"
        "0 0 1 0 0\n"
        "0 0 0 0 0\n";
    allPassed &= report("Test 8 - Alive obstacle survives and counts as neighbor (t=1)",
                        testGrid(aliveObstacle, aliveObstacleT1, 1));

    const std::string lonelyObstacle =
        "3 3\n"
        "0 0 0\n"
        "0 3 0\n"
        "0 0 0\n";
    allPassed &= report("Test 9 - Isolated alive obstacle never dies (t=10)",
                        testGrid(lonelyObstacle, lonelyObstacle, 10));

    // ===== Extension 3 : motifs pré-programmés =====
    const std::vector<Pattern>& patterns = Pattern::library();
    {
        auto grid = parseGridFromString(makeEmptyGridData(6, 6), rule);
        grid->placePattern(patterns[0], 2, 2);  // planeur centré en (2, 2)
        auto expected = parseGridFromString(
            "6 6\n"
            "0 0 0 0 0 0\n"
            "0 0 1 0 0 0\n"
            "0 0 0 1 0 0\n"
            "0 1 1 1 0 0\n"
            "0 0 0 0 0 0\n"
            "0 0 0 0 0 0\n", rule);
        allPassed &= report("Test 10 - Pattern: glider placed at cursor", grid->equals(*expected));
    }
    {
        // Un motif posé sur un obstacle ne l'écrase pas
        auto grid = parseGridFromString(makeEmptyGridData(6, 6), rule);
        grid->setCellState(3, 2, std::make_unique<ObstacleState>(false));
        grid->placePattern(patterns[0], 2, 2);
        allPassed &= report("Test 11 - Pattern does not overwrite obstacles",
                            grid->getCell(3, 2).isObstacle() && !grid->getCell(3, 2).isAlive()
                                && grid->getCell(3, 1).isAlive() && grid->getCell(3, 3).isAlive());
    }
    {
        // Sur un tore, un bloc posé dans un coin déborde sur les 4 coins
        auto grid = parseGridFromString(makeEmptyGridData(4, 4), rule);
        grid->setToroidal(true);
        grid->placePattern(patterns[2], 0, 0);
        auto expected = parseGridFromString(
            "4 4\n"
            "1 0 0 1\n"
            "0 0 0 0\n"
            "0 0 0 0\n"
            "1 0 0 1\n", rule);
        allPassed &= report("Test 12 - Pattern wraps around a torus", grid->equals(*expected));
    }
    {
        // Le canon de Gosper doit émettre des planeurs qui s'éloignent vers le bas de la grille
        auto grid = parseGridFromString(makeEmptyGridData(80, 100), rule);
        grid->placePattern(patterns[5], 10, 25);
        int initialPopulation = countAlive(*grid);
        runGenerations(*grid, 120);
        int farCells = countAlive(*grid, 25);
        allPassed &= report("Test 13 - Gosper gun emits gliders (t=120)",
                            initialPopulation == 36 && farCells >= 10);
    }

    // ===== Extension 4 : parallélisation =====
    // Le résultat doit être strictement identique en séquentiel et en parallèle
    {
        bool identical = true;
        const unsigned int threadCounts[] = {2, 3, 7, 16};
        for (bool torus : {false, true}) {
            std::string data = makeRandomGridData(123, 171, 42, true);
            auto reference = parseGridFromString(data, rule);
            reference->setToroidal(torus);
            reference->setThreadCount(1);
            runGenerations(*reference, 60);
            for (unsigned int threads : threadCounts) {
                auto parallel = parseGridFromString(data, rule);
                parallel->setToroidal(torus);
                parallel->setThreadCount(threads);
                runGenerations(*parallel, 60);
                identical = identical && parallel->equals(*reference);
            }
        }
        allPassed &= report("Test 14 - Parallel result == sequential (2/3/7/16 threads, t=60)",
                            identical);
    }
    allPassed &= report("Test 15 - Parallel glider on torus (8 threads, t=24)",
                        testGrid(gliderTorus, gliderTorus, 24, true, 8));

    // Mesure indicative du gain de performance (non bloquante)
    {
        std::string data = makeRandomGridData(600, 600, 7, false);
        auto sequential = parseGridFromString(data, rule);
        auto parallel = parseGridFromString(data, rule);
        sequential->setThreadCount(1);
        parallel->setThreadCount(0);  // nombre de cœurs de la machine

        auto t0 = std::chrono::steady_clock::now();
        runGenerations(*sequential, 20);
        auto t1 = std::chrono::steady_clock::now();
        runGenerations(*parallel, 20);
        auto t2 = std::chrono::steady_clock::now();

        double seqMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double parMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
        std::cout << "[Info - 600x600, 20 generations] sequentiel : " << static_cast<int>(seqMs)
                  << " ms | parallele (" << parallel->getThreadCount() << " threads) : "
                  << static_cast<int>(parMs) << " ms | acceleration x"
                  << (parMs > 0 ? seqMs / parMs : 0.0) << "\n";
        allPassed &= report("Test 16 - Benchmark grids identical", sequential->equals(*parallel));
    }

    return allPassed;
}