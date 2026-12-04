#include "RegleMouvementsMax.h"
#include "../Tour.h"
#include "../Jeux.h"

bool RegleMouvementsMax::estApplicable(Jeux& jeux, Coup& coup) {
    if (coup.getType() != Type::choixRoute || jeux.getCeTour().getEtat() != Type::choixRoute || (coup.getJoueur().getEtat() != Type::choixRoute)){
        return false;
    }
    return true;
}

bool RegleMouvementsMax::validate(Jeux& jeux, Coup& coup){
    // Le nombre annoncé est celui que le joueur a donné pendant le choix du nombre de mouvements. Le coup de
    // route ne le porte pas : coup.getNbMouves() y lisait une valeur jamais initialisée.
    const int nbMouvements = jeux.getCeTour().getNbMouvesAnnonce(coup.getJoueur());
    const std::size_t dejaJoues = jeux.getCeTour().getMouvementsJoues().size();
    if(nbMouvements < 0 || static_cast<std::size_t>(nbMouvements) < dejaJoues + coup.getMouvements().size()){
        return false;
    }
    return true;
}
