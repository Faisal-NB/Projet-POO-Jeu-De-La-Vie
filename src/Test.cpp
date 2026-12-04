// Implémente les tests unitaires automatisés validant les règles d'évolution sur plusieurs générations.
#include "Test.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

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

            std::unique_ptr<CellState> state;
            if (value == 1) {
                state = std::make_unique<AliveState>();
            } else if (value == 0) {
                state = std::make_unique<DeadState>();
            } else {
                throw std::invalid_argument("Invalid cell value in test (expected 0 or 1).");
            }

            grid->setCell(x, y, std::make_unique<Cell>(x, y, std::move(state), rule));
        }
    }

    return grid;
}

bool Test::testGrid(
    const std::string& initialData,
    const std::string& expectedData,
    int iterations
) {
    if (iterations < 0) {
        throw std::invalid_argument("Number of iterations cannot be negative.");
    }

    auto rule = std::make_shared<ConwayRule>();
    auto grid = parseGridFromString(initialData, rule);
    auto expected = parseGridFromString(expectedData, rule);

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

    return allPassed;
}