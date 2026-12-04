# Jeu de la vie — Projet POO (C++ / SFML)

Implémentation orientée objet de l'automate cellulaire de John Conway, avec un mode **console** (export des itérations dans des fichiers) et un mode **graphique** (SFML 3), ainsi que les quatre **extensions bonus** de l'énoncé : grille torique, cellules obstacles, motifs pré-programmés au clavier et calcul parallèle.

---

## 1. Guide utilisateur

### Compiler

Prérequis : un compilateur C++17 et **SFML 3**.

| Système | Installation de SFML | Compilation |
|---|---|---|
| Windows (MSYS2 UCRT64) | `pacman -S mingw-w64-ucrt-x86_64-sfml` | `g++ -std=c++17 -O2 src/*.cpp -o src/main.exe -lsfml-graphics -lsfml-window -lsfml-system` |
| macOS (Homebrew) | `brew install sfml` | `make` (utilise `clang++`) |
| Linux | paquet `libsfml-dev` (version 3) | `make` ou la commande g++ ci-dessus |

`make test` compile puis lance les tests unitaires.

### Lancer

```
main <fichier_grille> [--console | --gui] [max_iterations] [--torus] [--threads N] [--delay MS]
main --test
```

| Option | Rôle | Défaut |
|---|---|---|
| `--gui` | fenêtre graphique SFML | ✔ |
| `--console` | écrit chaque itération dans `<fichier>_out/iteration_<t>.txt` | |
| `max_iterations` | nombre maximal d'itérations | 100 |
| `--torus` | grille torique (extension 1) | désactivé |
| `--threads N` | nombre de threads du calcul (extension 4) | nombre de cœurs |
| `--delay MS` | délai initial entre deux itérations en mode graphique | 100 ms |
| `--test` | exécute les tests unitaires | |

L'exécution s'arrête quand l'automate n'évolue plus **ou** quand `max_iterations` est atteint. En mode graphique, la simulation démarre dès l'ouverture de la fenêtre puis se met en pause dans ces deux cas (Espace pour continuer).

Exemples :

```
./src/main.exe grille.txt --gui
./src/main.exe grille.txt --console 25
./src/main.exe grille_obstacles.txt --gui --torus --threads 4
```

### Format du fichier de grille

La première ligne donne le nombre de **lignes** puis de **colonnes**, suivie de la matrice des cellules :

```
5 10
0 0 1 0 0 0 0 0 0 0
0 0 0 1 0 0 0 0 0 0
0 1 1 1 0 0 0 0 0 0
0 0 0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0 0 0
```

| Valeur | Cellule |
|---|---|
| `0` | morte |
| `1` | vivante |
| `2` | obstacle mort (extension 2) |
| `3` | obstacle vivant (extension 2) |

Les fichiers produits en mode console utilisent exactement le même format et peuvent donc être relus par le programme. Au début de chaque exécution en mode console, les anciens fichiers `iteration_<n>.txt` du dossier `_out` sont effacés (les autres fichiers sont conservés), pour qu'il ne contienne que les résultats de l'exécution en cours.

### Commandes clavier (mode graphique)

| Touche | Action |
|---|---|
| Espace | pause / reprise |
| ↑ / ↓ | accélérer / ralentir (pas de 20 ms, entre 10 et 2000 ms) |
| T | activer / désactiver la grille torique |
| 1 … 6 | poser sous la souris : planeur, clignotant, bloc, vaisseau léger (LWSS), pulsar, canon à planeurs de Gosper |
| O / Maj + O | poser un obstacle mort / vivant sous la souris |

Couleurs : blanc = vivante, noir = morte, rouge = obstacle vivant, bleu = obstacle mort. La barre de titre indique l'itération, l'état du tore et le nombre de threads. Si la grille s'était figée, poser un motif ou un obstacle relance la simulation.

### Messages d'erreur

Le programme s'arrête proprement (code de retour 1) avec un message explicite si : le fichier est introuvable, les dimensions sont invalides, une valeur n'est pas 0/1/2/3, des données manquent, ou un argument est inconnu ou mal formé (`--threads abc`, `-5`…). La syntaxe attendue est alors rappelée.

---

## 2. Guide développeur

### Architecture en couches

| Couche | Classes | Rôle |
|---|---|---|
| Données (I/O) | `FileManager` | lecture du fichier d'entrée, écriture des itérations |
| Métier | `Game`, `Grid`, `Cell`, `CellState` (+ `AliveState`, `DeadState`, `ObstacleState`), `EvolutionRule` (+ `ConwayRule`), `Pattern` | règles et déroulement de la simulation, sans aucune dépendance à SFML |
| Présentation | `View` (abstraite) + `SFMLView`, `ConsoleView` ; `Options` (ligne de commande) | affichage et interactions |
| Tests | `Test` | tests unitaires (`--test`) |

Les diagrammes UML (classes, activité, séquence) sont dans [`diagrams/`](diagrams/) et s'ouvrent avec [draw.io](https://app.diagrams.net).

### Choix de conception

- **État d'une cellule par polymorphisme d'héritage** : `CellState` est abstraite (`isAlive`, `toInt`, `clone` virtuelles pures) ; `AliveState`, `DeadState` et `ObstacleState` la spécialisent. `CellState::fromInt` est la fabrique utilisée par le chargement de fichier et les tests.
- **Règles dans une hiérarchie indépendante** : `Cell` délègue le calcul à une `EvolutionRule` partagée (`shared_ptr`). Ajouter une variante (HighLife, etc.) = créer une nouvelle sous-classe, sans toucher `Cell` ni `Grid` (principe ouvert/fermé).
- **Mise à jour synchrone en deux passes** : `computeNextGeneration` remplit le `nextState` de chaque cellule sans modifier l'état courant, puis `applyNextGeneration` bascule tous les états et indique si la grille a changé (détection de stabilisation sans recopier la grille).
- **Découplage IHM / métier** : `Game` ne connaît que l'interface `View` ; `View.h` n'inclut pas SFML. Seuls `SFMLView.*` en dépendent.
- **Mémoire** : aucune allocation manuelle ; `unique_ptr` (cellules, états, vue) et `shared_ptr` (règle partagée) garantissent la libération automatique (RAII).

### Extensions (points bonus)

| Extension | Où | Principe |
|---|---|---|
| 1. Grille torique | `Grid::resolveCoordinates` | modulo positif sur les coordonnées voisines : la colonne −1 devient N−1, etc. |
| 2. Obstacles | `ObstacleState`, `Cell::prepareNextState` | un obstacle recopie son propre état au lieu d'appliquer la règle ; un obstacle vivant compte comme voisin vivant |
| 3. Motifs au clavier | `Pattern::library`, `Grid::placePattern`, `SFMLView::handleKey` | motifs décrits par du texte (`O` / `.`), centrés sous la souris, qui débordent sur le tore et n'écrasent pas les obstacles |
| 4. Parallélisation | `Grid::forEachRowBlock` | la grille est découpée en bandes de lignes, une par `std::thread`. En passe 1, chaque thread lit l'état courant (partagé en lecture seule) et n'écrit que le `nextState` de ses propres cellules, d'où aucun verrou ; un `join` sert de barrière entre les deux passes |

### Tests

`main --test` exécute 21 tests et affiche un bilan :

- règles de l'énoncé (bloc stable, clignotant, planeur après 4 itérations) ;
- tore (clignotant collé au bord, planeur qui fait le tour d'un tore 6×6) ;
- obstacles (mort qui ne naît pas, vivant qui ne meurt pas et compte comme voisin) ;
- motifs (placement, protection des obstacles, débordement sur le tore, canon de Gosper qui émet des planeurs) ;
- parallélisme (résultat strictement identique avec 1, 2, 3, 7 et 16 threads, plus une mesure du gain) ;
- fichiers (aller-retour lecture/écriture, nettoyage du dossier de sortie, fichiers invalides) et arguments de la ligne de commande.

La fonction `Test::testGrid(grilleInitiale, grilleAttendue, iterations, tore, threads)` vérifie l'état de la grille après un nombre arbitraire d'itérations, comme demandé par l'énoncé.

### Organisation des fichiers

```
src/            sources : une paire .h / .cpp par module (les déclarations dans les .h)
diagrams/       diagrammes UML draw.io
grille.txt      exemple de l'énoncé (planeur)
grille_obstacles.txt   exemple avec obstacles
commandes.txt   aide-mémoire des commandes
Makefile        compilation (clang++, -Wmost -Werror) et `make test`
```
