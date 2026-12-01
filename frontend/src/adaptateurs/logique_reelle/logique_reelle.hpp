#pragma once
// Adaptateur de la vraie logique (jonction, décision 32) : le port Jeu au-dessus des bibliothèques de la logique,
// rr::regles (déplacements, jugement), rr::donnees (faces, tirage, notation, validation) et rr::partie
// (déroulement). C++ pur, sans Qt. Il remplace la doublure FausseLogique ; le solveur (IA) reste à part.
//
// Hors partie (Atelier, essais), les pions se déplacent librement : seul un coup nul est refusé, et la cible est
// atteinte quand la logique juge valides les coups joués depuis le départ. En partie, tout passe par rr::partie::appliquer,
// daté par l'horloge (millisecondes depuis le début de la partie).

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <rr/donnees/tirage.hpp>
#include <rr/partie/partie.hpp>

#include "ports/port_jeu.hpp"

namespace rr {

class LogiqueReelle final : public PortJeu {
public:
    // Position de départ tirée (1999) avec la graine ; les parties sont tirées elles aussi.
    explicit LogiqueReelle(Horloge horloge = horlogeSysteme(), std::uint64_t graine = 1);

    // Position imposée, pour le bac à sable et pour les parties. cibles : celles de son plateau s'il n'est fait
    // d'aucune de nos faces ; vide, elles sont retrouvées d'après ses murs.
    LogiqueReelle(EtatPartie depart, std::vector<Cible> cibles, Horloge horloge = horlogeSysteme(),
                  std::uint64_t graine = 1);

    EtatPartie etat() const override;
    std::optional<Deplacement> deplacer(Coup coup) override;
    bool cibleAtteinte() const override;
    std::vector<Deplacement> simuler(const std::vector<Coup>& coups) const override;
    void recommencer() override;

    void nouvellePartie(const Reglages& reglages) override;
    EtatManche manche() const override;
    std::int64_t maintenantMs() const override { return horloge_(); }
    RefusAnnonce annoncer(int joueur, int coups, std::int64_t instantMs) override;
    void actualiser() override;
    void abandonnerDemonstration() override;
    void mancheSuivante() override;
    void mettreEnPause() override;
    void reprendre(bool memeManche) override;

    EtatPartie tirerPosition(Edition edition) override;
    std::optional<RefusPosition> validerPosition(const EtatPartie& p) const override;
    std::string reference(const EtatPartie& p) const override;
    std::optional<EtatPartie> lireReference(const std::string& texte) const override;
    std::vector<Cible> ciblesDuPlateau(const Plateau& plateau) const override;
    std::vector<Deplacement> simulerDepuis(const EtatPartie& depart, const std::vector<Coup>& coups) const override;

private:
    // Applique une action à la partie en cours, datée par l'horloge (jamais avant le dernier instant).
    partie::Resultat jouer(const partie::Action& action, std::optional<std::int64_t> auPlusTot = std::nullopt);

    Horloge horloge_;
    std::uint64_t graine_;
    donnees::Alea alea_;

    bool departImpose_ = false;
    std::vector<Cible> ciblesImposees_;

    // Hors partie : le bac à sable.
    EtatPartie depart_;
    EtatPartie etat_;
    std::vector<regles::Coup> coupsBac_; // coups joués depuis le départ, jugés par la logique
    bool atteinte_ = false;

    // En partie.
    std::optional<partie::EtatPartie> partie_;
    Plateau plateauPartie_;          // tel que le frontend l'a donné ou le dessine
    std::int64_t origine_ = 0;       // instant de l'horloge au début de la partie
    std::uint64_t parties_ = 0;      // une graine différente par partie
};

} // namespace rr
