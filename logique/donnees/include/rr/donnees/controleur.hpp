#pragma once
// Invariants d'un plateau assemblé : 17 cibles dont 1 vortex, chaque symbole une seule fois, chaque cible dans
// un coin en L, aucune cible dans le bloc central ; aucune diagonale sur une cible ni dans le bloc central.
// Sert à contrôler les données (toutes les dispositions sont passées au crible par les tests).
// La symétrie des murs n'est pas contrôlée ici : Plateaux::ajouterMur la garantit par construction.

#include "Plateaux.h"

#include <string>
#include <vector>

namespace rr::donnees {

// Une anomalie = un texte ; aucune → liste vide.
std::vector<std::string> controler(const ::Plateaux& plateau);

} // namespace rr::donnees
