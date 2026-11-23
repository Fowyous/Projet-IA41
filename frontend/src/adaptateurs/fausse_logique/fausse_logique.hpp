#pragma once
// Fausse logique : un « fake » qui fonctionne vraiment (glissades, cible), avec le raccourci
// de règles simplifiées (pas d'obligation de ricochet, pas de barrières diagonales).

#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "ports/port_jeu.hpp"

namespace rr {

class FausseLogique final : public PortJeu {
public:
    explicit FausseLogique(EtatPartie depart = positionDeTest());

    EtatPartie etat() const override { return etat_; }
    std::optional<Deplacement> deplacer(Coup coup) override;
    bool cibleAtteinte() const override { return atteinte_; }
    std::vector<Deplacement> simuler(const std::vector<Coup>& coups) const override;
    void recommencer() override;

private:
    EtatPartie depart_;
    EtatPartie etat_;
    bool atteinte_ = false;
};

} // namespace rr
