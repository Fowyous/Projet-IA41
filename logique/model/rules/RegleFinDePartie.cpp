#include "RegleFinDePartie.h"
#include "../Jeux.h"

bool RegleFinDePartie::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    (void)coup;
    return true;
}

bool RegleFinDePartie::validate(Jeux& jeux, Coup& coup) {
    (void)coup;
    return !jeux.estTerminee();
}
