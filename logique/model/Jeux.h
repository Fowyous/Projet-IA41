#ifndef JEUX_H
#define JEUX_H
#include <memory>
#include <string>
#include <vector>
#include "Joueur.h"
#include "PointsJoueurs.h"
#include "Coup.h"
#include "Tour.h"
#include "Plateaux.h"
#include "rules/RuleEngine.h"
#include "Cible.h"

class Jeux{
    private:
    // unique_ptr : chaque joueur garde la même adresse toute la partie (Tour et PointsJoueurs le désignent),
    // et il est libéré une seule fois. Les tours sont des valeurs : rien à libérer à la main.
    std::vector<std::unique_ptr<Joueur>> joueurs;
    std::vector<Tour> tours;
    // Après une copie : chaque Tour et chaque point désignent les joueurs de la copie, pas ceux de l'original.
    void copierDepuis(const Jeux& o);
    bool gameOver;
    PointsJoueurs points;
    Plateaux plateau;
    Cible choisirProchaineCible() const;
    public:
    Jeux();
    ~Jeux();
    Jeux(const Jeux& o);
    Jeux& operator=(const Jeux& o);

    const std::vector<std::unique_ptr<Joueur>>& getJoueurs() const { return joueurs; }
    Plateaux& getPlateau() { return plateau; }
    const Plateaux& getPlateau() const { return plateau; }
    const Tour& getCeTour() const;
    Tour& getCeTour();

    /**
     * @brief Ajoute un joueur à la partie. Les noms sont uniques (voir Joueur::nom).
     * @throw std::invalid_argument si le nom est déjà pris.
     * @return Joueur& le joueur ajouté, valable tant que la partie existe.
     */
    Joueur& ajouterJoueur(const std::string& nom);

    void prochainTour();
    /**
     * @brief avance l'etat du tour si besoin
     * doit etre appelé répetitivement ~1secondes
     * 
     */
    void avancerEtatTour();
    /**
     * @brief Enregistrer la victoire d'un seul tour.
     * 
     * la victoire est ajouté dans les points joueur et utilisé pour voir qui a gagné le jeux dans getGagnant().
     * @param gagnant 
     */
    void enregistrerVictoire(Joueur& gagnant);
    /**
     * @brief Renvoit le joueur gagnant après comparaison des points de chaque joueur.
     * Si deux joueurs sont en égalité, le premier joueur dans la list est pris.
     * 
     * @return Joueur& le gagnant
     */
    Joueur& getGagnant();


};

#endif