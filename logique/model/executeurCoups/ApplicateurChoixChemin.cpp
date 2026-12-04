#include "ApplicateurChoixChemin.h"

void ApplicateurChoixChemin::appliquer(Coup& coup, Jeux& jeux){
    // Avant : tout le chemin était joué, puis la victoire enregistrée sans vérifier la cible. Maintenant chaque
    // mouvement est jugé par Jeux::jouerMouvement (cible atteinte avec ricochet, ou nombre annoncé épuisé) ;
    // dès que la démonstration se termine, les mouvements restants ne sont pas joués.
    for (const Mouvement& mouvement : coup.getMouvements()) {
        if (jeux.getCeTour().getEtat() != Type::choixRoute) {
            break;
        }
        jeux.jouerMouvement(mouvement);
    }
}
