// Déclare la classe FileManager chargée de la lecture et de l'écriture des fichiers de grille.
#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <istream>
#include <memory>
#include <string>
#include "EvolutionRule.h"
#include "Grid.h"

// Isole la gestion des fichiers de la logique métier (responsabilité unique)
class FileManager {
private:
    std::string inputPath;
    std::string outputDir;

    void createOutputDirectory() const;
    // Lit la valeur suivante du flux et la convertit en état (0, 1, 2 ou 3)
    std::unique_ptr<CellState> readCellState(std::istream& input) const;

public:
    explicit FileManager(const std::string& inputPath);

    std::unique_ptr<Grid> loadGrid(std::shared_ptr<EvolutionRule> rule) const;
    void saveIteration(const Grid& grid, int iteration) const;
    // Efface les anciens fichiers iteration_<n>.txt du dossier de sortie (début du mode console)
    void clearPreviousIterations() const;
    const std::string& getOutputDir() const;
};

#endif // FILE_MANAGER_H