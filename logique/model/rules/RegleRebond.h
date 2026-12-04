#ifndef REGLEREBOND_H
#define REGLEREBOND_H

#include "Rule.h"

// 1999 : repartir dans la direction opposée juste après, avec le même pion, est interdit (« à droite ou à gauche »).
class RegleRebond : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    bool validate(Jeux& jeux, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::REBOND_INTERDIT; }
};
#endif
