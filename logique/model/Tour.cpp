#include "Tour.h"
#include <chrono>
#include <algorithm>

Type Tour::getEtat() const{
    return etat;
}

Tour::Tour(Cible but) :  but(but), etat(Type::choixNombreMouves){}

void Tour::commencerHorloge(){
    debutTemps = std::chrono::steady_clock::now();
}
int Tour::getTempsEcoule(){
    using namespace std::chrono;

    if (debutTemps.time_since_epoch() == steady_clock::duration::zero()){
        throw std::logic_error("demande de temps ecoulé avant initialisation de l'horloge");
    }

    auto ecoule = duration_cast<seconds>(steady_clock::now() - debutTemps).count();
    // Le sablier dure DUREE_SABLIER secondes : le tour passe au choix de la route quand il est écoulé.
    if (ecoule >= DUREE_SABLIER){
        etat = Type::choixRoute;
    }
    return static_cast<int>(ecoule);
}

void Tour::ajoutJoueur(Joueur& joueur, int nbMouves){
    // upper_bound : à égalité, le joueur qui a annoncé le premier reste devant.
    auto position = std::upper_bound(
        joueurs.begin(),
        joueurs.end(),
        nbMouves,
        [](int nombre, const MouvesJoueurs& entree) {
            return nombre < entree.nbMouves;
        }
    );

    joueurs.insert(position, {&joueur, nbMouves});
}

void Tour::prochainJoueur() {
    if (!joueurs.empty()) {
        joueurs.erase(joueurs.begin());
    }
}


bool Tour::pasMouvesPropose() const{
    return joueurs.empty();
}

int Tour::getMouvePlusFaible() const{
    return joueurs.front().nbMouves;
}

bool Tour::contientJoueur(const Joueur& joueur) const {
    for (const MouvesJoueurs& entree : joueurs) {
        if (*entree.joueur == joueur) {
            return true;
        }
    }
    return false;
}
int Tour::getNbMouvesAnnonce(const Joueur& joueur) const {
    for (const MouvesJoueurs& entree : joueurs) {
        if (*entree.joueur == joueur) {
            return entree.nbMouves;
        }
    }
    return -1;
}

const Cible& Tour::getBut() const{
    return but;
}
