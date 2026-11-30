#pragma once
// Port Jeu : ce que les écrans lisent et font sur la manche (décision 32).

#include <optional>
#include <string>
#include <vector>

#include "ports/partie.hpp"
#include "ports/types.hpp"

namespace rr {

// Refus d'une position par la logique (Atelier) : la raison, en code que le frontend traduit (décision B7 de la
// logique), et la case en cause s'il y en a une.
enum class RaisonRefus {
    HorsPlateau, BlocCentral, CaseOccupee, SurBarriere, NombreDeRobots, CibleInconnue,
    // Plateau modifié à la main (Atelier)
    CiblesSuperposees, CibleDansBlocCentral, CibleSurBarriere, BarriereDansBlocCentral,
};

struct RefusPosition {
    RaisonRefus raison;
    std::optional<Case> caseEnCause;
};

class PortJeu {
public:
    virtual ~PortJeu() = default;

    virtual EtatPartie etat() const = 0;

    // Joue le coup. nullopt si le coup est nul (le robot ne bouge pas), si le robot n'existe pas,
    // ou si la cible est déjà atteinte. En partie : seulement pendant la démonstration.
    virtual std::optional<Deplacement> deplacer(Coup coup) = 0;

    virtual bool cibleAtteinte() const = 0;

    // Rejoue des coups depuis la position de DÉPART de la manche, sans changer l'état.
    // S'arrête au premier coup nul.
    virtual std::vector<Deplacement> simuler(const std::vector<Coup>& coups) const = 0;

    // Revient à la position de départ de la manche.
    virtual void recommencer() = 0;

    // --- Déroulement d'une partie (tranche 1) ---

    // Manche 1, phase Reflexion, première cible de la pile.
    virtual void nouvellePartie(const Reglages& reglages) = 0;
    virtual EtatManche manche() const = 0;
    virtual std::int64_t maintenantMs() const = 0;
    virtual RefusAnnonce annoncer(int joueur, int coups, std::int64_t instantMs) = 0;
    // À appeler régulièrement : fait expirer les phases limitées dans le temps.
    virtual void actualiser() = 0;
    virtual void abandonnerDemonstration() = 0;
    // Depuis Resultat : nouvelle cible et phase Reflexion, ou FinDePartie.
    virtual void mancheSuivante() = 0;
    // Pause (décision 28) : le chrono s'arrête. memeManche n'a d'effet qu'en Reflexion ou Sablier :
    // faux = la cible retourne dans la pile, nouvelle cible, retour en Reflexion.
    virtual void mettreEnPause() = 0;
    virtual void reprendre(bool memeManche) = 0;

    // --- Atelier (décision 24) : sans effet sur la partie en cours ---

    virtual EtatPartie tirerPosition(Edition edition) = 0;
    virtual std::optional<RefusPosition> validerPosition(const EtatPartie& p) const = 0; // nullopt : valide
    virtual std::string reference(const EtatPartie& p) const = 0;
    virtual std::optional<EtatPartie> lireReference(const std::string& texte) const = 0; // nullopt : illisible
    // Les cibles du plateau : les siennes, ou, s'il n'en porte pas (ancienne planche), retrouvées d'après ses murs.
    virtual std::vector<Cible> ciblesDuPlateau(const Plateau& plateau) const = 0;
    // Rejoue des coups depuis une position donnée, sans changer l'état ; s'arrête au premier coup nul.
    virtual std::vector<Deplacement> simulerDepuis(const EtatPartie& depart, const std::vector<Coup>& coups) const = 0;
};

} // namespace rr
