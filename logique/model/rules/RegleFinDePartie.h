#ifndef REGLEFINDEPARTIE_H
#define REGLEFINDEPARTIE_H

#include "Rule.h"

// Une partie terminée n'accepte plus aucun coup.
class RegleFinDePartie : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::PARTIE_TERMINEE; }
};
#endif
