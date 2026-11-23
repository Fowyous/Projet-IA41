#pragma once
// Faux solveur : ne connaît que la solution pré-enregistrée de la position de test.

#include "ports/port_solveur.hpp"

namespace rr {

class FauxSolveur final : public PortSolveur {
public:
    void resoudre(const EtatPartie& depart, Rappel rappel) override;
};

} // namespace rr
