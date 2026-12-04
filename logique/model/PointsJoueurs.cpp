#include <vector>
#include "PointsJoueurs.h"
#include "Entree.h"

void PointsJoueurs::sauvegardePoints(int nbTour, Joueur& joueurGagnant){
    entrees.emplace_back(nbTour, joueurGagnant);
}

int PointsJoueurs::getReussiteTotal(const Joueur& joueur) const{
    int pointsTotal = 0;
    for (const Entree& entree : entrees){
        if (joueur == entree.getJoueurGagnant()){
            pointsTotal++;
        }
    }
    return pointsTotal;
}
