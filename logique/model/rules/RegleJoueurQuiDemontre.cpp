#include "RegleJoueurQuiDemontre.h"
#include "../Jeux.h"

bool RegleJoueurQuiDemontre::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    return coup.getType() == choixRoute;
}

bool RegleJoueurQuiDemontre::validate(Jeux& jeux, Coup& coup) {
    return jeux.getCeTour().getDemonstrateur() == &coup.getJoueur();
}
