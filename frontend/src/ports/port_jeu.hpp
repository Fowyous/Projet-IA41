#pragma once
// Port Jeu : ce que les écrans lisent et font sur la manche (décision 32).

#include <optional>
#include <vector>

#include "ports/types.hpp"

namespace rr {

class PortJeu {
public:
    virtual ~PortJeu() = default;

    virtual EtatPartie etat() const = 0;

    // Joue le coup. nullopt si le coup est nul (le robot ne bouge pas),
    // si le robot n'existe pas, ou si la cible est déjà atteinte.
    virtual std::optional<Deplacement> deplacer(Coup coup) = 0;

    virtual bool cibleAtteinte() const = 0;

    // Rejoue des coups depuis la position de DÉPART de la manche, sans changer l'état.
    // S'arrête au premier coup nul.
    virtual std::vector<Deplacement> simuler(const std::vector<Coup>& coups) const = 0;

    // Revient à la position de départ.
    virtual void recommencer() = 0;
};

} // namespace rr
