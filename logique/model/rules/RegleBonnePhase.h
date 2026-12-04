#ifndef REGLEBONNEPHASE_H
#define REGLEBONNEPHASE_H

#include "Rule.h"

// Chaque type de coup a sa phase : annonce (choixNombreMouves) ou chemin (choixRoute).
class RegleBonnePhase : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::PHASE_INTERDITE; }
};
#endif
