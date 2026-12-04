// Implémente les tests unitaires automatisés : règles de base, extensions, fichiers et arguments.
#include "Test.h"
#include "FileManager.h"
#include "Options.h"
#include "Pattern.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>

// ===================== Outils =====================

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
            grid->setCell(x, y, std::make_unique<Cell>(x, y, CellState::fromInt(value), rule));
        }
    }
    return grid;
}

std::string Test::makeRandomGridData(int rows, int cols, unsigned int seed, bool withObstacles) {
    std::mt19937 generator(seed);
    std::uniform_int_distribution<int> percent(0, 99);
    std::ostringstream out;
    out << rows << " " << cols << "\n";
    for (int i = 0; i < rows * cols; ++i) {
        int p = percent(generator);
        // 2 % d'obstacles morts, 2 % d'obstacles vivants, environ 31 % de cellules vivantes
        int value = withObstacles && p < 2 ? 2 : withObstacles && p < 4 ? 3 : p < 35 ? 1 : 0;
        out << value << ((i + 1) % cols == 0 ? "\n" : " ");
    }
    return out.str();
}

std::string Test::makeEmptyGridData(int rows, int cols) {
    std::ostringstream out;
    out << rows << " " << cols << "\n";
    for (int i = 0; i < rows * cols; ++i) {
        out << "0 ";
    }
    return out.str();
}

int Test::countAlive(const Grid& grid, int fromRow) {
    int alive = 0;
    for (int x = fromRow; x < grid.getRows(); ++x) {
        for (int y = 0; y < grid.getCols(); ++y) {
            alive += grid.getCell(x, y).isAlive() ? 1 : 0;
        }
    }
    return alive;
}

void Test::runGenerations(Grid& grid, int iterations) {
    for (int t = 0; t < iterations; ++t) {
        grid.computeNextGeneration();
        grid.applyNextGeneration();
    }
}

bool Test::report(const std::string& name, bool passed) {
    std::cout << "[" << name << "] : " << (passed ? "PASS" : "FAIL") << "\n";
    return passed;
}

bool Test::argumentsRejected(const std::vector<std::string>& args) {
    std::vector<std::string> copy = args;
    std::vector<char*> argv;
    for (std::string& arg : copy) {
        argv.push_back(arg.data());
    }
    try {
        Options::parse(static_cast<int>(argv.size()), argv.data());
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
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
    runGenerations(*grid, iterations);
    return grid->equals(*expected);
}

bool Test::runAllTests() {
    // Chaque groupe est exécuté même si un précédent échoue, pour un bilan complet
    bool results[] = {testBaseRules(), testTorus(), testObstacles(), testPatterns(),
                      testParallel(), benchmarkParallel(), testFiles(), testOptions()};
    bool allPassed = true;
    for (bool result : results) {
        allPassed = allPassed && result;
    }
    std::cout << (allPassed ? "=> TOUS LES TESTS PASSENT" : "=> CERTAINS TESTS ECHOUENT") << "\n";
    return allPassed;
}

// ===================== Fonctionnement de base (énoncé) =====================

bool Test::testBaseRules() {
    // Test 1 : motif stable (bloc 2x2) qui ne doit jamais changer
    const std::string block = "4 4\n0 0 0 0\n0 1 1 0\n0 1 1 0\n0 0 0 0\n";
    bool ok = report("Test 1 - Still life block (t=5)", testGrid(block, block, 5));

    // Test 2 : oscillateur de période 2 (clignotant) vérifié à t=1
    const std::string blinkerHorizontal = "5 5\n0 0 0 0 0\n0 0 0 0 0\n0 1 1 1 0\n0 0 0 0 0\n0 0 0 0 0\n";
    const std::string blinkerVertical = "5 5\n0 0 0 0 0\n0 0 1 0 0\n0 0 1 0 0\n0 0 1 0 0\n0 0 0 0 0\n";
    ok &= report("Test 2 - Blinker oscillator (t=1)", testGrid(blinkerHorizontal, blinkerVertical, 1));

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
    ok &= report("Test 3 - Glider translation (t=4)", testGrid(gliderInit, gliderT4, 4));
    return ok;
}

// ===================== Extension 1 : grille torique =====================

bool Test::testTorus() {
    // Clignotant collé au bord gauche : en mode torique il réapparaît en colonne N-1
    const std::string blinkerOnEdge = "5 5\n0 0 0 0 0\n1 0 0 0 0\n1 0 0 0 0\n1 0 0 0 0\n0 0 0 0 0\n";
    const std::string blinkerTorus = "5 5\n0 0 0 0 0\n0 0 0 0 0\n1 1 0 0 1\n0 0 0 0 0\n0 0 0 0 0\n";
    const std::string blinkerFinite = "5 5\n0 0 0 0 0\n0 0 0 0 0\n1 1 0 0 0\n0 0 0 0 0\n0 0 0 0 0\n";
    bool ok = report("Test 4 - Torus: blinker wraps to column N-1 (t=1)",
                     testGrid(blinkerOnEdge, blinkerTorus, 1, true));
    ok &= report("Test 5 - Finite grid unchanged without --torus (t=1)",
                 testGrid(blinkerOnEdge, blinkerFinite, 1, false));

    // Un planeur sur un tore 6x6 traverse les bords et revient à sa position après 4*6 = 24 itérations
    const std::string glider = "6 6\n0 1 0 0 0 0\n0 0 1 0 0 0\n1 1 1 0 0 0\n0 0 0 0 0 0\n0 0 0 0 0 0\n0 0 0 0 0 0\n";
    ok &= report("Test 6 - Torus: glider returns to start (t=24)", testGrid(glider, glider, 24, true));
    return ok;
}

// ===================== Extension 2 : cellules obstacles =====================

bool Test::testObstacles() {
    // Un obstacle mort (2) entouré de 3 vivantes ne naît pas ; les autres cellules évoluent normalement
    const std::string deadObstacle = "3 3\n0 1 0\n1 2 1\n0 0 0\n";
    const std::string deadObstacleT1 = "3 3\n0 1 0\n0 2 0\n0 0 0\n";
    bool ok = report("Test 7 - Dead obstacle never comes alive (t=1)", testGrid(deadObstacle, deadObstacleT1, 1));

    // Un obstacle vivant (3) compte comme voisin vivant : la cellule (2,2) survit avec 2 voisines
    const std::string aliveObstacle = "5 5\n0 0 0 0 0\n0 0 0 0 0\n0 3 1 1 0\n0 0 0 0 0\n0 0 0 0 0\n";
    const std::string aliveObstacleT1 = "5 5\n0 0 0 0 0\n0 0 1 0 0\n0 3 1 0 0\n0 0 1 0 0\n0 0 0 0 0\n";
    ok &= report("Test 8 - Alive obstacle survives and counts as neighbor (t=1)",
                 testGrid(aliveObstacle, aliveObstacleT1, 1));

    // Un obstacle vivant isolé (qui mourrait de solitude s'il était normal) ne meurt jamais
    const std::string lonelyObstacle = "3 3\n0 0 0\n0 3 0\n0 0 0\n";
    ok &= report("Test 9 - Isolated alive obstacle never dies (t=10)", testGrid(lonelyObstacle, lonelyObstacle, 10));
    return ok;
}

// ===================== Extension 3 : motifs pré-programmés =====================

bool Test::testPatterns() {
    auto rule = std::make_shared<ConwayRule>();
    const std::vector<Pattern>& patterns = Pattern::library();

    auto grid = parseGridFromString(makeEmptyGridData(6, 6), rule);
    grid->placePattern(patterns[0], 2, 2);  // planeur centré en (2, 2)
    auto expected = parseGridFromString(
        "6 6\n0 0 0 0 0 0\n0 0 1 0 0 0\n0 0 0 1 0 0\n0 1 1 1 0 0\n0 0 0 0 0 0\n0 0 0 0 0 0\n", rule);
    bool ok = report("Test 10 - Pattern: glider placed at cursor", grid->equals(*expected));

    // Un motif posé sur un obstacle ne l'écrase pas
    grid = parseGridFromString(makeEmptyGridData(6, 6), rule);
    grid->setCellState(3, 2, std::make_unique<ObstacleState>(false));
    grid->placePattern(patterns[0], 2, 2);
    ok &= report("Test 11 - Pattern does not overwrite obstacles",
                 grid->getCell(3, 2).isObstacle() && !grid->getCell(3, 2).isAlive() && grid->getCell(3, 1).isAlive());

    // Sur un tore, un bloc posé dans un coin déborde sur les 4 coins
    grid = parseGridFromString(makeEmptyGridData(4, 4), rule);
    grid->setToroidal(true);
    grid->placePattern(patterns[2], 0, 0);
    expected = parseGridFromString("4 4\n1 0 0 1\n0 0 0 0\n0 0 0 0\n1 0 0 1\n", rule);
    ok &= report("Test 12 - Pattern wraps around a torus", grid->equals(*expected));

    // Le canon de Gosper (36 cellules) émet des planeurs qui s'éloignent vers le bas de la grille
    grid = parseGridFromString(makeEmptyGridData(80, 100), rule);
    grid->placePattern(patterns[5], 10, 25);
    int initialPopulation = countAlive(*grid);
    runGenerations(*grid, 120);
    ok &= report("Test 13 - Gosper gun emits gliders (t=120)", initialPopulation == 36 && countAlive(*grid, 25) >= 10);
    return ok;
}

// ===================== Extension 4 : parallélisation =====================

bool Test::testParallel() {
    // Le résultat doit être strictement identique en séquentiel et en parallèle, tore ou non
    auto rule = std::make_shared<ConwayRule>();
    std::string data = makeRandomGridData(123, 171, 42, true);
    bool identical = true;
    for (bool torus : {false, true}) {
        auto reference = parseGridFromString(data, rule);
        reference->setToroidal(torus);
        runGenerations(*reference, 60);
        for (unsigned int threads : {2u, 3u, 7u, 16u}) {
            auto parallel = parseGridFromString(data, rule);
            parallel->setToroidal(torus);
            parallel->setThreadCount(threads);
            runGenerations(*parallel, 60);
            identical = identical && parallel->equals(*reference);
        }
    }
    bool ok = report("Test 14 - Parallel result == sequential (2/3/7/16 threads, t=60)", identical);
    const std::string glider = "6 6\n0 1 0 0 0 0\n0 0 1 0 0 0\n1 1 1 0 0 0\n0 0 0 0 0 0\n0 0 0 0 0 0\n0 0 0 0 0 0\n";
    ok &= report("Test 15 - Parallel glider on torus (8 threads, t=24)", testGrid(glider, glider, 24, true, 8));
    return ok;
}

bool Test::benchmarkParallel() {
    auto rule = std::make_shared<ConwayRule>();
    std::string data = makeRandomGridData(600, 600, 7, false);
    auto sequential = parseGridFromString(data, rule);
    auto parallel = parseGridFromString(data, rule);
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
              << static_cast<int>(parMs) << " ms | acceleration x" << (parMs > 0 ? seqMs / parMs : 0.0) << "\n";
    return report("Test 16 - Benchmark grids identical", sequential->equals(*parallel));
}

// ===================== Fichiers et robustesse =====================

bool Test::testFiles() {
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "game_of_life_tests";
    fs::create_directories(dir);
    fs::path input = dir / "grid.txt";
    std::ofstream(input) << "3 4\n0 1 2 3\n1 1 0 0\n0 0 0 1\n";

    // Chargement : 0/1/2/3 sont reconnus, puis l'export relu donne exactement la même grille
    auto rule = std::make_shared<ConwayRule>();
    FileManager manager(input.string());
    auto grid = manager.loadGrid(rule);
    manager.saveIteration(*grid, 0);
    fs::path saved = fs::path(manager.getOutputDir()) / "iteration_0.txt";
    auto reloaded = FileManager(saved.string()).loadGrid(rule);
    bool ok = report("Test 17 - File load/save round trip with obstacles",
                     grid->getCell(0, 3).isObstacle() && grid->getCell(0, 3).isAlive()
                         && manager.getOutputDir() == (dir / "grid_out").string() && grid->equals(*reloaded));

    // Nettoyage du dossier de sortie : anciennes itérations supprimées, autres fichiers conservés
    fs::path oldIteration = fs::path(manager.getOutputDir()) / "iteration_99.txt";
    fs::path userFile = fs::path(manager.getOutputDir()) / "notes.txt";
    std::ofstream(oldIteration) << "old";
    std::ofstream(userFile) << "keep";
    manager.clearPreviousIterations();
    ok &= report("Test 18 - Output folder cleanup keeps only non-iteration files",
                 !fs::exists(oldIteration) && !fs::exists(saved) && fs::exists(userFile));

    // Fichiers invalides : valeur inconnue, données manquantes, dimensions nulles, fichier absent
    bool allRejected = true;
    for (const char* content : {"2 2\n0 7\n1 1\n", "2 2\n0 1\n1\n", "0 3\n", "2 2\n0 a\n1 1\n"}) {
        std::ofstream(input) << content;
        try {
            FileManager(input.string()).loadGrid(rule);
            allRejected = false;
        } catch (const std::runtime_error&) {
        }
    }
    try {
        FileManager((dir / "missing.txt").string()).loadGrid(rule);
        allRejected = false;
    } catch (const std::runtime_error&) {
    }
    fs::remove_all(dir);
    ok &= report("Test 19 - Invalid or missing files are rejected", allRejected);
    return ok;
}

bool Test::testOptions() {
    bool rejected = argumentsRejected({"prog"}) && argumentsRejected({"prog", "g.txt", "abc"})
        && argumentsRejected({"prog", "g.txt", "--treads", "4"}) && argumentsRejected({"prog", "g.txt", "-5"})
        && argumentsRejected({"prog", "g.txt", "0"}) && argumentsRejected({"prog", "g.txt", "12abc"})
        && argumentsRejected({"prog", "g.txt", "99999999999"}) && argumentsRejected({"prog", "g.txt", "--threads"})
        && argumentsRejected({"prog", "g.txt", "--threads", "0"}) && argumentsRejected({"prog", "g.txt", "--delay", "x"});
    bool ok = report("Test 20 - Invalid command-line arguments are rejected", rejected);

    std::vector<std::string> args = {"prog", "g.txt", "--console", "25", "--torus", "--threads", "4", "--delay", "50"};
    std::vector<char*> argv;
    for (std::string& arg : args) {
        argv.push_back(arg.data());
    }
    Options options = Options::parse(static_cast<int>(argv.size()), argv.data());
    ok &= report("Test 21 - Valid command-line arguments are parsed",
                 options.getInputFile() == "g.txt" && options.isConsoleMode() && options.getMaxIterations() == 25
                     && options.isToroidal() && options.getThreadCount() == 4 && options.getDelayMs() == 50);
    return ok;
}
