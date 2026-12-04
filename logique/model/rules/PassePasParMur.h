#ifndef PASSEPASPARMUR_H
#define PASSEPASPARMUR_H

#include "Rule.h"

class PassePasParMur : public Rule {
public:
    // Une annonce de nombre de mouvements ne contient aucun trajet à vérifier.
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    // Chaque mouvement doit déplacer son pion : un pion ne traverse jamais un mur (la glissade s'arrête devant),
    // donc un mouvement bloqué, ou qui finirait sur une barrière diagonale, est refusé.
    bool validate(Jeux& jeux, Coup& coup) override;
    CodeRegle code() const override { return CodeRegle::DEPLACEMENT_IMPOSSIBLE; }
};

#endif
