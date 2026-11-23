#pragma once
// Port Solveur : demander une solution à l'IA (décision 32).

#include <functional>
#include <optional>
#include <vector>

#include "ports/types.hpp"

namespace rr {

struct Solution {
    std::vector<Coup> coups;
};

class PortSolveur {
public:
    virtual ~PortSolveur() = default;

    // nullopt : pas de solution connue.
    using Rappel = std::function<void(std::optional<Solution>)>;

    // Le rappel peut être appelé plus tard (vrai solveur, asynchrone) ou tout de suite (faux solveur).
    virtual void resoudre(const EtatPartie& depart, Rappel rappel) = 0;
};

} // namespace rr
