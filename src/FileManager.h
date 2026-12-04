// Déclare la classe FileManager chargée de la lecture et de l'écriture des fichiers de grille.
#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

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

public:
    explicit FileManager(const std::string& inputPath);

    std::unique_ptr<Grid> loadGrid(std::shared_ptr<EvolutionRule> rule) const;
    void saveIteration(const Grid& grid, int iteration) const;
    const std::string& getOutputDir() const;
};

#endif // FILE_MANAGER_H