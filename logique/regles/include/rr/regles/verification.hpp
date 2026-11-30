#pragma once
// Juge une suite de coups jouée depuis etatDepart pour atteindre la cible. Coup par coup : les règles du
// RuleEngine standard (coup nul, rebond) ; puis réussite dès que le pion qui vient de bouger est accepté par la
// cible, s'y arrête et a fait son ricochet (s'il est obligatoire). Le ricochet est suivi pion par pion, sur les
// axes de tous les segments (une déviation par une barrière compte, décision B10). 0 coup n'est jamais valide.
// En 2013 (coupsExacts, B11), arriver avant le dernier coup n'est pas une faute : seul compte l'état final, comme
// dans la démonstration. La comparaison avec le nombre annoncé est faite par la démonstration (couche partie).

#include <rr/regles/cible.hpp>
#include <rr/regles/coup.hpp>
#include <rr/regles/etat.hpp>
#include <rr/regles/plateau.hpp>
#include <rr/regles/regles.hpp>
#include <rr/regles/verdict.hpp>

#include <span>

namespace rr::regles {

Verdict verifier(const Plateau& plateau, const Etat& etatDepart, const Cible& cible, std::span<const Coup> coups,
                 const Regles& regles);

} // namespace rr::regles
