#ifndef COUP_H
#define COUP_H

#include <vector>
#include "Joueur.h"
#include "Type.h"
#include "Directions.h"
#include "Pion.h"
#include <chrono>
#include <functional>
#include <optional>

class RegleMouvementsMax; // declaration a la place d'un #include pour eviter les inclusion circulaire. Coup est déja inclus par RegleMouvementsMax

/**
 * @brief Un mouvement d'une solution : quel pion, dans quelle direction (il glisse jusqu'au premier obstacle).
 * Une solution peut déplacer plusieurs pions (livrets 1999 et 2013), d'où une suite de mouvements.
 */
struct Mouvement {
    Couleur pion;
    Directions direction;
    friend bool operator==(const Mouvement&, const Mouvement&) = default;
};

class Coup{
    friend class ApplicateurChoixChemin;
    friend class PassePasParMur;
    friend class RegleMouvementsMax;//peut etre a enlever
    private:
    // reference_wrapper et non Joueur& : un membre référence rendait le Coup impossible à réaffecter
    // (operator= déclaré mais jamais écrit, erreur à l'édition de liens dès qu'on copiait un coup).
    std::reference_wrapper<Joueur> joueur;
    int nbMouves = 0;
    std::chrono::seconds temps{0};//une capture de l'horloge quand le joueur a choisit son nombre de mouves
    std::vector<Directions> chemin;
    Pion pion;
    // Les mouvements du coup de route, dans l'ordre ; avec un seul pion, ce sont (pion, chemin[i]).
    std::vector<Mouvement> mouvements;
    Type type;
    // Instant de l'annonce dans le temps de la partie (appui sur le buzzer) ; vide : l'instant où elle est appliquée.
    std::optional<std::chrono::milliseconds> instant;

    std::vector<Directions> getChemin();

    public:
    int getNbMouves() const;
    Type getType() const;
    Joueur& getJoueur() const;
    const Pion& getPion() const;
    std::chrono::seconds getTemps() const { return temps; }
    const std::vector<Mouvement>& getMouvements() const { return mouvements; }
    const std::optional<std::chrono::milliseconds>& getInstant() const { return instant; }
    void setInstant(std::chrono::milliseconds t) { instant = t; }
    /**
     * @brief Faire un coup ou on choisit le nombre de mouves.
     * 
     * @param joueur 
     * @param nbMouves 
     * @param captureHorloge une capture du temps dans lequel le joueur a fait son choix. (ex: si le joueur a choisit un nombre de mouves quand 45 secondes dans le chrono reste captureHorloge sera 45s)
     */
    Coup(Joueur& joueur, int nbMouves, std::chrono::seconds captureHorloge);
    /**
     * @brief Faire un coup où on bouge un pion.
     * Le coup est pris même si le chemin ne respecte pas les regles (ex: passe a travers un murs ou plus de mouves que le nombre dit).
     * Il faut le validé avec le RuleEngine.
     * 
     * @param joueur Le joueur qui fait le coup
     * @param chemin Le chemin prix.(NORD, SUD, EST, OUEST)
     * @param pion Le pion bougé
     */
    Coup(Joueur& joueur, const std::vector<Directions> chemin, const Pion& pion);
    /**
     * @brief Faire un coup où on bouge un ou plusieurs pions, dans l'ordre des mouvements.
     * Comme le coup à un seul pion, il est pris tel quel et doit être validé avec le RuleEngine.
     */
    Coup(Joueur& joueur, std::vector<Mouvement> mouvements);
    ~Coup() = default; //pas besoin d'un destructeur la destruction du joueur ce fait par la classe Jeux
    Coup(const Coup& o) = default;
    Coup& operator=(const Coup& o) = default;

    void coupChoixNbMouves(Joueur& joueur, int nombre);
    /**
     * @brief Faire un coup où on bouge un pion.
     * Le coup est pris même si le chemin ne respecte pas les regles (ex: passe a travers un murs ou plus de mouves que le nombre dit).
     * Il faut le validé avec le RuleEngine.
     * 
     * @param joueur Le joueur qui fait le coup
     * @param chemin Le chemin prix.(NORD, SUD, EST, OUEST)
     * @param pion Le pion bougé
     */
    void coupChoixRoute(Joueur& joueur, const std::vector<Directions> chemin, const Pion& pion);


};

#endif
