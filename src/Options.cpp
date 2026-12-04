// Implémente l'analyse des arguments de la ligne de commande.
#include "Options.h"
#include <cctype>
#include <climits>
#include <stdexcept>

Options::Options()
    : testMode(false),
      consoleMode(false),
      maxIterations(100),
      delayMs(100),
      toroidal(false),
      threadCount(0) {}

Options Options::parse(int argc, char* argv[]) {
    if (argc < 2) {
        throw std::invalid_argument("Missing input file.");
    }
    Options options;
    std::string first = argv[1];
    if (first == "--test") {
        // Permet d'exécuter les tests unitaires sans lancer l'interface graphique
        options.testMode = true;
        return options;
    }
    options.inputFile = first;
    for (int i = 2; i < argc; ++i) {
        options.applyArgument(argc, argv, i);
    }
    return options;
}

void Options::applyArgument(int argc, char* argv[], int& i) {
    std::string arg = argv[i];
    if (arg == "--console" || arg == "--gui") {
        consoleMode = (arg == "--console");
    } else if (arg == "--torus") {
        toroidal = true;
    } else if (arg == "--threads") {
        threadCount = static_cast<unsigned int>(parsePositiveInt(requireValue(argc, argv, i, arg), arg));
    } else if (arg == "--delay") {
        delayMs = parsePositiveInt(requireValue(argc, argv, i, arg), arg);
    } else if (!arg.empty() && std::isdigit(static_cast<unsigned char>(arg[0]))) {
        maxIterations = parsePositiveInt(arg, "max_iterations");
    } else {
        throw std::invalid_argument("Unknown argument '" + arg + "'.");
    }
}

std::string Options::requireValue(int argc, char* argv[], int& i, const std::string& option) {
    if (i + 1 >= argc) {
        throw std::invalid_argument(option + " expects a value.");
    }
    return argv[++i];
}

int Options::parsePositiveInt(const std::string& text, const std::string& name) {
    std::size_t parsed = 0;
    long long value = 0;
    try {
        value = std::stoll(text, &parsed);
    } catch (const std::exception&) {
        parsed = 0;
    }
    // Refuse les textes partiellement numériques ("12abc"), les valeurs <= 0 et les débordements
    if (parsed != text.size() || value <= 0 || value > INT_MAX) {
        throw std::invalid_argument(name + " must be a strictly positive integer (got '" + text + "').");
    }
    return static_cast<int>(value);
}

std::string Options::usage(const std::string& programName) {
    return "Usage:\n"
           "  " + programName + " --test\n"
           "  " + programName + " <input_file> [--console | --gui] [max_iterations]\n"
           "      [--torus] [--threads N] [--delay MS]\n";
}

bool Options::isTestMode() const {
    return testMode;
}

const std::string& Options::getInputFile() const {
    return inputFile;
}

bool Options::isConsoleMode() const {
    return consoleMode;
}

int Options::getMaxIterations() const {
    return maxIterations;
}

int Options::getDelayMs() const {
    return delayMs;
}

bool Options::isToroidal() const {
    return toroidal;
}

unsigned int Options::getThreadCount() const {
    return threadCount;
}
