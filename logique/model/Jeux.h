#ifndef JEUX_H
#define JEUX_H
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Alea.h"
#include "Horloge.h"
#include "Joueur.h"
#include "PointsJoueurs.h"
#include "Coup.h"
#include "Regles.h"
#include "Tour.h"
#include "Plateaux.h"
#include "rules/RuleEngine.h"
#include "Cible.h"

/**
 * @brief Le rang d'un joueur à la fin (ou à un moment) de la partie : ex aequo = même rang, victoire partagée.
 */
struct Classement {
    const Joueur* joueur;
    int jetons;
    int rang; // 1 = premier
};

/**
 * @brief Une partie. Déroulement d'un tour (livrets 1999 et 2013) :
 *
 *   choixNombreMouves ──1re annonce : sablier──► fin du sablier ──► choixRoute (démonstrations, dans l'ordre des
 *   annonces ; échec : pions remis, joueur suivant) ──► attendreTour (résultat) ──► tourSuivant() ──► prochainTour()
 *
 * Les joueurs agissent par des Coup, validés puis appliqués par ExecuteurCoup. Le temps vient d'une Horloge
 * remplaçable ; avancerEtatTour() traite les échéances (fin du sablier, temps de démonstration…).
 */
class Jeux{
    private:
    // unique_ptr : chaque joueur garde la même adresse toute la partie (Tour et PointsJoueurs le désignent),
    // et il est libéré une seule fois. Les tours sont des valeurs : rien à libérer à la main.
    std::vector<std::unique_ptr<Joueur>> joueurs;
    std::vector<Tour> tours;
    bool gameOver;
    PointsJoueurs points;
    Plateaux plateau;
    Plateaux plateauDebutTour;   // les pions au début du tour, remis en place après une démonstration ratée
    Regles regles = Regles::pourEdition(Edition::E1999);
    ReglagesChrono chrono = ReglagesChrono::classique();
    int jetonsPourGagner = 0;    // 0 : selon le nombre de joueurs (voir getJetonsPourGagner)
    std::shared_ptr<Horloge> horloge;
    Alea alea;
    std::optional<Cible> cibleImposee;          // cible du premier tour, si elle est choisie (Atelier)
    // Démonstration en cours : axes parcourus par chaque pion (1 vertical, 2 horizontal ; 3 = ricochet fait),
    // dernier mouvement avec la direction de son arrivée (rebond), segments du dernier mouvement (animation).
    std::array<std::uint8_t, COULEURS_PIONS.size()> axes{};
    std::optional<Mouvement> dernierMouvement;
    std::vector<Segment> dernierTrajet;

    Cible choisirProchaineCible();
    // Après une copie : chaque Tour et chaque point désignent les joueurs de la copie, pas ceux de l'original.
    void copierDepuis(const Jeux& o);
    void commencerTour(std::chrono::milliseconds instant);
    void commencerDemonstration(std::chrono::milliseconds instant);
    void echecDemonstration(std::chrono::milliseconds instant);
    void personneNaReussi(std::chrono::milliseconds instant);
    void traiterEcheance(std::chrono::milliseconds instant);
    bool cibleAtteinte() const;
    bool partieFinie() const;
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
    bool aCommence() const { return !tours.empty(); }

    // --- Mise en place, avant le premier tour ---

    /**
     * @brief Ajoute un joueur à la partie. Les noms sont uniques (voir Joueur::nom).
     * @throw std::invalid_argument si le nom est déjà pris.
     * @return Joueur& le joueur ajouté, valable tant que la partie existe.
     */
    Joueur& ajouterJoueur(const std::string& nom);
    void setPlateau(const Plateaux& nouveau) { plateau = nouveau; }
    void setRegles(const Regles& r) { regles = r; }
    const Regles& getRegles() const { return regles; }
    void setReglagesChrono(const ReglagesChrono& c) { chrono = c; }
    const ReglagesChrono& getReglagesChrono() const { return chrono; }
    // 0 : 8, 6 ou 5 jetons pour 2, 3 ou 4 joueurs, sinon les 17 cibles.
    void setJetonsPourGagner(int jetons) { jetonsPourGagner = jetons; }
    int getJetonsPourGagner() const;
    void setHorloge(std::shared_ptr<Horloge> nouvelle) { horloge = std::move(nouvelle); }
    Horloge& getHorloge() const { return *horloge; }
    // Rend les tirages (choix des cibles) reproductibles.
    void setGraine(std::uint64_t graine) { alea = Alea(graine); }
    // La cible du premier tour ; elle doit être sur le plateau.
    void imposerPremiereCible(const Cible& cible) { cibleImposee = cible; }

    // --- Déroulement ---

    void prochainTour();
    /**
     * @brief avance l'etat du tour si besoin
     * doit etre appelé répetitivement ~1secondes
     * Traite, chacune à son instant, les échéances passées : sablier automatique ou plafond de réflexion, fin du
     * sablier (début des démonstrations), temps de démonstration écoulé (échec), passage au tour suivant.
     */
    void avancerEtatTour();
    // Prochaine échéance (temps de la partie) ; rien en pause, en fin de partie, ou s'il n'y en a pas.
    std::optional<std::chrono::milliseconds> prochaineEcheance() const;
    /**
     * @brief Enregistrer la victoire d'un seul tour.
     * 
     * la victoire est ajouté dans les points joueur et utilisé pour voir qui a gagné le jeux dans getGagnant().
     * Le tour passe au résultat (attendreTour) ; tourSuivant() lance le suivant.
     * @param gagnant 
     */
    void enregistrerVictoire(Joueur& gagnant);
    /**
     * @brief Joue un mouvement de la démonstration en cours, déjà validé par les règles (voir ExecuteurCoup).
     * Puis juge : réussite si un pion accepté par la cible s'y arrête, ricochet fait ; échec si le nombre annoncé
     * est atteint sans réussite (2013 : il faut être sur la cible pile au dernier mouvement annoncé).
     * @return false si le mouvement ne déplace rien.
     */
    bool jouerMouvement(const Mouvement& mouvement);
    // Le joueur qui démontre renonce : pions remis en place, le suivant démontre.
    void abandonnerDemonstration();
    // Depuis le résultat : tour suivant, ou fin de partie. false hors du résultat.
    bool tourSuivant();
    void mettreEnPause();
    // memeManche faux, pendant le choix du nombre de mouvements : la cible retourne dans la pile, nouvelle cible.
    void reprendre(bool memeManche = true);
    bool estEnPause() const { return horloge->estEnPause(); }
    // Fin immédiate, avec le classement du moment.
    void terminer() { gameOver = true; }
    bool estTerminee() const { return gameOver; }

    const Plateaux& getPlateauDebutTour() const { return plateauDebutTour; }
    const std::optional<Mouvement>& getDernierMouvement() const { return dernierMouvement; }
    const std::vector<Segment>& getDernierTrajet() const { return dernierTrajet; }
    int getJetons(const Joueur& joueur) const { return points.getReussiteTotal(joueur); }
    const PointsJoueurs& getPoints() const { return points; }
    // Ce joueur fait-il partie de cette partie (même objet) ?
    bool contientJoueur(const Joueur& joueur) const;
    /**
     * @brief Renvoit le joueur gagnant après comparaison des points de chaque joueur.
     * Si deux joueurs sont en égalité, le premier joueur dans la list est pris.
     * 
     * @return Joueur& le gagnant
     */
    Joueur& getGagnant();
    // Tous les joueurs à égalité en tête (victoire partagée).
    std::vector<const Joueur*> getGagnants() const;
    // Jetons décroissants, puis ordre des joueurs ; ex aequo = même rang.
    std::vector<Classement> classement() const;


};

#endif
