#include "ApplicateurChoixNbMouves.h"

#include <algorithm>

void ApplicateurChoixNbMouves::appliquer(Coup& coup, Jeux& jeux){
    Tour& tour = jeux.getCeTour();
    // L'annonce est datée par l'appui sur le buzzer s'il est connu, jamais dans le futur.
    const std::chrono::milliseconds maintenant = jeux.getHorloge().maintenant();
    const std::chrono::milliseconds instant = std::min(coup.getInstant().value_or(maintenant), maintenant);

    // La première annonce retourne le sablier (livrets), sauf s'il est déjà parti seul.
    if (tour.pasMouvesPropose() && !tour.sablierCommence()){
        tour.commencerHorloge(instant);
    }
    tour.ajoutJoueur(coup.getJoueur(), coup.getNbMouves(), instant, jeux.getJetons(coup.getJoueur()));

}
