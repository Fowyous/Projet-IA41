#ifndef COULEUR_H
#define COULEUR_H

#include <array>

enum class Couleur {
    JAUNE,
    ROUGE,
    BLEU,
    VERT,
    MULTICOLORE, // seule une cible peut l'être : le vortex, que tout pion peut atteindre
    NOIR         // 5e robot de l'édition 2013
};

// Les couleurs des pions, dans l'ordre de la notation et du frontend : R, V, B, J, puis N en 2013.
inline constexpr std::array<Couleur, 5> COULEURS_PIONS = {
    Couleur::ROUGE, Couleur::VERT, Couleur::BLEU, Couleur::JAUNE, Couleur::NOIR};

#endif
