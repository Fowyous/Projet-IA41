#ifndef RULE_H
#define RULE_H

class Jeux;
class Coup;
class RuleEngine;

/**
 * @brief Pourquoi une règle refuse un coup : un code stable, que l'interface traduit en message.
 */
enum class CodeRegle {
    PARTIE_TERMINEE,
    EN_PAUSE,
    JOUEUR_INCONNU,         // le joueur n'est pas dans cette partie
    PHASE_INTERDITE,        // une annonce hors du choix du nombre de mouvements, un chemin hors démonstration
    ANNONCE_HORS_LIMITES,   // de 1 à 99
    ANNONCE_PAS_PLUS_BASSE, // un joueur ne peut que baisser son annonce
    PAS_TON_TOUR,           // seul le joueur qui démontre déplace les pions
    PION_INCONNU,           // pion absent de l'édition (le noir en 1999)
    MOUVEMENTS_EN_TROP,     // plus de mouvements que le nombre annoncé
    DEPLACEMENT_IMPOSSIBLE, // le pion ne bouge pas, ou finirait sur une barrière diagonale
    REBOND_INTERDIT,        // 1999 : même pion, direction opposée, juste après
};

class Rule{
    friend class RuleEngine;
    private:

    /**
     * @brief  verifie si la regle est conserné par le coup 
     * 
     * @param jeuax Le jeux en cours.
     * @param coup un coup qu'on veut valider.
     * @return true la régle est applicable. Ce qui veut dire qu'elle concerne le coup qu'on veut valider. Cela ne veut pas dire qu'elle est validé.
     * @return false la régle ne concerne pas le jeux. On ne peux ni la valider ni la refuter.
     */
    virtual bool estApplicable(Jeux& jeux, Coup& coup) = 0;
    /**
     * @brief verifie si le coup respecte la regle.
     * 
     * @param jeux Le jeux en cours.
     * @param coup un coup qu'on veut valider.
     * @return true Le coup respecte la régle.
     * @return false Le coup ne respecte pas la régle.
     */
    virtual bool validate(Jeux& jeux, Coup& coup) = 0;

    public:
    virtual ~Rule() = default;
    /**
     * @brief Le code rendu quand un coup ne respecte pas la règle.
     */
    virtual CodeRegle code() const = 0;
};

#endif
