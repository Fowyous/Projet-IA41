#include "Tour.h"
#include <chrono>
#include <algorithm>
#include <stdexcept>

Type Tour::getEtat() const{
    return etat;
}

Tour::Tour(Cible b) : Tour(b, 0, std::make_shared<const Horloge>()){}

Tour::Tour(Cible b, int numero, std::shared_ptr<const Horloge> h)
    : Tour(b, numero, h, h->maintenant()){}

Tour::Tour(Cible b, int numero, std::shared_ptr<const Horloge> h, std::chrono::milliseconds debut)
    : nbTour(numero), but(b), etat(Type::choixNombreMouves), horloge(std::move(h)), debutTour(debut){}

void Tour::commencerHorloge(){
    commencerHorloge(horloge->maintenant());
}

void Tour::commencerHorloge(std::chrono::milliseconds instant){
    debutTemps = instant;
}

int Tour::getTempsEcoule(){
    using namespace std::chrono;

    if (!debutTemps){
        throw std::logic_error("demande de temps ecoulé avant initialisation de l'horloge");
    }

    const milliseconds ecoule = horloge->maintenant() - *debutTemps;
    // Le sablier dure dureeSablier : le tour passe au choix de la route quand il est écoulé.
    if (ecoule >= dureeSablier && etat == Type::choixNombreMouves){
        etat = Type::choixRoute;
    }
    return static_cast<int>(duration_cast<seconds>(ecoule).count());
}

std::optional<std::chrono::milliseconds> Tour::getFinSablier() const{
    if (!debutTemps){
        return std::nullopt;
    }
    return *debutTemps + dureeSablier;
}

void Tour::ajoutJoueur(Joueur& joueur, int nbMouves){
    ajoutJoueur(joueur, nbMouves, horloge->maintenant(), 0);
}

void Tour::ajoutJoueur(Joueur& joueur, int nbMouves, std::chrono::milliseconds instant, int jetons){
    // Une nouvelle annonce remplace la précédente du même joueur.
    joueurs.erase(std::remove_if(joueurs.begin(), joueurs.end(),
                                 [&](const MouvesJoueurs& entree) { return *entree.joueur == joueur; }),
                  joueurs.end());
    const MouvesJoueurs nouvelle{&joueur, nbMouves, instant, jetons};
    // upper_bound : à égalité, le joueur qui a annoncé le premier reste devant.
    auto position = std::upper_bound(
        joueurs.begin(),
        joueurs.end(),
        nouvelle,
        [this](const MouvesJoueurs& a, const MouvesJoueurs& b) {
            if (a.nbMouves != b.nbMouves){
                return a.nbMouves < b.nbMouves;
            }
            if (departageParJetons && a.jetons != b.jetons){
                return a.jetons < b.jetons;
            }
            return a.instant < b.instant;
        }
    );

    joueurs.insert(position, nouvelle);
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

Joueur* Tour::getDemonstrateur() const{
    if (etat != Type::choixRoute || joueurs.empty()){
        return nullptr;
    }
    return joueurs.front().joueur;
}

void Tour::commencerDemonstration(std::chrono::milliseconds instant){
    mouvementsJoues.clear();
    debutDemonstration = instant;
}

void Tour::terminer(Joueur* vainqueur, std::chrono::milliseconds instant){
    gagnant = vainqueur;
    etat = Type::attendreTour;
    debutDemonstration.reset();
    debutResultat = instant;
}
