#ifndef REGLEJOUEURQUIDEMONTRE_H
#define REGLEJOUEURQUIDEMONTRE_H

#include "Rule.h"

// Pendant la démonstration, seul le joueur qui démontre déplace les pions (le premier de la liste du tour).
class RegleJoueurQuiDemontre : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::PAS_TON_TOUR; }
};
#endif
