#include "RegleCouleurDuPion.h"
#include "../Jeux.h"

bool RegleCouleurDuPion::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    return coup.getType() == choixRoute;
}

bool RegleCouleurDuPion::validate(Jeux& jeux, Coup& coup) {
    for (const Mouvement& m : coup.getMouvements()) {
        if (!jeux.getPlateau().trouverPion(m.pion)) {
            return false;
        }
    }
    return true;
}
