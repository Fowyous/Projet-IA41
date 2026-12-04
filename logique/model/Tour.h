#ifndef TOUR_H
#define TOUR_H

#include <vector>
#include <chrono>
#include <memory>
#include <optional>
#include "Joueur.h"
#include "Type.h"
#include "Cible.h"
#include "Coup.h"
#include "Horloge.h"

/**
 * @brief Une annonce en vigueur : le joueur, son nombre de mouvements, l'instant de l'annonce (temps de la partie)
 * et ses jetons à ce moment (départage de 1999).
 */
struct MouvesJoueurs {
    Joueur* joueur;
    int nbMouves;
    std::chrono::milliseconds instant{0};
    int jetons = 0;
};
class Tour{
    public:
    static constexpr int DUREE_SABLIER = 60; // secondes (livrets 1999 et 2013 : environ une minute)
    private:
    int nbTour;
    std::vector<MouvesJoueurs> joueurs;//la liste des joueurs ordonnés par qui passe en premier. La liste contient que les joueurs qui ont proposé un temps
    Cible but;
    Type etat;//soit en mode choix temps soit en mode choix route ou les joueurs vont passer par leurs ordre dans la liste.
    // Le temps de la partie (remplaçable dans les tests, arrêté pendant une pause), partagé avec Jeux.
    std::shared_ptr<const Horloge> horloge;
    std::chrono::milliseconds debutTour;                   // début de la réflexion
    std::optional<std::chrono::milliseconds> debutTemps;   // début du sablier ; vide tant qu'il n'est pas retourné
    std::chrono::milliseconds dureeSablier{std::chrono::seconds{DUREE_SABLIER}};
    bool departageParJetons = false;
    // Démonstration en cours : mouvements acceptés, et son début.
    std::vector<Mouvement> mouvementsJoues;
    std::optional<std::chrono::milliseconds> debutDemonstration;
    // Résultat : le gagnant (aucun si personne n'a réussi) et le début de la phase.
    Joueur* gagnant = nullptr;
    std::optional<std::chrono::milliseconds> debutResultat;
    public:
    Tour(Cible but);
    /**
     * @param but la cible du tour
     * @param numero 1 pour le premier tour de la partie
     * @param horloge le temps de la partie ; le tour commence à son instant présent
     */
    Tour(Cible but, int numero, std::shared_ptr<const Horloge> horloge);
    // Même chose, le tour commençant à l'instant debut (échéance déjà passée).
    Tour(Cible but, int numero, std::shared_ptr<const Horloge> horloge, std::chrono::milliseconds debut);
    /**
     * @brief commencer un compteur de 60 secondes.
     * 
     */
    void commencerHorloge();
    // Retourne le sablier à un instant donné (l'appui sur le buzzer, ou l'échéance du sablier automatique).
    void commencerHorloge(std::chrono::milliseconds instant);
    /**
     * @brief ajout d'une entree ou le joueur a choisit son nombre de mouves
     * Si le joueur avait déjà annoncé, sa nouvelle annonce remplace l'ancienne (un joueur peut baisser son
     * annonce, livrets). À égalité, l'ordre des annonces départage, après les jetons si departageParJetons.
     * 
     * @param joueur 
     * @param nbMouves le mouves que le joueur dit qu'il ne depassera pas
     */
    void ajoutJoueur(Joueur& joueur, int nbMouves);
    void ajoutJoueur(Joueur& joueur, int nbMouves, std::chrono::milliseconds instant, int jetons);
    void prochainJoueur();//avance vers le joueurs d'apres.
    /**
     * @brief verifie si il y a des joueurs qui ont proposé un nombre de mouves
     * 
     * @return true la liste Tour::joueurs est vide et aucun joueur n'a proposé un temps.
     * @return false la liste contient au moin un element
     */
    bool pasMouvesPropose() const;
    Type getEtat() const;
    void setEtat(Type nouvelEtat) { etat = nouvelEtat; }
    /**
     * @brief avoir le temps écoulé
     * le temps commence avec 60s dés que le tour est mis dans l'etat Type::choixNbMouves. Le constructeur mettra le jeux dans cet etat.
     * Lorsque le temps est 0 l'etat du tour changera automatiquement avec l'appel getTempsEcoule vers Type::choixRoute.
     * 
     * @return std::chrono::seconds le temps ecoulé de l'horloge.
     */
    int getTempsEcoule();
    int getMouvePlusFaible() const;
    const Cible& getBut() const;
    /**
     * @brief Vérifie si le joueur a déjà annoncé un nombre de mouvements dans ce tour.
     */
    bool contientJoueur(const Joueur& joueur) const;
    /**
     * @brief Le nombre de mouvements annoncé par ce joueur dans ce tour, ou -1 s'il n'a pas annoncé.
     */
    int getNbMouvesAnnonce(const Joueur& joueur) const;

    /**
     * @brief Après la copie d'une partie : chaque annonce désigne le joueur correspondant de la copie.
     */
    template <class F>
    void remplacerJoueurs(F correspondance){
        for (MouvesJoueurs& entree : joueurs){
            entree.joueur = &correspondance(*entree.joueur);
        }
        if (gagnant){
            gagnant = &correspondance(*gagnant);
        }
    }

    int getNbTour() const { return nbTour; }
    // Après la copie d'une partie : le tour suit l'horloge de la copie.
    void setHorloge(std::shared_ptr<const Horloge> h) { horloge = std::move(h); }
    void setDureeSablier(std::chrono::milliseconds duree) { dureeSablier = duree; }
    void setDepartageParJetons(bool actif) { departageParJetons = actif; }
    // Les annonces en vigueur, dans l'ordre où les joueurs démontreront.
    const std::vector<MouvesJoueurs>& getAnnonces() const { return joueurs; }
    std::chrono::milliseconds getDebutTour() const { return debutTour; }
    bool sablierCommence() const { return debutTemps.has_value(); }
    std::optional<std::chrono::milliseconds> getFinSablier() const;
    // Le joueur qui démontre (le premier de la liste) pendant la démonstration ; nullptr sinon.
    Joueur* getDemonstrateur() const;

    void commencerDemonstration(std::chrono::milliseconds instant);
    std::optional<std::chrono::milliseconds> getDebutDemonstration() const { return debutDemonstration; }
    void ajouterMouvement(const Mouvement& mouvement) { mouvementsJoues.push_back(mouvement); }
    const std::vector<Mouvement>& getMouvementsJoues() const { return mouvementsJoues; }

    // Passe au résultat (etat attendreTour) ; gagnant nul si personne n'a réussi.
    void terminer(Joueur* vainqueur, std::chrono::milliseconds instant);
    Joueur* getGagnant() const { return gagnant; }
    std::optional<std::chrono::milliseconds> getDebutResultat() const { return debutResultat; }


};
#endif
