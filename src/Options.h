// Déclare la classe Options chargée d'analyser et de valider les arguments de la ligne de commande.
#ifndef OPTIONS_H
#define OPTIONS_H

#include <string>

// Regroupe les paramètres de lancement : main reste minimal et les erreurs sont explicites
class Options {
private:
    bool testMode;
    std::string inputFile;
    bool consoleMode;
    int maxIterations;
    int delayMs;
    bool toroidal;            // [Extension 1]
    unsigned int threadCount; // [Extension 4] 0 = automatique (nombre de cœurs)

    Options();
    // Applique un argument ; i avance si l'option consomme une valeur (ex : --threads 4)
    void applyArgument(int argc, char* argv[], int& i);
    // Convertit un texte en entier strictement positif, avec un message clair sinon
    static int parsePositiveInt(const std::string& text, const std::string& name);
    static std::string requireValue(int argc, char* argv[], int& i, const std::string& option);

public:
    // Lance std::invalid_argument avec un message lisible si un argument est incorrect
    static Options parse(int argc, char* argv[]);
    static std::string usage(const std::string& programName);

    bool isTestMode() const;
    const std::string& getInputFile() const;
    bool isConsoleMode() const;
    int getMaxIterations() const;
    int getDelayMs() const;
    bool isToroidal() const;
    unsigned int getThreadCount() const;
};

#endif // OPTIONS_H
