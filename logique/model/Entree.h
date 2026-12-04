#ifndef ENTREE_H
#define ENTREE_H

#include "Joueur.h"
#include <functional>

class Entree{
    private:
    int nbTour;
    std::reference_wrapper<Joueur> joueurGagnant; // copiable, comme Coup
    public:
    Joueur& getJoueurGagnant() const;
    int getNbTour() const { return nbTour; }
    void setJoueurGagnant(Joueur& joueur) { joueurGagnant = joueur; }
    Entree(int tour, Joueur& gagnant) : nbTour(tour), joueurGagnant(gagnant){}
};

#endif