#ifndef REGLEENPAUSE_H
#define REGLEENPAUSE_H

#include "Rule.h"

// Pendant une pause, aucun coup n'est accepté (le temps de la partie est arrêté).
class RegleEnPause : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::EN_PAUSE; }
};
#endif
