#include "RegleJoueurInscrit.h"
#include "../Jeux.h"

bool RegleJoueurInscrit::estApplicable(Jeux& jeux, Coup& coup) {
    (void)jeux;
    (void)coup;
    return true;
}

bool RegleJoueurInscrit::validate(Jeux& jeux, Coup& coup) {
    return jeux.contientJoueur(coup.getJoueur());
}
