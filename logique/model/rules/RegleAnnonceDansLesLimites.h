#ifndef REGLEANNONCEDANSLESLIMITES_H
#define REGLEANNONCEDANSLESLIMITES_H

#include "Rule.h"

// Une annonce va de 1 à 99 mouvements.
class RegleAnnonceDansLesLimites : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::ANNONCE_HORS_LIMITES; }
};
#endif
