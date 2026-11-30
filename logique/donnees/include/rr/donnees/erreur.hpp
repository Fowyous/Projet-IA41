#pragma once
// Une donnée extérieure refusée (notation, choix de faces) : un code stable et un détail lisible.
// Jamais d'exception pour un contenu invalide : c'est une valeur rendue à l'appelant.

#include <cstdint>
#include <string>

namespace rr::donnees {

enum class CodeErreur : std::uint8_t {
    SYNTAXE,              // texte mal formé
    VALEUR_INCONNUE,      // édition, face, couleur, forme ou nombre de pions inconnus ou impossibles
    HORS_PLATEAU,         // coordonnée hors de 0 à 15
    DISPOSITION_INVALIDE, // deux faces de même marque
    MURS_ASYMETRIQUES,    // un mur d'une face sans son vis-à-vis
};

struct ErreurDonnees {
    CodeErreur code;
    std::string detail; // où et quoi, par exemple « 1A et 4A ont la même marque »
};

} // namespace rr::donnees
