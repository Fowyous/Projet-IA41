#ifndef REGLECOULEURDUPION_H
#define REGLECOULEURDUPION_H

#include "Rule.h"

// Chaque mouvement déplace un pion présent sur le plateau (pas de pion noir en 1999).
class RegleCouleurDuPion : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::PION_INCONNU; }
};
#endif
