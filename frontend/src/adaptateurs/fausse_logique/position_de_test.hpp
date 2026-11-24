#pragma once

#include "ports/port_solveur.hpp"

namespace rr {

// Position fixe du squelette : carré rouge en D6, solution optimale en 3 coups
// (R Est, R Sud, R Ouest), vérifiée par une recherche en largeur le 24/11/2026.
EtatPartie positionDeTest();

// Pile de cibles de la fausse logique, dans l'ordre : carré rouge (3,5), triangle jaune (12,6),
// cercle vert (11,12), hexagone bleu (9,3). La première est celle de positionDeTest().
std::vector<Cible> pileDeTest();

// Recherches du faux solveur : la suite de positions où l'IA gagne chaque manche, une par cible de
// pileDeTest(), dans l'ordre. La position k+1 est celle où la solution k laisse les robots.
struct RechercheEnregistree {
    EtatPartie depart;
    Solution solution;
    std::vector<Marche> marches;
};
const std::vector<RechercheEnregistree>& recherchesDeTest();

} // namespace rr
