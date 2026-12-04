// [Extension 3] Déclare la classe Pattern représentant une construction pré-programmée
// (planeur, canon, oscillateur...) pouvant être posée sur la grille pendant l'exécution.
#ifndef PATTERN_H
#define PATTERN_H

#include <string>
#include <vector>

class Pattern {
private:
    std::string name;
    // Chaque ligne décrit le motif : 'O' = cellule vivante, '.' = cellule morte
    std::vector<std::string> shape;
    int height;
    int width;

public:
    Pattern(const std::string& name, const std::vector<std::string>& shape);

    const std::string& getName() const;
    int getHeight() const;
    int getWidth() const;
    // dx = ligne, dy = colonne relatives au coin supérieur gauche du motif
    bool isAliveAt(int dx, int dy) const;

    // Bibliothèque de motifs classiques, associés aux touches 1 à 6 en mode graphique
    static const std::vector<Pattern>& library();
};

#endif // PATTERN_H
