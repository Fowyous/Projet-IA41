#ifndef POINTSJOUEURS_H
#define POINTSJOUEURS_H

#include <vector>
#include "Entree.h"
#include "Joueur.h"
class PointsJoueurs{
    private:
    // Des valeurs et non des Entree* : copier PointsJoueurs (Jeux le copie) faisait libérer deux fois les mêmes
    // entrées par les deux destructeurs.
    std::vector<Entree> entrees;
    public:
    /**
     * On ajoute a la base de donnee de points de joueurs les points recus pour un tour
     * La seule information necessaire pour cela c'est quel joueur a gagné ce tour.
     * 
     * @param nbTour Le tour qu'on veut ajouter dans la base
     * @param joueurGagnant qui a gagné le tour.
     */
    void sauvegardePoints(int nbTour, Joueur& joueurGagnant);

    /**
     * Obtenir la reussite total dans le jeux pour un seul joueur.
     * 
     * @param joueur Le joueur qu'on veut avoir sa reussite.
     * @return Le nombre de reussite (points) pour ce joueur.
     */
    int getReussiteTotal(const Joueur& joueur) const;

    const std::vector<Entree>& getEntrees() const { return entrees; }

    /**
     * @brief Après la copie d'une partie : chaque entrée désigne le joueur correspondant de la copie.
     * @param correspondance appelée avec l'ancien joueur, rend le nouveau.
     */
    template <class F>
    void remplacerJoueurs(F correspondance){
        for (Entree& entree : entrees){
            entree.setJoueurGagnant(correspondance(entree.getJoueurGagnant()));
        }
    }

};

#endif
