#pragma once

#include "ports/port_solveur.hpp"

namespace rr {

// Position fixe du squelette : carré rouge en D6, solution optimale en 3 coups
// (R Est, R Sud, R Ouest), vérifiée par une recherche en largeur le 24/11/2026.
EtatPartie positionDeTest();

// Les 17 cibles du plateau de la doublure (16 + le vortex, dont la couleur n'est pas utilisée).
std::vector<Cible> ciblesDeTest();

// Pile de jeu de la fausse logique : les 4 premières cibles du plateau, carré rouge (3,5), triangle jaune
// (12,6), cercle vert (11,12), hexagone bleu (9,3), celles que le faux solveur sait jouer (pas de vortex :
// la doublure ne connaît pas sa règle, décision 35). La première est celle de positionDeTest().
std::vector<Cible> pileDeTest();

// Édition 2013 de la doublure : même plateau, 4 diagonales (une par couleur) et Nadir (N).
EtatPartie positionDeTest2013();

// Recherches du faux solveur : la suite de positions où l'IA gagne chaque manche, pour les 4 premières
// cibles de pileDeTest(), dans l'ordre. La position k+1 est celle où la solution k laisse les robots.
struct RechercheEnregistree {
    EtatPartie depart;
    Solution solution;
    std::vector<Marche> marches;
};
const std::vector<RechercheEnregistree>& recherchesDeTest();

} // namespace rr
