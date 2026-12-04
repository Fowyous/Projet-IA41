#include "RegleAnnonceDansLesLimites.h"
#include "../Jeux.h"

bool RegleAnnonceDansLesLimites::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    return coup.getType() == choixNombreMouves;
}

bool RegleAnnonceDansLesLimites::validate(Jeux& jeux, Coup& coup) {
    (void)jeux;
    return coup.getNbMouves() >= 1 && coup.getNbMouves() <= 99;
}
