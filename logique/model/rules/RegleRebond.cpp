#include "RegleRebond.h"
#include "../Jeux.h"

bool RegleRebond::estApplicable(Jeux& jeux, Coup& coup) {
    return coup.getType() == choixRoute && !jeux.getRegles().rebondAutorise;
}

bool RegleRebond::validate(Jeux& jeux, Coup& coup) {
    // Simulé sur une copie : le rebond se juge sur la direction d'arrivée du mouvement précédent, qui diffère de
    // son départ après une barrière diagonale.
    Plateaux simulation = jeux.getPlateau();
    std::optional<Mouvement> precedent = jeux.getDernierMouvement();
    for (const Mouvement& m : coup.getMouvements()) {
        if (precedent && precedent->pion == m.pion && precedent->direction == opposee(m.direction)) {
            return false;
        }
        const std::vector<Segment> segments = simulation.trajet(Pion(m.pion), m.direction);
        if (segments.empty()) {
            return true; // coup nul : refusé par PassePasParMur
        }
        simulation.deplacer(Pion(m.pion), m.direction);
        precedent = Mouvement{m.pion, segments.back().direction};
    }
    return true;
}
