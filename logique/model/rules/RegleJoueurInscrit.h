#ifndef REGLEJOUEURINSCRIT_H
#define REGLEJOUEURINSCRIT_H

#include "Rule.h"

// Le joueur du coup est un joueur de cette partie (le même objet, pas seulement le même nom).
class RegleJoueurInscrit : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::JOUEUR_INCONNU; }
};
#endif
