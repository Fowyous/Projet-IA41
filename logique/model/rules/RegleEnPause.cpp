#include "RegleEnPause.h"
#include "../Jeux.h"

bool RegleEnPause::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    (void)coup;
    return true;
}

bool RegleEnPause::validate(Jeux& jeux, Coup& coup) {
    (void)coup;
    return !jeux.estEnPause();
}
