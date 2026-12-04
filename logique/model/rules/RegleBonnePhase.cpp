#include "RegleBonnePhase.h"
#include "../Jeux.h"

bool RegleBonnePhase::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    (void)coup;
    return true;
}

bool RegleBonnePhase::validate(Jeux& jeux, Coup& coup) {
    // Une annonce pendant le choix du nombre de mouvements, un chemin pendant la démonstration.
    return jeux.aCommence() && jeux.getCeTour().getEtat() == coup.getType();
}
