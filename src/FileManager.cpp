// Implémente le chargement de la grille initiale et la sauvegarde des itérations en mode console.
#include "FileManager.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

FileManager::FileManager(const std::string& inputPath)
    : inputPath(inputPath) {
    // Construit le nom du dossier de sortie "<nom_fichier>_out" exigé par l'énoncé
    std::filesystem::path p(inputPath);
    std::string folderName = p.stem().string() + "_out";
    if (p.has_parent_path()) {
        outputDir = (p.parent_path() / folderName).string();
    } else {
        outputDir = folderName;
    }
}

void FileManager::createOutputDirectory() const {
    // Crée le dossier uniquement lors de la sauvegarde (inutile en mode graphique)
    std::filesystem::create_directories(outputDir);
}

void FileManager::clearPreviousIterations() const {
    // Supprime uniquement les fichiers "iteration_<n>.txt" écrits par une exécution précédente,
    // pour que le dossier ne contienne que les résultats de l'exécution en cours
    namespace fs = std::filesystem;
    if (!fs::is_directory(outputDir)) {
        return;
    }
    for (const fs::directory_entry& entry : fs::directory_iterator(outputDir)) {
        std::string name = entry.path().filename().string();
        if (entry.is_regular_file() && name.rfind("iteration_", 0) == 0 && entry.path().extension() == ".txt") {
            fs::remove(entry.path());
        }
    }
}

std::unique_ptr<Grid> FileManager::loadGrid(std::shared_ptr<EvolutionRule> rule) const {
    if (!rule) {
        throw std::invalid_argument("Evolution rule cannot be null.");
    }

    std::ifstream file(inputPath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open input file: " + inputPath);
    }

    int rows = 0;
    int cols = 0;
    // Vérifie la validité de l'en-tête pour éviter une allocation incohérente
    if (!(file >> rows >> cols) || rows <= 0 || cols <= 0) {
        throw std::runtime_error("Invalid grid dimensions in file: " + inputPath);
    }

    auto grid = std::make_unique<Grid>(rows, cols);
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            grid->setCell(x, y, std::make_unique<Cell>(x, y, readCellState(file), rule));
        }
    }
    return grid;
}

std::unique_ptr<CellState> FileManager::readCellState(std::istream& input) const {
    int value = 0;
    if (!(input >> value)) {
        throw std::runtime_error("Incomplete or non-numeric grid data in file: " + inputPath);
    }
    try {
        // 0 = morte, 1 = vivante, 2 = obstacle mort, 3 = obstacle vivant (extension 2)
        return CellState::fromInt(value);
    } catch (const std::invalid_argument&) {
        // Rejette toute autre valeur pour garantir l'intégrité des données
        throw std::runtime_error("Invalid cell value " + std::to_string(value)
                                 + " in file (expected 0, 1, 2 or 3): " + inputPath);
    }
}

void FileManager::saveIteration(const Grid& grid, int iteration) const {
    createOutputDirectory();

    std::filesystem::path outPath =
        std::filesystem::path(outputDir) / ("iteration_" + std::to_string(iteration) + ".txt");
    std::ofstream file(outPath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot write output file: " + outPath.string());
    }

    // Écrit la grille au même format que le fichier d'entrée pour permettre la relecture
    int rows = grid.getRows();
    int cols = grid.getCols();
    file << rows << " " << cols << "\n";

    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            if (y > 0) {
                file << " ";
            }
            file << grid.getCell(x, y).toInt();
        }
        file << "\n";
    }
}

const std::string& FileManager::getOutputDir() const {
    return outputDir;
}