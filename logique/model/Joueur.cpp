#include "Joueur.h"

#include <algorithm>
#include <cctype>

Joueur::Joueur(std::string n){
    const bool blanc = std::all_of(n.begin(), n.end(), [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; });
    if (blanc){
        throw std::runtime_error("Constructeur Joueur(nom) initié sans nom");
    }
    this->nom = std::move(n);
    etat = Type::choixNombreMouves;
}

bool Joueur::operator==(const Joueur& o) const{
    return nom == o.nom;
}

Type Joueur::getEtat() const{
    return etat;
}
