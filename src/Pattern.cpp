// [Extension 3] Implémente les motifs pré-programmés et leur bibliothèque.
#include "Pattern.h"
#include <algorithm>
#include <stdexcept>

Pattern::Pattern(const std::string& name, const std::vector<std::string>& shape)
    : name(name),
      shape(shape),
      height(static_cast<int>(shape.size())),
      width(0) {
    if (shape.empty()) {
        throw std::invalid_argument("Pattern shape cannot be empty.");
    }
    for (const std::string& line : shape) {
        width = std::max(width, static_cast<int>(line.size()));
    }
}

const std::string& Pattern::getName() const {
    return name;
}

int Pattern::getHeight() const {
    return height;
}

int Pattern::getWidth() const {
    return width;
}

bool Pattern::isAliveAt(int dx, int dy) const {
    if (dx < 0 || dx >= height || dy < 0) {
        return false;
    }
    const std::string& line = shape[dx];
    // Une ligne plus courte que la largeur est complétée par des cellules mortes
    return dy < static_cast<int>(line.size()) && line[dy] == 'O';
}

const std::vector<Pattern>& Pattern::library() {
    // Construit une seule fois (static local) puis réutilisé à chaque appel
    static const std::vector<Pattern> patterns = {
        Pattern("Planeur (glider)", {
            ".O.",
            "..O",
            "OOO",
        }),
        Pattern("Clignotant (blinker)", {
            "OOO",
        }),
        Pattern("Bloc (block)", {
            "OO",
            "OO",
        }),
        Pattern("Vaisseau leger (LWSS)", {
            ".O..O",
            "O....",
            "O...O",
            "OOOO.",
        }),
        Pattern("Pulsar", {
            "..OOO...OOO..",
            ".............",
            "O....O.O....O",
            "O....O.O....O",
            "O....O.O....O",
            "..OOO...OOO..",
            ".............",
            "..OOO...OOO..",
            "O....O.O....O",
            "O....O.O....O",
            "O....O.O....O",
            ".............",
            "..OOO...OOO..",
        }),
        Pattern("Canon a planeurs de Gosper", {
            "........................O...........",
            "......................O.O...........",
            "............OO......OO............OO",
            "...........O...O....OO............OO",
            "OO........O.....O...OO..............",
            "OO........O...O.OO....O.O...........",
            "..........O.....O.......O...........",
            "...........O...O....................",
            "............OO......................",
        }),
    };
    return patterns;
}
