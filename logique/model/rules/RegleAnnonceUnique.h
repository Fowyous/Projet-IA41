#ifndef REGLEANNONCEUNIQUE_H
#define REGLEANNONCEUNIQUE_H

#include "Rule.h"

class RegleAnnonceUnique : public Rule{
    bool estApplicable(Jeux& jeux, Coup& coup) override;
    /**
     * @brief Le joueur a une seule annonce en vigueur par tour. Il peut la remplacer pendant le sablier, mais
     * seulement par un nombre plus petit (livrets 1999 et 2013) ; redire le même nombre ou plus est refusé.
     */
    bool validate(Jeux&, Coup& coup) override;
    public:
    CodeRegle code() const override { return CodeRegle::ANNONCE_PAS_PLUS_BASSE; }
};
#endif
