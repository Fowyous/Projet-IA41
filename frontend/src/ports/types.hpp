#pragma once
// Vocabulaire commun aux ports (C++ pur, sans Qt).

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace rr {

enum class Direction { Nord, Est, Sud, Ouest };
enum class Couleur { Rouge, Vert, Bleu, Jaune, Noir };
enum class Forme { Cercle, Triangle, Carre, Hexagone, Vortex };
enum class NiveauIA { Facile, Moyen, Difficile }; // sens fixé par les autres équipes (décision 35)
enum class Edition { E1999, E2013 };

// colonne 0..15 (repères A..P), ligne 0..15 (repères 1..16)
struct Case {
    int colonne = 0;
    int ligne = 0;
    bool operator==(const Case&) const = default;
};

namespace mur {
constexpr std::uint8_t Nord = 1, Est = 2, Sud = 4, Ouest = 8;
}

// Barrière diagonale (édition 2013) : montante va du coin bas-gauche au coin haut-droite de la case.
// Le robot de sa couleur la traverse ; les autres sont déviés (règle de la logique, décision 38).
struct Diagonale {
    Case position;
    Couleur couleur;
    bool montante;
    bool operator==(const Diagonale&) const = default;
};

struct Cible {
    Couleur couleur;
    Forme forme;
    Case position;
    bool operator==(const Cible&) const = default;
};

// Un octet de murs par case, index = ligne * 16 + colonne ; diagonales en 2013 ; les 17 cibles, car l'Atelier peut
// les déplacer : un plateau modifié ne se retrouve plus d'après ses faces. Vide : à retrouver (ancienne planche).
struct Plateau {
    std::array<std::uint8_t, 256> murs{};
    std::vector<Diagonale> diagonales;
    std::vector<Cible> cibles;
    bool operator==(const Plateau&) const = default;
};

struct Robot {
    Couleur couleur;
    Case position;
    bool operator==(const Robot&) const = default;
};

struct Coup {
    Couleur robot;
    Direction direction;
    bool operator==(const Coup&) const = default;
};

struct Deplacement {
    Couleur robot;
    Direction direction;
    Case depart;
    Case arrivee;
    std::vector<Case> coudes;                  // cases où le robot tourne (diagonales), dans l'ordre ; vide si droit
};

struct EtatPartie {
    Plateau plateau;
    std::vector<Robot> robots;
    Cible cible;
    bool operator==(const EtatPartie&) const = default;
};

char lettre(Couleur c);
char lettre(Direction d);
std::optional<Couleur> couleurDepuisLettre(char l);
std::optional<Direction> directionDepuisLettre(char l);

} // namespace rr
