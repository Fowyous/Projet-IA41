#ifndef DIAGONALE_H
#define DIAGONALE_H

#include "Couleur.h"

// Barrière diagonale de l'édition 2013 : le robot de sa couleur la traverse, les autres sont déviés d'un quart de
// tour ; aucun robot ne peut s'arrêter sur sa case (livret 2013).
// MONTANTE « / » va du coin bas gauche au coin haut droit de la case (y vers le bas) ; DESCENDANTE « \ ».
enum class Pente { MONTANTE, DESCENDANTE };

struct Diagonale {
    Pente pente;
    Couleur couleur;
    friend bool operator==(const Diagonale&, const Diagonale&) = default;
};

#endif
