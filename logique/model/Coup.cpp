#include <stdexcept>
#include <vector>
#include "Coup.h"
#include "Joueur.h"
#include "Directions.h"
#include "Type.h"

namespace {
std::vector<Mouvement> mouvementsDe(const std::vector<Directions>& chemin, const Pion& pion){
    std::vector<Mouvement> resultat;
    for (Directions direction : chemin){
        resultat.push_back({pion.getCouleur(), direction});
    }
    return resultat;
}
}

Coup::Coup(Joueur& j, int n, std::chrono::seconds captureHorloge) : joueur(j), nbMouves(n), type(Type::choixNombreMouves){
    if (captureHorloge.count() < 0 || captureHorloge.count() > 60){
        throw std::logic_error("horloge doit etre entre 0 et 60 secondes");
    }
    else{
        temps = captureHorloge;
    }
}
Coup::Coup(Joueur& j, const std::vector<Directions> c, const Pion& p)
    : joueur(j), chemin(c), pion(p), mouvements(mouvementsDe(c, p)), type(Type::choixRoute){}

Coup::Coup(Joueur& j, std::vector<Mouvement> m) : joueur(j), mouvements(std::move(m)), type(Type::choixRoute){
    for (const Mouvement& mouvement : mouvements){
        chemin.push_back(mouvement.direction);
    }
    if (!mouvements.empty()){
        pion = Pion(mouvements.front().pion);
    }
}

void Coup::coupChoixNbMouves(Joueur& j, int nombre){
    this->type = Type::choixNombreMouves; 
    this->joueur = j;
    this->nbMouves = nombre;
}

void Coup::coupChoixRoute(Joueur& j, const std::vector<Directions> c, const Pion& p){
    this->type = Type::choixRoute; 
    this->joueur = j;
    this->chemin = c;
    this->pion = p;
    this->mouvements = mouvementsDe(c, p);
}

int Coup::getNbMouves() const{
    return nbMouves;
}

Joueur& Coup::getJoueur() const{
    return joueur.get();
}

std::vector<Directions> Coup::getChemin(){
    return chemin;
}

Type Coup::getType() const{
    return type;
}

const Pion& Coup::getPion() const{
    return pion;
}
